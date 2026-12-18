// GÉNÉRÉ depuis Assets/layout.json — ne pas éditer à la main.
#pragma once

namespace PreMix
{

constexpr int kDesignWidth  = 3600;
constexpr int kDesignHeight = 1080;

struct KnobSpec { const char* name; float cx, cy; int spriteX, spriteY, spriteSize; const char* frames;
                  int frameCount, frameCols, defaultFrame;
                  const char* gaugeTrack; const char* gaugeValues; int gaugeX, gaugeY, gaugeFrame; };
inline constexpr KnobSpec kKnobs[] = {
    { "INPUT", 600.0f, 461.0f, 410, 271, 380, "Knob_Big_380_Frames.png", 129, 11, 64, "Gauge_Big_Track.png", "Gauge_Big_Values.png", 393, 254, 414 },
    { "OUTPUT", 3000.0f, 461.0f, 2810, 271, 380, "Knob_Big_380_Frames.png", 129, 11, 64, "Gauge_Big_Track.png", "Gauge_Big_Values.png", 2793, 254, 414 },
    { "HPF", 1075.0f, 365.46f, 980, 270, 190, "Knob_Small_190_Frames.png", 129, 11, 64, "Gauge_SmallA_Track.png", "Gauge_SmallA_Values.png", 966, 256, 218 },
    { "LOW", 1075.0f, 666.91f, 980, 572, 190, "Knob_Small_190_Frames.png", 129, 11, 64, "Gauge_SmallB_Track.png", "Gauge_SmallB_Values.png", 966, 557, 218 },
    { "MIX", 2575.0f, 365.46f, 2480, 270, 190, "Knob_Small_190_Frames.png", 129, 11, 64, "Gauge_SmallA_Track.png", "Gauge_SmallA_Values.png", 2466, 256, 218 },
    { "HIGH", 2575.0f, 666.91f, 2480, 572, 190, "Knob_Small_190_Frames.png", 129, 11, 64, "Gauge_SmallB_Track.png", "Gauge_SmallB_Values.png", 2466, 557, 218 },
};

struct ButtonSpec { const char* label; int x, y, w, h; float faceX, faceY; const char* off; const char* on; bool defaultOn; int radioGroup; };
// radioGroup : 0 = bouton indépendant ; 1 = TRACK/BUS ; 2 = CONSOLE (TUBE, TRANS, OP-AMP, VINTAGE, CRISP, DIGITAL)
inline constexpr ButtonSpec kButtons[] = {
    { "TUBE", 1342, 876, 162, 88, 1356.0f, 890.0f, "Btn_TUBE_Off.png", "Btn_TUBE_On.png", true, 2 },
    { "TRANS", 1493, 876, 162, 88, 1507.0f, 890.0f, "Btn_TRANS_Off.png", "Btn_TRANS_On.png", false, 2 },
    { "OP-AMP", 1644, 876, 162, 88, 1658.0f, 890.0f, "Btn_OP_AMP_Off.png", "Btn_OP_AMP_On.png", false, 2 },
    { "VINTAGE", 1795, 876, 162, 88, 1809.0f, 890.0f, "Btn_VINTAGE_Off.png", "Btn_VINTAGE_On.png", false, 2 },
    { "TRACK", 3194, 678, 162, 88, 3208.0f, 692.5f, "Btn_TRACK_Off.png", "Btn_TRACK_On.png", true, 1 },
    { "BUS", 3345, 678, 162, 88, 3359.0f, 692.5f, "Btn_BUS_Off.png", "Btn_BUS_On.png", false, 1 },
    { "CRISP", 1946, 876, 162, 88, 1960.0f, 890.0f, "Btn_CRISP_Off.png", "Btn_CRISP_On.png", false, 2 },
    { "DIGITAL", 2097, 876, 162, 88, 2111.0f, 890.0f, "Btn_DIGITAL_Off.png", "Btn_DIGITAL_On.png", false, 2 },
    { "MULTI", 3269, 876, 162, 88, 3283.5f, 890.0f, "Btn_MULTI_Off.png", "Btn_MULTI_On.png", false, 0 },
    { "4X", 169, 876, 162, 88, 183.5f, 890.0f, "Btn_4X_Off.png", "Btn_4X_On.png", true, 0 },
    { "AUTO", 169, 678, 162, 88, 183.5f, 692.5f, "Btn_AUTO_Off.png", "Btn_AUTO_On.png", true, 0 },
};

struct SpriteSpec { const char* file; int x, y, w, h; };
inline constexpr SpriteSpec kPanel        = { "Panel.png", 0, 0, 3600, 1080 };
inline constexpr SpriteSpec kPresetScreen = { "Preset_Screen.png", 1353, 100, 894, 70 };
struct LedSpec { const char* name; int x, y, w, h; const char* on; const char* off; bool defaultOn;
                 const char* halo; int haloX, haloY, haloW, haloH; };
inline constexpr LedSpec kLeds[] = {
    { "POWER", 220, 262, 60, 60, "LED_Blue_On.png", "LED_Blue_Off.png", true, "LED_Halo.png", 150, 192, 200, 200 },
    { "DRIVE", 3320, 262, 60, 60, "LED_Blue_On.png", "LED_Blue_Off.png", false, "LED_Halo.png", 3250, 192, 200, 200 },
};

// ---------------- VU-mètre ----------------
inline constexpr SpriteSpec kVuBase    = { "VU_Base.png", 1330, 250, 940, 580 };
inline constexpr SpriteSpec kVuOverlay = { "VU_Overlay.png", 1330, 250, 940, 580 };
// zone d'affichage (relative au composant VU) dans laquelle l'aiguille est rognée
constexpr int kVuClipX = 40, kVuClipY = 40, kVuClipW = 860, kVuClipH = 500;
constexpr float kVuPivotX = 470.0f, kVuPivotY = 603.31f;   // centre de rotation (relatif au composant)
constexpr float kNeedleTipRadius = 492.987437586889f;   // pointe = sommet des traits majeurs
constexpr float kNeedleWidth     = 2.9433988778545572f;
constexpr float kNeedleDefaultDeg = 28.318722604884158f;   // position 0 VU
struct VuTick { float vu; float angleDeg; };
// valeur VU -> angle de l'aiguille (degrés, 0 = vertical, positif = vers la droite). Interpolation linéaire entre repères.
inline constexpr VuTick kVuTicks[] = {
    { -20.0f, -44.8028f },
    { -10.0f, -22.4014f },
    { -7.0f, -11.1302f },
    { -5.0f, 0.1409f },
    { -3.0f, 11.412f },
    { -2.0f, 17.0476f },
    { -1.0f, 22.6832f },
    { 0.0f, 28.3187f },
    { 1.0f, 33.9543f },
    { 2.0f, 39.5899f },
    { 3.0f, 44.8028f },
};

} // namespace PreMix
