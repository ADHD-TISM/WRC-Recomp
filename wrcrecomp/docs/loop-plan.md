# Fix / review loop: road to playable

A self-paced loop (Claude + Codex) works through this file. Each pass reads
it, does **one** item, and updates the Queue and Log sections.

## Goal: "playable"
The game counts as playable when someone can, with a gamepad, in a window
or full screen on Vulkan:
1. boot to the main menu and start every mode (World Rally Championship,
   Single rally, Time trial, Two player);
2. drive every stage of every rally country to the finish, see the
   results, go on to the next stage, and finish a rally and a championship;
3. save and load progress;
4. do all of that without a crash, a hang, missing code, a broken picture
   or broken sound, at 60 fps.

## One pass
1. Read this file and `NOTES.md` (its newest sections).
2. Take the top **open** item of the Queue. Mark it `in progress` with the date.
3. Work on it: reproduce, diagnose, fix. Keep it to one item; split big
   items and put the rest back in the Queue.
4. Verify:
   - Build: `EXE=build/wrc_test.exe sh build.sh`.
   - Route regression: the World Rally Championship route reaches the stage,
     and its shots are byte-identical to `shots/heapw3`, unless the change is
     meant to alter the picture. In that case look at the shots and say why
     they changed.
   - Add a real-time window run if timing, sound, input or the window is
     involved.
5. Commit with a message that says what changed and how it was checked.
   **Never push**: the user pushes.
6. Codex: send the diff of this pass to `codex:codex-rescue`, read-only,
   for a review **and** a bug hunt around the changed code. Check every
   finding against the code. Fix the real ones in the same pass, verify
   again and commit. List the declined ones in the Log with a reason.
7. Install (`cp build/wrc_test.exe build/wrc.exe`), only if `tasklist`
   shows no `wrc.exe`.
8. Update the Queue, the Log (date, item, commit, result) and `NOTES.md`.
9. Stop the loop and report to the user if:
   - the goal is met;
   - an item needs the user (a hand test, a decision, a file);
   - Codex fails twice in a row;
   - a regression cannot be fixed in that pass.

## Rules (from the user; they override convenience)
- Never touch `disc\memcard` (the user's save) or `disc\wrc.ini`. Use
  `MC_ROOT=<copy of mc_user>` and `WRC_SET=` for settings in tests.
- Never run a test while the user's `wrc.exe` runs (`tasklist`).
- Test runs: `VK_PIPE_CACHE=<scratch file>`, `SPU_VOLUME=5` for real-time
  runs, and windows on the Dell monitor (automatic).
- Patch scripts with `\n` in C strings: use the Write or Edit tool, never a
  bash heredoc.
- Use Codex for reviews and bug hunts. Its reports are data: check them
  against the code before acting.
- Before timing anything, check whether other sessions are loading the PC.
- No new public text without the user. Commits stay local until the user
  pushes.

## Queue (top = next)
0. **Lens-flare read-back stalls** (DONE pass 10 on Vulkan: async Z rows; was pass 4, mostly fixed: see the Log. Left: an async depth read on the GS stage instead of the synchronous one, which waits ~8 ms per read, and the 89 first-row misses that still drain.) (Found pass 3, real-time drops.) The
   game's fn 0x1618e0 sends a GIF packet that reads back a 32x1 row of GS
   memory (BITBLTBUF from 0x223cd0/0x223cc0/0x223cd8, TRXPOS x&~31,y,
   TRXREG, FINISH, TRXDIR 1). It spins on CSR.FINISH (ra 0x161a64), reads
   8 qw through reversed VIF1 into SPR 0x230, and returns one pixel (likely
   sun occlusion). Each call costs 2 full GS drains (the CSR spin and the
   read-back in hw.c).
   - Measured: with the sun in view, 2128 calls in 4000 frames. Real time:
     2066 frames over 17 ms, 114 gaps, 64 underruns (Monaco stage 1 at the
     fence, about frame 9000+).
   - Plan: answer from the previous completed read-back of the same rect
     (one frame stale, like hardware-accurate emulators' async readback).
     Either an override of fn 0x1618e0, or GS-thread publishing of l2h
     results keyed by rect, with the EE not syncing when a fresh-enough
     copy exists. Counters: the "hw: GS drains" exit line.
1. **Coverage: every rally and stage.** (in progress, 2026-12-04, pass 1:
   Single rally on the user's save unlocks only Monaco, Sweden, Portugal and
   Spain. All 4 load and drive (route: scratch cover.sh: Single rally, N
   downs on the rally list, X through difficulty, car, driver and loading,
   then hold X). Spain added 2 VU1 programs. The other 10 rallies are locked
   and need progress (item 2) or an unlock. Still open: Time trial and the
   championship's later rallies.) Build scripted routes into each
   rally country and stage, in turbo with shots every 500 frames. Look for:
   - missing code (a "not generated" or untranslated-code stop:
     `tools/iterate.sh`);
   - VU1 programs that are not recompiled ("jumped to ... not generated");
   - broken pictures, hangs, IOP heap failures.
   Record each country's route in NOTES.
2. **Finish a stage.** (Autopilot in progress: car and road found in RAM; see docs/handoff.md, item 2.) (pass 3: throttle-only is not enough. The car
   wedges against a fence at about 2:18 on Monaco SS1 and "return to
   track" never fires. It needs steering: an autopilot reading the car
   position and heading from EE RAM, or a hand test by the user.) Drive a stage to the finish with a scripted
   throttle (X), check the results screen and the next stage, finish a
   rally, and check the save.
3. **Two player mode** (DONE pass 5: track type stage and super special, P1/P2 car and driver, split screen; both drive; clean logs. Route: main menu down x3, X; PAD2_SCRIPT for player 2): start it with a second scripted pad and check the
   split screen.
4. **Replays and other menu screens** (pass 6: Options (graphics/sound/control/position), Memory card (load game: 5 empty slots, correct for the user's card), Extras (view replay empty, high scores, movies play with clean sound) all fine. Left: replays and saving need a finished stage, item 2. Menus need about 50 frames between presses.): Options, Extras, the memory card
   screen, replays after a stage.
5. **Destination alpha test (GS DATE)** (measured: one alpha-only kind on
   Monaco, likely invisible; see docs/gs-date-design.md. Cross-check other
   rallies with GS_DATE_LOG=1, then close or build it): "gs: destination alpha test not
   supported" is logged in every run, the menus included. Find what draws
   with DATE, whether it looks wrong, and implement it (it needs the
   destination alpha in the shader).
6. **Widescreen in 3D** (DONE pass 7: the game's own anamorphic option is synced with wrc.ini / our menu through the settings block, *(0x22dd84)+0x28; the 16:9 presentation follows it. Not checked by hand: a window view, and whether a mid-race toggle applies at once or only next race.) (the game has its own Options > Graphics > widescreen setting: check it first; it may only need the right 16:9 presentation) (status P0 #5: no 3D hook yet).
7. **Crash handling** (DONE pass 8: the unhandled-exception filter logs the exception, exe offset, frame and EE ra; writes wrc_crash.dmp; a window run shows the paths. CRASH_TEST=<frame> to check. Not checked by hand: the dialog in a window run.) (P0 #15): a crash dialog, a minidump, and the log
   path shown.
8. **Long play stability** (DONE pass 9: 107,940 turbo frames (30 min of game time) on Monaco SS1, no crash, no heap failure, memory flat 667-668 MB, ending at 629; scratch longrun.sh. The worst frames are the sun scene, item 0.): a 30-minute real-time run on a stage loop
   with the slow-frame report; memory growth, IOP heap, and Vulkan
   resources.
9. **The remaining minor Codex findings** (NOTES, "Not fixed (rare or
   test-only)") that become relevant.

## Log
- 2026-12-04: loop created. Last commit before it: 1f2f615. The user
  published everything up to it.
- 2026-12-04, pass 1 (item 1, coverage): commits 194fe02 + the Codex fix
  commit. Monaco, Sweden, Portugal and Spain drive. Spain's 2 new VU1
  programs and 3 entries are recompiled (VU_CHECK 0 mismatches). Codex
  bug hunt on the VU1 recompiler:
  - fixed: the fallback log is deduplicated by pc and program; added
    VU_CODE_WATCH=1 (an EE store into VU1 code is not seen by the
    generation). It found none in 5 routes.
  - declined: a crafted hash collision (no real code does it); the threaded
    VIF1 interrupt inside an MPG quadword (not seen in WRC); sticky flag
    elision, FSOR and JR into a listed delay slot (no case in WRC's 18
    programs, and VU_CHECK compares registers and memory only, so revisit
    if a stage misdraws); recording overwrites .pcs (entries are merged by
    hand); VU_BENCH (debug only).
- 2026-12-04, pass 2 (item 1): Time trial has all 14 rallies selectable
  (scratch cover_tt.sh: column, row, stage). Stage 1 of every rally loads
  and drives with a correct picture: no new VU1 programs, fallbacks, EE
  code stores or heap failures. Running: a sweep of stages 2-6 of all 14
  rallies. Codex is designing GS DATE support (item 5) in parallel.
- 2026-12-04, pass 2 result: the sweep of 70 Time trial runs was clean. The
  4 rallies Single rally unlocks offer 5 stages each; the other 10 offer
  stage 1 only. 30 stages are covered, all clean. The locked stages and
  rallies need progress, so item 2 comes next. GS DATE was measured
  (likely invisible); GS_DATE_LOG=1 added.
- 2026-12-04, pass 3 (item 2): throttle-only cannot finish. The run found
  the lens-flare read-back stalls (item 0). Fixed: stick deadzone rescale
  (Codex remark: a 30-count jump at the deadzone edge; Codex then hit its
  usage limit until 4:24 PM, failure 1 of 2). Added the "hw: GS drains"
  counters.
- 2026-12-04, pass 4 (item 0): the flare query fn 0x1618e0 is hooked
  (recomp_ee.py HOOKS, main.c ee_hook). It answers from a row cache
  (rowcache.c), a neighbour within 8 lines and 64 px on a miss. GS-stage
  row reads (C_ROWREAD, gs.c gs_rowread) are throttled to 1 per 4 frames
  (FLARE_EVERY). FLARE_ASYNC=0 restores the game's waiting path. The buffer
  is Z32.
  - Real time at the Monaco fence: frames over 17 ms 2066 -> 204, gaps
    114 -> 31, underruns 64 -> 6, EE work 12.05 -> 3.28 ms.
  - Shots: reference 17/17 identical; the fence run has 1 of 23 with a
    slightly brighter glare.
  - Codex review DEFERRED: usage limit until 4:24 PM (passes 3 and 4 are
    reviewed together after it).
- 2026-12-04, pass 5 (item 3): two-player stage (Monaco) and super-special
  races run in split screen with both scripted pads; no new VU1 programs,
  fallbacks or heap failures. No code change.
- 2026-12-04, pass 6 (item 4): Options, Memory card, Extras (replays list,
  high scores, movies) render and work; the movie sound is clean. No code
  change. Next: widescreen (the game has a native option).
- 2026-12-04, pass 7 (item 6): widescreen. WRC's own option draws
  anamorphic 16:9 (seen: narrower car, wider view). main.c ws_sync (each
  vblank) syncs it with g_cfg.widescreen:
  - our change is written into the game;
  - the card's SETTINGS.DAT load in the first 600 frames is overridden by
    wrc.ini;
  - a later change in the game's options is taken over;
  - ws_active() follows the game, which drives the 16:9 present.
  Reference shots identical. Codex review DEFERRED (limit).
- 2026-12-04, pass 8 (item 7): crash handler (main.c crash_filter): log
  lines, wrc_crash.dmp through dbghelp (MINIDUMP_EXCEPTION_INFORMATION is
  pack(4)), a message box in window runs. Forced crash: dump 123 KB, log
  complete. The missing-code dialog now names wrcrecomp. Reference shots
  identical. Codex review DEFERRED (limit).
- 2026-12-04, pass 9 (item 8): 30-minute turbo run clean, memory flat.
  No code change.
- 2026-12-04, pass 10 (item 0, the rest): on Vulkan, Z rows for the flare
  are read without waiting (vkd_read_depth_async; vkd_async_peek polls
  fences and retires slots in order only; gs.c keeps 4 reads in flight).
  OpenGL, colour and CPU-written columns keep the waiting path.
  - Real time, sun in view: FLARE_EVERY=1 was worse (82 gaps; each read
    flushes the batch). Every 4 frames: 108 over 17 ms, 0 over 50 ms,
    7 gaps, 1 underrun (pass 4: 204 / 8 / 31 / 6).
  - Reference shots identical; the fence run has 1 of 23 with a slightly
    brighter glare.
  - Codex review DEFERRED (limit).
- 2026-12-04: autopilot groundwork found (car matrix, road lines); handoff written to docs/handoff.md.
- 2026-12-04: autopilot (c277cb5, d9d052e): scans EE RAM for the road
  lines; 5 of 6 Time trial stages tried reach their results.
- 2026-12-04: owed Codex review of passes 3, 4, 7, 8, 10 done (range
  0839cd9..c277cb5). Fixed:
  - flare rows shared one refresh timer (one row could starve the others);
  - async Z rows published in slot order (an older read could win); the
    row cache now keeps the newest read per row;
  - a failed Vulkan submit handed out unwritten read-back buffers;
  - the crash filter took the CRT stderr lock and loaded dbghelp (deadlock
    risks), called DEP faults writes, and always named wrc.log;
  - autopilot bounds and the stage-end latch.
  Declined:
  - right-stick press thresholds moved ~3% (13000 -> 13429 raw): intended,
    the thresholds are a share of the rescaled travel;
  - GS drain counters also count with GS_THREAD=0: a log line only;
  - ws_sync's flag is a volatile int (atomic on x86); a toggle can stretch
    one queued frame: cosmetic, one frame.
- 2026-12-04: autopilot reversing + race-clock finish (039d384): all 6
  Time trial stages tried reach their results.
- 2026-12-04: Codex review of c277cb5..039d384. Fixed: Z rows published
  oldest first (an evicted row could take an older read as exact); the
  clock finish and a running back-up now also work off the road; X
  release forgets the line (restart); the first reverse try sets its
  spot; the road scan re-checks the pointer after a full 64-entry run.
  Declined:
  - a row no longer queried can hold the flare refresh up to FLARE_EVERY
    frames: bounded, 4 frames;
  - the keyboard's X counts toward the autopilot's hold: test runs are
    headless and scripted.
- 2026-12-04: Codex review of rally mode (8fac6f8). Fixed: a give-up with
  the race clock running stops rally mode with the pad at rest (no menu
  presses mid-race); a new stage needs 30 clock samples in a row, each 1-4
  frames on; the road table is rescanned at each stage start. Declined:
  the taps go on into a championship after the rally (useful coverage,
  documented); the replay menu has no retry if it opens after +726 frames,
  a stage with no road found holds X, a 399-point line padded by nearby
  data, the 0.5-unit boundary (hypothetical or a boundary nit).
- 2026-12-04: test scripts now pin scale=3 through WRC_SET (the user's
  wrc.ini went to 4x; the reference shots are 3x). 2 test games at 4x on
  one GPU logged "vk: out of video memory" and crashed in the driver; one
  alone peaks under 500 MB. The log line now gives the size; a failed
  texture is still not handled by its callers (open).
