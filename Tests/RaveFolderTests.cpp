// Rave Folder - test program
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Usage: RaveFolderTests [output-dir]   (writes editor.png there)

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include <cstdio>

namespace
{
    int failures = 0;
    void check (bool ok, const juce::String& what)
    {
        std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8());
        if (! ok) ++failures;
    }

    void setParam (RaveFolderProcessor& p, const char* id, float value)
    {
        auto* param = p.apvts.getParameter (id);
        param->setValueNotifyingHost (param->convertTo0to1 (value));
    }

    struct FakePlayHead : juce::AudioPlayHead
    {
        double ppq = 0.0, bpm = 128.0;
        bool playing = true;
        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setBpm (bpm);
            info.setPpqPosition (ppq);
            info.setIsPlaying (playing);
            return info;
        }
    };

    // Renders `seconds` of a sine through the processor; returns the output (left channel).
    std::vector<float> render (RaveFolderProcessor& p, double fs, float freq, float amp, double seconds, int block = 512,
                               FakePlayHead* head = nullptr)
    {
        const int total = static_cast<int> (seconds * fs);
        std::vector<float> out;
        out.reserve (static_cast<size_t> (total));
        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer midi;
        double phase = 0.0;
        for (int done = 0; done < total; done += block)
        {
            const int n = juce::jmin (block, total - done);
            buf.setSize (2, n, false, false, true);
            for (int i = 0; i < n; ++i)
            {
                const float s = amp * static_cast<float> (std::sin (phase));
                phase += juce::MathConstants<double>::twoPi * freq / fs;
                buf.setSample (0, i, s);
                buf.setSample (1, i, s);
            }
            p.processBlock (buf, midi);
            if (head) head->ppq += n / fs * head->bpm / 60.0;
            for (int i = 0; i < n; ++i) out.push_back (buf.getSample (0, i));
        }
        return out;
    }

    // Magnitude of harmonic h of `freq` (Goertzel over the last `len` samples).
    double harmonic (const std::vector<float>& x, double fs, double freq, int h, int len)
    {
        const double w = juce::MathConstants<double>::twoPi * freq * h / fs;
        const double coeff = 2.0 * std::cos (w);
        double s1 = 0.0, s2 = 0.0;
        for (size_t i = x.size() - static_cast<size_t> (len); i < x.size(); ++i)
        {
            const double s = x[i] + coeff * s1 - s2;
            s2 = s1; s1 = s;
        }
        return std::sqrt (s1 * s1 + s2 * s2 - coeff * s1 * s2) / (len * 0.5);
    }

    bool allFinite (const std::vector<float>& x, float limit = 8.0f)
    {
        for (float v : x) if (! std::isfinite (v) || std::abs (v) > limit) return false;
        return true;
    }

    double rms (const std::vector<float>& x, size_t from, size_t len)
    {
        double s = 0.0;
        for (size_t i = from; i < from + len; ++i) s += static_cast<double> (x[i]) * x[i];
        return std::sqrt (s / static_cast<double> (len));
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const double fs = 48000.0;
    const float f0 = 187.5f;   // exact bin at 48 kHz

    // ---- 1. FOLD 0 is bypass (YF-21 behaviour), and folding adds harmonics
    {
        RaveFolderProcessor p;
        p.prepareToPlay (fs, 512);
        setParam (p, ids::lfoOn, 0.0f);
        setParam (p, ids::fold, 0.0f);
        auto clean = render (p, fs, f0, 0.5f, 0.5);
        const double h3clean = harmonic (clean, fs, f0, 3, 9600);
        check (h3clean < 0.002, "fold 0 is clean (3rd harmonic " + juce::String (h3clean, 5) + ")");

        setParam (p, ids::fold, 0.7f);
        auto folded = render (p, fs, f0, 0.5f, 0.5);
        double rich = 0.0;
        for (int h = 2; h <= 15; ++h) rich += harmonic (folded, fs, f0, h, 9600);
        check (rich > 0.2, "fold 0.7 adds harmonics (sum h2..h15 = " + juce::String (rich, 3) + ")");
        check (allFinite (folded), "folded output finite and bounded");
    }

    // ---- 2. every mode, stage count and oversampling factor runs clean
    for (int os = 0; os < 4; ++os)
    {
        RaveFolderProcessor p;
        p.prepareToPlay (fs, 256);
        setParam (p, ids::oversampling, static_cast<float> (os));
        bool ok = true;
        double minRich = 1e9;
        for (int mode = 0; mode < 4; ++mode)
            for (int st = 1; st <= 4; ++st)
            {
                setParam (p, ids::mode, static_cast<float> (mode));
                setParam (p, ids::stages, static_cast<float> (st));
                setParam (p, ids::fold, 0.8f);
                setParam (p, ids::symmetry, 0.3f);
                auto y = render (p, fs, f0, 0.8f, 0.15, 256);
                ok = ok && allFinite (y);
                double rich = 0.0;
                for (int h = 2; h <= 9; ++h) rich += harmonic (y, fs, f0, h, 4800);
                minRich = juce::jmin (minRich, rich);
            }
        // (WRAP x4 puts nearly everything above h9, and less aliasing at 8x means less in the low bins.)
        check (ok && minRich > 0.01, "oversampling " + params::oversamplingNames[os] + ": all modes x stages finite, min harmonics "
                                         + juce::String (minRich, 3) + ", latency " + juce::String (p.getLatencySamples()));
    }

    // ---- 2b. The fold-curve display is the curve you hear: compare h2..h5 of the audio
    //          (8x, tone open) with the same harmonics of the static transfer function.
    {
        RaveFolderProcessor p;
        p.prepareToPlay (fs, 512);
        setParam (p, ids::oversampling, 3.0f);
        setParam (p, ids::lfoOn, 0.0f);
        setParam (p, ids::fold, 0.4f);
        setParam (p, ids::symmetry, 0.25f);
        auto y = render (p, fs, f0, 0.6f, 0.5);
        const auto s = rave::FoldSettings::make (0.0f, 0.4f, 0.25f, 1.0f, 0, 1);
        std::vector<float> ref (9600);
        for (size_t i = 0; i < ref.size(); ++i)
            ref[i] = rave::foldStatic (s, 0.6f * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * f0 * static_cast<double> (i) / fs)));
        double worst = 0.0;
        for (int h = 2; h <= 5; ++h)
        {
            const double a = harmonic (y, fs, f0, h, 9600), b = harmonic (ref, fs, f0, h, 9600);
            worst = juce::jmax (worst, std::abs (a - b) / juce::jmax (0.01, b));
        }
        check (worst < 0.05, "audio harmonics match the displayed fold curve (worst error " + juce::String (worst * 100.0, 2) + " %)");
    }

    // ---- 3. LFO modulation moves the sound over time (free mode)
    {
        RaveFolderProcessor p;
        p.prepareToPlay (fs, 512);
        setParam (p, ids::lfoOn, 1.0f);
        setParam (p, ids::lfoSync, 0.0f);
        setParam (p, ids::lfoRate, 2.0f);
        setParam (p, ids::lfoWave, 4.0f);   // square
        setParam (p, ids::fold, 0.5f);
        setParam (p, ids::mix, 0.5f);
        setParam (p, ids::modMix, -1.0f);   // square LFO gates the effect
        setParam (p, ids::modFold, 0.0f);
        auto y = render (p, fs, f0, 0.5f, 1.0);
        // Count harmonic content in 50 ms windows; it should swing between two levels.
        double lo = 1e9, hi = 0.0;
        for (int wnd = 2; wnd < 20; ++wnd)
        {
            std::vector<float> seg (y.begin() + wnd * 2400, y.begin() + (wnd + 1) * 2400);
            const double h3 = harmonic (seg, fs, f0, 3, 2400);
            lo = juce::jmin (lo, h3); hi = juce::jmax (hi, h3);
        }
        check (hi > lo * 3.0 && hi > 0.02, "square LFO on MIX gates the folding (h3 " + juce::String (lo, 4) + " .. " + juce::String (hi, 4) + ")");
    }

    // ---- 4. Synced LFO follows the host position
    {
        RaveFolderProcessor p;
        FakePlayHead head;
        p.setPlayHead (&head);
        p.prepareToPlay (fs, 512);
        setParam (p, ids::lfoSync, 1.0f);
        setParam (p, ids::lfoDiv, 6.0f);   // 1/4 note
        setParam (p, ids::lfoWave, 2.0f);  // saw up
        head.ppq = 0.25;                   // a quarter into the beat
        render (p, fs, f0, 0.5f, 512.0 / fs, 512, &head);
        // After one block the saw should be at ~ (0.25 + block beats) of its cycle.
        const double expectedPos = 0.25 + 512.0 / fs * 128.0 / 60.0;
        const float expected = static_cast<float> (2.0 * expectedPos - 1.0);
        const float got = p.lfoValue.load();
        check (std::abs (got - expected) < 0.02f, "sync: saw LFO locked to host beat (expected " + juce::String (expected, 3)
                                                      + ", got " + juce::String (got, 3) + ")");
    }

    // ---- 5. Stereo spread puts the two channels out of step
    {
        RaveFolderProcessor p;
        p.prepareToPlay (fs, 512);
        setParam (p, ids::lfoSync, 0.0f);
        setParam (p, ids::lfoRate, 1.0f);
        setParam (p, ids::lfoStereo, 180.0f);
        setParam (p, ids::modFold, 1.0f);
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer midi;
        double diff = 0.0;
        double ph = 0.0;
        for (int b = 0; b < 40; ++b)
        {
            for (int i = 0; i < 512; ++i) { const float s = 0.5f * static_cast<float> (std::sin (ph)); ph += 0.0245; buf.setSample (0, i, s); buf.setSample (1, i, s); }
            p.processBlock (buf, midi);
            for (int i = 0; i < 512; ++i) diff += std::abs (buf.getSample (0, i) - buf.getSample (1, i));
        }
        check (diff / (40.0 * 512.0) > 0.01, "stereo 180 deg makes L and R differ (mean |L-R| " + juce::String (diff / (40.0 * 512.0), 4) + ")");
    }

    // ---- 6. Oversized host blocks, mono layout
    {
        RaveFolderProcessor p;
        p.prepareToPlay (fs, 128);
        auto y = render (p, fs, f0, 0.5f, 0.2, 1000);   // bigger than announced
        check (allFinite (y), "blocks larger than prepared are handled");

        RaveFolderProcessor m;
        juce::AudioProcessor::BusesLayout mono;
        mono.inputBuses.add (juce::AudioChannelSet::mono());
        mono.outputBuses.add (juce::AudioChannelSet::mono());
        check (m.setBusesLayout (mono), "mono layout accepted");
        m.prepareToPlay (fs, 256);
        juce::AudioBuffer<float> buf (1, 256);
        juce::MidiBuffer midi;
        for (int i = 0; i < 256; ++i) buf.setSample (0, i, 0.5f * std::sin (i * 0.05f));
        m.processBlock (buf, midi);
        bool ok = true;
        for (int i = 0; i < 256; ++i) ok = ok && std::isfinite (buf.getSample (0, i));
        check (ok, "mono processing finite");
    }

    // ---- 7. Presets and state round trip
    {
        RaveFolderProcessor p;
        p.prepareToPlay (fs, 512);
        bool presetsOk = true;
        for (int i = 0; i < presets::count; ++i)
        {
            p.setCurrentProgram (i);
            auto y = render (p, fs, f0, 0.7f, 0.25);
            presetsOk = presetsOk && allFinite (y) && rms (y, 4800, 4800) > 0.01;
        }
        check (presetsOk, juce::String (presets::count) + " presets all produce sound, finite");

        p.setCurrentProgram (3);
        setParam (p, ids::drive, 7.5f);
        juce::MemoryBlock state;
        p.getStateInformation (state);
        RaveFolderProcessor q;
        q.setStateInformation (state.getData(), static_cast<int> (state.getSize()));
        const float d = q.apvts.getRawParameterValue (ids::drive)->load();
        check (std::abs (d - 7.5f) < 0.02f && q.getCurrentProgram() == 3, "state round trip (drive " + juce::String (d, 2) + ", preset "
                                                                             + juce::String (q.getCurrentProgram()) + ")");
    }

    // ---- 8. Editor screenshot with a live signal on the scope
    {
        RaveFolderProcessor p;
        p.prepareToPlay (fs, 512);
        p.setCurrentProgram (2);   // GLOWSTICK WOBBLE
        setParam (p, ids::lfoSync, 0.0f);
        setParam (p, ids::lfoRate, 0.5f);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        auto* editor = dynamic_cast<RaveFolderEditor*> (ed.get());
        for (int frame = 0; frame < 40; ++frame)
        {
            render (p, fs, 110.0f, 0.7f, 1.0 / 30.0);
            editor->refresh (1.0f / 30.0f);
        }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const auto dir = juce::File (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
        auto f = dir.getChildFile ("editor.png");
        f.deleteFile();
        if (auto os = f.createOutputStream())
        {
            juce::PNGImageFormat png;
            png.writeImageToStream (img, *os);
        }
        check (f.existsAsFile(), "editor screenshot written: " + f.getFullPathName());

        // 2x version for the PDF manual
        auto img2 = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        auto f2 = dir.getChildFile ("editor@2x.png");
        f2.deleteFile();
        if (auto os = f2.createOutputStream())
        {
            juce::PNGImageFormat png;
            png.writeImageToStream (img2, *os);
        }
    }

    // ---- 9. Editor paint cost. It runs on the host's UI thread (Direct2D on Windows): a frame that takes longer than
    //          the timer's 33 ms starves the host, which is how 1.0.0 froze Cubase. A tick repaints only what moves.
    {
        RaveFolderProcessor p;
        p.prepareToPlay (fs, 512);
        p.setCurrentProgram (2);   // GLOWSTICK WOBBLE: the LFO on, so the knobs and glowsticks move too
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        auto* editor = dynamic_cast<RaveFolderEditor*> (ed.get());
        for (float scale : { 1.0f, 2.0f })
        {
            double full = 0.0, tick = 0.0;
            const int frames = 60;
            for (int frame = 0; frame < frames + 5; ++frame)
            {
                render (p, fs, 110.0f, 0.7f, 1.0 / 30.0);
                editor->refresh (1.0f / 30.0f);
                auto t0 = juce::Time::getMillisecondCounterHiRes();
                auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);
                const double f = juce::Time::getMillisecondCounterHiRes() - t0;
                // a tick: the areas refresh() repaints
                t0 = juce::Time::getMillisecondCounterHiRes();
                for (auto r : { juce::Rectangle<int> (32, 112, 592, 252), juce::Rectangle<int> (742, 112, 286, 252),
                                juce::Rectangle<int> (1010, 404, 26, 140), juce::Rectangle<int> (30, 650, 330, 64),
                                juce::Rectangle<int> (162, 406, 600, 140), juce::Rectangle<int> (664, 582, 365, 124) })
                    auto part = ed->createComponentSnapshot (r, true, scale);
                const double t = juce::Time::getMillisecondCounterHiRes() - t0;
                if (frame >= 5) { full += f; tick += t; }
            }
            full /= frames;
            tick /= frames;
            std::printf ("  paint at %.0fx (software renderer): a tick %.1f ms, the whole window %.1f ms\n", scale, tick, full);
            if (scale == 1.0f)
                check (tick < 12.0, "a tick's repaint stays well inside the 33 ms frame (" + juce::String (tick, 1) + " ms)");
        }
    }

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
