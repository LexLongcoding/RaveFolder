// Rave Folder - neon knob, glowstick slider, LFO wave button
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Controls.h"
#include "Theme.h"
#include "DSP/RaveLfo.h"

namespace
{
    constexpr float startAngle = juce::MathConstants<float>::pi * 1.22f;
    constexpr float endAngle   = juce::MathConstants<float>::pi * 2.78f;

    juce::Point<float> polar (juce::Point<float> c, float r, float angle)
    {
        return { c.x + r * std::sin (angle), c.y - r * std::cos (angle) };
    }
}

// ================================================================ RaveKnob
RaveKnob::RaveKnob (const juce::String& name, juce::Colour c, bool isBipolar)
    : colour (c), bipolar (isBipolar), label (name)
{
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    setRotaryParameters (startAngle, endAngle, true);
    setMouseDragSensitivity (220);
    setVelocityBasedMode (false);
    setName (name);
}

void RaveKnob::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const auto labelArea = b.removeFromTop (16.0f);
    const auto valueArea = b.removeFromBottom (16.0f);

    const float size = juce::jmin (b.getWidth(), b.getHeight()) - 6.0f;
    const auto centre = b.getCentre();
    const float r = size * 0.5f;
    const float hot = isMouseOverOrDragging() ? 1.0f : 0.0f;

    // body
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff221438), centre.x - r * 0.3f, centre.y - r * 0.4f,
                                             juce::Colour (0xff050209), centre.x + r * 0.5f, centre.y + r * 0.7f, true));
    g.fillEllipse (juce::Rectangle<float> (r * 1.42f, r * 1.42f).withCentre (centre));
    g.setColour (colour.withAlpha (0.18f + 0.15f * hot));
    g.drawEllipse (juce::Rectangle<float> (r * 1.42f, r * 1.42f).withCentre (centre), 1.0f);

    // track
    const float trackR = r * 0.86f;
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, trackR, trackR, 0.0f, startAngle, endAngle, true);
    g.setColour (colour.withAlpha (0.13f));
    g.strokePath (track, juce::PathStrokeType (r * 0.13f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // value arc
    const float norm = static_cast<float> (valueToProportionOfLength (getValue()));
    const float valueAngle = startAngle + norm * (endAngle - startAngle);
    const float originAngle = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    if (std::abs (valueAngle - originAngle) > 0.01f)
    {
        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y, trackR, trackR, 0.0f, juce::jmin (originAngle, valueAngle),
                           juce::jmax (originAngle, valueAngle), true);
        theme::glowStroke (g, arc, colour, r * 0.11f, 0.75f + 0.25f * pulse + 0.2f * hot);
    }

    // modulation comet
    if (modPosition)
    {
        const float m = modPosition();
        if (m >= 0.0f)
        {
            const float modAngle = startAngle + juce::jlimit (0.0f, 1.0f, m) * (endAngle - startAngle);
            const float modR = r * 1.0f;
            juce::Path tail;
            tail.addCentredArc (centre.x, centre.y, modR, modR, 0.0f, juce::jmin (valueAngle, modAngle),
                                juce::jmax (valueAngle, modAngle), true);
            g.setColour (juce::Colours::white.withAlpha (0.35f));
            g.strokePath (tail, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            const auto dot = polar (centre, modR, modAngle);
            g.setColour (juce::Colours::white.withAlpha (0.18f));
            g.fillEllipse (juce::Rectangle<float> (11.0f, 11.0f).withCentre (dot));
            g.setColour (juce::Colours::white);
            g.fillEllipse (juce::Rectangle<float> (4.5f, 4.5f).withCentre (dot));
        }
    }

    // pointer
    theme::glowLine (g, { polar (centre, r * 0.18f, valueAngle), polar (centre, r * 0.62f, valueAngle) },
                     colour, r * 0.08f, 0.9f + 0.2f * hot);

    // label + value
    g.setFont (theme::display (11.0f));
    g.setColour (colour.interpolatedWith (theme::col::text, 0.55f));
    g.drawText (label, labelArea, juce::Justification::centred);
    g.setFont (theme::mono (13.0f));
    g.setColour (hot > 0.0f ? juce::Colours::white : theme::col::dim);
    g.drawText (getTextFromValue (getValue()), valueArea, juce::Justification::centred);
}

// ================================================================ GlowstickSlider
GlowstickSlider::GlowstickSlider (const juce::String& name, juce::Colour c) : colour (c), label (name)
{
    setSliderStyle (juce::Slider::LinearVertical);
    setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    setSliderSnapsToMousePosition (false);
    setMouseDragSensitivity (180);
    setName (name);
}

void GlowstickSlider::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const auto valueArea = b.removeFromTop (16.0f);
    const auto labelArea = b.removeFromBottom (16.0f);
    b.removeFromTop (10.0f);   // room for the hook ring
    b.removeFromBottom (4.0f);

    const float tubeW = juce::jmin (20.0f, b.getWidth() * 0.5f);
    auto tube = juce::Rectangle<float> (tubeW, b.getHeight()).withCentre (b.getCentre());
    const float capH = 10.0f;
    auto cap = tube.removeFromTop (capH);
    tube.removeFromTop (1.0f);

    const float v = static_cast<float> (getValue());   // -1..1
    const float l = live ? juce::jlimit (-1.0f, 1.0f, live()) : 0.0f;
    const float shine = 0.45f + 0.55f * std::abs (l * v) + (isMouseOverOrDragging() ? 0.2f : 0.0f);

    // hook ring + cap
    g.setColour (juce::Colour (0xff3a3046));
    g.drawEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ cap.getCentreX(), cap.getY() - 5.0f }), 1.5f);
    g.setColour (juce::Colour (0xff1c1428));
    g.fillRoundedRectangle (cap, 3.0f);
    g.setColour (colour.withAlpha (0.35f));
    g.drawRoundedRectangle (cap, 3.0f, 1.0f);

    // tube body: the whole stick glows brighter the more depth it has, and flares with the LFO
    const float rad = tubeW * 0.5f;
    const float amount = std::abs (v);
    const float bodyGlow = 0.06f + 0.30f * amount * (0.6f + 0.4f * shine);
    g.setColour (colour.withAlpha (bodyGlow * 0.35f));
    g.fillRoundedRectangle (tube.expanded (7.0f, 5.0f), rad + 7.0f);
    g.setColour (colour.withAlpha (bodyGlow));
    g.fillRoundedRectangle (tube, rad);
    juce::Path body;
    body.addRoundedRectangle (tube, rad);
    g.setColour (colour.withAlpha (0.35f + 0.4f * amount));
    g.strokePath (body, juce::PathStrokeType (1.0f + amount));

    // liquid from the centre
    const float cy = tube.getCentreY();
    const float half = tube.getHeight() * 0.5f - rad * 0.5f;
    const float y = cy - v * half;
    if (std::abs (v) > 0.003f)
    {
        auto fill = juce::Rectangle<float> (tube.getX() + 2.5f, juce::jmin (y, cy), tube.getWidth() - 5.0f, std::abs (y - cy));
        juce::Path liquid;
        liquid.addRoundedRectangle (fill, (tubeW - 5.0f) * 0.5f);
        g.setColour (colour.withAlpha (0.10f * shine));
        g.fillRoundedRectangle (fill.expanded (10.0f, 8.0f), 12.0f);
        g.setColour (colour.withAlpha (0.18f * shine));
        g.fillRoundedRectangle (fill.expanded (5.0f, 4.0f), 9.0f);
        g.setGradientFill (juce::ColourGradient (colour.interpolatedWith (juce::Colours::white, 0.55f), fill.getCentreX(), fill.getY(),
                                                 colour, fill.getRight(), fill.getY(), true));
        g.fillPath (liquid);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.fillRect (fill.getX() + 2.0f, fill.getY() + 2.0f, 1.5f, juce::jmax (0.0f, fill.getHeight() - 4.0f));
    }

    // centre mark
    g.setColour (theme::col::text.withAlpha (0.35f));
    g.fillRect (tube.getX() - 4.0f, cy - 0.5f, 3.0f, 1.0f);
    g.fillRect (tube.getRight() + 1.0f, cy - 0.5f, 3.0f, 1.0f);

    g.setFont (theme::display (10.5f));
    g.setColour (colour.interpolatedWith (theme::col::text, 0.5f));
    g.drawText (label, labelArea, juce::Justification::centred);
    g.setFont (theme::mono (12.5f));
    g.setColour (isMouseOverOrDragging() ? juce::Colours::white : theme::col::dim);
    g.drawText (getTextFromValue (getValue()), valueArea, juce::Justification::centred);
}

// ================================================================ WaveButton
WaveButton::WaveButton (int w, const juce::String& name) : juce::Button (name), colour (theme::col::lime), wave (w)
{
    setClickingTogglesState (false);
    setTooltip (name);
}

void WaveButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    const bool on = getToggleState();
    g.setColour (on ? colour.withAlpha (down ? 0.32f : 0.2f) : juce::Colour (0xe00b0716));
    g.fillRoundedRectangle (r, 6.0f);
    juce::Path frame;
    frame.addRoundedRectangle (r, 6.0f);
    if (on) theme::glowStroke (g, frame, colour, 1.3f, 0.9f);
    else { g.setColour (colour.withAlpha (over ? 0.5f : 0.2f)); g.strokePath (frame, juce::PathStrokeType (1.0f)); }

    auto plot = r.reduced (7.0f, 6.0f);
    juce::Path wavePath;
    const int n = 48;
    for (int i = 0; i <= n; ++i)
    {
        const double ph = 2.0 * i / n;   // two cycles
        const float v = rave::RaveLfo::evaluate (wave, ph);
        const float x = plot.getX() + plot.getWidth() * static_cast<float> (i) / n;
        const float y = plot.getCentreY() - v * plot.getHeight() * 0.45f;
        if (i == 0) wavePath.startNewSubPath (x, y); else wavePath.lineTo (x, y);
    }
    if (on) theme::glowStroke (g, wavePath, colour, 1.4f, 1.0f);
    else { g.setColour (colour.withAlpha (over ? 0.8f : 0.45f)); g.strokePath (wavePath, juce::PathStrokeType (1.2f)); }
}
