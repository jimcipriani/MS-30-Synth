# Browser synth

Open `index.html`. It is one self-contained page, apart from two fonts loaded from Google Fonts (it falls back to system fonts offline).

- `dsp.js`: the synth engine in JavaScript
- `ui.js`: panel, patching, keyboard and saved sounds
- `head.html`: styles and markup
- `build.py`: joins the three into `index.html`. Run it after any edit: `python3 build.py`
- `test/`: `node test/dsp.test.mjs` prints filter, oscillator and random-patch measurements; `node test/sounds.test.mjs` prints levels for the starter sounds. Read the output; these do not report pass or fail.

`index.html` can be hosted as it is, for example with GitHub Pages.

This is a separate implementation from the C++ engine in `../plugin/engine/`, which has since gained features (MIDI, sync, sub oscillator, a different filter). They do not sound identical.
