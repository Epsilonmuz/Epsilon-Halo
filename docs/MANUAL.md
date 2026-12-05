# Epsilon Halo: The Manual

Epsilon Halo is a studio reverb with five spaces (PLATE, HALL, CHAMBER, ROOM, CATHEDRAL) and three voicings that capture the character of the most expensive reverbs ever built. It also shows you, measured, how long its tail really rings in the bass, mids and treble.

- **Measured, not guessed.** The Decay Landscape renders Halo's own impulse response and draws the real decay.
- **Three hardware voicings.** MODERN (the dense modern flagship), RANDOM (the swimmy 80s random hall), VINTAGE (the dark, chorused first digital reverb).
- **Locks to your tempo.** Pre-delay and decay follow your project's BPM.
- **Zero latency.** At MIX 0 the signal is bit-for-bit untouched.

## Install

| System | What to do |
|---|---|
| Mac | Run `Epsilon-Halo-macOS-Installer.pkg` (VST3, AU and app). |
| Windows | Unzip `Epsilon-Halo-Windows.zip`, double-click `Install Epsilon Halo.bat`. |
| Build it yourself | Unzip `Epsilon-Halo-Projucer.zip`, double-click `EpsilonHalo.jucer`, build in Xcode or Visual Studio. JUCE 9.0.5 is inside. |

Then rescan plugins (FL Studio: *Options > Manage plugins > Find installed plugins*).

## The 30-second start

1. Make a return (send) track, put Halo on it, set **MIX 100 %**.
2. Send your vocal or snare to it, about 25 %.
3. Preset: **Vocal Plate** for singing, **Rap Vocal Duck** for rap, **Halo Hall** for everything else.
4. Turn **DECAY** until the tail fades before the next phrase, or set **DECAY sync** to 1/2 or 1 bar.
5. **LOW CUT** 200-300 Hz.

## The screen at a glance

![Every control numbered](images/manual/halo_overview_annotated.png)

| Area | Numbers |
|---|---|
| The space (top left) | 1-2 |
| The shape of the tail (bottom left) | 3-12 |
| Mix and tone (right) | 13-24 |
| Status line | 25 |

## Every control, with pictures

Each picture is cut from the plugin; the number matches the overview above.

### The space

| Control | What it does |
|---|---|
| <img src="images/manual/controls/c01.png" width="520" alt="Mode"> | **1 · Mode**<br>PLATE (bright, dense, no early reflections), HALL (big, smooth), CHAMBER (warm, close), ROOM (short, strong first bounces), CATHEDRAL (huge, sparse). Switching crossfades over 30 ms. |
| <img src="images/manual/controls/c02.png" width="480" alt="Decay Landscape"> | **2 · Decay Landscape**<br>the measured decay of your settings: orange = bass, white = mids, blue = treble. Spikes at top left are the early reflections; floor marks show where each band reaches -60 dB. Orange far longer than white = muddy low end, lower BASS. |

### The shape of the tail

| Control | What it does |
|---|---|
| <img src="images/manual/controls/c03.png" width="300" alt="Voicing"> | **3 · Voicing**<br>MODERN / RANDOM / VINTAGE (see below). Works in every mode. |
| <img src="images/manual/controls/c04.png" width="300" alt="PRE sync"> | **4 · PRE sync**<br>locks pre-delay to 1/64 … 1/2, dotted (D) and triplet (T). *Free* uses the knob. |
| <img src="images/manual/controls/c05.png" width="300" alt="DECAY sync"> | **5 · DECAY sync**<br>tail falls 60 dB over 1/4, 1/2, 1, 2, 4 or 8 bars. |
| <img src="images/manual/controls/c06.png" width="150" alt="PRE-DELAY"> | **6 · PRE-DELAY**<br>(0-500 ms): 10-30 ms drums, 30-80 ms vocals, 100 ms+ echo-like. |
| <img src="images/manual/controls/c07.png" width="150" alt="SIZE"> | **7 · SIZE**<br>(0-100 %): spacing of echoes and reflections. |
| <img src="images/manual/controls/c08.png" width="150" alt="DECAY"> | **8 · DECAY**<br>(0.2-30 s): mid RT60. 0.4-1 s rooms/drums, 1.2-2.5 s vocals, 2.5-6 s halls/pads, 10 s+ washes. |
| <img src="images/manual/controls/c09.png" width="150" alt="BUILD"> | **9 · BUILD**<br>(0-100 %): shape & spread: the tail swells in over up to 0.3 s. |
| <img src="images/manual/controls/c10.png" width="150" alt="DIFFUSION"> | **10 · DIFFUSION**<br>(0-100 %): how fast echoes blur into a wash. |
| <img src="images/manual/controls/c11.png" width="150" alt="MODULATION"> | **11 · MODULATION**<br>(0-100 %): motion in the tail; *wander* in RANDOM. |
| <img src="images/manual/controls/c12.png" width="150" alt="MOD RATE"> | **12 · MOD RATE**<br>(0.05-5 Hz): speed; *spin* in RANDOM. 0.3-1 Hz natural, 2-5 Hz shimmer. |

### Mix and tone

| Control | What it does |
|---|---|
| <img src="images/manual/controls/c13.png" width="360" alt="Preset bar"> | **13 · Preset bar**<br>factory and user presets, save, delete, show folder (`Documents/Epsilon Sounds/Halo Presets`). |
| <img src="images/manual/controls/c14.png" width="150" alt="MIX"> | **14 · MIX**<br>100 % on a send; 15-35 % on an insert. Dry stays full below 50 %. |
| <img src="images/manual/controls/c15.png" width="300" alt="FREEZE"> | **15 · FREEZE**<br>lossless infinite hold, no new input. Press again to release. |
| <img src="images/manual/controls/c16.png" width="150" alt="BASS"> | **16 · BASS**<br>(0.25-2.5 ×): bass decay relative to DECAY. 0.5-0.8 for big 808s. |
| <img src="images/manual/controls/c17.png" width="150" alt="TREBLE"> | **17 · TREBLE**<br>(0.1-1.2 ×): treble decay. 0.3-0.6 sounds natural. |
| <img src="images/manual/controls/c18.png" width="150" alt="EARLY"> | **18 · EARLY**<br>(0-100 %): early reflection level (not used by PLATE). |
| <img src="images/manual/controls/c19.png" width="150" alt="WIDTH"> | **19 · WIDTH**<br>(0-150 %): stereo width of the tail. |
| <img src="images/manual/controls/c20.png" width="150" alt="LOW CUT"> | **20 · LOW CUT**<br>(20-1000 Hz): tail only. 150-350 Hz keeps kick and 808 clean. |
| <img src="images/manual/controls/c21.png" width="150" alt="HIGH CUT"> | **21 · HIGH CUT**<br>(1-20 kHz): tail only. Lower = darker, tames sibilance. |
| <img src="images/manual/controls/c22.png" width="150" alt="DUCK"> | **22 · DUCK**<br>(0-100 %): tail ducks under the dry. 40-80 % on rap. |
| <img src="images/manual/controls/c23.png" width="150" alt="OUTPUT"> | **23 · OUTPUT**<br>(-18 to +6 dB). |
| <img src="images/manual/controls/c24.png" width="360" alt="Measured RT60"> | **24 · Measured RT60**<br>bass/mid/treble decay measured from the impulse response. |
| <img src="images/manual/controls/c25.png" width="360" alt="Status line"> | **25 · Status line**<br>mode, decay, pre-delay, latency (0), host BPM, voicing, FROZEN. |

## Signal flow

![Signal flow](images/manual/flow.png)

Pre-delay → Build (4 rising taps) → Early reflections (20 taps) → Late tail (Dattorro plate tank, or 16-line Hadamard FDN with per-line 3-band decay) → Voicing → Width → Low/High cut → Duck → Mix & output. The dry never passes through the reverb path.

## Emulating the most expensive reverbs

These are character emulations built from published research and the units' known behaviour; the hardware algorithms were never published.

| Hardware | Character | Halo voicing |
|---|---|---|
| EMT 250 (1976, $20,000 new, ~250 made) | First commercial digital reverb: dark, lush, gently modulated, 12-bit converters | VINTAGE |
| Lexicon 480L Random Hall (1986) | Spin and Wander randomise the delays so no colorations build up; Shape and Spread set the build | RANDOM |
| Bricasti M7 (2007) | True stereo, algorithmic, extremely dense and natural | MODERN |

**VINTAGE recipe** – preset *Vintage '76*, or HALL + VINTAGE; DECAY 1.5-3 s; PRE-DELAY 0/20/40/60 ms; TREBLE 0.35-0.5, HIGH CUT 8-10 kHz; MOD 50-60 %, RATE 0.6-0.9 Hz. VINTAGE band-limits to ~10 kHz, stores the tail as 12-bit with dither (only while signal plays), adds gentle converter drive and deeper chorus.

**RANDOM recipe** – preset *Random Hall '86*, or HALL + RANDOM; DECAY 2-3.5 s, SIZE 70-85 %, BASS 1.2-1.4; MOD (wander) 45-65 %, RATE (spin) 0.7-1.2 Hz; BUILD 25-45 %. Every delay line drifts on its own smoothed random path, so nothing repeats.

**MODERN recipe** – preset *Modern Flagship*, or HALL/CHAMBER + MODERN; DIFFUSION 90-100 %, MOD 15-25 %; TREBLE 0.45-0.55, EARLY 50-60 %, HIGH CUT 12-14 kHz. Two extra diffusion stages, true-stereo input, modulation under half.

## Putting the reverb in time

![Pre-delay and decay in time](images/manual/tempo.png)

Set **PRE sync** and **DECAY sync**; Halo reads the host tempo (playing or stopped; 120 BPM if none). Pre-delay: 1/32-1/64 drums, 1/16-1/8 vocals. Decay: 1/4 busy parts, 1/2-1 bar snares and vocals, 2-8 bars pads.

one beat (ms) = 60000 / BPM · dotted × 1.5 · triplet × 2/3 · 1 bar of 4/4 = 4 beats

| BPM | 1/32 | 1/16 | 1/8 T | 1/8 | 1/8 D | 1/4 | 1/2 | 1 bar |
|---|---|---|---|---|---|---|---|---|
| 70 | 107 ms | 214 ms | 286 ms | 429 ms | 643 ms | 857 ms | 1714 ms | 3.43 s |
| 80 | 94 ms | 188 ms | 250 ms | 375 ms | 562 ms | 750 ms | 1500 ms | 3.00 s |
| 90 | 83 ms | 167 ms | 222 ms | 333 ms | 500 ms | 667 ms | 1333 ms | 2.67 s |
| 100 | 75 ms | 150 ms | 200 ms | 300 ms | 450 ms | 600 ms | 1200 ms | 2.40 s |
| 120 | 62 ms | 125 ms | 167 ms | 250 ms | 375 ms | 500 ms | 1000 ms | 2.00 s |
| 140 | 54 ms | 107 ms | 143 ms | 214 ms | 321 ms | 429 ms | 857 ms | 1.71 s |
| 150 | 50 ms | 100 ms | 133 ms | 200 ms | 300 ms | 400 ms | 800 ms | 1.60 s |
| 160 | 47 ms | 94 ms | 125 ms | 188 ms | 281 ms | 375 ms | 750 ms | 1.50 s |

Half-time trap/drill at 140-150: use the 70-75 row and double the note value. To clear before the next downbeat, pick a decay one step shorter than the gap. If a long tail fights the vocal, raise DUCK instead of shortening.

## DAW setup

![Send and return](images/manual/send.png)

One Halo on a return at MIX 100 %, post-fader sends from the tracks.

- **FL Studio** – Mixer (F9), empty insert named *Reverb*, Halo in its FX slot at MIX 100 %. Select the vocal insert, click the routing arrow on *Reverb* to create a send, turn the send knob (~25 %). Or put Halo on the vocal insert at MIX 15-35 %.
- **Ableton Live** – Halo on Return A at MIX 100 %; turn up Send A. Second space on Return B.
- **Logic Pro** – Send slot → Bus → Aux; Halo (AU) on the Aux at MIX 100 %.
- **Studio One** – drag Halo to a channel's Sends to make an FX Channel.
- **Cubase** – Project > Add Track > FX Channel, choose Halo, enable sends.
- **Reaper** – new track with Halo at MIX 100 %; drag route buttons to it.
- **Pro Tools** – needs AAX, not shipped yet; use the standalone app.

## Recipes

![The five spaces](images/manual/spaces.png)

| Source | Mode, voicing | Pre | Decay | Key moves |
|---|---|---|---|---|
| Rap vocal | PLATE, MODERN | 1/16 | 1/4-1/2 | DUCK 60-80 %, LOW CUT 300 Hz, HIGH CUT 9 kHz |
| Sung vocal / R&B | PLATE or HALL, VINTAGE | 1/8 | 1/2-1 bar | BUILD 30 %, TREBLE 0.45, MOD 40 % |
| Reggaeton vocal | PLATE, MODERN | 1/16 | 1/2 | DUCK 50 %, WIDTH 120 % |
| Snare / clap | PLATE or ROOM | 1/32 | 1/4-1/2 | DIFFUSION 70 %, EARLY 60 %, LOW CUT 250 Hz |
| Drum bus | ROOM, MODERN | 0-10 ms | 0.5-0.8 s | MIX 10-15 % insert, BASS 0.6 |
| Piano / keys | CHAMBER or HALL, RANDOM | 20-40 ms | 1.8-3 s | MOD 50 %, BUILD 25 % |
| Pads | CATHEDRAL, RANDOM | 1/8 D | 4-8 bars | MOD 60 %, RATE 0.5 Hz, WIDTH 140 % |

Tricks: BUILD 80-100 % + 1/8 pre + 1 bar decay for a reverse-swell feel · FREEZE a chord for a pad · automate a send throw on the last word with 1-bar decay · darker = further back · two sends (short ROOM + long HALL) · sidechain the return to the kick · save a template with Halo on a return.

Mistakes: MIX under 100 % on a send · no LOW CUT · decay longer than the gap between phrases.

## Troubleshooting

| Problem | Fix |
|---|---|
| Not in the DAW | Rescan; reinstall; check `C:\Program Files\Common Files\VST3`. |
| Sync wrong | Check project tempo; status line shows the BPM Halo sees. |
| Muddy | LOW CUT 250-400 Hz, BASS below 1. |
| Harsh | HIGH CUT 7-9 kHz, TREBLE 0.3-0.4, or VINTAGE. |
| Washed-out vocal | More PRE-DELAY or DUCK, shorter DECAY. |
| Phasey | MIX 100 % on a send. |

## Lab and under the hood

The browser Lab (https://epsilonmuz.github.io/Epsilon-Halo/) runs the same engine compiled to WebAssembly. Engines: Dattorro plate tank; 16-line FDN with Hadamard mixing and coprime lengths; 4-point Hermite interpolation; per-line complementary 3-band decay. Measured: CPU 1.5-3.7 %, RT60 within ~10 % per band, IACC 0.02-0.06, freeze within 0.3 dB, zero latency.
