#pragma once
#include "PluginProcessor.h"
#include "HaloLookAndFeel.h"
#include "DecayAnalyzer.h"

namespace halo::ui
{
// A knob with its name above the value. Double-click resets to the default. "hue" tints the arc by group.
class KnobBox final : public juce::Component
{
public:
    KnobBox (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& title, const juce::String& tip, bool hero = false);
    void paint (juce::Graphics&) override;
    void resized() override;
    void setHue (juce::Colour c) { hue = c; slider.getProperties().set ("hue", (juce::int64) c.getARGB()); repaint(); }
    float scale = 1.0f;
    juce::Slider slider;
    juce::String overrideText;     // e.g. "1/8 = 167 ms" when tempo-synced
private:
    juce::String name;
    bool hero;
    juce::Colour hue { col::accent };
    juce::AudioProcessorValueTreeState::SliderAttachment att;
};

// The measured energy decay in three bands (the "DECAY" view of the hero).
class DecayLandscape final : public juce::Component
{
public:
    void setResult (const DecayResult& r) { result = r; has = true; repaint(); }
    void paint (juce::Graphics&) override;
    void resized() override { grid = {}; }
    float scale = 1.0f, live = 0.0f;
    bool frozen = false;
private:
    void drawGrid();
    DecayResult result;
    bool has = false;
    juce::Image grid;
    float gridSeconds = -1.0f;
};

// The hero: the Halo itself. A tilted ring of light that IS the reverb: its size follows SIZE, each ring
// fades at the measured bass / mid / treble decay, it shimmers with MODULATION and glows with the live tail.
// Drag it: left / right = SIZE, up / down = DECAY.
class HaloView final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit HaloView (juce::AudioProcessorValueTreeState& s);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    halo::Params p;
    float rt[3] { 2.4f, 2.0f, 1.0f };
    float live = 0.0f, phase = 0.0f, scale = 1.0f;
    bool decayLocked = false;
private:
    juce::AudioProcessorValueTreeState& apvts;
    juce::RangedAudioParameter* sizeP;
    juce::RangedAudioParameter* decayP;
    float startSize = 0, startDecay = 0;
    bool dragging = false;
};

// A big, friendly selector card: an icon (or none), a name and a two-word description.
class CardButton final : public juce::Button
{
public:
    CardButton (const juce::String& name, const juce::String& sub, int icon) : juce::Button (name), subtitle (sub), iconId (icon) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    float scale = 1.0f;
private:
    juce::String subtitle;
    int iconId;   // -1 = no icon, 0..4 = PLATE .. CATHEDRAL
};
} // namespace halo::ui

class HaloEditor final : public juce::AudioProcessorEditor, public juce::Timer
{
public:
    explicit HaloEditor (HaloProcessor&);
    ~HaloEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    void rebuildBackground();
    void refreshPresetBox();
    void rebuildPresetMenu();
    void presetChosen();
    void savePresetDialog();
    void setView (bool haloView);
    void setChoice (const char* id, int value);

    HaloProcessor& proc;
    halo::ui::HaloLookAndFeel lnf;
    halo::DecayAnalyzer analyzer;
    halo::ui::HaloView haloView;
    halo::ui::DecayLandscape landscape;
    juce::TextButton viewHalo { "HALO" }, viewDecay { "DECAY" };
    std::unique_ptr<halo::ui::CardButton> modes[halo::NumModes], voicings[halo::NumVoicings];
    juce::ComboBox preSync, decaySync;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> preSyncAtt, decaySyncAtt;
    int shownVoicing = -1;
    juce::ComboBox preset;
    juce::TextButton prevPreset { "<" }, nextPreset { ">" }, savePreset { "SAVE" }, freeze { "FREEZE" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAtt;
    halo::ui::KnobBox predelay, size, decay, diffusion, modulation, mix, bass, treble, early, width, lowcut, highcut, duck, output, build, modrate;
    juce::Image background;
    juce::Array<juce::File> userFiles;
    juce::String shownPresetName, statusText, helpText;
    halo::Params lastParams;
    bool paramsKnown = false, showHalo = true;
    int seenGeneration = 0, shownPreset = -1, shownMode = -1;
    double lastTick = 0;
    float scale = 1.0f, rt[3] {};

    static constexpr int baseW = 1120, baseH = 740;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HaloEditor)
};
