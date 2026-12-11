// Rave Folder - animated background: lasers, moving spotlights, haze, glowsticks
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Paints the club behind the panels. Everything moves smoothly (no strobing);
// brightness follows the output level and the beams lean with the LFO.
class LightShow
{
public:
    void advance (float dtSeconds, float level, float lfo, float intensity);
    void paintBackground (juce::Graphics&, juce::Rectangle<float> bounds) const;
    void paintLogo (juce::Graphics&, juce::Rectangle<float> area) const;
    void paintGlowsticks (juce::Graphics&, juce::Rectangle<float> area) const;

    float time() const { return t; }
    float hue() const { return std::fmod (t * 0.035f, 1.0f); }
    float pulse() const { return energy; }   // 0..1 smoothed level, for panel edges

private:
    float t = 0.0f, energy = 0.0f, lfoValue = 0.0f, amount = 0.8f;
};
