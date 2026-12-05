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
- **Last commits:** `c277cb5` and `d9d052e` (autopilot), `73c96b0` (Codex
  review fixes). Everything is installed in `build\wrc.exe`.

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
  9000). Every loop pass in `loop-plan.md` uses it. Run it from
  `wrcrecomp` with a fresh copy of `disc\mc_user` as `disc\mc_<tag>`:

      B="600:right,606:-,700:x,706:-,1000:x,1006:-,1300:x,1306:-,1600:start,1606:-,1900:x,1906:-"; X=""
      for f in 2900 3200 3500 3800 4100 4400 4700 5000 5300; do X="$X,$f:x,$((f+6)):-"; done
      WRC_SET="scale=3;widescreen=0" MC_ROOT=mc_<tag> GS_SHOT=../shots/<tag> GS_SHOT_EVERY=500 \
        PAD_SCRIPT="$B,2600:x,2606:-$X" build/wrc_test.exe --turbo --no-window --frames 9000 ../disc

  WRC_SET pins the settings the shots were made with: the user's own
  `disc\wrc.ini` changes (4x, widescreen) otherwise change the shots.

  Then `cmp` each `shots/heapw3/*.ppm` with `shots/<tag>/`.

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
1. **Codex reviews: done** (2026-12-04, commit 73c96b0). Fixed and declined
   findings are in the `loop-plan.md` Log. New code since then has had no
   review yet. Flare shots differ between runs of one build: compare
   Monaco shots by eye.
2. **Autopilot works** (`AUTOPILOT=1`, NOTES "Autopilot"). It finds the
   road by scanning EE RAM, backs out with Square when stuck, and stops at
   the finish by the race clock (car + 0x26c8). All 6 Time trial stages
   tried reach their results; on Monaco SS1 the replay, exit, record entry
   and high-score save work too. `AUTOPILOT=2` (rally mode) also plays the
   menus between stages: a whole Single rally (Monaco, 5 stages) ran on its
   own, then 4 stages of a championship. Open: "save game" and a
   championship over several countries.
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
