// Epsilon Halo processor tests (JUCE, headless): layouts incl. mono -> stereo, zero latency,
// permanent parameter IDs, every factory preset, user presets, state round trip, three sample
// rates, editor with a real measured Decay Landscape, snapshot and redraw benchmark.
// Usage: EpsilonHaloProcessorTests [snapshot.png]
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>
#include <cstdlib>

static int failures = 0;
struct FakeHost final : juce::AudioPlayHead
{
    double bpm = 90.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setBpm (bpm); p.setIsPlaying (true); p.setPpqPosition (0.0); p.setTimeSignature (TimeSignature { 4, 4 });
        return p;
    }
};
#define CHECK(cond, ...) do { if (! (cond)) { ++failures; std::printf ("  FAIL: " __VA_ARGS__); std::printf ("\n"); } } while (0)

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    // the UI palette must be real colours on every compiler (Apple clang once left them transparent)
    for (auto c : { halo::ui::col::bg0, halo::ui::col::bg1, halo::ui::col::bg2, halo::ui::col::line, halo::ui::col::text, halo::ui::col::quiet, halo::ui::col::faint, halo::ui::col::accent })
        CHECK (c.getAlpha() == 255 && (c.getARGB() & 0xffffffu) != 0u, "UI palette colour not initialised (%08x)", (unsigned) c.getARGB());
    std::printf ("Epsilon Halo processor tests\n");
    std::unique_ptr<juce::AudioProcessor> base (createPluginFilter());
    auto* proc = dynamic_cast<HaloProcessor*> (base.get());
    CHECK (proc != nullptr, "not a HaloProcessor");
    if (proc == nullptr) return 1;

    for (auto* id : { "mode", "mix", "predelay", "decay", "size", "bass", "treble", "diffusion", "modulation", "early", "width",
                      "lowcut", "highcut", "duck", "freeze", "output", "voicing", "modrate", "build", "presync", "decaysync" })
        CHECK (proc->apvts.getParameter (id) != nullptr, "missing parameter %s", id);

    juce::AudioProcessor::BusesLayout mono, stereo, monoStereo;
    mono.inputBuses.add (juce::AudioChannelSet::mono()); mono.outputBuses.add (juce::AudioChannelSet::mono());
    stereo.inputBuses.add (juce::AudioChannelSet::stereo()); stereo.outputBuses.add (juce::AudioChannelSet::stereo());
    monoStereo.inputBuses.add (juce::AudioChannelSet::mono()); monoStereo.outputBuses.add (juce::AudioChannelSet::stereo());
    CHECK (proc->checkBusesLayoutSupported (mono) && proc->checkBusesLayoutSupported (stereo) && proc->checkBusesLayoutSupported (monoStereo),
           "layouts");
    CHECK (proc->getLatencySamples() == 0, "latency must be 0");

    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        proc->setPlayConfigDetails (2, 2, sr, 512);
        proc->prepareToPlay (sr, 512);
        for (int mode = 0; mode < halo::NumModes; ++mode)
        {
            proc->apvts.getParameter ("mode")->setValueNotifyingHost (proc->apvts.getParameter ("mode")->convertTo0to1 ((float) mode));
            proc->apvts.getParameter ("mix")->setValueNotifyingHost (0.5f);
            juce::AudioBuffer<float> b (2, 512);
            juce::MidiBuffer m;
            float peak = 0.0f; bool finite = true; double tail = 0.0;
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            const int blocks = (int) (sr * 4.0 / 512);
            for (int k = 0; k < blocks; ++k)
            {
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, k < blocks / 4 ? 0.3f * (float) std::sin (0.05 * (k * 512 + i)) : 0.0f);
                proc->processBlock (b, m);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i)
                {
                    const float v = b.getSample (c, i);
                    finite = finite && std::isfinite (v); peak = juce::jmax (peak, std::abs (v));
                    if (k > blocks / 4 + 10 && k < blocks / 4 + 30) tail += (double) v * v;
                }
            }
            const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
            if (mode == halo::Hall) std::printf ("%6.0f Hz: %.2f%% of real time\n", sr, 100.0 * ms / 4000.0);
            CHECK (finite && peak <= 1.0f, "%s at %.0f: finite %d peak %.3f", halo::modeName (mode), sr, (int) finite, peak);
            CHECK (tail > 1e-4, "%s at %.0f: no tail after the input stopped", halo::modeName (mode), sr);
        }
        proc->releaseResources();
    }

    CHECK (proc->getNumPrograms() >= 10, "presets %d", proc->getNumPrograms());
    for (int i = 0; i < proc->getNumPrograms(); ++i)
    {
        proc->setCurrentProgram (i);
        CHECK (proc->getCurrentProgram() == i && proc->getProgramName (i).isNotEmpty(), "preset %d", i);
    }
    proc->setCurrentProgram (1);
    CHECK ((int) proc->apvts.getRawParameterValue ("mode")->load() == halo::Plate, "Vocal Plate should be PLATE");

    {
        auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("halo-preset-test-" + juce::String (juce::Random().nextInt (1000000)));
       #if JUCE_WINDOWS
        _putenv_s ("EPSILON_HALO_PRESET_DIR", dir.getFullPathName().toRawUTF8());
       #else
        setenv ("EPSILON_HALO_PRESET_DIR", dir.getFullPathName().toRawUTF8(), 1);
       #endif
        proc->apvts.getParameter ("decay")->setValueNotifyingHost (proc->apvts.getParameter ("decay")->convertTo0to1 (7.5f));
        CHECK (proc->saveUserPreset ("My Space"), "save");
        proc->setCurrentProgram (0);
        const auto files = proc->userPresets();
        CHECK (files.size() == 1 && proc->loadUserPreset (files[0]), "load");
        CHECK (std::abs (proc->apvts.getRawParameterValue ("decay")->load() - 7.5f) < 0.05f, "user preset did not restore decay");
        CHECK (files.size() == 1 && proc->deleteUserPreset (files[0]), "delete");
        dir.deleteRecursively();
    }

    // tempo sync: at 90 BPM a 1/8 note is 333 ms, a dotted 1/8 is 500 ms, a bar is 2.67 s
    {
        FakeHost host;
        proc->setPlayHead (&host);
        proc->setPlayConfigDetails (2, 2, 48000.0, 256);
        proc->prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> b (2, 256); b.clear();
        juce::MidiBuffer m;
        proc->processBlock (b, m);
        auto setChoice = [&] (const char* id, int i) { auto* prm = proc->apvts.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i)); };
        setChoice ("presync", 7); setChoice ("decaysync", 3);
        auto q = proc->currentParams();
        std::printf ("sync at 90 BPM: 1/8 -> %.1f ms, 1 bar -> %.3f s\n", q.predelayMs, q.decay);
        CHECK (std::abs (q.predelayMs - 333.3f) < 0.5f, "1/8 at 90 BPM should be 333 ms (got %.1f)", q.predelayMs);
        CHECK (std::abs (q.decay - 2.6667f) < 0.01f, "1 bar at 90 BPM should be 2.667 s (got %.3f)", q.decay);
        setChoice ("presync", 8);
        CHECK (std::abs (proc->currentParams().predelayMs - 500.0f) < 0.5f, "dotted 1/8 at 90 BPM should be 500 ms");
        setChoice ("presync", 0); setChoice ("decaysync", 0);
        proc->setPlayHead (nullptr);
        proc->releaseResources();
    }

    juce::MemoryBlock state;
    proc->setCurrentProgram (0);
    proc->apvts.getParameter ("width")->setValueNotifyingHost (0.25f);
    proc->getStateInformation (state);
    proc->apvts.getParameter ("width")->setValueNotifyingHost (0.9f);
    proc->setStateInformation (state.getData(), (int) state.getSize());
    CHECK (std::abs (proc->apvts.getParameter ("width")->getValue() - 0.25f) < 0.01f, "state round trip");

    // editor: wait for the analyzer's real measurement, then snapshot
    proc->setCurrentProgram (0);
    proc->prepareToPlay (48000.0, 512);
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc->createEditor());
        auto* t = dynamic_cast<juce::Timer*> (ed.get());
        for (int i = 0; i < 60 && t != nullptr; ++i) { t->timerCallback(); juce::Thread::sleep (50); }
        const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, argc > 2 ? (float) std::atof (argv[2]) : 1.0f);
        if (argc > 1)
        {
            juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));
            f.deleteFile();
            juce::FileOutputStream os (f);
            juce::PNGImageFormat().writeImageToStream (img, os);
            std::printf ("snapshot: %s\n", f.getFullPathName().toRawUTF8());
        }
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < 30; ++i) ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const double frame = (juce::Time::getMillisecondCounterHiRes() - t0) / 30.0;
        std::printf ("full editor redraw: %.2f ms\n", frame);
        CHECK (frame < 25.0, "redraw %.1f ms", frame);
    }
    proc->releaseResources();
    std::printf (failures == 0 ? "ALL PASSED\n" : "%d FAILURE(S)\n", failures);
    return failures == 0 ? 0 : 1;
}
