#pragma once
// Measures the reverb's real decay: renders the engine's own impulse response, splits it into
// bass / mid / treble bands and computes Schroeder energy-decay curves and RT60 (T30) per band.
// Plain C++ (used by the plugin's background analyzer and by the browser lab).
#include <atomic>
#include "HaloEngine.h"

namespace halo
{
struct DecayResult
{
    static constexpr int kPoints = 240;
    float seconds = 3.0f;                         // time span shown
    float curve[3][kPoints] {};                   // dB, 0 .. -70, for low / mid / high
    float rt60[3] { 0, 0, 0 };                    // measured
    float early[64] {};                           // |IR| peaks of the first 160 ms (early reflections)
    int generation = 0;
};

inline DecayResult measureDecay (Params p, const std::atomic<bool>* cancel = nullptr)
{
    constexpr double sr = 24000.0;                // half rate: plenty for the display, twice as fast
    DecayResult r;
    const float rt = p.decay * std::max ({ p.lowMult, 1.0f, p.highMult }) * (p.freeze ? 1.0f : 1.0f);
    r.seconds = std::clamp (rt * 1.25f + p.predelayMs * 0.001f + 0.2f, 0.6f, 14.0f);
    const int n = (int) (sr * (r.seconds + 0.5));
    p.mix = 1.0f; p.duck = 0.0f; p.freeze = false; p.outGain = 1.0f;
    Engine e; e.prepare (sr, 512);
    std::vector<float> L ((size_t) n, 0.0f), R ((size_t) n, 0.0f);
    L[0] = R[0] = 0.5f;
    for (int i = 0; i < n && (cancel == nullptr || ! cancel->load()); i += 512)
        e.process (L.data() + i, R.data() + i, std::min (512, n - i), p);

    const float centres[3] = { 125.0f, 1000.0f, 6000.0f };
    for (int b = 0; b < 3; ++b)
    {
        candy::dsp::Svf f1, f2;
        std::vector<double> en ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            const float m = 0.5f * (L[(size_t) i] + R[(size_t) i]);
            f1.tick (m, centres[b], 1.2f, (float) sr); f2.tick (f1.bp, centres[b], 1.2f, (float) sr);
            en[(size_t) i] = (double) f2.bp * f2.bp;
        }
        for (int i = n - 1; i-- > 0;) en[(size_t) i] += en[(size_t) i + 1];
        const double total = en[0] + 1e-30;
        double t5 = -1, t35 = -1;
        for (int i = 0; i < n; ++i)
        {
            const double db = 10.0 * std::log10 (en[(size_t) i] / total + 1e-30);
            if (t5 < 0 && db <= -5.0) t5 = i / sr;
            if (t35 < 0 && db <= -35.0) t35 = i / sr;
        }
        r.rt60[b] = (t5 >= 0 && t35 >= 0) ? (float) (2.0 * (t35 - t5)) : 0.0f;
        for (int k = 0; k < DecayResult::kPoints; ++k)
        {
            const int i = std::clamp ((int) ((double) k / (DecayResult::kPoints - 1) * r.seconds * sr), 0, n - 1);
            r.curve[b][k] = (float) std::max (-70.0, 10.0 * std::log10 (en[(size_t) i] / total + 1e-30));
        }
    }
    const int erN = (int) (0.16 * sr);
    for (int k = 0; k < 64; ++k)
    {
        float pk = 0.0f;
        for (int i = k * erN / 64; i < (k + 1) * erN / 64; ++i) pk = std::max (pk, std::fabs (L[(size_t) i]) + std::fabs (R[(size_t) i]));
        r.early[k] = pk;
    }
    return r;
}

} // namespace halo
