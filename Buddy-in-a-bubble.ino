// Afficheur 3D - ESP32-C3 + GY-521 (MPU6050) + ecran TFT ST7735 128x160
//
// Bibliotheque requise : "Adafruit ST7735 and ST7789 Library"
// Menu Outils : Carte = ESP32C3 Dev Module
//               USB CDC On Boot = Enabled
//               Partition Scheme = Custom (utilise partitions.csv, 3,9 Mo pour le programme)
// Les reglages sont dans config.h, les objets et leurs decors dans src/modeles.h

#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include "config.h"
#include "rendu.h"
#include "mouvement.h"

// Les trois axes doivent former un repere direct (sinon tout tourne a l'envers)
constexpr int axeAbs(int a) { return a < 0 ? -a : a; }
constexpr int axeSigne(int a) { return a < 0 ? -1 : 1; }
constexpr int permutation(int a, int b, int c) {
  return (a == b || b == c || a == c) ? 0 : ((b - a + 3) % 3 == 1 ? 1 : -1);
}
static_assert(permutation(axeAbs(AXE_DROITE), axeAbs(AXE_HAUT), axeAbs(AXE_VERS_TOI))
              * axeSigne(AXE_DROITE) * axeSigne(AXE_HAUT) * axeSigne(AXE_VERS_TOI) == 1,
              "config.h : combinaison d'axes impossible, inverse le signe d'un des trois AXE_");

Adafruit_ST7735 tft(&SPI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RES);

// ---------- Donnees partagees entre la tache capteur et l'affichage ----------
static portMUX_TYPE verrou = portMUX_INITIALIZER_UNLOCKED;
static Quat partageQ = { 1, 0, 0, 0 };
static V3 partageDv = { 0, 0, 0 }, partageAcc = { 0, 0, 0 }, partageRot = { 0, 0, 0 };
static float partageChoc = 0;
static volatile bool demandeRecentrage = false;
static bool capteurOk = false;

static bool mpuEcrire(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADRESSE);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static inline float axe(const V3 &v, int a) {
  float r = axeAbs(a) == 1 ? v.x : axeAbs(a) == 2 ? v.y : v.z;
  return a < 0 ? -r : r;
}
static inline V3 versEcran(const V3 &v) { return { axe(v, AXE_DROITE), axe(v, AXE_HAUT), axe(v, AXE_VERS_TOI) }; }

static bool mpuLire(V3 &g, V3 &a) {   // rad/s et g, repere de l'ecran
  Wire.beginTransmission(MPU_ADRESSE);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU_ADRESSE, 14) != 14) return false;
  int16_t r[7];
  for (int i = 0; i < 7; i++) { int h = Wire.read(); r[i] = (int16_t)((h << 8) | Wire.read()); }
  const float ka = 1.0f / 8192.0f, kg = 0.0174532925f / 32.8f;   // +-4 g, +-1000 deg/s
  a = versEcran({ r[0] * ka, r[1] * ka, r[2] * ka });
  g = versEcran({ r[4] * kg, r[5] * kg, r[6] * kg });
  return true;
}

static bool mpuDemarrer() {
  Wire.begin(PIN_MPU_SDA, PIN_MPU_SCL, 400000);
  Wire.setTimeOut(20);
  delay(50);
  return mpuEcrire(0x6B, 0x01)      // reveil, horloge du gyro
      && mpuEcrire(0x1A, 0x03)      // filtre 44 Hz
      && mpuEcrire(0x1B, 0x10)      // gyro +-1000 deg/s
      && mpuEcrire(0x1C, 0x08);     // accelero +-4 g
}

static void tacheCapteur(void *) {
  Boitier boitier;
  V3 biais = { 0, 0, 0 }, somme = { 0, 0, 0 }, refG = { 0, 0, 0 };
  int immobile = 0;
  bool calibre = false;
  uint32_t avant = micros();
  TickType_t reveil = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&reveil, pdMS_TO_TICKS(5));
    V3 g, a;
    if (!mpuLire(g, a)) {
      // Fil debranche ou alimentation coupee : on relance le capteur
      mpuEcrire(0x6B, 0x01); mpuEcrire(0x1A, 0x03); mpuEcrire(0x1B, 0x10); mpuEcrire(0x1C, 0x08);
      vTaskDelay(pdMS_TO_TICKS(100));
      reveil = xTaskGetTickCount();
      avant = micros();
      continue;
    }
    uint32_t t = micros();
    float dt = (t - avant) * 1e-6f;
    avant = t;
    if (dt > 0.05f) dt = 0.05f;

    // Zero du gyro : recalcule des que le boitier reste pose une demi-seconde
    V3 ecart = g - refG;
    if (norme(ecart) < 0.03f && norme(g) < 0.15f) {
      somme = somme + g;
      if (++immobile >= 100) {
        V3 moy = somme * 0.01f;
        biais = calibre ? biais + (moy - biais) * 0.3f : moy;
        calibre = true;
        immobile = 0; somme = { 0, 0, 0 }; refG = g;
      }
    } else { immobile = 0; somme = { 0, 0, 0 }; refG = g; }

    V3 lin = boitier.maj(g - biais, a, dt);
    if (demandeRecentrage) { boitier.recentrer(); demandeRecentrage = false; }
    float n = norme(lin);
    V3 rot = tourner(boitier.q, g - biais);   // vitesse de rotation du boitier, repere monde
    portENTER_CRITICAL(&verrou);
    partageQ = boitier.q;
    partageRot = rot;
    partageAcc = a;
    if (n > 0.12f) partageDv = partageDv + lin * (9.81f * dt);
    if (n > partageChoc) partageChoc = n;
    portEXIT_CRITICAL(&verrou);
  }
}

static Objet objet;
static int numeroModele = 0;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOUTON, INPUT_PULLUP);
  pinMode(PIN_TFT_BL, OUTPUT);
  digitalWrite(PIN_TFT_BL, LOW);      // noir tant que l'image n'est pas prete

  SPI.begin(PIN_TFT_SCK, -1, PIN_TFT_SDA, -1);
  tft.initR(ECRAN_TYPE);
  tft.setSPISpeed(ECRAN_SPI_HZ);
  tft.setRotation(ECRAN_ROTATION);
  tft.invertDisplay(ECRAN_INVERSER);
  tft.fillScreen(ST77XX_BLACK);
  analogWrite(PIN_TFT_BL, LUMINOSITE);

  objet.rayon = modele->taille;
  capteurOk = mpuDemarrer();
  if (capteurOk) xTaskCreate(tacheCapteur, "capteur", 4096, nullptr, 5, nullptr);
  else Serial.println("GY-521 introuvable : mode demonstration (verifie SDA, SCL, VCC, GND)");
}

void loop() {
  static uint32_t avant = micros(), dernierInfo = 0;
  static int images = 0;
  uint32_t t0 = micros();
  float dt = (t0 - avant) * 1e-6f;
  avant = t0;

  static bool appuye = false;
  bool b = digitalRead(PIN_BOUTON) == LOW;
  if (b && !appuye) demandeRecentrage = true;
  appuye = b;

  Quat q;
  V3 dv = { 0, 0, 0 }, acc = { 0, 0, 0 }, rot = { 0, 0, 0 };
  float choc = 0;
  if (capteurOk) {
    portENTER_CRITICAL(&verrou);
    q = partageQ; dv = partageDv; choc = partageChoc; acc = partageAcc; rot = partageRot;
    partageDv = { 0, 0, 0 }; partageChoc = 0;
    portEXIT_CRITICAL(&verrou);
  } else {                            // sans capteur : le decor defile tout seul
    float c = (millis() % 20000) * (6.2831853f / 20000.0f) * 0.5f;
    q = { cosf(c), 0, sinf(c), 0 };
  }
  objet.maj(q, dv, rot, choc, random(0, 10000) * 1e-4f, random(0, 10000) * 1e-4f, dt);
  if (objet.changement) {   // secoue longtemps : objet et decor suivants
    objet.changement = false;
    numeroModele = (numeroModele + 1) % NB_MODELES;
    modele = MODELES[numeroModele];
    objet.rayon = modele->taille;
    if (INFOS_SERIE) Serial.printf("Modele suivant : %d sur %d\n", numeroModele + 1, NB_MODELES);
  }

  int32_t R[3][3], M[3][3];
  versMatrice(q, R);
  versMatrice(unite(conj(q) * objet.q), M);
  float bob = sinf(objet.temps * 2.0f) * FLOTTEMENT_PX;
  int32_t cx = LARG * 8 + (int32_t)((objet.pos.x + objet.vibre.x) * 16);
  int32_t cy = HAUT * 8 - (int32_t)((objet.pos.y + objet.vibre.y + bob) * 16);

  dessinerFond(R);
  dessinerObjet(M, cx, cy);
  uint32_t t1 = micros();
  tft.startWrite();
  tft.setAddrWindow(0, 0, LARG, HAUT);
  tft.writePixels(image, LARG * HAUT);
  tft.endWrite();

  images++;
  if (INFOS_SERIE && millis() - dernierInfo >= 1000) {
    Serial.printf("%d images/s (rendu %lu ms, envoi %lu ms) | droite %+.1f  haut %+.1f  vers toi %+.1f g | colere %d%%%s\n",
                  images, (unsigned long)(t1 - t0) / 1000, (unsigned long)(micros() - t1) / 1000, acc.x, acc.y, acc.z,
                  (int)(objet.colere * 100), objet.crise > 0 ? " CRISE !" : "");
    images = 0;
    dernierInfo = millis();
  }
  delay(1);   // laisse respirer le systeme
}
