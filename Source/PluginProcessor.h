#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "HaloEngine.h"
#include "Presets.h"

class HaloProcessor final : public juce::AudioProcessor
{
public:
    HaloProcessor();
    ~HaloProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static const juce::StringArray& preSyncNames();
    static const juce::StringArray& decaySyncNames();
    static double preSyncBeats (int index);
    static double decaySyncBeats (int index, double beatsPerBar);
    std::atomic<double> hostBpm { 120.0 }, hostBeatsPerBar { 4.0 };   // last tempo the host reported
    halo::Params currentParams() const;      // message or audio thread

    juce::AudioProcessorValueTreeState apvts;
    halo::Engine engine;

    // ---- user presets (~/Documents/Epsilon Sounds/Halo Presets/*.halopreset), message thread only
    juce::String currentPresetName { "Halo Hall" };
    bool userPresetActive = false;
    static juce::File userPresetFolder();
    juce::Array<juce::File> userPresets() const;
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::File& file);
    bool deleteUserPreset (const juce::File& file);

private:
    std::atomic<float>* raw (const char* id) const { return apvts.getRawParameterValue (id); }
    int currentPreset = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HaloProcessor)
};
