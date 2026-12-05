# EPSILON HALO

**Studio reverb.** Five spaces (PLATE, HALL, CHAMBER, ROOM and CATHEDRAL) built from the published designs behind the classic studio reverbs, and tuned by measurement, not guesswork. The hero display is the **Decay Landscape**: Halo renders its own impulse response in the background and shows the real decay of the bass, mids and treble, with the measured RT60 of each.

![Epsilon Halo](docs/images/plugin.png)

## 📖 The manual: every button, with pictures

**[Open the illustrated manual](https://epsilonmuz.github.io/Epsilon-Halo/manual.html)** (website) · [read it here on GitHub](docs/MANUAL.md) · **[test Halo in your browser](https://epsilonmuz.github.io/Epsilon-Halo/)**

[![Every control numbered 1 to 25](docs/images/manual/halo_overview_annotated.png)](docs/MANUAL.md)

| Put it in time with your song | One reverb on a send, the pro way |
|---|---|
| ![Tempo sync](docs/images/manual/tempo.png) | ![Send and return](docs/images/manual/send.png) |

The manual covers all 25 controls, how to get the EMT 250, Lexicon 480L Random Hall and Bricasti M7 sound, tempo-sync math with a BPM table, step-by-step setup for FL Studio, Ableton, Logic, Studio One, Cubase and Reaper, recipes for rap / R&B / reggaeton vocals, drums, keys and pads, and troubleshooting.

| | |
|---|---|
| **Try it in your browser** | **https://epsilonmuz.github.io/Epsilon-Halo/** (the plugin's own C++ engine, compiled to WebAssembly) |
| **Mac installer** | [Epsilon-Halo-macOS-Installer.pkg](https://github.com/Epsilonmuz/Epsilon-Halo/releases/latest/download/Epsilon-Halo-macOS-Installer.pkg): VST3 + AU + app, put in the right folders |
| **Windows** | [Epsilon-Halo-Windows.zip](https://github.com/Epsilonmuz/Epsilon-Halo/releases/latest/download/Epsilon-Halo-Windows.zip): double-click `Install Epsilon Halo.bat` |
| **Projucer project** | [Epsilon-Halo-Projucer.zip](https://github.com/Epsilonmuz/Epsilon-Halo/releases/latest/download/Epsilon-Halo-Projucer.zip): unzip, double-click `EpsilonHalo.jucer` (JUCE 9.0.5 inside) |
| **Manual** | [docs/MANUAL.md](docs/MANUAL.md): every control, the three voicings, tempo sync, FL Studio / Ableton / Logic / Studio One / Cubase / Reaper setup, recipes |

## The spaces

| Mode | Engine |
|---|---|
| **PLATE** | the figure-8 "tank" published by Jon Dattorro (J. AES 1997), the structure behind the classic studio plates: four input diffusers, two cross-fed branches with modulated allpasses, decay diffusion and 3-band damping, and seven-tap stereo outputs |
| **HALL / CHAMBER / ROOM / CATHEDRAL** | a 16-line feedback delay network: Hadamard (orthogonal, lossless) mixing, line lengths spread per space and kept coprime, per-line 3-band decay matched to each line's length, smooth incommensurate modulation on every line, input diffusion, plus 20-tap cross-coupled early reflections |

* **3-band decay:** BASS and TREBLE set how long the lows and highs ring relative to DECAY (complementary 12 dB/oct split inside the loop).
* **FREEZE** makes the loop mathematically lossless (unity gains, exact integer reads): the tail holds forever and you play over it.
* **DUCK** pulls the tail down while the dry signal plays, so a vocal stays clear and the space blooms in the gaps.
* **Zero latency**; mix 0 is bit-exact dry; mono-in / stereo-out supported.

## Voicings: the most expensive reverbs

| Voicing | Character emulated | What it does |
|---|---|---|
| **MODERN** | Bricasti M7-style modern flagship | two extra diffusers, true-stereo input, low modulation: dense and still |
| **RANDOM** | Lexicon 480L Random Hall | every line drifts on its own smoothed random walk (MOVEMENT = wander, SPEED = spin); BUILD = shape/spread |
| **VINTAGE** | EMT 250 | ~10 kHz band limit, 12-bit dithered tail word (only while signal plays), converter drive, deeper chorus |

Character emulations from published research and known behaviour, not copies of the original firmware.

## In time with your project

**PRE sync** locks pre-delay to 1/64 ... 1/2 (dotted and triplet); **DECAY sync** makes the tail fall 60 dB over 1/4 to 8 bars, from the host tempo (90 BPM, 1 bar measures 2.67 s in the lab test).

## Measured, not guessed

`Tests/EngineTests.cpp` renders real impulse responses in every mode and measures them:

| Measurement | Result |
|---|---|
| RT60 per band (Schroeder integration, T30) vs settings | within about 10 % in all five modes (bass 1.5x, mid 1x, treble 0.4x of DECAY) |
| DECAY 0.6 s / 8 s | measures 0.62 s / 8.7 s |
| Echo density 250 ms in (Abel & Huang, 1.0 = fully diffuse) | 0.77-1.05 |
| IACC (left/right correlation), 80 ms-1 s | 0.03-0.06, almost fully decorrelated |
| Tail ringing (98th-percentile peak over a 1/3-octave average) | about 6-7 dB, no metallic modes |
| FREEZE over 4 s | within 0.3 dB |
| CPU, stereo 48 kHz | 1.5 % (plate) to 3.7 % (cathedral) |

Plus processor tests (layouts, presets, user presets, state, three sample rates, editor) and a headless-Chrome lab test that checks the measured landscape follows DECAY in every mode, renders keep the tail, and uploads play.

## Presets

Halo Hall · Vocal Plate · Rap Vocal Duck · Snare Plate · Vocal Chamber · Drum Room · Small Room · Dark Hall · Cathedral · Infinite Pad · Trap 808 Safe · Random Hall '86 · Vintage '76 · Modern Flagship · Vintage Plate · Synced Vocal 1/8. Your own presets save to `Documents/Epsilon Sounds/Halo Presets`.

## Layout

```
Source/HaloEngine.h       the engine (plain C++17, no JUCE): pre-delay, ER, plate / FDN, width, EQ, duck, mix
Source/dsp/ReverbParts.h  delay lines, allpasses, 3-band decay, early reflections, plate tank, 16-line FDN
Source/DecayMeasure.h     impulse-response measurement (bands, Schroeder curves, RT60), shared with the lab
Source/DecayAnalyzer.h    runs the measurement on a background thread for the Decay Landscape
Source/Plugin*            JUCE processor and editor (Epsilon signature controls, Halo colourway)
web/                      browser lab: halo.wasm in an AudioWorklet
Tests/                    acoustic measurements + processor tests
```

© Epsilon Sounds
