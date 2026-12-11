// Rave Folder - audio processor
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Parameters.h"
#include "DSP/Folder.h"
#include "DSP/RaveLfo.h"
#include "DSP/ScopeBuffer.h"
#include <array>
#include <atomic>

class RaveFolderProcessor : public juce::AudioProcessor
{
public:
    RaveFolderProcessor();
    ~RaveFolderProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Rave Folder"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // ---- read by the editor (written by the audio thread)
    rave::ScopeBuffer scope;
    std::atomic<double> scopeSampleRate { 44100.0 };
    std::array<std::atomic<float>, params::numTargets> modNorm {};   // live modulated knob positions 0..1 (left channel)
    std::atomic<float> lfoValue { 0.0f };                             // -1..1
    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f };
    struct UiFold { std::atomic<float> driveGain { 1 }, foldGain { 1 }, offset { 0 }, offsetOut { 0 }, stageGain { 1 }, mix { 0 };
                    std::atomic<int> mode { 0 }, stages { 1 }; } uiFold;
    rave::FoldSettings getUiFoldSettings() const;

private:
    void processChunked (juce::AudioBuffer<float>&, int start, int num);
    void updateOversampling();
    void updateLfoClock (int numSamples);

    struct ParamPtrs
    {
        std::array<std::atomic<float>*, params::numTargets> target {}, depth {};
        std::atomic<float>* mode = nullptr; std::atomic<float>* stages = nullptr; std::atomic<float>* output = nullptr;
        std::atomic<float>* oversampling = nullptr;
        std::atomic<float>* lfoOn = nullptr; std::atomic<float>* lfoWave = nullptr; std::atomic<float>* lfoSync = nullptr;
        std::atomic<float>* lfoRate = nullptr; std::atomic<float>* lfoDiv = nullptr;
        std::atomic<float>* lfoPhase = nullptr; std::atomic<float>* lfoStereo = nullptr;
    } p;
    std::array<juce::NormalisableRange<float>, params::numTargets> targetRanges;

    double sampleRate = 44100.0;
    int maxBlock = 512;
    int osIndex = -1;                       // 0 = 1x, 1 = 2x, 2 = 4x, 3 = 8x
    std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, 3> oversamplers;

    std::array<rave::FolderChannel, 2> folders;
    std::array<rave::FoldSettings, 2> current;   // settings at the end of the last chunk, per channel
    std::array<float, 2> currentTone { 1.0f, 1.0f };
    std::array<float, params::numTargets> smoothedNorm {};
    bool firstChunk = true;

    rave::RaveLfo lfo;
    double lfoInc = 0.0;                    // cycles per base-rate sample

    juce::SmoothedValue<float> outGain;
    std::array<float, 128> scopeDelay {};   // aligns the scope's input trace with the oversampler latency
    int scopeDelayPos = 0, scopeDelayLen = 0;
    juce::HeapBlock<float> scopeIn;

    int currentPreset = 0;
};
