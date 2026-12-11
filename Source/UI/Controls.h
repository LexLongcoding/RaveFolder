// Rave Folder - neon knob, glowstick slider, LFO wave button
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

// Rotary knob drawn as a neon ring. If modPosition returns 0..1, a white comet
// shows where the LFO is pushing the knob right now (negative = no modulation).
class RaveKnob : public juce::Slider
{
public:
    RaveKnob (const juce::String& name, juce::Colour colour, bool bipolar = false);
    void paint (juce::Graphics&) override;

    std::function<float()> modPosition;
    juce::Colour colour;
    bool bipolar;
    float pulse = 0.0f;   // 0..1, set by the editor for the light-show breathing

private:
    juce::String label;
};

// Bipolar vertical slider drawn as a glowstick. The liquid fills from the centre
// toward the depth; `live` (-1..1) makes it shine brighter as the LFO swings.
class GlowstickSlider : public juce::Slider
{
public:
    GlowstickSlider (const juce::String& name, juce::Colour colour);
    void paint (juce::Graphics&) override;

    std::function<float()> live;
    juce::Colour colour;

private:
    juce::String label;
};

// Small toggle button showing one LFO wave shape.
class WaveButton : public juce::Button
{
public:
    WaveButton (int wave, const juce::String& name);
    void paintButton (juce::Graphics&, bool over, bool down) override;
    juce::Colour colour;

private:
    int wave;
};
