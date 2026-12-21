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
#define AXE_DROITE  -2     // vers la droite de l'image
#define AXE_HAUT     1     // vers le haut de l'image
#define AXE_VERS_TOI 3     // sort de l'ecran, vers le spectateur

// ---------- Comportement de l'objet ----------
// L'objet a de l'inertie : quand le boitier bouge, il reste sur place et part
// donc a l'oppose a l'ecran, dans le sens et avec la force du mouvement. Une
// secousse le libere : il rebondit contre la paroi de la bulle, puis revient au centre.
#define RESSORT          80.0f  // au demarrage, vitesse a laquelle il se tourne vers toi
#define AMORTISSEMENT    15.0f  // freinage pendant qu'il se tourne (plus petit = oscille plus)
#define DUREE_REGARD      2.0f  // secondes pendant lesquelles il se tourne vers toi
#define DUREE_AGACEMENT   3.0f  // secoue sans arret pendant ce temps (s), il se retourne vers toi
#define DUREE_CHANGEMENT  7.0f  // secoue sans arret pendant ce temps (s), on passe au modele suivant
#define PAUSE_SECOUSSES   0.7f  // une pause plus longue (s) remet ces comptes a zero
#define FREIN_FLOTTE      0.3f  // freinage de sa rotation (plus petit = tourne plus longtemps sur sa lancee)
#define ENTRAINEMENT      0.5f  // la bulle qui tourne l'entraine (0 = jamais, plus grand = suit plus vite)
#define SENSIBILITE       5.0f  // reaction aux mouvements et secousses
#define SEUIL_SECOUSSE    1.6f  // en g, au-dela il est libere et rebondit
#define SUIVI_INCLINAISON 0.4f  // 0 = toujours vertical, 1 = toujours de face
#define FLOTTEMENT_PX     2.5f  // amplitude du flottement au repos

// ---------- Rebonds dans la bulle ----------
#define RAYON_BULLE      25.0f  // pixels que l'objet parcourt avant de toucher la paroi
#define INERTIE         900.0f  // echelle du mouvement : 900 = 2,5 cm de mouvement l'amene contre la paroi
#define RETOUR_CENTRE    40.0f  // force qui le ramene au centre (plus petit = plus mou)
#define REBOND           0.75f  // 0 = s'ecrase contre la paroi, 1 = rebondit sans perte
#define GRAVITE_BULLE   150.0f  // pendant les rebonds, il retombe vers le bas de la bulle
#define DUREE_REBONDS     1.5f  // secondes de rebonds avant de revenir au centre

// ---------- Colere ----------
// Chaque secousse l'enerve un peu plus. A la SECOUSSES_CRISE-ieme secousse
// rapprochee, il pique une crise : il tremble et se cogne partout pendant
// DUREE_CRISE secondes.
#define SECOUSSES_CRISE   4     // nombre de secousses pour declencher la crise
#define COLERE_OUBLI      6.0f  // secondes de calme pour oublier toute sa colere
#define DUREE_CRISE       2.5f  // duree de la crise, en secondes
#define TREMBLEMENT_PX    2.0f  // amplitude du tremblement de rage

// ---------- Camera ----------
#define FOCALE  150   // plus petit = decor plus large

// true : affiche images/s et axes du capteur dans le moniteur serie
#define INFOS_SERIE true
