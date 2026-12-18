// Exemple d'éditeur : met le contenu 3600x1080 à l'échelle (ici 50 % -> 1800x540). Adapter au processeur du plugin.
#pragma once
#include <JuceHeader.h>
#include "PreMixUI.h"

class PreMixEditorExample : public juce::AudioProcessorEditor
{
public:
    explicit PreMixEditorExample (juce::AudioProcessor& p, float scale = 0.5f) : juce::AudioProcessorEditor (p)
    {
        addAndMakeVisible (content);
        content.setTransform (juce::AffineTransform::scale (scale));
        setSize (juce::roundToInt (PreMix::kDesignWidth * scale), juce::roundToInt (PreMix::kDesignHeight * scale));
        // Liaison paramètres (exemple) :
        //   attachments.add (new juce::AudioProcessorValueTreeState::SliderAttachment (apvts, "input", *content.knobs[0]));
        //   attachments.add (new juce::AudioProcessorValueTreeState::ButtonAttachment (apvts, "tube",  *content.buttons[0]));
        //   content.vu.setVu (meterValueInVu);   // appeler depuis un Timer
    }
private:
    PreMix::PreMixContent content;
};
