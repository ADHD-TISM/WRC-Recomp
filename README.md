# WRC: World Rally Championship — PC recompilation

<a href="https://recomplauncher.com/game/wrc-recomp"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

> **Early work in progress, but playable.** Rallies, stages and time trials
> play from start to finish, with sound, saves and the game's own menus.
> Install it with [RecompLauncher](https://recomplauncher.com) from the
> [latest release](https://github.com/ADHD-TISM/WRC-Recomp/releases), or build
> it yourself from source. Some parts are not checked yet (see below); if the
> game reaches code that was not translated, it stops with a message.

A native Windows build of **WRC: World Rally Championship** (PlayStation 2,
USA, SLUS-20419). The game's own program is translated to C and compiled for
the PC. It is not an emulator: the game code runs natively, and a small runtime
stands in for the PS2 hardware. Graphics run on your GPU through OpenGL or
Vulkan.

## How to play

1. Get [RecompLauncher](https://recomplauncher.com) and add this game from
   [its catalog page](https://recomplauncher.com/game/wrc-recomp), or from
   the [latest release](https://github.com/ADHD-TISM/WRC-Recomp/releases) (Settings > Bring Your
   Games > Pick a Folder, with the release zip unpacked).
2. Pick your own disc image: **WRC: World Rally Championship, USA (SLUS-20419), version 1.00**, as an
   `.iso`, or a `.chd` that RecompLauncher turns into an `.iso` beside it. A copy that matches the
   Redump dump is marked verified.
3. Run the setup step with the download box ticked. It downloads the C compiler and this project's
   source (about 190 MB) and builds the game in about a minute.
4. Press Play. Settings are on the game's page and in the in-game menu (Esc).

**No game data is included.** You need your own copy of the game. The build
reads the code from your disc and generates the C sources on your PC.

## What works

Checked by hand and with scripted runs (an autopilot drives the stages):

- Boot, logos, intro movie and the menus, with music and sound.
- Single rally: Monte Carlo, Sweden, Portugal and Spain (the rallies a save
  has opened) load and drive; all 5 Monte Carlo stages in a row, with results,
  replays and the stage map between them.
- World Rally Championship: 60 stages in a row, driven by the autopilot.
- Time trial: stages finish, with results, record name entry and saved
  records.
- Memory card saves (files next to the game), written safely, with the last 3
  copies of the card kept.
- Keyboard and gamepads (Xbox, PlayStation, Switch and others, through SDL 3),
  with vibration, a dead zone setting and button remapping; two players in split
  screen, on 2 pads or with player 1 on the keyboard. See "Gamepads" below.
- 60 fps in real time on the stages tried, on a fast PC; resolution up to
  8x (it starts at 2x; "Match screen" picks what a wide or large screen needs, 7x at most), with menus and HUD at PS2 or 3D resolution; six picture filters (FSR 1
  and FXAA among them), 16:9, 21:9 and 32:9 widescreen (the HUD keeps its shape, with
  the race HUD in the middle or at the screen edges; menus and videos at 4:3), windowed or full screen, V-Sync.
- Sharper videos: the turning cars, the intro and the map flights at twice the lines ("Videos: Original" turns it off).
- An in-game settings menu (Esc, or Select+Start on a pad), with an fps counter to switch on.
- A screenshot key, F9: the picture as the window shows it, saved in the
  `screenshots` folder in the game folder, where `wrc.log` is.
- RecompLauncher: setup and play from the launcher, its settings page, Close Game,
  Big Picture mode (the game starts full screen there), and a disc check
  against Redump.
- Game folders and disc image names with any letters (Windows 10 version
  1903 or later).

Not checked yet: a whole championship played by hand, the 10 rallies a fresh
save keeps locked, and long play on other PCs and GPUs.

Known: the intro movie's sound can glitch briefly; moving or resizing the
window in the first seconds can cause short sound gaps.

The FXAA picture filter smooths jagged edges at low 3D resolution. It also
softens small text, so it is off unless you choose it.

## HD textures (experimental)

The game can save its textures and draw larger ones in their place. Both
settings go in `wrc.ini` in the game's folder.

1. Set `texture_dump = 1` and play. Every different texture the game draws is
   written once to `textures\dump`. Some look upside down; that is how the game
   keeps them.
2. Make a larger copy of a picture, 2, 4 or 8 times the width and height, and
   put it in `textures\pack` under the same file name. Keep its transparency.
3. Start the game. `texture_pack = 1` (the default) draws your picture.
   `texture_memory` limits the memory for them (MB, default 1024).

To make the larger pictures with a model, get
[Real-ESRGAN ncnn Vulkan](https://github.com/xinntao/Real-ESRGAN/releases/tag/v0.2.5.0) (BSD 3-Clause; not part of
this project) and run, with Python 3, the tool the setup step put in the game's data folder (the folder RecompLauncher
keeps the game in; it holds `game` and `wrcrecomp`):

```
python -I "<data folder>\wrcrecomp\tools\hdpack.py" "<data folder>\game" --upscaler "<path>\realesrgan-ncnn-vulkan.exe"
```

Without a Python of your own, use the one in the launcher's folder: `"<launcher folder>\python\python.exe"`.

It adds the original grain back, keeps tiles without seams, and leaves the pictures listed in `textures\keep.txt`
(one hash a line) to a plain enlargement.

The textures are the game's art: keep them on your own PC and do not share
them. There is no ready-made pack.

## Gamepads

PlayStation pads (DualShock 4, DualSense) should work but are untested; please
report. Switch pads are untested too. Use the
[controller report](https://github.com/ADHD-TISM/WRC-Recomp/issues/new?template=controller-report.yml)
and attach `wrc.log` ("Open log folder" in the Esc menu).

The menus name buttons as PlayStation does, by their place on the pad: on an
Xbox pad, Cross is A, Circle is B, Square is X, Triangle is Y and Select is
Back.

The setup puts `SDL3.dll` next to the game. Without it (a build by hand, or a
failed download), only Xbox-style (XInput) pads work.

If a pad acts wrong when launched from Steam, turn off Steam Input for the game.

## Requirements

- Windows 10 or 11, 64-bit.
- A GPU with Vulkan 1.2 or OpenGL 3.3.
- Your own disc image of **WRC: World Rally Championship, USA (SLUS-20419),
  version 1.00**, as an `.iso`. Other regions are not supported.
- To build from source yourself: an MSYS2 or Git Bash shell, `clang` (with
  `windres`) and Python 3. RecompLauncher's setup downloads its own compiler.

## RecompLauncher

[RecompLauncher](https://recomplauncher.com) installs the game from a release
of this project (`recomplauncher.json` at the top of this repository describes
it). A release holds no compiled program of ours: it is the official Windows
embeddable Python (signed by the Python Software Foundation; its `pythonw.exe`
is named after the game) and the launcher script `launcher/ps2launcher.py`.
Its setup step:

1. downloads, with your consent, the llvm-mingw C compiler and this project's
   source at the release's version (about 190 MB, kept in the game's folder);
2. reads the game code from your `.iso` and translates it (EE, the EVO_OPT4
   sound driver and the VU1 programs, rebuilt from your disc with
   `wrcrecomp/vu_recipe.json`);
3. builds `wrc.exe` (about a minute on a fast PC).

Play then starts the game from your `.iso`; its settings are RecompLauncher's
settings page and the in-game menu (Esc). The program is generic: everything
about this game is in `launcher/game.json`. To check it:
`python -I launcher/test_ps2launcher.py`. To make a release zip:
`PY_EMBED_ZIP=<python.org's python-3.12.8-embed-amd64.zip> sh launcher/release.sh v0.x.y`
(the tag must be pushed first; `launcher/mkrelease.py` checks every file of
that zip).

## Build

Keep everything in one folder: this repository, your `.iso` and the
extracted `disc\` folder next to `wrcrecomp\`.

1. Extract your disc:
   `python -I wrcrecomp/tools/isoextract.py "SLUS-20419 (1.00).iso" disc`
2. Translate the game program:
   `sh wrcrecomp/regen.sh` (again after every update of the source)
3. Translate the sound driver:
   `cd wrcrecomp && python -I tools/recomp_iop.py ../disc/WRC/IRX/EVO_OPT4.IRX evo_opt4 80000 gen_iop`
4. Build:
   `sh wrcrecomp/build.sh`
5. Run:
   `wrcrecomp/build/wrc.exe disc`

Without recorded VU1 programs (`gen_vu/`), VU1 code is interpreted, which is
slower. `wrcrecomp/NOTES.md` explains how to record and translate them.

Settings live in `disc\wrc.ini` (for example `renderer = vulkan`).

## Project notes

`wrcrecomp/NOTES.md` holds the working notes: what differs from the other PS2
recomps, what was fixed and how it was checked, and what is still open.
`wrcrecomp/docs/modern-port-status.md` lists what a finished PC port still
needs.

## Legal

This project contains no game code, art, sound or data. WRC: World Rally
Championship is a trademark of its owners. This project is not affiliated
with or endorsed by them.

The FSR 1 picture filter is AMD FidelityFX Super Resolution 1.0 (MIT licence,
`wrcrecomp/runtime/fsr/`). The Vulkan headers in `wrcrecomp/runtime/vulkan/`
are from Khronos (Apache-2.0 or MIT).

This project's own code is under the MIT licence (`LICENSE`). Third-party
licence texts are in `wrcrecomp/THIRD_PARTY_LICENSES.txt`.
