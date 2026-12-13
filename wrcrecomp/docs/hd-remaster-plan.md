# HD remaster: detailed plan

Status 2026-12-13. Phases 0 and 1 are built (`runtime/texpack.c`); phases 2 to 7 are not. `hd-remaster-scope.md` is the short version.
"Measured" figures come from this PC and this disc. "Estimate" figures are not measured.

## 1. What we measured

| Fact | Value | How |
|------|-------|-----|
| Different textures, menus + all of stage 1 | 173 (22 menus, 151 race), 29 MB as RGBA | temporary dump in the runtime, 14,000 frames, autopilot |
| Their sizes | 256x256: 82; 128x128: 82; 64x64: 7; 2 larger | same |
| Their format | 171 of 173 are 8-bit palette | same |
| Game data | `DVD.BIN` is a list of 14,208 files in `DVD.DAT` (offset, size, hash) | read and checked: the files are contiguous |
| Videos | 47 files, 2.2 GB of the 2.8 GB, 104,466 frames, 512x224 or 512x256 | file headers |
| Bitmap files on the disc | 470 `BM` files (406 are 256x256) | file headers |
| Textures readable straight from the disc | Not yet: 1 of 173 matched a `BM` file colour for colour | histogram match |

Seen in the dump: road, snow, rock and sky tiles; sponsor boards; car liveries and interiors; spectators; faces of
drivers; fonts; logos; the HUD's pace-note arrows.

A championship drive by the autopilot (999,940 frames, 60 stage finishes, 2026-12-13) with the dump on wrote
**1,350 different textures**, 45 MB of PNG files, with no crash. It covers the championship only, with one car and
one card: other cars, two-player mode and the other menus will add some.

## 2. Design

```
play or autopilot --> dump: <hash>.png  --> upscale on the player's PC --> pack folder
                                                                            |
game draws a texture --> hash --> pack has it? yes: use the large one; no: use the original
```

- **Hash** the decoded pixels and size. Palette changes then give different hashes, which is correct.
- **Hook** one place: after `gs_decode_texture` (`gs.c`), in the texture cache of `gs_gl.c`. Both renderers use it.
- **Pack** = a folder of PNG files named by hash, in the game folder. No pack means the game is unchanged.
- **UVs** do not change: the game's coordinates are relative to the texture, so a 1024 image replaces a 256 one.
- **Load** on a worker thread. Draw the original until the large one is ready. Give the cache a memory limit.
- **Mipmaps** are needed, or distant road shimmers.

## 3. Phases

Each phase ends with a test that can fail. Effort is an estimate.

| Phase | Work | Ends when | Effort |
|-------|------|-----------|--------|
| 0 | Dump as a setting: PNG, list with size, format, first frame | A stage drive writes each texture once | 1 to 2 days |
| 1 | Replacement loader, mipmaps, memory limit, both renderers | A hand-painted test texture shows on the road; no pack = picture identical to today | 4 to 7 days |
| 2 | Upscale tool: run a model over the dump, keep alpha and tile edges | Stage 1 looks clean in pictures; no seams on road tiles | 3 to 5 days |
| 3 | HUD and fonts: redraw the fonts and arrows; keep the HUD's shape at 21:9 and 32:9 | Menus and HUD are sharp and not stretched | 4 to 8 days |
| 4 | Coverage: autopilot drives every rally with the dump on; review the worst textures | The count stops growing | 2 to 3 days, mostly unattended |
| 5 | Setup step for players: dump, upscale, install | A clean install makes its own pack | 3 to 5 days |
| 6 | Videos: decode with the game's own IPU code, upscale once, play the new file | 1 video plays in time with its sound | 1 to 2 weeks |
| 7 | Anti-aliasing and sharper distance filtering | Pictures, and frame time within 16.7 ms | 3 to 5 days |

Phases 0 to 3 give a visible HD game. Total for 0 to 5: about 3 to 5 weeks.

Phases 0 and 1, checked 2026-12-13: with no pack, 17 of 17 reference pictures are identical to the release on
both renderers. A painted 4x pack of 117 textures (a menus-to-race drive) showed on road, car, signs and loading
screen, identical on both renderers. 398 MB at most; with `texture_memory = 64` it dropped and reloaded pictures
without an error. Not tried: a pack made by an upscaling model, other rallies, 8x pictures.

Phase 2, 2026-12-13: `tools/hdpack.py` makes the pack (wrapped borders, colour bleed, linear alpha, a keep list
for faces and logos). Checked with a stand-in upscaler and in plain mode. Not run with a real model yet.

Phase 2 with a real model, 2026-12-13 (Real-ESRGAN ncnn 20220424, `realesrgan-x4plus`, RX 7900 XTX): 1,350
pictures in about 4 minutes, 858 MB, 0 failures. The model alone removed the grain of gravel and rock; the tool now
adds the original's grain back (`--grain 0.7`). Treating every edge as tiling made a line on the road; edges are now
judged per direction. At the start of a stage the gain in the picture is real but modest. Real time at 4x full
screen: 1 to 2 late frames with the pack and no sound gaps (0 without it), after limiting uploads to one large
picture a frame. 14 pictures with faces are listed to stay unredrawn (`textures\keep.txt`).

Phase 3, 2026-12-13: 2D drawing keeps its shape at 16:9, 21:9 and 32:9 (`gs_gl.c` `squeeze_hud`, wrc.ini
`hud_shape = keep | stretch`): it is squeezed to the middle, 4:3 wide. Full-width pieces (backgrounds, bars, fades)
keep the full width. A texture pack's pictures are no longer held to the PS2 sample in menus and HUD. Checked at
4:3, 16:9, 21:9 and 32:9 on the menus-to-race route and at 21:9 on a drive with the sun in view; 4:3 is identical
to the release without a pack. Not done: moving HUD parts to the screen corners, redrawn fonts, results screens,
replays, split screen.

HD pack at 21:9, 4x full screen (2026-12-13, 3 runs each, pack and no pack in turn, Vulkan): over the race,
pictures shown more than 20 ms late: 3, 2, 3 with the pack; 3, 5, 4 without. Sound gaps before the last frame: 0 in
all 6. At the start of a stage: 6, 5, 7 late pictures against 1, 1, 2: each 1024 x 1024 picture costs about 2.4 ms
to set up (7 Vulkan images, each its own allocation). The exit report's "frames over 17 ms" is not a measure here:
once one stall fills the frame queue, the emulator thread waits for the graphics thread to free a frame slot and counts that wait. One image with
mip levels per picture would cut the stage-start cost.

Done since: each pack picture is one image with mip levels. 3 more runs each (21:9 4x): late pictures at a stage
start 4, 4, 4 with the pack (before 6, 5, 7) against 2, 1, 1 without. Two of 3 pack runs had no late frame and no
sound gap; the third ran while the PC was busier (281 late frames, 2 sound gaps).

Results screen, replays (2026-12-13, 16:9, 21:9, 32:9) and split screen (21:9, 16:9, 32:9) look right. The 3D car
in the menus is a video, not a 3D model, and was stretched; menus and videos are now shown at 4:3 with bars, and
3D scenes wide.

## 4. Hard points

1. **A player's setup cannot dump by itself yet.** The textures appear only when the game draws them. Options:
   - the autopilot drives every rally during setup (unattended; hours; estimate);
   - the game dumps while the player plays and upscales between sessions;
   - we decode the disc's own formats (7,468 files of one unknown type are the likely holders). Best result,
     unknown work: budget 1 to 2 weeks to find out.
2. **Faces and logos.** An upscaling model invents detail. Drivers are real people, and sponsor names must stay
   correct. Use plain resampling or hand work for these; use the model for road, rock, snow and sky.
3. **Tiles.** The model must see each tile wrapped round its edges, or seams appear.
4. **The upscaling tool.** A candidate is Real-ESRGAN (Vulkan build, runs on AMD, NVIDIA and Intel). Its licence and
   download size need a check before we depend on it.
5. **Videos.** 104,466 frames. Estimate: several hours per player to upscale, several GB of disk. Offer it as a
   separate, optional step.
6. **HUD.** The code already tells flat 2D shapes from 3D (`gs_gl.c` `flat_rects`). Full-screen effects are flat
   too and must not be squeezed.

## 5. Legal

Upscaled textures and videos are the game's art. The project ships tools only; each player's PC makes its own pack
from their own disc. We publish no pack and no screenshots of extracted textures as files.

## 6. Not in this plan

New car or stage models, new lighting, and new shadows. Those are a remake; see `hd-remaster-scope.md` steps 7 to 9.

## 7. Owner decisions

1. **Look:** faithful (the same art, sharper), or a new art style?
2. **First release:** phases 0 to 3, or wait for phase 5 so players get it without extra work?
3. **Videos:** in or out?
