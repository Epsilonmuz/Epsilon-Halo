// Epsilon Halo engine tests: acoustic measurements of the real impulse response.
//   RT60 per band (Schroeder backward integration, T30 fit) vs the settings
//   normalised echo density (Abel & Huang) - how fast the tail becomes smooth
//   IACC - how decorrelated left and right are
//   tail flatness - metallic ringing check
//   freeze hold, mono compatibility, bit-exact dry at mix 0, CPU per mode
#include "HaloEngine.h"
#include <chrono>
#include <cstdio>
#include <string>

static int failures = 0;
#define CHECK(cond, ...) do { if (! (cond)) { ++failures; std::printf ("  FAIL: " __VA_ARGS__); std::printf ("\n"); } } while (0)

namespace
{
struct IR { std::vector<float> L, R; double sr; };

IR impulse (halo::Params p, double sr, double seconds)
{
    halo::Engine e; e.prepare (sr, 512);
    p.mix = 1.0f; p.predelayMs = 0.0f; p.lowCut = 20.0f; p.highCut = 20000.0f; p.duck = 0.0f;
    const int n = (int) (sr * seconds);
    IR ir { std::vector<float> ((size_t) n, 0.0f), std::vector<float> ((size_t) n, 0.0f), sr };
    ir.L[0] = ir.R[0] = 0.5f;
    for (int i = 0; i < n; i += 512)
        e.process (ir.L.data() + i, ir.R.data() + i, std::min (512, n - i), p);
    return ir;
}

// band-pass the IR (2 x TPT band-pass, ~1 octave) then Schroeder-integrate and fit T30
double rt60 (const std::vector<float>& x, double sr, float centre)
{
    candy::dsp::Svf a, b;
    std::vector<double> e (x.size());
    for (size_t i = 0; i < x.size(); ++i)
    {
        a.tick (x[i], centre, 1.4f, (float) sr);
        b.tick (a.bp, centre, 1.4f, (float) sr);
        e[i] = (double) b.bp * b.bp;
    }
    for (size_t i = e.size() - 1; i-- > 0;) e[i] += e[i + 1];
    const double total = e[0] + 1e-30;
    double t5 = -1, t35 = -1;
    for (size_t i = 0; i < e.size(); ++i)
    {
        const double db = 10.0 * std::log10 (e[i] / total + 1e-30);
        if (t5 < 0 && db <= -5.0) t5 = (double) i / sr;
        if (t35 < 0 && db <= -35.0) { t35 = (double) i / sr; break; }
    }
    if (t5 < 0 || t35 < 0) return -1.0;
    return 2.0 * (t35 - t5);
}

// normalised echo density over a 20 ms window centred at t (1.0 = Gaussian, i.e. fully diffuse)
double echoDensity (const std::vector<float>& x, double sr, double t)
{
    const int w = (int) (0.02 * sr), c = (int) (t * sr);
    double s2 = 0; int cnt = 0;
    for (int i = c - w / 2; i < c + w / 2; ++i) s2 += (double) x[(size_t) i] * x[(size_t) i];
    const double sd = std::sqrt (s2 / w);
    for (int i = c - w / 2; i < c + w / 2; ++i) if (std::fabs (x[(size_t) i]) > sd) ++cnt;
    return ((double) cnt / w) / 0.3173;
}

double iacc (const IR& ir, double t0, double t1)
{
    const int a = (int) (t0 * ir.sr), b = (int) (t1 * ir.sr), lag = (int) (0.001 * ir.sr);
    double el = 0, er = 0, best = 0;
    for (int i = a; i < b; ++i) { el += (double) ir.L[(size_t) i] * ir.L[(size_t) i]; er += (double) ir.R[(size_t) i] * ir.R[(size_t) i]; }
    for (int d = -lag; d <= lag; ++d)
    {
        double s = 0;
        for (int i = a; i < b; ++i) s += (double) ir.L[(size_t) i] * ir.R[(size_t) (i + d)];
        best = std::max (best, std::fabs (s) / std::sqrt (el * er + 1e-30));
    }
    return best;
}

// tail flatness: 1/3-octave smoothed vs raw spectrum of a 400 ms tail slice; the 98th-percentile
// excess (dB) of raw over smoothed shows isolated ringing modes
double ringing (const std::vector<float>& x, double sr)
{
    candy::dsp::Fft fft; fft.prepare (15);
    const int N = 1 << 15, start = (int) (0.2 * sr);
    std::vector<float> re ((size_t) N, 0.0f), im ((size_t) N, 0.0f);
    for (int i = 0; i < N && start + i < (int) x.size(); ++i)
        re[(size_t) i] = x[(size_t) (start + i)] * (0.5f - 0.5f * std::cos (6.2831853f * (float) i / (float) N));
    fft.run (re.data(), im.data(), false);
    std::vector<double> db;
    const int k0 = (int) (200.0 / sr * N), k1 = (int) (8000.0 / sr * N);
    std::vector<double> mag ((size_t) N / 2);
    for (int k = 1; k < N / 2; ++k) mag[(size_t) k] = 10.0 * std::log10 ((double) re[(size_t) k] * re[(size_t) k] + (double) im[(size_t) k] * im[(size_t) k] + 1e-20);
    for (int k = k0; k < k1; ++k)
    {
        const int half = std::max (2, (int) (k * 0.115));
        double s = 0; int c = 0;
        for (int j = k - half; j <= k + half; ++j) { s += std::pow (10.0, mag[(size_t) j] / 10.0); ++c; }
        db.push_back (mag[(size_t) k] - 10.0 * std::log10 (s / c));
    }
    std::sort (db.begin(), db.end());
    return db[(size_t) (db.size() * 0.98)];
}
} // namespace

int main()
{
    std::printf ("Epsilon Halo engine tests\n");
    const double sr = 48000.0;

    // 1. RT60 per band matches the settings, every mode
    for (int mode = 0; mode < halo::NumModes; ++mode)
    {
        halo::Params p; p.mode = mode; p.decay = 2.0f; p.lowMult = 1.5f; p.highMult = 0.4f; p.size = 0.6f; p.early = 0.3f;
        const auto ir = impulse (p, sr, 8.0);
        std::vector<float> mono (ir.L.size());
        for (size_t i = 0; i < mono.size(); ++i) mono[i] = 0.5f * (ir.L[i] + ir.R[i]);
        const double lo = rt60 (mono, sr, 125.0f), mid = rt60 (mono, sr, 1000.0f), hi = rt60 (mono, sr, 8000.0f);
        const double ned = echoDensity (ir.L, sr, 0.25), ic = iacc (ir, 0.08, 1.0), ring = ringing (mono, sr);
        std::printf ("%-9s RT60 low %.2f s (want 3.00)  mid %.2f s (want 2.00)  high %.2f s (want 0.80) | echo density %.2f | IACC %.2f | ringing %.1f dB\n",
                     halo::modeName (mode), lo, mid, hi, ned, ic, ring);
        CHECK (std::fabs (mid - 2.0) < 0.5, "%s mid RT60 %.2f s, wanted 2.0", halo::modeName (mode), mid);
        CHECK (lo > mid * 1.15, "%s bass should ring longer than mids (%.2f vs %.2f)", halo::modeName (mode), lo, mid);
        CHECK (hi < mid * 0.75, "%s treble should die faster than mids (%.2f vs %.2f)", halo::modeName (mode), hi, mid);
        CHECK (ned > 0.75, "%s tail not dense enough at 250 ms (%.2f)", halo::modeName (mode), ned);
        CHECK (ic < 0.4, "%s left/right too correlated (IACC %.2f)", halo::modeName (mode), ic);
    }

    // 1b. every VOICING keeps the decay accurate, the tail dense and decorrelated, no ringing
    for (int v = 0; v < halo::NumVoicings; ++v)
        for (int mode : { (int) halo::Plate, (int) halo::Hall, (int) halo::Room })
        {
            halo::Params p; p.mode = mode; p.voicing = v; p.decay = 2.0f; p.lowMult = 1.0f; p.highMult = 1.0f; p.modulation = 0.6f;
            const auto ir = impulse (p, sr, 6.0);
            std::vector<float> mono (ir.L.size());
            for (size_t i = 0; i < mono.size(); ++i) mono[i] = 0.5f * (ir.L[i] + ir.R[i]);
            const double mid = rt60 (mono, sr, 1000.0f), ic = iacc (ir, 0.08, 1.0), ring = ringing (mono, sr), ned = echoDensity (ir.L, sr, 0.25);
            std::printf ("%-7s %-9s RT60 mid %.2f s | IACC %.2f | ringing %.1f dB | density %.2f\n", halo::voicingName (v), halo::modeName (mode), mid, ic, ring, ned);
            CHECK (std::fabs (mid - 2.0) < 0.5, "%s %s mid RT60 %.2f", halo::voicingName (v), halo::modeName (mode), mid);
            CHECK (ic < 0.4 && ring < 12.0, "%s %s IACC %.2f ringing %.1f", halo::voicingName (v), halo::modeName (mode), ic, ring);
        }

    // 1c. BUILD moves the energy later (the tail swells in)
    {
        auto centroid = [&] (float build)
        {
            halo::Params p; p.mode = halo::Hall; p.build = build; p.decay = 2.0f; p.early = 0.0f;
            const auto ir = impulse (p, sr, 3.0);
            double num = 0, den = 0;
            for (size_t i = 0; i < (size_t) (0.6 * sr); ++i) { const double e = (double) ir.L[i] * ir.L[i]; num += e * (double) i / sr; den += e; }
            return num / (den + 1e-30);
        };
        const double c0 = centroid (0.0f), c1 = centroid (1.0f);
        std::printf ("BUILD: energy centre of the first 600 ms %.0f ms -> %.0f ms\n", c0 * 1000, c1 * 1000);
        CHECK (c1 > c0 + 0.03, "BUILD did not move energy later (%.3f -> %.3f)", c0, c1);
    }

    // 2. decay control: 0.6 s and 8 s measure where they should
    for (float d : { 0.6f, 8.0f })
    {
        halo::Params p; p.mode = halo::Hall; p.decay = d; p.lowMult = 1.0f; p.highMult = 1.0f;
        const auto ir = impulse (p, sr, d * 2.5 + 1.0);
        const double mid = rt60 (ir.L, sr, 1000.0f);
        std::printf ("decay %.1f s -> measured %.2f s\n", d, mid);
        CHECK (std::fabs (mid - d) < 0.25 * d, "decay %.1f measured %.2f", d, mid);
    }

    // 3. mix 0 is bit-exact dry; everything stays finite and under 0 dBFS with loud input
    {
        halo::Engine e; e.prepare (sr, 512);
        halo::Params p; p.mix = 0.0f;
        std::vector<float> L (512), R (512), dl (512);
        bool exact = true;
        for (int b = 0; b < 200; ++b)
        {
            for (int i = 0; i < 512; ++i) { L[i] = 0.6f * std::sin (0.01f * (float) (b * 512 + i)); R[i] = L[i] * 0.8f; }
            dl = L;
            e.process (L.data(), R.data(), 512, p);
            for (int i = 0; i < 512; ++i) exact = exact && L[i] == dl[i];
        }
        CHECK (exact, "mix 0 is not bit-exact");
        halo::Params q; q.mix = 1.0f; q.decay = 12.0f; q.freeze = false;
        halo::Engine f; f.prepare (sr, 512);
        candy::dsp::Rng r;
        float peak = 0; bool finite = true;
        for (int b = 0; b < 400; ++b)
        {
            for (int i = 0; i < 512; ++i) { L[i] = 0.9f * r.bi(); R[i] = 0.9f * r.bi(); }
            f.process (L.data(), R.data(), 512, q);
            for (int i = 0; i < 512; ++i) { finite = finite && std::isfinite (L[i]) && std::isfinite (R[i]); peak = std::max ({ peak, std::fabs (L[i]), std::fabs (R[i]) }); }
        }
        std::printf ("loud noise, 12 s decay: peak %.3f, finite %s\n", peak, finite ? "yes" : "NO");
        CHECK (finite && peak <= 1.0f, "loud input broke it (peak %.3f)", peak);
    }

    // 4. FREEZE holds the tail (within 3 dB over 4 s) in every mode
    for (int mode = 0; mode < halo::NumModes; ++mode)
    {
        halo::Engine e; e.prepare (sr, 512);
        halo::Params p; p.mode = mode; p.mix = 1.0f; p.decay = 3.0f;
        candy::dsp::Rng r;
        std::vector<float> L (512), R (512);
        auto rms = [&] { double s = 0; for (int i = 0; i < 512; ++i) s += (double) L[i] * L[i] + (double) R[i] * R[i]; return std::sqrt (s / 1024.0); };
        for (int b = 0; b < 60; ++b) { for (int i = 0; i < 512; ++i) { L[i] = 0.3f * r.bi(); R[i] = 0.3f * r.bi(); } e.process (L.data(), R.data(), 512, p); }
        p.freeze = true;
        double first = 0, last = 0;
        for (int b = 0; b < (int) (4.5 * sr / 512); ++b)
        {
            for (int i = 0; i < 512; ++i) { L[i] = 0.3f * r.bi(); R[i] = 0.3f * r.bi(); }   // input is ignored while frozen
            e.process (L.data(), R.data(), 512, p);
            if (b == 40) first = rms();
            last = rms();
        }
        const double db = 20.0 * std::log10 (last / (first + 1e-12));
        std::printf ("%-9s freeze: level change over 4 s %.2f dB\n", halo::modeName (mode), db);
        CHECK (std::fabs (db) < 3.0, "%s freeze drifted %.2f dB", halo::modeName (mode), db);
    }

    // 5. mono compatibility of the tail
    {
        halo::Params p; p.mode = halo::Hall; p.width = 1.0f;
        const auto ir = impulse (p, sr, 3.0);
        double el = 0, er = 0, es = 0;
        for (size_t i = (size_t) (0.05 * sr); i < ir.L.size(); ++i)
        { el += (double) ir.L[i] * ir.L[i]; er += (double) ir.R[i] * ir.R[i]; const double s = 0.5 * (ir.L[i] + ir.R[i]); es += s * s; }
        const double ratio = 2.0 * es / (0.5 * (el + er) + 1e-30);
        std::printf ("mono fold-down keeps %.0f %% of the tail energy\n", 50.0 * ratio);
        CHECK (ratio > 0.6 && ratio < 1.6, "mono fold-down ratio %.2f", ratio);
    }

    // 6. CPU per mode (stereo, 48 kHz)
    for (int mode = 0; mode < halo::NumModes; ++mode)
    {
        halo::Engine e; e.prepare (sr, 512);
        halo::Params p; p.mode = mode; p.mix = 0.5f;
        std::vector<float> L (512), R (512);
        candy::dsp::Rng r;
        const auto t0 = std::chrono::steady_clock::now();
        const int blocks = (int) (10.0 * sr / 512);
        for (int b = 0; b < blocks; ++b) { for (int i = 0; i < 512; ++i) { L[i] = 0.2f * r.bi(); R[i] = 0.2f * r.bi(); } e.process (L.data(), R.data(), 512, p); }
        const double cpu = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 10.0;
        std::printf ("%-9s CPU %.2f %% of one core\n", halo::modeName (mode), 100.0 * cpu);
        CHECK (cpu < 0.06, "%s too slow (%.1f %%)", halo::modeName (mode), 100.0 * cpu);
    }

    std::printf (failures == 0 ? "ALL PASSED\n" : "%d FAILURE(S)\n", failures);
    return failures == 0 ? 0 : 1;
}
