# Widescreen 21:9 and 32:9: plan (not started)

Status 2026-12-12. Checklist section 5. Work starts only when the owner agrees.

## What exists

16:9 uses the game's own option (Options > Graphics > widescreen). The game draws an anamorphic 16:9 view into
its 4:3 frame, and the runtime shows that frame at 16:9 (`main.c` `ws_sync`). There is no wider view than that.

## Steps

Each step is one commit, checked with pictures from the reference route.

1. **Find the projection.** Compare EE RAM with the game option off and on, then trace the writer of the changed
   values. Result: the function and the values that set the horizontal field of view. Unknown today.
2. **One ratio value.** Add `aspect = 4:3 | 16:9 | 21:9 | 32:9 | stretch`. Scale the horizontal field of view from
   the value found in step 1 (vertical view unchanged), and present the frame at that ratio.
3. **Culling.** Drive the stages at 32:9 and look for objects that appear or vanish at the edges. Widen the game's
   view frustum at its source. This is the step with the most risk: VU1 programs also clip, and their limits may
   be built into the program data.
4. **Sky, effects and split screen.** Check the sky, weather, dust, shadows, the replay cameras and both halves of
   two-player mode.
5. **HUD and menus.** Keep menus at 4:3 with bars. Keep the HUD at 4:3 or 16:9 positions first; moving each HUD
   element to the screen edges is a later, separate step.

## Limits

- At 4x full screen on the test PC, OpenGL uses about 11 ms of GPU time per frame (limit 16.7 ms). A wider view
  draws more: measure 21:9 at 4x before offering it as a default.
- 32:9 is P1 in the checklist; 21:9 is P0.

## Owner decision

Start step 1, or leave widescreen at 16:9.
