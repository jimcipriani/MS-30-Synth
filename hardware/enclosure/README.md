# Enclosure, keys and knobs

**Never manufactured. Have someone qualified check the design before you order parts.**

A 500 x 293.75 mm one-piece synth and keyboard. The case is milled from 6061 aluminum, the base is laser cut from 2.5 mm sheet, and an SLS nylon tray insulates the boards. A printed nylon case is the cheaper way to test fit first.

## Files
- `source/`: parametric model in Partdown, a text CAD format. `main.asm` is the full assembly (dark unit plus a natural aluminum copy), `natural_unit.asm` the copy, and `build_it.tab` the assembly steps, tools and extra shopping list (readable JSON).
- `export/ms30_assembly.step.zip`: STEP of the whole assembly. Use this in FreeCAD, Fusion or another CAD tool.
- `export/panel_cut.svg`, `export/base_plate.dxf`: laser cut base.
- `export/printed_parts.3mf`: the printable parts laid out.

The exports do not include everything a shop needs: countersinks in the base, thread callouts, tolerances and finishes are in the assembly steps, not in the files. There are no drawings.

## Editing
`source/` is what the exports were made from. It opens in the 3D Builds tool it was written with; if you do not use that, edit the STEP in your own CAD program.

## Open items
- Key return springs are not in the model.
- The key board and touch sensor are not designed.
- At this size, ask the machine shop about travel, warping and anodizing tank size first.
- The case needs one solid ground connection to the circuit.

Licence: CERN-OHL-S-2.0.
