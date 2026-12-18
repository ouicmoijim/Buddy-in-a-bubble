# Buddy in a Bubble

Afficheur 3D interactif de poche, basé sur un ESP32-C3, qui fait flotter un objet modélisé sur Blender au centre d'un décor à 360°. Grâce à son capteur de mouvement, la vue suit l'orientation du boîtier, et l'objet bascule quand on le secoue avant de revenir face à l'utilisateur.

![Le robot de démonstration vu sous quatre angles](docs/apercu.png)

*Images produites sur PC par le moteur de rendu du projet, avec l'objet et le décor de démonstration.*

## Fonctionnalités

- **Ton propre objet** : modèles `.glb` ou `.obj`, avec textures, simplifiés automatiquement si nécessaire.
- **Ton propre décor** : panorama 360° ou image normale, projeté à l'intérieur d'une sphère.
- **Convertisseur sans installation** : une page HTML avec aperçu en direct. Tout reste sur ton ordinateur.
- **Réaction au mouvement** : l'objet reste droit par rapport à la gravité, part en vrille quand on le secoue, puis revient en place.
- **Rendu en entiers** : l'ESP32-C3 n'a pas d'unité de calcul flottant, donc les boucles de dessin n'en utilisent pas.

> **État du projet** : le programme compile pour l'ESP32-C3, et le rendu comme la physique ont été testés sur PC. L'essai sur le matériel réel reste à faire.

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

1. Récupère le projet dans un dossier nommé `afficheur_3D`. L'IDE Arduino exige que le dossier porte le même nom que le fichier `.ino` :

   ```
   git clone https://github.com/ouicmoijim/Buddy-in-a-bubble.git afficheur_3D
   ```

   Si tu télécharges le ZIP, renomme le dossier extrait en `afficheur_3D`.
2. Dans l'IDE Arduino, installe la carte **esp32** (Espressif) et la bibliothèque **Adafruit ST7735 and ST7789 Library**, avec ses dépendances.
3. Ouvre `afficheur_3D.ino` et règle le menu **Outils** :
   - Carte : **ESP32C3 Dev Module**
   - USB CDC On Boot : **Enabled**
   - Partition Scheme : **Huge APP (3MB No OTA/1MB SPIFFS)**, sinon le programme est trop gros
   - Port : celui de ta carte
4. Téléverse. Si la carte n'est pas détectée, maintiens BOOT, appuie sur RESET, puis relâche BOOT.
5. Laisse le boîtier immobile une seconde au démarrage, pour la mise à zéro du gyroscope.

Le robot de démonstration doit apparaître. Si le GY-521 n'est pas détecté, le décor défile tout seul : tu peux donc tester l'écran en premier.

## Mettre ton objet et ton décor

### Depuis Blender

Fichier > Exporter > **glTF 2.0 (.glb)**, format *glTF Binary*, compression décochée.

- L'avant de l'objet doit regarder vers -Y (vue de face, pavé numérique 1). Sinon, utilise les boutons « Pivoter » du convertisseur.
- Seule la *Base Color* du Principled BSDF est utilisée, en couleur unie ou en image. Les matériaux procéduraux et les couleurs de sommets doivent d'abord être « bakés » dans une image.
- La transparence et les animations ne sont pas prises en charge.
- Pour un meilleur résultat avec un modèle lourd, réduis-le toi-même avec le modificateur Decimate.

### Dans le convertisseur

1. Ouvre `convertisseur.html` dans Chrome ou Edge.
2. Dépose ton `.glb` et ton image de décor. Un panorama 360° (2:1, par exemple 2048 × 1024) donne la vraie bulle ; une image normale est répétée en miroir tout autour.
3. Règle la taille et la lumière avec l'aperçu.
4. Clique sur **Enregistrer assets.h** et remplace `src/assets.h`.
5. Téléverse à nouveau.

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
| Écran blanc ou noir | Vérifie le câblage de DC, CS, RES et BL |
| Rouge et bleu inversés, bord décalé | `ECRAN_TYPE` : essaie `INITR_GREENTAB` ou `INITR_REDTAB` |
| Image en négatif | `ECRAN_INVERSER true` |
| Parasites à l'écran | `ECRAN_SPI_HZ 15000000` |
| Pas assez fluide | `ECRAN_SPI_HZ 40000000`, et moins de triangles dans le convertisseur |
| Trop ou pas assez de réaction | `SENSIBILITE`, `RESSORT`, `AMORTISSEMENT` |
| Le décor a dérivé de côté | Bouton **BOOT** pour recentrer |

La dérive lente de gauche à droite est normale : le GY-521 n'a pas de boussole. Le haut et le bas, eux, ne dérivent pas.

## Organisation du code

| Fichier | Rôle |
|---|---|
| `afficheur_3D.ino` | Démarrage, lecture du capteur, boucle d'affichage |
| `config.h` | Tous les réglages : broches, écran, capteur, comportement |
| `rendu.h` | Moteur de rendu du décor et de l'objet |
| `mouvement.h` | Orientation du boîtier et physique de l'objet |
| `src/assets.h` | Objet et décor, générés par le convertisseur |
| `src/types3d.h` | Format des données 3D |
| `convertisseur.html` | Conversion et aperçu des modèles et des images |
