#pragma once
// Epsilon Halo factory presets: one table for the plugin (host programs + preset menu) and the lab.
#include "HaloEngine.h"

namespace halo
{
struct Preset
{
    const char* name;
    const char* blurb;
    int mode;
    float mix, predelayMs, decay, size, lowMult, highMult, diffusion, modulation, early, width, lowCut, highCut, duck;
    int voicing = Modern;
    float modRate = 0.8f, build = 0.0f;
    int preSync = 0;           // 0 = free (ms); otherwise an index into the pre-delay note values
};

inline const Preset* presets (int& count)
{
    static const Preset table[] = {
        //  name               blurb                                                     mode       mix   pre   decay size  low   high  diff  mod   early width lowcut highcut duck
        { "Halo Hall",        "Big, smooth concert hall: the all-rounder",                Hall,      0.30f, 24,  2.6f, 0.70f, 1.25f, 0.50f, 0.80f, 0.35f, 0.50f, 1.00f,  90, 11000, 0.0f },
        { "Vocal Plate",      "Bright, dense plate that sits behind a lead vocal",        Plate,     0.25f, 32,  1.8f, 0.50f, 1.00f, 0.55f, 0.85f, 0.30f, 0.00f, 1.00f, 220,  9500, 0.0f },
        { "Rap Vocal Duck",   "Space that ducks while the rapper talks, blooms in gaps",  Plate,     0.35f, 45,  1.6f, 0.45f, 0.90f, 0.50f, 0.80f, 0.25f, 0.00f, 1.10f, 300,  8500, 0.75f },
        { "Snare Plate",      "Short, splashy plate for snares and claps",               Plate,     0.30f,  8,  1.2f, 0.40f, 0.80f, 0.70f, 0.90f, 0.20f, 0.00f, 1.20f, 300, 12000, 0.0f },
        { "Vocal Chamber",    "Warm echo chamber, close and natural",                    Chamber,   0.25f, 20,  1.5f, 0.50f, 1.10f, 0.55f, 0.75f, 0.30f, 0.60f, 0.90f, 180, 10000, 0.0f },
        { "Drum Room",        "Tight live room: glue for drums",                         Room,      0.20f,  0,  0.7f, 0.40f, 1.00f, 0.60f, 0.70f, 0.15f, 0.90f, 1.00f,  60, 14000, 0.0f },
        { "Small Room",       "Short ambience, makes dry recordings feel real",           Room,      0.18f,  0,  0.45f, 0.25f, 1.00f, 0.70f, 0.60f, 0.10f, 1.00f, 0.80f,  80, 15000, 0.0f },
        { "Dark Hall",        "Long, dark and wide: pads and cinematic",                  Hall,      0.35f, 30,  3.8f, 0.80f, 1.40f, 0.30f, 0.85f, 0.40f, 0.40f, 1.30f,  70,  6500, 0.0f },
        { "Cathedral",        "Huge stone space with a long pre-delay",                   Cathedral, 0.35f, 45,  6.0f, 0.90f, 1.25f, 0.45f, 0.90f, 0.45f, 0.45f, 1.20f,  60,  9000, 0.0f },
        { "Infinite Pad",     "Near-endless shimmering wash (try FREEZE)",                Cathedral, 0.50f, 20, 20.0f, 1.00f, 1.10f, 0.60f, 1.00f, 0.65f, 0.20f, 1.40f, 120, 11000, 0.0f },
        { "Trap 808 Safe",    "Space for a mix bus that never muddies the 808",          Hall,      0.22f, 35,  2.0f, 0.60f, 0.50f, 0.55f, 0.80f, 0.30f, 0.40f, 1.10f, 350,  9000, 0.45f },
        // the hardware legends (character emulations, see the manual)
        { "Random Hall '86",  "The swimmy 80s random hall: spin and wander, lush build",  Hall,      0.30f, 30,  2.8f, 0.75f, 1.30f, 0.50f, 0.85f, 0.55f, 0.35f, 1.20f,  90, 10000, 0.0f, Random, 0.9f, 0.35f },
        { "Vintage '76",      "The first digital reverb: dark, warm, chorused cushion",   Hall,      0.30f, 20,  2.2f, 0.60f, 1.20f, 0.40f, 0.75f, 0.55f, 0.25f, 1.00f, 100,  9000, 0.0f, Vintage, 0.7f, 0.1f },
        { "Modern Flagship",  "Ultra-dense, natural, true stereo: the modern reference",  Hall,      0.25f, 22,  2.4f, 0.70f, 1.15f, 0.50f, 0.95f, 0.20f, 0.55f, 1.00f,  80, 13000, 0.0f, Modern, 0.6f, 0.0f },
        { "Vintage Plate",    "Dark, grainy early-digital plate for vocals and snares",   Plate,     0.28f, 25,  1.8f, 0.50f, 1.00f, 0.45f, 0.80f, 0.50f, 0.00f, 1.00f, 180,  8500, 0.0f, Vintage, 0.8f, 0.0f },
        { "Synced Vocal 1/8", "Pre-delay locked to an 1/8 note: vocal stays in the pocket", Plate,   0.28f, 60,  1.7f, 0.50f, 1.00f, 0.55f, 0.85f, 0.30f, 0.00f, 1.00f, 250,  9500, 0.35f, Modern, 0.8f, 0.0f, 7 },
    };
    count = (int) (sizeof (table) / sizeof (table[0]));
    return table;
}

inline void applyPreset (const Preset& pr, Params& p)
{
    p.mode = pr.mode; p.mix = pr.mix; p.predelayMs = pr.predelayMs; p.decay = pr.decay; p.size = pr.size;
    p.lowMult = pr.lowMult; p.highMult = pr.highMult; p.diffusion = pr.diffusion; p.modulation = pr.modulation;
    p.early = pr.early; p.width = pr.width; p.lowCut = pr.lowCut; p.highCut = pr.highCut; p.duck = pr.duck; p.freeze = false;
    p.voicing = pr.voicing; p.modRate = pr.modRate; p.build = pr.build;
}
} // namespace halo
