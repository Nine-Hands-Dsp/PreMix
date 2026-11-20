# PreMix — NINE HANDS | DSP

Préampli de console VST3 (Windows et macOS), analogique et numérique, dans l'esprit de KONSOL d'Analog Obsession, avec en plus la couleur et le rendu des consoles Neve VR Legend et SSL 4000 G : six consoles (Tube, Transistor, Op-Amp, Neve VR Legend, SSL 4000 G, Digital), modes TRACK / BUS, transformateur commutable, HPF et deux correcteurs en plateau propres à chaque console.

<p align="center">
  <a href="https://github.com/Nine-Hands-Dsp/PreMix/releases/latest/download/PreMix-VST3-Windows.zip"><img alt="Télécharger pour Windows" src="https://img.shields.io/badge/%E2%AC%87%20T%C3%A9l%C3%A9charger-Windows-0078D6?style=for-the-badge"></a>
  <a href="https://github.com/Nine-Hands-Dsp/PreMix/releases/latest/download/PreMix-VST3-macOS.zip"><img alt="Télécharger pour macOS" src="https://img.shields.io/badge/%E2%AC%87%20T%C3%A9l%C3%A9charger-macOS-111111?style=for-the-badge&logo=apple&logoColor=white"></a>
  <br>
  <a href="https://github.com/Nine-Hands-Dsp/PreMix/releases/latest/download/PreMix-Notice.pdf"><img alt="Télécharger la notice (PDF)" src="https://img.shields.io/badge/%F0%9F%93%96%20Notice-PDF-919496?style=for-the-badge"></a>
  <br>
  <a href="https://github.com/Nine-Hands-Dsp/PreMix/releases/latest"><img alt="Dernière version" src="https://img.shields.io/github/v/release/Nine-Hands-Dsp/PreMix?label=derni%C3%A8re%20version&color=e8901a"></a>
</p>

## Fonctions

- **Six consoles** : TUBE (lampes, harmonique 2 franche), TRANS (classe A discrète), OP-AMP (propre jusqu'aux rails), NEVE VR (entrée à transformateur, couleur dans le grave, aigus soyeux), SSL G (amplis 5534 + VCA, harmonique 2, grave serré, correcteurs à dépassement, HPF 18 dB/oct), DIGITAL (transparente). Changement de console en fondu enchaîné, sans clic.
- **INPUT** (±24 dB) pour pousser la console, **OUTPUT** (±24 dB), **AUTO** (la sortie compense INPUT), **MIX** parallèle sans décalage de phase.
- **TRACK / BUS** : en BUS, ampli de sommation, transformateur de sortie et diaphonie entre canaux. **XFMR** : transformateur(s) en ou hors circuit (le fer sature d'abord dans le grave).
- **HPF** (Off à 400 Hz), **LOW** et **HIGH** (±12 dB) aux fréquences et aux formes de chaque console.
- VU à cadran crème rétroéclairé (entrée ou sortie d'un clic), voyant DRIVE, suréchantillonnage 4x à phase linéaire et latence entière (2x à 88,2 / 96 kHz), ADAA quand il est coupé.
- 15 presets d'usine, sauvegarde et chargement de vos presets (`Documents/Nine Hands DSP/PreMix`).
- MIDI Learn sur tous les réglages (aucun CC par défaut), fenêtre redimensionnable de 60 à 150 %, réglage Glow, anti-gel v2.

## Installation

Les boutons ci-dessus téléchargent toujours la dernière version.

- **Windows** : décompresser et copier `PreMix.vst3` dans `C:\Program Files\Common Files\VST3`.
- **macOS** : décompresser et copier `PreMix.vst3` dans `~/Library/Audio/Plug-Ins/VST3` (le plugin est signé ad hoc ; au premier lancement, autoriser si besoin dans Réglages Système > Confidentialité et sécurité).

Dans Reaper, le plugin apparaît sous le nom **PreMix (NINE HANDS | DSP)**.

## Compilation

JUCE 8.0.15 (récupéré par CMake) :

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

`tools/render` compile le moteur et l'interface sous Linux : il mesure les harmoniques de chaque console, la réponse en fréquence, les correcteurs, la diaphonie du bus et l'absence de clic au changement de console, puis exporte des captures. `tools/manual.py` construit la notice.

## Historique

| Version | Changements |
|---|---|
| 1.0.4 | Menu Plugin size : sous-menu « Default size » pour choisir la taille d'ouverture des nouvelles fenêtres (60 / 75 / 100 %, commune à toutes les instances) ; ligne d'état sans scintillement (son opacité oscillait entre 100 et 89 % à chaque image) ; chiffres à chasse fixe, le texte ne bouge plus quand une valeur change. |
| 1.0.0 | Première version : six consoles (Tube, Transistor, Op-Amp, Neve VR Legend, SSL 4000 G, Digital), TRACK / BUS, XFMR, HPF, LOW / HIGH, MIX, AUTO GAIN, suréchantillonnage 4x, presets, MIDI Learn, anti-gel v2. |
| 1.0.1 | Nouveau potard de la série rack (alu anodisé noir, anneau lumineux, valeur en pastille). |
| 1.0.2 | Moteur audio revu : MIX et POWER exactement en phase (latence entière, plus de filtrage en peigne dans l'aigu en parallèle), transformateur à flux (distorsion en 1 / f² comme un vrai fer), liaison anti-continu avant le fer, anticrénelage ADAA sans suréchantillonnage (+14 à +20 dB de propreté), suréchantillonnage adapté à la fréquence du projet, tanh rapide de précision (-148 dB) : environ 30 % de processeur en moins. |
| 1.0.3 | Façade plus réaliste : lumière à 45° venant du haut à gauche, ombres portées (contact + ombre longue) et occlusion ambiante autour de chaque élément, contrastes renforcés ; couche fixe mise en cache à la résolution de l'écran. |
