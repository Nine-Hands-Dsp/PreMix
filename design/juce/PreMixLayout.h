// GÉNÉRÉ depuis design/assets/layout.json — ne pas éditer à la main.
#pragma once

namespace PreMix
{

constexpr int kDesignWidth  = 3600;
constexpr int kDesignHeight = 1080;

struct KnobSpec { const char* name; float cx, cy; int spriteX, spriteY, spriteSize; const char* frames;
                  int frameCount, frameCols, defaultFrame;
                  const char* gaugeTrack; const char* gaugeValues; int gaugeX, gaugeY, gaugeFrame; };
// ordre : INPUT, OUTPUT, HPF, LOW, MIX, HIGH
inline constexpr KnobSpec kKnobs[] = {
    { "INPUT", 600.0f, 461.0f, 410, 271, 380, "Knob_Big_380_Frames.png", 129, 11, 64, "Gauge_Big_Track.png", "Gauge_Big_Values.png", 393, 254, 414 },
    { "OUTPUT", 3000.0f, 461.0f, 2810, 271, 380, "Knob_Big_380_Frames.png", 129, 11, 64, "Gauge_Big_Track.png", "Gauge_Big_Values.png", 2793, 254, 414 },
    { "HPF", 1075.0f, 365.46f, 980, 270, 190, "Knob_Small_190_Frames.png", 129, 11, 64, "Gauge_SmallA_Track.png", "Gauge_SmallA_Values.png", 966, 256, 218 },
    { "LOW", 1075.0f, 666.91f, 980, 572, 190, "Knob_Small_190_Frames.png", 129, 11, 64, "Gauge_SmallB_Track.png", "Gauge_SmallB_Values.png", 966, 557, 218 },
    { "MIX", 2525.0f, 365.46f, 2430, 270, 190, "Knob_Small_190_Frames.png", 129, 11, 64, "Gauge_SmallA_Track.png", "Gauge_SmallA_Values.png", 2416, 256, 218 },
    { "HIGH", 2525.0f, 666.91f, 2430, 572, 190, "Knob_Small_190_Frames.png", 129, 11, 64, "Gauge_SmallB_Track.png", "Gauge_SmallB_Values.png", 2416, 557, 218 },
};

struct ButtonSpec { const char* label; int x, y, w, h; float faceX, faceY; const char* off; const char* on; const char* pressOff; const char* pressOn; bool defaultOn; int radioGroup; };
// radioGroup : 0 = bouton indépendant (MULTI, 4X, AUTO) ; 1 = CONSOLE (TUBE, TRANS, OP-AMP, NEVE VR, SSL G, DIGITAL) ; 2 = MODE (TRACK / BUS)
inline constexpr ButtonSpec kButtons[] = {
    { "TUBE", 1342, 876, 162, 88, 1356.0f, 890.0f, "Btn_TUBE_Off.png", "Btn_TUBE_On.png", "Btn_TUBE_PressOff.png", "Btn_TUBE_PressOn.png", true, 1 },
    { "TRANS", 1493, 876, 162, 88, 1507.0f, 890.0f, "Btn_TRANS_Off.png", "Btn_TRANS_On.png", "Btn_TRANS_PressOff.png", "Btn_TRANS_PressOn.png", false, 1 },
    { "OP-AMP", 1644, 876, 162, 88, 1658.0f, 890.0f, "Btn_OP_AMP_Off.png", "Btn_OP_AMP_On.png", "Btn_OP_AMP_PressOff.png", "Btn_OP_AMP_PressOn.png", false, 1 },
    { "NEVE VR", 1795, 876, 162, 88, 1809.0f, 890.0f, "Btn_NEVE_VR_Off.png", "Btn_NEVE_VR_On.png", "Btn_NEVE_VR_PressOff.png", "Btn_NEVE_VR_PressOn.png", false, 1 },
    { "TRACK", 3194, 678, 162, 88, 3208.0f, 692.5f, "Btn_TRACK_Off.png", "Btn_TRACK_On.png", "Btn_TRACK_PressOff.png", "Btn_TRACK_PressOn.png", true, 2 },
    { "BUS", 3345, 678, 162, 88, 3359.0f, 692.5f, "Btn_BUS_Off.png", "Btn_BUS_On.png", "Btn_BUS_PressOff.png", "Btn_BUS_PressOn.png", false, 2 },
    { "SSL G", 1946, 876, 162, 88, 1960.0f, 890.0f, "Btn_SSL_G_Off.png", "Btn_SSL_G_On.png", "Btn_SSL_G_PressOff.png", "Btn_SSL_G_PressOn.png", false, 1 },
    { "DIGITAL", 2097, 876, 162, 88, 2111.0f, 890.0f, "Btn_DIGITAL_Off.png", "Btn_DIGITAL_On.png", "Btn_DIGITAL_PressOff.png", "Btn_DIGITAL_PressOn.png", false, 1 },
    { "MULTI", 3269, 876, 162, 88, 3283.5f, 890.0f, "Btn_MULTI_Off.png", "Btn_MULTI_On.png", "Btn_MULTI_PressOff.png", "Btn_MULTI_PressOn.png", false, 0 },
    { "4X", 169, 876, 162, 88, 183.5f, 890.0f, "Btn_4X_Off.png", "Btn_4X_On.png", "Btn_4X_PressOff.png", "Btn_4X_PressOn.png", true, 0 },
    { "AUTO", 169, 678, 162, 88, 183.5f, 692.5f, "Btn_AUTO_Off.png", "Btn_AUTO_On.png", "Btn_AUTO_PressOff.png", "Btn_AUTO_PressOn.png", true, 0 },
};

struct SpriteSpec { const char* file; int x, y, w, h; };
inline constexpr SpriteSpec kPanel        = { "Panel.png", 0, 0, 3600, 1080 };
inline constexpr SpriteSpec kPresetScreen = { "Preset_Screen.png", 1353, 100, 894, 70 };

struct LedSpec { const char* name; int x, y, w, h; const char* on; const char* off; bool defaultOn;
                 const char* halo; int haloX, haloY, haloW, haloH; };
// ordre : POWER (allumée par défaut), DRIVE (éteinte par défaut)
inline constexpr LedSpec kLeds[] = {
    { "POWER", 220, 262, 60, 60, "LED_On.png", "LED_Off.png", true, "LED_Halo.png", 150, 192, 200, 200 },
    { "DRIVE", 3320, 262, 60, 60, "LED_On.png", "LED_Off.png", false, "LED_Halo.png", 3250, 192, 200, 200 },
};

// ---------------- VU-mètre ----------------
inline constexpr SpriteSpec kVuBase    = { "VU_Base.png", 1330, 250, 940, 580 };
inline constexpr SpriteSpec kVuOverlay = { "VU_Overlay.png", 1330, 250, 940, 580 };
constexpr int kVuClipX = 40, kVuClipY = 40, kVuClipW = 860, kVuClipH = 500;
constexpr float kVuPivotX = 470.0f, kVuPivotY = 603.31f;
constexpr float kNeedleTipRadius = 492.987437586889f;
constexpr float kNeedleWidth     = 2.9433988778545572f;
constexpr float kNeedleDefaultDeg = 28.318722604884158f;
struct VuTick { float vu; float angleDeg; };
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
