// ============================================================
//  REGLAGES - c'est le seul fichier a modifier a la main
// ============================================================
#pragma once

// ---------- Cablage ecran ST7735 (SPI) ----------
#define PIN_TFT_SCK   4    // ecran "SCK"
#define PIN_TFT_SDA   6    // ecran "SDA" (= MOSI ; ce n'est PAS de l'I2C)
#define PIN_TFT_DC    5    // ecran "DC", parfois marque "A0" ou "RS"
#define PIN_TFT_CS    7    // ecran "CS"
#define PIN_TFT_RES  10    // ecran "RES" / "RST"
#define PIN_TFT_BL    3    // ecran "BL" (retroeclairage)
#define LUMINOSITE  255    // 0 a 255

// ---------- Cablage GY-521 / MPU6050 (I2C) ----------
#define PIN_MPU_SDA   0
#define PIN_MPU_SCL   1
#define MPU_ADRESSE 0x68   // 0x69 si AD0 est relie au 3V3

// ---------- Bouton "recentrer" (bouton BOOT de la carte) ----------
#define PIN_BOUTON    9

// ---------- Ecran ----------
// Couleurs fausses ou bord decale : essayer INITR_GREENTAB ou INITR_REDTAB.
#define ECRAN_TYPE      INITR_BLACKTAB
#define ECRAN_ROTATION  0          // 0/2 = portrait, 1/3 = paysage
#define ECRAN_INVERSER  false      // true si l'image est en negatif
#define ECRAN_SPI_HZ    27000000   // 40000000 = plus fluide, 15000000 si parasites

// ---------- Orientation du capteur ----------
// Pour chaque axe de L'IMAGE AFFICHEE, l'axe du GY-521 (fleches imprimees)
// qui pointe dans la meme direction : 1=X, 2=Y, 3=Z, negatif = sens oppose.
// Verification : voir "Regler le sens du capteur" dans README.md
#define AXE_DROITE   1     // vers la droite de l'image
#define AXE_HAUT     2     // vers le haut de l'image
#define AXE_VERS_TOI 3     // sort de l'ecran, vers le spectateur

// ---------- Comportement de l'objet ----------
#define RESSORT          40.0f  // plus grand = revient plus vite
#define AMORTISSEMENT     5.0f  // plus petit = oscille plus longtemps
#define SENSIBILITE       5.0f  // reaction aux secousses
#define SEUIL_SECOUSSE    1.6f  // en g, au-dela l'objet part en vrille
#define RETOUR_FACE_S     1.2f  // secondes pour se retourner vers toi
#define SUIVI_INCLINAISON 0.4f  // 0 = toujours vertical, 1 = toujours de face
#define FLOTTEMENT_PX     2.5f  // amplitude du flottement au repos

// ---------- Camera ----------
#define FOCALE  150   // plus petit = decor plus large

// true : affiche images/s et axes du capteur dans le moniteur serie
#define INFOS_SERIE true
