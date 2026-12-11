// Rave Folder - colours, fonts, neon drawing helpers and LookAndFeel
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace theme
{
    namespace col
    {
        const juce::Colour bgTop    { 0xff0d0220 };
        const juce::Colour bgBottom { 0xff030008 };
        const juce::Colour panel    { 0xd80a0516 };
        const juce::Colour glass    { 0xf0050210 };
        const juce::Colour text     { 0xffeee6ff };
        const juce::Colour dim      { 0xff8a7aa8 };
        const juce::Colour pink     { 0xffff2bd6 };
        const juce::Colour cyan     { 0xff19f0ff };
        const juce::Colour lime     { 0xff8cff2e };
        const juce::Colour yellow   { 0xfffff23a };
        const juce::Colour orange   { 0xffff8a1c };
        const juce::Colour purple   { 0xffb05cff };
        const juce::Colour red      { 0xffff3355 };
    }

    juce::Font display (float height);   // Orbitron-style (DecuDisplay Black)
    juce::Font mono (float height);      // Share Tech Mono

    // A neon tube: soft wide halo, brighter body and a white-hot core.
    void glowStroke (juce::Graphics&, const juce::Path&, juce::Colour, float width, float intensity = 1.0f,
                     juce::PathStrokeType::JointStyle joints = juce::PathStrokeType::curved);
    void glowLine (juce::Graphics&, juce::Line<float>, juce::Colour, float width, float intensity = 1.0f);
    void glowText (juce::Graphics&, const juce::String&, juce::Rectangle<float>, juce::Font, juce::Colour,
                   juce::Justification = juce::Justification::centred, float intensity = 1.0f);

    // Translucent panel with a glowing neon edge and a title tab.
    void panel (juce::Graphics&, juce::Rectangle<float>, const juce::String& title, juce::Colour, float pulse);

    class RaveLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        RaveLookAndFeel();
        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
        void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
        juce::Font getTextButtonFont (juce::TextButton&, int) override { return mono (13.0f); }
        void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override { return display (12.0f); }
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
        juce::Font getPopupMenuFont() override { return display (13.0f); }
        void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
        void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool sep, bool active, bool highlighted,
                                bool ticked, bool sub, const juce::String& text, const juce::String& shortcut,
                                const juce::Drawable* icon, const juce::Colour* textColour) override;
    };
}
