# WRC: World Rally Championship (PS2, SLUS-20419) static recomp — working notes

Layout (all inside `Downloads\Compressed\WRC - World Rally Championship (USA)\`):
the `.iso`, `disc\` (extracted with `tools/isoextract.py`), `wrcrecomp\` (this
project), `shots\` (test screenshots). Runtime and tools were copied from the
Mat Hoffman 2 project (`rea\Mat Hoffman's Pro BMX 2 (USA)\mhrecomp`, itself
from Dave Mirra 2; skill `ps2-static-recomp`) on 2026-11-29 and adapted.
Not a git repository yet.

## Build / run
    sh regen.sh        # EE ELF -> gen/*.c (--extra extra_ee.txt --code 22ce80-22d7c0)
    sh build.sh        # -> build/wrc.exe
    build/wrc.exe --turbo --no-window --frames 1500 ../disc
    python -I tools/recomp_iop.py ../disc/WRC/IRX/EVO_OPT4.IRX evo_opt4 80000 gen_iop
    OPT="-O1 -DEE_TRACE" sh build_trace.sh   # trace exe in build/objt, writes disc/trace.txt
Screenshots: `GS_SHOT=<absolute path, forward slashes> GS_SHOT_EVERY=N`, then
`python -I tools/sheet.py out.png COLS *.ppm`.

## Disc
14 files. Code: SLUS_204.19. IOP: WRC/IRX/*.IRX plus IOPRP234.IMG (IOP reboot
image). Data: WRC/DATA/DVD.DAT (2.84 GB, one archive) with DVD.BIN as its
table (14208 entries, read by EVO_OPT4 through sceCdSearchFile + sceCdRead).
EVO_OPT4.IRX (Evolution Studios' DVD + audio driver, servers 0x12345 and
0x12347) runs recompiled at 0x80000; it hashes names with toupper.

## State (2026-11-29)
Boots past the IOP reboot, loads all modules, reads DVD.DAT, creates its save
on the host memory card, plays the logos, title and intro video and reaches
the main menu (background video plays). Checked only headless with
screenshots (shots/route1.png). Not tried: any menu entry, a rally, audio by
ear, a window run, pad by hand. VU1 code is interpreted (none recompiled).

Scripted route (turbo, vblanks; PAD_SCRIPT turns controllers off by itself, main.c):
`PAD_SCRIPT="600:right,606:-,700:x,706:-,1000:x,1006:-,1300:x,1306:-,1600:start,1606:-,1900:x,1906:-"`
right + X on the empty-card screen creates the save; main menu by ~2300.
On a card that already has the save the first presses do something else.

Next step: enter World Rally Championship / Single rally and get to a stage;
watch for missing code (iterate.sh) and VU1 programs to recompile.

## What differs from Mat Hoffman 2 (fixed in this tree)
- ELF has empty section names, one segment 0x100000-0x22dd80. Text ends at
  0x20b244; recomp_ee.py / eedis.py now scan 16 KB blocks (64 KB ran into the
  late block). 0x21cdf8-0x22ce80 is code linked for other addresses (kernel
  patch at 0x8007xxxx, branches past the segment end): not recompiled.
  0x22ce80-0x22d7c0 holds the C++ static initialisers (table at 0x22d7c0,
  called from fn 15a8xx); their 23 entries are in extra_ee.txt.
- loadfile version (sif.c, fn 255) must read "2340" (fn 199230), not 2430.
- HOOK 0x15abf0 = the game's fatal error (printf message, then an endless
  error screen in fn 15ac70); main.c logs "game fatal error ...".
- iop.c: cdvdman 7 (seek), 10 (sceCdSearchFile), 28 (status 0x0a), disk
  type 0x14 (DVD); sysclib 6/7 (toupper/tolower), 36 (strtol).
- sid 0x046d046d is LGDEV.IRX (Logitech wheel, not run): answered by sif.c
  with zeros (iop_is_lle_sid excludes it). sif.c logs a bind to a missing
  IOP server once.
- ipu.c IDEC: the first macroblock has no address increment; one precedes
  each later macroblock, a start code ends the slice (was: MBAI first ->
  "idec mb type" error, ECD set, the picture thread waited forever).
- mc.c: GetDir of a missing directory answers -4 (it listed "." and ".."
  and later 0 entries); WRC took that as "the save folder exists", opened a
  file in it (-4) and showed "memory card (PS2) error detected". This
  game's libmc reads GetInfo results at +0 type, +4 free, +0x90 format
  (fn 19fd10), same as mc.c.
- Leftovers from MH2 still in the runtime: pad.c movie names, comments.

## Later: RecompLauncher
User (2026-11-29): add RecompLauncher support only once the game fully works.
Copy the Mat Hoffman 2 / Dave Mirra setup then (prepare/run, recomplauncher.json,
release zip). wrc.exe still needs the extracted disc folder, so a prepare step
(or loading the ELF from the image) is required.

## Stage (2026-11-30)
Route (boot presses in "State", then `2500:down,2506:-` and X every 300
frames from 2600 to 5300; `6200:up` holds the throttle) reaches Single rally >
Monte Carlo > Peugeot 206 > Gronholm > novice > stage map > setup > pre-race >
start race. The stage loads (~5200-5510), the car stands at the start line
(looks right), the stage timer runs (shots/stage.png, 23 s of race by 7500).

Fixed on the way:
- IOP heap too small for carlo_intro.vag (823 KB loaded whole): iop.c heap is
  now 0xa0000-0x1effff plus 0x40000-0x7ffff; sif.c servers capped at 16
  (buffers end 0x40000), EE-side IOP heap moved to 0x1f0000-0x1fffff.
- vif.c DIRECT: the data follows the DIRECT word at once (WRC: FLUSH + DIRECT
  in words 0-1, GIF tag from word 2). The old skip to the next qword slipped
  the stream 8 bytes, VU1 got garbage and program 0x408 looped 50M pairs a run:
  90 s per frame on the loading screen from frame 5510. Now ~30 ms (turbo).
- Debug aids added: LOG_VIF_AT=<frame> (VIF + DMA tag log from that frame),
  vif.c prints the last 8 commands with an unknown one, vu.c logs a program
  that hits the 50M-pair guard, main.c logs the game's fatal error (fn 15abf0).

Open (next step): once the race starts the track draws as huge stretched
spikes (red/white banners, black wedges); the car scene before the start is
fine. Find the VU1 program that draws the track (5 programs seen, all
interpreted: d0eef893, 419ec3c5, f1ce8b02, eb54098c, bb401221) and compare its
input/output: suspects are a VU instruction or flag the menus never used, or
a VIF unpack mode (masks/STMOD) first used in the stage.
Speed: 1977 of 7440 frames over 17 ms (turbo), VU1 not recompiled yet.

Track geometry, findings 2026-11-30 (shots/cam.png, shots/nt1.png):
- Already wrong at the start line (frame 5650): car fine, but the hillside
  shows misplaced white/blue triangles and long black bars. The race camera
  (from ~5800) then shows stretched red/white barrier geometry.
- Ruled out: clip flag delay (CLIP_LAT=0 and 1 look like 4; CLIP_LAT env kept
  for tests), the graphics threads (GS_THREAD=0 same), GS ADC handling
  (PACKED bit 111 honoured), VIF1 TOP/TOPS/DBF/ITOP (match PCSX2), VU float
  clamping and DIV/RSQRT by zero (PS2 rules already), bulk vs element unpack.
- Frame 6500: 49 of 6108 batches have vertices pinned on the screen edges
  (-0.5 / 512.5 / 448.5) next to points far off screen.
- LOG_GS_AT=<frame>[:level] added (GS batch log from that frame, GS_THREAD=0).
- Next: find which of the 5 VU1 programs draws the hillside (log program
  start pc per XGKICK next to the batch texture), dump its input at one kick
  and check its ops. PCSX2 is installed (C:\Program Files\PCSX2) as a
  possible reference if a BIOS is set up there.
- Program 0x0408 (VU_SKIP_PROG=408 removes them) draws the hillside shards,
  the black bars and the car windows; 0x03b0 draws ground and car body
  (LOG_GS_AT logs "vu1: xgkick ... from program ..." per kick).
- 0x0408's clipper (0xcb8-0x1100) reads sign flags with FSAND exactly 4 pairs
  after the ops that set them (0xe98/0xea0 -> 0xeb8/0xec0, 0xf38 -> 0xf58,
  0x1028 -> 0x1048), with flag-setting MULs in between: it expects the
  hardware's 4-cycle MAC/status delay. Added FLAG_LAT=n (flag pipeline in
  vu_core.h, also carried by VU_REC_ENTER/LEAVE) and VU_STALL=1 (FMAC stall
  model in the interpreter: sources not ready wait, pipelines tick per
  cycle). Neither fixed the race view on its own (shots/fl4.png,
  shots/st1.png); both are OFF by default until a reference confirms them.
- The race view (from ~5800) shows barriers converging hard on one point and
  nearly the same picture at 15/17/20 s: possibly a wrong in-car projection
  (FOV) or the car stuck at a barrier, not only bad triangles. Changing VU
  timing shifts game timing, so compare by content, not frame number.
- Next: a reference picture of the race camera (PCSX2, needs the user's BIOS)
  would settle what is wrong; otherwise check the projection matrix VU1 gets
  (qw 730-737) against the start-line camera's.

## Driving (2026-11-30)
X is the throttle, not Up. The earlier "broken track" race frames were the
car standing at the start with the camera close to the start-area banners
(the scripted route held Up). With `6100:x` after the stage route the chase
camera shows the car driving down the snowy Monte Carlo road (shots/drivex.png,
3-11 s, scenery looks right). Left: a few frames with big wrong shapes
(blue lattice ~9 s, white/black slab ~10 s, grey lattice ~11 s), likely
near-camera clipping in program 0x0408; being compared with FLAG_LAT=4 and
FLAG_LAT=4 VU_STALL=1 (shots/dx_f4, shots/dx_f4s).

## Speed (2026-11-30)
- VU1 recompiled: 16 programs in gen_vu (VU_RECORD over the route + drive,
  `python -I tools/recomp_vu.py gen_vu/vu1_rec.h gen_vu/vu1_*.bin`, build ~50 s).
  38 JR targets the recorder misses were added to every .pcs (list in the
  .pcs files; "jumped to XXXX, not generated" in a log = add XXXX).
  VU_CHECK=1 over route + drive: 4,676,013 runs, 0 mismatches.
- FLAG_LAT=4 / VU_STALL=1 made the drive worse (white wedges over the road,
  shots/dx_f4*.png): kept OFF. The 9-11 s lattices/slab in the drive are the
  same in every mode: probably real scenery, the script never steers.
- Profiles of the drive (PROF_FROM=6300): EE ~90% idle waiting for frames;
  the GS stage is the limit. clut_load was 15% of it: the game loads ~10k
  CSM1 CLUTs a stage frame. Fixed: gsgl_vram_needs_sync() lets clut_load
  skip gsgl_sync_vram (and its flush) when no dirty target or pending batch
  touches the CLUT blocks; the pending batch is flushed only just before
  clut[] changes; a same-as-last fast path and a 64-slot hint table skip the
  32-entry scan. Screenshots identical before/after (shots/rec2, clut, clut2).
  Turbo: frames over 25 ms 790 -> 404-511 (turbo varies, pin cores to bench).
- The "downloads" counter counts calls of target_download_rows, not real
  read-backs; page rows (85,640) is the real figure.
- Still costly in the GS stage: the AMD driver (~12%), gsgl_flush,
  gs_write_span32, gif_transfer.
- Before 2026-11-30's handoff fix: real time (no window, SPU_VOLUME=5) the stage ran ~35-40 fps (999 of
  ~1100 stage frames over 17 ms, most 25-30 ms), 1060 audio underruns; menus
  and loading are fine (88 slow frames).
- Wrong earlier: "GPU read-backs are not the cause" and "the stages run one
  after another" (the sampling profile undercounted waits). Stage idle timers
  (gsthread.c, exit line "gst: after frame N ...", STATS_FROM) showed the GS
  stage 100% busy, never idle; 46% of its samples were NtWaitForMultipleObjects
  inside the AMD driver: two synchronous glReadPixels per stage frame.
- Cause: WRC draws two pictures at FBP 0 every frame, 512 wide (FBW 8, the
  screen) and 256 wide (FBW 4, drawn last). target_create evicted the other
  one each time: full read-back to local memory, free, new target, upload.
- Fixed 2026-11-30 (gs_gl.c "GPU page handoff", GS_HANDOFF=0 turns it off):
  for the same 32-bit format and a different FBW, the old target's drawn
  pages are copied page by page on the GPU (a page keeps its layout at any
  FBW); the new target grows (at most 2x its height) to hold them all. The
  present builds the display's target by the same handoff when the displayed
  pages sit in a target of another width. Screenshots identical to
  GS_HANDOFF=0 (13 boot/menu shots, 8 stage shots, turbo).
- Result, real time, no window, 2 runs: 1-2 of 6640 frames over 17 ms (was
  ~1080), 0 over 25 ms, 0 audio underruns (was ~1100); after frame 6150 the
  EE never waits for frames and the GS stage idles 26%. Not yet checked in a
  window or by hand.
- Timers kept (cheap, env-gated): gst exit line (stage idle, EE frame waits),
  "gs: whole run: read-backs ... flushes" (GS_FRAME_TIMES=1 FT_FROM=N),
  DL_LOG=<frame> (each read-back with its cause, host->local uploads of that
  frame), HANDOFF_LOG=1.

## Controller and window (2026-11-30)
- XInput was already complete in pad.c (buttons, sticks, triggers as L2/R2,
  rumble, player 2). Only disc\wrc.ini had `gamepad = 0`; it is now 1.
- A run with PAD_SCRIPT ignores controllers (main.c, logs "controllers ignored").
- pad.c logs "controller found in XInput slot N" and "... lost". Checked: slot 0 found.
- Stage route in a WINDOW, real time (headless is clean):
  - vsync on (Dell at 60 Hz), 3 later runs: all clean. 0-9 frames over 25 ms,
    0-10 underruns, stage 9.1 s, GS idle 1.7-2.1 s, EE waiting 0 s.
    The left-over slow frames are 5460-5490 (stage load).
  - The first vsync run (385 over 25 ms, GS idle 0 s) and a NO_VSYNC run
    (254 slow frames at 3500-3999) did not repeat. The user was using the PC
    then (they closed a test window). So: no vsync bug, no code change.
  - Margin is thin: the GS stage idles only ~20% of the stage. Other load on the
    PC (GPU or CPU) can push frames late. That is the next speed target.
  - GS_FRAME_TIMES "GPU ms" includes vsync waits in a window: not GPU work.
    The 60 ms reading earlier came from a disturbed run, not the timers.

## Track geometry: XGKICK read timing (2026-11-30)
- Cause of most of the broken stage picture (black bars to the top-left, bad
  barriers, car windows): XGKICK sent the packet at the kick. WRC's VU1 code
  kicks early and stores the rest of the packet in the following pairs
  (0x408: 4th vertex XYZ one pair after the kick at 0x0b10/0x0c70; another
  program kicks after 3 of 9 qwords and writes one qword every 2 pairs).
- Fix (vu.c "PATH1 read timing", vu_core.h KICK_TICK): the GIF reads one
  qword every KICK_DELAY pairs (default 2) into kick_mem and sends the packet
  once its EOP data is read; a new XGKICK or the program's end reads the rest
  at once. KICK_DELAY=0 = old behaviour. Works in interpreter and recompiled
  code; VU_CHECK route: 0 mismatches. Real time: stage still 9.1 s, EE waits 0.
- Result (shots/kd2.png, kd2b_*.png): road, barriers, crowd, car windows and
  the gear/speed readout draw right; the drive to 8.2 s looks right.
- Still wrong, all near the camera: start camera 0.00-2.2 s (banners
  stretched at the viewer, black frames with a white spike before it), the
  crash into the rail from 8.7 s (lattices, white slab), white shards on the
  road, white wedge on the mini-map. Likely program 0x408's clipper (0xcb8-0x1100).
- FLAG_LAT=4, alone or with VU_STALL=1 (interpreter), is much worse with the
  kick fix too (kd1f4*, kd2s): keep both off. FLAG_LAT also gives VU_CHECK
  mismatches (the recompiled code drops flag updates it thinks unread).
- Log: "jumped to 1640, not generated": add 1640 to the .pcs files.

## Clipping fixed: WAITP/WAITQ stalls + 4-cycle flag delay (2026-11-30)
- Supersedes the "Still wrong" and "FLAG_LAT ... keep both off" lines above.
- Root cause: VU1 program 0x40 builds the clipper's inverse screen scale
  (qword 991 = 1/vf1.x, 1/vf1.y) with `div q,1/x; waitq; addq.x | div q,1/y;
  waitp; addq.y`. On hardware the WAITP stall (ERCPR, 12 cycles) lets the
  second DIV land; here WAITP did not move Q on, so 991.y = 1/vf1.x
  (+1/4104 instead of -1/3592). The clipper's y was flipped and scaled wrong:
  +y/-y planes swapped, intersections with t outside 0..1, vertices with w <= 0,
  overflowed FTOI (x 0/ffff, z 7fffffff) = the wedges, lattices, slabs.
- Fix 1 (vu_core.h vu_stall_cycles): WAITQ/WAITP advance Q, P, MAC/status and
  clip flags and the GIF reader by the cycles they stall.
- Fix 2: g_flag_lat = 4 by default (FLAG_LAT=0 = old). Culling and clip
  decisions in 0x3b0/0x408 read FSAND exactly 4 pairs after the ops; without
  the delay back faces were drawn (white road shards). With the delay on,
  every flag update is kept in recompiled code (VU_PAIR: FL || g_flag_lat).
- New .pcs entries 1640 23c0 23d0 23e0 23f0 (clipper paths), gen_vu regenerated.
- Checked (turbo shots fl4c/fl4d, menu2): start cut-scene (crew in car, start
  lights), the drive, the crash into the rail and the mini-map route all draw
  right; menus fine. VU_CHECK route: 0 mismatches, no interpreter fallback.
  Real time x2: 0 frames over 25 ms, 0-2 underruns, EE never waits; but the VU
  stage idles only 0.8 s of 9.1 s (was ~4 s): next speed limit.
- Debug aids added: VU_TRACE=<frame>:<pc>[:pairs] + VU_TRACE_PROG, VU_RING=1,
  KICK_CHECK=<frame> (overflowed vertices with kick pc), FLAG_LAT_PROG=<pc>,
  VU_STALL now per field (still off by default).

## Stage speed with the flag delay + controller remapping (2026-11-30)
- The user's play stuttered/crackled: keeping every flag update (FLAG_LAT=4)
  left the VU stage 0.8 s idle of 9.1 s. tools/recomp_vu.py flag_liveness_lat:
  an update is kept only if a read can see it in its window (L pairs on, until
  the next update's L pairs pass); JR/run end/WAITQ/WAITP/LIMIT 96 keep it; sticky
  or whole-status reads keep all. keepf = old analysis | new one (right for
  FLAG_LAT 0 and 4). Kept now ~1 in 10. Recompiled = interpreter byte for byte
  (fla vs fli shots), VU_CHECK 0 mismatches.
- Real time: VU idle 2.2-3.3 s, GS idle 1.1-2.1 s; headless 0-4 frames over
  25 ms (around the crash at ~6600), windowed 0-1. GS stage is ~80-88% busy:
  next speed target.
- Shots differ slightly from fl4c (camera nudged everywhere): from the fresh
  test memory card, not the VU (interpreter run identical).
- Remapping: wrc.ini pad_<control> = <input>[,<input>] for all 24 PS2
  controls (config.h PS_ inputs; names in config.c). Analog inputs on buttons
  give pressure (pad_in.press, pressure mode). Menu: Controls > Remap controller
  (A bind, Y/Delete clear, Reset to defaults; menu writes all pad_ lines).
  pad_capture() reads the press. Tested: MENU_TEST clear + save, bind + cancel,
  bad name rejected, page layout (shots/remap_page.png). NOT tested with a
  real button press or analog throttle in play.
- Test hygiene: EXE=build/wrc_test.exe sh build.sh; MC_ROOT=memcard_test (test
  runs no longer delete the user's save); MENU_DUMP=<ppm>; MENU_TEST key "clear".

## CLUT switch cost (2026-11-30)
- GS stage profile (PROF_GS=2): clut_load 29%, in the per-entry compare and
  the 512-entry FNV hash run on every palette switch (~1500 a stage frame;
  10M CSM1 loads a run, only 55k misses + 64k rereads).
- Fix (gs.c): clut[] as 32 blocks of 16 halfwords with 64-bit hashes (blkh);
  cache entries store their blocks + hashes; a switch compares/copies blocks
  and clut_hash = hash of the 32 block hashes (content based, as before).
- Checked: stage shots (34) and menu shots (13, vs a wrc_base.exe of the old
  gs.c on the same test card) byte-identical.
- Result: clut_load 2.6%; GS stage idle 1.1-2.1 s -> 4.4-4.5 s of 9.1 s; VU
  stage idle 3.3-3.5 s. Windowed real time x2: 0 present gaps over 20 ms, 0
  underruns, 0 frames over 25 ms. The GS stage now mostly waits for the VU
  stage; VU time is spread over the recompiled pairs (no single hot spot).
- Profiling by line: llvm-addr2line on the PROF offsets + image base
  (scratchpad scripts did it inline; see this section's history).

## VU1 per-pair overhead (2026-11-30)
- VU stage profile by inlined frame (scratchpad inl.py: llvm-addr2line -a -i -f
  over the PROF offsets): fx4 ~10%, clip_tick ~8%, lower ~7%, upper ~5%.
- Chunk size is not the cost: VU_CHUNK=256 (tools/recomp_vu.py now reads it,
  default 64) gave the same VU idle and a 7.5 min build. Kept 64.
- fx4r (vu_core.h): results of ops with clamped inputs use min/max against
  +-FLT_MAX (finite inputs cannot make NaN); denormals via FTZ+DAZ set in
  MXCSR around each vu_run (restored after). Sources keep the full fx4; the I
  register is now fx4'd (raw immediate bits).
- Flag and clip pipelines hold the ready tick (vu_t.tick) instead of counters
  decremented every pair; vu_t.due (earliest ready tick, may be early, never
  late) makes an idle pair one compare. VU_CHECK snapshots now save the
  pipelines, tick and due.
- Checked: VU_CHECK 0 mismatches; 34 stage shots and 13 menu shots
  byte-identical. Real time: VU idle 3.3-3.5 -> 4.1 s of 9.1 s, GS 4.6 s,
  0-1 underruns, 0 frames over 25 ms.
- Left (each a few %): lower LQ/SQ address work, source fx4, st4 masked stores,
  ring_wake/ring_next sync between the stages.

## VU0 macro ops inline (2026-11-30)
- The last dropped frames (17-20 ms, frames 5466-5493, the stage load) were
  the EE: PROF showed vu0_macro + set_flags at 78% (COP2 macro ops, called
  out of line per instruction, scalar per lane).
- runtime/vu0_macro.h: vu0_macro is now static always_inline in SSE, included
  from ee.h. Generated code passes a constant word, so clang folds decode,
  dest masks and registers; no EE regen needed. Rare ops (integer, VCALLMS,
  MR32, LQI/SQI.., MTIR/MFIR, random) call vu0_macro_ref (the old vu0.c code).
- Checked: a random-state harness (scratch, vu0_macro vs vu0_macro_ref, 4M ops
  with inf/nan/denormal/edge values) 0 mismatches; 34 stage shots and 55 boot
  and menu shots byte-identical to the previous build.
- Result: worst EE frame 20 ms -> 8.4 ms; 0 frames over 17 ms, 0 underruns.
- kernel.c exit line "frames: after STATS_FROM, EE work X ms" (stage ~2.2 ms).
- Test hygiene: two runs at once must use separate MC_ROOT folders; a shared
  card gave "memory card error" in one and shifted its whole timeline.
  Other sessions (dmrecomp, clang builds) on the PC spoil real-time runs:
  check per-process CPU before trusting a bad run.

## Audio crackle report, log file, priorities (2026-11-30)
- User report: smooth picture, "a lot of audio crackling". Clean windowed run:
  0 underruns, 0 dropped. Under 8 busy threads (scratch burn.exe): 56
  underruns following 97 slow frames: the EE/graphics threads were starved,
  not the audio thread. During the user's play other sessions were building.
- main.c: process ABOVE_NORMAL_PRIORITY_CLASS -> 8-thread load: 0 underruns,
  0 frames over 17 ms. 16 busy threads (all cores) still break up (GPU driver
  work outside the process starves); do not play during a full build.
- spu2.c: audio thread THREAD_PRIORITY_TIME_CRITICAL; spu2_stats now atexit
  (window close / menu exit too); underruns logged with frame (first 60).
- main.c: a normal launch (stderr is a console: the Play WRC shortcut) writes
  disc\wrc.log (previous run: wrc_prev.log). Read it after a user play test.
- Stage mix level: core 1 voice sum peaks ~84000 (2.6x full scale) at
  volume 100 (engine voices 6 and 8 play one sample in phase); 4.6% of stage
  samples clip at volume 100, 0.04% at 50. libsd use is plain (MVOL 3fff,
  no reverb, no VMIX writes), so this may be the game's own mix. Exit line
  "spu2: voice sum peak ..." and SPU_PEAK_DUMP=<level> (voice list) added.
  If crackle remains with 0 underruns in wrc.log, look here next.
- Launcher: "Play WRC.lnk" in the game folder (wrc.exe ..\disc, console
  minimized).
- 2026-11-30 later: the user's wrc.log (first log file) showed 218 underruns,
  340 frames of 17-25 ms, 1 load hitch of 671 ms at frame 755, display 60 Hz
  then 120 Hz (main 5120x1440 monitor). A quiet run on the 120 Hz monitor
  (GS_PRIMARY_MONITOR=1) was clean, so 120 Hz is not the cause; other
  sessions' builds/tests were running during the user's play.
- spu2.c audio cushion: playback starts and restarts only with PRIME (3072
  frames, 64 ms) ready; running dry while playing counts as one underrun
  (the count now counts events, not silence buffers). Drift drop (1 in 256)
  now acts when queued + ring > PRIME + 2048. 12 busy threads: underruns
  683 -> 0 (drops 15 -> ~17000, inaudible single samples). Latency +~30 ms.

## "No sound" report (2026-11-30)

The user's wrc.log showed normal mixing (466 key-ons, 0 underruns). New
runtime/audiodiag.c logs at audio start and exit: the default output device,
its volume/mute, this exe's mixer volume/mute ("audio:" lines), plus
"spu2: device played N frames" (waveOutGetPosition). Check those lines first
on any no-sound report. On this PC the default device was
"Headphones (5- FiiO K11 R2R)", 100%, mixer 100%, frames played: the game
side works. build.sh links -lole32 for it.

## Silent output bug (2026-11-30), from the 64 ms cushion

The drift skip in audio_thread could advance src past avail (a skip plus a
full buffer when avail == n). rd then passed wr, `wr - rd` wrapped, the mixer
saw the ring as full and wrote nothing, and the thread played zeros forever
with 0 underruns counted. The user heard no sound at all. Fix: the copy loop
stops at src == avail. SPU_OUT_RAW=<file> now writes exactly what goes to
waveOut; compare its per-second RMS with SPU_WAV to prove the path.
The earlier "12-thread load: 683 -> 0 underruns" was this bug (no reading,
so no underruns), not the cushion. Real numbers after the fix: quiet stage run
0 underruns, 0 frames over 17 ms; 12-thread load 50 underruns, 885 frames
over 17 ms (the game itself falls behind).

## Threads: measurements and spin (2026-11-30)
- New exit line "gst: CPU after frame N: EE, VU stage, GS stage" (thread CPU
  time after STATS_FROM). Quiet stage (9.1 s wall): EE 1.8 s, VU 5.1 s, GS 5.0 s.
- GST_SPIN (default now 100, was 2000): spins before a stage sleeps on an
  empty ring. 2000 cost ~1.1 s CPU per 9.1 s (GS stage 5.66 -> 5.02 s, VU
  5.58 -> 5.14 s); 0 frames over 17 ms either way.
- Under 12 busy threads (scratch burn.exe, 16 logical CPUs) both stages take
  ~2.2x the CPU (SMT sharing): VU 11.4 s busy all 11.4 s wall, GS 10.4 s.
  The VU stage is the limit there, the GS stage close behind; ~880 frames
  over 17 ms, ~50 underruns, spin setting makes no difference.
- DEP_CHECK=1 (vu.c, debug): repeats each VU1 run with the previous run's
  writes put back. Route + drive: 4.66M runs, 46% depend on the run before,
  almost all through registers (only 16k through memory). Programs 0000,
  0408, 0010 never depend on the previous run; 03b0 (2.9M runs) 63% do.
  So running VU1 runs on several threads needs segments that start at a
  register-independent run (e.g. 0000) plus a private VU copy per worker
  replaying its segment's VIF commands; output kept in order. Not built.

## Parallel VU1 segments: not possible exactly (2026-11-30)
- Tools (vu.c, debug, env-gated): DEP_CHECK=2 SEG_START=<pc>,.. [SEG_PRED=L]
  repeats each run with all state "from before the segment" (registers, and
  VU memory last written by a run of an earlier segment) set to random bits
  or to the values L-1 segments back; reports dependent runs per (code hash,
  pc) and which registers/qwords. RUN_SEQ=<frame> logs that frame's run order.
- Run order on a stage frame: per object 0378 -> 0000 -> 0408 (codes 16c3,
  f2a7, 0bc5..) and 0010 -> 03b0 xN (ebe7, a098).
- No start program cuts the chain. SEG_START=0378,0010: 81% of runs read
  state from an earlier segment (random), 32% even with state predicted
  from one segment back (SEG_PRED=2), 52% from three back. The carried
  registers hold real per-object data (vi9 a moving pointer; vf6, vf9,
  vf16-31 in 0408/04f0/03b0; vf28/vf29 at 0378's start), not constants.
- Memory carry-over (0378, 0010 reading qwords earlier runs wrote) is
  predictable from the previous segment; registers are not.
- So VU1 runs must stay in order on one thread. Faster VU1 means cheaper
  recompiled code, not more threads.

## Cheaper VU1 code (2026-12-01)
- VU_BENCH=<frame>[:runs] (vu.c): captures the state before each of the next
  runs (route frame 6250, 6000 runs), replays them 15x on one thread without
  GIF output, prints the best pass in TSC ticks per pair; runs that replay
  differently (VIF/kick state) are left out (858). Repeats within ~1%.
  Run with GS_THREAD=0 --turbo (scratch bench.sh). Real-time timing varies
  +-5%, too much for these steps. Exit line "gst: VU1 runs after frame N"
  (TSC inside VU1 runs, pairs per run).
- Results, ticks per pair: 15.4 before.
  1. Flag/clip delays as constants in generated code (VU_REC_CONST_LAT; vu.c
     interprets VU1 if FLAG_LAT/CLIP_LAT are not 4), queues behind v->pl:
     14.1.
  2. Lazy XGKICK reads: no per-pair KICK_TICK; KICK_SYNC before every VU1
     store reads what the GIF would have read by that tick (memory only
     changes by the program's stores, so the snapshots are the same):
     12.6.
  3. Chunk cuts outside loops (recomp_vu.py LOOP_CUTS; VU_LOOP_CUTS=0 the
     old fixed cuts): a hot loop crossing a cut paid a dispatcher return
     and a VF copy in/out each iteration: 11.7.
  Ring queues (fl_h/cp_h heads, no shifting): no measurable change, kept.
  Tried and off: local VI array (VU_LOCAL_VI=1): 12.3-12.7, slower
  (register pressure); 128-pair chunks: slower.
- Checked: VU_CHECK 4,676,013 runs, 0 mismatches; 34 stage + 65 boot/menu
  shots byte-identical to the previous wrc.exe.
- Real time, stage after frame 6150: VU stage CPU 5.25 -> 3.48 s, GS 5.17 ->
  4.33 s. Under 12 busy threads: 924 -> 0 frames over 17 ms, 54 -> 0
  audio underruns (VU stage now idles 2.8 s of the window).

## GS stage: block-row memory access, GL state cache (2026-12-01)
- gs_mem.c: gs_write_span32 / gs_read_span32 / gs_write_row / gs_read_row
  now compute the swizzled address once per block row and take the pixels
  from in-block offset tables (o32 8x8 words, o16 16x8, o8 16x16, o4 32x16,
  built from the gs_addr functions). Scratch harness (old vs new gs_mem.c,
  400k random ops over all 13 formats, random bp/bw/x/y/n): reads and the
  whole 4 MB identical. Per pixel: CT32 5.1 -> 2.1 ticks, T8 6.9 -> 1.9,
  T4 7.6 -> 3.4, CT16 5.1 -> 1.8.
- gs_gl.c GL state cache (cgl* wrappers, all call sites of Enable/Disable
  DEPTH/BLEND/SCISSOR, DepthFunc/Mask, ColorMask, UseProgram, ActiveTexture,
  BindTexture 2D per unit, BindVertexArray, BindBuffer ARRAY, BlendEquation/
  FuncSeparate, Scissor, DeleteTextures): skips calls that set what is set.
  Reset when the context is made current. GS_GL_CACHE=0 turns it off.
  ~1000 batches a stage frame set ~15 states each.
- Checked: 34 stage + 65 boot/menu shots byte-identical.
- Timing was under other sessions' load (3x mh2 + dmrecomp, ~7.5 cores):
  GS stage CPU 7.69 -> 6.27 s and 6.16 -> 5.52 s vs the previous build,
  GS idle up 1.1-1.7 s; repeat on a quiet PC.
- Next GS costs (PROF_GS=2): AMD driver ~21% of samples, gsgl_flush_,
  gif_transfer/packed_write/to_vertex/vertex_kick ~18% of own time,
  clut_load + clut_hash ~7%, glBufferSubData per batch (vbo_put).

## Vulkan back end (started 2026-12-01)
Why: the AMD OpenGL driver is ~21% of the GS stage (1000 batches a stage
frame, a glBufferSubData and ~15 state calls each). Vulkan can keep the
vertices in a persistently mapped ring and the state in prebuilt pipelines.
OpenGL stays the default until Vulkan matches it screenshot for screenshot.

Toolchain (all in the tree, nothing to install):
- runtime/vulkan/: Khronos headers v1.4.369, copied from dmrecomp
  (SOURCE.md, Apache-2.0 OR MIT). The loader is vulkan-1.dll, opened at run
  time; nothing links against Vulkan.
- runtime/shaders/*.vert|*.frag -> tools/shaders.py build <glslang> ->
  runtime/gs_vk_spv.c/.h (checked in; `python -I tools/shaders.py check`
  catches a stale build). glslang on this PC:
  C:\Users\Destroyer\Android\Sdk\emulator\lib64\vulkan\glslangValidator.exe
  (14.3.0, from the Android SDK emulator).
- runtime/vk_ctx.h (entry points, VkCtx), runtime/gs_vk.c.

Steps:
1. DONE: device + self-test. GS_RENDERER=vulkan: instance, the discrete GPU
   (RX 7900 XTX, Vulkan 1.4.359), device, queue, pool; a triangle drawn with
   the SPIR-V shaders into 64x64 and read back exactly (11 ms). OpenGL
   still draws.
2. DONE (bridge): GS_RENDERER=vulkan with a window: the window gets a Vulkan
   surface + swapchain (gs_vk.c gsvk_attach); OpenGL draws in a hidden
   window of its own (glwnd). present_rect_ renders the picture (aspect,
   area filter, menu overlay) into an offscreen FBO of the client size,
   glReadPixels, gsvk_present_pixels copies it to an R8G8B8A8 image and
   blits it (flipped, format-converted) into the swapchain image. vsync:
   choose_vsync -> gsvk_set_vsync: FIFO, the picture presented `interval`
   times (refresh/60, like wglSwapInterval); immediate when off (starts
   immediate). Resize/F11 rebuild the swapchain (seen: 1280x960 ->
   3440x1440). Checked 2026-12-01: stage drawn upright in the window (Dell),
   F11 fullscreen, NO_VSYNC immediate / vsync FIFO; 6340 frames, 14 over
   17 ms (the read-back at 3440x1440 costs a few ms; a first run under
   another session's load had 892). OpenGL default unchanged: 99 shots
   identical. Window code stays in gs_gl.c (no gs_win.c yet). Not checked:
   leaving fullscreen, the menu over Vulkan, minimising.
3. DONE (2026-12-01): device layer. Decision: keep the GS logic (targets,
   handoff, texture cache, read-backs, Z sync, batching) shared and route
   every GPU operation through runtime/gsdev.h: dev_tex_new/free/upload,
   dev_clear_color/depth, dev_put_rgba (memory -> target, scaled),
   dev_copy_rect (handoff, self-copy, colour-wrap copies), dev_read_down
   (+ _async/map/unmap/free: the PBO captures), dev_read_depth,
   dev_draw_batch (dev_batch: target, depth, scissor, z test/write, colour
   mask, blend + equation, lines, 7 textures, alpha-fail passes, uniforms),
   dev_resolve (colour wrap / FBMSK). The OpenGL device is the "GL device"
   section of gs_gl.c (dtex = GL texture name; FBOs made per colour/depth
   pair by fbo_for and dropped with their textures). Present + the menu
   overlay are still GL code in present_rect_. Checked: 99 shots identical,
   real-time stage GS 4.27 s vs 4.44 s, 0 slow frames, 0 underruns.
4. DONE (2026-12-01): the Vulkan device (gs_vk.c "the Vulkan device"),
   switched on by GS_RENDERER=vulkan or wrc.ini `renderer = vulkan`
   (GS_RENDERER=gl forces OpenGL); no OpenGL context is made then.
   - Images: dtex = index into img[]; each keeps its layout, a change is a
     full barrier (ends the render pass). Transfers end the pass (xfer()).
   - 3 frame slots: command buffer, fence, 64 MB staging, 32 MB vertex
     ring, descriptor pool; freed images/framebuffers wait in the slot's
     trash until its fence. Submit at present, at a synchronous read-back
     (finish), or when staging/vertices run out.
   - Batches: render pass per (RGBA8/RGBA32F, depth), framebuffer per
     (colour, depth), pipelines by key (format, depth, z test/write, colour
     mask, blend + equation, lines; 17 on the route), dynamic viewport +
     scissor, uniforms as a 192-byte push block (tools/vk_shaders_from_gl.py
     makes gs_draw.vert/frag from gs_gl.c's GL shaders), 7 combined samplers,
     dual-source blend (device feature). Resolve pass: gs_resolve.frag.
   - Read-backs: blit (nearest) to a scratch image + copy to a host buffer;
     exact mode copies full scale and subsamples; async ones per owner with
     the serial of their submit.
   - Present: blit of the picture rect into the swapchain (linear when
     smooth), FIFO x interval or immediate; one acquire semaphore per slot.
   Checked: 34 stage + 65 boot/menu shots BYTE-IDENTICAL to OpenGL; window
   runs with and without vsync, 0 gaps. Real time: 0 frames over 17 ms, 0
   underruns, but the GS stage takes 5.1-5.6 s vs OpenGL 3.7-4.0 s: 10
   synchronous read-back waits a frame (67585 on the route) and a texture
   descriptor set written per batch (6.4M). Not on Vulkan yet: the in-game
   menu overlay (logged once), the area-filter present (bilinear blit).
5. Read-backs and async captures on Vulkan (image -> buffer + fence).
6. Colour wrap resolve, mipmaps, the menu overlay, the area-filter present.
7. Speed: one submit per frame where possible, no idle waits.
8. Parity: GS_SHOT with GS_RENDERER=vulkan vs OpenGL on the 34 stage + 65
   boot shots; then speed; then make it the default (wrc.ini renderer =).

## Vulkan speed work (2026-12-01)
Stage, real time, GS stage CPU after frame 6150 (OpenGL 3.5-3.7 s):
- start 5.1-5.6 s. Per-image texture sets (set0 made once) 4.9; skipping
  unchanged pipeline/viewport/scissor/push/vertex-buffer binds 4.5;
  bindless (one array of every image, written at image creation, update-
  after-bind, slots reused only after their fence) + per-draw records in a
  storage buffer read by gl_InstanceIndex (no push constants, sets bound
  once per command buffer; shaders target Vulkan 1.2) 4.2-4.4; per-slot
  command pools (VK_POOL_RESET=0 the old reset) no change; runs of draws
  as one vkCmdDrawIndirect (VK_INDIRECT=0 off) no change.
- Why runs stay short: consecutive batches alternate blend on/off (2.8M
  flips on the stage), depth write and alpha write (2.1M each): opaque and
  translucent draws interleave. Blend on/off and colour masks could move
  into the shader (dual-source factors), depth write cannot.
- Stage facts: 0 read-back waits after frame 6150 (all 67585 are in boot/
  menus/loading), 1 submit a frame, ~18 render passes and ~27 barriers a
  frame, 5500 draws a frame; recording them ~2.5 ms a frame.
- Counters at exit ("vk: ..." lines): submits, read-back waits and time,
  passes, barriers, draws, indirect calls and what ended runs, which
  pipeline-key bits flipped.
- All steps: 99 shots byte-identical to OpenGL. Vulkan still costs ~15%
  more GS-stage CPU than OpenGL here; OpenGL stays the default.

## Codex review of the renderer work (2026-12-01)
Codex (read-only) found, all checked against the code and fixed:
1. Vulkan colour-wrap resolve wrote the whole image; GL kept the batch
   scissor (scratch outside it is stale). dev_resolve now takes the scissor
   (wrap_begin keeps it in srect_last); both back ends use it.
2. Vulkan: no memory dependency when a layout does not change (copy after
   copy into one image, pass after pass on one target). mem_barrier() (all
   commands, all memory) before every transfer (xfer) and every render
   pass; a TRANSFER->HOST barrier after each read-back copy.
3. GL fbo_for can evict the source FBO when making the destination's: the
   copy looks the source up again (also the earlier cold-cache binding bug:
   both looked up before binding).
4. A failed vkQueueSubmit marked its slot pending with a reset fence: now
   not pending (retired, device idled) and present skips that frame.
5. The resolve set bound_vb = 1 even when no vertex buffer was bound.
6. Swapchain rebuild destroyed present semaphores presentation may still
   hold: they are kept and reused.
7. GST_SPIN read by both graphics threads at first use: set in gst_init.
Also: shaderSampledImageArrayDynamicIndexing is now enabled (the draw
shader indexes the image array). Noted, not changed: VU_CHECK cannot see
GIF byte differences (the kick is suppressed in the reference run); the
screenshot sets cover the lazy kick reads. VU_STALL=1 with compiled code
was already inexact.
Checked after the fixes: 99 shots byte-identical on GL and on Vulkan.
Exit: once a turbo test (one of four run at once) kept spinning after its
last log line and could not be opened (taskkill: no instance; WMI
Terminate worked). Not reproduced (four at once x2, sequential x3). Added
vk_atexit: gst_sync + vkDeviceWaitIdle before the driver unloads.
Timing after the fixes was taken with another session's bmx2 on 2.7 cores
(Vulkan 4.8-4.95 s, GL 3.8-4.3 s): repeat on a quiet PC to see what the
new barriers cost.

## In-game menu on Vulkan (2026-12-01)
- gs_vk.c: after the picture blit, draw_menu() draws the menu bitmap into
  the swapchain image: a render pass on sfmt (LOAD/STORE), image view +
  framebuffer per swapchain image (sview/sfb, made lazily, destroyed with
  the swapchain), pipeline with alpha blend SRC_ALPHA/ONE_MINUS_SRC_ALPHA
  and alpha ZERO/ONE (window stays opaque), linear sampler, shaders
  runtime/shaders/menu.vert/.frag. gs_gl.c's Vulkan present uploads the
  bitmap when menu_version() changes and sizes it as menu_overlay does.
- Checked: MENU_TEST=300:<keys> in a Vulkan window on the Dell: the paused
  menu looks the same as on OpenGL (zoomed screenshots side by side);
  closes with Back, the game goes on, 0 gaps. Not checked: F11 / resize
  with the menu open (the Xbox Game Bar overlay blocked the clicks), Esc
  and real settings changes by hand. Note: MENU_TEST without a final
  "back" leaves the menu open forever (by design).
- Codex review of it, fixed: descriptor set allocated before the
  swapchain image changes layout (the fallback barrier assumed
  TRANSFER_DST); a failed submit replaces its slot's acquire semaphore
  (it stays signalled); each swapchain gets new present semaphores (old
  ones in old_sem, freed in vk_atexit); menu setup checks every step,
  cleans up and does not retry; the menu shows only after its first
  upload. Not handled: tracked image layouts after a failed (out of
  memory) submit.

## Smooth (area-filter) present on Vulkan (2026-12-01)
- One swapchain pass, draw_screen(): Smooth draws the picture through
  runtime/shaders/area.frag (= gs_gl.c pfs_src) with quad.vert (push dst +
  src uv), then the menu (menu.frag, blended). Sharp: nearest blit, then
  the pass only for the menu. If the pass cannot be made, Smooth falls back
  to a bilinear blit (GS_PRESENT_BILINEAR=1 forces it, as on OpenGL). The
  present pipelines are made when the window is attached (1 ms).
- Checked: the Smooth boot screen text looks the same as OpenGL (zoomed
  window screenshots); window run 0 gaps. A 124 ms frame at 154 seen once
  in a window did not come back (draw pipelines all < 5 ms: logged when
  slower, "vk: pipeline ... took").
- Codex review: an area-pipeline failure no longer disables the menu (area
  is optional); sampler creation is checked.

## Menu crash and movie buzz (2026-12-01)
- World Rally Championship / Single rally closed the game: EVO_OPT4 asks
  AllocSysMemory for a whole voice clip (1,097,232 and 822,944 bytes) and our
  heap_alloc called exit(1). The real call returns 0; the driver (IRX 0x4dd4)
  then asks QueryTotalFreeMemSize, takes half and streams the clip. heap_alloc
  now returns 0 (logs "iop: no room"), sysmem 7 = largest hole, 8 = sum of
  holes over both heap ranges. Both routes reach Monte Carlo stage 1.
- Buzz in the movie at frames 1029-1317 (94 Hz = the 2048-byte ring, 512
  frames): the movie feeder thread (IRX 0x10590) waits on a semaphore that
  the transfer handler (0x10370) signals once per 1024-byte half. Block
  transfers never raised that interrupt, so the ring looped. iop.c
  run_trans_handlers now raises it per half (spu2_block_halves); the next
  boundary is kept in iop_next_wake so recompute_next does not drop it.
- Checks: SPU_WAV + a period scan (512-sample autocorrelation gone);
  IOP_HEAP_LOG=1 lists allocations of 16 KB and more. --log-spu 1 logs
  block start/stop. Not heard by ear yet.
- Codex review of this fix, applied: a thread with no stack is not created
  (KE_NO_MEMORY, module start exits loudly); one interrupt stack (irq_stack)
  for transfer handlers and timers, freed by iop_reset, fatal if missing;
  iop_reset clears trans_h and stops block streams; a restarted ring counts
  halves from 0 (spu2 bt.gen); trans_h.pending counts completions (one
  handler call each, at most 2 halves per check). Not changed: a fragmented
  heap can still defeat the driver's half-of-free fallback (as on hardware).

## Vulkan pipeline stalls and audio drift clicks (2026-12-04)
- User logs: a ~1 s freeze at frame 1949 (menus): the driver made 10 draw
  pipelines in one frame, 32-365 ms each. Now (gs_vk.c): a VkPipelineCache
  is loaded from disc\vk_pipelines.bin and saved at exit; the keys used go to
  vk_pipelines.bin.keys; a warm-up thread builds those keys plus 17 built-in
  ones (menus + Monte Carlo, collected with VK_PIPE_KEYS_LOG=1) at start-up.
  VK_PIPE_CACHE=0 turns it off, VK_PIPE_CACHE=<file> uses another file (test
  runs should, so the user's cache is left alone). Checked: cold and warm runs
  build all 17 before the game asks (no "new pipeline key" lines); shots
  identical to OpenGL. On this PC the AMD driver's own cache already made the
  builds 2 ms, so the freeze itself was not reproduced.
- Audio: the drift correction skipped one frame in 256 when the backlog was
  high (Codex: each skip is a waveform step). Now the audio thread plays the
  ring at 65536+adj/65536 speed with linear interpolation, adj from the
  backlog (+0.3% / -0.1% at most). Windowed 3000-frame run: 0 underruns, 455
  frames played away (old: 2179 dropped); click-like spikes in SPU_OUT_RAW
  136 -> 57 (scan: second difference > 12x local mean).
- Frame-420 hitch (62 ms, user log): Codex points at the start-up swapchain /
  GPU queue backlog; an OpenGL run had the same 60 ms at 420. Not fixed.
- Codex findings (relayed from other sessions), fixed 2026-12-04:
  pipeline cache is a 1<<15 table (no 512 limit, no dead handle at
  capacity); a key the driver refuses is marked once and its draws are
  skipped (pfail). IOP threads: TerminateThread (thbase 10) and
  DeleteThread drop the thread's fiber (DeleteThread also frees its
  stack), StartThread starts a fresh fiber: a reused slot used to resume the
  old EVO_OPT4 movie feeder's continuation. wrc.ini is created by the menu
  when missing (fresh install). Audio: a rejected waveOut header keeps its
  slot; drift count is net source-minus-played frames; 64-bit interpolation.
- skip_intro: see "Skip intro" below (fixed 2026-12-04).
  Present rectangle can lag a shrink by one frame (Codex, minor).
- Second Codex round, fixed: DeleteThread on a live thread ends it (EVO_OPT4
  clip stop deletes its sleeping refill worker; heap in use at the clip load
  536,800 -> 520,416 bytes); WakeupThread rejects bad IDs (a late callback
  passes -1); thread calls otherwise return kernel errors (-406/-407/-413/
  -414); iop_reset clears event flags; pfail is one compare-exchange; menu
  dirty marks clear only after a successful save and survive reopening.
  Checked: both routes reach the stage, 34 shots identical to the reference,
  windowed audio 0 underruns, 0 frames over 17 ms. Installed 2026-12-04.
- Codex menu review, fixed 2026-12-04: the menu ignores pads while the
  window is in the background (held buttons must be released after focus
  returns; capture restarts); Start+Back counts only on one pad
  (pad_menu_buttons2); capture and the resume check read only the pads the
  menu owns (menu_slots); resume waits for triggers and sticks too
  (pad_owned_active); a failed save makes Exit ask once more ("Settings NOT
  saved") and window close ask in a message box (one at a time); a failed
  menu bitmap is retried. Checked: MENU_TEST open/move/resume in a window,
  route shots identical. NOT checked: the pad paths by hand (need a real
  controller), and Codex did not review these (usage limit).

## Window thread serves sent messages while it waits (2026-12-04)
- The EE thread owns the window. Its GS-queue waits (gst_sync, a full
  queue, the 2-frames-in-flight limit) used WaitForSingleObject, which
  does not deliver messages sent from other threads: a driver that
  SendMessages the window from the graphics thread (swapchain work) would
  deadlock both. ring_wait_space now uses MsgWaitForMultipleObjectsEx
  (QS_SENDMESSAGE) + PeekMessage(PM_QS_SENDMESSAGE) on the window thread
  (g_wnd_thread): sent messages only, posted input stays queued.
- Test: 12 external SetWindowPos resizes + WM_CLOSE during play
  (scratch resize_test.ps1): each returns in ~40 ms, exit in 180 ms, no
  slow frames. The old exe did not hang on this AMD driver either (the
  fix is for other drivers), but it showed a 158 ms frame at 1954 where
  the new one (pipeline warm-up) has none: the user's freeze spot.

## Skip intro and slow-frame report (2026-12-04)
- Boot (user's save): BAM logo 120-240, Evolution 300-540, WRC title +
  legal 600-900, intro movie from ~1000 (EVO_OPT4 streams DVD.DAT sectors
  187594..202475; the game reads its head once at ~148). X ends the intro
  (Start does not); the logos cannot be skipped. skip_intro (wrc.ini, menu
  "Skip intro movie") holds X 6 frames once the intro has streamed 20
  frames and 5 reads; retries after 90 frames, 3 at most; never presses
  outside the movie. Checked turbo and real time: X at 1051, main menu by
  1080, menu left alone after. The MH2 .PSS / g_boot_stream code is gone.
- WRC_SET="key=value;..." (env, tests): settings on top of wrc.ini, never
  saved. CD_LOG=1: every IOP disc read with its frame.
- Frame-420 hitch (62 ms, one user log): not reproduced (windowed runs
  worst 4-9 ms; the user's other log has none). Any frame over 40 ms now
  logs one line (20 max): "frames: slow frame N: X ms (waiting for
  graphics, disc reads, Vulkan pipeline builds, other)". Example (turbo
  stage load): 44.2 ms, 42.6 waiting for graphics.
- Present rectangle (2026-12-04): vkd_present scales the picture to the
  swapchain extent when the window changed size after the caller read it,
  and clamps it (Codex). Resize test clean.
- Codex review request for all of 2026-12-04: docs/codex-review-2026-12-04.md
  (parts 5-7 not reviewed yet: Codex usage limit).
- Codex review of docs/codex-review-2026-12-04.md (all parts), fixed:
  WM_CLOSE only marks; gsgl_pump runs the close at a safe point (it could
  arrive as a sent message inside a GS wait, and exit's atexit gst_sync
  would wait on that same thread); a failed save's warning stops further
  presses that pass; d-pad repeat needs a fresh press while focused;
  WRC_SET split without strtok (bindings use strtok); skip_intro holds the
  last try 6 frames and latches done once the intro stops (no attract
  replay presses); the menu label is "On"; a failed menu bitmap bumps the
  version so the renderer asks again; the pipeline key list is written when
  any key is new, not only when the count grew.
- Not fixed (rare or test-only, noted): WRC_SET pad bindings get saved if
  the user then remaps; two instances' first saves can race on
  wrc.ini.new; a chord split across two pads can miss an edge; a stick
  under the press threshold reaches the game on resume; an ini volume
  sets SPU_VOLUME before WRC_SET can; slow-frame deltas around boot and
  pauses; full-ring EE waits and EE-side CD RPC reads are not in the
  report's categories; one stretched present on an aspect-changing resize;
  a rejected waveOut buffer still counts toward the backlog once.
- Slow-frame report in a resize test: 74.5 ms, 71.8 waiting for graphics
  during a swapchain rebuild. The user's frame-420 hitch matches the first
  swapchain made when the window appears (likely the same, not proven).

## Loop pass 1: rally coverage (2026-12-04)
- Single rally on the user's save: Monaco, Sweden, Portugal, Spain are
  selectable (the other 10 greyed). All 4 load and drive (scratch cover.sh).
- Spain needed 2 new VU1 programs (3ebdb462e9789167, c345b9e8351f6a18,
  both entry 02c8 added) and entry 1860 in e5c9da9021fee50d: 18 programs.
  VU_CHECK on the Spain route: 9,496,291 runs, 0 mismatches, no fallbacks.
  The fallback log line now names the program's .pcs file.
- "destination alpha test not supported" in every run: queued (loop-plan).
- Slow frames every 300 frames in coverage runs are GS_SHOT captures with 4
  runs at once, not game hitches.

## Loop pass 3 (2026-12-04)
- Stick deadzone: past the deadzone the travel is now rescaled to 1..255
  (it jumped from 0 to ~61, a 30-count step in the PS2 axis). Stick-as-
  button thresholds moved to keep the same physical travel (51, capture
  129). Needs a hand test with a real stick.
- Lens-flare read-back (fn 0x1618e0) drains the GS queue twice per call;
  with the sun in view: real-time drops (loop-plan item 0). New exit line
  "hw: GS drains: N in CSR spins, N FINISH answered early, N read-backs".
- Throttle-only scripted driving cannot finish a stage (wedged at a fence).

## Loop pass 4: lens-flare query without GS drains (2026-12-04)
- fn 0x1618e0 (sun occlusion: reads a 32x1 row of the Z32 buffer, returns
  one pixel) is a HOOKS entry. main.c answers from rowcache.c (same row, or
  the nearest within 8 lines / 64 px) and queues C_ROWREAD (gsthread.c ->
  gs.c gs_rowread on the GS stage, in order with draws), at most once per
  FLARE_EVERY (4) frames per cached row. First-time rows use the game's
  waiting path. FLARE_ASYNC=0 turns the hook off.
- Real time, Monaco SS1 wedged facing the sun: 204 frames over 17 ms
  (2066), 31 gaps (114), 6 underruns (64). Still synchronous on the GS
  stage (gsgl_sync_z waits for the GPU); an async depth read would remove
  the rest.

## Loop pass 7: widescreen through the game's own option (2026-12-04)
- WRC has Options > Graphics > widescreen: anamorphic 16:9 in the 4:3 frame.
  Settings block in RAM: header 0x01000098 (as SETTINGS.DAT), pointer at
  global 0x22dd84; graphics words at +0x14 (map, dials, splits, arrows,
  splitscreen), widescreen at +0x28. Found by an EE_DUMP diff.
- main.c ws_sync (kernel.c, every vblank) keeps it and g_cfg.widescreen in
  step. The card load at ~frame 176 (40 frames after the block appears)
  would flip it back, so game-side changes in the first 600 frames are
  undone. The present aspect (ws_active) follows the game.
- Pass 10: Vulkan Z rows for the flare are read without waiting
  (gs_vk.c vkd_read_depth_async / vkd_async_peek / vkd_async_release, gs_gl.c
  gsgl_row_depth_async / _poll, gs.c zpend[4]). Real time, sun in view: 7 gaps,
  1 underrun, 0 frames over 50 ms. FLARE_EVERY stays 4 (1 was worse).

## Autopilot (2026-12-04): scripted runs finish stages
`AUTOPILOT=1` (only with PAD_SCRIPT) steers player 1 along the road. Code:
pad.c `autopilot()`.
- Contract: it drives while the script holds X for 30+ frames (menu taps
  are shorter). It lets go of X ("done") when the race clock stops (the
  finish), or after 4 s stopped without the clock or out of reverse tries,
  and stays off until the script releases X. So a route holds X from the
  stage start until after the finish, then taps.
- Race clock: u32 frames at car matrix + 0x26c8, the rate 60 after it
  (+0x26cc); runs from the countdown, stops at the finish (Monaco SS1:
  7869 frames for a 2:06.60 time). Same offset on 2 stages.
- Reverse: Square (Circle moves the car forward). Stuck = stopped 2 s with
  the clock running: 2 s of Square with the steering mirrored, then drive;
  5 tries per spot (20 points). Near the finish the car can stand ~2 s
  before the clock stops, so one harmless reverse may start just before
  "finished".
- Car world matrix: *(u32*)0x22e664 -> 4x4 (rows right/up/forward, pos at
  +0x30); Y up, ~1 unit = 1 m. Car rotation also at global 0x22f340; chase
  camera eye 0x22fb20, look-at 0x22fb40; physics body (mass 1450) in heap.
- Road lines: a heap table of 8-64 pointers to parallel lines across the
  road (18-24 seen), each one vec4 run of the whole stage (1007-1725 points,
  ~5 units apart, driving order, past the finish). The middle lines are the
  flat road; the outer ones climb the banks and repeat points. No static
  pointer chain works on every stage (0x2190fc +0x6c +0xd4 +8 did only on
  Monaco), so EE RAM is scanned (~once per stage, more when the car is lost
  60 frames or at a line's end): the table whose middle line (400+ points)
  passes within 40 units of the car. Menu-time data near (0,0) has ~200.
- Steering: nearest point on the middle line, target 12 units + 0.6 s of
  travel ahead, stick = angle / 0.35 rad (full lock), X released when the
  angle is over 0.5 rad above 15 units/s. No steering when the car is over
  40 units from the line (replays, menus).
- Results (Time trial, scratch ap.sh = cover_tt.sh + AUTOPILOT, args
  column row stage; 1 6 0 needs ~25000 frames): all 6 tried reach their
  results screens: 0 0 0 (Monaco SS1, 2:06.60 record), 0 2 0, 1 0 0,
  1 2 0, 0 3 3, 1 4 2, and 1 6 0 after backing out twice mid-stage.
- Monaco menus after the finish (scratch ap5.sh): results (X) -> replay,
  X opens its options; down x4 = exit stage, "< no >" needs Right, then X ->
  record name entry (X on "ok") -> save replay / retry stage / return to
  main menu -> main menu. HIGHSCORE.DAT and SETTINGS.DAT change on the test
  card.
- Rally mode, AUTOPILOT=2 (2026-12-04): the script only reaches the first
  stage (scratch rallyx.sh = cover.sh tag 0 frames, no X hold). After each
  finish the autopilot presses X at +270 (results), X at +570 (replay
  menu), Down x4, X at +720 ("continue rally"), then X every 300 frames
  (name entry "ok", "continue", stage and rally results, stage map, setup,
  "start race") until a race clock counts up from under 1200 frames: then
  it drives. Single rally Monaco (100k-130k frames turbo, run in the
  background): all 5 stages driven in a row; after stage 5 "continue" goes
  to the main menu, and the taps then start a World Rally Championship,
  whose first 4 Monaco stages also drove (frame limit). No "save game"
  chosen yet: HIGHSCORE.DAT and SETTINGS.DAT change on the card.
- Line rule widened for Monaco SS5: the first gap of each line is ~50
  units, so lines allow gaps up to 100 units and repeated points (one of
  the first 3 gaps must move). Same tables picked on the older dumps.
- Next: pick "save game" after a stage and check the card; a championship
  over several countries (the taps start one, Monaco first).

## Stage-start crackle: 32-bit overflow in the master volume (2026-12-04)
- User report: crackle in the first ~20 s of every stage. Their screen
  recording (PISS.mp4) had click bursts at the launch (38-40 s, 68-70 s):
  single samples flipped sign mid-wave (12123, 958, -11468, -726, 13088).
- The same shapes were in the game's own mix (SPU_WAV, Monaco SS1 at the
  launch, 15 flips): a core's voice sum passes full scale (93064 seen), and
  spu2.c mixed it as `(l * vol15(mvol)) >> 15` in 32 bits; above |l| ~65538
  the product wraps 2^32, a jump of 131072 after the shift. Now 64-bit.
  Checked: 0 flips in a whole Monaco SS1 run (scratch flips.py: isolated
  sign-flip samples), 0 underruns, 0 clipped; reference route identical.
- Other start-up sounds checked on the way:
  - the logo sound at 2-3 s (1 voice, 99 ADPCM blocks, all headers valid)
    peaks at full scale in the game's own data: left as is;
  - the intro movie's audio ring (2 halves of 256 frames, EVO_OPT4) replays
    a stale half at its start (3) and once per 1001 halves (5.3 s, the
    59.94 Hz vs 48 kHz beat): the feeder (0x10468) finds under 1024 bytes
    of new audio and skips that refill. Interrupts, semaphores, disc reads
    are fine; delaying the stream start did not help. Open.
- Debug switches: SPU_STREAM_CHECK=1 (stale halves with the last status
  queries and half interrupt, long semaphore waits, dropped signals);
  "spu2: N ADPCM blocks decoded, M with an invalid header" at exit.
- Playtest log, frames 296/355/925: underruns from start-up window events
  (swapchain creation 167 ms, a 707 ms stall before the 120 Hz switch, a
  282 ms stall before a resize to 2558x1360). Not fixed; the game thread
  owns the window.

## RecompLauncher: a generic PS2 launcher (2026-12-04)
User's idea: one simple launcher for most PS2 games, adapted per game. Made
in this repo first (launcher/), from the Dave Mirra 2 program with every game
name moved into launcher/game.json:
- ps2launcher.py: prepare (downloads llvm-mingw + embedded Python on consent,
  the project at the release's tag; reads ELF + IOP modules from the .iso,
  recomp_ee/iop/vu, VU1 snapshots from wrcrecomp/vu_recipe.json, parallel
  compile with per-object keys, link), run (game/ as current folder, --image
  <iso>, log rotation, a job object ends the game when the program ends),
  status. Windows only, .iso/.bin; a .chd is refused (exit 7 message).
  Exit 10 = downloads needed, 7 = missing or other disc.
- game.json: names, serial, ELF, IOP modules, ee_args (--code 22ce80-22d7c0),
  link libs (+ -lole32), ini defaults (renderer = vulkan), and the
  manifest's settings/saves/exit codes. mkmanifest.py writes
  recomplauncher.json from it (build_exe.sh refuses an out-of-date one).
- build_exe.sh (PyInstaller one-folder; PYI_SRC = Dave Mirra 2's source-built
  bootloader), release.sh <vX.Y.Z> (zip: program + _internal + manifest +
  notices; TRY_RELEASE=1 for a test zip), test_ps2launcher.py (30 offline
  checks with an in-memory ISO).
- Checked: from source and packaged, offline (PS2L_CLANG = Dave Mirra 2's
  compiler, its embedded Python copied and marked): prepare builds in ~64 s,
  run exits 0; the reference route run through the launcher is 17/17
  byte-identical to shots/heapw3; prepare without consent exits 10; another
  game's disc and a missing image exit 7. NOT checked: the real downloads
  (~200 MB), RecompLauncher itself (needs a published tag + release), Close
  Game (the game has no watch: the job ends it).
- To publish: upload the commits and a vX.Y.Z tag to GitHub, run
  sh launcher/release.sh vX.Y.Z, attach the zip to the GitHub release, then
  add the repo in RecompLauncher.

## Issue #3: 2x-4x look the same as 1x (2026-12-15)
- Root cause: a scale chosen in the in-game menu was applied while the menu
  had the game paused. apply_scale gives every target back to GS memory and
  frees it; nothing redraws while paused, so the picture behind the menu was
  shown from memory at 1x for every choice (1x, 2x ... 8x all identical).
- Fix (gs_gl.c present_rect_): while g_menu_open the GS keeps the scale it
  has (applied_want) and applies the new one when the game runs again; the
  menu label says "4x, on resume" meanwhile (gsgl_scale_pending).
- wrc.ini / RecompLauncher scale was fine: route at 1x vs 4x in a window,
  both renderers, edge detail 1.66 -> 2.87 (window shots).
- GS_SHOT_WINDOW=1 now also works on Vulkan (through the F9 path: PNGs in
  screenshots\ of the run's folder).
- Codex review, fixed: Match screen also holds while the menu is open (F11
  there changed the window and applied at once); a GS_SHOT_WINDOW request a
  rebuilt swapchain skipped is dropped, not taken by a later frame. Kept: the
  first present after resume shows the old frame from memory (the one-frame
  swap every scale change already had).
- Checked: menu 1x -> 4x, then resume: every picture after resume byte-
  identical to a run started at 4x (29 shots); label "4x, on resume". Route
  shots identical to the build before (17/17, Vulkan and OpenGL).
  shots/heapw3 no longer matched either build (frame 500 on): remade from
  8506e69 (Vulkan; OpenGL identical), the old set kept as heapw3_2026-12-01.
  OpenGL no-window runs on this AMD driver can spin in the driver's DLL
  teardown after the run ends (gdb: atio6axx), not ours.
- Rebased onto origin/main (HD textures, 6778f80): with texture_pack=0 the
  route is 17/17 identical to heapw3 on Vulkan and OpenGL. The disc folder
  holds the dev HD pack (1350 pictures), so golden runs need
  texture_pack=0 (work/scripts/ref.sh sets it).

## v0.1.10: texture path, graphics failures, card choice, doubled detail, 240 Hz (2026-12-18 to 23)
- texpack.c: read pictures that are drawn are admitted once a present, in the order they were read (admit_ready),
  independent of the upload allowance: room one waits for is left alone by those after it, so small pictures
  cannot starve a large one. One waits HOLD_READY (120) presents at most, then gives its pixels back. make_room
  frees only the shortfall under texture_memory and waits until Vulkan has really freed it (dev_tex_retiring,
  counted in slot_retire; OpenGL does not say, so there a freed image stops counting at once). One that can never fit is refused once (P_BAD). Admitted uploads (P_UPLOAD) are filled in
  2 MB bands a frame in admission order from texpack_frame, on or off screen, and published with the last band. The size Vulkan
  asks for (dev_tex_need, before anything is allocated) is charged.
- gs_gl.c / gs_vk.c: a mip image that cannot be made (GL error, Vulkan memory, bind or view) is freed and
  reported; level uploads go in row bands (a 64 MB level no longer overflows the 64 MB staging buffer).
- texpack.c png_read: the size must be 2, 4 or 8 times the original before the pixels are decoded.
- tools/hdpack.py: header first (sides: 1024 for dumps, 4224 for the upscaler's output; file size derived
  from them), complete zlib stream required, row filters checked, every bad file reported alone; workers
  bounded by free memory, jobs submitted a few at a time, the parent keeps only numbers; a source edited
  while the model runs is refused (SHA-256).
- New installs still start at 2x (the user's decision: weaker graphics cards are not tested). Match screen stays a
  choice in the menu and the launchers, for sharper wide screens.
- README: the hdpack command for an installed copy.
- Checked: pack-off route 17/17 = heapw3 (Vulkan, OpenGL); pack on 115-170 pictures, no drops at 1024 MB;
  texture_memory = 64: peak at the limit, pictures dropped instead; hdpack self-check (12 cases) and
  end to end (plain and model, a corrupt file reported alone).
- gs_vk.c: a failed submit, fence wait or command buffer, or a lost device, ends the game with a log line and a
  message (gpu_stop, exit code 9). There is no going on after one: the commands never ran, but the image layouts
  and contents kept on the CPU say they did. A save being written at that moment is lost; the last finished one stays.
- gs_gl.c scale_down: a target or depth buffer that does not fit in graphics memory lowers the 3D resolution for
  this run (all targets go back to GS memory and are made again at the next lower scale that fits); a missing
  copy for an effect leaves that effect out and lowers it at the next present. The saved setting is not touched.
  A driver that pages to system memory instead of refusing is slow, not caught by this.
- Known limits: a pack picture waiting behind an older one can throw out unused pictures without getting room
  itself; if Vulkan cannot say how much memory a picture needs, its pixels are counted, which can pass
  texture_memory slightly.
- Test switches: GS_FAIL_TARGET=c4 (z4, w4): colour (depth, colour-wrap) images above 4x are refused;
  VK_FAIL_SUBMIT=9000: the 9000th submit fails for lack of memory; -9000: it loses the device.
- tools/hdpack.py: chunk CRCs and IEND are required; each stage reads its source once and hashes and decodes
  those bytes.
- Checked with the loader alone (fake device, real PNGs): limit kept, too large refused, failed image /
  band never published and freed, only the shortfall evicted, no image made on credit while the window is
  minimised, a large picture gets its turn among small ones that change every frame (the old code never showed it), a 4096 picture seen 20 presents at a time
  finishes, 2 MB a present at most.
- Speed (AMD 7900 XTX, full screen on a 3440x1440 screen, --turbo, stage start, average ms per frame after 6600;
  60 fps has 16.7), Vulkan with the pack at 32:9, 3 runs each, taken in turns, nothing else busy: 7x 12.5-12.9
  (0-2 gaps over 20 ms in 1500 frames), 8x 15.1-15.3 (9-30 gaps). One run each: 32:9 4x 9.7, 21:9 4x 9.3 and
  7x 11.0; OpenGL, no pack, 21:9 2x 12.7, 4x 13.1, 7x 14.0. The same setting moves by 1-5 ms with what else the PC
  does: compare only runs taken in turns. So Match screen stops at 7x (MATCH_MAX). Weaker cards not tried.
  The final build (22:31, 3 runs, no other game open): 7x 11.3-11.7 ms, 0-4 gaps.
- Real-time runs of a whole stage on 2026-12-18 (night) are not usable as a comparison: the same settings gave
  2% and 32% of frames over 17 ms. Cause not known; another game may have been open, which was not recorded.
- Whole stage in real time, 32:9, 5120x1369 window, Match screen (7x), pack on: 39 of 12240 frames over 17 ms,
  none over 50 ms, 3 underruns.
- OpenGL closing, fixed: AMD's driver (atio6axx.dll) could spin while Windows unloaded it, after all of the game's
  own exit work (stack: main.c exit > LdrShutdownProcess > atio6axx). The game stayed open and could not be ended
  with taskkill /F, only by a restart. on_exit_report (main.c, the last exit handler) now ends an OpenGL run with
  TerminateProcess. Old code: 3 of 3 runs of 9000 frames hung; now 5 of 5 close. A card made from empty has the
  same 17 files, byte for byte, as a Vulkan run's. exit() is a macro (rt.h) so the exit code is kept.
- Not explained: 6 of 17 scripted Vulkan timing runs ended with no closing statistics on 2026-12-18
  (13:29-13:57); no crash dump, no driver reset logged, their logs lost. None of the 20 or so runs since.
- Vulkan on NVIDIA: the self-test wanted 0.5 drawn as exactly 128; a GTX 1080 gives 127 (0.5 * 255 = 127.5, Vulkan
  allows either), so every release since v0.1.5 fell back to OpenGL there. It now allows 1 of 255 a channel.
- Card choice (gs_vk.c pick_device): the first card in Windows' own order for this program (IDXGIFactory6, by speed, or
  by low power if chosen in Windows' graphics settings) that can show a window, tried on a small hidden one. Without
  that order: discrete, integrated, then most memory; drawing on the processor comes last. Not the first card Vulkan
  lists: NVIDIA's driver layer (VK_LAYER_NV_optimus) puts its card first for a program named wrc.exe. One certain card
  chosen in Windows 11 follows Windows' unspecified order: not tried.
- If no card can show a window, OpenGL draws. If the game's own window is refused later, a message says to choose
  OpenGL and the game ends with code 5 (it stayed black before). Tests: VK_FAIL_PRESENT=1 and =2.
- 2026-12-22, from an outside read-through (Antigravity), four small fixes: the menu shows "7x (4x in use)" after a drop
  for graphics memory, and Left/Right go on from the scale in use; a lost window surface is made again (tests:
  VK_FAIL_PRESENT=3; if that fails, gpu_stop); `scale = 4x` in wrc.ini is taken, and a value that is no scale is
  logged; mc.c checks the path length and the memory it asks for. MENU_DUMP saves the main page too.
- Vsync on a 240 Hz screen, fixed (user's hand test, 2026-12-23): Vulkan showed each picture hz/60 times and waited for
  each. At 240 Hz, 5120x1440, that held up the game: 1354 of 1826 frames over 17 ms, all 1140 of a repeat. Now once;
  the timer (kernel.c pace) keeps 60 a second. A race there: 0 of 5340 late. v0.1.9 has the same code. OpenGL still
  waits hz/60 refreshes in one swap: 5 of 1140 over 25 ms. 120 and 180 Hz not tried.
- Known limits: a texture or effect copy that gets no memory is asked for again at every draw that needs it.
- GTX 1080 checked: route pictures at 4x within 2 of 255 of the RX 7900 XTX's, but for 18 pixels on edges in one;
  pack on, saves the same, menu, full screen, 2x to 3x, menu exit, failed submit. Speed not known: the card here has 1
  PCIe lane of 16 and no screen (2x race: 15.7 ms a frame without a window, about 30 in a 3440x1440 one).
- Known, not fixed: at 3x, 5x and 7x, menus and HUD drawn at 1x can take the next texel (a tie in gs_draw.frag's u_snap
  sampling): 3x menus differ from 1x in up to 28,000 pixels on the RX 7900 XTX, 45,000 on the GTX 1080. 2x is the same on both.
- Doubled fine detail above 1x, fixed (gs_gl.c fs_src and shaders/gs_draw.frag, samplep): WRC copies each finished
  frame (fb 700, 448 lines) to the display (fb 0) with the linear filter and equal coordinates, so the GS blends each
  pixel half and half with its left neighbour. samplel() took that neighbour S samples away in the scaled picture, so
  everything showed twice, 10 screen pixels apart at 32:9, 5120 wide. A drawn picture read flat (FST) with the linear
  filter now blends neighbouring samples; where 2 rows go into 1, those 2, at odd and even S (review: a first version
  read one row of two at 3x, 5x and 7x). The half-size copies of the distance blur
  take the same path, so far scenery is sharper above 1x.
  Checked: 1x identical to before (17 pictures), Vulkan = OpenGL at 1x, 3x and 7x; 7x at 32:9 13.0 ms before, 13.1-13.3
  after. The 3x reference pictures (shots/heapw3) are from before this: new ones in shots/heapw3_2026-12-23.
- Known, not fixed: with "Menus and HUD: Original" the squeezed race HUD at 16:9, 21:9 and 32:9 loses columns; "At 3D
  resolution" does not (fixed in v0.1.12).

## v0.1.11: HUD position, map and sky in wide pictures (2026-12-23)
- HUD position (hud_position = centre | edges, menu and launcher; gs_gl.c hud_anchor): in wide pictures a squeezed piece
  is held at the middle, or at the side it stands on: left of x 150 (progress bar, map, place), right of 340 (times, rev
  counter, gear), else the middle (corner arrows, messages). A line of text moves as one, and a piece on a panel drawn
  before it goes with the panel (the replay's button bar). Pause menu and results have no 3D drawn in their picture and
  stay in the middle. "A picture" starts where the game clears depth to 0, not at a present: presents fall in the middle.
- Not HUD any more: dust and smoke (depth tested, not written) and the scene's flat shapes (sky band, shadows: no
  texture, no depth write, z above 0 and at most 0.0011; Q does not tell, it is 1 right after the clear). They were
  squeezed with the HUD: v0.1.10 shows a brown smear in the sky at the far left at 32:9 in places. The pause menu's
  title bar is told apart by its depth, 0.998.
- The map's grey ground is squeezed with the map. It is 512 lines high and was taken for a screen clear, so it stayed
  118 wide at the far left (v0.1.10 too). Told apart by the clip window: only the map draws inside one.
- Checked on the final build, edges: 16:9 and 21:9 in a race; at 32:9 a whole stage, split times, results, both replay
  cameras, split screen with "return to track", race into pause picture by picture (also with centre); 4:3 equals the
  reference on Vulkan and OpenGL (17 of 17). On earlier builds of this work: the record time in 1003 pictures in a row
  and both players' gear in 703; Vulkan against OpenGL at 32:9 (equal but for the sun's flare, which differs by as much
  in v0.1.10). Not looked at: other stages, championship screens, most in-race messages.

## v0.1.12: clean timer and rev counter in wide pictures (2026-12-24)
- Rough timer and rev counter in wide pictures with "Menus and HUD: Original" (layers_2d = native): squeeze_hud narrowed
  the HUD, then the 1x snap (rects_to_pixels, one texel per S x S block) ran on it, and columns of the letters and bars
  dropped. A batch that squeeze_hud moved now skips the snap and draws as at "At 3D resolution". That is the race HUD,
  and the menus over or after a 3D scene (pause, results), at 16:9, 21:9 and 32:9. 4:3 and menus with a video keep the snap.
- A bilinear filter on top was tried and left out: no difference seen at 2x and 32:9.
- Checked: window pictures, before and after, at 32:9 (2x, 4x), 21:9 and 16:9 (2x); 4:3 equals the reference on Vulkan
  and OpenGL (17 of 17); OpenGL equals Vulkan at 32:9 (3 of 3). At 32:9 native against scaled: pause 8 of 8 equal; a
  stage with results 40 of 48 equal, 8 differ only in the scene; split screen race differs only in the bottom row,
  which the menu before it left; results, replay and its menu 15 of 15 equal. Window pictures at 32:9 and 4x of the
  pause menu, results, replay and its menu: letters whole, no seams. The thin upright line under the left end of the
  replay's button bar is the game's own (1 pixel wide, also at 4:3); the snap used to drop it in wide pictures. Not
  looked at: other stages, championship screens, most in-race messages.
- A player's log (v0.1.10, GTX 960, Vulkan 2x): 890 frames over 50 ms in the run. The 16 race frames it details took
  about 80 ms, 72 ms of that waiting for the graphics threads, with no disc reads or shader builds. Not reproduced
  here, cause not proven; most likely the processor: the game's own work took 6.5 ms a frame there, 1.9 here
  (7800X3D), and a race frame here takes 23.5 ms of processor time over 3 threads (EE 3.7, VU 9.2, GS 10.6). The GS
  stage's profile is flat (nothing over 10%). Draw records, vertices and indirect commands in the card's memory:
  slower on the GTX 1080 (1 PCIe lane), left out.
- wrc.log now names the processor and, at exit, says what a late frame's time went on: processor time per thread,
  waiting for the card or the screen. The recording thread (VK_THREAD) stays on from 12 hardware threads. On from 4
  cores was tried and left out: held to 4 cores (RX 7900 XTX, 5 pairs of runs on a quiet PC), a race frame took
  10.1-10.8 ms without it and 9.1-15.2 with it.
- Menus read 14 page rows back from the card every frame (about 12 of 16 ms on the GTX 1080): gone in v0.1.13, see below.

## v0.1.13: sharp videos, fps counter, faster menus (2026-12-26)
- Menus waited for the card 14 times a frame. Their background video comes as 16x16 host->local transfers over the
  drawn picture (FBP 0x700, FBW 8), and gsgl_sync_vram read the page row under each back first, only for the transfer
  to replace those pixels. A target with the transfer's own layout is now left alone (gsgl_sync_vram_write): the
  upload puts just the rectangle in, and its rows stay marked as newer on the GPU. A transfer cut off early uploads
  only the pixels that arrived.
- Menus at full speed, 2x, frames 1400-2400: 8.9-9.3 ms before, 2.8-3.5 after on the RX 7900 XTX; 6.4-7.5 before,
  2.5-2.7 after on the GTX 1080. Read-back rows a frame: 14 before, 0 after.
- A read-back in the middle of a transfer (review) first uploads what arrived (gs_xfer_arrived), else it would write
  the old picture over it. Not seen in the game. Debug builds that read back, or cut off, every 16x16 block at row 8,
  pixel 5: 61 of 61 menu pictures equal; without the upload 44 differ.
- Checked: 17 of 17 reference pictures on Vulkan and OpenGL; menus against v0.1.12's drawing, equal: Vulkan 2x (61
  pictures). Before the review's fix also Vulkan 2x every 20 frames (122), Vulkan 4x at 32:9, GTX 1080 2x and OpenGL
  2x (61 each).

### Videos decoded by plain PC code
- runtime/video.c takes the place of ipu.c, the model of the PS2's video chip (commands, FIFOs, DMA channels 3/4,
  its own fiber). fn 0x184180 is the only function that used the chip after the set-up at the start; it is a HOOKS
  entry now, and main.c's ee_hook calls video_picture. The set-up (sceIpuInit, 0x192340) still runs: hw.c answers
  "not busy" and drops its writes. "hw: a transfer to the video chip was dropped" in a log = something else uses it.
- fn 0x184180(a0 = buffers {+0 DMA tag, +4 picture memory, +8/+12 DMA channels}, a1 = data, a2 = bytes, a3 bit 0 =
  which of the two pictures, 0x70000 apart). Data: 448 intra macroblocks, no headers; out: 1024 bytes of RGBA each.
- Checked against ipu.c: 11,815 coded pictures (intro, menus, loading; frames 148-12003), all pixels equal; 1.13 ms
  instead of 2.06 ms each. 11,820 damaged copies under address and undefined-behaviour checks: no error. Damaged data
  now leaves the rest of the picture as it was; ipu.c left the game waiting for the missing blocks.
- Boot, logos and intro (3600 frames): 86 pictures and 60 s of sound equal to v0.1.12's. So the stale half in the
  intro's sound ring (once per 5.3 s) is NOT changed by this.

### Sharp videos and the fps counter
- The turning cars of the car screen, the intro, the menu backgrounds and the map flights are all films of 512 x 224
  pixels, 60 pictures a second, made for an interlaced television: every other picture holds the lines between those of
  the one before. Two together are 512 x 448. videos = sharp (default) | original (menu "Videos", launcher).
- video.c: video_picture keeps the last 16 different pictures as brightness and colour planes (ring_put, the game's
  thread); video_hires (graphics thread) joins two and enlarges them to 1024 x 896. It shows the picture before the
  newest (one film picture later than the sound, 4 frames at most), as the partner may be the next one: the neighbour whose lines fit better.
  Which kind of picture has the upper lines is not in the data: judged by the fit, 3 to 7 votes to change.
  Moved edges are held to the lines around them; 16 x 8 pieces that still look like a comb come from one picture.
  Some films repeat a picture (10, 24, 25, 30 a second), with other bytes for the same pixels: compare the pixels.
  Not seen, from review: equal pictures in a 60-a-second film (black) can swap the kinds, plain lines for about 0.1 s.
- A gen/ from before v0.1.13 leaves the films undecoded (no hook in fn 0x184180): run regen.sh. The launcher does.
- gs_gl.c film_tex: the game uploads 448 pieces of 16 x 16 at 32-line steps and draws each over itself 32 high
  (2688 vertices). That draw takes the sharp picture instead. A picture not found in the ring is drawn as before; the
  "gs: ... video pictures drawn sharp" line of the log counts both.
- Checked: OpenGL and Vulkan equal (cars, intro; scales 1, 3, 4); 1.6 ms a picture on this PC; damaged data under
  address and undefined-behaviour checks. NOT better: films that were blurred when made (the menu backgrounds).
- show_fps = 1 (menu "FPS counter", launcher): new pictures a second, measured every half second, top left of the window.
- GS_SHOT_FULL=1 with GS_SHOT: every sample of the 3D resolution, not one a pixel. Works without a window.
- Hand test at 32:9 and 4x on Vulkan: passed. Not measured: slower PCs; there videos = original takes the work away.
