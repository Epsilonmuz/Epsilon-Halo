#include "PluginEditor.h"

using namespace halo::ui;

namespace
{
constexpr int kSaveId = 1001, kDeleteId = 1002, kFolderId = 1003, kUserBase = 101;

// group colours: TONE warm, MOTION violet, STAGE + the main four ice
const juce::Colour kTone (0xffffb36b), kMotion (0xffb9a4ff);

bool sameParams (const halo::Params& a, const halo::Params& b)
{
    return a.mode == b.mode && a.predelayMs == b.predelayMs && a.decay == b.decay && a.size == b.size && a.lowMult == b.lowMult
        && a.highMult == b.highMult && a.diffusion == b.diffusion && a.modulation == b.modulation && a.early == b.early
        && a.width == b.width && a.lowCut == b.lowCut && a.highCut == b.highCut;
}

const char* kDefaultHelp = "Hover over any control to see what it does.   Double-click a knob to reset it.   Drag the halo to shape the space.";
}

// ============================================================================ KnobBox
KnobBox::KnobBox (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& title, const juce::String& tip, bool isHero)
    : name (title), hero (isHero), att (s, id, slider)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setTooltip (title.toUpperCase() + ":  " + tip);
    if (auto* prm = s.getParameter (id))
        slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    slider.onValueChange = [this] { repaint (getLocalBounds().removeFromBottom ((int) ((hero ? 46 : 34) * scale))); };
    addAndMakeVisible (slider);
}

void KnobBox::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom ((int) ((hero ? 46 : 34) * scale));
    const int d = juce::jmin (r.getWidth(), r.getHeight());
    slider.setBounds (r.withSizeKeepingCentre (d, d));
}

void KnobBox::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().removeFromBottom ((int) ((hero ? 46 : 34) * scale)).toFloat();
    g.setColour (slider.isMouseOverOrDragging() ? hue : col::quiet);
    g.setFont (font ((hero ? 12.5f : 10.5f) * scale, true, 0.16f));
    g.drawText (name.toUpperCase(), r.removeFromTop ((hero ? 18.0f : 15.0f) * scale), juce::Justification::centred);
    g.setFont (font ((hero ? 19.0f : 13.0f) * scale, true));
    g.setColour (overrideText.isNotEmpty() ? col::accent : (isEnabled() ? col::text : col::faint));
    g.drawText (overrideText.isNotEmpty() ? overrideText : slider.getTextFromValue (slider.getValue()), r, juce::Justification::centredTop);
}

// ============================================================================ HaloView
HaloView::HaloView (juce::AudioProcessorValueTreeState& s)
    : apvts (s), sizeP (s.getParameter ("size")), decayP (s.getParameter ("decay"))
{
    setTooltip ("THE HALO:  your reverb as light. Bigger ring = bigger space; the rings fade exactly as fast as the bass (warm), "
                "mids (white) and treble (ice) really decay. Drag left / right for SIZE, up / down for DECAY.");
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
}

void HaloView::mouseDown (const juce::MouseEvent&)
{
    dragging = true;
    startSize = sizeP->getValue();
    startDecay = decayP->getValue();
    sizeP->beginChangeGesture();
    if (! decayLocked) decayP->beginChangeGesture();
}

void HaloView::mouseDrag (const juce::MouseEvent& e)
{
    const float dx = (float) e.getDistanceFromDragStartX() / (float) juce::jmax (1, getWidth());
    const float dy = (float) e.getDistanceFromDragStartY() / (float) juce::jmax (1, getHeight());
    const float fine = e.mods.isShiftDown() ? 0.25f : 1.0f;
    sizeP->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, startSize + dx * 1.1f * fine));
    if (! decayLocked) decayP->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, startDecay - dy * 1.1f * fine));
}

void HaloView::mouseUp (const juce::MouseEvent&)
{
    dragging = false;
    sizeP->endChangeGesture();
    if (! decayLocked) decayP->endChangeGesture();
    repaint();
}

void HaloView::mouseDoubleClick (const juce::MouseEvent&)
{
    for (auto* prm : { sizeP, decayP })
    {
        if (prm == decayP && decayLocked) continue;
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->getDefaultValue());
        prm->endChangeGesture();
    }
}

void HaloView::paint (juce::Graphics& g)
{
    const float s = scale;
    auto r = getLocalBounds().toFloat();
    // stage: deep night with a soft floor glow
    {
        juce::ColourGradient bg (juce::Colour (0xff0e1a33), r.getCentreX(), r.getY() + r.getHeight() * 0.45f,
                                 juce::Colour (0xff060910), r.getRight(), r.getBottom(), true);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (r, 12.0f * s);
        g.setColour (col::line);
        g.drawRoundedRectangle (r.reduced (0.5f), 12.0f * s, 1.0f);
    }
    g.saveState();
    juce::Path clip; clip.addRoundedRectangle (r.reduced (1.0f), 12.0f * s);
    g.reduceClipRegion (clip);

    const auto c = juce::Point<float> (r.getCentreX(), r.getY() + r.getHeight() * 0.52f);
    const float energy = juce::jlimit (0.0f, 1.0f, std::sqrt (live) * 1.6f);
    const float glow = 0.55f + 0.45f * energy;
    const bool frozen = p.freeze;
    const float widthK = 0.78f + 0.22f * juce::jlimit (0.0f, 1.5f, p.width) / 1.5f * 1.4f;

    // ring geometry: SIZE sets how far the halo reaches, PRE-DELAY opens a dark gap in the middle
    const float maxRx = r.getWidth() * 0.47f * widthK;
    const float outer = maxRx * (0.55f + 0.45f * p.size);
    const float pre = juce::jlimit (0.0f, 1.0f, p.predelayMs / 300.0f);
    const float inner = outer * (0.22f + 0.30f * pre);
    const float tilt = 0.40f;    // ring seen from slightly above: a halo

    // the core: a breathing bloom that follows the live tail
    {
        const float core = inner * 1.9f;
        juce::ColourGradient cg (col::accent.withAlpha (0.10f + 0.30f * energy), c.x, c.y, col::accent.withAlpha (0.0f), c.x + core * 1.6f, c.y, true);
        g.setGradientFill (cg);
        g.fillEllipse (c.x - core * 1.6f, c.y - core * 1.6f * tilt * 1.8f, core * 3.2f, core * 3.2f * tilt * 1.8f);
    }

    // time axis: ring k sits at time t_k after the pre-delay; its light = the measured level of each band then
    const float shown = juce::jlimit (0.4f, 30.0f, std::max ({ rt[0], rt[1], rt[2] }) * 1.05f);
    constexpr int N = 13;
    const float modAmt = p.modulation * (p.voicing == halo::Modern ? 0.45f : p.voicing == halo::Random ? 1.35f : 1.0f);
    const float buildT = 0.02f + 0.3f * p.build;
    for (int k = N - 1; k >= 0; --k)
    {
        const float u = (float) k / (float) (N - 1);
        const float t = u * shown;
        float lvl[3], sum = 0.0f, top = 0.0f;
        for (int b = 0; b < 3; ++b)
        {
            const float db = -60.0f * t / juce::jmax (0.05f, rt[b]);          // band level in dB at time t
            lvl[b] = juce::jlimit (0.0f, 1.0f, 1.0f + db / 60.0f);
            sum += lvl[b]; top = juce::jmax (top, lvl[b]);
        }
        if (top <= 0.002f) continue;
        juce::Colour colour = col::band (1);
        if (sum > 0.0f)
        {
            float rr = 0, gg = 0, bb = 0;
            for (int b = 0; b < 3; ++b)
            {
                const auto cb = col::band (b);
                rr += cb.getFloatRed() * lvl[b]; gg += cb.getFloatGreen() * lvl[b]; bb += cb.getFloatBlue() * lvl[b];
            }
            colour = juce::Colour::fromFloatRGBA (rr / sum, gg / sum, bb / sum, 1.0f);
        }
        if (frozen) colour = colour.interpolatedWith (juce::Colour (0xffdff6ff), 0.55f);
        const float swell = p.build > 0.01f ? juce::jlimit (0.25f, 1.0f, t / buildT) : 1.0f;
        float alpha = juce::jmin (1.0f, std::pow (top, 1.1f) * glow * swell * 1.25f);

        const float rx = inner + (outer - inner) * u;
        const float ry = rx * tilt;
        juce::Path ring;
        constexpr int P = 120;
        for (int i = 0; i <= P; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / (float) P;
            float wob = std::sin (3.0f * a + phase + (float) k * 0.7f) + 0.6f * std::sin (5.0f * a - phase * 1.37f + (float) k * 1.3f);
            if (p.voicing == halo::Random) wob += 0.8f * std::sin (7.0f * a + phase * 2.11f + (float) k * 2.9f) * std::sin (phase * 0.37f + (float) k);
            const float d = 1.0f + modAmt * 0.035f * (0.25f + u) * wob;
            const auto pt = juce::Point<float> (c.x + std::cos (a) * rx * d, c.y + std::sin (a) * ry * d);
            if (i == 0) ring.startNewSubPath (pt); else ring.lineTo (pt);
        }
        ring.closeSubPath();
        // diffusion: smoother, wider light; low diffusion = crisper, grainier rings
        const bool lead = k == 0;     // the halo itself: the first, brightest ring
        if (lead)
        {
            g.setColour (colour.withAlpha (alpha * 0.05f));
            g.strokePath (ring, juce::PathStrokeType (56.0f * s));
        }
        g.setColour (colour.withAlpha (alpha * (lead ? 0.12f : 0.06f)));
        g.strokePath (ring, juce::PathStrokeType ((lead ? 26.0f : 12.0f + 10.0f * p.diffusion) * s));
        g.setColour (colour.withAlpha (alpha * (lead ? 0.28f : 0.14f + 0.12f * p.diffusion)));
        g.strokePath (ring, juce::PathStrokeType ((lead ? 9.0f : 4.0f + 4.0f * p.diffusion) * s));
        g.setColour (colour.withAlpha (alpha * (lead ? 1.0f : 0.95f - 0.4f * p.diffusion)));
        g.strokePath (ring, juce::PathStrokeType ((lead ? 2.6f : 1.2f + 0.8f * (1.0f - u)) * s));
    }

    // light dust drifting up through the space (stands still when frozen)
    {
        juce::Random rng (77);
        for (int i = 0; i < 48; ++i)
        {
            const float x = r.getX() + rng.nextFloat() * r.getWidth();
            const float speed = 0.015f + 0.04f * rng.nextFloat();
            const float y01 = std::fmod (rng.nextFloat() + phase * speed, 1.0f);
            const float y = r.getBottom() - y01 * r.getHeight();
            const float a = (0.10f + 0.45f * energy) * std::sin (juce::MathConstants<float>::pi * y01);
            const float rad = (0.7f + 1.3f * rng.nextFloat()) * s;
            g.setColour ((i % 5 == 0 ? col::band (0) : col::accent).withAlpha (juce::jlimit (0.0f, 1.0f, a)));
            g.fillEllipse (x - rad, y - rad, rad * 2, rad * 2);
        }
    }

    // early reflections: sparks on the first rings (not in PLATE: a plate has no walls)
    if (p.mode != halo::Plate && p.early > 0.02f)
    {
        juce::Random rng (1234 + p.mode);
        const int n = 10 + (int) (22 * p.early);
        for (int i = 0; i < n; ++i)
        {
            const float u = rng.nextFloat() * 0.22f;
            const float a = rng.nextFloat() * juce::MathConstants<float>::twoPi;
            const float rx = inner + (outer - inner) * u;
            const float twinkle = 0.55f + 0.45f * std::sin (phase * 2.3f + (float) i * 1.7f);
            const float rad = (1.2f + 2.2f * rng.nextFloat()) * s;
            g.setColour (col::text.withAlpha (juce::jlimit (0.0f, 1.0f, p.early * twinkle * glow)));
            g.fillEllipse (c.x + std::cos (a) * rx - rad, c.y + std::sin (a) * rx * tilt - rad, rad * 2, rad * 2);
        }
    }
    g.restoreState();

    // overlays: what you are changing while you drag, the hint otherwise
    g.setFont (font (10.0f * s, true, 0.18f));
    if (dragging)
    {
        const auto txt = "SIZE " + juce::String (juce::roundToInt (p.size * 100)) + " %"
                         + (decayLocked ? juce::String ("   (DECAY IS TEMPO-SYNCED)") : "   DECAY " + juce::String (p.decay, 2) + " s");
        g.setColour (col::text);
        g.setFont (font (15.0f * s, true, 0.12f));
        g.drawText (txt, r.withTrimmedTop (r.getHeight() - 40.0f * s), juce::Justification::centred);
    }
    else
    {
        g.setColour (isMouseOver() ? col::quiet : col::faint);
        g.drawText (juce::String::fromUTF8 ("DRAG   \xe2\x86\x94 SIZE    \xe2\x86\x95 DECAY"),
                    r.withTrimmedTop (r.getHeight() - 30.0f * s), juce::Justification::centred);
    }
    if (frozen)
    {
        g.setColour (juce::Colour (0xffdff6ff));
        g.setFont (font (14.0f * s, true, 0.4f));
        g.drawText ("FROZEN", r.reduced (16.0f * s, 12.0f * s), juce::Justification::topRight);
    }
    g.setColour (col::faint);
    g.setFont (font (10.0f * s, true, 0.18f));
    g.drawText (juce::String (halo::modeName (p.mode)) + juce::String::fromUTF8 ("  \xc2\xb7  ") + halo::voicingName (p.voicing),
                r.reduced (16.0f * s, 12.0f * s), juce::Justification::topLeft);
}

// ============================================================================ CardButton
void CardButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const float s = scale;
    const bool on = getToggleState();
    auto r = getLocalBounds().toFloat().reduced (1.5f * s);
    const float rad = 10.0f * s;
    juce::ColourGradient bg (col::bg2.brighter (on ? 0.14f : over ? 0.07f : 0.0f), r.getX(), r.getY(),
                             col::bg1.darker (down ? 0.2f : 0.0f), r.getX(), r.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (r, rad);
    if (on)
    {
        juce::ColourGradient lit (col::accent.withAlpha (0.20f), r.getCentreX(), r.getY(), col::accent.withAlpha (0.0f), r.getCentreX(), r.getBottom(), false);
        g.setGradientFill (lit);
        g.fillRoundedRectangle (r, rad);
        g.setColour (col::accent.withAlpha (0.9f));
        g.drawRoundedRectangle (r, rad, 1.4f * s);
        g.fillRoundedRectangle (r.getCentreX() - 14.0f * s, r.getBottom() - 4.5f * s, 28.0f * s, 3.0f * s, 1.5f * s);
    }
    else
    {
        g.setColour (over ? col::accent.withAlpha (0.45f) : col::line);
        g.drawRoundedRectangle (r, rad, 1.0f);
    }

    auto content = r.reduced (iconId >= 0 ? 8.0f * s : 10.0f * s, 6.0f * s);
    const auto ink = on ? col::text : col::quiet;
    if (iconId >= 0)
    {
        const float sz = juce::jmin (content.getHeight() * 0.70f, 28.0f * s);
        auto ic = content.removeFromLeft (sz + 6.0f * s).withSizeKeepingCentre (sz, sz);
        auto P = [&] (float x, float y) { return juce::Point<float> (ic.getX() + x * ic.getWidth(), ic.getY() + y * ic.getHeight()); };
        juce::Path pth;
        switch (iconId)
        {
            case 0: // PLATE: a hanging sheet
                pth.addRoundedRectangle (P (0.12f, 0.40f).x, P (0.12f, 0.40f).y, ic.getWidth() * 0.76f, ic.getHeight() * 0.48f, 2.0f * s);
                pth.startNewSubPath (P (0.28f, 0.40f)); pth.lineTo (P (0.20f, 0.08f));
                pth.startNewSubPath (P (0.72f, 0.40f)); pth.lineTo (P (0.80f, 0.08f));
                pth.startNewSubPath (P (0.24f, 0.64f)); pth.quadraticTo (P (0.37f, 0.52f), P (0.50f, 0.64f)); pth.quadraticTo (P (0.63f, 0.76f), P (0.76f, 0.64f));
                break;
            case 1: // HALL: a wide vaulted roof on columns
                pth.startNewSubPath (P (0.02f, 0.92f)); pth.lineTo (P (0.98f, 0.92f));
                pth.startNewSubPath (P (0.06f, 0.92f)); pth.lineTo (P (0.06f, 0.48f)); pth.quadraticTo (P (0.50f, 0.02f), P (0.94f, 0.48f)); pth.lineTo (P (0.94f, 0.92f));
                for (float x : { 0.32f, 0.50f, 0.68f }) { pth.startNewSubPath (P (x, 0.58f)); pth.lineTo (P (x, 0.92f)); }
                break;
            case 2: // CHAMBER: a box within a box
                pth.addRoundedRectangle (P (0.10f, 0.14f).x, P (0.10f, 0.14f).y, ic.getWidth() * 0.80f, ic.getHeight() * 0.76f, 4.0f * s);
                pth.addRoundedRectangle (P (0.34f, 0.36f).x, P (0.34f, 0.36f).y, ic.getWidth() * 0.32f, ic.getHeight() * 0.32f, 2.0f * s);
                pth.startNewSubPath (P (0.12f, 0.16f)); pth.lineTo (P (0.34f, 0.36f));
                pth.startNewSubPath (P (0.88f, 0.16f)); pth.lineTo (P (0.66f, 0.36f));
                pth.startNewSubPath (P (0.12f, 0.88f)); pth.lineTo (P (0.34f, 0.68f));
                pth.startNewSubPath (P (0.88f, 0.88f)); pth.lineTo (P (0.66f, 0.68f));
                break;
            case 3: // ROOM: a cube
                pth.addRectangle (P (0.08f, 0.36f).x, P (0.08f, 0.36f).y, ic.getWidth() * 0.56f, ic.getHeight() * 0.56f);
                pth.startNewSubPath (P (0.08f, 0.36f)); pth.lineTo (P (0.36f, 0.08f)); pth.lineTo (P (0.92f, 0.08f)); pth.lineTo (P (0.64f, 0.36f));
                pth.startNewSubPath (P (0.92f, 0.08f)); pth.lineTo (P (0.92f, 0.64f)); pth.lineTo (P (0.64f, 0.92f));
                break;
            default: // CATHEDRAL: a pointed gothic arch with a rose window
                pth.startNewSubPath (P (0.16f, 0.96f)); pth.lineTo (P (0.16f, 0.46f)); pth.quadraticTo (P (0.16f, 0.12f), P (0.50f, 0.02f));
                pth.quadraticTo (P (0.84f, 0.12f), P (0.84f, 0.46f)); pth.lineTo (P (0.84f, 0.96f));
                pth.startNewSubPath (P (0.36f, 0.96f)); pth.lineTo (P (0.36f, 0.66f)); pth.quadraticTo (P (0.50f, 0.52f), P (0.64f, 0.66f)); pth.lineTo (P (0.64f, 0.96f));
                pth.addEllipse (P (0.42f, 0.26f).x, P (0.42f, 0.26f).y, ic.getWidth() * 0.16f, ic.getHeight() * 0.16f);
                break;
        }
        g.setColour (on ? col::accent : col::quiet);
        g.strokePath (pth, juce::PathStrokeType (1.5f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const auto just = iconId >= 0 ? juce::Justification::centredLeft : juce::Justification::centred;
    auto top = content.removeFromTop (content.getHeight() * 0.54f);
    g.setColour (ink);
    g.setFont (font ((iconId >= 0 ? 11.5f : 12.5f) * s, true, iconId >= 0 ? 0.06f : 0.14f));
    g.drawText (getButtonText(), top, iconId >= 0 ? juce::Justification::bottomLeft : juce::Justification::centredBottom);
    g.setColour (on ? col::quiet : col::faint);
    g.setFont (font (10.5f * s));
    g.drawText (subtitle, content, iconId >= 0 ? juce::Justification::topLeft : juce::Justification::centredTop);
    juce::ignoreUnused (just);
}

// ============================================================================ DecayLandscape
void DecayLandscape::drawGrid()
{
    const float s = scale;
    grid = juce::Image (juce::Image::ARGB, juce::jmax (1, getWidth()), juce::jmax (1, getHeight()), true, juce::SoftwareImageType());
    juce::Graphics g (grid);
    auto r = getLocalBounds().toFloat();
    juce::ColourGradient bg (juce::Colour (0xff0d1526), r.getCentreX(), r.getY(), juce::Colour (0xff070b13), r.getCentreX(), r.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (r, 10.0f * s);
    g.setColour (col::line);
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f * s, 1.0f);
    auto plot = r.reduced (44.0f * s, 22.0f * s).withTrimmedBottom (14.0f * s);
    g.setFont (font (9.5f * s, true, 0.1f));
    for (int db = 0; db >= -60; db -= 10)
    {
        const float y = plot.getY() + plot.getHeight() * (float) -db / 60.0f;
        g.setColour (col::line.withAlpha (db == -60 ? 0.9f : 0.45f));
        g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
        g.setColour (col::faint);
        g.drawText (juce::String (db) + " dB", juce::Rectangle<float> (r.getX(), y - 7 * s, 40 * s, 14 * s), juce::Justification::centredRight);
    }
    const float secs = has ? result.seconds : 3.0f;
    const float step = secs > 8 ? 2.0f : secs > 3 ? 1.0f : secs > 1.2f ? 0.5f : 0.2f;
    for (float t = 0; t <= secs + 1e-3f; t += step)
    {
        const float x = plot.getX() + plot.getWidth() * t / secs;
        g.setColour (col::line.withAlpha (0.35f));
        g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
        g.setColour (col::faint);
        g.drawText (juce::String (t, step < 1 ? 1 : 0) + " s", juce::Rectangle<float> (x - 20 * s, plot.getBottom() + 4 * s, 40 * s, 12 * s), juce::Justification::centred);
    }
    gridSeconds = secs;
}

void DecayLandscape::paint (juce::Graphics& g)
{
    const float s = scale;
    if (grid.isNull() || (has && std::abs (gridSeconds - result.seconds) > 1e-3f)) drawGrid();
    g.drawImageAt (grid, 0, 0);
    auto r = getLocalBounds().toFloat();
    auto plot = r.reduced (44.0f * s, 22.0f * s).withTrimmedBottom (14.0f * s);

    // live tail glow: a halo of ice light rising with the actual reverb output
    if (live > 0.0005f)
    {
        const float a = juce::jlimit (0.0f, 0.55f, std::sqrt (live) * 1.2f);
        juce::ColourGradient glow (col::accent.withAlpha (a), plot.getX(), plot.getY() + plot.getHeight() * 0.25f,
                                   col::accent.withAlpha (0.0f), plot.getX() + plot.getWidth() * 0.6f, plot.getY() + plot.getHeight() * 0.25f, true);
        g.setGradientFill (glow);
        g.fillRect (plot);
    }
    if (! has)
    {
        g.setColour (col::faint);
        g.setFont (font (12.0f * s, true, 0.16f));
        g.drawText ("MEASURING...", plot, juce::Justification::centred);
        return;
    }

    // early reflections: thin spikes along the top of the first 160 ms
    {
        float mx = 1e-6f;
        for (float e : result.early) mx = std::max (mx, e);
        const float erW = plot.getWidth() * juce::jmin (1.0f, 0.16f / result.seconds);
        g.setColour (col::accent.withAlpha (0.55f));
        for (int k = 0; k < 64; ++k)
        {
            const float h = plot.getHeight() * 0.22f * std::pow (result.early[k] / mx, 0.6f);
            const float x = plot.getX() + erW * (float) k / 64.0f;
            if (h > 1.0f) g.fillRect (x, plot.getY(), juce::jmax (1.0f, erW / 64.0f * 0.6f), h);
        }
    }

    // the three measured decay curves (Schroeder energy decay), drawn back to front with a soft glow
    for (int b : { 0, 2, 1 })
    {
        juce::Path p, fill;
        float lastX = plot.getX();
        for (int k = 0; k < DecayResult::kPoints; ++k)
        {
            const float x = plot.getX() + plot.getWidth() * (float) k / (float) (DecayResult::kPoints - 1);
            const float y = plot.getY() + plot.getHeight() * juce::jlimit (0.0f, 1.0f, -result.curve[b][k] / 60.0f);
            if (k == 0) { p.startNewSubPath (x, y); fill.startNewSubPath (x, plot.getBottom()); fill.lineTo (x, y); }
            else { p.lineTo (x, y); fill.lineTo (x, y); }
            lastX = x;
            if (result.curve[b][k] <= -60.0f) break;          // the curve ends where it reaches the floor
        }
        fill.lineTo (lastX, plot.getBottom());
        fill.closeSubPath();
        const auto c = col::band (b);
        juce::ColourGradient area (c.withAlpha (b == 1 ? 0.16f : 0.10f), plot.getX(), plot.getY(), c.withAlpha (0.0f), plot.getX(), plot.getBottom(), false);
        g.setGradientFill (area);
        g.fillPath (fill);
        g.setColour (c.withAlpha (frozen ? 0.15f : 0.22f));
        g.strokePath (p, juce::PathStrokeType (7.0f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType ((b == 1 ? 2.4f : 1.8f) * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // RT60 mark: where the curve crosses -60 dB (measured T30 x 2)
        const float rt = result.rt60[b];
        if (rt > 0.0f && rt < result.seconds)
        {
            const float x = plot.getX() + plot.getWidth() * rt / result.seconds;
            g.setColour (c.withAlpha (0.8f));
            g.drawLine (x, plot.getBottom() - 10 * s, x, plot.getBottom(), 2.0f * s);
        }
    }

    // legend
    const char* names[] = { "BASS", "MIDS", "TREBLE" };
    auto lg = juce::Rectangle<float> (plot.getRight() - 230 * s, plot.getY() + 4 * s, 230 * s, 16 * s);
    g.setFont (font (10.0f * s, true, 0.14f));
    for (int b = 0; b < 3; ++b)
    {
        auto cell = lg.removeFromLeft (76 * s);
        g.setColour (col::band (b));
        g.fillEllipse (cell.getX(), cell.getCentreY() - 3 * s, 6 * s, 6 * s);
        g.drawText (names[b], cell.withTrimmedLeft (10 * s), juce::Justification::centredLeft);
    }
    if (frozen)
    {
        g.setColour (col::accent);
        g.setFont (font (13.0f * s, true, 0.3f));
        g.drawText ("FROZEN", plot.reduced (8 * s), juce::Justification::bottomRight);
    }
}

// ============================================================================ Editor
HaloEditor::HaloEditor (HaloProcessor& p)
    : AudioProcessorEditor (p), proc (p), haloView (p.apvts),
      predelay (p.apvts, "predelay", "Pre-delay", "a gap before the reverb starts. Keeps the dry sound clear and in front: 10-30 ms for drums, 30-80 ms for vocals.", true),
      size (p.apvts, "size", "Size", "how big the space is. Small = close and tight, big = wide and far away.", true),
      decay (p.apvts, "decay", "Decay", "how long the reverb rings (RT60). 0.5-1 s rooms and drums, 1.2-2.5 s vocals, 3 s+ halls and pads.", true),
      diffusion (p.apvts, "diffusion", "Diffusion", "how fast the echoes blur into a smooth wash. High = silky (vocals, pads), low = grainy and echoey (drums)."),
      modulation (p.apvts, "modulation", "Movement", "slow motion inside the tail. Makes it lush and stops metallic ringing (WANDER in RANDOM)."),
      mix (p.apvts, "mix", "Mix", "how much reverb you hear. Use 100 % on a send / return track, 15-35 % directly on a track.", true),
      bass (p.apvts, "bass", "Bass", "how long the lows ring compared with DECAY. Below 1 = tight low end (808s), above 1 = warm and big."),
      treble (p.apvts, "treble", "Treble", "how long the highs ring compared with DECAY. Lower = darker and more natural."),
      early (p.apvts, "early", "Early", "the first bounces off the walls: they tell your ear how big the room is (not used by PLATE)."),
      width (p.apvts, "width", "Width", "stereo width of the reverb. 0 = mono, 100 = natural, 150 = extra wide."),
      lowcut (p.apvts, "lowcut", "Low cut", "removes lows from the reverb only. 200-350 Hz keeps kicks and 808s clean."),
      highcut (p.apvts, "highcut", "High cut", "removes highs from the reverb only. Lower = darker, vintage, less harsh S sounds."),
      duck (p.apvts, "duck", "Duck", "the reverb steps back while you sing or rap and blooms in the gaps. 40-80 % for busy vocals."),
      output (p.apvts, "output", "Output", "final level."),
      build (p.apvts, "build", "Build", "the reverb swells in instead of starting at full level. Words stay clear, then the space blooms."),
      modrate (p.apvts, "modrate", "Speed", "speed of the movement (SPIN in RANDOM). Slow = subtle drift, fast = shimmer and chorus.")
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (haloView);
    addChildComponent (landscape);
    landscape.setRepaintsOnMouseActivity (false);

    viewHalo.setTooltip ("HALO VIEW:  your reverb as light. Drag it to shape the space.");
    viewDecay.setTooltip ("DECAY VIEW:  the measured decay of the bass, mids and treble, with the early reflections.");
    viewHalo.onClick = [this] { setView (true); };
    viewDecay.onClick = [this] { setView (false); };
    addAndMakeVisible (viewHalo);
    addAndMakeVisible (viewDecay);

    const char* modeSubs[] = { "Bright  ·  dense", "Big  ·  smooth", "Warm  ·  close", "Short  ·  real", "Huge  ·  epic" };
    const char* modeTips[] = { "PLATE:  the classic studio plate. Bright and dense, perfect on vocals and snares.",
                               "HALL:  a big concert hall. Smooth, wide and long: the all-rounder.",
                               "CHAMBER:  an echo chamber. Warm, close and natural, great on keys and vocals.",
                               "ROOM:  a real room. Short, with strong first bounces: puts drums in a space.",
                               "CATHEDRAL:  a huge stone space. Long and majestic, for pads and big moments." };
    for (int m = 0; m < halo::NumModes; ++m)
    {
        auto& b = modes[m];
        b = std::make_unique<CardButton> (halo::modeName (m), juce::String::fromUTF8 (modeSubs[m]), m);
        b->setTooltip (modeTips[m]);
        b->onClick = [this, m] { setChoice ("mode", m); };
        addAndMakeVisible (*b);
    }
    const char* vSubs[] = { "Clean  ·  dense", "Lush  ·  swirling", "Dark  ·  '76" };
    const char* vTips[] = { "MODERN:  the modern flagship sound. Ultra-dense, natural and still.",
                            "RANDOM:  the legendary 80s random hall. Lush, swimmy, never repeats.",
                            "VINTAGE:  the first digital reverb (1976). Dark, chorused, with gentle 12-bit grit." };
    for (int v = 0; v < halo::NumVoicings; ++v)
    {
        auto& b = voicings[v];
        b = std::make_unique<CardButton> (halo::voicingName (v), juce::String::fromUTF8 (vSubs[v]), -1);
        b->setTooltip (vTips[v]);
        b->onClick = [this, v] { setChoice ("voicing", v); };
        addAndMakeVisible (*b);
    }

    preSync.addItemList (HaloProcessor::preSyncNames(), 1);
    decaySync.addItemList (HaloProcessor::decaySyncNames(), 1);
    preSync.setTooltip ("PRE-DELAY SYNC:  lock the pre-delay to a note at your song's tempo. Free = use the knob.");
    decaySync.setTooltip ("DECAY SYNC:  the reverb dies away exactly over a beat, a bar or more at your song's tempo. Free = use the knob.");
    preSyncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "presync", preSync);
    decaySyncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "decaysync", decaySync);
    for (auto* cb : { &preSync, &decaySync }) { cb->getProperties().set ("fontSize", 12.0); addAndMakeVisible (*cb); }

    preset.getProperties().set ("fontSize", 15.0);
    preset.setTooltip ("PRESETS:  pick a starting point. Your own presets appear here too.");
    preset.onChange = [this] { presetChosen(); };
    int n = 0;
    halo::presets (n);
    prevPreset.setTooltip ("Previous preset.");
    nextPreset.setTooltip ("Next preset.");
    savePreset.setTooltip ("SAVE:  store this sound as your own preset.");
    prevPreset.onClick = [this, n] { proc.setCurrentProgram ((proc.getCurrentProgram() + n - 1) % n); refreshPresetBox(); };
    nextPreset.onClick = [this, n] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % n); refreshPresetBox(); };
    savePreset.onClick = [this] { savePresetDialog(); };
    for (auto* c : { (juce::Component*) &preset, (juce::Component*) &prevPreset, (juce::Component*) &nextPreset, (juce::Component*) &savePreset })
        addAndMakeVisible (c);

    freeze.setClickingTogglesState (true);
    freeze.setTooltip ("FREEZE:  holds the reverb forever. Play a chord, press FREEZE, and play over it. Press again to let go.");
    freezeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "freeze", freeze);
    addAndMakeVisible (freeze);

    for (auto* k : { &bass, &treble, &lowcut, &highcut }) k->setHue (kTone);
    for (auto* k : { &build, &diffusion, &modulation, &modrate }) k->setHue (kMotion);
    for (auto* k : { &predelay, &size, &decay, &diffusion, &modulation, &mix, &bass, &treble, &early, &width, &lowcut, &highcut, &duck, &output, &build, &modrate })
        addAndMakeVisible (k);

    setView (true);
    setResizable (true, true);
    setResizeLimits (baseW * 3 / 5, baseH * 3 / 5, baseW * 2, baseH * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / baseH);
    setSize (baseW * 9 / 10, baseH * 9 / 10);
    refreshPresetBox();
    helpText = kDefaultHelp;
    startTimerHz (30);
}

HaloEditor::~HaloEditor()
{
    stopTimer();
    freezeAtt.reset();
    preSyncAtt.reset(); decaySyncAtt.reset();
    setLookAndFeel (nullptr);
}

void HaloEditor::setChoice (const char* id, int value)
{
    if (auto* prm = proc.apvts.getParameter (id))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) value));
        prm->endChangeGesture();
    }
}

void HaloEditor::setView (bool halo)
{
    showHalo = halo;
    haloView.setVisible (halo);
    landscape.setVisible (! halo);
    viewHalo.setToggleState (halo, juce::dontSendNotification);
    viewDecay.setToggleState (! halo, juce::dontSendNotification);
}

void HaloEditor::rebuildPresetMenu()
{
    preset.clear (juce::dontSendNotification);
    int n = 0;
    const auto* table = halo::presets (n);
    preset.addSectionHeading ("Factory");
    for (int i = 0; i < n; ++i) preset.addItem (table[i].name, i + 1);
    userFiles = proc.userPresets();
    if (! userFiles.isEmpty())
    {
        preset.addSectionHeading ("Your presets");
        for (int i = 0; i < userFiles.size(); ++i) preset.addItem (userFiles[i].getFileNameWithoutExtension(), kUserBase + i);
    }
    preset.addSeparator();
    preset.addItem ("Save preset...", kSaveId);
    if (proc.userPresetActive) preset.addItem ("Delete \"" + proc.currentPresetName + "\"", kDeleteId);
    preset.addItem ("Show presets folder", kFolderId);
}

void HaloEditor::refreshPresetBox()
{
    rebuildPresetMenu();
    shownPreset = proc.getCurrentProgram();
    shownPresetName = proc.currentPresetName;
    preset.setText (shownPresetName, juce::dontSendNotification);
}

void HaloEditor::presetChosen()
{
    const int id = preset.getSelectedId();
    if (id >= 1 && id < kUserBase) proc.setCurrentProgram (id - 1);
    else if (id >= kUserBase && id < kUserBase + userFiles.size()) proc.loadUserPreset (userFiles[id - kUserBase]);
    else if (id == kSaveId) { savePresetDialog(); return; }
    else if (id == kDeleteId)
    {
        for (auto& f : userFiles)
            if (f.getFileNameWithoutExtension() == proc.currentPresetName) proc.deleteUserPreset (f);
        proc.userPresetActive = false;
        proc.currentPresetName = "Unsaved";
    }
    else if (id == kFolderId)
    {
        HaloProcessor::userPresetFolder().createDirectory();
        HaloProcessor::userPresetFolder().revealToUser();
    }
    refreshPresetBox();
}

void HaloEditor::savePresetDialog()
{
    auto* w = new juce::AlertWindow ("Save preset", "Name your preset:", juce::MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel (&lnf);
    w->addTextEditor ("name", proc.userPresetActive ? proc.currentPresetName : juce::String ("My Halo"));
    w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<HaloEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (safe == nullptr) return;
        if (result == 1) safe->proc.saveUserPreset (w->getTextEditorContents ("name"));
        safe->refreshPresetBox();
    }), true);
}

void HaloEditor::timerCallback()
{
    const auto p = proc.currentParams();
    if (! paramsKnown || ! sameParams (p, lastParams)) { analyzer.request (p); lastParams = p; paramsKnown = true; }
    halo::DecayResult r;
    if (analyzer.latest (r, seenGeneration))
    {
        landscape.setResult (r);
        std::copy (r.rt60, r.rt60 + 3, rt);
        for (int b = 0; b < 3; ++b) if (rt[b] > 0.0f) haloView.rt[b] = rt[b];
        repaint (juce::Rectangle<float> (296.0f * scale, 80.0f * scale, 412.0f * scale, 36.0f * scale).toNearestInt());
    }
    if (p.mode != shownMode)
    {
        shownMode = p.mode;
        for (int m = 0; m < halo::NumModes; ++m) modes[m]->setToggleState (m == p.mode, juce::dontSendNotification);
        early.setEnabled (p.mode != halo::Plate);
    }
    if (p.voicing != shownVoicing)
    {
        shownVoicing = p.voicing;
        for (int i = 0; i < halo::NumVoicings; ++i) voicings[i]->setToggleState (i == p.voicing, juce::dontSendNotification);
    }
    {
        const int ps = preSync.getSelectedItemIndex(), ds = decaySync.getSelectedItemIndex();
        const auto pre = ps > 0 ? HaloProcessor::preSyncNames()[ps] + " = " + juce::String (juce::roundToInt (p.predelayMs)) + " ms" : juce::String();
        const auto dec = ds > 0 ? HaloProcessor::decaySyncNames()[ds] + " = " + juce::String (p.decay, 2) + " s" : juce::String();
        if (pre != predelay.overrideText) { predelay.overrideText = pre; predelay.slider.setEnabled (ps == 0); predelay.repaint(); }
        if (dec != decay.overrideText) { decay.overrideText = dec; decay.slider.setEnabled (ds == 0); decay.repaint(); }
        haloView.decayLocked = ds > 0;
    }

    // the halo moves at the modulation speed (and stands still when frozen)
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const float dt = lastTick > 0 ? (float) juce::jlimit (0.0, 0.1, now - lastTick) : 0.0f;
    lastTick = now;
    const float live = proc.engine.status.wetLevel.load();
    if (! p.freeze) haloView.phase += dt * juce::MathConstants<float>::twoPi * p.modRate * (0.25f + 0.75f * p.modulation) * 0.5f;
    haloView.p = p;
    haloView.live = live;
    if (showHalo) haloView.repaint();
    else if (std::abs (live - landscape.live) > 0.002f || landscape.frozen != p.freeze)
    {
        landscape.live = live; landscape.frozen = p.freeze;
        landscape.repaint();
    }
    if (proc.getCurrentProgram() != shownPreset || proc.currentPresetName != shownPresetName) refreshPresetBox();

    // help line: explains whatever the mouse is over
    juce::String help = kDefaultHelp;
    if (auto* c = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse())
        if (isParentOf (c))
            for (; c != nullptr && c != this; c = c->getParentComponent())
                if (auto* tc = dynamic_cast<juce::TooltipClient*> (c))
                    if (auto t = tc->getTooltip(); t.isNotEmpty()) { help = t; break; }

    const auto dot = juce::String::fromUTF8 ("  \xc2\xb7  ");
    juce::String text = juce::String (proc.hostBpm.load(), 1) + " BPM" + dot + "LATENCY 0" + dot + "v" + JucePlugin_VersionString;
   #if JUCE_DEBUG && ! defined (__OPTIMIZE__)
    text = "SLOW UNOPTIMISED BUILD" + dot + text;
   #endif
    if (text != statusText || help != helpText)
    {
        statusText = text; helpText = help;
        repaint (getLocalBounds().removeFromBottom ((int) (32 * scale)));
    }
}

void HaloEditor::rebuildBackground()
{
    const float s = scale;
    background = juce::Image (juce::Image::ARGB, juce::jmax (1, getWidth()), juce::jmax (1, getHeight()), true, juce::SoftwareImageType());
    juce::Graphics g (background);
    g.fillAll (col::bg0);
    juce::ColourGradient glow (juce::Colour (0xff142a52), 370.0f * s, 250.0f * s, col::bg0, 980.0f * s, 250.0f * s, true);
    g.setGradientFill (glow);
    g.fillRect (getLocalBounds());

    // header: EPSILON wordmark (Brand Kit v3) + HALO
    auto header = getLocalBounds().toFloat().reduced (26.0f * s, 0).removeFromTop (64.0f * s);
    g.setColour (col::text);
    g.setFont (font (20.0f * s, true, 0.28f));
    auto word = header.removeFromLeft (132.0f * s);
    g.drawText ("EPSILON", word.withTrimmedBottom (16.0f * s), juce::Justification::bottomLeft);
    juce::Path wave;
    const float wy = word.getBottom() - 16.0f * s;
    wave.startNewSubPath (word.getX(), wy);
    for (int i = 1; i <= 48; ++i)
    {
        const float t = (float) i / 48.0f;
        wave.lineTo (word.getX() + t * 110.0f * s, wy + std::sin (t * juce::MathConstants<float>::twoPi * 2.0f) * 2.2f * s * (1.0f - t * 0.6f));
    }
    g.setColour (col::accent);
    g.strokePath (wave, juce::PathStrokeType (1.4f * s));
    auto title = header.removeFromLeft (170.0f * s).withTrimmedBottom (10.0f * s);
    juce::ColourGradient tg (juce::Colour (0xffffffff), title.getX(), 0, col::accent, title.getX() + 120.0f * s, 0, false);
    g.setGradientFill (tg);
    g.setFont (font (34.0f * s, true, 0.22f));
    g.drawText ("HALO", title, juce::Justification::bottomLeft);
    g.setColour (col::quiet);
    g.setFont (font (11.0f * s, true, 0.2f));
    g.drawText ("STUDIO REVERB", header.withTrimmedBottom (18.0f * s), juce::Justification::bottomRight);

    auto S = [s] (float x, float y, float w, float h) { return juce::Rectangle<float> (x * s, y * s, w * s, h * s); };
    auto panel = [&] (juce::Rectangle<float> r)
    {
        g.setColour (col::bg1.withAlpha (0.92f));
        g.fillRoundedRectangle (r, 14.0f * s);
        g.setColour (col::line);
        g.drawRoundedRectangle (r.reduced (0.5f), 14.0f * s, 1.0f);
    };
    auto label = [&] (juce::Rectangle<float> r, const juce::String& t, juce::Colour dotC)
    {
        g.setColour (dotC);
        g.fillEllipse (r.getX(), r.getCentreY() - 3.0f * s, 6.0f * s, 6.0f * s);
        g.setColour (col::quiet);
        g.setFont (font (10.5f * s, true, 0.2f));
        g.drawText (t, r.withTrimmedLeft (12.0f * s), juce::Justification::centredLeft);
    };
    panel (S (20, 72, 700, 378));
    panel (S (20, 458, 700, 82));
    panel (S (736, 72, 364, 468));
    panel (S (20, 548, 1080, 160));
    label (S (752, 80, 200, 16), "CHARACTER", col::accent);
    label (S (752, 154, 200, 16), "THE SPACE", col::accent);
    label (S (36, 556, 200, 16), "TONE", kTone);
    label (S (396, 556, 200, 16), "MOTION", kMotion);
    label (S (756, 556, 200, 16), "STAGE", col::accent);
    g.setColour (col::line);
    for (float x : { 380.0f, 740.0f })
        g.drawVerticalLine ((int) (x * s), 566.0f * s, 700.0f * s);
}

void HaloEditor::paint (juce::Graphics& g)
{
    if (background.getWidth() != getWidth() || background.getHeight() != getHeight()) rebuildBackground();
    g.drawImageAt (background, 0, 0);
    const float s = scale;

    // measured decay chips (from the analyzer, not the knobs)
    {
        auto area = juce::Rectangle<float> (300.0f * s, 84.0f * s, 404.0f * s, 28.0f * s);
        const char* names[] = { "BASS", "MIDS", "TREBLE" };
        g.setColour (col::faint);
        g.setFont (font (9.5f * s, true, 0.16f));
        g.drawText ("MEASURED", area.removeFromLeft (72.0f * s), juce::Justification::centredRight);
        area.removeFromLeft (8.0f * s);
        for (int b = 0; b < 3; ++b)
        {
            auto cell = area.removeFromLeft (area.getWidth() / (float) (3 - b)).reduced (2.0f * s, 0);
            g.setColour (col::bg2);
            g.fillRoundedRectangle (cell, 7.0f * s);
            g.setColour (col::band (b));
            g.setFont (font (9.0f * s, true, 0.12f));
            g.drawText (names[b], cell.withTrimmedLeft (8.0f * s), juce::Justification::centredLeft);
            g.setFont (font (12.5f * s, true));
            g.drawText (rt[b] > 0.0f ? juce::String (rt[b], rt[b] < 10 ? 2 : 1) + " s" : juce::String ("--"),
                        cell.withTrimmedRight (8.0f * s), juce::Justification::centredRight);
        }
    }

    // footer: the help line (left) and status (right)
    auto foot = getLocalBounds().toFloat().removeFromBottom (32.0f * s).reduced (26.0f * s, 0);
    auto st = foot.removeFromRight (230.0f * s);
    g.setColour (statusText.contains ("UNOPTIMISED") ? col::candy.meterHot : col::faint);
    g.setFont (font (10.0f * s, true, 0.12f));
    g.drawText (statusText, st, juce::Justification::centredRight);
    g.setColour (col::accent);
    g.fillEllipse (foot.getX(), foot.getCentreY() - 3.0f * s, 6.0f * s, 6.0f * s);
    g.setColour (helpText == kDefaultHelp ? col::faint : col::text);
    g.setFont (font (12.0f * s));
    g.drawFittedText (helpText, foot.withTrimmedLeft (14.0f * s).toNearestInt(), juce::Justification::centredLeft, 1, 0.85f);
}

void HaloEditor::resized()
{
    scale = (float) getWidth() / (float) baseW;
    const float s = scale;
    lnf.scale = s;
    auto R = [s] (float x, float y, float w, float h) { return juce::Rectangle<float> (x * s, y * s, w * s, h * s).toNearestInt(); };

    // header: presets
    prevPreset.setBounds (R (392, 20, 34, 34));
    preset.setBounds (R (432, 20, 250, 34));
    nextPreset.setBounds (R (688, 20, 34, 34));
    savePreset.setBounds (R (730, 20, 70, 34));

    // hero
    viewHalo.setBounds (R (36, 84, 78, 28));
    viewDecay.setBounds (R (118, 84, 78, 28));
    haloView.scale = landscape.scale = s;
    haloView.setBounds (R (36, 120, 668, 318));
    landscape.setBounds (R (36, 120, 668, 318));

    // spaces
    const float tw = (668.0f - 4 * 8.0f) / 5.0f;
    for (int m = 0; m < halo::NumModes; ++m)
    {
        modes[m]->scale = s;
        modes[m]->setBounds (R (36 + (tw + 8) * (float) m, 468, tw, 62));
    }

    // character + the main four
    const float vw = (332.0f - 2 * 8.0f) / 3.0f;
    for (int v = 0; v < halo::NumVoicings; ++v)
    {
        voicings[v]->scale = s;
        voicings[v]->setBounds (R (752 + (vw + 8) * (float) v, 100, vw, 48));
    }
    for (auto* k : { &predelay, &size, &decay, &diffusion, &modulation, &mix, &bass, &treble, &early, &width, &lowcut, &highcut, &duck, &output, &build, &modrate }) k->scale = s;
    decay.setBounds (R (752, 172, 166, 130));
    size.setBounds (R (918, 172, 166, 130));
    decaySync.setBounds (R (780, 304, 110, 24));
    predelay.setBounds (R (752, 340, 166, 130));
    mix.setBounds (R (918, 340, 166, 130));
    preSync.setBounds (R (780, 472, 110, 24));
    freeze.setBounds (R (944, 476, 114, 44));

    // tone | motion | stage
    auto row = [&] (float x0, std::initializer_list<KnobBox*> ks)
    {
        float x = x0;
        for (auto* k : ks) { k->setBounds (R (x, 576, 84, 124)); x += 86.0f; }
    };
    row (36, { &bass, &treble, &lowcut, &highcut });
    row (396, { &build, &diffusion, &modulation, &modrate });
    row (756, { &early, &width, &duck, &output });
    background = {};
}
