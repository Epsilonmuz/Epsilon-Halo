#pragma once
#include "PluginProcessor.h"
#include "HaloLookAndFeel.h"
#include "DecayAnalyzer.h"

namespace halo::ui
{
class KnobBox final : public juce::Component
{
public:
    KnobBox (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& title, const juce::String& tip, bool hero = false);
    void paint (juce::Graphics&) override;
    void resized() override;
    float scale = 1.0f;
    juce::Slider slider;
    juce::String overrideText;     // e.g. "1/8 = 167 ms" when tempo-synced
private:
    juce::String name;
    bool hero;
    juce::AudioProcessorValueTreeState::SliderAttachment att;
};

// The hero: the reverb's own measured energy decay in three bands, early reflections as spikes,
// RT60 marks, and a glow that follows the live tail. Grid is cached; curves redraw on new data.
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

    HaloProcessor& proc;
    halo::ui::HaloLookAndFeel lnf;
    halo::DecayAnalyzer analyzer;
    halo::ui::DecayLandscape landscape;
    juce::TextButton modes[halo::NumModes], voicings[halo::NumVoicings];
    juce::ComboBox preSync, decaySync;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> preSyncAtt, decaySyncAtt;
    int shownVoicing = -1;
    juce::ComboBox preset;
    juce::TextButton prevPreset { "<" }, nextPreset { ">" }, freeze { "FREEZE" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAtt;
    halo::ui::KnobBox predelay, size, decay, diffusion, modulation, mix, bass, treble, early, width, lowcut, highcut, duck, output, build, modrate;
    juce::TooltipWindow tips { this, 600 };
    juce::Image background;
    juce::Array<juce::File> userFiles;
    juce::String shownPresetName, footerText;
    halo::Params lastParams;
    bool paramsKnown = false;
    int seenGeneration = 0, shownPreset = -1, shownMode = -1;
    float scale = 1.0f, rt[3] {};

    static constexpr int baseW = 1120, baseH = 740;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HaloEditor)
};
