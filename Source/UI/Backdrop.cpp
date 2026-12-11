// Rave Folder - the backdrop (see Backdrop.h)
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Backdrop.h"
#include "Theme.h"

namespace backdrop
{
    static void gradient (juce::Graphics& g, juce::Rectangle<float> b)
    {
        g.setGradientFill (juce::ColourGradient (theme::col::bgTop, b.getCentreX(), b.getY(),
                                                 theme::col::bgBottom, b.getCentreX(), b.getBottom(), false));
        g.fillRect (b);
    }

    static void grid (juce::Graphics& g, juce::Rectangle<float> b)   // the retro floor grid
    {
        const float horizon = b.getY() + b.getHeight() * 0.62f;
        g.setColour (theme::col::pink.withAlpha (0.08f));
        for (int i = 0; i < 12; ++i)
        {
            const float k = (static_cast<float> (i) + 0.5f) / 12.0f;
            const float y = horizon + (b.getBottom() - horizon) * k * k;
            g.drawHorizontalLine (juce::roundToInt (y), b.getX(), b.getRight());
        }
        for (int i = -10; i <= 10; ++i)
        {
            const float fi = static_cast<float> (i);
            g.drawLine (b.getCentreX() + fi * 10.0f, horizon, b.getCentreX() + fi * b.getWidth() * 0.13f, b.getBottom(), 1.0f);
        }
    }

    static void logo (juce::Graphics& g, juce::Rectangle<float> area)   // the neon logo, pink to cyan
    {
        const auto font = theme::display (40.0f);
        juce::GlyphArrangement ga;
        ga.addLineOfText (font, "RAVE FOLDER", area.getX(), area.getY() + 38.0f);
        juce::Path text;
        ga.createPath (text);
        const auto tb = text.getBounds();
        const auto c1 = theme::col::pink, c2 = theme::col::cyan;
        g.setGradientFill (juce::ColourGradient (c1.withAlpha (0.09f), tb.getX(), 0, c2.withAlpha (0.09f), tb.getRight(), 0, false));
        g.strokePath (text, juce::PathStrokeType (12.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (c1.withAlpha (0.22f), tb.getX(), 0, c2.withAlpha (0.22f), tb.getRight(), 0, false));
        g.strokePath (text, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (c1, tb.getX(), 0, c2, tb.getRight(), 0, false));
        g.strokePath (text, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colours::white.withAlpha (0.92f));
        g.fillPath (text);
        g.setFont (theme::mono (13.0f));
        g.setColour (theme::col::dim);
        g.drawText ("WAVEFOLDER  //  OSCILLOSCOPE  //  LFO", juce::Rectangle<float> (tb.getX() + 2.0f, tb.getBottom() + 4.0f, 400.0f, 16.0f),
                    juce::Justification::centredLeft);
    }

    static void glowsticks (juce::Graphics& g, juce::Rectangle<float> area)
    {
    // A few crossed glowsticks as a header ornament, still.
    const juce::Colour cols[] = { theme::col::lime, theme::col::pink, theme::col::cyan, theme::col::yellow };
    for (int i = 0; i < 4; ++i)
    {
        const float fi = static_cast<float> (i);
        const float cx = area.getX() + area.getWidth() * (0.15f + 0.23f * fi);
        const float cy = area.getCentreY() + 3.0f * std::sin (fi * 1.3f);
        const float angle = (i % 2 == 0 ? 0.45f : -0.45f) + 0.12f * std::sin (fi);
        const float half = area.getHeight() * 0.42f;
        const juce::Point<float> d (std::sin (angle) * half, -std::cos (angle) * half);
        const auto c = cols[i];
        theme::glowLine (g, { juce::Point<float> (cx, cy) - d, juce::Point<float> (cx, cy) + d * 0.78f }, c, 6.0f, 0.85f);
        // dark cap
        const auto capA = juce::Point<float> (cx, cy) + d * 0.80f, capB = juce::Point<float> (cx, cy) + d;
        g.setColour (juce::Colour (0xff1c1428));
        g.drawLine ({ capA, capB }, 6.5f);
    }
}

    void paint (juce::Graphics& g, juce::Rectangle<float> b)
    {
        gradient (g, b);
        grid (g, b);
        logo (g, { 24.0f, 6.0f, 360.0f, 70.0f });
        glowsticks (g, { 378.0f, 14.0f, 150.0f, 56.0f });
    }
}
