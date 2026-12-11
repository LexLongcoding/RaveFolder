// Rave Folder - audio processor
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

namespace
{
    constexpr int chunk = 16;   // control rate: LFO and modulation are evaluated every 16 base-rate samples
}

RaveFolderProcessor::RaveFolderProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "RaveFolder", params::createLayout())
{
    for (int t = 0; t < params::numTargets; ++t)
    {
        const auto ti = static_cast<size_t> (t);
        p.target[ti] = apvts.getRawParameterValue (params::targetIds[ti]);
        p.depth[ti]  = apvts.getRawParameterValue (params::depthIds[ti]);
        targetRanges[ti] = apvts.getParameterRange (params::targetIds[ti]);
    }
    p.mode         = apvts.getRawParameterValue (ids::mode);
    p.stages       = apvts.getRawParameterValue (ids::stages);
    p.output       = apvts.getRawParameterValue (ids::output);
    p.oversampling = apvts.getRawParameterValue (ids::oversampling);
    p.lfoOn        = apvts.getRawParameterValue (ids::lfoOn);
    p.lfoWave      = apvts.getRawParameterValue (ids::lfoWave);
    p.lfoSync      = apvts.getRawParameterValue (ids::lfoSync);
    p.lfoRate      = apvts.getRawParameterValue (ids::lfoRate);
    p.lfoDiv       = apvts.getRawParameterValue (ids::lfoDiv);
    p.lfoPhase     = apvts.getRawParameterValue (ids::lfoPhase);
    p.lfoStereo    = apvts.getRawParameterValue (ids::lfoStereo);
}

bool RaveFolderProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void RaveFolderProcessor::prepareToPlay (double newRate, int samplesPerBlock)
{
    sampleRate = newRate;
    maxBlock = juce::jmax (1, samplesPerBlock);
    scopeSampleRate = newRate;

    for (size_t i = 0; i < oversamplers.size(); ++i)
    {
        oversamplers[i] = std::make_unique<juce::dsp::Oversampling<float>> (
            2, static_cast<size_t> (i + 1), juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
        oversamplers[i]->initProcessing (static_cast<size_t> (maxBlock));
    }
    scopeIn.allocate (static_cast<size_t> (maxBlock), true);

    outGain.reset (newRate, 0.02);
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (p.output->load()));
    lfo.reset();
    firstChunk = true;
    osIndex = -1;
    updateOversampling();
}

void RaveFolderProcessor::updateOversampling()
{
    const int wanted = juce::jlimit (0, 3, static_cast<int> (p.oversampling->load()));
    if (wanted == osIndex) return;
    osIndex = wanted;

    const int factor = 1 << osIndex;
    for (auto& f : folders) { f.setSampleRate (sampleRate * factor); f.reset(); }
    float latency = 0.0f;
    if (osIndex > 0)
    {
        auto& os = *oversamplers[static_cast<size_t> (osIndex - 1)];
        os.reset();
        latency = os.getLatencyInSamples();
    }
    const int newLatency = juce::roundToInt (latency);
    setLatencySamples (newLatency);
    scopeDelayLen = juce::jlimit (0, static_cast<int> (scopeDelay.size()) - 1, newLatency);
    scopeDelay.fill (0.0f);
    scopeDelayPos = 0;
    firstChunk = true;
}

void RaveFolderProcessor::updateLfoClock (int numSamples)
{
    const bool sync = p.lfoSync->load() > 0.5f;
    const auto divIndex = static_cast<size_t> (juce::jlimit (0, static_cast<int> (params::divisionBeats.size()) - 1,
                                                             static_cast<int> (p.lfoDiv->load())));
    const double beats = params::divisionBeats[divIndex];
    double bpm = 120.0;
    bool playing = false;
    juce::Optional<double> ppq;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            playing = pos->getIsPlaying();
            ppq = pos->getPpqPosition();
        }

    if (sync)
    {
        lfoInc = (bpm / 60.0) / beats / sampleRate;
        if (playing && ppq)
            lfo.setPosition (*ppq / beats);   // locked to the bar: same wave position every time the song plays
    }
    else
    {
        lfoInc = static_cast<double> (p.lfoRate->load()) / sampleRate;
    }
    juce::ignoreUnused (numSamples);
}

void RaveFolderProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);
    if (numSamples == 0) return;

    updateOversampling();
    updateLfoClock (numSamples);

    // Hosts may send bigger blocks than announced: process in slices the oversampler can take.
    for (int start = 0; start < numSamples; start += maxBlock)
        processChunked (buffer, start, juce::jmin (maxBlock, numSamples - start));
}

void RaveFolderProcessor::processChunked (juce::AudioBuffer<float>& buffer, int start, int num)
{
    const int numCh = juce::jmin (2, buffer.getNumChannels(), getTotalNumOutputChannels());
    if (numCh <= 0) return;

    // ---- scope input (mono sum), before processing
    float inPk = 0.0f;
    for (int i = 0; i < num; ++i)
    {
        float s = buffer.getSample (0, start + i);
        if (numCh > 1) s = 0.5f * (s + buffer.getSample (1, start + i));
        scopeIn[i] = s;
        inPk = juce::jmax (inPk, std::abs (s));
    }

    // ---- parameters
    const int mode   = juce::jlimit (0, rave::numFoldModes - 1, static_cast<int> (p.mode->load()));
    const int stages = juce::jlimit (1, 4, static_cast<int> (p.stages->load()));
    const bool lfoOn = p.lfoOn->load() > 0.5f;
    const int wave   = juce::jlimit (0, rave::RaveLfo::numWaves - 1, static_cast<int> (p.lfoWave->load()));
    const double phaseL = p.lfoPhase->load() / 360.0;
    const double phaseR = phaseL + p.lfoStereo->load() / 360.0;
    outGain.setTargetValue (juce::Decibels::decibelsToGain (p.output->load()));

    const int factor = 1 << osIndex;
    const double osRate = sampleRate * factor;

    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), static_cast<size_t> (numCh),
                                        static_cast<size_t> (start), static_cast<size_t> (num));
    juce::dsp::AudioBlock<float> osBlock = osIndex > 0 ? oversamplers[static_cast<size_t> (osIndex - 1)]->processSamplesUp (block)
                                                       : block;

    // Knob smoothing at the control rate (~10 ms).
    const float smoothK = 1.0f - static_cast<float> (std::exp (-static_cast<double> (chunk) / (0.010 * sampleRate)));

    float lfoL = 0.0f;
    for (int c0 = 0; c0 < num; c0 += chunk)
    {
        const int len = juce::jmin (chunk, num - c0);
        lfo.advance (lfoInc * len);
        lfoL = lfoOn ? lfo.valueAt (wave, phaseL) : 0.0f;
        const float lfoR = lfoOn ? lfo.valueAt (wave, phaseR) : 0.0f;

        for (int t = 0; t < params::numTargets; ++t)
        {
            const auto ti = static_cast<size_t> (t);
            const float raw = targetRanges[ti].convertTo0to1 (p.target[ti]->load());
            smoothedNorm[ti] = firstChunk ? raw : smoothedNorm[ti] + (raw - smoothedNorm[ti]) * smoothK;
        }

        for (int ch = 0; ch < numCh; ++ch)
        {
            const float l = ch == 0 ? lfoL : lfoR;
            std::array<float, params::numTargets> v {};
            for (int t = 0; t < params::numTargets; ++t)
            {
                const auto ti = static_cast<size_t> (t);
                const float norm = juce::jlimit (0.0f, 1.0f, smoothedNorm[ti] + p.depth[ti]->load() * l * 0.5f);
                if (ch == 0) modNorm[ti].store (norm, std::memory_order_relaxed);
                v[ti] = targetRanges[ti].convertFrom0to1 (norm);
            }

            const auto target = rave::FoldSettings::make (v[params::tDrive], v[params::tFold], v[params::tSym],
                                                          v[params::tMix], mode, stages);
            const bool toneOpen = v[params::tTone] >= 19990.0f;
            const float toneTarget = rave::toneCoefficient (v[params::tTone], osRate, toneOpen);

            auto& cur = current[static_cast<size_t> (ch)];
            auto& tone = currentTone[static_cast<size_t> (ch)];
            if (firstChunk) { cur = target; tone = toneTarget; }
            cur.mode = target.mode;
            cur.stages = target.stages;

            // Ramp linearly to the new settings across the chunk's oversampled samples.
            const int osLen = len * factor;
            auto* data = osBlock.getChannelPointer (static_cast<size_t> (ch)) + c0 * factor;
            const auto from = cur;
            const float toneFrom = tone;
            auto& folder = folders[static_cast<size_t> (ch)];
            for (int i = 0; i < osLen; ++i)
            {
                const float a = static_cast<float> (i + 1) / static_cast<float> (osLen);
                auto s = from;
                s.lerpTowards (target, a);
                data[i] = folder.process (data[i], s, toneFrom + (toneTarget - toneFrom) * a);
            }
            cur = target;
            tone = toneTarget;

            if (ch == 0)
            {
                uiFold.driveGain.store (target.driveGain, std::memory_order_relaxed);
                uiFold.foldGain.store (target.foldGain, std::memory_order_relaxed);
                uiFold.offset.store (target.offset, std::memory_order_relaxed);
                uiFold.offsetOut.store (target.offsetOut, std::memory_order_relaxed);
                uiFold.stageGain.store (target.stageGain, std::memory_order_relaxed);
                uiFold.mix.store (target.mix, std::memory_order_relaxed);
                uiFold.mode.store (target.mode, std::memory_order_relaxed);
                uiFold.stages.store (target.stages, std::memory_order_relaxed);
            }
        }
        firstChunk = false;
    }
    lfoValue.store (lfoL, std::memory_order_relaxed);

    if (osIndex > 0)
        oversamplers[static_cast<size_t> (osIndex - 1)]->processSamplesDown (block);

    // ---- output gain, scope, meters
    float outPk = 0.0f;
    for (int i = 0; i < num; ++i)
    {
        const float g = outGain.getNextValue();
        float mono = 0.0f;
        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* d = buffer.getWritePointer (ch, start + i);
            *d *= g;
            mono += *d;
        }
        mono /= static_cast<float> (numCh);
        outPk = juce::jmax (outPk, std::abs (mono));

        float delayedIn = scopeIn[i];
        if (scopeDelayLen > 0)
        {
            scopeDelay[static_cast<size_t> (scopeDelayPos)] = scopeIn[i];
            scopeDelayPos = (scopeDelayPos + 1) % (scopeDelayLen + 1);
            delayedIn = scopeDelay[static_cast<size_t> (scopeDelayPos)];
        }
        scope.push (delayedIn, mono);
    }
    inPeak.store (juce::jmax (inPk, inPeak.load (std::memory_order_relaxed)), std::memory_order_relaxed);
    outPeak.store (juce::jmax (outPk, outPeak.load (std::memory_order_relaxed)), std::memory_order_relaxed);
}

rave::FoldSettings RaveFolderProcessor::getUiFoldSettings() const
{
    rave::FoldSettings s;
    s.driveGain = uiFold.driveGain.load();
    s.foldGain  = uiFold.foldGain.load();
    s.offset    = uiFold.offset.load();
    s.offsetOut = uiFold.offsetOut.load();
    s.stageGain = uiFold.stageGain.load();
    s.mix       = uiFold.mix.load();
    s.mode      = uiFold.mode.load();
    s.stages    = uiFold.stages.load();
    return s;
}

// ---- presets as host programs
int RaveFolderProcessor::getNumPrograms() { return presets::count; }

const juce::String RaveFolderProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, presets::count) ? juce::String (presets::list[index].name) : juce::String();
}

void RaveFolderProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, presets::count)) return;
    currentPreset = index;
    const auto& preset = presets::list[index];

    for (auto* param : getParameters())
    {
        auto* withId = dynamic_cast<juce::RangedAudioParameter*> (param);
        if (withId == nullptr) continue;
        const auto id = withId->getParameterID();
        if (id == ids::lights || id == ids::scopeTime || id == ids::oversampling) continue;   // display / quality settings stay

        float norm = withId->getDefaultValue();
        for (const auto& [key, value] : preset.values)
            if (id == key) norm = withId->convertTo0to1 (value);
        withId->beginChangeGesture();
        withId->setValueNotifyingHost (norm);
        withId->endChangeGesture();
    }
}

// ---- state
void RaveFolderProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void RaveFolderProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentPreset = juce::jlimit (0, presets::count - 1, static_cast<int> (tree.getProperty ("preset", 0)));
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* RaveFolderProcessor::createEditor() { return new RaveFolderEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RaveFolderProcessor(); }
