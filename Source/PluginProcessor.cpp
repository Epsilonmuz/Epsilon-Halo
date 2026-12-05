#include "PluginProcessor.h"
#include "PluginEditor.h"

// ---- tempo sync tables (beats = quarter notes)
const juce::StringArray& HaloProcessor::preSyncNames()
{
    static const juce::StringArray n { "Free", "1/64", "1/32", "1/16 T", "1/16", "1/16 D", "1/8 T", "1/8", "1/8 D", "1/4 T", "1/4", "1/4 D", "1/2" };
    return n;
}
const juce::StringArray& HaloProcessor::decaySyncNames()
{
    static const juce::StringArray n { "Free", "1/4", "1/2", "1 bar", "2 bars", "4 bars", "8 bars" };
    return n;
}
double HaloProcessor::preSyncBeats (int i)
{
    static const double b[] = { 0, 1.0 / 16, 1.0 / 8, 1.0 / 6, 1.0 / 4, 3.0 / 8, 1.0 / 3, 1.0 / 2, 3.0 / 4, 2.0 / 3, 1.0, 1.5, 2.0 };
    return (i >= 0 && i < 13) ? b[i] : 0.0;
}
double HaloProcessor::decaySyncBeats (int i, double beatsPerBar)
{
    static const double bars[] = { 0, -1, -2, 1, 2, 4, 8 };
    if (i <= 0 || i > 6) return 0.0;
    return bars[i] < 0 ? -bars[i] : bars[i] * beatsPerBar;     // -1/-2 = 1 or 2 beats
}

juce::AudioProcessorValueTreeState::ParameterLayout HaloProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; });
    auto ms = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " ms"; });
    auto sec = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < 10.0f ? String (v, 2) + " s" : String (v, 1) + " s"; });
    auto mult = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 2) + String::fromUTF8 (" \xc3\x97"); });
    auto hz = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 1) + " kHz" : String (roundToInt (v)) + " Hz"; });
    auto skew = [] (float lo, float hi, float centre, float step = 0.0f) { NormalisableRange<float> r (lo, hi, step); r.setSkewForCentre (centre); return r; };

    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Mode", StringArray { "Plate", "Hall", "Chamber", "Room", "Cathedral" }, 1));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix", NormalisableRange<float> (0.0f, 100.0f, 0.5f), 30.0f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "predelay", 1 }, "Pre-delay", skew (0.0f, 500.0f, 60.0f, 0.5f), 24.0f, ms));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "decay", 1 }, "Decay", skew (0.2f, 30.0f, 2.5f, 0.01f), 2.6f, sec));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "size", 1 }, "Size", NormalisableRange<float> (0.0f, 100.0f, 0.5f), 70.0f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "bass", 1 }, "Bass decay", skew (0.25f, 2.5f, 1.0f, 0.01f), 1.25f, mult));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "treble", 1 }, "Treble decay", skew (0.1f, 1.2f, 0.5f, 0.01f), 0.5f, mult));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "diffusion", 1 }, "Diffusion", NormalisableRange<float> (0.0f, 100.0f, 0.5f), 80.0f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "modulation", 1 }, "Modulation", NormalisableRange<float> (0.0f, 100.0f, 0.5f), 35.0f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "early", 1 }, "Early", NormalisableRange<float> (0.0f, 100.0f, 0.5f), 50.0f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "width", 1 }, "Width", NormalisableRange<float> (0.0f, 150.0f, 0.5f), 100.0f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "lowcut", 1 }, "Low cut", skew (20.0f, 1000.0f, 150.0f, 1.0f), 90.0f, hz));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "highcut", 1 }, "High cut", skew (1000.0f, 20000.0f, 6000.0f, 10.0f), 11000.0f, hz));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "duck", 1 }, "Duck", NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f, pct));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "freeze", 1 }, "Freeze", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "voicing", 1 }, "Voicing", StringArray { "Modern", "Random", "Vintage" }, 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "modrate", 1 }, "Mod rate", skew (0.05f, 5.0f, 0.8f, 0.01f), 0.8f,
                                                  AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 2) + " Hz"; })));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "build", 1 }, "Build", NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f, pct));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "presync", 1 }, "Pre-delay sync", preSyncNames(), 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "decaysync", 1 }, "Decay sync", decaySyncNames(), 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output", NormalisableRange<float> (-18.0f, 6.0f, 0.1f), 0.0f,
                                                  AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })));
    return l;
}

HaloProcessor::HaloProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "EpsilonHalo", createLayout())
{
}

bool HaloProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    const auto in = layouts.getMainInputChannelSet();
    return in == out || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo());
}

void HaloProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (0);
}

halo::Params HaloProcessor::currentParams() const
{
    halo::Params p;
    p.mode = (int) raw ("mode")->load();
    p.mix = raw ("mix")->load() * 0.01f;
    p.predelayMs = raw ("predelay")->load();
    p.decay = raw ("decay")->load();
    p.size = raw ("size")->load() * 0.01f;
    p.lowMult = raw ("bass")->load();
    p.highMult = raw ("treble")->load();
    p.diffusion = raw ("diffusion")->load() * 0.01f;
    p.modulation = raw ("modulation")->load() * 0.01f;
    p.early = raw ("early")->load() * 0.01f;
    p.width = raw ("width")->load() * 0.01f;
    p.lowCut = raw ("lowcut")->load();
    p.highCut = raw ("highcut")->load();
    p.duck = raw ("duck")->load() * 0.01f;
    p.freeze = raw ("freeze")->load() > 0.5f;
    p.outGain = juce::Decibels::decibelsToGain (raw ("output")->load());
    p.voicing = (int) raw ("voicing")->load();
    p.modRate = raw ("modrate")->load();
    p.build = raw ("build")->load() * 0.01f;
    // tempo sync: the host tempo turns note values into milliseconds / seconds
    const double bpm = hostBpm.load(), beatSec = 60.0 / bpm;
    if (const int ps = (int) raw ("presync")->load(); ps > 0) p.predelayMs = (float) (preSyncBeats (ps) * beatSec * 1000.0);
    if (const int ds = (int) raw ("decaysync")->load(); ds > 0) p.decay = (float) (decaySyncBeats (ds, hostBeatsPerBar.load()) * beatSec);
    return p;
}

void HaloProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int ins = getTotalNumInputChannels(), outs = getTotalNumOutputChannels();
    if (ins == 1 && outs == 2) buffer.copyFrom (1, 0, buffer, 0, 0, n);         // mono in, stereo tail
    for (int c = juce::jmax (ins, outs == 2 && ins == 1 ? 2 : ins); c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    if (n == 0 || buffer.getNumChannels() == 0) return;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm(); b && *b > 20.0) hostBpm.store (*b);
            if (auto sig = pos->getTimeSignature()) hostBeatsPerBar.store (juce::jmax (1.0, sig->numerator * 4.0 / juce::jmax (1, sig->denominator)));
        }
    engine.process (buffer.getWritePointer (0), buffer.getNumChannels() > 1 && outs > 1 ? buffer.getWritePointer (1) : nullptr, n, currentParams());
}

// ------------------------------------------------------------------ presets
int HaloProcessor::getNumPrograms() { int n = 0; halo::presets (n); return n; }

const juce::String HaloProcessor::getProgramName (int index)
{
    int n = 0;
    const auto* t = halo::presets (n);
    return juce::isPositiveAndBelow (index, n) ? juce::String (t[index].name) : juce::String();
}

void HaloProcessor::setCurrentProgram (int index)
{
    int n = 0;
    const auto* t = halo::presets (n);
    if (! juce::isPositiveAndBelow (index, n)) return;
    currentPreset = index;
    const auto& pr = t[index];
    auto set = [this] (const char* id, float v) { if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); };
    set ("mode", (float) pr.mode); set ("mix", pr.mix * 100.0f); set ("predelay", pr.predelayMs); set ("decay", pr.decay);
    set ("size", pr.size * 100.0f); set ("bass", pr.lowMult); set ("treble", pr.highMult); set ("diffusion", pr.diffusion * 100.0f);
    set ("modulation", pr.modulation * 100.0f); set ("early", pr.early * 100.0f); set ("width", pr.width * 100.0f);
    set ("lowcut", pr.lowCut); set ("highcut", pr.highCut); set ("duck", pr.duck * 100.0f); set ("freeze", 0.0f);
    set ("voicing", (float) pr.voicing); set ("modrate", pr.modRate); set ("build", pr.build * 100.0f);
    set ("presync", (float) pr.preSync); set ("decaysync", 0.0f);
    currentPresetName = pr.name;
    userPresetActive = false;
}

juce::File HaloProcessor::userPresetFolder()
{
    const auto env = juce::SystemStats::getEnvironmentVariable ("EPSILON_HALO_PRESET_DIR", {});
    if (env.isNotEmpty()) return juce::File (env);
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Epsilon Sounds").getChildFile ("Halo Presets");
}

juce::Array<juce::File> HaloProcessor::userPresets() const
{
    auto files = userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.halopreset");
    files.sort();
    return files;
}

bool HaloProcessor::saveUserPreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim()).substring (0, 60);
    if (clean.isEmpty()) return false;
    auto folder = userPresetFolder();
    if (! folder.createDirectory()) return false;
    auto state = apvts.copyState();
    state.setProperty ("presetName", clean, nullptr);
    auto xml = state.createXml();
    if (xml == nullptr || ! xml->writeTo (folder.getChildFile (clean + ".halopreset"))) return false;
    currentPresetName = clean;
    userPresetActive = true;
    return true;
}

bool HaloProcessor::loadUserPreset (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return false;
    auto tree = juce::ValueTree::fromXml (*xml);
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            const auto child = tree.getChildWithProperty ("id", rp->paramID);
            if (child.isValid())
                rp->setValueNotifyingHost (rp->convertTo0to1 ((float) (double) child.getProperty ("value")));
        }
    currentPresetName = tree.getProperty ("presetName", file.getFileNameWithoutExtension()).toString();
    userPresetActive = true;
    return true;
}

bool HaloProcessor::deleteUserPreset (const juce::File& file)
{
    return file.hasFileExtension (".halopreset") && file.isAChildOf (userPresetFolder()) && file.deleteFile();
}

// ------------------------------------------------------------------ state
void HaloProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    state.setProperty ("presetName", currentPresetName, nullptr);
    state.setProperty ("userPreset", userPresetActive, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void HaloProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            currentPreset = (int) apvts.state.getProperty ("preset", 0);
            currentPresetName = apvts.state.getProperty ("presetName", getProgramName (currentPreset)).toString();
            userPresetActive = (bool) apvts.state.getProperty ("userPreset", false);
        }
}

juce::AudioProcessorEditor* HaloProcessor::createEditor() { return new HaloEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HaloProcessor(); }
