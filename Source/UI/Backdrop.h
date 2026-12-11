// Rave Folder - the backdrop: background gradient, floor grid, neon logo and glowstick ornaments
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// A still picture, drawn once into the editor's background image. (Until 1.0.1 this was an animated light show:
// lasers, spotlights, a scrolling grid and a hue-cycling logo. Redrawing the whole window 30 times a second made the
// editor heavy enough to freeze hosts on Windows, so it is still now.)

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace backdrop
{
    void paint (juce::Graphics&, juce::Rectangle<float> bounds);   // all of it, for the given window bounds
}
