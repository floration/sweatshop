# GGSoft brand rounds

GGSoft is a two-person software and gaming company. This project finds its brand by voting:

1. Make 16 complete brand concepts.
2. goochie and usbTypeF vote for the best 5.
3. Make 16 new ones based on those 5.
4. Repeat until they name a winner, then build the final pack.

## What to do when a message comes in

Read `STATE.md` first. It holds the round number, the votes and what was said about each concept. If it doesn't exist, this is round 1.

| The message | What to do |
|---|---|
| "go", "start", or similar, with no round yet | Make round 1 |
| Five numbers | Record the vote, make the next round |
| Fewer than five numbers | Record it, make the next round from those |
| Two different votes | See "Counting votes" |
| Comments without numbers | Record them, and ask for the vote if one is still open |
| "X wins", "go with X" | Build the final pack from X |

Never choose the five yourself, and never start a new round while a vote is open unless told to.

## Know the company first

Before round 1, look at the real work. The concepts should come from what GGSoft makes, so each one names the projects it draws on.

- `../README.md` describes every project.
- **Tools:** ggpaint, ggcanvas, ggsculpt, ggscapes, ggshaders, ggtexture, ggtracker, ggmusic, gginstruments, ggdice, ggtext, ggdesk. The brand has to work as a family name for these.
- **Games:** a wide range, for example BREAK IT, HEARTWOOD, GRIM TROOP, LIQUIDUS, SOKOBANBAN, CURIO, AREA 69, CARLAND, murk, hangtown, duel. Look at their screenshots where a folder has them.
- **What they have in common:** raw C++ and Vulkan with no outside libraries, small single exe files, real physics and simulation, sound and fonts made from scratch, odd humor, and a love of old hardware and software.
- `../fonts/` has 260 original typefaces. `../fonts/index.html` and `../fonts/specimens/` show them.
- `../business/brand/` has goochie's earlier logo rounds. Look at the PNGs.

### What is already known about taste

From goochie's earlier rounds:

- Turned down: a hexagon nut symbol in neon orange on black, as "too modern / esport".
- Asked for: "retro solid tech bosch type of clean", with GG looking a bit different from "soft".
- Liked: scan lines, three-track letters, badges, old catalog colors on cream, and seeing color previews every round.
- Furthest along: square letters with GG drawn as three rails and SOFT solid (`../business/brand/ggsoft-round5.png`).

In round 1, that three-rail logo is one of the 16, developed into a full concept like the rest. It gets no special treatment. The other 15 go in their own directions. usbTypeF hasn't given any brand taste yet, so don't treat goochie's as the only one.

Off limits for every concept: esports and gamer-clan looks, hexagon logos, neon orange on black, and anything that could be mistaken for an existing company's logo. "Like Bosch" means the feeling, not the mark.

## What a concept contains

All seven parts, every time. A logo on its own is not a concept.

1. **Idea.** A short name and one sentence on what it is and which projects it comes from.
2. **Logo.** The full GGSoft wordmark, drawn as vector shapes. Start from a typeface if it helps, then change the letters so it isn't just typed text.
3. **Icon.** Square, taken from the logo, readable at 32 and 16 pixels. Used for the exe, the Discord avatar and the Steam page.
4. **Type.** One headline font and one text font, shown with the alphabet, numbers and a real sentence.
5. **Palette.** Five or six colors with hex codes and jobs: background, text, main, accent, support. Text on background needs a contrast of at least 4.5 to 1.
6. **Banner.** 1500x500, a real composition with the logo and imagery that belongs to the idea. Not the logo centered on a flat color.
7. **In use.** One tool name and one game title set in the system, plus the logo in one color on light and on dark.

Capitals (GGSoft, GGsoft, GGSOFT, ggsoft) are up to each design. In plain text write GGSoft.

Fonts must be free to use commercially. Those in `../fonts/` are our own and always safe. Several projects use downloaded fonts (Chopin, Glamorous, Park Lane and others), so don't use one unless its license is in the repo and allows it.

## Making 16 that are really different

The usual failure is one idea in 16 colors. Before drawing, write a list of all 16 in `rounds/NN/PLAN.md`, one line each: idea, letter construction, icon, palette, banner. Then check it:

- No two share both a letter construction and a palette family.
- In round 1, cover at least 8 clearly different worlds. Examples: machine plates, software boxes from the 90s, hand-cut letters, pixel type, scientific instruments, toy packaging, engraving, broadcast graphics.
- In round 1, at least 4 have light backgrounds, 4 dark and 4 strongly colored.
- In black and white at thumbnail size, each one can still be told apart.

Replace whatever fails before drawing anything.

## Later rounds

All 16 come from the five picks:

- **5 refined:** each pick once, with its comments applied and its weakest part fixed.
- **5 pushed:** each pick once, with its main idea taken much further.
- **6 crossed:** two picks combined. Use every pick at least twice, and say what came from which.

With fewer than five picks, keep the total at 16: one refined version of each, then split the rest evenly between pushed and crossed. With a single pick, all the rest are pushed versions.

Label each with its parents, such as "from 3" or "3 x 11". Number every round from 1 to 16 again, and write older ones as R1-07. What was voted out stays out, unless someone asks for it back.

As the rounds go on the concepts should get closer together and better finished. If 16 real differences are no longer possible, say so and suggest picking a winner.

## Counting votes

A vote is five numbers in the channel, such as `3 7 9 12 15`. Comments are welcome ("7 but with the colors of 2") and count as instructions for the next round.

- If only one person has voted, use that vote and say whose it was. Don't hold up the round.
- If both votes are in, concepts picked by both go through first. Fill the remaining places by taking turns through each person's list in the order written, starting with whoever voted first.

Write the votes, the final five and all comments into `STATE.md` before drawing the next round.

## Files

```
CLAUDE.md
STATE.md                  round, votes, comments, rules learned
build.bat                 renders the current round, prints BUILD OK
tools/                    the scripts that draw everything
rounds/01/PLAN.md         the 16 ideas in words
rounds/01/01/             logo.svg, icon.svg, banner.png, board.png
rounds/01/sheet-1.png     concepts 1 to 4, also sheet-2, sheet-3, sheet-4
rounds/01/overview.png    all 16 logos in a 4x4 grid
final/                    the winner's pack
obj/                      scratch files, ignored by git
```

Draw everything in code: SVG and HTML from Node scripts, rendered to PNG by headless Edge or Chrome. `../business/brand/tools/make.mjs` has a working `shot()` function to copy, and `shapes.mjs` and `sets.mjs` beside it have helpers for drawing letters. Copy what you need into `tools/` and don't import from or change the `business` folder. Importing its `make.mjs` would redraw goochie's files.

The only shell command allowed is `./build.bat`, so it must run every step. It should render only the current round. Never change or delete a finished round.

Board: 1600x1200 per concept, with the number large in the top left. Sheets: four boards in a 2x2 grid, 2400x1800.

## Check before posting

Open the overview, all four sheets, and any board that looks doubtful, and look at them properly. Fix these before posting:

- letters that are uneven, badly spaced, cut off or hard to read as "GGSoft"
- text that overlaps, runs out of its box or fell back to a default font
- icons that turn to mush at 16 pixels
- banners that are empty or generic
- two concepts that look alike
- wrong or missing numbers

## Posting a round

Attach the overview and the four sheets, which is the limit of five files at under 8 MB each:

```
ATTACH: rounds/01/overview.png
ATTACH: rounds/01/sheet-1.png
ATTACH: rounds/01/sheet-2.png
ATTACH: rounds/01/sheet-3.png
ATTACH: rounds/01/sheet-4.png
```

Above them, write one short line per concept with its number and name, then ask for five numbers. Don't name a favorite before the vote, because it would steer it.

## Final pack

When a winner is named, build `final/`:

- logo as SVG and transparent PNG: full color, black, white, wide and stacked
- icon as SVG, PNG from 16 to 1024, and a Windows `.ico`
- banners for Discord, Steam, itch and YouTube, at the sizes those sites ask for at the time
- the fonts with their licenses, and the palette as hex, CSS and a C++ header
- wordmarks for every gg tool, and a 1920x1080 splash screen
- a one-page brand sheet with the usage rules

Remind them that nobody has done a proper trademark search on the name or the logo yet, unless `../business/PLAN.md` says otherwise by then.
