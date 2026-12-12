// Rave Folder - the backdrop: background gradient, floor grid, neon logo and glowstick ornaments
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// A still picture, drawn once into the editor's background image, so the editor only repaints what moves.

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace backdrop
{
    void paint (juce::Graphics&, juce::Rectangle<float> bounds);   // all of it, for the given window bounds
}
