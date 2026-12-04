# Codex review request: WRC runtime fixes, 2026-12-04

**What to do:** review the changes listed below for bugs. Read the code only:
do not edit, build or run anything. Report findings ranked by severity, each
with file:line and a concrete failure scenario. For each numbered part, say
plainly if it is clean.

**Where:** the repository root is
`C:\Users\Destroyer\Downloads\Compressed\WRC - World Rally Championship (USA)`.
The code is in `wrcrecomp/runtime/`. The range is `9345d49..HEAD`; the present-rectangle fix (part 7) is in the commit
that adds this report. Compare with:

    git diff 9345d49..HEAD -- wrcrecomp/runtime

**Context:** this is a static recompilation of a PS2 game to C for Windows.
- The EE (main CPU) runs on the main thread, which also owns the game window.
- Graphics run on GS stage threads (`gsthread.c`), drawing through Vulkan
  (`gs_vk.c`) or OpenGL (`gs_gl.c`).
- The IOP (sound/disc CPU) is HLE in `iop.c`. Its threads are Windows fibers
  on the main thread. EVO_OPT4.IRX, the game's sound and DVD driver, runs
  recompiled in `gen_iop/iop_evo_opt4.c`.
- The audio thread (`spu2.c`) plays a ring that the emulator fills.

Codex reviewed parts 1–4 in earlier rounds, through relay sessions. Parts 5–7
are not reviewed yet. Part 5 missed its review because Codex hit its usage
limit.

## 1. Vulkan pipeline cache and warm-up: `gs_vk.c` (commit 5f54fcc)
- **What it does:**
  - A `VkPipelineCache` is loaded from `vk_pipelines.bin` (cwd is the disc
    folder) after a header check, and saved at exit through a temp file.
  - The keys used are saved to `vk_pipelines.bin.keys`.
  - A background thread (`warm_main`) builds the saved keys plus 17 built-in
    keys at start-up.
  - Pipelines live in a lock-free table: `ptab[1<<15]`, set by
    InterlockedCompareExchangePointer.
  - Failures are marked in `pfail`: 255 means permanent; out-of-memory
    errors retry after 120 frames, 8 times at most, through a CAS loop.
  - A refused key skips its draws, and `vkd_resolve` returns early.
- **Why:** the driver needed 30–370 ms per new pipeline mid-game, which froze
  a menu for about 1 s.
- **Already reviewed:** the dead handle at the 512-entry cap (now a table),
  the retry storm, transient-failure latching, the pfail race, and CAS
  memory order.

## 2. Audio drift resampling: `spu2.c`, `audio_thread` (5f54fcc)
- **What it does:**
  - Linear interpolation with a 16.16 phase. The step is
    `65536 + clamp(backlog_err/16, -64, 200)`.
  - The drift count is net source frames minus frames played.
  - A waveOut header that Windows rejects keeps its slot.
- **Already reviewed:** reading past `wr`, the phase reset, the 64-bit
  products, and the accounting.

## 3. IOP threads and heap: `iop.c` (5f54fcc)
- **What it does:**
  - `drop_fiber()`: StartThread, TerminateThread (thbase 10) and
    DeleteThread (thbase 5) delete the old fiber. A reused slot used to
    resume the old movie feeder's continuation.
  - DeleteThread frees the stack and ends a live worker, kept for
    EVO_OPT4's clip stop at 0x85744.
  - Thread calls return kernel errors -406, -407, -413 and -414.
  - WakeupThread rejects bad IDs.
  - `iop_reset` clears `evf[]`, `trans_h` and the block streams.
  - The heap returns 0 when full, as the real AllocSysMemory does.
  - Block-transfer interrupts are raised once per half of the ring.
- **Already reviewed:** two rounds, ending clean on the clip-stop path.

## 4. Settings: `config.c`, `menu.c` (5f54fcc)
- **What it does:**
  - `wrc.ini` is created when missing, and never replaces a file that
    appears in the meantime.
  - Dirty marks are kept until a save succeeds, also across reopening the
    menu.
- **Already reviewed:** clean, after the reopen fix.

## 5. Menu input: `menu.c`, `pad.c`, `gs_gl.c` WM_CLOSE (5f54fcc): NOT REVIEWED
- **What it does:**
  - The menu ignores pads while the window is unfocused. `pad_prev = 0xffff`
    makes held buttons need a release first, and capture restarts.
  - Start+Back counts per pad (`pad_menu_buttons2`, `CHORD`), both in the
    menu and for opening it.
  - `menu_slots()` decides which pads the menu owns. `pad_capture` and the
    new `pad_owned_active` use it.
  - Resume waits for triggers and sticks too (`held_any`).
  - `menu_save_pending` returns 1 (saved), 0 (nothing to save) or -1
    (failed). Exit then needs one more press, shown as "Settings NOT saved".
  - WM_CLOSE asks with a MessageBox, guarded against re-entry by `asking`.
  - A failed `CreateDIBSection` in `menu_render` is retried on the next draw.
- **Check:**
  - The g_cfg.pad2 modes 0, 1 and 2, and gamepad = 0 (slot 0 only while the
    menu is open).
  - The waiting/retry_at logic in `pad_menu_buttons2`.
  - Edge detection after a capture, and the d-pad repeat.
  - WM_CLOSE runs inside `gsgl_pump` on the EE thread, possibly inside the
    menu loop or inside a GS wait (see part 6). Can `exit()` from there
    deadlock in atexit (`vk_atexit` calls `gst_sync`)?
  - Callers of `menu_save_pending` that rely on its old boolean result.

## 6. Window-thread waits serve sent messages: `gsthread.c`, `gs_gl.c` (f7cc506): NOT REVIEWED
- **What it does:** `ring_wait_space` on the window thread (`g_wnd_thread`)
  uses `MsgWaitForMultipleObjectsEx(QS_SENDMESSAGE)` plus
  `PeekMessage(PM_NOREMOVE | PM_QS_SENDMESSAGE)`. That way a driver's
  SendMessage from the graphics thread cannot deadlock against `gst_sync`.
- **Check:**
  - Re-entrancy: a sent message reaches `wndproc` while the EE is inside a
    GS wait. Which handlers can run there (WM_SIZE, WM_CLOSE from
    DefWindowProc, WM_ACTIVATE)? Can any of them call back into the GS
    queue, the menu or `exit()`?
  - Does PM_NOREMOVE with PM_QS_SENDMESSAGE dispatch every pending sent
    message?
  - Timing: does a 1 ms wait still hold?
  - Is `g_wnd_thread` set before any wait that needs it?
- **Tested:** 12 external SetWindowPos resizes and a WM_CLOSE. Each resize
  returned in about 40 ms, the game exited in 180 ms, and no frame was slow.
  This AMD driver never sends such messages, so the deadlock itself was not
  reproduced.

## 7. Skip intro, WRC_SET, slow-frame report, present rectangle (77e5086 and the commit that adds this report): NOT REVIEWED
- **Skip intro:**
  - `iop.c cd_read` marks reads of DVD.DAT sectors 187594–202475, the intro
    movie on SLUS-20419 v1.00, in `g_intro_read_frame` and `g_intro_reads`.
  - `pad.c intro_press` holds X for 6 frames once the intro has streamed for
    20 frames and 5 reads. It retries after 90 frames, 3 times at most.
  - The game reads the intro's head once at boot, around frame 148, with
    2 reads.
  - The menu item "Skip intro movie" maps to `skip_intro` in `wrc.ini`.
  - The Mat Hoffman 2 `.PSS` hook in `cdvd.c` is removed.
  - Check: can X ever reach the main menu or another screen? Look at the
    retry after a successful skip, and at an attract-mode replay of the same
    stream.
- **WRC_SET:** `config.c config_env` uses strtok on a local copy and is
  never saved.
- **Slow-frame report:**
  - `kernel.c frame_stat` logs frames over 40 ms (20 at most) with deltas of
    `g_ee_gs_wait_ticks` (gsthread.c `ee_wait`), `g_cd_read_ticks` (iop.c
    `cd_read` wrapper) and `vkd_pipe_ms()`, which is a racy double read.
  - Check: wrong deltas around the boot early return.
- **Present rectangle (working tree):** in `gs_vk.c vkd_present`, after the
  swapchain is ensured, the picture rectangle is scaled from the caller's
  client size to `sext` and clamped. Check the Smooth path (`draw_screen`
  viewport and scissor) and the menu rectangle.

## Not in scope
- The frame-420 hitch is not reproduced. The slow-frame report is meant to
  catch it.
- A fragmented IOP heap can defeat EVO_OPT4's half-of-free fallback. The real
  PS2 has the same limit.

## How the changes were checked (no Codex runs needed)
- **Routes:** World Rally Championship and Single rally reach Monte Carlo
  stage 1, and all screenshots match the reference byte for byte (17–34 per
  check).
- **Real time, in a window:** 0 underruns and 0 frames over 17 ms. The
  scripted menu test passed, and the user's `wrc.ini` was untouched.
- **Skip intro:** X at frame 1051, and the main menu by frame 1080, in turbo
  and in real time.
