# PreMix — UI design assets (3600 × 1080)

Frozen static design of the PreMix interface: layered PNG assets, rotary-knob frame sheets (129 frames), gauge sheets (101 frames),
two-state buttons and LEDs, VU base/overlay, a generated C++ layout header and *uncompiled* JUCE 7/8 example components.
See `README_FR.md` (full details, stacking order, integration) and `docs/HISTORIQUE_DES_CORRECTIFS_FR.md` (design decisions and fixes).

Quick checks (Pillow, NumPy): `python3 tools/recompose_check.py assets reference/PreMix_Final_Reference_3600x1080.png` and `python3 tools/center_check.py`.
Fonts: Orbitron (SIL OFL 1.1) — keep the upstream licence file if redistributed.
