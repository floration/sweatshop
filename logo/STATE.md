# State

**Round 2 is open.** Posted 2026-12-25, waiting for five numbers. Do not start round 3 before the vote.

## Round 2

Picks: R1-10 Three Rails and R1-01 Color Bars. Two picks, so: 2 refined, 7 pushed, 7 crossed.
Ideas: `rounds/02/PLAN.md`. From here on round 02 is never changed.

- Refined: 1 Color Bars (from 1), 2 Three Rails (from 10)
- Pushed: 3 Ceiling Rail, 4 Rumpus Room, 5 Copper, 6 Fine Print (from 10); 7 Test Card, 8 Overprint, 9 In The Red (from 1)
- Crossed, 10 x 1: 10 Color Rails, 11 Side B, 12 Index, 13 Line Plan, 14 Loom, 15 High Rise, 16 Echo

- Votes: none yet
- Comments: none yet

## Round 1 (closed)

1 Color Bars, 2 Star Atlas, 3 Break It, 4 Drawing Office, 5 Pocket, 6 Quicksilver, 7 Building Blocks, 8 Type Plate,
9 Lantern, 10 Three Rails, 11 Big Box, 12 One Line, 13 Staring Contest, 14 Contour, 15 Night Drive, 16 Chisel

Ideas: `rounds/01/PLAN.md`. Pictures: `rounds/01/`. From here on round 01 is never changed.

- Votes: goochie: 10, 1. usbTypeF: did not vote.
- Comments: goochie: "10 and 1, rest is dev null"
- Final picks: 10, 1

## Rules learned from comments

- Everything else from round 1 is out (goochie, "dev null"). Do not bring back its looks: engraving, breakage, blueprint, pixels, chrome, toy blocks, brass plate, cut paper, software boxes, handwriting, faces, maps, art deco, chiseled stone.
- What the two survivors share (our reading, not a comment): flat color, square solid letters, strict stripes and bars, old catalog and TV graphics, no illustration inside the letters.

The fixed rules are in `CLAUDE.md`.

## How to build

- `./build.bat` renders the round named by `ROUND` in `tools/make.mjs` and prints BUILD OK. Unchanged pictures are skipped.
- Each concept is an entry in `tools/round01/`; a new round gets its own `tools/roundNN/index.mjs`.
- `tools/round02/core.mjs` has the letters as center lines and draws true parallel rails along them, each in its own color. Keep strokes under about 0.27 of the height or the G closes up.
- `obj/gray.png` (gray thumbnails) and `obj/icons.png` (all icons at 32 and 16) are only for checking.
- Headline names, alphabets, swatch labels and game titles shrink by themselves when too wide. Text inside banners does not.
- Polygons laid over a `vstroke` must run in the same direction, or the overlap turns into a hole.
