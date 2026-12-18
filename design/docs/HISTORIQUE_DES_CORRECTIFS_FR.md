# PreMix — historique des correctifs et décisions de design

Version intégrée : rendu « v015 » (dérivé de la version archivée v013, avec les corrections ci-dessous). Document partagé avec CompMix pour garder les deux VST **cohérents**.

## 1. Erreurs de mockup corrigées
| Sujet | Décision |
|---|---|
| Décalage des SVG fournis (cadre déplacé de 243,7 px en hauteur) | Compensé à chaque fichier |
| `VINTAGE` / `BUS` à 91 % d'échelle | 100 %, centrés sur leur bouton |
| `INPUT` à 90 % d'échelle | **100 %** (règle : tous les textes à 100 % de taille) |
| Potards `MIX` et `HIGH` trop à droite | Décalés de −50 px (x = 2575 → **2525**) ; jauges, graduations, ombres et textes suivent |
| Texte `MIX` | Strictement identique à celui de CompMix : (2501,55 ; 508,32). `HIGH` : (2492,05 ; 809,82) |

## 2. Correctifs de rendu communs aux deux VST
- **Découpes du boîtier : 3 px visibles** (écran preset, LED, boutons), noires, avec highlights (bas/droite plus marqués). Éléments encastrés sans ombre portée.
- **Ombres des potards** : −20 % de taille, fondu progressif après la moitié ; trois couches (contact, portée, pénombre).
- **Graduations des potards** : début à 15 % du rayon au-delà du potard ; distance texte↔trait mesurée sur l'encre (≈ 13 px, constante) ; numéros en Orbitron Regular ; traits plus courts et plus fins de 10 %. **Inchangées sur PreMix.**
- **Boutons** : plastique `#18181e`, bevel rond de 6 px, face plate, découpe de 3 px ; texte éteint `#9b9da0`, allumé blanc avec très léger glow.
- **Potards** : pack à 4 calques (couronne, centre, indicateur tournent ; reflet fixe) → planches de 129 images (image 64 = 0° = 50 %).
- **LED** : bleues ; POWER allumée avec halo diffus tiré de sa couleur ; DRIVE éteinte (−2,3 stops en lumière linéaire, soit un facteur 0,2 ; teinte et détails conservés).
- **VU-mètre** : bevel plat de 20 px ; graduation courbée sur l'arc (échelle uniforme + rotation rigide, aucune déformation) ; numéros +30 % ; aiguille de la largeur des traits majeurs −10 %, pivot au centre du cercle, pointe au sommet des traits majeurs, rognée à la zone d'affichage et passant derrière la forme noire ; plastique transparent (roughness 0,2).
- **Centrage des textes** : tous les textes du boîtier et des boutons sont centrés sur leur **encre** (pas sur la boîte du texte) sur l'élément auquel ils se rapportent (potard, LED, groupe de boutons ; boutons : centre de la face en x et y). Écarts mesurés sur l'image finale : 0 à 1 px (précision du pixel). Le logo « NINE HANDS | DSP » est centré sur la forme noire (écart 0,01 px).
- **Texte 100 %** : aucune échelle horizontale ; polices 24 px (petits libellés), 48 px (INPUT, OUTPUT), 20 px (boutons), 18 px (VU).

## 3. Modifications de cette version (par rapport à la v013)
- **Jauges** : arc d'**une seule couleur `#004DFE`** (le cœur plus clair, deuxième bleu, est supprimé), 12 px (grands potards) et 6 px (petits), piste `#1c1c1c` ; halo identique à celui de CompMix, tiré du bleu. Le halo et les liserés de la gorge sont conservés (le potard est conçu avec une gorge pour donner de la profondeur à la jauge).
- **Boutons : état pressé** (proposition **E « A + D »** retenue, tant que le clic est maintenu avant le relâchement) : bevel aplati (×0,55), plastique plus sombre (×0,80, reflets ×0,25, face ×0,93), ombre de la paroi de la découpe sur le haut et la gauche du bouton, texte descendu de 1 px et à mi-chemin du gris vers le blanc avec un début de halo (45 % si le bouton est éteint, 30 % s'il est allumé). Livré en deux sprites par bouton : `PressOff` / `PressOn`. Animation suggérée : fondu de 90 ms à l'appui, 170 ms au relâchement.
- **Ombre de l'aiguille** : **parallèle à l'aiguille**, décalée partout du décalage maximal (celui de la pointe, vide = 1 largeur d'aiguille), noire à 40 %, flou 0,9 px — mêmes valeurs que CompMix. (Avant : partait du pivot avec un angle.)
- **Rouge du VU `#E52323`** : bande après le zéro, ses traits, et les numéros **+1 / +2 / +3** (le « 0 » reste blanc).
- **Coins du VU** : correctif de l'artefact en diagonale (haut droit, bas gauche, bas droit) — l'occlusion du bevel sur l'écran est calculée par arête.
- **Textes du VU** : « VU » à (1462,13 ; 774,49) ; ajout de « OUTPUT » à (2073,32 ; 774,49) — Orbitron Medium 18 px, blancs.

## 4. Différences volontairement conservées entre PreMix et CompMix
| | PreMix | CompMix |
|---|---|---|
| Graduation des grands potards | −24 … +24, 13 positions / 22,5° | 0 … 100, 11 positions / 27° |
| Couleur des jauges / halo | `#004DFE` | `#FFCC61` |
| LED | bleues | champagne |
| Fond du VU | bleu sombre, halo bleu en bas | champagne clair, haut plus sombre uniforme |
| Graduation, numéros, textes du VU | blancs | noirs `#131316` |
| Aiguille | blanche | noire `#131316` |
| Reflets du verre | pleine intensité partout | atténués sur l'écran, pleine intensité sur le bevel |
| Boutons | 11 (CONSOLE ×6, TRACK/BUS, MULTI, 4X, AUTO) | 7 |

## 5. Décisions confirmées
- Le « 0 » barré d'Orbitron est conservé.
- Tous les textes à 100 % ; `VINTAGE`, `BUS`, `INPUT` corrigés.
- Ombre de l'aiguille identique à CompMix ; graduations des potards inchangées.

## 6. Points restant ouverts
- Le texte du preset sera réalisé par l'intégrateur (non dessiné dans le design).
- Sur le fond bleu très sombre, l'ombre de l'aiguille (noire à 40 %) est à peine visible : valeur identique à CompMix, à augmenter si besoin.
- Structure d'intégration dans le dépôt à ajuster par la personne qui le gère. Git LFS : proposition détaillée avec son motif dans `PULL_REQUEST.md`, à la discrétion de l'intégrateur (rien d'activé par défaut).
