# Epsilon Halo: manual (v1.0)

## Quick start (FL Studio)

1. Install with the Mac installer or the Windows `Install Epsilon Halo.bat`, then in FL: *Options > Manage plugins > Find installed plugins*.
2. **The pro way:** put Halo on its own mixer track, set **MIX to 100 %**, and send vocals, snares and so on to it. One space for the whole song.
3. **Quick way:** put it right on a track's insert and use MIX at 15-35 %.
4. Pick a preset, then adjust **DECAY** until the tail ends before the next phrase.

## The screen

* **Mode buttons:** PLATE, HALL, CHAMBER, ROOM, CATHEDRAL. Switching fades the old tail out (no clicks).
* **Decay Landscape:** the measured decay of your current settings. The orange line is the bass, white the mids and blue the treble. Spikes at the top left are the early reflections, and the marks on the floor are where each band reaches -60 dB (RT60). It glows with the live tail.
* **Measured decay (RT60):** the same measurement as numbers.

## Controls

| Control | What it does | Tip |
|---|---|---|
| PRE-DELAY | gap before the reverb starts | 20-60 ms keeps vocals clear and in front |
| SIZE | how big the space is | big size + short decay = a large but dry-sounding room |
| DECAY | how long the mids ring (RT60) | the landscape shows the measured result |
| DIFFUSION | how fast echoes blur into a wash | lower = grainier and more "echoey" |
| MODULATION | slow motion in the tail | keeps it lush; lower for pure, static spaces |
| MIX | dry / wet | 100 % on a send track |
| FREEZE | holds the tail forever (no new sound gets in) | freeze a chord, then play over it |
| BASS / TREBLE | decay of lows / highs as a multiple of DECAY | BASS below 1 keeps the low end tight; TREBLE 0.3-0.6 sounds natural |
| EARLY | early reflections (first bounces) | high for drums and rooms; not used by PLATE |
| WIDTH | stereo width of the tail | 100 = natural, 150 = extra wide |
| LOW CUT / HIGH CUT | EQ on the reverb only | LOW CUT 200-350 Hz keeps 808s and kicks clean |
| DUCK | the tail ducks while the dry signal plays | rap and fast vocals: 50-80 % |
| OUTPUT | output level | |

## Recipes

* **Rap vocal:** *Rap Vocal Duck*. Big space that never smears the words.
* **Sung vocal:** *Vocal Plate* on a send, MIX 100 %, PRE-DELAY 40 ms, LOW CUT 250 Hz.
* **Snare / clap:** *Snare Plate*, DECAY 0.9-1.4 s.
* **Drums glue:** *Drum Room* at low mix on the drum bus.
* **Pads / intros:** *Infinite Pad*, hit FREEZE on a chord and play a melody over it.
* **Never muddy the 808:** *Trap 808 Safe*, or any preset with LOW CUT at 300 Hz and BASS at 0.5.

## Under the hood

PLATE: Dattorro figure-8 tank (J. AES 45(9), 1997). The other modes use a 16-line FDN with Hadamard mixing, coprime line lengths, per-line 3-band decay (complementary 12 dB/oct split) matched to each line's length, smooth modulation on every line, input diffusion, and 20-tap cross-coupled early reflections. FREEZE is mathematically lossless. Zero latency.
