# Contributing and forking

1. Fork the repository on GitHub and clone your fork.
2. Make a branch for your change.
3. Run the tests for what you touched:
   - Engine: see `plugin/README.md`
   - Browser synth: `python3 web/build.py`, then the scripts in `web/test/`
   - Board: `hardware/main-board/scripts/test_circuit.py your_board.kicad_pcb`, run from the folder holding `meta.json` (`build/`)
4. Open a pull request saying what changed and how you checked it.

Please say plainly what is untested, especially for hardware. A report that a part did or did not fit is very useful.

Contributions are accepted under the licence of the folder they go in (see the README). Only add material you have the right to share. Do not add code, presets, samples or artwork from commercial products.

Forks: keep the licence files and credit, and if you distribute your own plugin, change its identifiers (see `plugin/README.md`) and preferably its name.
