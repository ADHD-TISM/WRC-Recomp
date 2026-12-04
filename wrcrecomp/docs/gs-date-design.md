# GS destination alpha test (DATE): design notes (Codex, 2026-12-04)

**Status:** not implemented. Every run logs "gs: destination alpha test not
supported" (gs_gl.c, `st.date`).

**Measured 2026-12-04 (GS_DATE_LOG=1, Monaco route, 7000 frames):** one
DATE kind only:
- DATM 0 on a CT32 frame at 0, FBMSK 00ffffff (it writes alpha only);
- no blend, no texture, triangles, from frame 3809 (the loading globe)
  onward;
- no draw in the run blends with destination alpha (ALPHA C = 1).

An alpha-only write that nothing reads back does not change the picture, so
DATE is likely invisible in WRC. The open risk: that alpha could later be
sampled as a texture. Cross-check other rallies before closing.

**First step (was):** measure before building:
- which WRC draws use DATE, and with which DATM and frame PSM;
- whether they overlap writable A7 within a batch;
- whether dropping DATE visibly changes any picture.

If the effect is invisible (shadows already look right), keep it as a
known gap.

## Where DATE and DATM stop
1. `TEST_1` and `TEST_2` A+D writes go through `gs_write_reg` (gs.c) and
   bump `st_gen`.
2. `build_state` decodes bits 14 and 15 into `gs_draw_state.date` and
   `.datm`. Changing either bit splits a batch (`gsgl_draw` compares
   states).
3. `gsgl_flush_` builds `dev_batch`. DATE is used only for the warning, and
   DATM is never read. GL and Vulkan both draw without them.

## Recommended design: an ordered destination-alpha read
- **Flush:** add `date_mode` (0 off, 1 DATM 0, 2 DATM 1) and a destination
  image handle to `dev_batch`, from `FRAME.PSM`:
  - PSMCT32 tests A7;
  - PSMCT16 and 16S test stored bit 15, which maps to host A7 on upload and
    back on readback;
  - PSMCT24 always passes.
- **RGBA8 targets:** GPU-copy the affected rectangle, then sample the copy.
  - GL: `u_date_mode` and `u_date_tex` on unit 7. Use `texelFetch` at
    `gl_FragCoord` and discard on a mismatch before writing color or depth.
  - Vulkan: put the mode in the spare `i5.w` and the bindless index in the
    spare `t1.w`. The pipeline key and the draw-record size stay the same.
    Regenerate the shaders with `tools/vk_shaders_from_gl.py` and
    `tools/shaders.py`.
- **RGBA32F (wrap or FBMSK) draws:** sample the committed RGBA8 target while
  drawing into the float scratch image. The wrap begin, draw and end then
  move inside the group loop, with a resolve between dependent groups.
- **Ordering:** the GS tests each pixel against the frame as it was before
  that primitive. Keep primitive boundaries:
  - Split a batch into groups wherever an earlier primitive can change A7
    under a later one. Use conservative bounds: line coverage, scale,
    offset and scissor.
  - If A7 cannot change, one snapshot covers the whole batch.
  - Both AFAIL passes stay in primitive order.
- **Alpha rules:**
  - `FBMSK & 0x80000000` preserves A7.
  - With FBA, a successful write sets A7.
  - `RGB_ONLY` preserves alpha on PSMCT32; treat it as `FB_ONLY` on 16-bit
    frames.
- **CT24/CT32 aliases:** keep the high byte. Upload, download and writeback
  of the shared backing use CT32 storage.

## Alternatives
- **Same-image feedback:**
  - GL: `ARB_texture_barrier`, with a barrier between dependent draws.
  - Vulkan: needs `VK_EXT_rasterization_order_attachment_access` and an
    input-attachment variant. That means pipeline key bit 15, with `NKEY`
    grown to cover it.
- **Stencil prefill:**
  - Exact only while eligibility stays constant.
  - Needs depth-stencil formats that keep float depth, a seed pass, and
    stencil attachments for draws without Z.
  - Changes to FBOs, render passes, clears, readbacks and pipeline keys.

## Open questions
- How often WRC's DATE draws overlap writable A7, or need two AFAIL passes.
- Driver support and the speed gain of ordered feedback.
- Above 1x scale: per rendered subpixel, or the GS sample replicated? The
  exact readback picks the top-left subpixel.
- Codex noted in passing: the float resolve can hide masked alpha writes
  from later primitives. Check this while implementing.
