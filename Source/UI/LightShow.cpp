// Rave Folder - animated background: lasers, moving spotlights, haze, glowsticks
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "LightShow.h"
#include "Theme.h"

void LightShow::advance (float dt, float level, float lfo, float intensity)
{
    t += dt;
    const float target = juce::jlimit (0.0f, 1.0f, level * 1.4f);
    energy += (target - energy) * (target > energy ? 0.35f : 0.06f);
    lfoValue += (lfo - lfoValue) * 0.5f;
    amount = intensity;
}

void LightShow::paintBackground (juce::Graphics& g, juce::Rectangle<float> b) const
{
    g.setGradientFill (juce::ColourGradient (theme::col::bgTop, b.getCentreX(), b.getY(),
                                             theme::col::bgBottom, b.getCentreX(), b.getBottom(), false));
    g.fillRect (b);

    // retro floor grid
    {
        const float horizon = b.getY() + b.getHeight() * 0.62f;
        g.setColour (theme::col::pink.withAlpha (0.07f + 0.05f * energy * amount));
        const float scroll = std::fmod (t * 0.6f, 1.0f);
        for (int i = 0; i < 12; ++i)
        {
            const float k = (static_cast<float> (i) + scroll) / 12.0f;
            const float y = horizon + (b.getBottom() - horizon) * k * k;
            g.drawHorizontalLine (juce::roundToInt (y), b.getX(), b.getRight());
        }
        for (int i = -10; i <= 10; ++i)
        {
            const float fi = static_cast<float> (i);
            g.drawLine (b.getCentreX() + fi * 10.0f, horizon, b.getCentreX() + fi * b.getWidth() * 0.13f, b.getBottom(), 1.0f);
        }
    }

    if (amount <= 0.001f) return;
    const float a = amount;
    const float w = b.getWidth(), h = b.getHeight();

    // moving coloured spotlights
    for (int i = 0; i < 5; ++i)
    {
        const float fi = static_cast<float> (i);
        const float hueI = std::fmod (hue() + fi * 0.21f, 1.0f);
        const auto c = juce::Colour::fromHSV (hueI, 0.9f, 1.0f, 1.0f);
        const float cx = b.getX() + w * (0.5f + 0.45f * std::sin (t * (0.17f + 0.05f * fi) + fi * 1.7f));
        const float cy = b.getY() + h * (0.5f + 0.42f * std::cos (t * (0.13f + 0.04f * fi) + fi * 2.3f));
        const float rad = h * (0.42f + 0.08f * std::sin (t * 0.7f + fi));
        g.setGradientFill (juce::ColourGradient (c.withAlpha ((0.16f + 0.16f * energy) * a), cx, cy,
                                                 c.withAlpha (0.0f), cx + rad, cy, true));
        g.fillEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);
    }

    // laser fans from three emitters along the top
    const juce::Point<float> emitters[] = { { b.getX() + w * 0.04f, b.getY() - 4.0f },
                                            { b.getCentreX(), b.getY() - 4.0f },
                                            { b.getRight() - w * 0.04f, b.getY() - 4.0f } };
    const float baseAngles[] = { 0.55f, 0.0f, -0.55f };
    const float len = w * 1.6f;
    for (int e = 0; e < 3; ++e)
    {
        const auto c = juce::Colour::fromHSV (std::fmod (hue() + 0.33f * static_cast<float> (e) + 0.5f, 1.0f), 0.95f, 1.0f, 1.0f);
        const int beams = e == 1 ? 7 : 5;
        for (int k = 0; k < beams; ++k)
        {
            const float fk = static_cast<float> (k) - static_cast<float> (beams - 1) * 0.5f;
            const float sweep = 0.35f * std::sin (t * (0.45f + 0.07f * static_cast<float> (e)) + static_cast<float> (e) * 2.1f);
            const float angle = baseAngles[e] + sweep + fk * (0.16f + 0.05f * std::sin (t * 0.3f)) + lfoValue * 0.12f;
            const auto end = emitters[e] + juce::Point<float> (std::sin (angle) * len, std::cos (angle) * len);
            theme::glowLine (g, { emitters[e], end }, c, 1.1f, (0.25f + 0.35f * energy) * a);
        }
        g.setColour (c.withAlpha (0.6f * a));
        g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre (emitters[e].translated (0.0f, 5.0f)));
    }

    // haze
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.025f * a), b.getCentreX(), b.getY(),
                                             juce::Colours::transparentWhite, b.getCentreX(), b.getY() + h * 0.5f, false));
    g.fillRect (b);
}

void LightShow::paintLogo (juce::Graphics& g, juce::Rectangle<float> area) const
{
    const auto font = theme::display (40.0f);
    juce::GlyphArrangement ga;
    ga.addLineOfText (font, "RAVE FOLDER", area.getX(), area.getY() + 38.0f);
    juce::Path text;
    ga.createPath (text);
    const auto tb = text.getBounds();

    const auto c1 = juce::Colour::fromHSV (hue(), 1.0f, 1.0f, 1.0f);
    const auto c2 = juce::Colour::fromHSV (std::fmod (hue() + 0.35f, 1.0f), 1.0f, 1.0f, 1.0f);
    const float glow = 0.7f + 0.3f * energy;

    g.setGradientFill (juce::ColourGradient (c1.withAlpha (0.10f * glow), tb.getX(), 0, c2.withAlpha (0.10f * glow), tb.getRight(), 0, false));
    g.strokePath (text, juce::PathStrokeType (12.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setGradientFill (juce::ColourGradient (c1.withAlpha (0.25f * glow), tb.getX(), 0, c2.withAlpha (0.25f * glow), tb.getRight(), 0, false));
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

void LightShow::paintGlowsticks (juce::Graphics& g, juce::Rectangle<float> area) const
{
    // A few crossed glowsticks as a header ornament, gently bobbing.
    const juce::Colour cols[] = { theme::col::lime, theme::col::pink, theme::col::cyan, theme::col::yellow };
    for (int i = 0; i < 4; ++i)
    {
        const float fi = static_cast<float> (i);
        const float cx = area.getX() + area.getWidth() * (0.15f + 0.23f * fi);
        const float cy = area.getCentreY() + 3.0f * std::sin (t * 1.6f + fi * 1.3f);
        const float angle = (i % 2 == 0 ? 0.45f : -0.45f) + 0.12f * std::sin (t * 1.1f + fi);
        const float half = area.getHeight() * 0.42f;
        const juce::Point<float> d (std::sin (angle) * half, -std::cos (angle) * half);
        const auto c = cols[i];
        theme::glowLine (g, { juce::Point<float> (cx, cy) - d, juce::Point<float> (cx, cy) + d * 0.78f }, c, 6.0f, 0.75f + 0.25f * energy);
        // dark cap
        const auto capA = juce::Point<float> (cx, cy) + d * 0.80f, capB = juce::Point<float> (cx, cy) + d;
        g.setColour (juce::Colour (0xff1c1428));
        g.drawLine ({ capA, capB }, 6.5f);
    }
}
