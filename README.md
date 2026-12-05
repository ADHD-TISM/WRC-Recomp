# WRC: World Rally Championship — PC recompilation

> **Very early work in progress. Not playable as a game yet.**
> There is no release yet. You build it yourself from source, or with the
> RecompLauncher program described below once a release is out.
> Expect crashes, wrong graphics, missing sound and untranslated code.
> Most testing so far used scripted input, not a person playing.

A native Windows build of **WRC: World Rally Championship** (PlayStation 2,
USA, SLUS-20419). The game's own program is translated to C and compiled for
the PC. It is not an emulator: the game code runs natively, and a small runtime
stands in for the PS2 hardware. Graphics run on your GPU through OpenGL or
Vulkan.

**No game data is included.** You need your own copy of the game. The build
reads the code from your disc and generates the C sources on your PC.

## What works

Checked so far, mostly headless with scripted input:

- Boot, logos, intro movie and the main menu, with music and movie sound.
- World Rally Championship, Single rally and Time trial reach Monte Carlo
  stage 1, and the car drives.
- Memory card saves (stored as files next to the game).
- Keyboard and Xbox-style gamepads, with button remapping.
- 60 fps on the stage tried, on a fast PC.
- An in-game settings menu (Esc).

Not tested: the other rallies and stages, finishing a stage or a rally,
replays, multiplayer, and long play by hand. If the game reaches code that
was not translated, it stops with a message.

## Requirements

- Windows 10 or 11, 64-bit.
- A GPU with OpenGL 3.3, or Vulkan 1.2.
- An MSYS2 or Git Bash shell, `clang`, and Python 3.
- Your own disc image of **WRC: World Rally Championship, USA (SLUS-20419),
  version 1.00**, as an `.iso`. Other regions are not supported.

## RecompLauncher

[RecompLauncher](https://recomplauncher.com) can install the game from a
release of this project (`recomplauncher.json` at the top of this repository
describes it). Its setup step runs the release's program, which:

1. downloads, with your consent, the llvm-mingw C compiler, a small Python and
   this project's source at the release's version (about 200 MB, kept in the
   game's folder);
2. reads the game code from your `.iso` and translates it (EE, the EVO_OPT4
   sound driver and the VU1 programs, rebuilt from your disc with
   `wrcrecomp/vu_recipe.json`);
3. builds `wrc.exe` (about a minute on a fast PC).

Play then starts the game from your `.iso`; its settings are RecompLauncher's
settings page and the in-game menu (Esc). The program is generic: everything
about this game is in `launcher/game.json`. To check it:
`python -I launcher/test_ps2launcher.py`. To make a release zip:
`sh launcher/release.sh v0.x.y` (the tag must be pushed first).

## Build

Keep everything in one folder: this repository, your `.iso` and the
extracted `disc\` folder next to `wrcrecomp\`.

1. Extract your disc:
   `python -I wrcrecomp/tools/isoextract.py "SLUS-20419 (1.00).iso" disc`
2. Translate the game program:
   `sh wrcrecomp/regen.sh`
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
