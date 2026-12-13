# Widescreen 21:9 and 32:9: plan (not started)

Status 2026-12-12. Checklist section 5. Steps 1 and 2 are done (the owner agreed). Steps 3 to 5 are not started.

## What exists

16:9 uses the game's own option (Options > Graphics > widescreen). The game draws an anamorphic 16:9 view into
its 4:3 frame, and the runtime shows that frame at 16:9 (`main.c` `ws_sync`). There is no wider view than that.

## Steps

Each step is one commit, checked with pictures from the reference route.

1. **Find the projection.** Done; see "Step 1 result".
2. **One ratio value.** Add `aspect = 4:3 | 16:9 | 21:9 | 32:9 | stretch`. Scale the horizontal field of view from
   the value found in step 1 (vertical view unchanged), and present the frame at that ratio.
3. **Culling.** Drive the stages at 32:9 and look for objects that appear or vanish at the edges. Widen the game's
   view frustum at its source. This is the step with the most risk: VU1 programs also clip, and their limits may
   be built into the program data.
4. **Sky, effects and split screen.** Check the sky, weather, dust, shadows, the replay cameras and both halves of
   two-player mode.
5. **HUD and menus.** Keep menus at 4:3 with bars. Keep the HUD at 4:3 or 16:9 positions first; moving each HUD
   element to the screen edges is a later, separate step.

## Step 1 result

Addresses are for SLUS-20419.

| What | Where |
|------|-------|
| Set a camera's aspect | `fn_001609b0(camera, f12 = aspect)` |
| Set aspect and field of view | `fn_001608a0(camera, f12 = aspect, f13 = degrees)` |
| The camera's aspect | camera + 0x3d4 (field of view at + 0x3e0) |
| "Is widescreen on" | `fn_00139850(settings)` returns the word at settings + 0x28 |
| The race view's aspect | copied from object + 0xc68 (`fn_00121560`); global 0x22df54 |

The game picks 4/3 (`0x3faaaaab`) or 16/9 (`0x3fe38e39`) from the widescreen setting and gives it to the two
setters. In a race run the calls returned to `0x001b2a04`, `0x00121734`, `0x00121780` and `0x0012d8f0`; other
callers of the setters exist and were not reached. One path in `fn_00121560` (call at `0x001217b8`) sets 4/3 whatever the option says.

Probe (temporary edit of the generated code, not committed): with 16/9 replaced by 43/18 in both setters, the
race view is wider at both sides and the vertical view is unchanged. One frame of the first stage shows
spectators and boards out to the edges. The HUD stretches with the frame.

Not checked: culling while driving, sky and effects, replay cameras, split screen, menus at 21:9. The other
widescreen reads (`fn_001be590`, `fn_001be9f0`, `fn_001e4ac0`, `fn_001e4bd0`) are not traced; they may lay out
2D parts.

Step 2 therefore needs: the two setters in `tools/recomp_ee.py` `HOOKS`, the ratio in `main.c` `ee_hook`, a
present aspect that follows it (`ws_active`, `gs_gl.c`), and a regen.

## Limits

- At 4x full screen on the test PC, OpenGL uses about 11 ms of GPU time per frame (limit 16.7 ms). A wider view
  draws more: measure 21:9 at 4x before offering it as a default.
- 32:9 is P1 in the checklist; 21:9 is P0.

## Owner decision

Start step 3 (culling while driving), or stop here.
