// Rave Folder - oscilloscope and transfer-curve displays
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Displays.h"
#include "Theme.h"

namespace
{
    void drawGlass (juce::Graphics& g, juce::Rectangle<float> r, int divX, int divY)
    {
        g.setColour (theme::col::glass);
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (theme::col::purple.withAlpha (0.10f));
        for (int i = 1; i < divX; ++i)
        {
            const float x = r.getX() + r.getWidth() * static_cast<float> (i) / static_cast<float> (divX);
            g.drawVerticalLine (juce::roundToInt (x), r.getY() + 2.0f, r.getBottom() - 2.0f);
        }
        for (int i = 1; i < divY; ++i)
        {
            const float y = r.getY() + r.getHeight() * static_cast<float> (i) / static_cast<float> (divY);
            g.drawHorizontalLine (juce::roundToInt (y), r.getX() + 2.0f, r.getRight() - 2.0f);
        }
        g.setColour (theme::col::purple.withAlpha (0.25f));
        g.drawHorizontalLine (juce::roundToInt (r.getCentreY()), r.getX() + 2.0f, r.getRight() - 2.0f);
        // scanlines
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        for (float y = r.getY() + 1.0f; y < r.getBottom(); y += 3.0f)
            g.drawHorizontalLine (juce::roundToInt (y), r.getX(), r.getRight());
    }
}

// ================================================================ ScopeView
ScopeView::ScopeView()
{
    setInterceptsMouseClicks (false, false);
    for (auto& gh : ghosts) gh.clear();
}

void ScopeView::update (const rave::ScopeBuffer& buf, double sampleRate, float newWindowMs)
{
    windowMs = newWindowMs;
    if (frozen) return;

    const int window = juce::jlimit (32, 6000, juce::roundToInt (windowMs * 0.001 * sampleRate));
    const int count = window * 2;
    rawIn.resize (static_cast<size_t> (count));
    rawOut.resize (static_cast<size_t> (count));
    buf.copyLatest (count, rawIn.data(), rawOut.data());

    // Latest rising zero crossing in the older half, so a full window follows it.
    int trig = -1;
    float inPk = 0.0f;
    for (float v : rawIn) inPk = juce::jmax (inPk, std::abs (v));
    const auto& src = inPk > 1.0e-4f ? rawIn : rawOut;
    for (int i = window; i >= 1; --i)
        if (src[static_cast<size_t> (i - 1)] <= 0.0f && src[static_cast<size_t> (i)] > 0.0f) { trig = i; break; }
    triggered = trig >= 0;
    if (trig < 0) trig = window;

    // Keep the previous output trace as a phosphor ghost.
    if (! out.empty())
    {
        ghosts[static_cast<size_t> (ghostHead)] = out;
        ghostHead = (ghostHead + 1) % static_cast<int> (ghosts.size());
    }

    in.assign (rawIn.begin() + trig, rawIn.begin() + trig + window);
    out.assign (rawOut.begin() + trig, rawOut.begin() + trig + window);
    lastIn = rawIn.back();

    float pk = 0.0f;
    for (size_t i = 0; i < in.size(); ++i) pk = juce::jmax (pk, std::abs (in[i]), std::abs (out[i]));
    const float wanted = 0.9f / juce::jmax (0.25f, pk);
    scale += (wanted - scale) * (wanted < scale ? 0.5f : 0.08f);   // shrink fast, grow slowly
}

// columnPx > 1: a lighter trace (min and max per that many pixels), for the soft wide strokes behind the sharp one
juce::Path ScopeView::makeTrace (const std::vector<float>& data, juce::Rectangle<float> area, float s, int columnPx) const
{
    juce::Path p;
    if (data.size() < 2) return p;
    const int cols = juce::jmax (2, static_cast<int> (area.getWidth()) / juce::jmax (1, columnPx));
    const int n = static_cast<int> (data.size());
    const float half = area.getHeight() * 0.5f;
    auto yOf = [&] (float v) { return area.getCentreY() - juce::jlimit (-1.05f, 1.05f, v * s) * half; };

    if (n <= cols * 2)
    {
        for (int i = 0; i < n; ++i)
        {
            const float x = area.getX() + area.getWidth() * static_cast<float> (i) / static_cast<float> (n - 1);
            if (i == 0) p.startNewSubPath (x, yOf (data[0])); else p.lineTo (x, yOf (data[static_cast<size_t> (i)]));
        }
        return p;
    }
    // Dense: min and max per pixel column, in the order they occur.
    for (int c = 0; c < cols; ++c)
    {
        const int a = c * n / cols, b = juce::jmax (a + 1, (c + 1) * n / cols);
        int iMin = a, iMax = a;
        for (int i = a; i < b; ++i)
        {
            if (data[static_cast<size_t> (i)] < data[static_cast<size_t> (iMin)]) iMin = i;
            if (data[static_cast<size_t> (i)] > data[static_cast<size_t> (iMax)]) iMax = i;
        }
        const float x = area.getX() + area.getWidth() * static_cast<float> (c) / static_cast<float> (cols);
        const float y1 = yOf (data[static_cast<size_t> (juce::jmin (iMin, iMax))]);
        const float y2 = yOf (data[static_cast<size_t> (juce::jmax (iMin, iMax))]);
        if (c == 0) p.startNewSubPath (x, y1); else p.lineTo (x, y1);
        p.lineTo (x + 0.5f * area.getWidth() / static_cast<float> (cols), y2);
    }
    return p;
}

void ScopeView::paint (juce::Graphics& g)
{
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    const auto r = getLocalBounds().toFloat();
    drawGlass (g, r, 10, 6);
    const auto plot = r.reduced (6.0f, 10.0f);
    const auto outColour = juce::Colour::fromHSV (std::fmod (0.88f + hue, 1.0f), 0.85f, 1.0f, 1.0f);

    g.saveState();
    g.reduceClipRegion (r.toNearestInt());

    // phosphor trails (oldest dimmest)
    for (int k = 0; k < static_cast<int> (ghosts.size()); ++k)
    {
        const int idx = (ghostHead + k) % static_cast<int> (ghosts.size());
        const auto& gh = ghosts[static_cast<size_t> (idx)];
        if (gh.empty()) continue;
        g.setColour (outColour.withAlpha (0.05f + 0.05f * static_cast<float> (k)));
        g.strokePath (makeTrace (gh, plot, scale, 3), juce::PathStrokeType (1.5f, juce::PathStrokeType::beveled));
    }

    if (showInput)
    {
        const auto inPath = makeTrace (in, plot, scale);
        g.setColour (theme::col::cyan.withAlpha (0.12f));
        g.strokePath (makeTrace (in, plot, scale, 3), juce::PathStrokeType (5.0f, juce::PathStrokeType::beveled));
        g.setColour (theme::col::cyan.withAlpha (0.7f));
        g.strokePath (inPath, juce::PathStrokeType (1.3f, juce::PathStrokeType::beveled));
    }
    {   // the output's neon: the two soft wide passes on the light trace, the sharp ones on the full trace
        const auto lite = makeTrace (out, plot, scale, 3), sharp = makeTrace (out, plot, scale);
        const auto bev = juce::PathStrokeType::beveled;
        const auto butt = juce::PathStrokeType::butt;
        g.setColour (outColour.withMultipliedAlpha (0.07f));
        g.strokePath (lite, juce::PathStrokeType (11.0f, bev, butt));
        g.setColour (outColour.withMultipliedAlpha (0.16f));
        g.strokePath (lite, juce::PathStrokeType (6.2f, bev, butt));
        g.setColour (outColour.withMultipliedAlpha (0.95f));
        g.strokePath (sharp, juce::PathStrokeType (2.2f, bev, butt));
        g.setColour (outColour.interpolatedWith (juce::Colours::white, 0.7f).withMultipliedAlpha (0.8f));
        g.strokePath (sharp, juce::PathStrokeType (0.77f, bev, butt));
    }
    g.restoreState();

    // legend + readouts
    auto top = r.reduced (12.0f, 8.0f).removeFromTop (16.0f);
    g.setFont (theme::mono (13.0f));
    if (showInput)
    {
        g.setColour (theme::col::cyan);
        g.fillRoundedRectangle (top.getX(), top.getCentreY() - 2.0f, 14.0f, 4.0f, 2.0f);
        g.drawText ("IN", top.withTrimmedLeft (20.0f), juce::Justification::centredLeft);
    }
    g.setColour (outColour);
    g.fillRoundedRectangle (top.getX() + 50.0f, top.getCentreY() - 2.0f, 14.0f, 4.0f, 2.0f);
    g.drawText ("OUT", top.withTrimmedLeft (70.0f), juce::Justification::centredLeft);

    g.setColour (theme::col::dim);
    juce::String info = juce::String (windowMs, 1) + " ms   x" + juce::String (scale / 0.9f, 1);
    info << (frozen ? "   FROZEN" : (triggered ? "   TRIG" : "   FREE"));
    g.drawText (info, top, juce::Justification::centredRight);
    paintMs = juce::Time::getMillisecondCounterHiRes() - t0;
}

// ================================================================ TransferView
void TransferView::setState (const rave::FoldSettings& s, float inputPeak, float sparkX, const juce::String& modeName)
{
    settings = s;
    peak = inputPeak;
    spark = sparkX;
    mode = modeName;
}

void TransferView::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    drawGlass (g, r, 8, 8);
    const auto plot = r.reduced (12.0f, 22.0f).withSizeKeepingCentre (juce::jmin (r.getWidth() - 24.0f, r.getHeight() - 44.0f),
                                                                       juce::jmin (r.getWidth() - 24.0f, r.getHeight() - 44.0f));
    auto toScreen = [&] (float x, float y)
    {
        return juce::Point<float> (plot.getCentreX() + x * plot.getWidth() * 0.5f,
                                   plot.getCentreY() - juce::jlimit (-1.1f, 1.1f, y) * plot.getHeight() * 0.5f);
    };

    // axes + unity reference
    g.setColour (theme::col::purple.withAlpha (0.3f));
    g.drawVerticalLine (juce::roundToInt (plot.getCentreX()), plot.getY(), plot.getBottom());
    {
        juce::Path unity;
        unity.startNewSubPath (toScreen (-1.0f, -1.0f));
        unity.lineTo (toScreen (1.0f, 1.0f));
        const float dashes[] = { 4.0f, 4.0f };
        juce::Path dashed;
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, unity, dashes, 2);
        g.setColour (theme::col::dim.withAlpha (0.35f));
        g.fillPath (dashed);
    }

    const int n = 320;
    juce::Path full, active;
    const float pk = juce::jlimit (0.0f, 1.0f, peak);
    bool activeStarted = false;
    for (int i = 0; i <= n; ++i)
    {
        const float x = -1.0f + 2.0f * static_cast<float> (i) / n;
        const auto pt = toScreen (x, rave::foldStatic (settings, x));
        if (i == 0) full.startNewSubPath (pt); else full.lineTo (pt);
        if (std::abs (x) <= pk)
        {
            if (! activeStarted) { active.startNewSubPath (pt); activeStarted = true; }
            else active.lineTo (pt);
        }
    }
    g.setColour (theme::col::lime.withAlpha (0.35f));
    g.strokePath (full, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved));
    if (activeStarted)
        theme::glowStroke (g, active, theme::col::lime, 2.2f, 1.0f, juce::PathStrokeType::beveled);

    // input range markers
    if (pk > 0.001f)
    {
        g.setColour (theme::col::cyan.withAlpha (0.25f));
        for (float sx : { -pk, pk })
            g.drawVerticalLine (juce::roundToInt (toScreen (sx, 0.0f).x), plot.getY(), plot.getBottom());
    }

    // spark at the current input sample
    const float sx = juce::jlimit (-1.0f, 1.0f, spark);
    const auto sp = toScreen (sx, rave::foldStatic (settings, sx));
    g.setColour (juce::Colours::white.withAlpha (0.15f));
    g.fillEllipse (juce::Rectangle<float> (18.0f, 18.0f).withCentre (sp));
    g.setColour (theme::col::yellow.withAlpha (0.5f));
    g.fillEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (sp));
    g.setColour (juce::Colours::white);
    g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre (sp));

    g.setFont (theme::mono (12.5f));
    g.setColour (theme::col::dim);
    g.drawText ("IN", r.reduced (10.0f, 4.0f), juce::Justification::bottomRight);
    g.drawText ("OUT", r.reduced (10.0f, 4.0f), juce::Justification::topLeft);
    g.setColour (theme::col::lime);
    g.drawText (mode + (settings.stages > 1 ? " x" + juce::String (settings.stages) : juce::String()),
                r.reduced (10.0f, 4.0f), juce::Justification::topRight);
}
