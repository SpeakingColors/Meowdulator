# Meowdulator

<img src="docs/wordmark.svg" width="520" alt="Meowdulator">

A free, open source six operator synthesizer by Studio 87, for Linux, Windows and macOS (VST3 and standalone).

![Meowdulator](docs/screenshot.png)

- Six operators, each with twelve modes: FM, Ring, Filter, Filter FM, Fold, Comb, Crush, Drive, Phaser, EQ, Echo, Shaper
- 33 waves, wave bend, ratio or fixed pitch, six stage envelope with loop, velocity, keyboard scaling with a centre key and envelope key tracking per operator
- Patch map: draw any routing you like, loops included. 41 ready made algorithms (the first one is plain: six oscillators, no FM), the 32 DX7 and Dexed numbers, opsix 33 to 40, the 8 TX81Z numbers, and your own. Right click any ready made one to make your own from it; the ready made ones never change
- Imports .syx banks of the DX7 family and Dexed, of the four operator family (TX81Z, DX11, DX21, DX27, DX100), opsix programs (.op6program, .op6lib) and DX7 V presets (.dx7x). Drop the files on the window
- Scenes: sixteen sounds per project, switched by automation without a click
- Piano roll for your own melodies, accents and slides for acid lines
- MPE (per finger bend, pressure and slide), noticed by itself
- Eleven filter types (a squelchy diode ladder and a talking vowel filter among them), three more envelopes, three LFOs, 12 slot matrix, four macros that already do something useful on every factory sound (bite, length, colour, space)
- Arpeggiator plus 16 step sequencer with four motion lanes
- Steps hold up to six notes, with a chord drawing tool
- FX chain: drive trio, 8 band EQ trio (EQ, dynamics and saturation per band, with analyzer, scope and stereo view), opto, two motion slots with nine effects, five delays, nine reverbs plus dual shimmer and Lexicat, upward squeeze, MultiPaw multiband compressor and limiter, final limiter. Every effect has a light to switch it, its own preset list (102 in all) and room for your own
- Master Out with a clean safety limiter that leaves the sound untouched until a peak would go over
- Tuning: equal, six historic and just ones, your own, or a twelve note .scl file
- Right click any knob to modulate it, press Play for one of 14 melodies while you tweak (right click Play to choose)
- 219 sounds, dice with choices, undo, import and export

[Play it in the browser](https://speakingcolors.github.io/Meowdulator/play.html), read the [manual](docs/Meowdulator-manual.pdf).

## Build
`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build`

The engine (`core/`) and the window (`ui/`) are plain C++ and are shared by the plugin (`src/`) and the web page (`web/`), so both always look and sound the same.
Checks: `tools/stress.cpp`, `tools/features.cpp`, `tools/alias.cpp`, `tools/level.cpp`.

The level and rate tables used to read DX7 files come from Google's music-synthesizer-for-android (Apache License 2.0). The TX81Z wave shapes are drawn after its manual and the ratio table follows the one shared by Edisyn and other open editors.

## Logo
The Studio 87 cat head is an original design of its author. All rights reserved: it is not part of the open source licence. If you fork this project, please use a logo of your own.

Not affiliated with or endorsed by Yamaha, KORG, Arturia or the Dexed project; their names only say which files can be read.

Licence: AGPL-3.0-or-later. Lettering: Barlow Condensed (SIL OFL). Collects nothing, never goes online.
