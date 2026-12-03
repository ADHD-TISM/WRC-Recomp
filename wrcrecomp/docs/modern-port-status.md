# Modern port status

Where the WRC: World Rally Championship recomp stands against `docs/modern-port-checklist.md` (the checklist shared
by all the recomps). Section numbers match the checklist. Status as of 2026-12-03 (work in progress, not released),
from `NOTES.md` and a search of `runtime/`. "Not found" means a search did not find it, not that it is proven absent.

| Mark | Meaning |
|------|---------|
| Done | Built and checked. |
| Partial | Some of the section exists. The "Missing" column lists the rest. |
| None | Not started, or not found. |

## P0

| # | Section | Status | Have | Missing |
|---|---------|--------|------|---------|
| 1 | Settings menu | Partial | Overlay menu (`menu.c`): widescreen, picture shape, filter, fullscreen, vsync, 3D resolution, volume, gamepad, vibration, player 2, a remap page (Back, Reset to defaults, one row per PS2 control), Exit; works on Vulkan | Undo / Reset on the main page; performance page |
| 2 | Graphics API | Partial | OpenGL and a Vulkan back end (`gs_vk.c`, `renderer = vulkan`) | Vulkan checked as the default; NVIDIA and Intel checks |
| 3 | Display and window | Partial | Windowed, borderless fullscreen, vsync, `frame_limit` | Exclusive fullscreen, monitor picker by name, VRR and HDR not checked |
| 4 | Resolution scaling | Partial | Internal resolution 1x to 4x, nearest or smooth (area filter) enlarging | 8x, FSR 1, separate 2D scaling |
| 5 | Widescreen | None | A 16:9 picture option | No 3D hook yet (`main.c`: "widescreen will go here"); Hor+ hook, then 21:9 and 32:9 |
| 9 | Save files | Partial | Save created and read on the host memory card | Atomic writes and 3 backups not found; saves under the user profile |
| 10 | Controllers | Partial | Keyboard, XInput pads, player 2, rumble, key bindings and pad remapping (`padmap`) | SDL pads (PlayStation, Switch); stick deadzone; hot-plug check |
| 11 | Optimizations | Partial | Stages drive at full 60 fps in real time; VU1 code recompiled | Frame-time graph; 99th percentile |
| 14 | Disc handling | None | Runs from the extracted disc folder | Reading `.bin`/`.cue`, `.iso`, `.chd` directly; serial and hash checks |
| 15 | Logging and crashes | Partial | A log file (`main.c`) | Minidump and crash dialog; "Open log folder" |
| 16 | Regression tests | Partial | `--turbo`, `PAD_SCRIPT`, screenshot dumps | A golden-image compare tool; a frame-time check |
| 17 | Config versioning | None | — | A version line, migration with a backup, clamping on load |
| 18 | Licences | None | — | A `LICENSE` file, a third-party list, an About page |

## P1 and P2

| # | Section | Status | Have | Missing |
|---|---------|--------|------|---------|
| 6 | Anti-aliasing | Partial | Supersampling through 3D resolution | FXAA, SMAA, MSAA |
| 12 | Audio | Partial | Master volume | Music and effects volumes, device picker |
| 13 | Quality-of-life | Partial | `skip_intro` on or off, clean Exit | `skip_intro = after_first` (P0 in the checklist); a screenshot key |
| 19 | Packaging and updates | None | "Play WRC.lnk" in the game folder | A launcher that builds from the disc, RecompLauncher support, a release zip. The user's word (2026-11-29): only once the game fully works |
| 20 | Linux and Steam Deck | None | — | A Linux build |
| 29 | Platform integration | None | — | Achievements |
| 7, 8, 21–28 | ReShade, RT, latency, patch database, textures, localization, mods, photo mode, frame generation, online | None | — | — |

## Work list

In this order. The game itself comes first: it is not yet checked from start to finish.

0. Put the project under git (it has no repository yet), so work can be tracked and reviewed.
1. Play coverage (medium): every rally and stage, championship mode, saves by hand.
2. Disc handling (14): read the disc image directly instead of an extracted folder, with serial and hash checks.
3. Crash reports (15) and config versioning (17).
4. Memory card safety (9): temp file and rename, 3 backups.
5. Widescreen (5, large): camera hook, then 21:9 and 32:9.
6. Controls (10): SDL pads and deadzone.
7. `skip_intro = after_first` (13).
8. Launcher, RecompLauncher support and a release (19), once the game fully works.
