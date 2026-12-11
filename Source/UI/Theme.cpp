// Rave Folder - colours, fonts, neon drawing helpers and LookAndFeel
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Theme.h"
#include "BinaryData.h"

namespace theme
{
    static juce::Typeface::Ptr displayFace()
    {
        static auto tf = juce::Typeface::createSystemTypefaceFor (BinaryData::DecuDisplayBlack_ttf, BinaryData::DecuDisplayBlack_ttfSize);
        return tf;
    }
    static juce::Typeface::Ptr monoFace()
    {
        static auto tf = juce::Typeface::createSystemTypefaceFor (BinaryData::ShareTechMonoRegular_ttf, BinaryData::ShareTechMonoRegular_ttfSize);
        return tf;
    }

    juce::Font display (float height) { return juce::Font (juce::FontOptions (displayFace()).withHeight (height)); }
    juce::Font mono (float height)    { return juce::Font (juce::FontOptions (monoFace()).withHeight (height)); }

    void glowStroke (juce::Graphics& g, const juce::Path& path, juce::Colour c, float width, float intensity,
                     juce::PathStrokeType::JointStyle j)
    {
        intensity = juce::jlimit (0.0f, 1.5f, intensity);
        // (curved joints put an arc at every vertex: on a dense trace, beveled ones look the same and cost far less)
        const auto cap = j == juce::PathStrokeType::curved ? juce::PathStrokeType::rounded : juce::PathStrokeType::butt;
        g.setColour (c.withMultipliedAlpha (0.07f * intensity));
        g.strokePath (path, juce::PathStrokeType (width * 5.0f, j, cap));
        g.setColour (c.withMultipliedAlpha (0.16f * intensity));
        g.strokePath (path, juce::PathStrokeType (width * 2.8f, j, cap));
        g.setColour (c.withMultipliedAlpha (juce::jmin (1.0f, 0.45f + 0.5f * intensity)));
        g.strokePath (path, juce::PathStrokeType (width, j, cap));
        g.setColour (c.interpolatedWith (juce::Colours::white, 0.7f).withMultipliedAlpha (juce::jmin (1.0f, 0.8f * intensity)));
        g.strokePath (path, juce::PathStrokeType (juce::jmax (0.6f, width * 0.35f), j, cap));
    }

    void glowLine (juce::Graphics& g, juce::Line<float> line, juce::Colour c, float width, float intensity)
    {
        juce::Path p;
        p.startNewSubPath (line.getStart());
        p.lineTo (line.getEnd());
        glowStroke (g, p, c, width, intensity);
    }

    void glowText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, juce::Font font,
                   juce::Colour c, juce::Justification just, float intensity)
    {
        juce::GlyphArrangement ga;
        ga.addFittedText (font, text, area.getX(), area.getY(), area.getWidth(), area.getHeight(), just, 1);
        juce::Path p;
        ga.createPath (p);
        g.setColour (c.withMultipliedAlpha (0.10f * intensity));
        g.strokePath (p, juce::PathStrokeType (font.getHeight() * 0.28f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (c.withMultipliedAlpha (0.22f * intensity));
        g.strokePath (p, juce::PathStrokeType (font.getHeight() * 0.12f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (c.interpolatedWith (juce::Colours::white, 0.45f));
        g.fillPath (p);
    }

    void panel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, juce::Colour c, float pulse)
    {
        g.setColour (col::panel);
        g.fillRoundedRectangle (r, 10.0f);
        g.setGradientFill (juce::ColourGradient (c.withAlpha (0.10f), r.getX(), r.getY(), juce::Colours::transparentBlack,
                                                 r.getX(), r.getY() + 60.0f, false));
        g.fillRoundedRectangle (r, 10.0f);

        juce::Path edge;
        edge.addRoundedRectangle (r.reduced (1.0f), 10.0f);
        glowStroke (g, edge, c, 1.4f, 0.55f + 0.45f * pulse);

        if (title.isNotEmpty())
        {
            const auto f = display (12.0f);
            const float tw = juce::GlyphArrangement::getStringWidth (f, title) + 24.0f;
            auto tab = juce::Rectangle<float> (r.getX() + 16.0f, r.getY() - 9.0f, tw, 18.0f);
            g.setColour (col::bgBottom);
            g.fillRoundedRectangle (tab, 9.0f);
            juce::Path tp;
            tp.addRoundedRectangle (tab, 9.0f);
            glowStroke (g, tp, c, 1.2f, 0.7f + 0.3f * pulse);
            g.setColour (c.interpolatedWith (juce::Colours::white, 0.35f));
            g.setFont (f);
            g.drawText (title, tab, juce::Justification::centred);
        }
    }

    // ---------------------------------------------------------------- LookAndFeel
    RaveLookAndFeel::RaveLookAndFeel()
    {
        setColour (juce::ComboBox::textColourId, col::text);
        setColour (juce::ComboBox::arrowColourId, col::cyan);
        setColour (juce::PopupMenu::backgroundColourId, col::bgBottom);
        setColour (juce::PopupMenu::textColourId, col::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, col::pink.withAlpha (0.35f));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::TextButton::textColourOffId, col::dim);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    }

    void RaveLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
    {
        const auto c = b.findColour (juce::TextButton::buttonOnColourId);
        auto r = b.getLocalBounds().toFloat().reduced (3.0f);
        const float rad = juce::jmin (8.0f, r.getHeight() * 0.5f);
        const bool on = b.getToggleState();

        g.setColour (on ? c.withAlpha (down ? 0.38f : 0.24f) : juce::Colour (0xff0b0716).withAlpha (0.9f));
        g.fillRoundedRectangle (r, rad);
        juce::Path p;
        p.addRoundedRectangle (r, rad);
        if (on)
            glowStroke (g, p, c, 1.6f, 1.0f);
        else
        {
            g.setColour (c.withAlpha (over ? 0.55f : 0.25f));
            g.strokePath (p, juce::PathStrokeType (1.0f));
        }
    }

    void RaveLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool)
    {
        const auto c = b.findColour (juce::TextButton::buttonOnColourId);
        g.setFont (display (juce::jmin (12.0f, b.getHeight() * 0.42f)));
        g.setColour (b.getToggleState() ? c.interpolatedWith (juce::Colours::white, 0.65f) : (over ? c : col::dim));
        g.drawText (b.getButtonText(), b.getLocalBounds().reduced (4, 0), juce::Justification::centred);
    }

    void RaveLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
    {
        auto r = juce::Rectangle<float> (0, 0, static_cast<float> (w), static_cast<float> (h)).reduced (2.0f);
        const auto c = box.findColour (juce::ComboBox::arrowColourId);
        g.setColour (juce::Colour (0xe0080412));
        g.fillRoundedRectangle (r, 6.0f);
        juce::Path p;
        p.addRoundedRectangle (r, 6.0f);
        glowStroke (g, p, c, 1.2f, box.isMouseOver (true) ? 0.9f : 0.5f);

        juce::Path arrow;
        const float ax = r.getRight() - 14.0f, ay = r.getCentreY();
        arrow.startNewSubPath (ax - 4.0f, ay - 2.0f);
        arrow.lineTo (ax, ay + 2.5f);
        arrow.lineTo (ax + 4.0f, ay - 2.0f);
        glowStroke (g, arrow, c, 1.4f, 0.9f);
    }

    void RaveLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
    {
        label.setBounds (8, 1, box.getWidth() - 28, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
        label.setJustificationType (juce::Justification::centredLeft);
    }

    void RaveLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
    {
        g.fillAll (col::bgBottom);
        g.setColour (col::pink.withAlpha (0.6f));
        g.drawRect (0, 0, w, h, 1);
    }

    void RaveLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool sep, bool active, bool highlighted,
                                             bool ticked, bool, const juce::String& text, const juce::String&,
                                             const juce::Drawable*, const juce::Colour*)
    {
        if (sep)
        {
            g.setColour (col::dim.withAlpha (0.3f));
            g.fillRect (area.reduced (6, area.getHeight() / 2).withHeight (1));
            return;
        }
        auto r = area.reduced (2, 1);
        if (highlighted && active)
        {
            g.setColour (col::pink.withAlpha (0.28f));
            g.fillRoundedRectangle (r.toFloat(), 4.0f);
        }
        g.setColour (ticked ? col::cyan : (active ? col::text : col::dim));
        g.setFont (display (13.0f));
        g.drawText ((ticked ? "> " : "  ") + text, r.reduced (8, 0), juce::Justification::centredLeft);
    }
}
