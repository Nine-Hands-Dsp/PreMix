# PreMix — design figé (3600 × 1080 px) : calques, sprites et exemple JUCE

Tout est à l'échelle 1:1 du mockup, **3600 × 1080 px**. Lumière : haut-gauche, 45°. Contenu :

| Dossier | Contenu |
|---|---|
| `assets/` | PNG RGBA (calques, sprites, planches) + `layout.json` (positions, tailles, paramètres) |
| `reference/` | Rendu final de référence (état par défaut) |
| `juce/` | `PreMixLayout.h` (généré), `PreMixUI.h` (composants d'exemple), `PluginEditorExample.h`, `PreMixAssets.cmake` |
| `fonts/` | Orbitron Regular / Medium / Bold (SIL OFL 1.1) |
| `tools/` | `recompose_check.py` (fidélité), `center_check.py` (centrage des textes), scripts de génération |
| `source_mockups/` | SVG de mockup, texture d'alu, pack de potard d'origine |
| `docs/` | `HISTORIQUE_DES_CORRECTIFS_FR.md` |

## Ordre d'empilement (bas → haut)
1. `Panel.png` — fond complet statique (alu, textes, graduations, logo, ombres des potards, découpes avec highlights).
2. `Knob_Big_380_Frames.png` (INPUT, OUTPUT) / `Knob_Small_190_Frames.png` (HPF, LOW, MIX, HIGH) — planches de 129 images (11 × 12), −135° → +135°, **image = round(valeur × 128)**, image 64 = 0° = 50 %.
2b. `Gauge_*_Track.png` puis `Gauge_*_Values.png` — piste fixe, puis planche de 101 images (11 × 10), image 50 par défaut. `Big` (INPUT, OUTPUT), `SmallA` (HPF, MIX), `SmallB` (LOW, HIGH).
3. `Preset_Screen.png` — écran noir brillant (le texte du preset n'est pas dans le design).
4. `LED_Halo.png` (si allumée) puis `LED_On.png` / `LED_Off.png` — POWER allumée, DRIVE éteinte par défaut.
5. `Btn_<NOM>_Off.png` / `Btn_<NOM>_On.png` + `Btn_<NOM>_PressOff.png` / `Btn_<NOM>_PressOn.png` (état **pressé**, tant que le clic est maintenu avant relâchement : enfoncé dans le boîtier, texte descendu de 1 px, mi-chemin gris → blanc avec début de halo ; `PressOff` si le bouton est éteint, `PressOn` s'il est allumé)\2TUBE, TRANS, OP_AMP, NEVE_VR, SSL_G, DIGITAL, TRACK, BUS, MULTI, 4X, AUTO. Allumés par défaut : **TUBE, TRACK, 4X, AUTO**. Groupes exclusifs : CONSOLE (TUBE → DIGITAL) et MODE (TRACK / BUS).
6. `VU_Base.png` — bevel + cadran (graduation blanche et rouge, « VU », « OUTPUT »).
7. Aiguille + ombre — **dessinées en code** (`PreMixUI.h`) : pivot (1800 ; 853,31), largeur 2,94 px, blanche, pointe au rayon ≈ 493 px, ombre parallèle décalée (noire 40 %), rognage à la zone 1370, 290, 860 × 500.
8. `VU_Overlay.png` — forme noire + logo, occlusion, reflets du verre.

## Intégration JUCE
1. CMake : `include(design/juce/PreMixAssets.cmake)` puis `target_link_libraries(<cible> PRIVATE PreMixDesignAssets)` (Projucer : ajouter `assets/` et `fonts/` en ressources binaires).
2. `PreMix::PreMixContent` (3600 × 1080) assemble tout ; `PreMixEditorExample` le met à l'échelle (`setTransform`).
3. Liaisons : `content.knobs[i]` (ordre INPUT, OUTPUT, HPF, LOW, MIX, HIGH), `content.buttons[i]` (ordre de `kButtons`, groupes radio), `content.leds[i]`, `content.vu.setVu(valeurVU)`.
Le code JUCE est un **exemple non compilé** (JUCE 7/8).

## Fidélité
`python3 design/tools/recompose_check.py design/assets design/reference/PreMix_Final_Reference_3600x1080.png` recompose les calques par défaut :
écart moyen 0,05 / 255, maximum 12 / 255 (traits blancs de la graduation du VU sous le reflet du verre, exporté en alpha « over »).
`python3 design/tools/center_check.py` mesure le centrage des textes sur le rendu : écarts de 0 à 1 px (précision du pixel).

## Git LFS (proposition)
Proposition détaillée, avec son motif et ses compromis, dans `PULL_REQUEST.md` (section « Proposition : Git LFS ») et dans `.gitattributes` (lignes commentées). Rien n'est activé par défaut : l'intégrateur décide.

## Limites
Pas de texte de preset (à réaliser par l'intégrateur) ; ombre de l'aiguille définie à 0 VU (en code, décalage borné pour les angles très à gauche) ;
planches de potards volumineuses (4180 × 4560 px au maximum, sous la limite de 8192 px des textures GL).
`VU_Needle_Default_Check.png` n'est qu'une couche de contrôle (aiguille + ombre à 0 VU) utilisée par `recompose_check.py` : ne pas l'utiliser dans le plugin.
