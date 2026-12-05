// Epsilon Halo - C API around the plugin's own engine for the browser lab (WebAssembly, AudioWorklet).
#include "HaloEngine.h"
#include "DecayMeasure.h"
#include "Presets.h"
#include <cstdio>
#include <new>

#define EXPORT(name) extern "C" __attribute__ ((export_name (#name)))

namespace
{
struct Instance { halo::Engine engine; halo::Params params; float L[4096] {}, R[4096] {}, status[8] {}; };
float measureOut[4 + 3 * halo::DecayResult::kPoints + 64];
}

EXPORT (halo_create) Instance* halo_create (double sr) { auto* x = new Instance(); x->engine.prepare (sr, 4096); return x; }
EXPORT (halo_left) float* halo_left (Instance* x) { return x->L; }
EXPORT (halo_right) float* halo_right (Instance* x) { return x->R; }
EXPORT (halo_reset) void halo_reset (Instance* x) { x->engine.reset(); }

// id: 0 mode 1 mix 2 predelayMs 3 decay 4 size 5 lowMult 6 highMult 7 diffusion 8 modulation
//     9 early 10 width 11 lowCut 12 highCut 13 duck 14 freeze 15 output dB 16 voicing 17 modRate 18 build
EXPORT (halo_set) void halo_set (Instance* x, int id, double v)
{
    auto& p = x->params;
    const float f = (float) v;
    switch (id)
    {
        case 0: p.mode = (int) v; break;       case 1: p.mix = f; break;          case 2: p.predelayMs = f; break;
        case 3: p.decay = f; break;            case 4: p.size = f; break;         case 5: p.lowMult = f; break;
        case 6: p.highMult = f; break;         case 7: p.diffusion = f; break;    case 8: p.modulation = f; break;
        case 9: p.early = f; break;            case 10: p.width = f; break;       case 11: p.lowCut = f; break;
        case 12: p.highCut = f; break;         case 13: p.duck = f; break;        case 14: p.freeze = v > 0.5; break;
        case 15: p.outGain = (float) std::pow (10.0, v / 20.0); break;
        case 16: p.voicing = (int) v; break;   case 17: p.modRate = f; break;     case 18: p.build = f; break;
        default: break;
    }
}

EXPORT (halo_process) void halo_process (Instance* x, int n) { x->engine.process (x->L, x->R, n < 4096 ? n : 4096, x->params); }

// [wetLevel, inLevel, mode, frozen]
EXPORT (halo_status) float* halo_status (Instance* x)
{
    auto& s = x->engine.status;
    x->status[0] = s.wetLevel.load(); x->status[1] = s.inLevel.load(); x->status[2] = (float) s.mode.load(); x->status[3] = s.frozen.load() ? 1.0f : 0.0f;
    return x->status;
}

// Measure the decay of the current settings: [seconds, rtLow, rtMid, rtHigh, curves 3 x 240 (dB), early 64]
EXPORT (halo_measure) float* halo_measure (Instance* x)
{
    const auto r = halo::measureDecay (x->params);
    measureOut[0] = r.seconds;
    for (int b = 0; b < 3; ++b) measureOut[1 + b] = r.rt60[b];
    for (int b = 0; b < 3; ++b) for (int k = 0; k < halo::DecayResult::kPoints; ++k) measureOut[4 + b * halo::DecayResult::kPoints + k] = r.curve[b][k];
    for (int k = 0; k < 64; ++k) measureOut[4 + 3 * halo::DecayResult::kPoints + k] = r.early[k];
    return measureOut;
}

EXPORT (halo_info_json) const char* halo_info_json()
{
    static char buf[8192];
    int n = 0, pc = 0;
    const auto* t = halo::presets (pc);
    n += std::snprintf (buf + n, sizeof (buf) - (size_t) n, "{\"voicings\":[\"MODERN\",\"RANDOM\",\"VINTAGE\"],\"modes\":[");
    for (int m = 0; m < halo::NumModes; ++m) n += std::snprintf (buf + n, sizeof (buf) - (size_t) n, "%s\"%s\"", m ? "," : "", halo::modeName (m));
    n += std::snprintf (buf + n, sizeof (buf) - (size_t) n, "],\"presets\":[");
    for (int i = 0; i < pc; ++i)
    {
        const auto& p = t[i];
        n += std::snprintf (buf + n, sizeof (buf) - (size_t) n,
            "%s{\"name\":\"%s\",\"blurb\":\"%s\",\"mode\":%d,\"mix\":%g,\"predelay\":%g,\"decay\":%g,\"size\":%g,\"bass\":%g,\"treble\":%g,"
            "\"diffusion\":%g,\"modulation\":%g,\"early\":%g,\"width\":%g,\"lowcut\":%g,\"highcut\":%g,\"duck\":%g,"
            "\"voicing\":%d,\"modrate\":%g,\"build\":%g,\"presync\":%d}",
            i ? "," : "", p.name, p.blurb, p.mode, (double) p.mix, (double) p.predelayMs, (double) p.decay, (double) p.size, (double) p.lowMult,
            (double) p.highMult, (double) p.diffusion, (double) p.modulation, (double) p.early, (double) p.width, (double) p.lowCut,
            (double) p.highCut, (double) p.duck, p.voicing, (double) p.modRate, (double) p.build, p.preSync);
    }
    std::snprintf (buf + n, sizeof (buf) - (size_t) n, "]}");
    return buf;
}
