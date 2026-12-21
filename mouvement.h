// Orientation du boitier (fusion gyro + accelero) et physique de l'objet.
// Reperes : X droite, Y haut, Z vers le spectateur. Monde : Y = vertical.
#pragma once
#include <math.h>

struct V3 { float x, y, z; };
struct Quat { float w, x, y, z; };

static inline V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static inline V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static inline V3 operator*(V3 a, float k) { return { a.x * k, a.y * k, a.z * k }; }
static inline V3 croix(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static inline float norme(V3 a) { return sqrtf(a.x * a.x + a.y * a.y + a.z * a.z); }
static inline Quat operator*(Quat a, Quat b) {
  return { a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
           a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w };
}
static inline Quat conj(Quat q) { return { q.w, -q.x, -q.y, -q.z }; }
static inline Quat unite(Quat q) {
  float n = 1.0f / sqrtf(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z);
  return { q.w * n, q.x * n, q.y * n, q.z * n };
}
static inline V3 tourner(Quat q, V3 v) {
  V3 u = { q.x, q.y, q.z }, t = croix(u, v) * 2.0f;
  return v + t * q.w + croix(u, t);
}
static void versMatrice(Quat q, int32_t m[3][3]) {
  const float k = 16384.0f;
  float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z, xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
  float wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
  m[0][0] = (int32_t)(k * (1 - 2 * (yy + zz))); m[0][1] = (int32_t)(k * 2 * (xy - wz)); m[0][2] = (int32_t)(k * 2 * (xz + wy));
  m[1][0] = (int32_t)(k * 2 * (xy + wz)); m[1][1] = (int32_t)(k * (1 - 2 * (xx + zz))); m[1][2] = (int32_t)(k * 2 * (yz - wx));
  m[2][0] = (int32_t)(k * 2 * (xz - wy)); m[2][1] = (int32_t)(k * 2 * (yz + wx)); m[2][2] = (int32_t)(k * (1 - 2 * (xx + yy)));
}

// ---------- Boitier ----------
struct Boitier {
  Quat q = { 1, 0, 0, 0 };   // ecran -> monde
  bool pret = false;

  // g : rad/s, a : en g, tous deux dans le repere de l'ecran.
  // Renvoie l'acceleration propre du mouvement (sans la gravite), repere monde.
  V3 maj(V3 g, V3 a, float dt) {
    float n = norme(a);
    if (!pret) {
      if (n < 0.5f) return { 0, 0, 0 };
      V3 h = a * (1.0f / n);                 // plus courte rotation : h -> vertical
      if (h.y < -0.999f) q = { 0, 0, 0, 1 };
      else q = unite({ 1 + h.y, -h.z, 0, h.x });
      pret = true;
    }
    V3 haut = tourner(conj(q), { 0, 1, 0 });
    if (n > 0.85f && n < 1.15f) g = g + croix(a * (1.0f / n), haut) * 1.5f;
    q = unite(q * Quat{ 1, g.x * dt * 0.5f, g.y * dt * 0.5f, g.z * dt * 0.5f });
    V3 lin = tourner(q, a) - V3{ 0, 1, 0 };
    return lin;
  }
  // Cap = direction du regard projetee sur l'horizontale
  void recentrer() {
    V3 f = tourner(q, { 0, 0, -1 });
    float c = atan2f(-f.x, -f.z) * -0.5f;
    q = unite(Quat{ cosf(c), 0, sinf(c), 0 } * q);
  }
};

// ---------- Objet ----------

struct Objet {
  Quat q = { 1, 0, 0, 0 };   // objet -> monde
  V3 w = { 0, 0, 0 };        // vitesse angulaire, repere monde
  V3 pos = { 0, 0, 0 }, vit = { 0, 0, 0 };   // decalage dans l'ecran, en pixels
  V3 vibre = { 0, 0, 0 };    // tremblement de colere, a ajouter a pos a l'affichage
  float cap = 0, temps = 0;
  float rayon = 40;          // rayon de l'objet a l'ecran, en pixels
  float regard = DUREE_REGARD;   // > 0 : il se tourne vers toi (au demarrage, ou apres de longues secousses)
  bool obstine = false;      // true : il te regarde parce qu'on l'a trop secoue, les secousses ne l'en detournent pas
  float agite = 0;           // duree des secousses en cours, en secondes
  bool aRegarde = false;     // le regard de ces secousses-ci est deja venu
  bool changement = false;   // true : on l'a secoue assez longtemps pour passer au modele suivant
  float calme = 1;           // secondes depuis la derniere secousse
  float libre = 0;           // > 0 : projete, il rebondit librement dans la bulle
  float colere = 0;          // 0 a 1 : monte a chaque secousse, redescend au repos
  float crise = 0;           // > 0 : il pique sa crise
  float repit = 0;           // > 0 : la secousse en cours est deja comptee
  float rancune = 0;         // > 0 : encore fache, la colere ne redescend pas

  // dv : variation de vitesse du boitier (m/s, monde), rot : sa vitesse de rotation
  // (rad/s, monde), choc : pic d'acceleration (g), alea1, alea2 : au hasard entre 0 et 1
  void maj(const Quat &boitier, V3 dv, V3 rot, float choc, float alea1, float alea2, float dt) {
    if (dt > 0.1f) dt = 0.1f;
    temps += dt;
    if (regard > 0) regard -= dt;
    if (regard <= 0) obstine = false;
    if (libre > 0) libre -= dt;
    if (repit > 0) repit -= dt;
    if (rancune > 0) rancune -= dt;
    if (crise > 0) crise -= dt;
    else if (colere > 0 && rancune <= 0) { colere -= dt / COLERE_OUBLI; if (colere < 0) colere = 0; }

    // Une secousse libere l'objet, qui rebondit. Chaque secousse l'enerve,
    // d'autant plus qu'elle est forte ; quand la jauge est pleine, il pique sa crise.
    bool secousse = choc > SEUIL_SECOUSSE, criseDebut = false;
    float force = secousse ? choc - SEUIL_SECOUSSE : 0;
    if (secousse) {
      if (!obstine) regard = 0;
      if (libre < DUREE_REBONDS) libre = DUREE_REBONDS;
      if (repit <= 0 && crise <= 0) {
        repit = 0.4f;
        rancune = 1.5f;
        float poids = 0.5f + force * 0.6f;   // 2,5 g compte pour une secousse, 4 g pour deux
        colere += (poids > 2 ? 2 : poids) / SECOUSSES_CRISE;
        if (colere > 0.999f) { colere = 0; crise = DUREE_CRISE; criseDebut = true; }
      }
    }
    if (crise > 0 && libre < crise) libre = crise;   // pendant la crise, il se cogne partout

    // Secoue sans arret pendant DUREE_AGACEMENT secondes, il se retourne vers toi
    // et ne te quitte plus des yeux pendant DUREE_REGARD, meme si on continue.
    // Toujours secoue a DUREE_CHANGEMENT secondes, on passe au modele suivant.
    calme = secousse ? 0 : calme + dt;
    if (calme < PAUSE_SECOUSSES) agite += dt;
    else { agite = 0; aRegarde = false; }
    if (agite >= DUREE_AGACEMENT && !aRegarde) { aRegarde = true; regard = DUREE_REGARD; obstine = true; }
    if (agite >= DUREE_CHANGEMENT) {
      // Nouveau monde : le nouveau venu part calme, au centre, et te regarde
      agite = 0; aRegarde = false; changement = true;
      regard = DUREE_REGARD; obstine = true;
      pos = vit = vibre = { 0, 0, 0 };
      libre = crise = colere = rancune = 0;
      repit = 0.4f;
    }

    // Cible : face au spectateur, utilisee seulement pendant "regard"
    V3 f = tourner(boitier, { 0, 0, -1 });
    if (f.x * f.x + f.z * f.z > 0.1f) cap = atan2f(-f.x, -f.z);
    float p = asinf(f.y > 1 ? 1 : f.y < -1 ? -1 : f.y) * SUIVI_INCLINAISON;
    Quat cible = Quat{ cosf(cap / 2), 0, sinf(cap / 2), 0 } * Quat{ cosf(p / 2), sinf(p / 2), 0, 0 };
    bool regarde = regard > 0;
    float ressort = regarde ? RESSORT : 0.0f;
    float frein = regarde ? AMORTISSEMENT : crise > 0 ? 0.0f : FREIN_FLOTTE;
    float entraine = regarde ? 0.0f : ENTRAINEMENT;

    // Rotation : l'objet garde son orientation dans l'espace quand le boitier
    // tourne, mais la bulle l'entraine peu a peu ; il continue ensuite sur sa lancee.
    // Un mouvement brusque le fait basculer, comme un culbuto.
    V3 haut = tourner(q, { 0, 1, 0 });
    w = w + croix(haut, dv * -1.0f) * SENSIBILITE;
    float z = 2 * alea1 - 1, r = sqrtf(1 - z * z), a = alea2 * 6.2831853f;
    if (criseDebut) w = w + V3{ r * cosf(a), z, r * sinf(a) } * 15.0f;   // sa crise : vrille au hasard

    // Deplacement : par inertie, l'objet reste sur place pendant que la bulle
    // bouge ; a l'ecran, il part donc a l'oppose du mouvement du boitier,
    // dans la direction et avec la force de la secousse.
    V3 cote = tourner(conj(boitier), dv);
    cote.z = 0;
    vit = vit - cote * INERTIE;
    if (criseDebut) vit = vit + V3{ cosf(a), sinf(a), 0 } * 250.0f;

    // Pendant les rebonds : rappel au centre tres faible et gravite ; ensuite
    // il revient doucement au centre de la bulle.
    float s = libre <= 0 ? 0 : libre > 0.5f ? 1 : libre / 0.5f;
    const float freinCentre = 0.8f * sqrtf(RETOUR_CENTRE);   // revient en oscillant un peu
    float rappel = RETOUR_CENTRE + (8.0f - RETOUR_CENTRE) * s, freinPos = freinCentre + (0.6f - freinCentre) * s;
    V3 grav = tourner(conj(boitier), { 0, -GRAVITE_BULLE * s, 0 });
    grav.z = 0;
    float rebond = crise > 0 ? 1.05f : REBOND;

    const int N = 4;
    float h = dt / N;
    for (int i = 0; i < N; i++) {
      Quat e = cible * conj(q);
      if (e.w < 0) e = { -e.w, -e.x, -e.y, -e.z };
      w = w + (V3{ e.x, e.y, e.z } * (2 * ressort) - w * frein + (rot - w) * entraine) * h;
      q = unite(Quat{ 1, w.x * h * 0.5f, w.y * h * 0.5f, w.z * h * 0.5f } * q);
      vit = vit + (pos * -rappel - vit * freinPos + grav) * h;
      pos = pos + vit * h;

      // Paroi de la bulle : rebond, et l'objet roule contre la paroi
      float d2 = pos.x * pos.x + pos.y * pos.y;
      if (d2 > RAYON_BULLE * RAYON_BULLE) {
        float d = sqrtf(d2);
        V3 nb = { pos.x / d, pos.y / d, 0 };
        pos = nb * RAYON_BULLE;
        float vn = vit.x * nb.x + vit.y * nb.y;
        if (vn > 0) {
          V3 vt = vit - nb * vn;
          vit = vt * 0.9f - nb * (vn * rebond);
          V3 roule = croix(vt, nb) * (0.6f / rayon);
          V3 bascule = V3{ nb.y, -nb.x, 0 } * (vn * 0.03f);
          w = w + tourner(boitier, roule + bascule);
        }
      }
    }
    float n = norme(vit);
    if (n > 300) vit = vit * (300 / n);
    n = norme(w);
    if (n > 20) w = w * (20 / n);

    // Crise de colere : il tremble
    if (crise > 0) {
      float k = crise < 0.6f ? crise / 0.6f : 1;
      vibre = V3{ sinf(temps * 71), sinf(temps * 53 + 1), 0 } * (TREMBLEMENT_PX * k);
    } else vibre = { 0, 0, 0 };
  }
};
