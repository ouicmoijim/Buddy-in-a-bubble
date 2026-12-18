// Formats des donnees generees par convertisseur.html
#pragma once
#include <stdint.h>

struct Sommet {          // position (rayon de l'objet = 4096) et normale (x127)
  int16_t x, y, z;
  int8_t nx, ny, nz;
};
struct Triangle {        // u,v : 4096 = une largeur de texture
  uint16_t a, b, c;
  uint16_t ua, va, ub, vb, uc, vc;
  uint8_t mat;
};
struct Materiau {        // texture RGB565, dimensions en puissances de 2
  const uint16_t *px;
  uint8_t log2l, log2h;
};
