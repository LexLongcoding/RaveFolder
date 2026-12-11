// Rave Folder - editor
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UI/Theme.h"
#include "UI/Controls.h"
#include "UI/Displays.h"
#include "UI/LightShow.h"
#include <array>
#include <memory>
#include <vector>

class RaveFolderEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RaveFolderEditor (RaveFolderProcessor&);
    ~RaveFolderEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // One animation frame: pull meters/scope data, sync buttons, repaint.
    void refresh (float dtSeconds);

    static constexpr int width = 1060, height = 720;

private:
    void timerCallback() override { refresh (1.0f / 30.0f); }
    void setChoice (const char* paramId, int index);
    int getChoice (const char* paramId) const;
    void attachKnob (juce::Slider&, const char* paramId);

    RaveFolderProcessor& proc;
    theme::RaveLookAndFeel lnf;
    LightShow lights;
    juce::TooltipWindow tooltips { this, 600 };

    // header
    juce::ComboBox presetBox, osBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" };
    RaveKnob lightsKnob { "LIGHTS", theme::col::yellow };

    // scope + transfer
    ScopeView scope;
    TransferView transfer;
    RaveKnob timeKnob { "TIME", theme::col::pink };
    juce::TextButton freezeButton { "FREEZE" }, inputButton { "IN TRACE" };

    // folder
    std::array<juce::TextButton, 4> modeButtons;
    RaveKnob driveKnob  { "DRIVE",  theme::col::orange };
    RaveKnob foldKnob   { "FOLD",   theme::col::pink };
    RaveKnob symKnob    { "SYMMETRY", theme::col::purple, true };
    RaveKnob stagesKnob { "STAGES", theme::col::cyan };
    RaveKnob toneKnob   { "TONE",   theme::col::lime };
    RaveKnob mixKnob    { "MIX",    theme::col::yellow };
    RaveKnob outputKnob { "OUTPUT", theme::col::text };

    // lfo
    juce::TextButton lfoOnButton { "LFO ON" }, syncButton { "SYNC" };
    std::array<std::unique_ptr<WaveButton>, 8> waveButtons;
    RaveKnob rateKnob   { "RATE",   theme::col::yellow };
    RaveKnob divKnob    { "DIVISION", theme::col::yellow };
    RaveKnob phaseKnob  { "PHASE",  theme::col::orange };
    RaveKnob stereoKnob { "STEREO", theme::col::cyan };

    // glowstick mod depths
    std::array<std::unique_ptr<GlowstickSlider>, params::numTargets> sticks;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osAttachment;

    float inPeakShown = 0.0f, outPeakShown = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RaveFolderEditor)
};
