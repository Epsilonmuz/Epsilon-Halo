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

| Area | What lives there |
|---|---|
| Top | Presets and SAVE (13) |
| Left | The Halo / Decay view (2), measured decay (24), the five spaces (1) |
| Right | Character (3) and the main four: DECAY, SIZE, PRE-DELAY, MIX, with tempo sync and FREEZE |
| Bottom | TONE (warm), MOTION (violet), STAGE (ice), and the help line (25) |

## Every control, with pictures

Each picture is cut from the plugin and the number matches the overview above. **Easy-use tricks:** hover any control and the help line at the bottom explains it; double-click any knob to reset it; drag the halo to shape the space; hold Shift while dragging for fine steps.

### The hero: the space you see

| Control | What it does |
|---|---|
| <img src="images/manual/controls/c01.png" width="520" alt="control 1"> | **1 · Space**<br>PLATE (bright, dense: vocals, snares), HALL (big, smooth: the all-rounder), CHAMBER (warm, close: keys, vocals), ROOM (short, real: drums), CATHEDRAL (huge, epic: pads, big moments). Switching crossfades over 30 ms, no clicks. |
| <img src="images/manual/controls/c02.png" width="480" alt="control 2"> | **2 · The Halo / Decay view**<br>**HALO** shows your reverb as light: the ring size follows SIZE, a dark gap in the middle opens with PRE-DELAY, and the rings fade exactly as fast as the bass (warm), mids (white) and treble (ice) really decay. Sparks are the early reflections; the halo shimmers with MOVEMENT and glows with your audio. **Drag it:** left/right = SIZE, up/down = DECAY (hold Shift for fine steps, double-click to reset). **DECAY** tab: the measured decay curves, with the -60 dB marks. |
| <img src="images/manual/controls/c24.png" width="520" alt="control 24"> | **24 · Measured decay**<br>bass, mids and treble decay times measured from Halo's own impulse response: what you really get, not a copy of the knob. |

### Character and the main four

| Control | What it does |
|---|---|
| <img src="images/manual/controls/c03.png" width="420" alt="control 3"> | **3 · Character (voicing)**<br>MODERN (clean, dense: the modern flagship), RANDOM (lush, swirling: the 80s random hall), VINTAGE (dark, '76: the first digital reverb). Works in every space. |
| <img src="images/manual/controls/c08.png" width="170" alt="control 8"> | **8 · DECAY**<br>how long the reverb rings (RT60 of the mids), 0.2-30 s. 0.5-1 s rooms and drums, 1.2-2.5 s vocals, 3 s+ halls and pads. |
| <img src="images/manual/controls/c05.png" width="260" alt="control 5"> | **5 · DECAY sync**<br>the tail dies away exactly over 1/4, 1/2, 1, 2, 4 or 8 bars at your song's tempo. The knob then shows the result, e.g. *1 bar = 2.67 s*. *Free* = use the knob. |
| <img src="images/manual/controls/c07.png" width="170" alt="control 7"> | **7 · SIZE**<br>how big the space is, 0-100 %. Small = close and tight, big = wide and far away. |
| <img src="images/manual/controls/c06.png" width="170" alt="control 6"> | **6 · PRE-DELAY**<br>a gap before the reverb starts, 0-500 ms. Keeps the dry sound clear: 10-30 ms drums, 30-80 ms vocals, 100 ms+ for an echo feel. |
| <img src="images/manual/controls/c04.png" width="260" alt="control 4"> | **4 · PRE sync**<br>locks pre-delay to a note: 1/64 to 1/2, dotted (D) and triplet (T). |
| <img src="images/manual/controls/c14.png" width="170" alt="control 14"> | **14 · MIX**<br>how much reverb you hear. 100 % on a send/return track, 15-35 % directly on a track. Below 50 % the dry stays at full level. |
| <img src="images/manual/controls/c15.png" width="220" alt="control 15"> | **15 · FREEZE**<br>holds the reverb forever (lossless) and lets no new sound in. Play a chord, press FREEZE, play over it. Press again to let go. |
| <img src="images/manual/controls/c13.png" width="520" alt="control 13"> | **13 · Presets**<br>arrows step through the 16 factory presets; the menu also lists yours. **SAVE** stores the current sound. Your presets live in `Documents/Epsilon Sounds/Halo Presets`. |

### TONE (warm knobs)

| Control | What it does |
|---|---|
| <img src="images/manual/controls/c16.png" width="140" alt="control 16"> | **16 · BASS**<br>how long the lows ring compared with DECAY, 0.25-2.5 ×. Below 1 = tight (808s: 0.5-0.8), above 1 = warm and big. |
| <img src="images/manual/controls/c17.png" width="140" alt="control 17"> | **17 · TREBLE**<br>how long the highs ring, 0.1-1.2 ×. 0.3-0.6 sounds natural; lower = darker. |
| <img src="images/manual/controls/c18.png" width="140" alt="control 18"> | **18 · LOW CUT**<br>removes lows from the reverb only, 20-1000 Hz. 200-350 Hz keeps kicks and 808s clean. |
| <img src="images/manual/controls/c19.png" width="140" alt="control 19"> | **19 · HIGH CUT**<br>removes highs from the reverb only, 1-20 kHz. Lower = darker and vintage, tames harsh S sounds. |

### MOTION (violet knobs)

| Control | What it does |
|---|---|
| <img src="images/manual/controls/c09.png" width="140" alt="control 9"> | **9 · BUILD**<br>the reverb swells in (up to 0.3 s) instead of starting at full level: words stay clear, then the space blooms. The *shape & spread* of the classic halls. |
| <img src="images/manual/controls/c10.png" width="140" alt="control 10"> | **10 · DIFFUSION**<br>how fast the echoes blur into a smooth wash. High = silky (vocals, pads), low = grainy and echoey (drums). On the halo: softer, wider rings. |
| <img src="images/manual/controls/c11.png" width="140" alt="control 11"> | **11 · MOVEMENT**<br>slow motion inside the tail (modulation). Lush, and no metallic ringing. In RANDOM it is the *wander*. |
| <img src="images/manual/controls/c12.png" width="140" alt="control 12"> | **12 · SPEED**<br>speed of the movement, 0.05-5 Hz. 0.3-1 Hz natural, 2-5 Hz shimmer and chorus. In RANDOM it is the *spin*. |

### STAGE (ice knobs)

| Control | What it does |
|---|---|
| <img src="images/manual/controls/c20.png" width="140" alt="control 20"> | **20 · EARLY**<br>the first bounces off the walls, which tell your ear how big the room is (not in PLATE). |
| <img src="images/manual/controls/c21.png" width="140" alt="control 21"> | **21 · WIDTH**<br>stereo width of the reverb: 0 = mono, 100 = natural, 150 = extra wide. Folds to mono cleanly. |
| <img src="images/manual/controls/c22.png" width="140" alt="control 22"> | **22 · DUCK**<br>the reverb steps back while you sing or rap and blooms in the gaps. 40-80 % for busy vocals. |
| <img src="images/manual/controls/c23.png" width="140" alt="control 23"> | **23 · OUTPUT**<br>final level, -18 to +6 dB. |

### The help line

| Control | What it does |
|---|---|
| <img src="images/manual/controls/c25.png" width="720" alt="control 25"> | **25 · Help line and status**<br>explains whatever your mouse is over, in plain words. On the right: the tempo Halo is syncing to, latency (always 0) and the version. |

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

**VINTAGE recipe** – preset *Vintage '76*, or HALL + VINTAGE; DECAY 1.5-3 s; PRE-DELAY 0/20/40/60 ms; TREBLE 0.35-0.5, HIGH CUT 8-10 kHz; MOVEMENT 50-60 %, SPEED 0.6-0.9 Hz. VINTAGE band-limits to ~10 kHz, stores the tail as 12-bit with dither (only while signal plays), adds gentle converter drive and deeper chorus.

**RANDOM recipe** – preset *Random Hall '86*, or HALL + RANDOM; DECAY 2-3.5 s, SIZE 70-85 %, BASS 1.2-1.4; MOVEMENT (wander) 45-65 %, SPEED (spin) 0.7-1.2 Hz; BUILD 25-45 %. Every delay line drifts on its own smoothed random path, so nothing repeats.

**MODERN recipe** – preset *Modern Flagship*, or HALL/CHAMBER + MODERN; DIFFUSION 90-100 %, MOVEMENT 15-25 %; TREBLE 0.45-0.55, EARLY 50-60 %, HIGH CUT 12-14 kHz. Two extra diffusion stages, true-stereo input, modulation under half.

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
| Sung vocal / R&B | PLATE or HALL, VINTAGE | 1/8 | 1/2-1 bar | BUILD 30 %, TREBLE 0.45, MOVEMENT 40 % |
| Reggaeton vocal | PLATE, MODERN | 1/16 | 1/2 | DUCK 50 %, WIDTH 120 % |
| Snare / clap | PLATE or ROOM | 1/32 | 1/4-1/2 | DIFFUSION 70 %, EARLY 60 %, LOW CUT 250 Hz |
| Drum bus | ROOM, MODERN | 0-10 ms | 0.5-0.8 s | MIX 10-15 % insert, BASS 0.6 |
| Piano / keys | CHAMBER or HALL, RANDOM | 20-40 ms | 1.8-3 s | MOVEMENT 50 %, BUILD 25 % |
| Pads | CATHEDRAL, RANDOM | 1/8 D | 4-8 bars | MOVEMENT 60 %, SPEED 0.5 Hz, WIDTH 140 % |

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
