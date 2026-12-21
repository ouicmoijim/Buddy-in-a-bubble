// Modeles embarques. Secoue longtemps, l'afficheur passe au suivant dans cet
// ordre, puis revient au premier.
//
// Pour ajouter un modele :
//   1. enregistre son fichier depuis convertisseur.html dans src/modeles/,
//      par exemple src/modeles/robot.h ;
//   2. copie un des blocs "namespace" ci-dessous, avec le nom et le fichier ;
//   3. ajoute ce nom a LISTE_MODELES.
#pragma once
#include "types3d.h"

namespace rei {
#include "modeles/rei.h"
DECRIRE_MODELE
}
#include "modeles/fin.h"

namespace teto {
#include "modeles/teto.h"
DECRIRE_MODELE
}
#include "modeles/fin.h"

namespace chat {
#include "modeles/chat.h"
DECRIRE_MODELE
}
#include "modeles/fin.h"

#define LISTE_MODELES(X) X(rei) X(teto) X(chat)

#define MODELE_PTR(n) &n::MODELE,
#define MODELE_NB(n) n::NB_S,
static const Modele *const MODELES[] = { LISTE_MODELES(MODELE_PTR) };
static const int NB_MODELES = sizeof(MODELES) / sizeof(MODELES[0]);
constexpr int NB_SOMMETS_MODELES[] = { LISTE_MODELES(MODELE_NB) };
constexpr int maxSommets() {
  int m = 0;
  for (int n : NB_SOMMETS_MODELES) if (n > m) m = n;
  return m;
}
static const int MAX_SOMMETS = maxSommets();   // taille du tampon de projection
