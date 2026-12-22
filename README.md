# Meowdulator

A free, open source six operator synthesizer by Studio 87, for Linux, Windows and macOS (VST3 and standalone).

![Meowdulator](docs/screenshot.png)

- Six operators, each with nine modes: FM, Ring, Filter, Filter FM, Fold, Comb, Crush, Drive, Phaser
- 18 waves, wave bend, ratio or fixed pitch, six stage envelope with loop, velocity and key scale per operator
- Patch map: draw any routing you like, loops included, or start from 40 templates
- Nine filter types, three more envelopes, three LFOs, 12 slot matrix, four macros
- Arpeggiator plus 16 step sequencer with four motion lanes
- Steps hold up to six notes, with a chord drawing tool
- FX chain: drive trio, 8 band EQ trio (EQ, dynamics and saturation per band, with analyzer, scope and stereo view), opto, two motion slots with nine effects, five delays, nine reverbs plus dual shimmer and Lexicat, upward squeeze, MultiPaw multiband compressor and limiter, final limiter
- Right click any knob to modulate it, press Play to hear a riff while you tweak
- 98 sounds, dice with choices, undo, import and export

[Play it in the browser](https://speakingcolors.github.io/Meowdulator/play.html), read the [manual](docs/Meowdulator-manual.pdf).

## Build
`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build`

The engine (`core/`) and the window (`ui/`) are plain C++ and are shared by the plugin (`src/`) and the web page (`web/`), so both always look and sound the same.
Checks: `tools/stress.cpp`, `tools/alias.cpp`, `tools/level.cpp`.

Licence: AGPL-3.0-or-later. Lettering: Barlow Condensed (SIL OFL). Collects nothing, never goes online.
