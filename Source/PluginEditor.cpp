// Rave Folder - editor
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "PluginEditor.h"
#include "Presets.h"

namespace
{
    // Panel rectangles, shared by paint() and resized().
    const juce::Rectangle<float> scopePanel    { 20.0f, 96.0f, 700.0f, 280.0f };
    const juce::Rectangle<float> transferPanel { 730.0f, 96.0f, 310.0f, 280.0f };
    const juce::Rectangle<float> folderPanel   { 20.0f, 394.0f, 1020.0f, 160.0f };
    const juce::Rectangle<float> lfoPanel      { 20.0f, 572.0f, 620.0f, 138.0f };
    const juce::Rectangle<float> modPanel      { 650.0f, 572.0f, 390.0f, 138.0f };

    const juce::Colour modeColours[] = { theme::col::pink, theme::col::cyan, theme::col::orange, theme::col::lime };
    const juce::Colour stickColours[] = { theme::col::orange, theme::col::pink, theme::col::purple, theme::col::lime, theme::col::yellow };
}

RaveFolderEditor::RaveFolderEditor (RaveFolderProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    setOpaque (true);

    // ---- header
    for (int i = 0; i < presets::count; ++i)
        presetBox.addItem (presets::list[i].name, i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.setColour (juce::ComboBox::arrowColourId, theme::col::pink);
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) proc.setCurrentProgram (presetBox.getSelectedId() - 1); };
    presetBox.setTooltip ("Factory presets");
    addAndMakeVisible (presetBox);

    for (auto* b : { &prevButton, &nextButton })
    {
        b->setColour (juce::TextButton::buttonOnColourId, theme::col::pink);
        addAndMakeVisible (*b);
    }
    prevButton.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + presets::count - 1) % presets::count); };
    nextButton.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % presets::count); };

    osBox.addItemList (params::oversamplingNames, 1);
    osBox.setColour (juce::ComboBox::arrowColourId, theme::col::cyan);
    osBox.setTooltip ("Oversampling: higher = less aliasing from the folds, more CPU");
    addAndMakeVisible (osBox);
    osAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, ids::oversampling, osBox);


    // ---- scope
    addAndMakeVisible (scope);
    addAndMakeVisible (transfer);
    attachKnob (timeKnob, ids::scopeTime);
    timeKnob.setTooltip ("How much time the scope shows");
    freezeButton.setClickingTogglesState (true);
    freezeButton.setColour (juce::TextButton::buttonOnColourId, theme::col::pink);
    freezeButton.onClick = [this] { scope.setFrozen (freezeButton.getToggleState()); };
    inputButton.setClickingTogglesState (true);
    inputButton.setToggleState (true, juce::dontSendNotification);
    inputButton.setColour (juce::TextButton::buttonOnColourId, theme::col::cyan);
    inputButton.onClick = [this] { scope.setShowInput (inputButton.getToggleState()); };
    addAndMakeVisible (freezeButton);
    addAndMakeVisible (inputButton);

    // ---- folder
    for (int i = 0; i < 4; ++i)
    {
        auto& b = modeButtons[static_cast<size_t> (i)];
        b.setButtonText (params::modeNames[i]);
        b.setColour (juce::TextButton::buttonOnColourId, modeColours[i]);
        b.onClick = [this, i] { setChoice (ids::mode, i); };
        addAndMakeVisible (b);
    }
    modeButtons[0].setTooltip ("Sine fold - the Bassline YF-21 curve: smooth, vocal");
    modeButtons[1].setTooltip ("Triangle fold - linear folds: bright, buzzy");
    modeButtons[2].setTooltip ("Warm - sine fold into soft saturation: rounder, thicker");
    modeButtons[3].setTooltip ("Wrap - signal jumps to the other side: harsh, digital");

    attachKnob (driveKnob, ids::drive);
    attachKnob (foldKnob, ids::fold);
    attachKnob (symKnob, ids::symmetry);
    attachKnob (stagesKnob, ids::stages);
    attachKnob (toneKnob, ids::tone);
    attachKnob (mixKnob, ids::mix);
    attachKnob (outputKnob, ids::output);
    driveKnob.setTooltip ("Input gain into the folder");
    foldKnob.setTooltip ("How hard the signal is folded (0 = bypass)");
    symKnob.setTooltip ("Offsets the fold for even harmonics");
    stagesKnob.setTooltip ("Cascaded fold stages - each one folds the folds again");
    toneKnob.setTooltip ("Low-pass on the folded signal");
    mixKnob.setTooltip ("Dry / folded balance");
    outputKnob.setTooltip ("Output level");

    // ---- lfo
    lfoOnButton.setClickingTogglesState (true);
    lfoOnButton.setColour (juce::TextButton::buttonOnColourId, theme::col::yellow);
    syncButton.setClickingTogglesState (true);
    syncButton.setColour (juce::TextButton::buttonOnColourId, theme::col::orange);
    syncButton.setTooltip ("On: rate follows the host tempo and locks to the bar. Off: free-running in Hz");
    addAndMakeVisible (lfoOnButton);
    addAndMakeVisible (syncButton);
    buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ids::lfoOn, lfoOnButton));
    buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ids::lfoSync, syncButton));

    for (int i = 0; i < 8; ++i)
    {
        auto& b = waveButtons[static_cast<size_t> (i)];
        b = std::make_unique<WaveButton> (i, params::waveNames[i]);
        b->colour = theme::col::yellow;
        b->onClick = [this, i] { setChoice (ids::lfoWave, i); };
        addAndMakeVisible (*b);
    }
    attachKnob (rateKnob, ids::lfoRate);
    attachKnob (divKnob, ids::lfoDiv);
    attachKnob (phaseKnob, ids::lfoPhase);
    attachKnob (stereoKnob, ids::lfoStereo);
    phaseKnob.setTooltip ("Where in its cycle the LFO starts (relative to the bar when synced)");
    stereoKnob.setTooltip ("Phase offset of the right channel's LFO - wide, moving stereo");

    // ---- glowsticks
    for (int t = 0; t < params::numTargets; ++t)
    {
        const auto ti = static_cast<size_t> (t);
        auto& s = sticks[ti];
        s = std::make_unique<GlowstickSlider> (params::targetNames[t], stickColours[t]);
        s->setTooltip ("LFO depth to " + params::targetNames[t].toLowerCase() + " (double-click to zero)");
        s->live = [this] { return proc.apvts.getRawParameterValue (ids::lfoOn)->load() > 0.5f ? proc.lfoValue.load() : 0.0f; };
        attachKnob (*s, params::depthIds[ti]);
    }

    // Modulation comets on the knobs the LFO can move.
    RaveKnob* targetKnobs[] = { &driveKnob, &foldKnob, &symKnob, &toneKnob, &mixKnob };
    for (int t = 0; t < params::numTargets; ++t)
    {
        const auto ti = static_cast<size_t> (t);
        targetKnobs[t]->modPosition = [this, ti]
        {
            const bool on = proc.apvts.getRawParameterValue (ids::lfoOn)->load() > 0.5f;
            const float depth = proc.apvts.getRawParameterValue (params::depthIds[ti])->load();
            return on && std::abs (depth) > 0.001f ? proc.modNorm[ti].load() : -1.0f;
        };
    }

    setSize (width, height);
    refresh (0.0f);
    startTimerHz (30);
}

RaveFolderEditor::~RaveFolderEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void RaveFolderEditor::attachKnob (juce::Slider& s, const char* paramId)
{
    addAndMakeVisible (s);
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, s));
    if (auto* param = proc.apvts.getParameter (paramId))
        s.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void RaveFolderEditor::setChoice (const char* paramId, int index)
{
    if (auto* param = proc.apvts.getParameter (paramId))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (index)));
        param->endChangeGesture();
    }
}

int RaveFolderEditor::getChoice (const char* paramId) const
{
    return static_cast<int> (proc.apvts.getRawParameterValue (paramId)->load());
}

void RaveFolderEditor::refresh (float dt)
{
    if (! isShowing() && getPeer() != nullptr)
        return;                                    // (hidden: nothing to draw)
    // The safety valve: if this machine draws the scope slowly, tick less often, so the editor never takes more
    // than a fraction of the host's UI thread.
    scopeMs += (scope.paintMs - scopeMs) * 0.1;
    const int hz = scopeMs > 10.0 ? 12 : scopeMs > 5.0 ? 20 : 30;
    if (hz != timerHz)
    {
        timerHz = hz;
        startTimerHz (hz);
    }

    const float inPk = proc.inPeak.exchange (0.0f);
    const float outPk = proc.outPeak.exchange (0.0f);
    inPeakShown = juce::jmax (inPk, inPeakShown * 0.85f);
    outPeakShown = juce::jmax (outPk, outPeakShown * 0.85f);

    juce::ignoreUnused (dt);
    const bool lfoOn = proc.apvts.getRawParameterValue (ids::lfoOn)->load() > 0.5f;

    scope.update (proc.scope, proc.scopeSampleRate.load(), proc.apvts.getRawParameterValue (ids::scopeTime)->load());
    const int mode = juce::jlimit (0, 3, getChoice (ids::mode));
    transfer.setState (proc.getUiFoldSettings(), inPeakShown, scope.lastInputSample(), params::modeNames[mode]);

    for (int i = 0; i < 4; ++i)
        modeButtons[static_cast<size_t> (i)].setToggleState (i == mode, juce::dontSendNotification);
    const int wave = getChoice (ids::lfoWave);
    for (int i = 0; i < 8; ++i)
        waveButtons[static_cast<size_t> (i)]->setToggleState (i == wave, juce::dontSendNotification);

    const bool sync = proc.apvts.getRawParameterValue (ids::lfoSync)->load() > 0.5f;
    rateKnob.setVisible (! sync);
    divKnob.setVisible (sync);

    if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1)
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);

    // Only what moves: the displays, the meters, the LFO orb, the knobs the LFO is moving and the glowsticks.
    scope.repaint();
    transfer.repaint();
    repaint (1010, 404, 26, 140);                  // the in / out meters
    repaint (30, 650, 330, 64);                    // the LFO orb and its wave name
    for (auto* k : { &driveKnob, &foldKnob, &symKnob, &toneKnob, &mixKnob })
        if (k->modPosition && k->modPosition() >= 0.0f)
            k->repaint();
    if (lfoOn)
        for (auto& st : sticks)
            st->repaint();
}

void RaveFolderEditor::buildLayers (float scale)
{
    layerScale = scale;
    const int w = juce::roundToInt (static_cast<float> (getWidth()) * scale);
    const int h = juce::roundToInt (static_cast<float> (getHeight()) * scale);
    const auto bounds = getLocalBounds().toFloat();

    // everything that never moves, in one opaque image: the background, the five panels, the header's labels
    backLayer = juce::Image (juce::Image::RGB, w, h, false);
    juce::Graphics g (backLayer);
    g.addTransform (juce::AffineTransform::scale (scale));
    backdrop::paint (g, bounds);
    g.setFont (theme::display (10.0f));
    g.setColour (theme::col::dim);
    g.drawText ("PRESET", juce::Rectangle<float> (594.0f, 8.0f, 200.0f, 12.0f), juce::Justification::centredLeft);
    g.drawText ("QUALITY", juce::Rectangle<float> (872.0f, 8.0f, 80.0f, 12.0f), juce::Justification::centredLeft);
    theme::panel (g, scopePanel, "OSCILLOSCOPE", theme::col::pink, 0.5f);
    theme::panel (g, transferPanel, "FOLD CURVE", theme::col::lime, 0.5f);
    theme::panel (g, folderPanel, "WAVE FOLDER", theme::col::cyan, 0.5f);
    theme::panel (g, lfoPanel, "LFO", theme::col::yellow, 0.5f);
    theme::panel (g, modPanel, "GLOWSTICK MOD", theme::col::purple, 0.5f);
}

void RaveFolderEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const float scale = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (backLayer.isNull() || std::abs (scale - layerScale) > 0.01f
        || backLayer.getWidth() != juce::roundToInt (static_cast<float> (getWidth()) * scale))
        buildLayers (scale);

    g.drawImage (backLayer, bounds);

    const bool lfoOn = proc.apvts.getRawParameterValue (ids::lfoOn)->load() > 0.5f;
    const float lfo = lfoOn ? proc.lfoValue.load() : 0.0f;

    // LFO orb: glows with the LFO's current value
    {
        const juce::Point<float> c (69.0f, 682.0f);
        const float b = lfoOn ? 0.5f + 0.5f * lfo : 0.0f;
        g.setColour (theme::col::yellow.withAlpha (0.10f + 0.25f * b));
        g.fillEllipse (juce::Rectangle<float> (40.0f, 40.0f).withCentre (c));
        g.setColour (theme::col::yellow.withAlpha (0.25f + 0.55f * b));
        g.fillEllipse (juce::Rectangle<float> (20.0f, 20.0f).withCentre (c));
        g.setColour (juce::Colours::white.withAlpha (0.3f + 0.7f * b));
        g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre (c));
    }
    // selected wave name
    g.setFont (theme::display (11.0f));
    g.setColour (theme::col::yellow.interpolatedWith (theme::col::text, 0.4f));
    g.drawText ("WAVE: " + params::waveNames[juce::jlimit (0, 7, getChoice (ids::lfoWave))],
                juce::Rectangle<float> (116.0f, 664.0f, 232.0f, 30.0f), juce::Justification::centredLeft);

    // folder meters: thin in/out bars at the right edge of the folder panel
    {
        auto meter = [&] (float x, float level, juce::Colour c)
        {
            const auto track = juce::Rectangle<float> (x, 412.0f, 5.0f, 126.0f);
            g.setColour (c.withAlpha (0.15f));
            g.fillRoundedRectangle (track, 2.5f);
            const float hgt = track.getHeight() * juce::jlimit (0.0f, 1.0f, level);
            g.setColour (level > 0.99f ? theme::col::red : c);
            g.fillRoundedRectangle (track.withTop (track.getBottom() - hgt), 2.5f);
        };
        meter (1016.0f, inPeakShown, theme::col::cyan);
        meter (1025.0f, outPeakShown, theme::col::pink);
    }

}

void RaveFolderEditor::resized()
{
    // header
    prevButton.setBounds (560, 24, 30, 32);
    presetBox.setBounds (592, 22, 228, 36);
    nextButton.setBounds (822, 24, 30, 32);
    osBox.setBounds (870, 22, 82, 36);

    // scope row
    scope.setBounds (32, 112, 592, 252);
    timeKnob.setBounds (632, 108, 80, 100);
    freezeButton.setBounds (634, 254, 76, 32);
    inputButton.setBounds (634, 292, 76, 32);
    transfer.setBounds (742, 112, 286, 252);

    // folder row
    for (int i = 0; i < 4; ++i)
        modeButtons[static_cast<size_t> (i)].setBounds (32, 408 + i * 35, 118, 34);
    RaveKnob* knobs[] = { &driveKnob, &foldKnob, &symKnob, &stagesKnob, &toneKnob, &mixKnob, &outputKnob };
    for (int i = 0; i < 7; ++i)
        knobs[i]->setBounds (162 + i * 121, 406, 118, 140);

    // lfo row
    lfoOnButton.setBounds (32, 590, 76, 32);
    syncButton.setBounds (32, 626, 76, 32);
    for (int i = 0; i < 8; ++i)
        waveButtons[static_cast<size_t> (i)]->setBounds (116 + (i % 4) * 58, 590 + (i / 4) * 36, 58, 34);
    rateKnob.setBounds (356, 584, 92, 120);
    divKnob.setBounds (356, 584, 92, 120);
    phaseKnob.setBounds (448, 584, 92, 120);
    stereoKnob.setBounds (540, 584, 92, 120);

    for (int t = 0; t < params::numTargets; ++t)
        sticks[static_cast<size_t> (t)]->setBounds (664 + t * 73, 582, 73, 124);
}
