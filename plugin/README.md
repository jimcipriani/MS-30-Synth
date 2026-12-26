# MS-30 Synth plugin

A JUCE plugin around a dependency-free C++17 sound engine. Version 1.0.0.

## Requirements
- CMake 3.22 or newer
- A C++17 compiler: Xcode command line tools (macOS), Visual Studio 2022 (Windows) or GCC/Clang (Linux)
- Git and an internet connection for the first build, which downloads JUCE 8.0.15

## macOS
    bash build-mac.command

Builds a universal VST3, AU and standalone app, and copies both plugins into your user plug-in folders.

## Linux (Debian or Ubuntu package names)
    sudo apt install build-essential cmake git libasound2-dev libx11-dev libxext-dev libxrandr-dev libxinerama-dev libxcursor-dev libfreetype-dev libfontconfig1-dev
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release -j 4

## Windows (builds; not yet tried in a music app)
    cmake -S . -B build
    cmake --build build --config Release

Results are in `build/MS30_artefacts/Release/`. To use a JUCE copy you already have, add `-DJUCE_DIR=/path/to/JUCE`.

## Tests
Engine only, no JUCE needed:

    g++ -O3 -std=c++17 test/test_engine.cpp -o engine_test && ./engine_test demo.wav

VST3 host test, after building the plugin (needs a JUCE checkout):

    cmake -S test/host -B build/host -DJUCE_DIR=$PWD/build/_deps/juce-src -DCMAKE_BUILD_TYPE=Release
    cmake --build build/host --config Release
    build/host/host_artefacts/Release/host "$PWD/build/MS30_artefacts/Release/VST3/MS-30 Synth.vst3"

## Using it
- Drag a knob up or right to turn it. Shift for fine control, double click to reset, scroll also works.
- Drag from one patch point to another, or click both. Cables run from an output (light) to an input (dark). Click a cable to remove it.
- The keyboard shows three octaves. "Keys start at" moves it; MIDI notes outside it still play.
- Drag the corner to resize.
- MIDI: notes, velocity, pitch bend, mod wheel (vibrato at the LFO rate), sustain pedal, CC16 for the touch strip.
- EXT IN can take your music app's sidechain. The "Sidechain follower" sound is silent without one.
- The built-in sounds are the plugin's programs, grouped as Classic, Techno, House, Tech House, EDM, Trance, Drum & Bass and Dubstep. Your own sounds are saved with your project or as host presets.
- Picking a built-in sound also sets sub, drive, drift, sync, legato and LFO tempo sync. The wobbles follow your project's tempo.

## Layout
- `engine/ms30_engine.h`: the sound
- `src/`: JUCE processor, editor and panel positions (`panel_data.h`, in mm)
- `assets/`: panel picture, icons and the Barlow typeface
- `test/`: engine checks and a small VST3 host

## If you fork it
Change `COMPANY_NAME`, `BUNDLE_ID`, `PLUGIN_MANUFACTURER_CODE`, `PLUGIN_CODE` and `PRODUCT_NAME` in `CMakeLists.txt`, so music apps do not confuse your build with this one.

The panel is a rendered picture. If you move a control, render `assets/face.jpg` again (see `../render/README.md`) and update `src/panel_data.h`.
