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
struct Modele {          // un objet et son decor, tels que generes par convertisseur.html
  const Sommet *sommets; uint16_t nbSommets;
  const Triangle *triangles; uint16_t nbTriangles;
  const Materiau *materiaux;
  const uint16_t *fond; uint8_t fondLog2;   // decor : 6 faces de 2^fondLog2 pixels de cote
  uint8_t taille, ambiance, deuxCotes;
};
// A placer juste apres l'inclusion d'un fichier genere (voir src/modeles.h)
#define DECRIRE_MODELE \
  static const Modele MODELE = { SOMMETS, NB_SOMMETS, TRIANGLES, NB_TRIANGLES, MATERIAUX, \
                                 FOND, FOND_LOG2, TAILLE_OBJET, AMBIANCE, DEUX_COTES }; \
  constexpr int NB_S = NB_SOMMETS;
