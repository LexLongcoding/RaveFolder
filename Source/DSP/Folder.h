// Rave Folder - wavefolder core
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Built on the WaveFolder from Bassline YF-21 (Copyright (C) 2026 LexLongcoding,
// AGPL-3.0-or-later, https://github.com/LexLongcoding/BasslineYF21). The SINE mode
// keeps YF-21's transfer curve, gain law (1 + FOLD * 7), symmetry offset (SYM * 0.9),
// 0.8 output scaling, DC blocker and "FOLD 0 = bypass" fade-in. Rave Folder adds
// input drive, three more fold shapes, cascaded stages, a tone filter and a dry/wet
// mix that runs inside the oversampled domain.

#pragma once
#include <cmath>

namespace rave
{
    constexpr float halfPi = 1.5707963267948966f;
    constexpr float twoPi  = 6.283185307179586f;

    // From YF-21: one-pole DC blocker at ~12 Hz.
    struct DcBlocker
    {
        float r = 0.999f, x1 = 0.0f, y1 = 0.0f;
        void set (double fs) { r = static_cast<float> (1.0 - 6.283185307179586 * 12.0 / fs); }
        float process (float x) { const float y = x - x1 + r * y1; x1 = x; y1 = y; return y; }
        void reset() { x1 = y1 = 0.0f; }
    };

    inline float fastTanh (float x)
    {
        if (x > 4.5f) return 1.0f;
        if (x < -4.5f) return -1.0f;
        const float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    enum FoldMode { Sine = 0, Triangle, Warm, Wrap, numFoldModes };

    // Each shape is the identity-ish curve on -1..1 that folds back beyond it.
    inline float foldShape (int mode, float u)
    {
        switch (mode)
        {
            case Triangle:   // linear fold, bright and buzzy (classic "west coast" triangle folder)
            {
                float t = (u + 1.0f) * 0.25f;
                t -= std::floor (t);
                return 1.0f - 4.0f * std::fabs (t - 0.5f);
            }
            case Warm:       // sine fold pushed into a soft saturator: rounder peaks, more body
            {
                constexpr float norm = 1.0f / 0.92166855f;   // 1 / tanh(1.6)
                return fastTanh (1.6f * std::sin (u * halfPi)) * norm;
            }
            case Wrap:       // wrap-around: past the edge it jumps to the other side. Harsh, digital.
            {
                float t = (u + 1.0f) * 0.5f;
                t -= std::floor (t);
                return 2.0f * t - 1.0f;
            }
            case Sine:       // YF-21's curve
            default:
                return std::sin (u * halfPi);
        }
    }

    // Everything one sample of folding needs. Derived from the knob values by make().
    struct FoldSettings
    {
        float driveGain = 1.0f;   // input drive (linear)
        float foldGain  = 1.0f;   // YF-21: 1 + fold * 7
        float offset    = 0.0f;   // YF-21: sym * 0.9
        float offsetOut = 0.0f;   // shape(offset): keeps silence at zero
        float stageGain = 1.0f;   // gain into stages 2..4
        float mix       = 0.0f;   // effective dry/wet, includes the FOLD-0 fade-in
        int mode = Sine, stages = 1;

        static FoldSettings make (float driveDb, float fold, float symmetry, float mixAmount, int mode, int stages)
        {
            FoldSettings s;
            s.driveGain = std::pow (10.0f, driveDb / 20.0f);
            s.foldGain  = 1.0f + fold * 7.0f;
            s.offset    = symmetry * 0.9f;
            s.offsetOut = foldShape (mode, s.offset);
            s.stageGain = 1.0f + fold * 3.0f;
            s.mix       = mixAmount * (fold * 12.0f < 1.0f ? fold * 12.0f : 1.0f);   // FOLD 0 = bypass
            s.mode = mode;
            s.stages = stages < 1 ? 1 : (stages > 4 ? 4 : stages);
            return s;
        }

        // Linear blend, used to ramp settings across a block (mode and stages are not blended).
        void lerpTowards (const FoldSettings& t, float a)
        {
            driveGain += (t.driveGain - driveGain) * a;
            foldGain  += (t.foldGain - foldGain) * a;
            offset    += (t.offset - offset) * a;
            offsetOut += (t.offsetOut - offsetOut) * a;
            stageGain += (t.stageGain - stageGain) * a;
            mix       += (t.mix - mix) * a;
        }
    };

    // The static wet curve (no DC blocker / tone filter). Shared by the DSP and the
    // transfer-curve display so the picture is exactly what you hear.
    inline float foldWet (const FoldSettings& s, float x)
    {
        float y = foldShape (s.mode, x * s.driveGain * s.foldGain + s.offset) - s.offsetOut;
        for (int k = 1; k < s.stages; ++k)
            y = foldShape (s.mode, y * s.stageGain);
        return y * 0.8f;
    }

    inline float foldStatic (const FoldSettings& s, float x)
    {
        return x + (foldWet (s, x) - x) * s.mix;
    }

    // One channel of the folder, running at the oversampled rate.
    class FolderChannel
    {
    public:
        void setSampleRate (double fs) { dc.set (fs); }
        void reset() { dc.reset(); toneZ = 0.0f; }

        // toneCoef: one-pole low-pass coefficient (1 = open).
        float process (float x, const FoldSettings& s, float toneCoef)
        {
            if (s.mix <= 0.0f) { toneZ = 0.0f; dc.reset(); return x; }
            const float wet = dc.process (foldWet (s, x));
            toneZ += toneCoef * (wet - toneZ);
            return x + (toneZ - x) * s.mix;
        }

    private:
        DcBlocker dc;
        float toneZ = 0.0f;
    };

    inline float toneCoefficient (float cutoffHz, double sampleRate, bool open)
    {
        if (open) return 1.0f;
        const float a = 1.0f - static_cast<float> (std::exp (-6.283185307179586 * cutoffHz / sampleRate));
        return a > 1.0f ? 1.0f : a;
    }
}
