# JUPITER-8

Circuit-informed 8-voice polyphonic synthesizer modeled after the Roland Jupiter-8, built as a VST3 instrument with JUCE.

Designed and developed by **Seater Saturn**.

![UI](assets/jp8_ui.png)

## Features

- 8-voice polyphony with 2 VCOs per voice (PolyBLEP oscillators, 2x oversampled DSP)
- IR3109-style 4-pole OTA ladder VCF, switchable 24 / 12 dB per octave
- Dual IR3R01-style ADSR envelopes, LFO with delay, HPF, VCA, source mix, cross mod, sync, PWM
- Assign modes: SOLO, UNISON, POLY-1, POLY-2; key hold and portamento
- Arpeggiator with 4 range caps and 4 modes (UP, DOWN, U/D, RND)
- 64 original Roland Jupiter-8 factory patches (banks 1-8, 11-88), with names and control positions from the Factory Patch Sheets
- Hardware-style Jupiter-8 editor (1960 x 900, resizable) with the original three-part architecture: a wide upper audio/modulation module matrix, a strong independent middle control strip, and the keybed with its left-hand performance block
- Upper matrix follows the original signal flow: MASTER -> LFO -> VCO MODULATOR -> VCO-1 -> VCO-2 -> HPF -> VCF -> VCA -> ENV-1 / ENV-2, using small silkscreen labels next to each control, spun silver-cap knurled knobs, and graphite multi-position paddle levers with detent ticks
- VCO-1 / VCO-2 use dedicated 16' / 8' / 4' / 2' range levers, waveform levers with wave symbols, VCO-2 Fine Tune knob, Sync and Low Freq levers, Source Mix knob; VCO MODULATOR has LFO / ENV knobs, routing levers, PWM and Cross Mod
- VCF is built around IR3109-style hierarchy: large Cutoff, Resonance, mid-size Env Amount, aux LFO Mod / KYBD knobs and discrete Slope (24 / 12 dB) and Env select levers; VCA level and both ADSR envelopes use four independent knobs each, with separate KBD Follow / Polarity levers
- Middle control strip concentrates the colour keycaps: ARPEGGIO range (yellow to deep orange) and mode (orange-red to dark wine) keys plus Rate knob; ASSIGN MODE (cream SOLO / UNISON / POLY-1 / POLY-2, HOLD, PORTA) and Portamento Time knob; PATCH MEMORY red 7-segment display, MANUAL / WRITE, 1-8 program caps and A-H yellow-to-orange bank caps; VOICE block with 8 red LEDs, patch name, level meter, PHONES / MAIN OUT 6.35 mm jacks and pilot light
- Keyboard-left performance block: four LFO modulation mini faders (VCO / VCF / VCA / PWM, linked to the same parameters as the upper knobs), Portamento Time knob + ON lever, and rubberised BEND / MOD levers
- On-screen keyboard uses warm ivory naturals and deep brown-black sharps; notes light from MIDI input with brightness following ENV-2 level and hue driven by the LFO
- Full parameter state / patch persistence via VST3 state

## Build (Windows)

Requirements: CMake >= 3.22, MSVC 2022, Ninja, JUCE 8 source tree.

```bat
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release ^
      -DJUCE_DIR=D:/path/to/JUCE ^
      -DCMAKE_MAKE_PROGRAM=ninja
cmake --build build --target Jp8Plugin_VST3
```

The built plugin is at `build/Jp8Plugin_artefacts/Release/VST3/Jp8Plugin.vst3`.

Additional targets:

| Target | Purpose |
| --- | --- |
| `Jp8Plugin_VST3` | VST3 instrument |
| `jp8_tests` | Offline DSP tests and demo renders |
| `Jp8Shot` | Offscreen UI snapshot tool (`Jp8Shot.exe <outdir>`) |
| `Jp8HostTest` | Loads the built VST3 through JUCE's VST3 host and renders test notes / smoke-tests all 64 patches |
| `Jp8MiniHost` | Minimal GUI host: opens the real editor in a window and can save a window capture (`Jp8MiniHost.exe <plugin.vst3> --out shot.png --seconds 5`) |

## Project layout

```
Source/Dsp/     Engine, parameters, factory presets
Source/Plugin/  VST3 processor and custom editor
Tools/          Tests, UI snapshot tool, VST3 host tests and minimal GUI host
assets/         UI screenshots
```

## DSP notes

The engine follows the Jupiter-8 service-manual architecture (dual VCO -> HPF -> IR3109 4-pole OTA ladder VCF -> VCA, dual IR3R01 envelopes, LFO, arpeggiator). It is a topology-level model, not a transistor-level netlist simulation; however the time constants, pole frequencies and gain ratios below are taken directly from component values on the Module Board OPH124 schematic of the Roland JP-8 Service Notes (2nd ed., sheets 15-16):

| Block | Schematic components | Use in DSP |
| --- | --- | --- |
| VCO-1 / VCO-2 | C4A / C21A = .001 uF timing; C6A / C23A = 1000 pF; C7A / C24A = 10 pF + C8A / C25A = 15 pF trims | Integrator scaling C6A/C4A = C23A/C21A = 1.0; HF tracking term 25 pF / 1000 pF |
| VCF (IC27A IR3109) | C47A/C48A/C50A/C49A = 2400 pF x4; R146A..R155A = 68 k; 560 R degeneration | RC unit pole 1/(2*pi*68k*2400pF) = 975.3 Hz anchors the cutoff map (48 RC units below to 21 above = 20.3 Hz .. 20.48 kHz); stage coefficient g = 1 - exp(-bias/(R*C*sr)) |
| HPF (26A + TR19A) | C42A = .022 uF; R130A = 100 k; VR10 = 10 k | Cutoff 1/(2*pi*R_eff*C42A), 72.3 Hz .. 723 Hz, 1-pole TPT |
| ENV (IR3R01) | C58A = 3.3 nF; R212A = 82 k (A); R213A / R214A = 150 k (D/R); charge factor ln(1.15/0.15) = 2.037 | Attack 0.55 ms .. 5 s; decay/release 1.01 ms .. 10 s |
| VCA (TL458 28A/29A) | R165A = 100 k feedback / R161A = 100 k input; VR18A = 47 kB linear LEVEL | Gain ratio 1.0; linear level taper |

The filter feedback is always taken from the 4th stage (24 dB tap on stage 4, 12 dB tap on stage 2) with resonance bass compensation; the resonance loop-gain maximum (4.85) remains a calibrated behavioral constant because the schematic does not contain the IR3109 OTA gm(Iabc) curve. HF compensation capacitors C43A (10 pF on R141A 150 k, 106 kHz) and C53A (15 pF on R165A 100 k, 106 kHz) sit above the 2x oversampled Nyquist and are not separately simulated. LFO is 0.05 - 40 Hz with 0 - 4 s delay. The on-screen keyboard reads a lock-free meter written once per audio block: per-note ENV-2 level controls key brightness, LFO output sweeps the key hue across the full colour wheel.

## License

No license is provided; all rights reserved by the author unless stated otherwise.