#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "PmMenu.h"
#include "WindowMinSize.h"
#include "NineHandsDefaultSize.h"
#include "PmKnob.h"
#include "PreMixLayout.h"

//==============================================================================
//  Interface PreMix v2 : design figé 3600 x 1080 (pack PreMix_JUCE v2, lumière en haut à gauche à 45°)
//  Repère de dessin = repère de conception 3600 x 1080 ; la fenêtre en est une réduction
//  (100 % = 1600 x 480 ; « 60 % » = 960 x 288, taille par défaut ; jusqu'à 150 %).
//==============================================================================
namespace PmUi
{
    constexpr float kDesignW = 3600.0f, kDesignH = 1080.0f;
    constexpr float kRefW = 1600.0f, kRefH = 480.0f;              // fenêtre à 100 %
    constexpr float kDefaultScale = 0.6f, kMaxScale = 1.5f;
}

class PreMixEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PreMixEditor (PreMixProcessor&);
    ~PreMixEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void parentHierarchyChanged() override;
    void visibilityChanged() override;

    PreMixProcessor& proc;
    PmMenu::Fonts fonts;
    PmMenu::MenuLnf menuLnf;
    float sc() const { return (float) getWidth() / PmUi::kDesignW; }      // pixels logiques par unité de conception
    float glow() const { return 0.25f * (float) (juce::jlimit (0, 3, proc.glowIdx.load()) + 1); }
    juce::Rectangle<float> D (float x, float y, float w, float h) const { const float s = sc(); return { x * s, y * s, w * s, h * s }; }

    void showStatus (const juce::String& s);
    void showMainMenu();
    void showParamMidiMenu (juce::RangedAudioParameter* p);
    juce::PopupMenu buildContextMenu();
    void handleMainMenu (int r);
    void askRepaint (juce::Rectangle<int> r);

private:
    friend int main();                         // outil de captures (tools/render)
    void timerCallback() override;
    void applySize (float scale);
    void setScaleIndex (int idx);
    static int scaleWidth (int idx);               // largeur de la fenetre a chaque taille du menu
    void useSoftwareRenderer();
    void trackHostWindow();
    void prevNextPreset (int dir);
    void savePreset();
    void loadPreset();
    void toggleParam (const char* id);
    void setChoice (const char* id, int index);
    void buildCaches (float physicalScale);
    void paintVuNeedle (juce::Graphics&);
    void paintScreen (juce::Graphics&);
    int  buttonAt (juce::Point<float> p) const;
    bool buttonOn (int i) const;
    juce::RangedAudioParameter* buttonParam (int i) const;
    void clickButton (int i);

    // zones (repère de conception)
    juce::Rectangle<float> screenD() const { return { (float) PreMix::kPresetScreen.x, (float) PreMix::kPresetScreen.y, (float) PreMix::kPresetScreen.w, (float) PreMix::kPresetScreen.h }; }
    juce::Rectangle<float> screen() const  { const auto r = screenD(); return D (r.getX(), r.getY(), r.getWidth(), r.getHeight()); }
    juce::Rectangle<float> screenPrev() const { const auto r = screenD(); return D (r.getX(), r.getY(), 80, r.getHeight()); }
    juce::Rectangle<float> screenNext() const { const auto r = screenD(); return D (r.getRight() - 80, r.getY(), 80, r.getHeight()); }
    juce::Rectangle<float> vuArea() const  { return D ((float) PreMix::kVuBase.x, (float) PreMix::kVuBase.y, (float) PreMix::kVuBase.w, (float) PreMix::kVuBase.h); }
    juce::Rectangle<float> ledArea (int i) const { const auto& l = PreMix::kLeds[i]; return D ((float) l.x, (float) l.y, (float) l.w, (float) l.h); }
    juce::Rectangle<float> haloArea (int i) const { const auto& l = PreMix::kLeds[i]; return D ((float) l.haloX, (float) l.haloY, (float) l.haloW, (float) l.haloH); }
    juce::Rectangle<float> buttonArea (int i) const { const auto& b = PreMix::kButtons[i]; return D ((float) b.x, (float) b.y, (float) b.w, (float) b.h); }

    // images du design (pleine résolution) et leurs copies à la résolution physique de l'écran
    struct Sprite { juce::Image src, cached; juce::Rectangle<float> d; };
    juce::Image panelSrc, screenSrc, vuBaseSrc, staticSrc;   // staticSrc = Panel + écran + base du VU, composés en 3600 x 1080
    juce::Image staticImg;
    Sprite btnOff[11], btnOn[11], btnPressOff[11], btnPressOn[11], ledOn, ledOff, ledHalo, vuOverlay, vuLabelIn;
    // 1.1.4 : état pressé des boutons (design v015) : sprite « pressé » tant que le clic est maintenu, fondu 90 ms / 170 ms
    int pressedBtn = -1; bool pressInside = false; float pressAmt[11] {}; double lastPressTime = 0.0;
    pmk::KnobArt bigArt, smallArtA, smallArtB;
    std::unique_ptr<pmk::Knob> knobs[6];          // ordre du design : INPUT, OUTPUT, HPF, LOW, MIX, HIGH
    juce::Typeface::Ptr orbMed, orbBold;

    int staticW = 0, staticH = 0, staticSettle = 0;
    float staticScale = 0.0f, physScale = 1.0f;
    double lastScaleCheck = 0.0;

    wiga::WindowMinSize hostLock;
    nhsize::SizeKeeper sizeKeeper;
    void* lastPeer = nullptr;
    double lastRendererCheck = 0, lastPaint = 0, pendingSince = 0;
    std::unique_ptr<juce::FileChooser> chooser;

    juce::String status, drawnScreenText;
    double statusTime = -10.0;
    int hoverZone = 0;

    // VU et lumières
    float vuDb = -60.0f, drawnVu = 1.0e9f, powerLed = 1.0f, heatLed = 0.0f;
    pmvu::LevelReader inReader, outReader;
    pmvu::VuNeedle needle;
    double lastVuTime = 0.0;
    std::vector<float> lastParamValues;
    int lastMeter = -1, lastGlow = -1, lastSerial = -1;
    // taille par défaut commune à toutes les fenêtres (settings.xml) : 0 = 60 %, 1 = 75 %, 2 = 100 %

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PreMixEditor)
};
