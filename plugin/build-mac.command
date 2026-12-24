#!/bin/bash
# Builds MS-30 Synth on a Mac (VST3, AU and standalone app) and installs the plugins for your user.
set -e
cd "$(dirname "$0")"
xcode-select -p >/dev/null 2>&1 || { echo "Install Apple's command line tools first:  xcode-select --install"; exit 1; }
command -v cmake >/dev/null 2>&1 || { echo "Install CMake first:  brew install cmake   (or download it from cmake.org)"; exit 1; }
echo "Configuring (the first run downloads JUCE)..."
cmake -S . -B build-mac -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
echo "Building (several minutes)..."
cmake --build build-mac --config Release -j "$(sysctl -n hw.ncpu)"
OUT="build-mac/MS30_artefacts/Release"
mkdir -p "$HOME/Library/Audio/Plug-Ins/VST3" "$HOME/Library/Audio/Plug-Ins/Components"
ditto "$OUT/VST3/MS-30 Synth.vst3" "$HOME/Library/Audio/Plug-Ins/VST3/MS-30 Synth.vst3"
ditto "$OUT/AU/MS-30 Synth.component" "$HOME/Library/Audio/Plug-Ins/Components/MS-30 Synth.component"
echo
echo "Done. Rescan plugins in your music app. Standalone app: $OUT/Standalone/MS-30 Synth.app"
