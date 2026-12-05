#pragma once
// Measures the reverb's real decay for the Decay Landscape: renders the engine's own impulse
// response on a background thread (never the audio thread), splits it into bass / mid / treble
// bands, and computes Schroeder energy-decay curves and RT60 (T30) per band.
#include <juce_core/juce_core.h>
#include "DecayMeasure.h"

namespace halo
{
class DecayAnalyzer : private juce::Thread
{
public:
    DecayAnalyzer() : juce::Thread ("Halo decay analyzer") { startThread (juce::Thread::Priority::low); }
    ~DecayAnalyzer() override { cancel = true; signalThreadShouldExit(); wake.signal(); stopThread (3000); }

    void request (const Params& p)
    {
        { const juce::ScopedLock sl (lock); pending = p; hasPending = true; }
        wake.signal();
    }
    bool latest (DecayResult& out, int& seenGeneration)
    {
        const juce::ScopedLock sl (lock);
        if (result.generation == seenGeneration) return false;
        out = result; seenGeneration = result.generation;
        return true;
    }

private:
    void run() override
    {
        while (! threadShouldExit())
        {
            wake.wait (500);
            Params p;
            { const juce::ScopedLock sl (lock); if (! hasPending) continue; p = pending; hasPending = false; }
            DecayResult r = measureDecay (p, &cancel);
            const juce::ScopedLock sl (lock);
            r.generation = result.generation + 1;
            result = r;
        }
    }

    std::atomic<bool> cancel { false };
    juce::CriticalSection lock;
    juce::WaitableEvent wake;
    Params pending;
    bool hasPending = false;
    DecayResult result;
};
} // namespace halo
