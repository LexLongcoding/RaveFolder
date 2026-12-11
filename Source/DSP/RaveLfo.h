// Rave Folder - modulation LFO
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Grown from the Lfo in Bassline YF-21 (LexLongcoding, AGPL-3.0-or-later): same wave
// set plus PULSE, with the position kept as a running cycle count so it can be locked
// to the host's beat position (sync) or run free, and read at any phase offset (used
// for the stereo spread). Random waves are a hash of the cycle number, so both
// channels and the display always agree.

#pragma once
#include <cmath>
#include <cstdint>

namespace rave
{
    class RaveLfo
    {
    public:
        enum Wave { Sine = 0, Triangle, SawUp, SawDown, Square, Pulse, SampleHold, SmoothRandom, numWaves };

        void reset() { position = 0.0; }
        void setPosition (double cycles) { position = cycles; }
        double getPosition() const { return position; }

        void advance (double cycles)
        {
            position += cycles;
            if (position > 1.0e7) position -= 1.0e7;   // keep precision; whole cycles only
        }

        // Value (-1..1) at the current position plus a phase offset in cycles.
        float valueAt (int wave, double phaseOffset) const { return evaluate (wave, position + phaseOffset); }

        static float evaluate (int wave, double cyclePos)
        {
            const double n = std::floor (cyclePos);
            const float p = static_cast<float> (cyclePos - n);
            const auto cycle = static_cast<int64_t> (n);
            switch (wave)
            {
                case Triangle:   return p < 0.25f ? 4.0f * p : (p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f);
                case SawUp:      return 2.0f * p - 1.0f;
                case SawDown:    return 1.0f - 2.0f * p;
                case Square:     return p < 0.5f ? 1.0f : -1.0f;
                case Pulse:      return p < 0.25f ? 1.0f : -1.0f;
                case SampleHold: return random (cycle);
                case SmoothRandom:
                {
                    const float t = 0.5f - 0.5f * std::cos (3.14159265f * p);   // cosine ease (YF-21)
                    const float a = random (cycle - 1), b = random (cycle);
                    return a + (b - a) * t;
                }
                case Sine:
                default:         return std::sin (6.2831853f * p);
            }
        }

    private:
        static float random (int64_t cycle)
        {
            auto x = static_cast<uint32_t> (cycle) * 0x9E3779B1u + 0x2121u;
            x ^= x >> 16; x *= 0x85EBCA6Bu;
            x ^= x >> 13; x *= 0xC2B2AE35u;
            x ^= x >> 16;
            return static_cast<float> (x >> 8) / 8388608.0f - 1.0f;
        }

        double position = 0.0;
    };
}
