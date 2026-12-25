# State

**Round 1 is open.** Posted 2026-12-25, waiting for five numbers. Do not start round 2 before the vote.

## Round 1

1 Color Bars, 2 Star Atlas, 3 Break It, 4 Drawing Office, 5 Pocket, 6 Quicksilver, 7 Building Blocks, 8 Type Plate,
9 Lantern, 10 Three Rails, 11 Big Box, 12 One Line, 13 Staring Contest, 14 Contour, 15 Night Drive, 16 Chisel

Ideas: `rounds/01/PLAN.md`. Pictures: `rounds/01/`. From here on round 01 is never changed.

- Votes: none yet
- Comments: none yet

## Rules learned from comments

None yet. The fixed rules are in `CLAUDE.md`.

## How to build

- `./build.bat` renders the round named by `ROUND` in `tools/make.mjs` and prints BUILD OK. Unchanged pictures are skipped.
- Each concept is an entry in `tools/round01/`; a new round gets its own `tools/roundNN/index.mjs`.
- `obj/gray.png` (gray thumbnails) and `obj/icons.png` (all icons at 32 and 16) are only for checking.
- Headline names, alphabets, swatch labels and game titles shrink by themselves when too wide. Text inside banners does not.
- Polygons laid over a `vstroke` must run in the same direction, or the overlap turns into a hole.
