# PreMix - historique des modifications

## 1.2.1 (25 déc. 2026)
- Une taille de fenêtre changée à la main (menu Plugin Size ou coin tiré à la souris) vaut tant que la session est ouverte, même si la fenêtre est fermée puis rouverte. Elle n'est plus enregistrée : à la réouverture du projet, la fenêtre est à la taille par défaut.

## 1.2.0 (25 déc. 2026)
- La fenêtre s'ouvre tout de suite à la bonne taille : la taille par défaut choisie, jamais une autre avant.
- Une taille changée dans une fenêtre (menu Plugin Size ou coin tiré à la souris) est gardée, à la taille exacte, et enregistrée avec le projet.
- Default Size : une taille par défaut pour ce plugin (This Plugin) ou pour tous les plugins NINE HANDS | DSP (All My Plugins). Le dernier choix gagne : il s'applique à toutes les fenêtres, dans tous les projets.
- Un preset rappelé ou une annulation ne change jamais la taille d'une fenêtre.

## 1.1.6 (25 déc. 2026)
- Barre de presets : les flèches ◀ ▶ restent toujours affichées, même pendant un réglage, et un clic agit aussi à ce moment-là.
- Le menu des presets s'ouvre centré sur la barre.
- L'écran des presets n'est plus jamais vide.
- Taille par défaut de la fenêtre : elle est gardée dans tous les cas (projet rouvert, chaîne ou preset rappelé), et les fenêtres déjà ouvertes la suivent.
- Menus communs avec une majuscule à chaque mot.

## 1.1.5 (20 déc. 2026)
- Nom de fabricant « Nine Hands DSP » au lieu de « NINE HANDS | DSP » : REAPER range désormais le plugin dans le dossier « Nine Hands DSP » (il coupait l'ancien nom au « | » et affichait « NINE HANDS »). Les projets existants retrouvent le plugin normalement.

## 1.1.4 (18 déc. 2026)
- Façade v015 : Panel corrigé (MIX et HIGH décalés de 50 px vers la gauche, potards, jauges et zones de clic suivent), nouvelles images des 11 boutons, VU_Base (zone rouge #E52323, libellés VU / OUTPUT) et VU_Overlay (coins corrigés) ; PreMixLayout.h et layout.json du pack ; LED_Blue_* renommées LED_On / LED_Off.
- Boutons : état pressé du design (PressOff / PressOn) tant que le clic est maintenu, fondu 90 ms à l'appui, 170 ms au relâchement ; action au relâchement, glisser hors du bouton annule.
- Jauges : arc d'une seule couleur #004DFE (le liseré clair est supprimé), cœur 12 px / 6 px, halo reproduit pixel par pixel d'après les planches Gauge_*_Values.
- Aiguille : ombre parallèle (même capsule décalée du décalage de la pointe), noire à 40 %, flou 0,9 px ; pied de l'aiguille masqué sous la forme noire du logo à toutes les échelles.
- VU : libellé « INPUT » (Orbitron Medium 18, centré sur l'encre de OUTPUT, sur une pièce du cadran sans texte) quand le VU mesure l'entrée.
- Potards : plus de flou de mouvement (règle du 18 déc. 2026), calques toujours solidaires au même angle.
- Dossier design/ : pack v015 (en-têtes JUCE, docs, outils, mockups SVG, référence) sans les planches d'images (non utilisées par le plugin).

## 1.1.3 (10 déc. 2026)
- LED du pack : LED_Blue_On / LED_Blue_Off (assombrie de 2,3 IL) et LED_Halo (halo bleu diffus centré sur la LED) ; PreMixLayout.h et layout.json du pack (positions du halo) ; LED_Blue.png retiré. Halo sous la LED, dosé par Glow intensity ; la LED elle-même jamais dosée ; fondus POWER / DRIVE conservés.
- VU : mesure par totaux d'énergie (moyenne quadratique exacte entre deux images, quelle que soit la taille des buffers) : l'ancien calcul lisait jusqu'à +3 VU trop haut sur les basses avec des buffers de 32 échantillons (+0,8 VU à 1 kHz). Étalonnage mesuré : 0,0 VU (±0,07) de 40 Hz à 10 kHz, buffers 32 à 2048.
- Aiguille : ballistique de VU normalisée (second ordre sur la tension, 99 % en 300 ms, dépassement 1,4 %), intégrée par pas de 1 ms sur le temps réel ; nouveau fichier PmVu.h.
- Audio : bascule du bouton 4X sans clic (fondu de sortie 8 ms, changement de latence, fondu d'entrée 30 ms ; l'ancien changement coupait le son net).
- Contrôles audio ajoutés à tools/render : POWER coupé = original retardé (écart nul), clics aux bascules (POWER, 4X, AUTO, MULTI, TRACK/BUS, console, MIX), indépendance à la taille des blocs (1, 17, 512), mono, 44,1 à 192 kHz (latence annoncée = mesurée).
- Jauges des potards : arc actif en bleu #004DFE (liseré #2163FE).

## 1.1.2 (8 déc. 2026)
- Plugin size : 60 % / 75 % / 100 % (cette fenêtre seulement), séparateur, sous-menu « Default size (new windows) » 60 / 75 / 100 %.
- Taille par défaut commune à toutes les fenêtres, enregistrée dans %APPDATA%\Nine Hands DSP\PreMix\settings.xml (attribut defaultSize) ; les fenêtres qui la suivent s'y alignent (lecture toutes les 2 s dans le timer, jamais dans paint) ; une fenêtre réglée à la main garde sa taille ; choisir une taille par défaut remet l'instance sur « suit la taille par défaut ».
- Outil tools/render : dump de l'arbre du menu et rendu des sous-menus de taille.

## 1.1.1 (8 déc. 2026)
- Réduction des images du design remplacée par un Lanczos 3 séparable (prémultiplié, borné) : textes gravés des boutons, inscriptions de la façade, chiffres du VU et calques des potards nets à 60, 75, 100 et 150 %.
- Façade, boutons, LED et verre du VU posés pixel pour pixel à la résolution physique de l'écran (plus de second rééchantillonnage aux positions à virgule).
- Outil tools/render : capture supplémentaire à 100 % (PreMix_100.png).

## 1.1.0 (8 déc. 2026)
- Nouvelle façade d'après le pack : Panel, écran de presets, VU_Base / VU_Overlay, 11 boutons On/Off (TUBE, TRANS, OP-AMP, VINTAGE, CRISP, DIGITAL, TRACK, BUS, MULTI = transformateur, 4X = suréchantillonnage, AUTO), LED bleues POWER et DRIVE (état éteint généré), polices Orbitron.
- Aiguille du VU dessinée en vectoriel (pivot, longueur, largeur et ombre à 45° du pack), rognée au cadran ; clic sur le VU = entrée / sortie.
- Potards à calques du pack (couronne + centre qui tournent, reflet fixe, index qui tourne) avec flou de mouvement, et arc de valeur bleu vectoriel (halo, coeur #1679db, liseré #2d90e3). Pas de planches d'images (mémoire économisée).
- Façade fixe composée une fois en 3600 x 1080 puis réduite sans perte à la résolution de l'écran ; aucun agrandissement.
- Anti-scintillement : le VU et les LED ne bougent pas quand la ligne d'état s'affiche, deux dessins successifs identiques, preset chargé par les flèches = nom affiché sans étoile ni ligne d'état ; un réglage affiche la valeur et met l'étoile après le nom.
- Changement de preset : chaque paramètre réglé directement à sa valeur finale (compteur presetSerial).
- Fichiers : PmKnob.h et PreMixLayout.h ajoutés, NhRackKnob.h supprimé ; outil tools/render mis à jour (captures et tests anti-scintillement).

## 1.0.4 (30 nov. 2026)
- Taille de la fenetre : a chaque ouverture d'un projet, d'une chaine ou d'un preset, la fenetre s'ouvre a la taille par defaut choisie (clic droit > Plugin size > Default size). Une taille choisie pour une seule fenetre reste valable jusqu'a la fermeture de REAPER.

