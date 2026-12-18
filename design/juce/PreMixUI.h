// =====================================================================================
//  PreMixUI.h — composants JUCE d'exemple pour le design PreMix (3600 x 1080 px)
//  NON COMPILÉ / NON TESTÉ : écrit pour JUCE 7/8, à adapter par l'intégrateur.
//  Les images sont lues dans BinaryData (ajouter le dossier Assets/ au projet Projucer / CMake juce_add_binary_data).
// =====================================================================================
#pragma once
#if __has_include(<JuceHeader.h>)
 #include <JuceHeader.h>          // Projucer
#else
 #include <juce_gui_basics/juce_gui_basics.h>   // CMake (juce_add_binary_data -> BinaryData.h)
#endif
#include <BinaryData.h>
#include "PreMixLayout.h"

namespace PreMix
{
// "Knob_Big_380_Frames.png" -> BinaryData::Knob_Big_380_Frames_png
inline juce::Image loadImage (const char* fileName)
{
    juce::String res (fileName);
    res = res.replaceCharacter ('.', '_').replaceCharacter ('-', '_').replaceCharacter (' ', '_');
    int size = 0;
    if (auto* data = BinaryData::getNamedResource (res.toRawUTF8(), size))
        return juce::ImageCache::getFromMemory (data, size);
    jassertfalse;                       // ressource introuvable
    return {};
}

// -------------------------------------------------------------------------------------
//  Potard : planche d'images pré-calculées (129 images, -135° .. +135°, image 64 = 0° = 50 %).
//  Rien ne tourne en direct : le reflet reste fixe en haut à gauche à tous les angles (règle du pack de potard).
//  + jauge : piste fixe + 101 images de valeur. Le composant a la taille de l'image de jauge.
// -------------------------------------------------------------------------------------
class SpriteKnob : public juce::Slider
{
public:
    explicit SpriteKnob (const KnobSpec& s)
        : spec (s), frames (loadImage (s.frames)), track (loadImage (s.gaugeTrack)), values (loadImage (s.gaugeValues))
    {
        setSliderStyle (juce::Slider::RotaryVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        // angles JUCE : mesurés depuis 12 h, sens horaire. 225° (= -135°) -> 495° (= +135°) : sert au geste souris
        setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        setRange (0.0, 1.0, 0.0);
        setValue (0.5, juce::dontSendNotification);          // état par défaut du design : 50 %
        setDoubleClickReturnValue (true, 0.5);
        setBounds (spec.gaugeX, spec.gaugeY, spec.gaugeFrame, spec.gaugeFrame);
    }

    bool hitTest (int x, int y) override
    {
        const float cx = spec.spriteX + spec.spriteSize * 0.5f - spec.gaugeX;
        const float cy = spec.spriteY + spec.spriteSize * 0.5f - spec.gaugeY;
        return juce::Point<float> ((float) x, (float) y).getDistanceFrom ({ cx, cy }) <= spec.spriteSize * 0.5f;
    }

    void paint (juce::Graphics& g) override
    {
        const float prop = (float) valueToProportionOfLength (getValue());            // 0..1
        const int   sz   = spec.spriteSize;

        // image du potard = round(valeur * (N-1)), aucun rééchantillonnage
        const int f = juce::jlimit (0, spec.frameCount - 1, juce::roundToInt (prop * (float) (spec.frameCount - 1)));
        g.drawImage (frames, spec.spriteX - spec.gaugeX, spec.spriteY - spec.gaugeY, sz, sz,
                     (f % spec.frameCols) * sz, (f / spec.frameCols) * sz, sz, sz, false);

        g.drawImageAt (track, 0, 0);                                                   // piste #1c1c1c en creux
        const int n = spec.gaugeFrame, idx = juce::jlimit (0, 100, juce::roundToInt (prop * 100.0f));
        g.drawImage (values, 0, 0, n, n, (idx % 11) * n, (idx / 11) * n, n, n, false); // arc bleu #1679db + halo
    }

private:
    KnobSpec spec; juce::Image frames, track, values;
};

// -------------------------------------------------------------------------------------
//  Bouton à deux états (sprites Off / On) + état pressé. Les groupes radio sont définis dans kButtons[].radioGroup
// -------------------------------------------------------------------------------------
class SpriteToggle : public juce::Button
{
public:
    explicit SpriteToggle (const ButtonSpec& s)
        : juce::Button (s.label), spec (s), off (loadImage (s.off)), on (loadImage (s.on)),
          pressOff (loadImage (s.pressOff)), pressOn (loadImage (s.pressOn))
    {
        setClickingTogglesState (true);                      // bascule au RELÂCHEMENT (comportement par défaut de juce::Button)
        if (s.radioGroup != 0) setRadioGroupId (s.radioGroup);
        setBounds (s.x, s.y, s.w, s.h);
        setToggleState (s.defaultOn, juce::dontSendNotification);
    }
    bool hitTest (int x, int y) override       // seulement le corps du bouton (139 x 66 px), pas la zone de halo
    {
        return juce::Rectangle<float> (spec.faceX - 3.0f - spec.x, spec.faceY - 3.0f - spec.y, 139.0f, 66.0f).contains ((float) x, (float) y);
    }
    // Pendant l'appui (avant relâchement) : sprite « pressé » correspondant à l'état actuel du bouton.
    // Animation suggérée (facultative) : fondu de 90 ms à l'appui, de 170 ms au relâchement.
    void paintButton (juce::Graphics& g, bool /*highlighted*/, bool down) override
    {
        const bool isOn = getToggleState();
        g.drawImageAt (down ? (isOn ? pressOn : pressOff) : (isOn ? on : off), 0, 0);
    }
private:
    ButtonSpec spec; juce::Image off, on, pressOff, pressOn;
};

// -------------------------------------------------------------------------------------
//  LED : sprite On (avec halo bleu diffus posé sur le boîtier) ou Off (même image assombrie de 2,3 IL en lumière linéaire)
//  Le composant a la taille du halo ; la LED est dessinée en son centre.
// -------------------------------------------------------------------------------------
class SpriteLed : public juce::Component
{
public:
    explicit SpriteLed (const LedSpec& s)
        : spec (s), on (loadImage (s.on)), off (loadImage (s.off)), halo (loadImage (s.halo)), isOn (s.defaultOn)
    {
        setBounds (s.haloX, s.haloY, s.haloW, s.haloH);
        setInterceptsMouseClicks (false, false);
    }
    void setOn (bool b) { if (isOn != b) { isOn = b; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        if (isOn) g.drawImageAt (halo, 0, 0);
        g.drawImageAt (isOn ? on : off, spec.x - spec.haloX, spec.y - spec.haloY);
    }
private:
    LedSpec spec; juce::Image on, off, halo; bool isOn;
};

// -------------------------------------------------------------------------------------
//  VU-mètre : VU_Base  ->  aiguille + ombre (dessinées en code)  ->  VU_Overlay
//  L'aiguille est rognée à la zone d'affichage ; la forme noire du logo (dans VU_Overlay) la recouvre.
// -------------------------------------------------------------------------------------
class VuMeter : public juce::Component
{
public:
    VuMeter() : base (loadImage (kVuBase.file)), overlay (loadImage (kVuOverlay.file))
    {
        setBounds (kVuBase.x, kVuBase.y, kVuBase.w, kVuBase.h);
        setInterceptsMouseClicks (false, false);
        setNeedleAngleDegrees (kNeedleDefaultDeg);
    }

    void setNeedleAngleDegrees (float deg) { angleDeg = juce::jlimit (-45.0f, 45.0f, deg); repaint(); }
    void setVu (float vu)                  { setNeedleAngleDegrees (vuToAngle (vu)); }

    static float vuToAngle (float vu)      // -20 .. +3 VU -> degrés (interpolation linéaire entre repères)
    {
        constexpr int n = (int) (sizeof (kVuTicks) / sizeof (kVuTicks[0]));
        if (vu <= kVuTicks[0].vu)     return kVuTicks[0].angleDeg;
        if (vu >= kVuTicks[n - 1].vu) return kVuTicks[n - 1].angleDeg;
        for (int i = 1; i < n; ++i)
            if (vu <= kVuTicks[i].vu)
                return juce::jmap (vu, kVuTicks[i - 1].vu, kVuTicks[i].vu, kVuTicks[i - 1].angleDeg, kVuTicks[i].angleDeg);
        return kVuTicks[n - 1].angleDeg;
    }

    void paint (juce::Graphics& g) override
    {
        g.drawImageAt (base, 0, 0);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (kVuClipX, kVuClipY, kVuClipW, kVuClipH);
            drawNeedle (g);
        }
        g.drawImageAt (overlay, 0, 0);
    }

private:
    void drawNeedle (juce::Graphics& g) const
    {
        const float a = juce::degreesToRadians (angleDeg);
        const juce::Point<float> pivot { kVuPivotX, kVuPivotY };
        const juce::Point<float> dir { std::sin (a), -std::cos (a) }, nrm { std::cos (a), std::sin (a) };
        const auto tip = pivot + dir * (kNeedleTipRadius - kNeedleWidth * 0.5f);

        // ombre : lumière en haut à gauche. MÊME capsule que l'aiguille, PARALLÈLE, décalée partout du décalage maximal (celui de la pointe)
        const juce::Point<float> ld { 0.70710678f, 0.70710678f };
        const float perp = juce::jmax (0.5f, ld.x * nrm.x + ld.y * nrm.y);   // borné : le design n'a été défini qu'à la position 0 VU
        const auto off   = ld * (2.0f * kNeedleWidth / perp);                 // vide = 1 largeur d'aiguille
        const juce::PathStrokeType stroke (kNeedleWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

        juce::Path shadow; shadow.startNewSubPath (pivot + off); shadow.lineTo (tip + off);
        g.setColour (juce::Colours::black.withAlpha (0.40f));
        g.strokePath (shadow, stroke);

        juce::Path needle; needle.startNewSubPath (pivot); needle.lineTo (tip);
        g.setColour (juce::Colour::fromFloatRGBA (0.98f, 0.98f, 1.0f, 1.0f));      // aiguille blanche (comme la graduation du VU PreMix)
        g.strokePath (needle, stroke);
    }

    juce::Image base, overlay;
    float angleDeg = kNeedleDefaultDeg;
};

// -------------------------------------------------------------------------------------
//  Contenu complet en coordonnées de conception 3600 x 1080 (à mettre à l'échelle par l'éditeur)
// -------------------------------------------------------------------------------------
class PreMixContent : public juce::Component
{
public:
    PreMixContent()
        : panel (loadImage (kPanel.file)), presetScreen (loadImage (kPresetScreen.file))
    {
        setSize (kDesignWidth, kDesignHeight);
        for (auto& k : kKnobs)   { knobs.add (new SpriteKnob (k));    addAndMakeVisible (knobs.getLast()); }
        for (auto& b : kButtons) { buttons.add (new SpriteToggle (b)); addAndMakeVisible (buttons.getLast()); }
        for (auto& l : kLeds)    { leds.add (new SpriteLed (l));       addAndMakeVisible (leds.getLast()); }
        addAndMakeVisible (vu);
    }

    void paint (juce::Graphics& g) override
    {
        g.drawImageAt (panel, kPanel.x, kPanel.y);
        g.drawImageAt (presetScreen, kPresetScreen.x, kPresetScreen.y);
        // Texte du preset : NON défini par le design. Exemple (police Orbitron fournie) :
        // g.setColour (juce::Colours::white); g.setFont (juce::FontOptions (orbitronBold).withHeight (36.0f));
        // g.drawText (presetName, juce::Rectangle<int> (1380, 100, 840, 70), juce::Justification::centred);
    }

    juce::OwnedArray<SpriteKnob>   knobs;      // ordre : INPUT, OUTPUT, HPF, LOW, MIX, HIGH
    juce::OwnedArray<SpriteToggle> buttons;    // ordre de kButtons[]
    juce::OwnedArray<SpriteLed>    leds;       // ordre : POWER (allumée par défaut), DRIVE (éteinte par défaut)
    VuMeter vu;
private:
    juce::Image panel, presetScreen;
};

} // namespace PreMix
