#pragma once
// Epsilon Halo - reverb building blocks. Plain C++17, no JUCE (plugin, tests and WebAssembly lab
// share it). Nothing allocates after prepare().
#include "DspCore.h"

namespace halo::dsp
{
using namespace candy::dsp;

// Power-of-two delay line with integer and 4-point Hermite fractional reads (d = samples ago, >= 1).
class DelayLine
{
public:
    void prepare (int maxDelay)
    {
        int n = 16;
        while (n < maxDelay + 8) n <<= 1;
        buf.assign ((size_t) n, 0.0f);
        mask = n - 1;
        w = 0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }
    void write (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    float read (int d) const { return buf[(size_t) ((w - d) & mask)]; }
    float readFrac (float d) const
    {
        d = clampf (d, 2.0f, (float) mask - 4.0f);
        const int i = (int) d;
        const float t = d - (float) i;
        // samples at delays i-1, i, i+1, i+2 (newer -> older)
        return hermite (read (i - 1), read (i), read (i + 1), read (i + 2), t);
    }
    int capacity() const { return mask - 4; }
private:
    std::vector<float> buf;
    int mask = 15, w = 0;
};

// Schroeder allpass  y = -g x + d ; d_in = x + g y   (lattice form), optional modulated length.
class Allpass
{
public:
    void prepare (int maxLen) { line.prepare (maxLen + 64); }
    void clear() { line.clear(); }
    float process (float x, float len, float g)
    {
        const float d = line.readFrac (len);
        const float v = x + g * d;
        line.write (v);
        return d - g * v;
    }
    float tap (int samplesAgo) const { return line.read (samplesAgo); }
private:
    DelayLine line;
};

// 2nd-order TPT low-pass with fixed coefficients (set once per block, not per sample).
struct Lp2
{
    float a1 = 1.0f, a2 = 0.0f, a3 = 0.0f, ic1 = 0.0f, ic2 = 0.0f;
    void set (float fc, float fs)
    {
        const float g = std::tan (kPi * clampf (fc, 10.0f, fs * 0.45f) / fs), k = 1.41421356f;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    float tick (float x)
    {
        const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
        return v2;
    }
    void clear() { ic1 = ic2 = 0.0f; }
};

// Three-band decay: complementary 12 dB/oct split (low | mid | high always sum back to x exactly),
// each band scaled by its own per-pass gain. Frequency-dependent RT60 inside a feedback loop.
class ThreeBandDecay
{
public:
    void setCrossovers (float lowHz, float highHz, float fs)
    {
        if (lowHz == fLow && highHz == fHigh) return;
        fLow = lowHz; fHigh = highHz;
        lpLow.set (lowHz, fs); lpHigh.set (highHz, fs);
    }
    void setDecay (float loopSamples, float fs, float rtLow, float rtMid, float rtHigh)
    {
        auto gain = [&] (float rt) { return std::pow (10.0f, -3.0f * loopSamples / (fs * std::max (0.05f, rt))); };
        gL = gain (rtLow); gM = gain (rtMid); gH = gain (rtHigh);
    }
    void setUnity() { gL = gM = gH = 1.0f; }
    void clear() { lpLow.clear(); lpHigh.clear(); }
    float process (float x)
    {
        if (gL == 1.0f && gM == 1.0f && gH == 1.0f) return x;   // frozen: exactly lossless
        const float lo = lpLow.tick (x), lh = lpHigh.tick (x);
        return gL * lo + gM * (lh - lo) + gH * (x - lh);
    }
    float gL = 1.0f, gM = 1.0f, gH = 1.0f;
private:
    Lp2 lpLow, lpHigh;
    float fLow = -1.0f, fHigh = -1.0f;
};

// Two incommensurate sines: smooth, non-periodic-sounding modulation for delay lines.
struct SmoothLfo
{
    float p1 = 0.0f, p2 = 0.0f, r1 = 0.0f, r2 = 0.0f, b1 = 0.0f, b2 = 0.0f;
    void set (float hz1, float hz2, float fs, float phase) { b1 = r1 = hz1 / fs; b2 = r2 = hz2 / fs; p1 = phase; p2 = phase * 1.7f; }
    void setRateScale (float k) { r1 = b1 * k; r2 = b2 * k; }
    float next()
    {
        p1 += r1; if (p1 >= 1.0f) p1 -= 1.0f;
        p2 += r2; if (p2 >= 1.0f) p2 -= 1.0f;
        return 0.62f * std::sin (kTwoPi * p1) + 0.38f * std::sin (kTwoPi * p2);
    }
};

// Random-walk modulation ("spin and wander", as in the classic random halls): every 1/rate seconds a
// new random target; smooth (raised-cosine) glide between targets. Never repeats, so no periodic
// chorus and no fixed resonances: the colorations of a static network are smeared away.
struct RandomLfo
{
    float cur = 0.0f, target = 0.0f, from = 0.0f, ph = 1.0f, rate = 0.0f, jitter = 1.0f;
    Rng rng;
    void seed (std::uint64_t s) { rng.seed (s); jitter = 0.7f + 0.6f * rng.uni(); }
    void setRate (float hz, float fs) { rate = hz * jitter / fs; }
    float next()
    {
        ph += rate;
        if (ph >= 1.0f) { ph -= std::floor (ph); from = target; target = rng.bi(); }
        cur = from + (target - from) * (0.5f - 0.5f * std::cos (kPi * ph));
        return cur;
    }
};

// ---------------------------------------------------------------------------------------------
// Early reflections: a tapped delay per channel. Tap times grow denser with time (like a real room's
// first reflections), with alternating sides, decaying gains and a gentle air low-pass.
class EarlyReflections
{
public:
    static constexpr int kTaps = 20;
    void prepare (float fs) { sr = fs; lineL.prepare ((int) (0.4f * fs)); lineR.prepare ((int) (0.4f * fs)); }
    void clear() { lineL.clear(); lineR.clear(); lpL = lpR = 0.0f; }
    void configure (float firstMs, float lastMs, float size, unsigned seed)
    {
        Rng r; r.seed (seed);
        const float span = (lastMs - firstMs) * size;
        for (int i = 0; i < kTaps; ++i)
        {
            const float t = (float) i / (float) (kTaps - 1);
            const float ms = firstMs * size + span * std::pow (t, 1.35f) + r.bi() * 0.6f;
            const float g = 0.85f * std::exp (-2.6f * t) * (0.75f + 0.25f * r.uni());
            tapL[i] = std::max (2.0f, ms * 0.001f * sr);
            tapR[i] = std::max (2.0f, (ms + 1.1f + r.uni() * 2.4f) * 0.001f * sr);
            gainL[i] = g * (i % 2 ? -0.7f : 1.0f);
            gainR[i] = g * (i % 2 ? 1.0f : -0.7f);
        }
        air = 1.0f - std::exp (-kTwoPi * 9000.0f / sr);
    }
    void process (float inL, float inR, float& outL, float& outR)
    {
        lineL.write (inL); lineR.write (inR);
        float l = 0.0f, r = 0.0f;
        for (int i = 0; i < kTaps; ++i)
        {
            // cross-coupled: each side hears the far wall of the other side too
            l += gainL[i] * (i % 3 == 2 ? lineR.readFrac (tapL[i]) : lineL.readFrac (tapL[i]));
            r += gainR[i] * (i % 3 == 2 ? lineL.readFrac (tapR[i]) : lineR.readFrac (tapR[i]));
        }
        lpL += air * (l - lpL); lpR += air * (r - lpR);
        outL = lpL * 0.45f; outR = lpR * 0.45f;
    }
private:
    float sr = 48000.0f, air = 0.5f, lpL = 0.0f, lpR = 0.0f;
    DelayLine lineL, lineR;
    float tapL[kTaps] {}, tapR[kTaps] {}, gainL[kTaps] {}, gainR[kTaps] {};
};

// ---------------------------------------------------------------------------------------------
// Plate: the figure-8 tank published by Jon Dattorro (J. AES 45(9), 1997, "Effect Design Part 1"),
// the structure behind the classic Lexicon plates. Lengths are given at 29761 Hz and scaled.
class PlateTank
{
public:
    void prepare (float fs)
    {
        sr = fs;
        k = fs / 29761.0f;
        const float maxScale = k * 1.7f;
        for (int i = 0; i < 4; ++i) inAp[i].prepare ((int) (380 * maxScale) + 8);
        modA.prepare ((int) ((672 + 40) * maxScale)); modB.prepare ((int) ((908 + 40) * maxScale));
        dlyA1.prepare ((int) (4453 * maxScale)); dlyA2.prepare ((int) (3720 * maxScale));
        dlyB1.prepare ((int) (4217 * maxScale)); dlyB2.prepare ((int) (3163 * maxScale));
        apA.prepare ((int) (1800 * maxScale)); apB.prepare ((int) (2656 * maxScale));
        lfoA.set (0.55f, 0.83f, fs, 0.0f); lfoB.set (0.61f, 0.97f, fs, 0.37f);
        clear();
    }
    void clear()
    {
        for (auto& a : inAp) a.clear();
        modA.clear(); modB.clear(); dlyA1.clear(); dlyA2.clear(); dlyB1.clear(); dlyB2.clear(); apA.clear(); apB.clear();
        dA.clear(); dB.clear(); bw = 0.0f; fbA = fbB = 0.0f;
    }
    void setDecay (float rtLow, float rtMid, float rtHigh, float size, bool freeze)
    {
        scale = size;
        const float loopA = (672 + 4453 + 1800 + 3720) * k * size, loopB = (908 + 4217 + 2656 + 3163) * k * size;
        dA.setCrossovers (220.0f, 3800.0f, sr); dB.setCrossovers (220.0f, 3800.0f, sr);
        if (freeze) { dA.setUnity(); dB.setUnity(); }
        else { dA.setDecay (loopA, sr, rtLow, rtMid, rtHigh); dB.setDecay (loopB, sr, rtLow, rtMid, rtHigh); }
    }
    void process (float in, float diffusion, float modDepth, float& outL, float& outR, bool exact = false)
    {
        if (exact) modDepth = 0.0f;
        auto L = [exact] (float v) { return exact ? std::round (v) : v; };
        // input bandwidth + 4 input diffusers
        bw += 0.9995f * (in - bw);
        float x = bw;
        const float d1 = 0.75f * diffusion, d2 = 0.625f * diffusion;
        x = inAp[0].process (x, 142 * k, d1);
        x = inAp[1].process (x, 107 * k, d1);
        x = inAp[2].process (x, 379 * k, d2);
        x = inAp[3].process (x, 277 * k, d2);

        const float ex = 16.0f * k * modDepth;
        const float decayDiff1 = 0.70f * diffusion, decayDiff2 = 0.50f * diffusion;
        // tank A
        float a = modA.process (x + fbB, L (672 * k * scale) + ex * lfoA.next(), -decayDiff1);
        dlyA1.write (a);
        a = dA.process (dlyA1.readFrac (L (4453 * k * scale)));
        a = apA.process (a, L (1800 * k * scale), decayDiff2);
        dlyA2.write (a);
        fbA = dlyA2.readFrac (L (3720 * k * scale));
        // tank B
        float b = modB.process (x + fbA, L (908 * k * scale) + ex * lfoB.next(), -decayDiff1);
        dlyB1.write (b);
        b = dB.process (dlyB1.readFrac (L (4217 * k * scale)));
        b = apB.process (b, L (2656 * k * scale), decayDiff2);
        dlyB2.write (b);
        fbB = dlyB2.readFrac (L (3163 * k * scale));

        // Dattorro's output taps
        auto t = [this] (int n) { return (int) ((float) n * k * scale); };
        outL = 0.6f * (dlyB1.read (t (266)) + dlyB1.read (t (2974)) - apB.tap (t (1913)) + dlyB2.read (t (1996))
                       - dlyA1.read (t (1990)) - apA.tap (t (187)) - dlyA2.read (t (1066)));
        outR = 0.6f * (dlyA1.read (t (353)) + dlyA1.read (t (3627)) - apA.tap (t (1228)) + dlyA2.read (t (2673))
                       - dlyB1.read (t (2111)) - apB.tap (t (335)) - dlyB2.read (t (121)));
    }
private:
    float sr = 48000.0f, k = 1.6f, scale = 1.0f, bw = 0.0f, fbA = 0.0f, fbB = 0.0f;
    Allpass inAp[4], modA, modB, apA, apB;
    DelayLine dlyA1, dlyA2, dlyB1, dlyB2;
    ThreeBandDecay dA, dB;
    SmoothLfo lfoA, lfoB;
};

// ---------------------------------------------------------------------------------------------
// 16-line feedback delay network: Hadamard mixing (orthogonal, lossless), per-line 3-band decay
// matched to each line's length (so RT60 is the same for every line, per band), smooth modulation
// on every line against metallic modes, input diffusion, decorrelated stereo taps.
// portable parity of the low 4 bits (MSVC has no __builtin_popcount)
inline bool parity4 (unsigned v) noexcept { v ^= v >> 2; v ^= v >> 1; return (v & 1u) != 0; }

class Fdn16
{
public:
    static constexpr int N = 16;
    void prepare (float fs)
    {
        sr = fs;
        for (int i = 0; i < N; ++i)
        {
            lines[i].prepare ((int) (0.40f * fs));             // up to ~400 ms per line (cathedral at max size)
            Rng r; r.seed ((std::uint64_t) (i * 7919 + 13));
            lfo[i].set (0.11f + 0.5f * r.uni(), 0.37f + 0.9f * r.uni(), fs, r.uni());
            rnd[i].seed ((std::uint64_t) (i * 104729 + 7));
            rnd[i].setRate (0.8f, fs);
        }
        for (int i = 0; i < 6; ++i) diff[i].prepare ((int) (0.012f * fs));
        clear();
    }
    void clear()
    {
        for (auto& l : lines) l.clear();
        for (auto& d : decay) d.clear();
        for (auto& d : diff) d.clear();
    }
    // modulation style: smooth sines (rate x) or random walk (spin = rateHz); extra input diffusion
    void setCharacter (bool randomWalk, float rateHz, bool dense)
    {
        useRandom = randomWalk; extraDense = dense;
        for (int i = 0; i < N; ++i) { rnd[i].setRate (rateHz, sr); lfo[i].setRateScale (rateHz / 0.8f); }
    }
    // spread N line lengths geometrically between minMs and maxMs, nudged apart so no two share a factor
    void configure (float minMs, float maxMs)
    {
        for (int i = 0; i < N; ++i)
        {
            const float t = (float) i / (float) (N - 1);
            const float ms = minMs * std::pow (maxMs / minMs, t);
            int samples = (int) (ms * 0.001f * sr) | 1;
            while (! isPrimeish (samples)) samples += 2;
            base[i] = (float) samples;
        }
        // interleave so neighbours in the Hadamard aren't neighbours in length
        static const int perm[N] = { 0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15 };
        float tmp[N];
        for (int i = 0; i < N; ++i) tmp[i] = base[perm[i]];
        std::copy (tmp, tmp + N, base);
        diffLen[0] = 0.0047f * sr; diffLen[1] = 0.0036f * sr; diffLen[2] = 0.0079f * sr; diffLen[3] = 0.0061f * sr;
        diffLen[4] = 0.0029f * sr; diffLen[5] = 0.0053f * sr;
    }
    void setDecay (float rtLow, float rtMid, float rtHigh, float size, float crossLow, float crossHigh, bool freeze)
    {
        sizeTarget = size;
        for (int i = 0; i < N; ++i)
        {
            decay[i].setCrossovers (crossLow, crossHigh, sr);
            if (freeze) decay[i].setUnity();
            else decay[i].setDecay (base[i] * size, sr, rtLow, rtMid, rtHigh);
        }
    }
    void process (float inL, float inR, float diffusion, float modDepth, float& outL, float& outR, bool exact = false)
    {
        sizeSm += 0.0004f * (sizeTarget - sizeSm);
        // input diffusion on mid and side
        float m = 0.5f * (inL + inR), s = 0.5f * (inL - inR);
        const float g = 0.62f * diffusion;
        m = diff[0].process (m, diffLen[0], g);
        m = diff[1].process (m, diffLen[1], g);
        s = diff[2].process (s, diffLen[2], g);
        s = diff[3].process (s, diffLen[3], g);
        if (extraDense) { m = diff[4].process (m, diffLen[4], g); s = diff[5].process (s, diffLen[5], g); }

        float y[N];
        const float depth = modDepth * 0.0009f * sr;      // up to ~0.9 ms of excursion
        for (int i = 0; i < N; ++i)
        {
            const float m = useRandom ? rnd[i].next() : lfo[i].next();
            // frozen: integer, unmodulated reads -> the loop is exactly lossless (orthogonal mix, unity gains)
            y[i] = decay[i].process (exact ? lines[i].read ((int) std::lround (base[i] * sizeSm))
                                           : lines[i].readFrac (base[i] * sizeSm + depth * (1.0f + m)));
        }
        // stereo taps: two rows of a Hadamard matrix (exactly orthogonal and balanced) -> decorrelated
        // L / R with no anti-correlation, so the tail folds to mono cleanly
        float l = 0.0f, r = 0.0f;
        for (int i = 0; i < N; ++i)
        {
            l += (parity4 ((unsigned) i & kTapL) ? -1.0f : 1.0f) * y[i];
            r += (parity4 ((unsigned) i & kTapR) ? -1.0f : 1.0f) * y[i];
        }
        outL = l * 0.25f; outR = r * 0.25f;
        // fast Walsh-Hadamard, normalised (orthogonal => lossless at unity gains)
        for (int h = 1; h < N; h <<= 1)
            for (int i = 0; i < N; i += h << 1)
                for (int j = i; j < i + h; ++j) { const float a = y[j], b = y[j + h]; y[j] = a + b; y[j + h] = a - b; }
        for (int i = 0; i < N; ++i)
        {
            const float inj = (i & 1 ? s : m) * (i & 2 ? -0.5f : 0.5f);
            lines[i].write (y[i] * 0.25f + inj);
        }
    }
private:
    static bool isPrimeish (int n)
    {
        for (int d = 3; d * d <= n && d < 60; d += 2) if (n % d == 0) return false;
        return true;
    }
public:
    unsigned kTapL = 0b0110u, kTapR = 0b1011u;
private:
    float sr = 48000.0f, sizeTarget = 1.0f, sizeSm = 1.0f;
    DelayLine lines[N];
    ThreeBandDecay decay[N];
    SmoothLfo lfo[N];
    RandomLfo rnd[N];
    Allpass diff[6];
    float base[N] {}, diffLen[6] {};
    bool useRandom = false, extraDense = false;
};
} // namespace halo::dsp
