// Moteur de rendu : decor (cube deplie depuis la "bulle") + objet texture.
// Tout en entiers : l'ESP32-C3 n'a pas d'unite de calcul flottant.
// Aucune dependance Arduino, pour pouvoir le tester sur PC.
#pragma once
#include <stdint.h>
#include <string.h>
#include "src/types3d.h"
#include "src/modeles.h"

#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif
#ifdef __GNUC__
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

#if (ECRAN_ROTATION) % 2
static const int LARG = 160, HAUT = 128;
#else
static const int LARG = 128, HAUT = 160;
#endif

static uint16_t image[LARG * HAUT];
static uint16_t zbuf[LARG * HAUT];

struct Projete { int16_t x, y; uint16_t z, lum; };
static Projete proj[MAX_SOMMETS];
static const Modele *modele = MODELES[0];   // objet et decor affiches

// Direction -> face du cube et position dans la face (texels, 16 bits de fraction)
static inline __attribute__((always_inline)) int texelCube(int32_t X, int32_t Y, int32_t Z, int32_t &u, int32_t &v, const int L2) {
  int32_t ax = X < 0 ? -X : X, ay = Y < 0 ? -Y : Y, az = Z < 0 ? -Z : Z;
  int32_t s, t, m; int f;
  if (ax >= ay && ax >= az)  { m = ax; t = -Y; if (X > 0) { f = 0; s = -Z; } else { f = 1; s = Z; } }
  else if (ay >= az)         { m = ay; s = X;  if (Y > 0) { f = 2; t = Z; } else { f = 3; t = -Z; } }
  else                       { m = az; t = -Y; if (Z > 0) { f = 4; s = X; } else { f = 5; s = -X; } }
  if (m == 0) m = 1;
  const int32_t maxi = (1 << (L2 + 16)) - 1;
  u = (s * 16384 / m + 16384) << (L2 + 1);
  v = (t * 16384 / m + 16384) << (L2 + 1);
  if (u < 8) u = 8; else if (u > maxi) u = maxi;
  if (v < 8) v = 8; else if (v > maxi) v = maxi;
  return f;
}

// R : matrice ecran -> monde (lignes), en 1/16384
static void IRAM_ATTR dessinerFond(const int32_t R[3][3]) {
  uint16_t *dst = image;
  const uint16_t *const FOND = modele->fond;
  const int L2 = modele->fondLog2;
  for (int y = 0; y < HAUT; y++) {
    int32_t d[3], pas[3];
    for (int i = 0; i < 3; i++) {
      // demi-pixels : (2x+1-LARG)/2
      d[i] = (R[i][0] * (1 - LARG) - R[i][1] * (2 * y + 1 - HAUT)) / 2 - R[i][2] * FOCALE;
      pas[i] = R[i][0];
    }
    int32_t u0, v0;
    int f0 = texelCube(d[0] >> 6, d[1] >> 6, d[2] >> 6, u0, v0, L2);
    for (int x = 0; x < LARG; x += 8) {
      int32_t e0 = d[0] + pas[0] * 8, e1 = d[1] + pas[1] * 8, e2 = d[2] + pas[2] * 8;
      int32_t u1, v1;
      int f1 = texelCube(e0 >> 6, e1 >> 6, e2 >> 6, u1, v1, L2);
      if (f0 == f1) {
        const uint16_t *tex = FOND + ((uint32_t)f0 << (2 * L2));
        int32_t du = (u1 - u0) >> 3, dv = (v1 - v0) >> 3, u = u0, v = v0;
        for (int i = 0; i < 8; i++) {
          *dst++ = tex[((v >> 16) << L2) + (u >> 16)];
          u += du; v += dv;
        }
      } else {  // arete du cube : calcul exact pixel par pixel
        int32_t a = d[0], b = d[1], c = d[2], u, v;
        for (int i = 0; i < 8; i++) {
          int f = texelCube(a >> 6, b >> 6, c >> 6, u, v, L2);
          *dst++ = FOND[((uint32_t)f << (2 * L2)) + ((v >> 16) << L2) + (u >> 16)];
          a += pas[0]; b += pas[1]; c += pas[2];
        }
      }
      d[0] = e0; d[1] = e1; d[2] = e2;
      f0 = f1; u0 = u1; v0 = v1;
    }
  }
}

struct Pente { int32_t dx, dy, val; };
static inline __attribute__((always_inline)) void calcPente(Pente &p, int32_t a, int32_t b, int32_t c,
    int32_t bx, int32_t by, int32_t cx, int32_t cy, int32_t inv, int32_t ox, int32_t oy) {
  int32_t d1 = b - a, d2 = c - a;
  int64_t gx = ((int64_t)(d1 * cy - d2 * by) * inv) >> 19;
  int64_t gy = ((int64_t)(d2 * bx - d1 * cx) * inv) >> 19;
  p.dx = (int32_t)gx; p.dy = (int32_t)gy;
  p.val = (int32_t)((a << 8) + ((gx * ox + gy * oy) >> 4));
}

static void IRAM_ATTR dessinerTriangle(const Triangle &t) {
  const Projete *A = &proj[t.a], *B = &proj[t.b], *C = &proj[t.c];
  int32_t ub = t.ub, vb = t.vb, uc = t.uc, vc = t.vc;
  int32_t bx = B->x - A->x, by = B->y - A->y, cx = C->x - A->x, cy = C->y - A->y;
  int32_t aire = bx * cy - by * cx;
  if (aire < 0) {               // face visible : on remet dans le sens horaire
    const Projete *P = B; B = C; C = P;
    int32_t s;
    s = ub; ub = uc; uc = s;  s = vb; vb = vc; vc = s;
    s = bx; bx = cx; cx = s;  s = by; by = cy; cy = s;
    aire = -aire;
  } else if (aire == 0 || !modele->deuxCotes) return;

  int32_t x0 = A->x, x1 = x0, y0 = A->y, y1 = y0;
  if (B->x < x0) x0 = B->x; if (B->x > x1) x1 = B->x;
  if (C->x < x0) x0 = C->x; if (C->x > x1) x1 = C->x;
  if (B->y < y0) y0 = B->y; if (B->y > y1) y1 = B->y;
  if (C->y < y0) y0 = C->y; if (C->y > y1) y1 = C->y;
  x0 = (x0 + 7) >> 4; x1 = (x1 - 8) >> 4; y0 = (y0 + 7) >> 4; y1 = (y1 - 8) >> 4;
  if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
  if (x1 >= LARG) x1 = LARG - 1; if (y1 >= HAUT) y1 = HAUT - 1;
  if (x0 > x1 || y0 > y1) return;

  int32_t ox = x0 * 16 + 8 - A->x, oy = y0 * 16 + 8 - A->y;
  // Trois aretes : AB, BC, CA (positives a l'interieur)
  int32_t ex = cx - bx, ey = cy - by;
  int32_t w0 = bx * oy - by * ox;
  int32_t w1 = ex * (oy - by) - ey * (ox - bx);
  int32_t w2 = -cx * (oy - cy) + cy * (ox - cx);
  // regle "haut-gauche" : pas de pixel oublie entre deux triangles
  if (!(by < 0 || (by == 0 && bx > 0))) w0--;
  if (!(ey < 0 || (ey == 0 && ex > 0))) w1--;
  if (!(cy > 0 || (cy == 0 && cx < 0))) w2--;
  const int32_t w0x = -by * 16, w1x = -ey * 16, w2x = cy * 16;
  const int32_t w0y = bx * 16, w1y = ex * 16, w2y = -cx * 16;

  int32_t inv = 0x7FFFFFFF / aire;
  Pente pz, pu, pv, pl;
  calcPente(pz, A->z, B->z, C->z, bx, by, cx, cy, inv, ox, oy);
  calcPente(pu, t.ua, ub, uc, bx, by, cx, cy, inv, ox, oy);
  calcPente(pv, t.va, vb, vc, bx, by, cx, cy, inv, ox, oy);
  calcPente(pl, A->lum, B->lum, C->lum, bx, by, cx, cy, inv, ox, oy);

  const Materiau &m = modele->materiaux[t.mat];
  const uint16_t *tex = m.px;
  const int su = 20 - m.log2l, sv = 20 - m.log2h, ll = m.log2l;
  const int32_t mu = (1 << m.log2l) - 1, mv = (1 << m.log2h) - 1;

  for (int y = y0; y <= y1; y++) {
    int32_t a = w0, b = w1, c = w2, z = pz.val, u = pu.val, v = pv.val, l = pl.val;
    uint16_t *px = image + y * LARG + x0, *zb = zbuf + y * LARG + x0;
    bool dedans = false;
    for (int x = x0; x <= x1; x++, px++, zb++) {
      if ((a | b | c) >= 0) {
        dedans = true;
        int32_t zz = z >> 8;
        if (zz < *zb) {
          *zb = (uint16_t)zz;
          uint32_t k = tex[(((v >> sv) & mv) << ll) + ((u >> su) & mu)];
          int32_t n = l >> 16;
          if (n < 0) n = 0; else if (n > 32) n = 32;
          k = (k | (k << 16)) & 0x07E0F81F;
          k = ((k * (uint32_t)n) >> 5) & 0x07E0F81F;
          *px = (uint16_t)(k | (k >> 16));
        }
      } else if (dedans) break;
      a += w0x; b += w1x; c += w2x;
      z += pz.dx; u += pu.dx; v += pv.dx; l += pl.dx;
    }
    w0 += w0y; w1 += w1y; w2 += w2y;
    pz.val += pz.dy; pu.val += pu.dy; pv.val += pv.dy; pl.val += pl.dy;
  }
}

// M : matrice objet -> ecran (lignes), en 1/16384. cx, cy : centre en 1/16 pixel.
static void IRAM_ATTR dessinerObjet(const int32_t M[3][3], int32_t cx, int32_t cy) {
  memset(zbuf, 0xFF, sizeof(zbuf));
  const int32_t DIST = 16384;                       // 4 rayons
  const int32_t foc = modele->taille * 4 * 16;
  // lumiere venant du haut a gauche, cote spectateur, ramenee dans le repere objet
  static const int32_t L[3] = { -6554, 9830, 11469 };
  int32_t lo[3];
  for (int i = 0; i < 3; i++) lo[i] = (M[0][i] * (L[0] >> 4) + M[1][i] * (L[1] >> 4) + M[2][i] * (L[2] >> 4)) >> 10;
  const int32_t amb = modele->ambiance * 8192 / 100, dif = 8192 - amb;
  const Sommet *const S = modele->sommets;
  for (int i = 0, nb = modele->nbSommets; i < nb; i++) {
    const Sommet &s = S[i];
    int32_t x = (M[0][0] * s.x + M[0][1] * s.y + M[0][2] * s.z) >> 14;
    int32_t y = (M[1][0] * s.x + M[1][1] * s.y + M[1][2] * s.z) >> 14;
    int32_t z = DIST - ((M[2][0] * s.x + M[2][1] * s.y + M[2][2] * s.z) >> 14);
    proj[i].x = (int16_t)(cx + x * foc / z);
    proj[i].y = (int16_t)(cy - y * foc / z);
    proj[i].z = (uint16_t)z;
    // demi-Lambert : -127..127 x 16384 -> 0..8192
    int32_t n = ((lo[0] * s.nx + lo[1] * s.ny + lo[2] * s.nz) / 508) + 4096;
    if (n < 0) n = 0; else if (n > 8192) n = 8192;
    proj[i].lum = (uint16_t)(amb + ((dif * n) >> 13));
  }
  const Triangle *const T = modele->triangles;
  for (int i = 0, nb = modele->nbTriangles; i < nb; i++) dessinerTriangle(T[i]);
}

#ifdef __GNUC__
#pragma GCC pop_options
#endif
