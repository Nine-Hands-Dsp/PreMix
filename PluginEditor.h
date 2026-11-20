#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "PmMenu.h"
#include "WindowMinSize.h"
#include "NhRackKnob.h"

class PreMixEditor;

namespace PmUi
{
    using namespace juce;
    // repère de dessin : rack de 1600 x 500 unités (même format que CompMix)
    constexpr float kRefW = 1600.0f, kRackH = 500.0f;
    constexpr float kDefaultScale = 0.6f, kMaxScale = 1.5f;   // fenêtre par défaut annoncée « 60 % », jusqu'à 150 %

    //------------------------------------------------------------------ potard bakélite (lumière en haut à gauche, 45°)
    // jupe moletée, chapeau, index et ombre tournent ensemble ; flou de mouvement selon la vitesse ; reflets fixes
    class Knob : public Component
    {
    public:
        Knob (PreMixEditor& e, bool bigKnob);
        ~Knob() override;
        void attach (RangedAudioParameter* p);
        void paint (Graphics&) override;
        void mouseDown (const MouseEvent&) override;
        void mouseDrag (const MouseEvent&) override;
        void mouseUp (const MouseEvent&) override;
        void mouseDoubleClick (const MouseEvent&) override;
        void mouseWheelMove (const MouseEvent&, const MouseWheelDetails&) override;
        void tick();                              // 30 Hz : flou de mouvement
        Point<float> centre() const;
        float ringRadius() const;
        String valueText() const;
        Rectangle<float> labelBox() const;
        float pillFont() const;
        float pillAlpha() const;
        void touchPill();
        nhrack::PillOverlay::Pill pill() const;
        float valueFont = 11.0f, ringScale = 1.0f;   // < 1 : potards serrés, laisse de la place à la pastille
        RangedAudioParameter* param = nullptr;
        bool big = false, bipolar = false;
        String label;
        Colour colour { 0xffffa630 };
        std::function<String (float)> format;
    private:
        PreMixEditor& ed;
        std::unique_ptr<ParameterAttachment> att;
        float norm = 0.0f, dragStart = 0.0f, shownAngle = 0.0f, prevAngle = 0.0f, blur = 0.0f, blurDir = 1.0f;
        Image face;               // face d'alu anodisé précalculée (timer)
        int facePx = 0;
        double lastActive = -100.0;   // dernière action (clic, molette, valeur qui bouge)
        float lastNorm = -1.0f;
        bool dragging = false;
        static float angleOf (float v) { return MathConstants<float>::pi * (-0.75f + 1.5f * v); }
    };
}

//==============================================================================
class PreMixEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PreMixEditor (PreMixProcessor&);
    ~PreMixEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void parentHierarchyChanged() override;
    void visibilityChanged() override;

    PreMixProcessor& proc;
    PmMenu::Fonts fonts;
    PmMenu::MenuLnf menuLnf;
    juce::Font font (int weight, float h) const;   // 0 regular, 1 medium, 2 bold
    float sc() const { return (float) getWidth() / PmUi::kRefW; }
    float glow() const { return 0.25f * (float) (juce::jlimit (0, 3, proc.glowIdx.load()) + 1); }

    void showStatus (const juce::String& s);
    void showMainMenu();
    void showParamMidiMenu (juce::RangedAudioParameter* p);
    juce::PopupMenu buildContextMenu();
    void handleMainMenu (int r);
    void askRepaint (juce::Rectangle<int> r);
    juce::Rectangle<float> R (float x, float y, float w, float h) const { const float s = sc(); return { x * s, y * s, w * s, h * s }; }

    nhrack::PillOverlay pills;                        // pastilles de valeur, au-dessus de tout (déclaré avant les potards)
    PmUi::Knob inKnob, outKnob, hpfKnob, lowKnob, highKnob, mixKnob;

private:
    friend int main();                         // outil de captures (tools/render)
    void timerCallback() override;
    void applySize (float scale);
    void setScaleIndex (int idx);
    void useSoftwareRenderer();
    void trackHostWindow();
    void prevNextPreset (int dir);
    void savePreset();
    void loadPreset();
    void toggleParam (const char* id);
    void setChoice (const char* id, int index);

    // façade
    void paintRack (juce::Graphics&);
    void paintStatic (juce::Graphics&, bool withShadows);
    void buildStatic (float physicalScale);
    void castShadow (juce::Graphics&, const juce::Path&, float lift) const;
    void printText (juce::Graphics&, const juce::String&, juce::Rectangle<float>, juce::Justification, juce::Colour) const;
    juce::Image staticImg;
    int staticW = 0, staticH = 0, staticSettle = 0;
    float staticScale = 0.0f, physScale = 1.0f;
    double lastScaleCheck = 0.0;
    void paintScale (juce::Graphics&, juce::Point<float> c, float r, int ticks, const juce::StringArray& labels, int labelEvery);
    void paintVu (juce::Graphics&);
    void paintLed (juce::Graphics&, juce::Point<float> c, float level);
    void paintSeg (juce::Graphics&, float cx, float y, const juce::StringArray& opts, int sel, const juce::String& label, float w);
    void paintButton (juce::Graphics&, juce::Rectangle<float> r, const juce::String& t, bool on);
    void paintColumnLabel (juce::Graphics&, float cx, float y, const juce::String& t);

    juce::Rectangle<float> vuRect() const     { return R (610, 140, 380, 210); }
    juce::Rectangle<float> pill() const       { return R (600, 31, 400, 38); }
    juce::Rectangle<float> pillPrev() const   { return R (600, 31, 34, 38); }
    juce::Rectangle<float> pillNext() const   { return R (966, 31, 34, 38); }
    juce::Rectangle<float> powerRect() const  { return R (88, 146, 48, 66); }
    juce::Rectangle<float> autoRect() const   { return R (77, 295, 70, 30); }
    juce::Rectangle<float> osRect() const     { return R (77, 405, 70, 30); }
    juce::Rectangle<float> xfmrRect() const   { return R (1453, 405, 70, 30); }
    juce::Rectangle<float> segRect (float cx, float y, int n, float w, int i) const { return R (cx - w * n * 0.5f + w * i, y, w, 30); }
    static constexpr float kConsoleCx = 800.0f, kConsoleY = 405.0f, kConsoleW = 68.0f;
    static constexpr float kModeCx = 1488.0f, kModeY = 295.0f, kModeW = 56.0f;

    juce::Image brushed;
    std::unique_ptr<juce::Drawable> logo;
    wiga::WindowMinSize hostLock;
    void* lastPeer = nullptr;
    double lastRendererCheck = 0, lastPaint = 0, pendingSince = 0;
    std::unique_ptr<juce::FileChooser> chooser;

    juce::String status;

    juce::String lastStatusDrawn;      // texte affiché au dernier dessin (redessin quand il change)
    double statusTime = -10.0;
    float statusAlpha = 0.0f;
    int hoverZone = 0;
    float scaleNow = PmUi::kDefaultScale;

    // VU et lumières
    float vuDb = -20.0f, drawnVu = 1.0e9f, powerLed = 1.0f, heatLed = 0.0f;
    std::vector<float> lastParamValues;
    int lastMeter = -1, lastGlow = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PreMixEditor)
};
