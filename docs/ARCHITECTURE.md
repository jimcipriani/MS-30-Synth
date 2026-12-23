# Architecture

    web/dsp.js  <- first engine (JavaScript)
         | ported and extended
         v
    plugin/engine/ms30_engine.h  <- C++17, no dependencies
         |                  \
    plugin/src (JUCE)        firmware for the Daisy Seed (not written)

    hardware/enclosure -> render/meshes -> render/*.py -> plugin/assets/face.jpg
    hardware/main-board (knob and jack positions match the enclosure)

## Signal path
Two oscillators and a mixer feed a high-pass filter, then a low-pass filter, then the amplifier. Two envelopes, an LFO, noise, sample and hold and an external signal processor can be patched to the other inputs.

## Positions
The panel uses millimetres with the origin at the centre, x to the right and y toward the back. `plugin/src/panel_data.h`, `hardware/main-board/scripts/gen.py` and the enclosure model each hold their own copy of the positions. If you move a control, change all three and render the panel picture again.

## Firmware
Sharing `ms30_engine.h` with the board is the plan, but it uses double precision and has not been measured on the Daisy. Expect to slim it.
