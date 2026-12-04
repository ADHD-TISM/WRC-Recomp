# Handoff: WRC PS2 recomp (state on 2026-12-04)

**Read these first:** `wrcrecomp/NOTES.md` (newest sections at the end),
`wrcrecomp/docs/loop-plan.md` (the work loop: queue and log), and this file.

## Where things are
- **Folder:** `C:\Users\Destroyer\Downloads\Compressed\WRC - World Rally
  Championship (USA)\`. It holds the iso, the extracted `disc\`, the code in
  `wrcrecomp\` and test screenshots in `shots\`.
- **Repo:** git, public at github.com/ADHD-TISM/WRC-Recomp. The README says
  "very early, not playable yet". The user pushes; commits stay local until
  then.
- **Last commits:** `815d100` (async flare Z reads), then the commit that
  adds this file. Everything is installed in `build\wrc.exe`.

## Rules from the user (keep them)
- **Never touch** `disc\memcard` (the user's save) or `disc\wrc.ini`. Tests
  use `MC_ROOT=<copy of disc\mc_user>` and `WRC_SET="key=value;..."`.
- **Check first:** never run a test while the user's `wrc.exe` runs
  (`tasklist`).
- **Builds:** test builds go to `EXE=build/wrc_test.exe sh build.sh`.
  Install with `cp build/wrc_test.exe build/wrc.exe` only when `wrc.exe` is
  not running.
- **Real-time runs:** `SPU_VOLUME=5`. Windows open on the Dell monitor
  automatically. Use `VK_PIPE_CACHE=<scratch file>`.
- **Patch scripts:** a C string with `\n` must go through the Write or Edit
  tool; a bash heredoc turns `\\n` into a real newline and breaks the build.
- **Codex:** use `codex:codex-rescue` for reviews and bug hunts, read-only.
  Check every finding against the code before acting on it.
- **Commits:** commit with a message that says how the change was checked.
  Never push: give the user the push command.
- **Reference regression:** the World Rally Championship route, with shots
  byte-identical to `shots/heapw3` (17 shots, every 500 frames to frame
  9000). The route is in `NOTES.md`, and every loop pass in `loop-plan.md`
  uses it.

## What works (tested by scripted runs)
- **Coverage:**
  - boot, menus and the intro (skip_intro presses X during the intro
    stream);
  - 30 stages over all 14 rallies (Time trial), with the rest locked on the
    user's save;
  - two-player split screen;
  - Options, Memory card and Extras, including the movies.
- **Rendering and stability:**
  - the Vulkan renderer with a pipeline cache and warm-up;
  - widescreen through the game's own anamorphic option;
  - the crash handler (`wrc.log` lines plus `wrc_crash.dmp`);
  - a 30-minute stability run.
- **Performance:**
  - the stage runs at 60 fps in real time;
  - the lens-flare query no longer stalls (Monaco with the sun in view:
    7 gaps, 1 underrun, no frame over 50 ms).

## Open, in order
1. **Codex reviews owed** (its usage limit blocked them) for the code of
   loop passes 3, 4, 7, 8 and 10:
   - pass 3: stick deadzone rescale, GS drain counters;
   - pass 4: lens-flare row cache and the `fn 0x1618e0` hook;
   - pass 7: widescreen `ws_sync`;
   - pass 8: crash handler;
   - pass 10: Vulkan async Z rows: `vkd_read_depth_async`,
     `vkd_async_peek` (fence polling, retiring slots in order), and `gs.c`
     `zpend`.

   Range: `git diff 0839cd9..HEAD -- wrcrecomp/runtime wrcrecomp/tools`.
2. **Autopilot** (the user asked for it), so that a scripted run can finish
   a stage. That unlocks testing of results, the next stage, saving, replays
   and unlocks. Found so far (Monaco SS1, Time trial, EE RAM dumps at
   frames 4600/4610/4620 with throttle only; scratch tools `findcar.py`,
   `findfwd.py`, `findpath2.py`):
   - **Car world matrix:** the pointer is the global `*(u32*)0x0022e664`
     (it pointed at heap 0x00c96450). Rows: right at +0x00, up at +0x10,
     forward at +0x20; the position x, y, z at +0x30. Y is up, and 1 unit is
     about 1 m.
   - **Car rotation alone:** the global block at `0x0022f340` (3 rows).
   - **Physics body:** heap 0xc98640, with mass 1450 and gravity -9.8067.
   - **Chase camera:** eye at `0x0022fb20`, look-at at `0x0022fb40`.
   - **Road mesh:** longitudinal lines, one vec4 per point (x, y, z, w),
     points about 5 units apart, about 1006 points per line (about 5100
     units). Several parallel lines across the road sit 0x3f00 bytes apart
     in the heap (at frame 4600: 0x00f74980, 0x00f78880, 0x00f7c780,
     0x00f80680, plus copies around 0xcb2f50 and 0xdb2f00). Their addresses
     are heap addresses and change per stage.
   - **Next steps:**
     - find a global pointer to the road mesh, or scan for these lines at
       stage start;
     - take the middle line, or the average, as the centerline;
     - each frame, find the nearest point, aim at a point about 25 units
       ahead, and steer by the sign and size of the angle between the car's
       forward axis and that target (left stick X); hold X for throttle and
       ease off in sharp bends;
     - add it to `pad.c` as `AUTOPILOT=1` for player 1, used only when
       PAD_SCRIPT is set;
     - test on Monaco SS1 until it finishes, then check the results screen
       and the save.
3. **Hand tests for the user:**
   - the stick deadzone feel;
   - the crash dialog and widescreen in a window;
   - whether toggling widescreen mid-race applies at once.
4. **Minor Codex findings** declined so far are listed in `NOTES.md` and in
   the `loop-plan.md` log.

## Useful switches
| Switch | Effect |
|---|---|
| `WRC_SET` | settings for a test run, never saved |
| `VK_PIPE_CACHE=0` or `=<file>` | turn the Vulkan pipeline cache off, or use another file |
| `FLARE_ASYNC=0` | turn off the flare-query hook |
| `FLARE_EVERY=N` | flare refresh every N frames (default 4) |
| `GS_DATE_LOG=1` | log each batch kind that uses the destination alpha test |
| `VU_CODE_WATCH=1` | log VU1 code changed without an upload |
| `CD_LOG=1` | log every IOP disc read with its frame |
| `CRASH_TEST=<frame>` | force a crash at that frame |
| `EE_DUMP=<file>` | dump EE RAM at the `--frames` limit |
| `PAD2_SCRIPT` | script player 2 |

The exit lines "hw: GS drains" and "frames: slow frame" show where time
went.

## Push command for the user
    git -C "C:\Users\Destroyer\Downloads\Compressed\WRC - World Rally Championship (USA)" push
