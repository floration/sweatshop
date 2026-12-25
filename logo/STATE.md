# State

**Round 3 is open.** Posted 2026-12-25, waiting for five numbers. Do not start round 4 before the vote.

## Extra batch 1 (open, beside round 3)

usbTypeF, 2026-12-25: "come up with some logos that arent scanline or modern goyslop, as just icon and as text".
Twelve marks, each only an icon and a wordmark, lettered so they don't clash with round 3's numbers. In `rounds/extra-01/`, drawn by `tools/extra.mjs` and `tools/extra01/marks.mjs`.

A Coil (snakes), B First Bug (moth), C Monk (illuminated), D Flash (tattoo), E Double G Ranch (branded leather), F Foundry (cast iron), G Chapel (stained glass), H Enamel (chipped sign), I Boneyard (skull and bones), J Putty (clay), K Signwriter (brush script), L Kustom (pinstriping)

- Comments: usbTypeF: "do some more i like C best but not in love". So C is the lead to follow, not a pick. Picked ones join the next round as full concepts, written as X1-A and so on.

## Extra batch 2 (open, beside round 3)

Twelve more around X1-C, asked for by usbTypeF on 2026-12-25. Old books, workshops and folklore, lettered on from batch 1. In `rounds/extra-02/`, drawn by `tools/extra.mjs` and `tools/extra02/marks.mjs`.

M Versal (red and blue capitals), N Scribe (black pen blackletter), O Marginalia (snail), P Island Book (knotwork), Q Woodcut (early print), R Sealed (wax seal), S Black Hours (C again: gold on black and teal), T Reliquary (gold and gems), U The Moon (fortune card), V Gaggle (geese as Gs), W Locksmith (key), X Paperback (80s fantasy, sword)

- Picks and comments: none yet. Written as X2-M and so on.

## Round 3

Picks: R2-02 Three Rails, R2-08 Overprint, R2-11 Side B. Three picks, so: 3 refined, 6 pushed, 7 crossed.
Ideas: `rounds/03/PLAN.md`. From here on round 03 is never changed.

- Refined: 1 Three Rails (from 2), 2 Overprint (from 8), 3 Side B (from 11, now greens)
- Pushed: 4 Double Stack, 5 Countdown (from 2); 6 Two Plates, 7 Spotlights (from 8); 8 Dashboard, 9 Home Run (from 11)
- Crossed: 10 House Line, 11 Long Tail (2 x 11); 12 Shared Wall, 13 Party Wall (2 x 8); 14 High Water, 15 Runoff (8 x 11); 16 Full House (2 x 8 x 11)

- Votes: none yet
- Comments: goochie sent a picture of 7 Spotlights: "make a grainy animated vhs style intro of this". Made as `intro/ggsoft-vhs.mp4`. That is interest in 7, not a vote.

Side job, a joke and not a concept: goochie asked for "the worst logo ever" (`worst/`, drawn by `tools/worst.mjs`). Nothing in it says anything about taste.

## Round 2 (closed)

Picks: R1-10 Three Rails and R1-01 Color Bars. Two picks, so: 2 refined, 7 pushed, 7 crossed.
Ideas: `rounds/02/PLAN.md`. From here on round 02 is never changed.

- Refined: 1 Color Bars (from 1), 2 Three Rails (from 10)
- Pushed: 3 Ceiling Rail, 4 Rumpus Room, 5 Copper, 6 Fine Print (from 10); 7 Test Card, 8 Overprint, 9 In The Red (from 1)
- Crossed, 10 x 1: 10 Color Rails, 11 Side B, 12 Index, 13 Line Plan, 14 Loom, 15 High Rise, 16 Echo

- Votes: goochie: 2, 8, 11. usbTypeF: did not vote.
- Comments: goochie: "2 8 11 are good but 11 is too atari colored"
- Final picks: 2, 8, 11

## Round 1 (closed)

1 Color Bars, 2 Star Atlas, 3 Break It, 4 Drawing Office, 5 Pocket, 6 Quicksilver, 7 Building Blocks, 8 Type Plate,
9 Lantern, 10 Three Rails, 11 Big Box, 12 One Line, 13 Staring Contest, 14 Contour, 15 Night Drive, 16 Chisel

Ideas: `rounds/01/PLAN.md`. Pictures: `rounds/01/`. From here on round 01 is never changed.

- Votes: goochie: 10, 1. usbTypeF: did not vote.
- Comments: goochie: "10 and 1, rest is dev null"
- Final picks: 10, 1

## Rules learned from comments

- Everything else from round 1 is out (goochie, "dev null"). Do not bring back its looks: engraving, breakage, blueprint, pixels, chrome, toy blocks, brass plate, cut paper, software boxes, handwriting, faces, maps, art deco, chiseled stone.
- usbTypeF does not want scan lines, stripes or flat modern logos. goochie keeps picking them, so the next round needs both kinds until they agree.
- No Atari colors: never red, orange or yellow and blue stripes side by side on cream or black (goochie on R2-11). Stripes come in one color family, or in one color.
- Out since round 2: signal color bars, test cards, level meters, circuit traces, touching 70s stripes, transit maps, weaving, tiles, letters hanging from a rail, all-rail tall letters, echo trails.
- What the round 1 survivors share (our reading, not a comment): flat color, square solid letters, strict stripes and bars, old catalog and TV graphics, no illustration inside the letters.

The fixed rules are in `CLAUDE.md`.

## How to build

- `./build.bat` renders the round named by `ROUND` in `tools/make.mjs` and prints BUILD OK. Unchanged pictures are skipped.
- Each concept is an entry in `tools/round01/`; a new round gets its own `tools/roundNN/index.mjs`.
- `tools/round02/core.mjs` has the letters as center lines and draws true parallel rails along them, each in its own color. Keep strokes under about 0.27 of the height or the G closes up.
- `tools/round03/core.mjs` is the newest copy: the G ends in a flat cut, plus `area` (clip to letters), `ink` and `lamp` (colors that mix). Copy it for the next round.
- `numFont` must be the headline or text font of the concept, or the number falls back to a default font.
- `tools/glyph.mjs` reads letter outlines from our own fonts (`word`, with bending) and has `lit`, a filter that lights a shape like clay, iron or gold.
- `tools/pen.mjs` draws our own letters by hand: `textura` and `uncial` with a flat nib, `lombard` as painted capitals (only the letters of GGSoft so far).
- `tools/extra.mjs` renders only the newest extra batch. Change the import and the folder for the next one.
- `tools/intro.mjs` draws the VHS intro (picture and sound) and packs it with ffmpeg, only when the script changed. 640x480 made bigger to 960x720, 60 fps, 8.6 s. Reviewed and improved once on usbTypeF's request (faster lock, wide beams, STOP ending, logo as first frame, more sound above 200 Hz). 1280x960 was tried: under 8 MB the grain turns into worms, so stay at 960x720. Look at `obj/intro-frames.png`, `obj/intro-lock.png`, `obj/intro-sound.png` and the still at full size after a change.
- `tools/intro-clean.mjs` is the same animation without the tape (goochie asked for it): `intro/ggsoft-clean.mp4`, 1440x1080, 60 fps, 7.7 s, fades instead of static, clean sound. The scene and the notes are copied from `intro.mjs`, so change both. Look at `obj/intro-clean-frames.png` and `obj/intro-clean-hit.png`.
- `obj/gray.png` (gray thumbnails) and `obj/icons.png` (all icons at 32 and 16) are only for checking.
- Headline names, alphabets, swatch labels and game titles shrink by themselves when too wide. Text inside banners does not.
- Polygons laid over a `vstroke` must run in the same direction, or the overlap turns into a hole.
