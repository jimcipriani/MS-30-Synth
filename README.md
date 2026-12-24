# MS-30 Synth

An open source, semi-modular, monophonic synthesizer: a plugin, a browser version, and a draft design for building it in hardware.

![MS-30 Synth panel, top view (3D render)](docs/images/panel-top.jpg)

36 knobs, 35 patch points (15 inputs, 20 outputs), 37 keys, a touch strip and a small screen.

## What works today

| Part | Folder | State |
|---|---|---|
| Plugin (VST3, AU, standalone) | [`plugin/`](plugin/) | Builds on macOS, Windows and Linux. Sound engine tests pass on macOS and Linux. **Not yet tried in a music app.** AU is macOS only. |
| Browser synth | [`web/`](web/) | Works. Open `web/index.html`. |
| Main circuit board, rev C | [`hardware/main-board/`](hardware/main-board/) | **Draft. Never built or powered. No engineer review.** |
| Enclosure, keys and knobs | [`hardware/enclosure/`](hardware/enclosure/) | 3D model and export files. **Never manufactured.** |
| 3D renders | [`render/`](render/) | Blender scripts. |
| Firmware | none | **Not written.** The board does nothing without it. |
| Key board and touch sensor | none | **Not designed.** |

So you can use the software now, but you cannot yet build a working instrument from this repository. [`docs/ROADMAP.md`](docs/ROADMAP.md) lists what is missing and is a good place to start contributing.

## Quick start

**Browser:** download the repository (Code > Download ZIP) and open `web/index.html`. Nothing to install.

**Ready-built plugin:** sign in to GitHub, open the [Actions](../../actions) tab, pick the latest successful build and download the file for your system. These builds are not signed, so macOS and Windows will probably warn you or block them. Building it yourself, below, usually avoids that.

**Plugin on macOS:**

    xcode-select --install
    brew install cmake
    cd plugin && bash build-mac.command

**Plugin on Linux or Windows:** see [`plugin/README.md`](plugin/README.md).

## Documentation

- [Architecture](docs/ARCHITECTURE.md): how the pieces fit together
- [Roadmap and known gaps](docs/ROADMAP.md)
- [Contributing and forking](CONTRIBUTING.md)
- [Third-party material](THIRD_PARTY.md)
- [Changelog](CHANGELOG.md)

## Licences

| What | Licence |
|---|---|
| Software: `plugin/`, `web/`, `render/*.py`, scripts under `hardware/` | [AGPL-3.0-or-later](LICENSES/AGPL-3.0-or-later.txt) |
| Hardware design: `hardware/` (other than scripts) and `render/meshes/` | [CERN-OHL-S-2.0](LICENSES/CERN-OHL-S-2.0.txt) |
| Documentation and images | [CC-BY-SA-4.0](LICENSES/CC-BY-SA-4.0.txt) |

All three ask people who share a changed version to share their source under the same terms. Third-party items keep their own licences.

## Safety

This is an unreviewed hardware design. Have someone qualified check the circuit and the mechanical design before you order or power anything.

## Trademarks

MS-30 Synth is an independent project, inspired by classic semi-modular synthesizers. It is not affiliated with or endorsed by Korg or any other maker. Other names belong to their owners. VST is a trademark of Steinberg Media Technologies GmbH.
