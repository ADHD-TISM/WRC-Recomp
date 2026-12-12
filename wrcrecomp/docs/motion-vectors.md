# Motion vectors for FSR 2/3, DLSS, XeSS: finding (2026-12-12)

**Answer: motion vectors can be derived, but not from the VU1 output alone.** Nothing is built. Building them is the
owner's decision.

## Why the output alone is not enough

- A VU1 program sends screen-space vertices (XYZ, ST/Q, colour) with XGKICK. A vertex carries no object or vertex ID.
- The clipper (programs 0x40 and 0x408) adds and removes vertices, so the order in one frame does not match the next.

## Three routes

| Route | What it gives | Cost | Gap |
|---|---|---|---|
| A. Camera only: GS depth + this and last frame's view-projection matrix | Correct vectors for road and scenery | Smallest | Cars, people, particles move wrongly; mask them |
| B. A, plus one matrix per object | Correct vectors for rigid objects too | Medium to large: find each program's matrix, match objects between frames | Particles and anything that deforms |
| C. Run each VU1 program twice (old and new matrix) | Per-vertex vectors | Largest: 16 recompiled programs, plus the same object matching | Particles |

## Also needed, for any route

- Sub-pixel jitter of the 3D projection each frame.
- A HUD-free colour and depth picture. The new 2D rule (Q = 1 rectangles) tells the layers apart.

## Not verified

- `NOTES.md` puts the projection matrix at VU1 data qw 730-737. Nobody has checked that it holds in every program.
- The work needed per program for route B or C.
- DLSS needs an NVIDIA card. This PC has an AMD RX 7900 XTX.

## Suggestion

Start with route A and FSR 2, only if internal resolution 4x plus FSR 1 is not good enough.
