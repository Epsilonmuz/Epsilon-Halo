#include "PluginEditor.h"

using namespace halo::ui;

namespace
{
constexpr int kSaveId = 1001, kDeleteId = 1002, kFolderId = 1003, kUserBase = 101;
constexpr float kCardX = 716.0f, kIn = 734.0f, kInW = 348.0f;

bool sameParams (const halo::Params& a, const halo::Params& b)
{
    return a.mode == b.mode && a.predelayMs == b.predelayMs && a.decay == b.decay && a.size == b.size && a.lowMult == b.lowMult
        && a.highMult == b.highMult && a.diffusion == b.diffusion && a.modulation == b.modulation && a.early == b.early
        && a.width == b.width && a.lowCut == b.lowCut && a.highCut == b.highCut;
}
}

// ============================================================================ KnobBox
KnobBox::KnobBox (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& title, const juce::String& tip, bool isHero)
    : name (title), hero (isHero), att (s, id, slider)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setTooltip (tip);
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
    g.setColour (col::quiet);
    g.setFont (font ((hero ? 12.0f : 10.5f) * scale, true, 0.16f));
    g.drawText (name.toUpperCase(), r.removeFromTop ((hero ? 18.0f : 15.0f) * scale), juce::Justification::centred);
    g.setColour (col::text);
    g.setFont (font ((hero ? 18.0f : 13.0f) * scale, true));
    g.setColour (overrideText.isNotEmpty() ? col::accent : col::text);
    g.drawText (overrideText.isNotEmpty() ? overrideText : slider.getTextFromValue (slider.getValue()), r, juce::Justification::centredTop);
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
    : AudioProcessorEditor (p), proc (p),
      predelay (p.apvts, "predelay", "Pre-delay", "Gap before the reverb starts. 20-60 ms keeps vocals clear of their own tail."),
      size (p.apvts, "size", "Size", "How big the space is: the spacing of the echoes and reflections."),
      decay (p.apvts, "decay", "Decay", "RT60 of the mids: how long the tail takes to fall 60 dB. The landscape shows the measured result.", true),
      diffusion (p.apvts, "diffusion", "Diffusion", "How quickly the echoes blur into a smooth wash. Lower = grainier, more 'echoey'."),
      modulation (p.apvts, "modulation", "Modulation", "Slow motion inside the tail. Keeps it lush and stops metallic ringing; lower for pure, static spaces."),
      mix (p.apvts, "mix", "Mix", "Dry / wet. Use 100% on a send (aux) track.", true),
      bass (p.apvts, "bass", "Bass", "Bass decay as a multiple of DECAY. Above 1 = warm, boomy; below 1 = tight, clean low end."),
      treble (p.apvts, "treble", "Treble", "Treble decay as a multiple of DECAY. Lower = darker, more natural air absorption."),
      early (p.apvts, "early", "Early", "Early reflections: the first bounces off the walls (not used by PLATE)."),
      width (p.apvts, "width", "Width", "Stereo width of the tail. 0 = mono, 100 = natural, 150 = extra wide."),
      lowcut (p.apvts, "lowcut", "Low cut", "Removes low end from the reverb only. 150-350 Hz keeps 808s and kicks clean."),
      highcut (p.apvts, "highcut", "High cut", "Removes top end from the reverb only. Lower = darker, vintage."),
      duck (p.apvts, "duck", "Duck", "The tail ducks while your dry signal plays and blooms in the gaps: clear vocals with big space."),
      output (p.apvts, "output", "Output", "Output level."),
      build (p.apvts, "build", "Build", "Shape / spread: the tail swells in over up to ~0.3 s instead of starting at full level. Great for vocals and pads."),
      modrate (p.apvts, "modrate", "Mod rate", "Speed of the modulation (SPIN in RANDOM voicing). Slow = subtle drift, fast = shimmer and chorus.")
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (landscape);

    for (int m = 0; m < halo::NumModes; ++m)
    {
        auto& b = modes[m];
        b.setButtonText (halo::modeName (m));
        b.setClickingTogglesState (false);
        b.setTooltip (juce::StringArray { "PLATE: the dense, bright classic studio plate (figure-8 tank).",
                                          "HALL: a big concert hall: smooth, wide, long.",
                                          "CHAMBER: an echo chamber: warm, close, natural.",
                                          "ROOM: a real room: strong early reflections, short tail.",
                                          "CATHEDRAL: a huge stone space: sparse, long, majestic." }[m]);
        b.onClick = [this, m]
        {
            if (auto* prm = proc.apvts.getParameter ("mode"))
            {
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (prm->convertTo0to1 ((float) m));
                prm->endChangeGesture();
            }
        };
        addAndMakeVisible (b);
    }

    const char* vTips[] = { "MODERN: ultra-dense, natural, true stereo, almost no modulation (the modern flagship sound).",
                            "RANDOM: random-walk spin and wander modulation, lush and swimmy (the classic 80s random hall).",
                            "VINTAGE: dark ~10 kHz bandwidth, chorused motion and early 12-bit grit (the first digital reverbs, 1976)." };
    for (int v = 0; v < halo::NumVoicings; ++v)
    {
        auto& b = voicings[v];
        b.setButtonText (halo::voicingName (v));
        b.setTooltip (vTips[v]);
        b.onClick = [this, v]
        {
            if (auto* prm = proc.apvts.getParameter ("voicing"))
            { prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->convertTo0to1 ((float) v)); prm->endChangeGesture(); }
        };
        addAndMakeVisible (b);
    }
    preSync.addItemList (HaloProcessor::preSyncNames(), 1);
    decaySync.addItemList (HaloProcessor::decaySyncNames(), 1);
    preSync.setTooltip ("Lock PRE-DELAY to a note value at your project tempo (Free = use the knob).");
    decaySync.setTooltip ("Lock DECAY so the tail dies away (-60 dB) over a beat, a bar or more at your project tempo (Free = use the knob).");
    preSyncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "presync", preSync);
    decaySyncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "decaysync", decaySync);
    addAndMakeVisible (preSync);
    addAndMakeVisible (decaySync);

    preset.getProperties().set ("fontSize", 15.0);
    preset.setTooltip ("Factory presets and your own. Save your sound with \"Save preset...\".");
    preset.onChange = [this] { presetChosen(); };
    int n = 0;
    halo::presets (n);
    prevPreset.onClick = [this, n] { proc.setCurrentProgram ((proc.getCurrentProgram() + n - 1) % n); refreshPresetBox(); };
    nextPreset.onClick = [this, n] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % n); refreshPresetBox(); };
    for (auto* c : { (juce::Component*) &preset, (juce::Component*) &prevPreset, (juce::Component*) &nextPreset }) addAndMakeVisible (c);

    freeze.setClickingTogglesState (true);
    freeze.setTooltip ("FREEZE holds the tail forever (lossless) and stops new sound going in. Play over the top of it.");
    freezeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "freeze", freeze);
    addAndMakeVisible (freeze);

    for (auto* k : { &predelay, &size, &decay, &diffusion, &modulation, &mix, &bass, &treble, &early, &width, &lowcut, &highcut, &duck, &output, &build, &modrate })
        addAndMakeVisible (k);

    setResizable (true, true);
    setResizeLimits (baseW * 3 / 5, baseH * 3 / 5, baseW * 2, baseH * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / baseH);
    setSize (baseW * 9 / 10, baseH * 9 / 10);
    refreshPresetBox();
    startTimerHz (30);
}

HaloEditor::~HaloEditor()
{
    stopTimer();
    freezeAtt.reset();
    preSyncAtt.reset(); decaySyncAtt.reset();
    setLookAndFeel (nullptr);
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
        repaint (juce::Rectangle<float> (kIn * scale, 566.0f * scale, kInW * scale, 120.0f * scale).toNearestInt());
    }
    if (p.mode != shownMode)
    {
        shownMode = p.mode;
        for (int m = 0; m < halo::NumModes; ++m) modes[m].setToggleState (m == p.mode, juce::dontSendNotification);
        early.setEnabled (p.mode != halo::Plate);
    }
    const int v = (int) proc.apvts.getRawParameterValue ("voicing")->load();
    if (v != shownVoicing)
    {
        shownVoicing = v;
        for (int i = 0; i < halo::NumVoicings; ++i) voicings[i].setToggleState (i == v, juce::dontSendNotification);
    }
    {
        const int ps = preSync.getSelectedItemIndex(), ds = decaySync.getSelectedItemIndex();
        const auto pre = ps > 0 ? HaloProcessor::preSyncNames()[ps] + " = " + juce::String (juce::roundToInt (p.predelayMs)) + " ms" : juce::String();
        const auto dec = ds > 0 ? HaloProcessor::decaySyncNames()[ds] + " = " + juce::String (p.decay, 2) + " s" : juce::String();
        if (pre != predelay.overrideText) { predelay.overrideText = pre; predelay.slider.setEnabled (ps == 0); predelay.repaint(); }
        if (dec != decay.overrideText) { decay.overrideText = dec; decay.slider.setEnabled (ds == 0); decay.repaint(); }
    }
    const float live = proc.engine.status.wetLevel.load();
    if (std::abs (live - landscape.live) > 0.002f || landscape.frozen != p.freeze)
    {
        landscape.live = live; landscape.frozen = p.freeze;
        landscape.repaint();
    }
    if (proc.getCurrentProgram() != shownPreset || proc.currentPresetName != shownPresetName) refreshPresetBox();

    const auto dot = juce::String::fromUTF8 ("  \xc2\xb7  ");
    juce::String text = juce::String (halo::modeName (p.mode)) + dot + "DECAY " + juce::String (p.decay, 2) + " s" + dot
                        + "PRE-DELAY " + juce::String (juce::roundToInt (p.predelayMs)) + " ms" + dot + "LATENCY 0"
                        + dot + juce::String (proc.hostBpm.load(), 1) + " BPM" + dot + halo::voicingName (p.voicing)
                        + (p.freeze ? dot + "FROZEN" : juce::String());
   #if JUCE_DEBUG && ! defined (__OPTIMIZE__)
    text << dot << "SLOW UNOPTIMISED BUILD";
   #endif
    if (text != footerText) { footerText = text; repaint (getLocalBounds().removeFromBottom ((int) (38 * scale))); }
}

void HaloEditor::rebuildBackground()
{
    const float s = scale;
    background = juce::Image (juce::Image::RGB, juce::jmax (1, getWidth()), juce::jmax (1, getHeight()), false, juce::SoftwareImageType());
    juce::Graphics g (background);
    g.fillAll (col::bg0);
    juce::ColourGradient glow (juce::Colour (0xff12264a), 360.0f * s, 260.0f * s, col::bg0, 900.0f * s, 260.0f * s, true);
    g.setGradientFill (glow);
    g.fillRect (getLocalBounds());

    // header: EPSILON wordmark (Brand Kit v3) + HALO
    auto header = getLocalBounds().toFloat().reduced (26.0f * s, 0).removeFromTop (70.0f * s);
    g.setColour (col::text);
    g.setFont (font (20.0f * s, true, 0.28f));
    auto word = header.removeFromLeft (132.0f * s);
    g.drawText ("EPSILON", word.withTrimmedBottom (18.0f * s), juce::Justification::bottomLeft);
    juce::Path wave;
    const float wy = word.getBottom() - 18.0f * s;
    wave.startNewSubPath (word.getX(), wy);
    for (int i = 1; i <= 48; ++i)
    {
        const float t = (float) i / 48.0f;
        wave.lineTo (word.getX() + t * 110.0f * s, wy + std::sin (t * juce::MathConstants<float>::twoPi * 2.0f) * 2.2f * s * (1.0f - t * 0.6f));
    }
    g.setColour (col::accent);
    g.strokePath (wave, juce::PathStrokeType (1.4f * s));
    auto title = header.removeFromLeft (170.0f * s).withTrimmedBottom (12.0f * s);
    juce::ColourGradient tg (juce::Colour (0xffffffff), title.getX(), 0, col::accent, title.getX() + 120.0f * s, 0, false);
    g.setGradientFill (tg);
    g.setFont (font (34.0f * s, true, 0.22f));
    g.drawText ("HALO", title, juce::Justification::bottomLeft);
    g.setColour (col::faint);
    g.setFont (font (10.0f * s, true, 0.18f));
    g.drawText (juce::String::fromUTF8 ("PLATE  \xc2\xb7  HALL  \xc2\xb7  CHAMBER  \xc2\xb7  ROOM  \xc2\xb7  CATHEDRAL"), header.withTrimmedBottom (34.0f * s),
                juce::Justification::bottomRight);
    g.setColour (col::quiet);
    g.setFont (font (11.0f * s, true, 0.18f));
    g.drawText ("STUDIO REVERB", header.withTrimmedBottom (18.0f * s), juce::Justification::bottomRight);

    // panels
    auto panel = [&] (juce::Rectangle<float> r)
    {
        r = juce::Rectangle<float> (r.getX() * s, r.getY() * s, r.getWidth() * s, r.getHeight() * s);
        g.setColour (col::bg1.withAlpha (0.92f));
        g.fillRoundedRectangle (r, 14.0f * s);
        g.setColour (col::line);
        g.drawRoundedRectangle (r.reduced (0.5f), 14.0f * s, 1.0f);
    };
    panel ({ 20, 80, 680, 404 });
    panel ({ 20, 494, 680, 198 });
    panel ({ kCardX, 80, 384, 612 });
    g.setColour (col::quiet);
    g.setFont (font (10.5f * s, true, 0.18f));
    g.drawText ("PRESET", juce::Rectangle<float> (kIn * s, 92.0f * s, 200.0f * s, 14.0f * s), juce::Justification::left);
    g.drawText ("MEASURED DECAY (RT60)", juce::Rectangle<float> (kIn * s, 566.0f * s, kInW * s, 14.0f * s), juce::Justification::left);
    g.drawText ("PRE", juce::Rectangle<float> (336.0f * s, 504.0f * s, 58.0f * s, 30.0f * s), juce::Justification::centredRight);
    g.drawText ("DECAY", juce::Rectangle<float> (514.0f * s, 504.0f * s, 56.0f * s, 30.0f * s), juce::Justification::centredRight);
    g.setColour (col::line);
    for (float y : { 318.0f, 438.0f, 556.0f })
        g.drawHorizontalLine ((int) (y * s), kIn * s, (kIn + kInW) * s);
}

void HaloEditor::paint (juce::Graphics& g)
{
    if (background.getWidth() != getWidth() || background.getHeight() != getHeight()) rebuildBackground();
    g.drawImageAt (background, 0, 0);
    const float s = scale;

    // measured RT60 per band (from the analyzer, not the knob)
    const char* names[] = { "BASS", "MIDS", "TREBLE" };
    for (int b = 0; b < 3; ++b)
    {
        auto cell = juce::Rectangle<float> ((kIn + (float) b * kInW / 3.0f) * s, 590.0f * s, kInW / 3.0f * s, 90.0f * s);
        g.setColour (col::band (b));
        g.setFont (font (10.0f * s, true, 0.16f));
        g.drawText (names[b], cell.removeFromTop (16.0f * s), juce::Justification::centred);
        g.setFont (font (26.0f * s, true));
        g.drawText (rt[b] > 0.0f ? juce::String (rt[b], rt[b] < 10 ? 2 : 1) : juce::String ("--"), cell.removeFromTop (34.0f * s), juce::Justification::centred);
        g.setColour (col::faint);
        g.setFont (font (10.0f * s, true, 0.12f));
        g.drawText ("SECONDS", cell.removeFromTop (14.0f * s), juce::Justification::centred);
    }

    auto foot = getLocalBounds().toFloat().removeFromBottom (38.0f * s).reduced (26.0f * s, 0);
    g.setColour (footerText.contains ("UNOPTIMISED") ? col::candy.meterHot : col::faint);
    g.setFont (font (10.0f * s, true, 0.12f));
    g.drawText (footerText, foot, juce::Justification::centredLeft);
    g.drawText (juce::String::fromUTF8 ("EPSILON SOUNDS  \xc2\xb7  v") + JucePlugin_VersionString, foot, juce::Justification::centredRight);
}

void HaloEditor::resized()
{
    scale = (float) getWidth() / (float) baseW;
    const float s = scale;
    lnf.scale = s;
    auto R = [s] (float x, float y, float w, float h) { return juce::Rectangle<float> (x * s, y * s, w * s, h * s).toNearestInt(); };

    const float mw = 648.0f / halo::NumModes;
    for (int m = 0; m < halo::NumModes; ++m) modes[m].setBounds (R (36 + mw * (float) m + 3, 92, mw - 6, 36));
    landscape.scale = s;
    landscape.setBounds (R (36, 138, 648, 332));

    for (auto* k : { &predelay, &size, &decay, &diffusion, &modulation, &mix, &bass, &treble, &early, &width, &lowcut, &highcut, &duck, &output, &build, &modrate }) k->scale = s;
    // row 1: VOICING | PRE sync | DECAY sync
    for (int v = 0; v < halo::NumVoicings; ++v) voicings[v].setBounds (R (36 + 100.0f * (float) v, 504, 96, 30));
    preSync.setBounds (R (396, 504, 112, 30));
    decaySync.setBounds (R (572, 504, 112, 30));
    // row 2: the space knobs
    predelay.setBounds (R (36, 546, 88, 140));
    size.setBounds (R (124, 546, 88, 140));
    decay.setBounds (R (212, 538, 130, 150));
    build.setBounds (R (342, 546, 88, 140));
    diffusion.setBounds (R (430, 546, 88, 140));
    modulation.setBounds (R (518, 546, 83, 140));
    modrate.setBounds (R (601, 546, 83, 140));

    prevPreset.setBounds (R (kIn, 110, 40, 38));
    preset.setBounds (R (kIn + 48, 110, kInW - 96, 38));
    nextPreset.setBounds (R (kIn + kInW - 40, 110, 40, 38));
    mix.setBounds (R (kIn, 156, 176, 156));
    freeze.setBounds (R (kIn + 196, 190, 150, 64));

    const float q = kInW / 4.0f;
    bass.setBounds (R (kIn, 326, q, 106));
    treble.setBounds (R (kIn + q, 326, q, 106));
    early.setBounds (R (kIn + 2 * q, 326, q, 106));
    width.setBounds (R (kIn + 3 * q, 326, q, 106));
    lowcut.setBounds (R (kIn, 446, q, 106));
    highcut.setBounds (R (kIn + q, 446, q, 106));
    duck.setBounds (R (kIn + 2 * q, 446, q, 106));
    output.setBounds (R (kIn + 3 * q, 446, q, 106));
    background = {};
}
