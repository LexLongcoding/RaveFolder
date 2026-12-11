// Rave Folder - oscilloscope and transfer-curve displays
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "DSP/Folder.h"
#include "DSP/ScopeBuffer.h"
#include <array>
#include <vector>

// Dual-trace oscilloscope: dry input (cyan) under the folded output (pink), with
// phosphor trails. Triggers on the input's rising zero crossing so a steady
// waveform stands still, and auto-scales so quiet signals stay readable.
class ScopeView : public juce::Component
{
public:
    double paintMs = 0.0;   // its last paint() (the editor's frame-rate safety valve reads it)
    ScopeView();
    void update (const rave::ScopeBuffer&, double sampleRate, float windowMs);
    void setFrozen (bool f) { frozen = f; }
    void setShowInput (bool s) { showInput = s; }
    void paint (juce::Graphics&) override;
    float lastInputSample() const { return lastIn; }
    float hue = 0.0f;   // output trace colour drift, set by the editor

private:
    juce::Path makeTrace (const std::vector<float>& data, juce::Rectangle<float> area, float scale, int columnPx = 1) const;

    std::vector<float> rawIn, rawOut, in, out;
    std::array<std::vector<float>, 2> ghosts;
    int ghostHead = 0;
    float scale = 1.0f, windowMs = 20.0f, lastIn = 0.0f;
    bool frozen = false, showInput = true, triggered = false;
};

// The folder's transfer curve (input level -> output level) at the current,
// LFO-modulated settings. The part of the curve the signal actually reaches is
// lit up, and a spark rides the curve at the current input sample.
class TransferView : public juce::Component
{
public:
    void setState (const rave::FoldSettings& s, float inputPeak, float sparkX, const juce::String& modeName);
    void paint (juce::Graphics&) override;

private:
    rave::FoldSettings settings;
    float peak = 0.0f, spark = 0.0f;
    juce::String mode;
};
