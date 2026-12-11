// Rave Folder - VST3 host test
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Loads the built .vst3 the way a DAW does, runs a sine through it, checks the
// output, state and editor. Usage: RaveFolderHostTest "path/to/Rave Folder.vst3"

#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdio>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc < 2) { std::printf ("usage: RaveFolderHostTest <plugin.vst3>\n"); return 2; }

    juce::VST3PluginFormat format;
    juce::OwnedArray<juce::PluginDescription> found;
    format.findAllTypesForFile (found, juce::String (argv[1]));
    if (found.isEmpty()) { std::printf ("FAIL  no plugin found in %s\n", argv[1]); return 1; }
    const auto& d = *found[0];
    std::printf ("found: %s (%s), effect=%d, in=%d out=%d, category=%s\n", d.name.toRawUTF8(), d.manufacturerName.toRawUTF8(),
                 d.isInstrument ? 0 : 1, d.numInputChannels, d.numOutputChannels, d.category.toRawUTF8());

    juce::String error;
    auto plugin = format.createInstanceFromDescription (d, 48000.0, 512, error);
    if (plugin == nullptr) { std::printf ("FAIL  couldn't load: %s\n", error.toRawUTF8()); return 1; }
    plugin->setPlayConfigDetails (2, 2, 48000.0, 512);
    plugin->prepareToPlay (48000.0, 512);
    std::printf ("parameters: %d, programs: %d, latency: %d\n", plugin->getParameters().size(), plugin->getNumPrograms(),
                 plugin->getLatencySamples());

    juce::AudioBuffer<float> buf (2, 512);
    double inSq = 0, diffSq = 0, outSq = 0; bool finite = true; long n = 0; double ph = 0;
    for (int b = 0; b < 100; ++b)
    {
        juce::MidiBuffer midi;
        for (int i = 0; i < 512; ++i)
        {
            const float s = 0.5f * static_cast<float> (std::sin (ph)); ph += 0.03;
            buf.setSample (0, i, s); buf.setSample (1, i, s);
            inSq += s * s;
        }
        juce::AudioBuffer<float> dry (buf);
        plugin->processBlock (buf, midi);
        for (int i = 0; i < 512; ++i)
        {
            const float v = buf.getSample (0, i);
            finite = finite && std::isfinite (v);
            outSq += v * v;
            diffSq += (v - dry.getSample (0, i)) * (v - dry.getSample (0, i));
            ++n;
        }
    }
    juce::MemoryBlock state;
    plugin->getStateInformation (state);
    plugin->setStateInformation (state.getData(), static_cast<int> (state.getSize()));

    std::unique_ptr<juce::AudioProcessorEditor> ed (plugin->createEditorIfNeeded());
    const bool editorOk = ed != nullptr && ed->getWidth() > 300;
    std::printf ("editor: %dx%d\n", ed ? ed->getWidth() : 0, ed ? ed->getHeight() : 0);
    ed.reset();
    plugin->releaseResources();

    const double outRms = std::sqrt (outSq / n), changed = std::sqrt (diffSq / n);
    const bool ok = finite && outRms > 0.05 && changed > 0.01 && ! d.isInstrument && state.getSize() > 500 && editorOk;
    std::printf ("%s  VST3 host test: out rms %.3f, difference from dry %.3f, state %d bytes\n", ok ? "PASS" : "FAIL",
                 outRms, changed, static_cast<int> (state.getSize()));
    return ok ? 0 : 1;
}
