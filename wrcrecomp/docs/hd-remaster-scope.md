# HD remaster: what it would take

Status 2026-12-12. A scope only; nothing here is built. Effort figures are estimates, not measurements.

## Already there

- 3D at up to 8x the PS2 resolution, with sharper downscaling and FSR 1.
- 16:9, 21:9 and 32:9 (the HUD and menus still stretch).
- 60 frames per second on stages, the game's own rate.

A higher resolution alone shows the PS2 art more sharply: small textures look soft, models keep their polygons.

## Steps, in order of visible gain for the work

| # | Step | What it takes | Effort | Risk |
|---|------|---------------|--------|------|
| 1 | HUD and menus at their own shape | Squeeze 2D drawing for wide screens | 2 to 4 days | Telling HUD from full-screen effects |
| 2 | Texture dump | Write each decoded texture to a PNG, named by a hash (`gs.c` `gs_decode_texture`, called from `gs_gl.c`) | 1 to 2 days | Low |
| 3 | Texture replacement | Load a PNG by that hash instead, larger than the original; mipmaps; a memory limit; load in the background | 1 to 2 weeks | Palette variants, atlases, textures the game writes during play |
| 4 | Make the textures | Upscale the dumped textures (an upscaling model), then fix the bad ones by hand | Days with a model; weeks by hand | Text, signs and logos upscale badly |
| 5 | Anti-aliasing, anisotropic filtering | FXAA or MSAA; sharper road at a distance | 3 to 5 days | Low |
| 6 | Videos | Decode, upscale once on the player's PC, play the new file | 1 week | Sound sync |
| 7 | Draw distance and detail | Find the game's level-of-detail and fog limits | 1 to 3 weeks | Unknown code; frame time |
| 8 | Lighting and shadows | Needs depth and camera data (see `motion-vectors.md`); shader work | Weeks | Changes the look; high |
| 9 | New car and stage models | Decode the model format inside `DVD.DAT`, then make new art | Months | The format is unknown; needs an artist |

Steps 1 to 5 give a clear "HD" result. Steps 7 to 9 make a remake of the art, not a remaster.

## Legal limit

The project includes no game data. Upscaled game textures and videos are still the game's art, so we do not ship
them. The options:

- The player's PC makes the HD textures from their own disc (a setup step).
- The player installs a pack that someone else made; the project ships only the loader.

## Known unknowns

- The number of different textures in the game (one race run decodes about 4,000 times, many of them repeats).
- How `DVD.DAT` (2.7 GB, one archive, index in `DVD.BIN`) is laid out.

## First step if the owner agrees

Step 2, the texture dump. It shows the real texture count and sizes, which fixes the estimates for steps 3 and 4.
