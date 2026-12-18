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
  V3 pos = { 0, 0, 0 }, vit = { 0, 0, 0 };   // decalage, en pixels
  float cap = 0, temps = 0;

  // dv : variation de vitesse du boitier (m/s, monde), choc : pic d'acceleration (g)
  void maj(const Quat &boitier, V3 dv, float choc, float alea, float dt) {
    if (dt > 0.1f) dt = 0.1f;
    temps += dt;
    V3 f = tourner(boitier, { 0, 0, -1 });
    if (f.x * f.x + f.z * f.z > 0.1f) {
      float e = atan2f(-f.x, -f.z) - cap;
      while (e > 3.14159265f) e -= 6.2831853f;
      while (e < -3.14159265f) e += 6.2831853f;
      cap += e * (1 - expf(-dt / RETOUR_FACE_S));
    }
    float p = asinf(f.y > 1 ? 1 : f.y < -1 ? -1 : f.y) * SUIVI_INCLINAISON;
    Quat cible = Quat{ cosf(cap / 2), 0, sinf(cap / 2), 0 } * Quat{ cosf(p / 2), sinf(p / 2), 0, 0 };

    // L'inertie fait basculer l'objet, un choc franc le fait tournoyer
    V3 haut = tourner(q, { 0, 1, 0 });
    w = w + croix(haut, dv * -1.0f) * SENSIBILITE;
    if (choc > SEUIL_SECOUSSE) {
      float i = (choc - SEUIL_SECOUSSE) * SENSIBILITE * 0.5f;
      w = w + V3{ i * sinf(alea), i * 0.7f * (alea > 3.14159f ? 1.0f : -1.0f), i * cosf(alea) };
    }
    float n = norme(w);
    if (n > 20) w = w * (20 / n);

    V3 cote = tourner(conj(boitier), dv);
    vit = vit - cote * 40.0f;

    const int N = 4;
    float h = dt / N;
    for (int i = 0; i < N; i++) {
      Quat e = cible * conj(q);
      if (e.w < 0) e = { -e.w, -e.x, -e.y, -e.z };
      w = w + (V3{ e.x, e.y, e.z } * (2 * RESSORT) - w * AMORTISSEMENT) * h;
      q = unite(Quat{ 1, w.x * h * 0.5f, w.y * h * 0.5f, w.z * h * 0.5f } * q);
      vit = vit + (pos * -90.0f - vit * 7.0f) * h;
      pos = pos + vit * h;
    }
    n = norme(pos);
    if (n > 25) pos = pos * (25 / n);
  }
};
