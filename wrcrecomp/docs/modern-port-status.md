# Modern port status

Where the WRC: World Rally Championship recomp stands against `docs/modern-port-checklist.md` (the checklist shared
by all the recomps). Section numbers match the checklist. Status as of 2026-12-12: release v0.1.6 plus the commits
after it (not released). From `NOTES.md`, `runtime/` and `launcher/`. "Not found" means a search did not find it,
not that it is proven absent. A section is done only when every acceptance item in the checklist passes; most items
have not been run.

| Mark | Meaning |
|------|---------|
| Done | Built and checked. |
| Partial | Some of the section exists. The "Missing" column lists the rest. |
| None | Not started, or not found. |

## P0

| # | Section | Status | Have | Missing |
|---|---------|--------|------|---------|
| 1 | Settings menu | Partial | Overlay menu (`menu.c`): widescreen, picture shape, filter, fullscreen, vsync, 3D resolution, volume, gamepad, vibration, player 2, a remap page, Exit; works on OpenGL and Vulkan | Apply / Revert on every page; mouse use; Saves and Performance pages |
| 2 | Graphics API | Partial | Vulkan (the default in the released builds) and OpenGL; pipeline cache on disk with warm-up | NVIDIA and Intel checks; alt-tab / hot-plug counts |
| 3 | Display and window | Partial | Windowed, borderless fullscreen, vsync, `frame_limit`, full screen from Big Picture | Exclusive fullscreen; monitor picker by name; VRR and HDR not checked |
| 4 | Resolution scaling | Partial | Internal resolution 1x to 8x and match screen; filters: smooth, nearest, bilinear, sharp bilinear, FSR 1, FXAA; menus and HUD at PS2 resolution or at the 3D resolution (`layers_2d`; always the latter for the HUD of wide pictures); no seams seen at 2x, 4x, 8x in menu and race pictures | 4x full screen at 3440x1440 on a quiet PC (2026-12-12, two runs each, stage part): OpenGL 0 and 0 late pictures, Vulkan 0 and 3, Vulkan with `NO_VSYNC=1` 0 and 0. The earlier 25 late did not repeat: no code change |
| 5 | Widescreen | Partial | 16:9 through the game's own option; 21:9 and 32:9 at the two camera setters (pictures of stage 1); race HUD in the middle or at the screen edges | Culling while driving, replays, split screen; results screens not looked at; FOV slider |
| 9 | Save files | Partial | Card folders on the host; staged writes, undo of deletes, the newest 3 card backups; one game per card | A folder under the user profile (saves are in `game\memcard`); import and export of card images; checked in the game's own save flow by hand |
| 10 | Controllers | Partial | Keyboard; SDL 3 pads (PlayStation, Switch and others) with XInput as fallback; player 2, rumble, remapping (`padmap`), dead zone setting | A check with real pads; pause on unplug; glyphs |
| 11 | Optimizations | Partial | Full 60 fps in real time on stages; VU1 code recompiled; EE, VU and graphics threads | Frame-time graph; 99th percentile record; 4x at 3440x1440 is near 60, not strictly |
| 13 | Skip intro (the P0 item) | Partial | `skip_intro` = `after_first` (default) / `always` / `never`; tested with a test settings file | The logos still show; not tried by hand |
| 14 | Disc handling | Partial | `.iso` and `.bin` read by the launcher; `.chd` through RecompLauncher's plain copy (not released); serial check; Redump dump listed in the manifest | A hash check in our own launcher; its own `.chd` and `.bin`/`.cue` reading; a distinct message for a modified dump |
| 15 | Logging and crashes | Partial | 10 logs (`wrc.log`, `wrc_prev.log`, `wrc_2.log` to `wrc_9.log`); minidump and crash dialog; "Open log folder" in the menu | Log levels; "Copy log"; user names stripped |
| 16 | Regression tests | Partial | `--turbo`, `PAD_SCRIPT`, autopilot, 17-shot reference route, `VU_CHECK` | A replay per level or mode; a frame-time gate |
| 17 | Config versioning | Partial | Version line, a backup before adding it, numbers clamped, unknown keys logged, saved atomically | A save from the game's menu checked by hand; a config of each release loaded |
| 18 | Licences | Done | MIT `LICENSE`; `wrcrecomp/THIRD_PARTY_LICENSES.txt`; an About page in the menu (version, licences); `THIRD_PARTY_NOTICES.txt` (Python) in the release zip | Not seen by hand |

## P1 and P2

| # | Section | Status | Have | Missing |
|---|---------|--------|------|---------|
| 6 | Anti-aliasing | Partial | Supersampling through 3D resolution; an FXAA picture filter | SMAA, MSAA; FXAA before the HUD |
| 12 | Audio | Partial | Master volume; the game's own music, effects and co-driver volumes (Options, Sound) | Device picker |
| 13 | Quality-of-life | Partial | Clean Exit; a screenshot key (F9, with the HUD) | A screenshot without the HUD |
| 19 | Packaging and updates | Partial | Release zip with its own Python, RecompLauncher manifest and catalog entry, settings and saves kept across updates, the version in the window title | An update check |
| 20 | Linux and Steam Deck | None | Setup is not hidden on Linux (Proton); not tried | A tested Linux or Proton run |
| 29 | Platform integration | None | — | Achievements |
| 7, 8, 21–28 | ReShade, RT, latency, patch database, textures, localization, mods, photo mode, frame generation, online | None | — | — |

## Known issues

- OpenGL with SDL gamepads open has run at half speed. 2026-12-12, AMD RX 7900 XTX, window, 2x: one run had 752 of
  1,139 presents over 20 ms, and other runs that hour were slow too, while runs without `SDL3.dll` were not. It did
  not come back later: 7 runs of 1,500 frames and 6 of 900 with SDL at normal speed; then 3 pairs of 7,500 frames,
  SDL on and off, all 60 fps (one 1.5 s stall at stage load with SDL on). The pad poll costs 0.01 ms. Cause unknown.
  Vulkan was not affected. The owner keeps SDL on for both renderers. BMX 2, same reader: 1 slow run of 5 with SDL.

## Play coverage

- Championship by autopilot (2026-12-11): 60 stages in a row, no untranslated code and no crash.
- Single rally: the 4 open rallies load and drive.
- Two-player split screen: works; its speed in real time is not measured.
- Not done by hand: a full game from start to finish.

## Work list

In this order.

1. Resolution scaling (4): motion vectors, see `motion-vectors.md` (owner decides).
2. Skip intro (13): a hand check.
3. Licence file and About page (18): a hand check.
4. Controllers (10): a check with real pads.
5. Widescreen (5): culling, split screen and HUD, see `widescreen-plan.md`.
6. Logging (15): "Copy log".
