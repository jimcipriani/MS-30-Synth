# Renders

Blender scripts that build the scene from the meshes in `meshes/`. Tested with Blender 5.1 used as a Python module (`pip install bpy==5.1.0`, Python 3.13).

    python3 build_v6.py                          # builds out/MS-30.blend
    python3 top.py 100 80 out/top.png            # size %, samples, output: straight top view
    python3 skin.py 2400 80 out/face.png         # width, samples, output: plugin panel picture
    python3 icon.py face 1024 200 out/icon.png   # knob|face|small, pixels, samples, output

With a desktop Blender, use `blender --background --python build_v6.py`. For the other scripts put `--` before their arguments and change their `sys.argv` handling to match; that path has not been tested.

The scripts render on the processor (`top.py`, `skin.py`) and can take many minutes. `skin.py` output is saved as JPEG to `../plugin/assets/face.jpg`.

The meshes are exported snapshots. Changing `../hardware/enclosure/source/` does not update them; only knob angles are read from `main.asm`.
