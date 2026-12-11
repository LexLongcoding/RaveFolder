#!/usr/bin/env python3
# Rave Folder - user manual generator
# SPDX-License-Identifier: AGPL-3.0-or-later
"""
Builds docs/RaveFolder-User-Manual.pdf.

The fold-mode and LFO diagrams are drawn with the same formulas as
Source/DSP/Folder.h and Source/DSP/RaveLfo.h, so the pictures match the sound.
Requires: pip install reportlab pillow     Run from anywhere: python3 docs/manual/make_manual.py
"""
import math, os, re
from PIL import Image as PILImage, ImageDraw, ImageFont
from reportlab.lib.pagesizes import letter
from reportlab.lib.units import inch
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.enums import TA_CENTER
from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer, Table, TableStyle,
                                Image, PageBreak, KeepTogether, NextPageTemplate, CondPageBreak)
from reportlab.graphics.shapes import Drawing, Rect, PolyLine, Line, String
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "docs", "RaveFolder-User-Manual.pdf")
IMG = os.path.join(ROOT, "docs", "images")
VERSION = re.search(r"project\(RaveFolder VERSION ([0-9.]+)\)", open(os.path.join(ROOT, "CMakeLists.txt")).read()).group(1)

FONTS = os.path.join(ROOT, "Resources", "Fonts")
pdfmetrics.registerFont(TTFont("RaveBlack", os.path.join(FONTS, "DecuDisplay-Black.ttf")))
pdfmetrics.registerFont(TTFont("RaveMono", os.path.join(FONTS, "ShareTechMono-Regular.ttf")))

# ---------------------------------------------------------------- colours (the plugin's neons, darkened where they sit on paper)
BG     = colors.HexColor("#0D0220")
PINK   = colors.HexColor("#FF2BD6")
CYAN   = colors.HexColor("#19F0FF")
LIME   = colors.HexColor("#8CFF2E")
YELLOW = colors.HexColor("#FFF23A")
PURPLE = colors.HexColor("#B05CFF")
ORANGE = colors.HexColor("#FF8A1C")
INK    = colors.HexColor("#1A1030")
SOFT   = colors.HexColor("#F5F0FD")
RULE   = colors.HexColor("#DCCFF5")
MUTED  = colors.HexColor("#625879")
HEAD   = colors.HexColor("#2B1650")
PINK_D = colors.HexColor("#C0169F")   # readable pink on white

S = {
    "h1":   ParagraphStyle("h1", fontName="RaveBlack", fontSize=19, leading=24, textColor=INK, spaceBefore=4, spaceAfter=10),
    "h2":   ParagraphStyle("h2", fontName="RaveBlack", fontSize=12, leading=16, textColor=PINK_D, spaceBefore=12, spaceAfter=5),
    "body": ParagraphStyle("body", fontName="Helvetica", fontSize=9.6, leading=13.6, textColor=INK, spaceAfter=6),
    "bul":  ParagraphStyle("bul", fontName="Helvetica", fontSize=9.6, leading=13.4, textColor=INK, leftIndent=14,
                           bulletIndent=3, spaceAfter=2.5),
    "cell": ParagraphStyle("cell", fontName="Helvetica", fontSize=8.6, leading=11, textColor=INK),
    "head": ParagraphStyle("head", fontName="RaveMono", fontSize=8.8, leading=11, textColor=colors.white),
    "cap":  ParagraphStyle("cap", fontName="Helvetica-Oblique", fontSize=8.4, leading=11, textColor=MUTED,
                           alignment=TA_CENTER, spaceBefore=3, spaceAfter=10),
    "note": ParagraphStyle("note", fontName="Helvetica", fontSize=9, leading=12.6, textColor=INK),
    "toc":  ParagraphStyle("toc", fontName="Helvetica", fontSize=10.5, leading=18, textColor=INK),
}
W = 6.5 * inch

def P(t, s="body"): return Paragraph(t, S[s])
def M(t): return f"<font face='RaveMono'>{t}</font>"
def bullets(items): return [Paragraph(i, S["bul"], bulletText="•") for i in items]

def note(text, colour=CYAN):
    t = Table([[Paragraph(text, S["note"])]], colWidths=[W])
    t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), SOFT), ("LINEBEFORE", (0, 0), (0, -1), 3, colour),
                           ("LEFTPADDING", (0, 0), (-1, -1), 10), ("RIGHTPADDING", (0, 0), (-1, -1), 10),
                           ("TOPPADDING", (0, 0), (-1, -1), 7), ("BOTTOMPADDING", (0, 0), (-1, -1), 7)]))
    return t

def table(rows, widths, accent=HEAD):
    data = [[c if not isinstance(c, str) else Paragraph(c, S["head" if r == 0 else "cell"]) for c in row]
            for r, row in enumerate(rows)]
    t = Table(data, colWidths=widths, repeatRows=1)
    st = [("VALIGN", (0, 0), (-1, -1), "MIDDLE"), ("LINEBELOW", (0, 0), (-1, -1), 0.4, RULE),
          ("TOPPADDING", (0, 0), (-1, -1), 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
          ("LEFTPADDING", (0, 0), (-1, -1), 5), ("RIGHTPADDING", (0, 0), (-1, -1), 5),
          ("BACKGROUND", (0, 0), (-1, 0), accent)]
    st += [("BACKGROUND", (0, r), (-1, r), SOFT) for r in range(2, len(rows), 2)]
    t.setStyle(TableStyle(st))
    return t

def shot(name, width=W, caption=None):
    path = os.path.join(IMG, name)
    iw, ih = PILImage.open(path).size
    out = [Image(path, width=width, height=width * ih / iw)]
    if caption: out.append(P(caption, "cap"))
    return KeepTogether(out)

# ---------------------------------------------------------------- DSP, mirrored from Source/DSP/Folder.h
HALF_PI = math.pi / 2
def fast_tanh(x):
    if x > 4.5: return 1.0
    if x < -4.5: return -1.0
    x2 = x * x
    return x * (27 + x2) / (27 + 9 * x2)

def fold_shape(mode, u):
    if mode == 1:
        t = (u + 1) * 0.25; t -= math.floor(t); return 1 - 4 * abs(t - 0.5)
    if mode == 2:
        return fast_tanh(1.6 * math.sin(u * HALF_PI)) / 0.92166855
    if mode == 3:
        t = (u + 1) * 0.5; t -= math.floor(t); return 2 * t - 1
    return math.sin(u * HALF_PI)

def fold_static(x, fold=0.5, sym=0.0, mode=0, stages=1, drive_db=0.0, mix=1.0):
    g = 10 ** (drive_db / 20) * (1 + fold * 7)
    off = sym * 0.9
    y = fold_shape(mode, x * g + off) - fold_shape(mode, off)
    for _ in range(1, stages):
        y = fold_shape(mode, y * (1 + fold * 3))
    y *= 0.8
    m = mix * min(1.0, fold * 12)
    return x + (y - x) * m

def lfo_value(wave, pos):
    n = math.floor(pos); p = pos - n
    def rnd(c):
        x = (c * 0x9E3779B1 + 0x2121) & 0xFFFFFFFF
        x ^= x >> 16; x = (x * 0x85EBCA6B) & 0xFFFFFFFF
        x ^= x >> 13; x = (x * 0xC2B2AE35) & 0xFFFFFFFF
        x ^= x >> 16
        return (x >> 8) / 8388608.0 - 1
    if wave == 1: return 4 * p if p < 0.25 else (2 - 4 * p if p < 0.75 else 4 * p - 4)
    if wave == 2: return 2 * p - 1
    if wave == 3: return 1 - 2 * p
    if wave == 4: return 1.0 if p < 0.5 else -1.0
    if wave == 5: return 1.0 if p < 0.25 else -1.0
    if wave == 6: return rnd(int(n))
    if wave == 7:
        t = 0.5 - 0.5 * math.cos(math.pi * p); a, b = rnd(int(n) - 1), rnd(int(n)); return a + (b - a) * t
    return math.sin(2 * math.pi * p)

# ---------------------------------------------------------------- diagrams
def plot_box(d, x, y, w, h, title=None, colour=PINK):
    d.add(Rect(x, y, w, h, rx=4, ry=4, fillColor=BG, strokeColor=colour, strokeWidth=0.8))
    d.add(Line(x + 3, y + h / 2, x + w - 3, y + h / 2, strokeColor=colors.Color(0.69, 0.36, 1, 0.35), strokeWidth=0.5))
    if title:
        d.add(String(x + w / 2, y - 11, title, fontName="RaveBlack", fontSize=8, fillColor=INK, textAnchor="middle"))

def trace(d, pts, colour, width=1.4):
    d.add(PolyLine(pts, strokeColor=colour.clone(alpha=0.25), strokeWidth=width * 3.2, strokeLineJoin=1, strokeLineCap=1))
    d.add(PolyLine(pts, strokeColor=colour, strokeWidth=width, strokeLineJoin=1, strokeLineCap=1))

def curve_points(fn, x, y, w, h, x0=-1, x1=1, n=240):
    pts = []
    for i in range(n + 1):
        t = x0 + (x1 - x0) * i / n
        v = max(-1.1, min(1.1, fn(t)))
        pts += [x + w * i / n, y + h / 2 + v * h * 0.45]
    return pts

def mode_figure():
    """Top row: transfer curve per mode. Bottom row: a sine going through it."""
    names = ["SINE", "TRIANGLE", "WARM", "WRAP"]
    cols = [PINK, CYAN, ORANGE, LIME]
    bw, bh, gap = 1.45 * inch, 1.05 * inch, 0.2 * inch
    d = Drawing(W, 2 * bh + 0.55 * inch)
    for m in range(4):
        x = m * (bw + gap) + 0.05 * inch
        yTop = bh + 0.42 * inch
        plot_box(d, x, yTop, bw, bh, None, cols[m])
        d.add(Line(x + 4, yTop + 4, x + bw - 4, yTop + bh - 4, strokeColor=colors.Color(1, 1, 1, 0.18), strokeWidth=0.5,
                   strokeDashArray=[2, 2]))
        trace(d, curve_points(lambda t: fold_static(t, 0.45, 0.0, m), x + 4, yTop, bw - 8, bh), cols[m])
        d.add(String(x + bw / 2, yTop + bh + 5, names[m], fontName="RaveBlack", fontSize=8.5, fillColor=INK, textAnchor="middle"))
        plot_box(d, x, 0.1 * inch, bw, bh, None, cols[m])
        sinePts = curve_points(lambda t: 0.8 * math.sin(math.pi * 2 * t), x + 4, 0.1 * inch, bw - 8, bh, 0, 2)
        d.add(PolyLine(sinePts, strokeColor=CYAN.clone(alpha=0.55), strokeWidth=0.7))
        trace(d, curve_points(lambda t: fold_static(0.8 * math.sin(math.pi * 2 * t), 0.45, 0.0, m), x + 4, 0.1 * inch,
                              bw - 8, bh, 0, 2, 400), cols[m], 1.1)
    return d

def param_figure():
    """Sine fold: FOLD sweep, SYMMETRY, STAGES - output for a sine input."""
    cases = [("FOLD 10%", dict(fold=0.10)), ("FOLD 40%", dict(fold=0.40)), ("FOLD 80%", dict(fold=0.80)),
             ("SYM +50%", dict(fold=0.40, sym=0.5)), ("STAGES 2", dict(fold=0.40, stages=2)), ("STAGES 4", dict(fold=0.40, stages=4))]
    bw, bh, gapx = 2.0 * inch, 0.85 * inch, 0.2 * inch
    d = Drawing(W, 2 * bh + 0.55 * inch)
    for i, (label, kw) in enumerate(cases):
        col, row = i % 3, i // 3
        x = col * (bw + gapx) + 0.05 * inch
        y = (1 - row) * (bh + 0.3 * inch) + 0.2 * inch
        plot_box(d, x, y, bw, bh, label, PINK)
        d.add(PolyLine(curve_points(lambda t: 0.8 * math.sin(2 * math.pi * t), x + 4, y, bw - 8, bh, 0, 2),
                       strokeColor=CYAN.clone(alpha=0.5), strokeWidth=0.7))
        trace(d, curve_points(lambda t: fold_static(0.8 * math.sin(2 * math.pi * t), **kw), x + 4, y, bw - 8, bh, 0, 2, 500),
              PINK, 1.0)
    return d

def lfo_figure():
    names = ["SINE", "TRIANGLE", "SAW UP", "SAW DOWN", "SQUARE", "PULSE", "S&H", "SMOOTH RND"]
    bw, bh, gapx = 1.45 * inch, 0.62 * inch, 0.2 * inch
    d = Drawing(W, 2 * bh + 0.6 * inch)
    for w in range(8):
        col, row = w % 4, w // 4
        x = col * (bw + gapx) + 0.05 * inch
        y = (1 - row) * (bh + 0.3 * inch) + 0.18 * inch
        plot_box(d, x, y, bw, bh, names[w], YELLOW)
        pts = curve_points(lambda t: lfo_value(w, t + 1), x + 5, y, bw - 10, bh, 0, 3, 600)
        trace(d, pts, YELLOW, 1.0)
    return d

def annotated_overview():
    """Numbered call-outs on the full screenshot."""
    src = os.path.join(IMG, "editor@2x.png")
    out = os.path.join(IMG, "overview_annotated.png")
    im = PILImage.open(src).convert("RGB")
    dr = ImageDraw.Draw(im)
    font = ImageFont.truetype(os.path.join(FONTS, "DecuDisplay-Black.ttf"), 30)
    # 1x editor coordinates of each call-out (the screenshot is 2x)
    marks = [(1, 12, 30), (2, 370, 24), (3, 546, 40), (4, 861, 40), (5, 1044, 64), (6, 34, 142), (7, 750, 142),
             (8, 30, 438), (9, 300, 438), (10, 35, 617), (11, 350, 602), (12, 676, 617)]
    marks = [(n, x * 2, y * 2) for n, x, y in marks]
    for n, x, y in marks:
        r = 26
        dr.ellipse((x - r - 4, y - r - 4, x + r + 4, y + r + 4), fill=(0, 0, 0))
        dr.ellipse((x - r, y - r, x + r, y + r), fill=(255, 242, 58))
        t = str(n)
        tw = dr.textlength(t, font=font)
        dr.text((x - tw / 2, y - 18), t, fill=(13, 2, 32), font=font)
    im.save(out)
    return out

# ---------------------------------------------------------------- page decoration
def neon_bar(c, y, h):
    w, _ = letter
    for i, col in enumerate([PINK, CYAN, LIME, YELLOW, PURPLE]):
        c.setFillColor(col); c.rect(w * i / 5, y, w / 5, h, stroke=0, fill=1)

def on_cover(c, doc):
    w, h = letter
    c.setFillColor(BG); c.rect(0, 0, w, h, stroke=0, fill=1)
    # laser fan
    for k in range(9):
        a = -0.75 + k * 0.19
        col = [PINK, CYAN, LIME][k % 3]
        c.setStrokeColor(col.clone(alpha=0.22)); c.setLineWidth(1.2)
        c.line(w / 2, h + 5, w / 2 + math.sin(a) * h * 1.4, h - math.cos(a) * h * 1.4)
    c.setFont("RaveBlack", 52)
    c.setFillColor(PINK); c.drawString(0.75 * inch, h - 2.0 * inch, "RAVE")
    c.setFillColor(CYAN); c.drawString(0.75 * inch + pdfmetrics.stringWidth("RAVE ", "RaveBlack", 52), h - 2.0 * inch, "FOLDER")
    c.setFillColor(colors.HexColor("#D8CCF5")); c.setFont("RaveMono", 13)
    c.drawString(0.78 * inch, h - 2.45 * inch, "WAVEFOLDER  //  OSCILLOSCOPE  //  LFO")
    neon_bar(c, h - 2.75 * inch, 3)
    c.setFont("RaveBlack", 24); c.setFillColor(colors.white)
    c.drawString(0.75 * inch, h - 3.45 * inch, "USER MANUAL")
    c.setFont("RaveMono", 11); c.setFillColor(YELLOW)
    c.drawString(0.78 * inch, h - 3.8 * inch, f"VERSION {VERSION}  //  VST3 + STANDALONE  //  WINDOWS  MACOS  LINUX")
    iw = w - 1.5 * inch; ih = iw * 720 / 1060
    c.drawImage(os.path.join(IMG, "editor@2x.png"), 0.75 * inch, 1.25 * inch, iw, ih)
    c.setStrokeColor(PURPLE); c.setLineWidth(1); c.rect(0.75 * inch, 1.25 * inch, iw, ih)
    c.setFont("RaveMono", 9); c.setFillColor(colors.HexColor("#9A8CC0"))
    c.drawString(0.78 * inch, 0.8 * inch, "FREE & OPEN SOURCE  //  GNU AGPL v3.0 OR LATER  //  GITHUB.COM/LEXLONGCODING/RAVEFOLDER")

def on_page(c, doc):
    w, h = letter
    c.setFillColor(BG); c.rect(0, h - 0.42 * inch, w, 0.42 * inch, stroke=0, fill=1)
    c.setFont("RaveBlack", 11)
    c.setFillColor(PINK); c.drawString(0.75 * inch, h - 0.28 * inch, "RAVE")
    c.setFillColor(CYAN); c.drawString(0.75 * inch + pdfmetrics.stringWidth("RAVE ", "RaveBlack", 11), h - 0.28 * inch, "FOLDER")
    c.setFont("RaveMono", 8.5); c.setFillColor(colors.HexColor("#D8CCF5"))
    c.drawRightString(w - 0.75 * inch, h - 0.28 * inch, "USER MANUAL  //  v" + VERSION)
    neon_bar(c, h - 0.45 * inch, 2)
    c.setFont("RaveMono", 8.5); c.setFillColor(MUTED)
    c.drawCentredString(w / 2, 0.45 * inch, str(doc.page))

# ---------------------------------------------------------------- content
annotated_overview()
story = [NextPageTemplate("body"), PageBreak()]

TOC = ["1  Welcome", "2  Installing", "3  Quick start", "4  The editor", "5  The wave folder",
       "6  Oscilloscope and fold curve", "7  LFO", "8  Glowstick mod", "9  Presets, quality and lights",
       "10  Using it in a DAW", "11  Sound design tips", "12  Troubleshooting", "13  Parameter reference",
       "14  Credits and license"]
story += [P("Contents", "h1")] + [P(t, "toc") for t in TOC]
story += [Spacer(1, 14), note("<b>In a hurry?</b> Install it (section 2), then follow the five steps in section 3. "
                              "Everything after that is reference.", PINK), PageBreak()]

# 1
story += [P("1  Welcome", "h1"),
          P("Rave Folder is a wavefolder effect. A wavefolder takes the parts of a sound that would normally clip at the top and "
            "bottom and folds them back down instead, again and again as you push harder. The result is a fast-growing "
            "spray of bright harmonics: the vocal, rubbery, \"west coast\" sound of folded synth bass and leads."),
          P("Folding is easier to hear than to describe, so Rave Folder shows you what it is doing. An oscilloscope draws the "
            "sound going in and the folded sound coming out, and a fold-curve display shows exactly how each level of input "
            "is folded. A tempo-synced LFO moves the knobs for you, and the whole thing sits under a rave light show."),
          P("What's inside", "h2")]
story += bullets([
    "<b>Wave folder</b> with four fold shapes (SINE, TRIANGLE, WARM, WRAP), DRIVE, FOLD, SYMMETRY, up to four cascaded "
    "STAGES, a TONE filter, MIX and OUTPUT.",
    "<b>Oversampling</b> up to 8x to keep the folds clean.",
    "<b>Oscilloscope</b> with input and output traces, trigger, auto-zoom, freeze and phosphor trails.",
    "<b>Fold curve</b> display that lights up the part of the curve your signal reaches.",
    "<b>LFO</b> with 8 waves, host sync (4 bars to 1/32, dotted and triplets) or free rate, phase and stereo spread.",
    "<b>Glowstick mod</b>: five depth sliders send the LFO to DRIVE, FOLD, SYMMETRY, TONE and MIX.",
    "<b>10 presets</b>, and a light show with lasers, spotlights and glowsticks that react to your audio.",
])
story += [P("Where it comes from", "h2"),
          P("The folding core is the WAVE FOLDER from the Bassline YF-21 acid synth. Rave Folder's SINE mode is that "
            "folder unchanged; everything else is built around it.")]

# 2
story += [PageBreak(), P("2  Installing", "h1"),
          P(f"Download the file for your system from the Releases page: {M('github.com/LexLongcoding/RaveFolder/releases')}. "
            "Each download contains the VST3 plugin, a standalone app, this manual and the license."),
          table([["System", "Download", "Copy Rave Folder.vst3 to"],
                 ["Windows 10/11 (64-bit)", M(f"RaveFolder-v{VERSION}-Windows-x64.zip"), M("C:\\Program Files\\Common Files\\VST3\\")],
                 ["macOS 10.13+ (Apple Silicon + Intel)", M(f"RaveFolder-v{VERSION}-macOS.zip"), M("~/Library/Audio/Plug-Ins/VST3/")],
                 ["Linux x86-64", M(f"RaveFolder-v{VERSION}-Linux-x86_64.tar.gz"), M("~/.vst3/")]],
                [1.75 * inch, 2.2 * inch, 2.55 * inch]),
          Spacer(1, 8),
          P("Then open your DAW and let it rescan plugins. Rave Folder appears as an effect under <b>Fx / Distortion</b>, "
            "from the maker <b>RaveFolder</b>."),
          P("macOS: the first launch", "h2"),
          P("The macOS build is free and not notarised by Apple, so macOS may refuse to open it the first time. In Terminal, run:"),
          note(M("xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/\"Rave Folder.vst3\"") +
               "<br/>For the standalone app, right-click <b>Rave Folder.app</b>, choose <b>Open</b>, then <b>Open</b> again.", CYAN),
          P("Standalone app", "h2"),
          P("The standalone version runs without a DAW: open it, pick your audio interface in <b>Options -> Audio/MIDI "
            "Settings</b>, and it folds whatever comes into your input. Watch your monitor level when you first try it with "
            "a microphone."),
          P("Building it yourself", "h2"),
          P("You need CMake 3.22 or newer and a C++17 compiler. JUCE downloads automatically:"),
          note(M("cmake -B build -DCMAKE_BUILD_TYPE=Release<br/>cmake --build build --config Release"), PURPLE)]

# 3
story += [PageBreak(), P("3  Quick start", "h1")]
story += bullets([
    "<b>1. Put it on a track.</b> A synth bass, a lead or a pad is a good start. Simple waves (sine, triangle, a mellow saw) "
    "fold the most musically. Play a held note.",
    "<b>2. Turn FOLD.</b> At 0 the sound passes through untouched. Bring it up and watch the pink trace on the "
    "oscilloscope sprout extra peaks: each new peak is a fold.",
    "<b>3. Try the four modes.</b> SINE is smooth and vocal, TRIANGLE bright and buzzy, WARM thick and round, "
    "WRAP harsh and digital.",
    "<b>4. Let the LFO move it.</b> The LFO is on by default and is already moving FOLD (the pink glowstick is up). "
    "Press play in your DAW: it follows your tempo. Change the DIVISION, or try another wave.",
    "<b>5. Balance it.</b> Folding changes the level, so use OUTPUT to match it. Use MIX to blend in the dry sound, "
    "and TONE to tame the top end.",
])
story += [Spacer(1, 6), note("Browse the presets with the <b>&lt;</b> and <b>&gt;</b> arrows at the top. They are a fast way to "
                             "hear what the plugin can do, and a good starting point for your own sounds.", LIME)]

# 4
story += [PageBreak(), P("4  The editor", "h1"),
          shot("overview_annotated.png", W * 0.86, "The Rave Folder editor"),
          table([["#", "Section", "What it does"],
                 ["1", "Logo", "Glows brighter as the output gets louder."],
                 ["2", "Glowsticks", "Decoration that bobs along with the light show."],
                 ["3", "Preset", "Factory presets. Arrows step through them."],
                 ["4", "Quality", "Oversampling: 1X, 2X, 4X or 8X."],
                 ["5", "Lights", "Light show brightness. Turn it all the way down to switch the lights off."],
                 ["6", "Oscilloscope", "Input (cyan) and folded output (pink) waveforms."],
                 ["7", "Fold curve", "How each input level is folded, at the current settings."],
                 ["8", "Fold modes", "SINE, TRIANGLE, WARM, WRAP."],
                 ["9", "Folder knobs", "DRIVE, FOLD, SYMMETRY, STAGES, TONE, MIX, OUTPUT, plus input and output meters."],
                 ["10", "LFO switches", "LFO ON, SYNC, and the orb that glows with the LFO."],
                 ["11", "LFO waves and knobs", "8 waves, RATE or DIVISION, PHASE, STEREO."],
                 ["12", "Glowstick mod", "How much the LFO moves each of five knobs."]],
                [0.35 * inch, 1.5 * inch, 4.65 * inch]),
          Spacer(1, 6),
          P("Knobs: drag up and down (or left and right). Double-click a knob or slider to reset it. Hover over any control "
            "for a short tip.")]

# 5
story += [PageBreak(), P("5  The wave folder", "h1"),
          shot("folder.png", W),
          P("How folding works", "h2"),
          P("Picture the waveform as a line moving up and down between two walls. A clipper flattens the line when it "
            "hits a wall. A folder bounces it back instead. Push harder and it bounces off the far wall too, then back "
            "again. Every bounce adds a new peak to the wave and new harmonics to the sound. That is why folding sounds so "
            "lively as you turn it up: the tone does not just get louder or fuzzier, it sweeps through a whole series of "
            "bright, vocal timbres."),
          P("Fold modes", "h2"),
          P("The four modes are four different walls. Top row: the fold curve for each mode at FOLD 45% (the dotted line "
            "is \"no change\"). Bottom row: what a sine wave (cyan) turns into."),
          mode_figure(),
          Spacer(1, 4),
          table([["Mode", "Character", "Good for"],
                 ["SINE", "Smooth, rounded folds. The Bassline YF-21 folder. Vocal, \"talking\" sweeps.", "Bass, leads, anything"],
                 ["TRIANGLE", "Sharp, linear folds. Brighter and buzzier, with a hard edge.", "Cutting leads, acid"],
                 ["WARM", "Sine folds pushed into soft saturation. Thicker, louder, rounder peaks.", "Fat bass, pads"],
                 ["WRAP", "Past the edge the wave jumps to the other side. Harsh, glitchy, digital.", "Noise, FX, breakdowns"]],
                [0.95 * inch, 3.65 * inch, 1.9 * inch]),
          CondPageBreak(3.2 * inch),
          P("The knobs", "h2"),
          param_figure(),
          P("A sine (cyan) through SINE mode with different settings.", "cap"),
          table([["Knob", "Range", "What it does"],
                 ["DRIVE", "-12 to +24 dB", "Gain into the folder. More drive means more folds. Quiet sources need more."],
                 ["FOLD", "0 to 100 %", "How hard the signal is folded. At 0 the folder is fully bypassed. Small amounts "
                                        "add gentle harmonics; high amounts fold many times over."],
                 ["SYMMETRY", "-100 to +100 %", "Shifts the wave against the folds, so the top and bottom fold differently. "
                                                "This adds even harmonics: hollow, reedy and octave-up tones."],
                 ["STAGES", "1 to 4", "Folders in a row. Each stage folds the output of the last, so harmonics multiply. "
                                      "Two stages is already wild; four is chaos."],
                 ["TONE", "200 Hz to OPEN", "Low-pass filter on the folded sound only. Turn it down to soften the fizz. "
                                            "All the way up is OPEN (no filter)."],
                 ["MIX", "0 to 100 %", "Blend of the dry and folded sound. Lower it for parallel folding that keeps the "
                                       "original body and adds sparkle."],
                 ["OUTPUT", "-24 to +12 dB", "Final level. Folding can change the volume a lot, so match it here."]],
                [0.9 * inch, 1.1 * inch, 4.5 * inch]),
          Spacer(1, 6),
          note("<b>Meters:</b> the two thin bars on the right of the panel show the input (cyan) and output (pink) level. "
               "The output bar turns red at 0 dBFS.", CYAN)]

# 6
story += [PageBreak(), P("6  Oscilloscope and fold curve", "h1"),
          shot("scope.png", W * 0.78, "The oscilloscope"),
          P("The oscilloscope draws about 20 milliseconds of sound: the input in cyan and the folded output in pink. "
            "Faint pink trails show the last few frames, so you can see the wave moving as the LFO works."),
          table([["Control / readout", "What it means"],
                 ["TIME", "How much time the screen shows, 2 to 100 ms. Short for high notes, long for bass."],
                 ["FREEZE", "Holds the current picture so you can study it."],
                 ["IN TRACE", "Shows or hides the cyan input trace."],
                 [M("x1.2"), "Auto-zoom. Quiet signals are enlarged so you can still see their shape."],
                 [M("TRIG / FREE"), "TRIG: the scope has locked to the start of a cycle, so a held note stands still. "
                                    "FREE: no clear cycle found (silence, noise or chords), so it just scrolls."]],
                [1.5 * inch, 5.0 * inch]),
          Spacer(1, 4),
          P("The output trace is delayed by the same tiny amount as the oversampling filter, so input and output always "
            "line up on screen.", "body"),
          CondPageBreak(2.9 * inch),
          P("Fold curve", "h2"),
          Table([[Image(os.path.join(IMG, "foldcurve.png"), width=2.6 * inch, height=2.6 * inch * 302 / 324),
                  [P("The fold curve shows what happens to every input level. Left to right is the input, from full "
                     "negative to full positive; up and down is the output. A straight diagonal would mean \"no change\"; "
                     "every wiggle is a fold."),
                   P("The part of the curve your signal actually reaches lights up bright green; the rest stays dim. Turn "
                     "DRIVE or FOLD up and you will see the signal reach further into the wiggles. The yellow spark rides "
                     "the curve at the current input sample."),
                   P("The curve follows the LFO too, so you can watch it squeeze and stretch. It uses exactly the same "
                     "maths as the audio.")]]],
                colWidths=[2.8 * inch, 3.7 * inch],
                style=TableStyle([("VALIGN", (0, 0), (-1, -1), "TOP"), ("LEFTPADDING", (0, 0), (-1, -1), 0)]))]

# 7
story += [PageBreak(), P("7  LFO", "h1"),
          shot("lfo.png", W * 0.8),
          P("The LFO (low-frequency oscillator) is a slow wave that moves knobs for you. It does nothing on its own: "
            "the glowstick sliders (section 8) choose which knobs it moves and how far."),
          P("Waves", "h2"),
          lfo_figure(),
          P("S&amp;H (sample and hold) jumps to a new random level every cycle; SMOOTH RND glides between random levels.", "cap"),
          table([["Control", "What it does"],
                 ["LFO ON", "Switches the LFO on and off. Off, every knob stays where you set it."],
                 ["SYNC", "On: the LFO follows your DAW's tempo and locks to the bar, so the movement lands in the same place "
                          "every time the song plays. Off: it runs freely at RATE."],
                 ["DIVISION", "(SYNC on) Length of one LFO cycle: 4 BARS, 2 BARS, 1 BAR, 1/2, 1/2T, 1/4., 1/4, 1/4T, 1/8., "
                              "1/8, 1/8T, 1/16., 1/16, 1/16T, 1/32. A dot means dotted (1.5x longer); T means triplet."],
                 ["RATE", "(SYNC off) Speed in cycles per second, 0.02 Hz (almost a minute per cycle) to 30 Hz (a fast buzz)."],
                 ["PHASE", "Where in its cycle the LFO starts. With SYNC on, this shifts the wave against the bar: try 90° "
                           "or 180° to move a wobble off the downbeat."],
                 ["STEREO", "Runs the right channel's LFO ahead of the left by up to 180°. The two sides fold differently "
                            "and the sound moves across the stereo field. 0° keeps both sides the same."],
                 ["Orb", "Glows brighter as the LFO rises and dims as it falls."]],
                [1.0 * inch, 5.5 * inch]),
          Spacer(1, 6),
          note("With SYNC on and the DAW stopped, the LFO keeps running at the synced speed so you can still hear it while "
               "you tweak. Press play and it jumps into place with the bar.", YELLOW)]

# 8
story += [PageBreak(), P("8  Glowstick mod", "h1"),
          shot("mod.png", W * 0.6),
          P("Each glowstick sets how much the LFO moves one knob: DRIVE, FOLD, SYMMETRY, TONE or MIX. Drag a stick up for "
            "positive depth (the knob moves with the LFO) or down for negative depth (it moves the opposite way). The "
            "stick glows brighter the more depth it has, and flares as the LFO swings. Double-click a stick to set it "
            "back to 0."),
          P("How far does it move?", "h2"),
          P("At 100% depth the LFO swings the knob up and down by half of its full travel, so a knob at its centre sweeps "
            "the whole range. The knob can't go past its ends, so a knob near the end of its range will sit at the end for "
            "part of each cycle."),
          P("Watching it", "h2"),
          P("Every knob the LFO is moving shows a <b>white comet</b> on its ring: the dot is where the knob really is right now, "
            "and the tail links it back to where you set it. Your own setting never changes, so automation and presets stay "
            "exactly as you left them."),
          P("Ideas", "h2")]
story += bullets([
    "<b>Classic wobble:</b> FOLD +50%, SINE wave, 1/8 or 1/8T.",
    "<b>Rhythmic gate:</b> MIX -100% with SQUARE at 1/16. The fold switches on and off in time.",
    "<b>Talking bass:</b> FOLD +40% and SYMMETRY +20% on TRIANGLE wave, 1/4.",
    "<b>Slow evolution:</b> SYNC off, SMOOTH RND at 0.1 Hz, small amounts on FOLD, SYMMETRY and TONE.",
    "<b>Wide stereo:</b> any of the above with STEREO at 90-180°.",
])

# 9
story += [PageBreak(), P("9  Presets, quality and lights", "h1"),
          shot("header.png", W * 0.75),
          P("Presets", "h2"),
          P("Choose a preset from the menu, or step through with the arrows. Loading a preset sets every sound control. "
            "It leaves QUALITY, LIGHTS and the scope TIME alone. Your DAW also lists the presets as programs."),
          table([["Preset", "What it does"],
                 ["INIT", "The defaults: sine fold at 35%, LFO gently moving FOLD at 1/2."],
                 ["ACID FOLD", "Extra drive and a little symmetry, a triangle LFO at 1/8 on FOLD and SYMMETRY. For 303-style lines."],
                 ["GLOWSTICK WOBBLE", "WARM, two stages, a 1/8T sine wobble on FOLD with TONE moving against it, 90° stereo."],
                 ["LASER SWEEP", "TRIANGLE with a one-bar rising saw sweeping FOLD and DRIVE: a riser."],
                 ["WAREHOUSE GRIT", "WRAP at 60% mix with S&amp;H at 1/16 jumping SYMMETRY around: crunchy and random."],
                 ["STROBE GATE", "Square LFO at 1/16 on MIX: the fold chops on and off."],
                 ["SUB HARMONICS", "Strong symmetry for even harmonics and octave tones, slow smooth-random movement."],
                 ["HAPPY HARDCORE", "Three TRIANGLE stages, falling saw at 1/8 on FOLD and TONE. Bright and fast."],
                 ["CHILL OUT ROOM", "WARM, gentle and filtered, a very slow free-running random drift, wide stereo."],
                 ["BROKEN SPEAKER", "Everything maxed: WRAP, four stages, LFO off. Use with care."]],
                [1.55 * inch, 4.95 * inch]),
          P("Quality (oversampling)", "h2"),
          P("Folding creates very high harmonics. In digital audio, harmonics above the top of the hearing range fold back "
            "down as unrelated, inharmonic tones (aliasing): a metallic, grainy edge, especially on high notes. "
            "Oversampling runs the folder at a higher sample rate so this stays out of the way."),
          table([["Setting", "Sound", "CPU", "Latency at 48 kHz"],
                 ["1X", "Most aliasing. Can be a deliberate lo-fi effect.", "Lowest", "0 samples"],
                 ["2X", "Good for bass and low notes.", "Low", "3 samples"],
                 ["4X (default)", "Clean for most material.", "Medium", "4 samples"],
                 ["8X", "Cleanest, for high leads and heavy folding or STAGES.", "Highest", "5 samples"]],
                [1.1 * inch, 3.0 * inch, 0.9 * inch, 1.5 * inch]),
          P("Lights", "h2"),
          P("The LIGHTS knob sets the brightness of the light show: lasers, spotlights and haze. Everything moves smoothly "
            "with no strobing. Turn it all the way down to switch the light show off, which also saves a little CPU. "
            "LIGHTS is saved with your project but can't be automated.")]

# 10
story += [PageBreak(), P("10  Using it in a DAW", "h1")]
story += bullets([
    "<b>Mono and stereo:</b> works on mono and stereo tracks. On stereo tracks each side is folded separately, and STEREO "
    "gives each side its own LFO position.",
    "<b>Latency:</b> Rave Folder reports its few samples of oversampling latency to your DAW, which compensates for it "
    "automatically.",
    "<b>Automation:</b> every sound control can be automated. Automate FOLD for builds and drops, or switch the fold "
    "MODE between sections.",
    "<b>Saving:</b> all settings, including the preset name, are saved with your project.",
    "<b>Tempo sync:</b> SYNC reads the tempo and position from your DAW. It works in loops and when you jump around the "
    "timeline.",
    "<b>Placement:</b> put it before a filter or amp simulator to shape the folded harmonics, or after reverb for "
    "folded, shimmering tails. Put an EQ or compressor after it to tame peaks.",
    "<b>Send effect:</b> set MIX to 100%, put it on a send, and blend folded harmonics in with the send level.",
])

# 11
story += [P("11  Sound design tips", "h1")]
story += bullets([
    "<b>Start simple.</b> Sine and triangle waves fold the most clearly. Rich sounds such as full chords turn to noise quickly; "
    "use less FOLD and more MIX with them.",
    "<b>Level is a control.</b> The folder reacts to how loud the input is. Velocity, envelopes and compression before "
    "Rave Folder all change the tone, not just the volume. A synth's amp envelope becomes a timbre envelope.",
    "<b>Drive vs. fold.</b> Both push the signal into the folds. DRIVE also brings quiet signals up to working level; "
    "FOLD controls how steep the folds are.",
    "<b>Symmetry for octaves.</b> High SYMMETRY on a sine input gives a tone an octave up: great for hollow leads.",
    "<b>Tame the fizz.</b> TONE around 3-6 kHz keeps the growl and loses the hiss.",
    "<b>Parallel folding.</b> MIX at 30-50% keeps the original's weight and adds harmonics over the top.",
    "<b>Watch the curve.</b> If the bright part of the fold curve covers only the straight middle, the signal is too quiet "
    "to fold: add DRIVE.",
])

# 12
story += [PageBreak(), P("12  Troubleshooting", "h1"),
          table([["Problem", "Try this"],
                 ["Nothing happens when I turn knobs", "Check FOLD is above 0: at 0 the folder is bypassed. Check MIX is above 0."],
                 ["The effect is very subtle", "The input may be quiet. Add DRIVE until the fold curve's bright part reaches the wiggles."],
                 ["It's much louder or quieter", "Folding changes level. Use OUTPUT, and watch the meters."],
                 ["Grainy, metallic high notes", "That's aliasing. Raise QUALITY to 8X, or lower TONE."],
                 ["LFO doesn't move anything", "LFO ON must be lit, and at least one glowstick must be above or below 0."],
                 ["Synced LFO isn't in time", "Make sure SYNC is lit. Your DAW must send tempo (all major DAWs do)."],
                 ["Scope is scrolling, not still", "It shows FREE when it can't find a cycle (silence, noise, chords). Use FREEZE."],
                 ["Plugin not found by the DAW", "Check the VST3 folder in section 2 and rescan plugins."],
                 ["macOS says it can't be opened", "See \"macOS: the first launch\" in section 2."],
                 ["The UI uses too much CPU", "Turn LIGHTS down or off, or close the plugin window. The audio doesn't need it open."]],
                [2.1 * inch, 4.4 * inch])]

# 13
story += [PageBreak(), P("13  Parameter reference", "h1"),
          P("Names as your DAW shows them for automation, with ranges and defaults."),
          table([["Parameter", "Range", "Default"],
                 ["Drive", "-12 to +24 dB", "0 dB"], ["Fold", "0 to 100 %", "35 %"], ["Symmetry", "-100 to +100 %", "0 %"],
                 ["Fold Mode", "SINE, TRIANGLE, WARM, WRAP", "SINE"], ["Stages", "1 to 4", "1"],
                 ["Tone", "200 Hz to 20 kHz (OPEN)", "OPEN"], ["Mix", "0 to 100 %", "100 %"], ["Output", "-24 to +12 dB", "0 dB"],
                 ["Oversampling", "1X, 2X, 4X, 8X", "4X"], ["LFO On", "off / on", "on"],
                 ["LFO Wave", "SINE, TRIANGLE, SAW UP, SAW DOWN, SQUARE, PULSE, S&amp;H, SMOOTH RND", "SINE"],
                 ["LFO Sync", "off / on", "on"], ["LFO Rate", "0.02 to 30 Hz", "1.0 Hz"],
                 ["LFO Division", "4 BARS to 1/32 (15 values)", "1/2"], ["LFO Phase", "0 to 360°", "0°"],
                 ["LFO Stereo", "0 to 180°", "0°"],
                 ["LFO &gt; drive / fold / symmetry / tone / mix", "-100 to +100 %", "0 % (fold +30 %)"],
                 ["Light Show (not automatable)", "0 to 100 %", "80 %"], ["Scope Time (not automatable)", "2 to 100 ms", "20 ms"]],
                [2.5 * inch, 2.9 * inch, 1.1 * inch]),
          P("Specifications", "h2")]
story += bullets([
    "Formats: VST3 and standalone. Windows (x64), macOS (universal: Apple Silicon and Intel), Linux (x86-64).",
    "Channels: mono or stereo in and out.",
    "Processing: 32-bit float; folder, tone filter and mix run oversampled (polyphase IIR, 1-8x).",
    "Modulation: LFO evaluated every 16 samples, with every setting smoothly ramped sample by sample, so there is no zipper noise.",
    "Latency: 0-5 samples depending on QUALITY, reported to the host.",
])

# 14
story += [PageBreak(), P("14  Credits and license", "h1"),
          P("Rave Folder is free and open source under the <b>GNU Affero General Public License v3.0 or later</b>. You can "
            "use it in any music, commercial or not. If you share a modified version of the plugin, you must share its "
            f"source code under the same license. Source: {M('github.com/LexLongcoding/RaveFolder')}.")]
story += bullets([
    "<b>Bassline YF-21</b> by LexLongcoding: the wave folder core and the basis of the LFO (AGPL-3.0-or-later).",
    "<b>JUCE</b> 8 audio framework, used under the AGPLv3.",
    "<b>VST3 SDK</b> by Steinberg Media Technologies, as bundled with JUCE. VST is a trademark of Steinberg Media "
    "Technologies GmbH. Rave Folder is not affiliated with Steinberg.",
    "<b>Orbitron</b> by The League of Moveable Type (instanced and renamed \"Decu Display\") and <b>Share Tech Mono</b> "
    "by Carrois Type Design, both under the SIL Open Font License 1.1.",
])
story += [Spacer(1, 10), P(f"Rave Folder - Copyright (C) 2026 LexLongcoding. Manual for version {VERSION}.", "cap")]

# ---------------------------------------------------------------- build
doc = BaseDocTemplate(OUT, pagesize=letter, leftMargin=inch, rightMargin=inch, topMargin=0.85 * inch,
                      bottomMargin=0.8 * inch, title="Rave Folder User Manual", author="LexLongcoding")
frame = Frame(doc.leftMargin, doc.bottomMargin, doc.width, doc.height, id="f")
doc.addPageTemplates([PageTemplate(id="cover", frames=[frame], onPage=on_cover),
                      PageTemplate(id="body", frames=[frame], onPage=on_page)])
doc.build(story)
print("wrote", OUT)
