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
- 64 factory patches across banks A-H, including SUPER SAW, SUPER SAW PAD, JUMP LEAD, REESE BASS and more
- Flat, non-skeuomorphic Jupiter-8 style editor (1960 x 780, resizable) with original arpeggio keycap colour sequence (yellow to dark wine, state via internal LEDs)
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

The engine follows the Jupiter-8 service-manual architecture (dual VCO -> HPF -> IR3109 4-pole OTA ladder VCF -> VCA, dual IR3R01 envelopes, LFO, arpeggiator), implemented as a topology/behaviour model with numerically equivalent approximations rather than a transistor-level netlist simulation. The filter feedback is always taken from the 4th stage (24 dB tap on stage 4, 12 dB tap on stage 2) with resonance compensation. Cutoff maps 20 Hz - 20.48 kHz; envelopes are 1 ms - 5 s (A) and 1 ms - 10 s (D/R); LFO is 0.05 - 40 Hz with 0 - 4 s delay.

## License

No license is provided; all rights reserved by the author unless stated otherwise.