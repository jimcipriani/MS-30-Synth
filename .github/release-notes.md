First release of the MS-30 Synth plugin: a semi-modular, one-note synth with 45 built-in sounds.

**Downloads**
- macOS (Apple Silicon and Intel, macOS 11 or later): VST3, AU and standalone app
- Windows: VST3 and standalone app
- Linux: VST3 and standalone app

**Install on a Mac**
1. Unzip.
2. Copy `VST3/MS-30 Synth.vst3` to `~/Library/Audio/Plug-Ins/VST3/`
3. Copy `AU/MS-30 Synth.component` to `~/Library/Audio/Plug-Ins/Components/`
4. These builds are not notarized by Apple, so macOS blocks them until you clear the download flag. In Terminal:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"MS-30 Synth.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"MS-30 Synth.component"
```

For the standalone app, run the same command on `MS-30 Synth.app`.

**Install on Windows**
Copy the `MS-30 Synth.vst3` folder to `C:\Program Files\Common Files\VST3\`. The files are not code signed, so Windows may warn before running the app.

**Install on Linux**
Copy `MS-30 Synth.vst3` to `~/.vst3/`.

Source for these builds is this tag. Licence: AGPL-3.0-or-later (see LICENSE and THIRD_PARTY.md).
