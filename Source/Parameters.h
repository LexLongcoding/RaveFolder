// Rave Folder - parameter definitions
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace ids
{
    // Folder
    inline constexpr const char* drive        = "drive";
    inline constexpr const char* fold         = "fold";
    inline constexpr const char* symmetry     = "symmetry";
    inline constexpr const char* mode         = "mode";
    inline constexpr const char* stages       = "stages";
    inline constexpr const char* tone         = "tone";
    inline constexpr const char* mix          = "mix";
    inline constexpr const char* output       = "output";
    inline constexpr const char* oversampling = "oversampling";
    // LFO
    inline constexpr const char* lfoOn     = "lfo_on";
    inline constexpr const char* lfoWave   = "lfo_wave";
    inline constexpr const char* lfoSync   = "lfo_sync";
    inline constexpr const char* lfoRate   = "lfo_rate";
    inline constexpr const char* lfoDiv    = "lfo_div";
    inline constexpr const char* lfoPhase  = "lfo_phase";
    inline constexpr const char* lfoStereo = "lfo_stereo";
    // Modulation depths (LFO -> knob)
    inline constexpr const char* modDrive = "mod_drive";
    inline constexpr const char* modFold  = "mod_fold";
    inline constexpr const char* modSym   = "mod_sym";
    inline constexpr const char* modTone  = "mod_tone";
    inline constexpr const char* modMix   = "mod_mix";
    // Display
    inline constexpr const char* lights    = "lights";
    inline constexpr const char* scopeTime = "scope_time";
}

namespace params
{
    inline const juce::StringArray modeNames { "SINE", "TRIANGLE", "WARM", "WRAP" };
    inline const juce::StringArray oversamplingNames { "1X", "2X", "4X", "8X" };
    inline const juce::StringArray waveNames { "SINE", "TRIANGLE", "SAW UP", "SAW DOWN", "SQUARE", "PULSE", "S&H", "SMOOTH RND" };
    inline const juce::StringArray divisionNames { "4 BARS", "2 BARS", "1 BAR", "1/2", "1/2T", "1/4.", "1/4", "1/4T",
                                                   "1/8.", "1/8", "1/8T", "1/16.", "1/16", "1/16T", "1/32" };
    // Length of one LFO cycle in quarter notes, matching divisionNames.
    inline constexpr std::array<double, 15> divisionBeats { 16.0, 8.0, 4.0, 2.0, 4.0 / 3.0, 1.5, 1.0, 2.0 / 3.0,
                                                            0.75, 0.5, 1.0 / 3.0, 0.375, 0.25, 1.0 / 6.0, 0.125 };

    // The five modulation targets, in order: knob parameter id and its depth id.
    enum Target { tDrive = 0, tFold, tSym, tTone, tMix, numTargets };
    inline constexpr std::array<const char*, numTargets> targetIds  { ids::drive, ids::fold, ids::symmetry, ids::tone, ids::mix };
    inline constexpr std::array<const char*, numTargets> depthIds   { ids::modDrive, ids::modFold, ids::modSym, ids::modTone, ids::modMix };
    inline const juce::StringArray targetNames { "DRIVE", "FOLD", "SYM", "TONE", "MIX" };

    inline juce::String hzText (float hz)
    {
        return hz >= 1000.0f ? juce::String (hz / 1000.0f, hz >= 10000.0f ? 1 : 2) + " kHz"
                             : juce::String (juce::roundToInt (hz)) + " Hz";
    }

    inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        using namespace juce;
        using Float  = AudioParameterFloat;
        using Choice = AudioParameterChoice;
        using Bool   = AudioParameterBool;
        using Attr   = AudioParameterFloatAttributes;

        auto pct = [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; };
        auto bip = [] (float v, int) { const int p = roundToInt (v * 100.0f); return (p > 0 ? "+" : "") + String (p) + " %"; };
        auto db  = [] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 1) + " dB"; };
        auto deg = [] (float v, int) { return String (roundToInt (v)) + juce::String::fromUTF8 ("\xc2\xb0"); };

        NormalisableRange<float> toneRange (200.0f, 20000.0f);
        toneRange.setSkewForCentre (2000.0f);
        NormalisableRange<float> rateRange (0.02f, 30.0f);
        rateRange.setSkewForCentre (1.5f);
        NormalisableRange<float> timeRange (2.0f, 100.0f);
        timeRange.setSkewForCentre (20.0f);

        AudioProcessorValueTreeState::ParameterLayout layout;
        auto add = [&layout] (auto p) { layout.add (std::move (p)); };

        add (std::make_unique<Float> (ParameterID { ids::drive, 1 }, "Drive", NormalisableRange<float> (-12.0f, 24.0f, 0.01f), 0.0f,
                                      Attr().withLabel ("dB").withStringFromValueFunction (db)));
        add (std::make_unique<Float> (ParameterID { ids::fold, 1 }, "Fold", NormalisableRange<float> (0.0f, 1.0f), 0.35f,
                                      Attr().withStringFromValueFunction (pct)));
        add (std::make_unique<Float> (ParameterID { ids::symmetry, 1 }, "Symmetry", NormalisableRange<float> (-1.0f, 1.0f), 0.0f,
                                      Attr().withStringFromValueFunction (bip)));
        add (std::make_unique<Choice> (ParameterID { ids::mode, 1 }, "Fold Mode", modeNames, 0));
        add (std::make_unique<AudioParameterInt> (ParameterID { ids::stages, 1 }, "Stages", 1, 4, 1));
        add (std::make_unique<Float> (ParameterID { ids::tone, 1 }, "Tone", toneRange, 20000.0f,
                                      Attr().withLabel ("Hz").withStringFromValueFunction ([] (float v, int) { return v >= 19990.0f ? String ("OPEN") : hzText (v); })));
        add (std::make_unique<Float> (ParameterID { ids::mix, 1 }, "Mix", NormalisableRange<float> (0.0f, 1.0f), 1.0f,
                                      Attr().withStringFromValueFunction (pct)));
        add (std::make_unique<Float> (ParameterID { ids::output, 1 }, "Output", NormalisableRange<float> (-24.0f, 12.0f, 0.01f), 0.0f,
                                      Attr().withLabel ("dB").withStringFromValueFunction (db)));
        add (std::make_unique<Choice> (ParameterID { ids::oversampling, 1 }, "Oversampling", oversamplingNames, 2));

        add (std::make_unique<Bool>   (ParameterID { ids::lfoOn, 1 }, "LFO On", true));
        add (std::make_unique<Choice> (ParameterID { ids::lfoWave, 1 }, "LFO Wave", waveNames, 0));
        add (std::make_unique<Bool>   (ParameterID { ids::lfoSync, 1 }, "LFO Sync", true));
        add (std::make_unique<Float>  (ParameterID { ids::lfoRate, 1 }, "LFO Rate", rateRange, 1.0f,
                                       Attr().withLabel ("Hz").withStringFromValueFunction ([] (float v, int) { return String (v, v < 1.0f ? 2 : 1) + " Hz"; })));
        add (std::make_unique<Choice> (ParameterID { ids::lfoDiv, 1 }, "LFO Division", divisionNames, 3));
        add (std::make_unique<Float>  (ParameterID { ids::lfoPhase, 1 }, "LFO Phase", NormalisableRange<float> (0.0f, 360.0f), 0.0f,
                                       Attr().withStringFromValueFunction (deg)));
        add (std::make_unique<Float>  (ParameterID { ids::lfoStereo, 1 }, "LFO Stereo", NormalisableRange<float> (0.0f, 180.0f), 0.0f,
                                       Attr().withStringFromValueFunction (deg)));

        const std::array<float, numTargets> depthDefaults { 0.0f, 0.3f, 0.0f, 0.0f, 0.0f };
        for (int t = 0; t < numTargets; ++t)
            add (std::make_unique<Float> (ParameterID { depthIds[static_cast<size_t> (t)], 1 }, "LFO > " + targetNames[t].toLowerCase(),
                                          NormalisableRange<float> (-1.0f, 1.0f), depthDefaults[static_cast<size_t> (t)],
                                          Attr().withStringFromValueFunction (bip)));

        // (the light show's brightness: the light show is gone since 1.0.1, the parameter stays so projects that
        //  saved it load as before; nothing reads it)
        add (std::make_unique<Float> (ParameterID { ids::lights, 1 }, "Light Show", NormalisableRange<float> (0.0f, 1.0f), 0.8f,
                                      Attr().withAutomatable (false).withStringFromValueFunction (pct)));
        add (std::make_unique<Float> (ParameterID { ids::scopeTime, 1 }, "Scope Time", timeRange, 20.0f,
                                      Attr().withAutomatable (false).withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " ms"; })));
        return layout;
    }
}
