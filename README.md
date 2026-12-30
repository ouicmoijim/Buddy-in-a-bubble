# Buddy in a Bubble

Afficheur 3D interactif de poche, basé sur un ESP32-C3, qui fait flotter un personnage 3D au centre d'un décor à 360°. Grâce à son capteur de mouvement, la vue suit l'orientation du boîtier, et le personnage flotte librement. Quand on le secoue, il rebondit contre les parois de la bulle ; secoué plusieurs fois de suite, il pique une crise. Secoué longtemps, il se retourne vers toi, puis laisse la place au personnage suivant.

![Monsieur Le Chat vu sous quatre angles](docs/apercu.png)

*Images produites sur PC par le moteur de rendu du projet, avec Monsieur Le Chat et son décor.*

## Fonctionnalités

- **Ton propre personnage** : modèles `.glb` (depuis Blender, par exemple) ou `.obj`, avec textures, simplifiés automatiquement si nécessaire.
- **Ton propre décor** : panorama 360° ou image normale, projeté tout autour de la bulle.
- **Convertisseur sans installation** : une page HTML avec aperçu en direct. Tout reste sur ton ordinateur.
- **Réaction au mouvement** : le personnage a de l'inertie. Quand on bouge le boîtier, il reste sur place et part à l'opposé, dans le sens et avec la force du mouvement. Secoué, il rebondit contre la paroi de la bulle, puis revient au centre. Si on fait tourner le boîtier, la bulle l'entraîne peu à peu et il continue de tourner sur sa lancée.
- **Colère** : chaque secousse l'énerve, d'autant plus qu'elle est forte. Rien ne se voit au début, mais au bout de quelques secousses rapprochées (environ 4 bonnes secousses, moins si elles sont violentes), il pique une crise : il vrille, tremble et se cogne partout pendant 2,5 secondes. Laissé tranquille quelques secondes, il oublie sa colère.
- **Regard** : au démarrage, il se tourne vers toi. Secoué sans arrêt pendant 3 secondes, il se retourne aussi vers toi et te fixe 2 secondes, même si tu continues. Une pause de plus de 0,7 seconde remet le compte à zéro.
- **Plusieurs mondes** : trois personnages sont embarqués, chacun avec son décor. Toujours secoué à 7 secondes, on passe au suivant : Rei, puis Teto, puis Monsieur Le Chat, puis de nouveau Rei. Le nouveau venu apparaît calme, au centre, et te regarde. Au démarrage, c'est toujours Rei.
- **Rendu en entiers** : l'ESP32-C3 n'a pas d'unité de calcul flottant, donc les boucles de dessin n'en utilisent pas.

## Matériel

- Une carte ESP32-C3 avec 4 Mo de flash
- Un module GY-521 (MPU6050)
- Un écran TFT couleur 1.8" 128 × 160, contrôleur ST7735

## Câblage

Les broches **SDA et SCK de l'écran** sont du SPI. Ne les relie pas à celles du GY-521, malgré le nom identique.

| Écran | ESP32-C3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCK | GPIO 4 |
| SDA | GPIO 6 |
| DC (ou A0, ou RS) | GPIO 5 |
| CS | GPIO 7 |
| RES | GPIO 10 |
| BL | GPIO 3 |

| GY-521 | ESP32-C3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 0 |
| SCL | GPIO 1 |

La broche **DC est indispensable** : elle est parfois marquée A0 ou RS. Pour utiliser d'autres broches, change leur numéro dans [`config.h`](config.h).

## Installation

1. Récupère le projet. L'IDE Arduino exige que le dossier porte le même nom que le fichier `.ino`, ici `Buddy-in-a-bubble` :

   ```
   git clone https://github.com/ouicmoijim/Buddy-in-a-bubble.git
   ```

   Si tu télécharges le ZIP, le dossier extrait s'appelle `Buddy-in-a-bubble-main` : renomme-le en `Buddy-in-a-bubble`.
2. Dans l'IDE Arduino, installe la carte **esp32** (Espressif) et la bibliothèque **Adafruit ST7735 and ST7789 Library**, avec ses dépendances.
3. Ouvre `Buddy-in-a-bubble.ino` et règle le menu **Outils** :
   - Carte : **ESP32C3 Dev Module**
   - USB CDC On Boot : **Enabled**
   - Partition Scheme : **Custom**. Le fichier `partitions.csv` du projet est alors utilisé : il donne 3,9 Mo au programme, assez pour plusieurs modèles et leurs décors. Avec ce choix, l'IDE ne vérifie plus la taille : le programme doit rester sous 4 128 768 octets (il en fait environ 3,3 millions avec les trois modèles).
   - Port : celui de ta carte
4. Téléverse. Si la carte n'est pas détectée, maintiens BOOT, appuie sur RESET, puis relâche BOOT.
5. Laisse le boîtier immobile une seconde au démarrage, pour la mise à zéro du gyroscope. Ensuite, il se recale tout seul chaque fois que le boîtier reste posé.

Rei doit apparaître. Si le GY-521 n'est pas détecté, le décor défile tout seul et le moniteur série l'indique : tu peux donc tester l'écran en premier.

## Mettre ton objet et ton décor

### Depuis Blender

Fichier > Exporter > **glTF 2.0 (.glb)** :

- Format : *glTF Binary*, pour que les textures soient incluses dans le fichier. Compression décochée.
- *Data > Mesh* : coche **Apply Modifiers**. Sinon, les modificateurs comme Mirror ou Solidify sont ignorés, et il peut manquer la moitié du personnage.
- Si ton personnage a un squelette et que tu veux garder sa pose, décoche *Data > Armature > Use Rest Position*, ou décoche *Skinning* pour figer la pose dans le maillage.

Autres points :

- L'avant de l'objet doit regarder vers -Y (vue de face, pavé numérique 1). Sinon, utilise les boutons « Pivoter » du convertisseur.
- Seule la *Base Color* du Principled BSDF est utilisée, en couleur unie ou en image. Les matériaux procéduraux et les couleurs de sommets doivent d'abord être « bakés » dans une image.
- La transparence et les animations ne sont pas prises en charge.
- Pour un meilleur résultat avec un modèle lourd, réduis-le toi-même avec le modificateur Decimate.

### Dans le convertisseur

1. Ouvre `convertisseur.html` dans Chrome ou Edge.
2. Dépose ton `.glb` et ton image de décor. Un panorama 360° (2:1, par exemple 2048 × 1024) donne la vraie bulle ; une image normale est répétée en miroir tout autour. Pour une image normale, les boutons « Raccord en haut » et « Raccord en bas » choisissent comment elle se prolonge vers le ciel et le sol : *Fondu* (vers la couleur de son bord), *Couleur* (vers une couleur au choix), *Miroir* (reflet de l'image) ou *Étirer* (l'image va jusqu'au pôle).
3. Règle la taille et la lumière avec l'aperçu.
4. Clique sur **Enregistrer assets.h**.
5. Remplace un des modèles actuels : enregistre le fichier dans `src/modeles/` sous le nom de celui que tu veux remplacer (`rei.h`, `teto.h` ou `chat.h`), en écrasant l'ancien.
6. Téléverse à nouveau.

Pour **ajouter** un modèle au lieu d'en remplacer un, enregistre-le sous un nouveau nom, par exemple `src/modeles/robot.h`. Ajoute-le ensuite dans `src/modeles.h` : copie un des blocs `namespace` en changeant le nom et le fichier, puis ajoute ce nom à `LISTE_MODELES`. L'ordre de cette liste est celui dans lequel on passe d'un modèle à l'autre. Pour retirer un modèle, enlève son bloc et son nom.

Chaque modèle et son décor prennent environ 1 Mo, dont 768 Ko pour le décor ; le convertisseur affiche la taille exacte. Tous les modèles réunis doivent tenir dans environ 3,5 Mo. Les trois modèles actuels en occupent déjà la plus grande partie : pour en ajouter un quatrième, retires-en un. Passer les textures en 128 × 128 dans le convertisseur fait un peu de place, mais pas celle du décor.

### Modèles fournis

Les trois modèles embarqués sont dans `src/modeles/`.

| Modèle | Source |
|---|---|
| Rei Ayanami | [Rei Plush (Neon Genesis Evangelion)](https://sketchfab.com/3d-models/rei-plush-neon-genesis-evangelion-e1f655cae06849e4a4c3c71ffdbfa93c), sur Sketchfab |
| Kasane Teto | [Kasane Teto Fatass Plush](https://sketchfab.com/3d-models/kasane-teto-fatass-plush-bd8157eb42a04161b2628e58dfd2a852), sur Sketchfab |
| Monsieur Le Chat | Fait sur Blender |

Rei et Teto appartiennent à leurs auteurs : consulte leur page Sketchfab pour les conditions d'utilisation.

## Régler le sens du capteur

Par défaut, le GY-521 est monté à plat derrière l'écran, composants du même côté que l'image, flèche X vers la droite et flèche Y vers le haut. Sinon, ouvre le moniteur série (115200 bauds) et vérifie :

| Position du boîtier | Doit afficher |
|---|---|
| Debout, image droite | `haut` ≈ +1.0 |
| À plat, écran vers le plafond | `vers toi` ≈ +1.0 |
| Posé sur le côté gauche de l'image | `droite` ≈ +1.0 |

Si une ligne est fausse, corrige `AXE_DROITE`, `AXE_HAUT` et `AXE_VERS_TOI` dans `config.h`. Une combinaison impossible est refusée à la compilation.

## Dépannage

| Problème | Solution |
|---|---|
| « Sketch too big » ou « text section exceeds available space » | Partition Scheme : **Custom** (voir Installation) |
| Écran blanc ou noir | Vérifie le câblage de DC, CS, RES et BL |
| Rouge et bleu inversés, bord décalé | `ECRAN_TYPE` : essaie `INITR_GREENTAB` ou `INITR_REDTAB` |
| Image en négatif | `ECRAN_INVERSER true` |
| Parasites à l'écran | `ECRAN_SPI_HZ 15000000` |
| Pas assez fluide | `ECRAN_SPI_HZ 40000000`, et moins de triangles dans le convertisseur |
| Des parties du personnage disparaissent | Dans le convertisseur, coche « Afficher les deux côtés des faces » |
| Personnage sans texture | Exporte en *glTF Binary* et vérifie que l'image est branchée sur la *Base Color* |
| Trop ou pas assez de réaction | `INERTIE`, `SENSIBILITE`, `SEUIL_SECOUSSE` |
| Tourne trop ou pas assez longtemps sur sa lancée | `FREIN_FLOTTE`, `ENTRAINEMENT` |
| Rebondit trop ou pas assez | `REBOND`, `RAYON_BULLE`, `GRAVITE_BULLE`, `DUREE_REBONDS`, `RETOUR_CENTRE` |
| Pique sa crise trop vite ou jamais | `SECOUSSES_CRISE`, `COLERE_OUBLI`, `DUREE_CRISE`, `TREMBLEMENT_PX` |
| Se retourne vers toi trop tôt ou trop tard quand on le secoue | `DUREE_AGACEMENT`, `PAUSE_SECOUSSES` |
| Change de personnage trop tôt ou trop tard | `DUREE_CHANGEMENT`, `PAUSE_SECOUSSES` |
| Se tourne vers toi trop lentement, trop vite, ou te fixe trop peu longtemps | `RESSORT`, `AMORTISSEMENT`, `DUREE_REGARD` |
| Le décor a dérivé de côté | Bouton **BOOT** pour recentrer |

La dérive lente de gauche à droite est normale : le GY-521 n'a pas de boussole. Le haut et le bas, eux, ne dérivent pas.

## Organisation du code

| Fichier | Rôle |
|---|---|
| `Buddy-in-a-bubble.ino` | Démarrage, lecture du capteur, boucle d'affichage |
| `config.h` | Tous les réglages : broches, écran, capteur, comportement |
| `rendu.h` | Moteur de rendu du décor et de l'objet |
| `mouvement.h` | Orientation du boîtier et physique de l'objet |
| `src/modeles.h` | Liste des modèles embarqués, dans l'ordre de passage |
| `src/modeles/` | Objets et décors générés par le convertisseur (`rei.h`, `teto.h`, `chat.h`), plus deux petits fichiers techniques (`fin.h`, `types3d.h`) à ne pas supprimer |
| `src/types3d.h` | Format des données 3D |
| `partitions.csv` | Découpage de la flash : 3,9 Mo pour le programme |
| `convertisseur.html` | Conversion et aperçu des modèles et des images |
| `docs/apercu.png` | Image d'aperçu de ce README |

## Mon site

Tu peux secouer Monsieur Le Chat dans ton navigateur sur [mon site](https://jimtrepaniermartel.ocmj.workers.dev/projets/electronique/#buddy-in-a-bubble), avec mes autres projets.
