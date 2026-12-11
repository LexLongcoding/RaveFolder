// Rave Folder - factory presets
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Values are in real units (dB, Hz, 0..1, choice index). Anything a preset leaves
// out goes back to its default, so every preset starts from a known state.

#pragma once
#include <initializer_list>
#include <utility>

namespace presets
{
    struct Preset
    {
        const char* name;
        std::initializer_list<std::pair<const char*, float>> values;
    };

    // Choice indexes - mode: 0 SINE 1 TRIANGLE 2 WARM 3 WRAP
    // wave: 0 SINE 1 TRI 2 SAW UP 3 SAW DN 4 SQUARE 5 PULSE 6 S&H 7 SMOOTH RND
    // div: 0 4BAR 1 2BAR 2 1BAR 3 1/2 4 1/2T 5 1/4. 6 1/4 7 1/4T 8 1/8. 9 1/8 10 1/8T 11 1/16. 12 1/16 13 1/16T 14 1/32
    inline const Preset list[] =
    {
        { "INIT", { } },
        { "ACID FOLD",        { { "drive", 4.0f }, { "fold", 0.45f }, { "symmetry", 0.2f }, { "tone", 6500.0f },
                                { "lfo_wave", 1 }, { "lfo_div", 9 }, { "mod_fold", 0.35f }, { "mod_sym", 0.15f } } },
        { "GLOWSTICK WOBBLE", { { "fold", 0.55f }, { "mode", 2 }, { "stages", 2 }, { "lfo_wave", 0 }, { "lfo_div", 10 },
                                { "mod_fold", 0.6f }, { "mod_tone", -0.25f }, { "lfo_stereo", 90.0f } } },
        { "LASER SWEEP",      { { "fold", 0.3f }, { "mode", 1 }, { "drive", 6.0f }, { "lfo_wave", 2 }, { "lfo_div", 2 },
                                { "mod_fold", 0.8f }, { "mod_drive", 0.2f }, { "lfo_stereo", 45.0f } } },
        { "WAREHOUSE GRIT",   { { "fold", 0.7f }, { "mode", 3 }, { "drive", 3.0f }, { "tone", 4200.0f }, { "mix", 0.6f },
                                { "lfo_wave", 6 }, { "lfo_div", 12 }, { "mod_sym", 0.5f } } },
        { "STROBE GATE",      { { "fold", 0.6f }, { "mode", 0 }, { "stages", 2 }, { "lfo_wave", 4 }, { "lfo_div", 12 },
                                { "mod_mix", -1.0f }, { "mod_fold", 0.0f } } },
        { "SUB HARMONICS",    { { "fold", 0.2f }, { "symmetry", 0.6f }, { "mode", 2 }, { "tone", 3000.0f },
                                { "lfo_wave", 7 }, { "lfo_div", 1 }, { "mod_sym", 0.4f }, { "mod_fold", 0.1f } } },
        { "HAPPY HARDCORE",   { { "fold", 0.65f }, { "mode", 1 }, { "stages", 3 }, { "drive", 2.0f }, { "output", -4.0f },
                                { "lfo_wave", 3 }, { "lfo_div", 9 }, { "mod_fold", -0.4f }, { "mod_tone", 0.3f }, { "tone", 9000.0f } } },
        { "CHILL OUT ROOM",   { { "fold", 0.25f }, { "mode", 2 }, { "tone", 2500.0f }, { "mix", 0.7f }, { "lfo_sync", 0 },
                                { "lfo_rate", 0.15f }, { "lfo_wave", 7 }, { "mod_fold", 0.4f }, { "mod_sym", 0.3f }, { "lfo_stereo", 120.0f } } },
        { "BROKEN SPEAKER",   { { "fold", 1.0f }, { "mode", 3 }, { "stages", 4 }, { "drive", 8.0f }, { "tone", 1800.0f },
                                { "output", -6.0f }, { "lfo_on", 0 }, { "mod_fold", 0.0f } } },
    };

    inline constexpr int count = static_cast<int> (sizeof (list) / sizeof (list[0]));
}
