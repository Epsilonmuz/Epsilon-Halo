#pragma once
// Epsilon Halo - reverb engine. Header-only C++17, no JUCE, no allocation after prepare().
// The same file runs in the plugin, the tests and the WebAssembly browser lab.
//
// Signal flow:  in -> pre-delay -> early reflections ----------------------------+
//                               \-> (+ ER feed) -> PLATE tank | 16-line FDN -> late
//               wet = ER * early + late  -> width (M/S) -> low cut / high cut -> duck -> mix
#include <atomic>
#include "dsp/ReverbParts.h"

namespace halo
{
enum Mode : int { Plate = 0, Hall, Chamber, Room, Cathedral, NumModes };
// Voicings: the character of three generations of high-end hardware.
//   MODERN  - extra-dense true stereo, barely-there modulation, full bandwidth (the modern flagship sound)
//   RANDOM  - random-walk "spin and wander" modulation and a lush, swimmy tail (the classic 80s random hall)
//   VINTAGE - dark ~10 kHz bandwidth, chorused modulation and a touch of early 12-bit converter grit (1976)
enum Voicing : int { Modern = 0, Random, Vintage, NumVoicings };
inline const char* voicingName (int v)
{
    static const char* n[] = { "MODERN", "RANDOM", "VINTAGE" };
    return (v >= 0 && v < NumVoicings) ? n[v] : "";
}

inline const char* modeName (int m)
{
    static const char* n[] = { "PLATE", "HALL", "CHAMBER", "ROOM", "CATHEDRAL" };
    return (m >= 0 && m < NumModes) ? n[m] : "";
}

struct Params
{
    int mode = Hall;
    float mix = 0.3f;           // 0..1
    float predelayMs = 20.0f;   // 0..500
    float decay = 2.2f;         // RT60 of the mids, seconds (0.2 .. 30)
    float size = 0.6f;          // 0..1
    float lowMult = 1.2f;       // bass RT60 = decay x lowMult   (0.25 .. 2.5)
    float highMult = 0.55f;     // treble RT60 = decay x highMult (0.1 .. 1.2)
    float diffusion = 0.75f;    // 0..1
    float modulation = 0.35f;   // 0..1
    float early = 0.5f;         // 0..1 early reflections level
    float width = 1.0f;         // 0..1.5
    float lowCut = 80.0f;       // Hz
    float highCut = 12000.0f;   // Hz
    float duck = 0.0f;          // 0..1
    bool freeze = false;
    float outGain = 1.0f;
    int voicing = Modern;
    float modRate = 0.8f;       // Hz (spin)
    float build = 0.0f;         // 0..1 shape / spread: the tail swells in instead of starting at full level
};

struct Status
{
    std::atomic<float> wetLevel { 0.0f };     // dB-ish meter of the tail (0..1)
    std::atomic<float> inLevel { 0.0f };
    std::atomic<int> mode { Hall };
    std::atomic<bool> frozen { false };
};

class Engine
{
public:
    void prepare (double sampleRate, int /*maxBlock*/)
    {
        sr = (float) (sampleRate > 0 ? sampleRate : 48000.0);
        preL.prepare ((int) (0.86f * sr)); preR.prepare ((int) (0.86f * sr));   // 500 ms pre-delay + 280 ms build spread
        er.prepare (sr);
        plate.prepare (sr);
        fdn.prepare (sr);
        duckEnv.prepare (sr, 5.0f, 250.0f);
        meter.prepare (sr, 1.0f, 300.0f);
        inMeter.prepare (sr, 1.0f, 300.0f);
        configured = -1; lastVoicing = -1;
        reset();
    }

    void reset()
    {
        preL.clear(); preR.clear(); er.clear(); plate.clear(); fdn.clear();
        for (auto& f : eq) f.reset();
        duckEnv.env = meter.env = inMeter.env = 0.0f;
        fade = 1.0f; pendingMode = -1;
        preSm = -1.0f;
    }

    void process (float* L, float* R, int n, const Params& p)
    {
        // mode change: fade the tail out, switch, fade in (no clicks, no stale tail in the new space)
        if (configured < 0) configure (p.mode, p.size);
        else if (p.mode != configured && pendingMode < 0) pendingMode = p.mode;

        const float size = 0.45f + 1.1f * dsp::clampf (p.size, 0.0f, 1.0f);
        const float rtMid = dsp::clampf (p.decay, 0.1f, 60.0f);
        const float rtLow = rtMid * dsp::clampf (p.lowMult, 0.1f, 3.0f), rtHigh = rtMid * dsp::clampf (p.highMult, 0.05f, 1.5f);
        if (configured == Plate) plate.setDecay (rtLow, rtMid, rtHigh, 0.55f + 0.9f * dsp::clampf (p.size, 0.0f, 1.0f), p.freeze);
        else fdn.setDecay (rtLow * 1.07f, rtMid * 1.07f, rtHigh * 1.07f, size, 250.0f, 3500.0f, p.freeze);   // +7 %: interpolation + ER losses, calibrated by measurement
        if (std::abs (size - erSize) > 0.01f && configured >= 0) { erSize = size; configureEr (configured, size); }

        const int voicing = std::clamp (p.voicing, 0, NumVoicings - 1);
        const float modDepth = voicing == Modern ? p.modulation * 0.45f : (voicing == Vintage ? std::min (1.0f, p.modulation * 1.5f + 0.15f) : p.modulation);
        fdn.setCharacter (voicing == Random, dsp::clampf (p.modRate, 0.05f, 6.0f) * (voicing == Vintage ? 1.2f : 1.0f), voicing == Modern);
        if (voicing != lastVoicing)
        {
            lastVoicing = voicing;
            for (auto& f : vint) f.set (voicing == Vintage ? 9500.0f : 20000.0f, sr);
        }
        // BUILD: four taps of the pre-delay line feed the tail with rising gains, so it swells in
        const float spreadS = (0.04f + 0.24f * p.build) * sr;
        float bg[4];
        for (int k = 0; k < 4; ++k) bg[k] = k == 0 ? 1.0f - 0.85f * p.build : p.build * (0.35f + 0.25f * (float) k);
        { float sum = 0.0f; for (float v : bg) sum += v * v; const float nrm = 1.0f / std::sqrt (std::max (1e-6f, sum)); for (float& v : bg) v *= nrm; }

        const float preTarget = dsp::clampf (p.predelayMs, 0.0f, 500.0f) * 0.001f * sr + 2.0f;
        if (preSm < 0.0f) preSm = preTarget;
        const float erLevel = configured == Plate ? 0.0f : p.early;
        const float wetGain = configured == Plate ? 0.9f : 1.0f;
        const float mix = dsp::clampf (p.mix, 0.0f, 1.0f);
        const float dryG = mix <= 0.5f ? 1.0f : 2.0f * (1.0f - mix), wetG = mix >= 0.5f ? 1.0f : 2.0f * mix;   // equal-loudness-ish crossfade
        const float inGain = p.freeze ? 0.0f : 1.0f;

        for (int i = 0; i < n; ++i)
        {
            const float dl = L[i], dr = R ? R[i] : L[i];
            if (pendingMode >= 0)
            {
                fade -= 1.0f / (0.03f * sr);
                if (fade <= 0.0f) { configure (pendingMode, p.size); pendingMode = -1; fade = 0.0f; }
            }
            else if (fade < 1.0f) fade = std::min (1.0f, fade + 1.0f / (0.03f * sr));

            preSm += 0.001f * (preTarget - preSm);
            preL.write (dl * inGain); preR.write (dr * inGain);
            const float pl = preL.readFrac (preSm), pr = preR.readFrac (preSm);
            float bl = pl, br = pr;
            if (p.build > 0.001f)
            {
                bl = bg[0] * pl; br = bg[0] * pr;
                for (int k = 1; k < 4; ++k)
                {
                    const float d = preSm + spreadS * (float) k / 3.0f;
                    bl += bg[k] * preL.readFrac (d); br += bg[k] * preR.readFrac (d);
                }
            }

            float el = 0.0f, eR = 0.0f;
            er.process (pl, pr, el, eR);
            float ll = 0.0f, lr = 0.0f;
            if (configured == Plate)
                plate.process (0.5f * (bl + br), p.diffusion, modDepth, ll, lr, p.freeze);
            else
                fdn.process (bl + 0.3f * el, br + 0.3f * eR, p.diffusion, modDepth, ll, lr, p.freeze);

            float wl = (erLevel * el + ll) * wetGain * fade, wr = (erLevel * eR + lr) * wetGain * fade;
            if (voicing == Vintage)
            {
                // dark early-digital bandwidth, then a 12-bit word with TPDF dither, then gentle converter drive
                wl = vint[0].tick (wl); wr = vint[1].tick (wr);
                constexpr float q = 1.0f / 2048.0f;
                // (only while there is signal: silence stays silent, no constant hiss)
                if (std::fabs (wl) > 4.0f * q) wl = std::round ((wl + q * 0.5f * (grit.uni() - grit.uni())) / q) * q;
                if (std::fabs (wr) > 4.0f * q) wr = std::round ((wr + q * 0.5f * (grit.uni() - grit.uni())) / q) * q;
                wl = dsp::softSat (wl * 1.1f) / 1.1f; wr = dsp::softSat (wr * 1.1f) / 1.1f;
            }
            // width (M/S)
            const float mid = 0.5f * (wl + wr), side = 0.5f * (wl - wr) * p.width;
            wl = mid + side; wr = mid - side;
            // tone: 12 dB/oct low cut and high cut (TPT)
            eq[0].tick (wl, p.lowCut, 0.707f, sr); eq[1].tick (wr, p.lowCut, 0.707f, sr);
            eq[2].tick (eq[0].hp, p.highCut, 0.707f, sr); eq[3].tick (eq[1].hp, p.highCut, 0.707f, sr);
            wl = eq[2].lp; wr = eq[3].lp;
            // duck the tail under the dry signal
            const float env = duckEnv.tick (0.5f * (dl + dr));
            const float dg = 1.0f / (1.0f + p.duck * 12.0f * env);
            wl *= dg; wr *= dg;
            meter.tick (0.5f * (wl + wr)); inMeter.tick (0.5f * (dl + dr));

            L[i] = dsp::safetyLimit ((dl * dryG + wl * wetG) * p.outGain);
            if (R) R[i] = dsp::safetyLimit ((dr * dryG + wr * wetG) * p.outGain);
        }
        status.wetLevel.store (meter.env);
        status.inLevel.store (inMeter.env);
        status.mode.store (configured);
        status.frozen.store (p.freeze);
    }

    Status status;

private:
    void configure (int mode, float sizeParam)
    {
        configured = std::clamp (mode, 0, NumModes - 1);
        erSize = 0.45f + 1.1f * dsp::clampf (sizeParam, 0.0f, 1.0f);
        switch (configured)
        {
            case Hall:      fdn.configure (34.0f, 96.0f); break;
            case Chamber:   fdn.configure (18.0f, 54.0f); break;
            case Room:      fdn.configure (7.0f, 27.0f); break;
            case Cathedral: fdn.configure (62.0f, 180.0f); break;
            default: break;
        }
        configureEr (configured, erSize);
        plate.clear(); fdn.clear();
    }
    void configureEr (int mode, float size)
    {
        static const float first[] = { 0.0f, 9.0f, 5.0f, 2.0f, 18.0f }, last[] = { 1.0f, 78.0f, 46.0f, 29.0f, 150.0f };
        er.configure (first[mode], last[mode], std::min (size, 1.55f) * 0.85f, 0x5eedu + (unsigned) mode);
    }

    float sr = 48000.0f, preSm = -1.0f, fade = 1.0f, erSize = 1.0f;
    int lastVoicing = -1;
    halo::dsp::Lp2 vint[2];
    dsp::Rng grit;
    int configured = -1, pendingMode = -1;
    dsp::DelayLine preL, preR;
    dsp::EarlyReflections er;
    dsp::PlateTank plate;
    dsp::Fdn16 fdn;
    dsp::Svf eq[4];
    dsp::Envelope duckEnv, meter, inMeter;
};
} // namespace halo
