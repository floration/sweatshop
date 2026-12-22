# Dr. Tony's House Calls: design notes

Feelgood Island has caught the Grumps. Dr. Tony packs a bag and goes door to door.
Order of work: gameplay, map, music, levels, tilesets. Each stage makes ten and keeps the best.

## 1. Gameplay: 25 ideas

Scored 1-5 on: new (does Mario already own it), fun in the hands, how many levels it can carry, clear in one screen.

| # | Idea | New | Fun | Levels | Clear | Sum | |
|---|---|---|---|---|---|---|---|
| 1 | **Cure, don't kill.** Bop a grumpy critter and it turns into a tool: frog = trampoline, snail = sliding shell, puff = parachute, popper = bomb | 5 | 5 | 5 | 4 | 19 | IN |
| 2 | **Twirl jump** that bounces off anything prickly, spikes included, and drills brittle blocks | 3 | 5 | 5 | 4 | 17 | IN |
| 3 | **Beat blocks** that swap on the real beat of the song that is playing | 4 | 4 | 4 | 5 | 17 | IN |
| 4 | **Flip blocks**: red and blue swap every time you jump | 3 | 4 | 4 | 5 | 16 | IN |
| 5 | **Lost chick**: secret exits are a baby you carry home to its nest | 5 | 4 | 4 | 5 | 18 | IN |
| 6 | **Bubble tonic**: shots cure critters, and a bubble that hits nothing hangs there as a step | 4 | 5 | 4 | 4 | 17 | IN |
| 7 | **Fizz tonic**: second jump press is a soda jetpack with a small tank | 3 | 5 | 4 | 5 | 17 | IN |
| 8 | **Mint tonic**: run across water and hot cocoa | 4 | 4 | 3 | 5 | 16 | IN |
| 9 | **Clinics**: four hidden switches fill in dotted blocks over the whole island | 2 | 4 | 5 | 5 | 16 | IN |
| 10 | **Gurney rides**: a runaway hospital bed you surf over pits | 5 | 4 | 3 | 5 | 17 | IN |
| 11 | **Dozers** sleep until you run near them, so you tiptoe | 4 | 4 | 3 | 4 | 15 | IN |
| 12 | **Rubber stampers**: DENIED stamps that slam down, and are safe to ride on top | 4 | 4 | 3 | 5 | 16 | IN |
| 13 | **Thermometer goal**: hit it while the mercury is high | 4 | 4 | 5 | 5 | 18 | IN |
| 14 | **Jelly floors** you bounce on, hold jump to go high | 2 | 5 | 4 | 5 | 16 | IN |
| 15 | **Sneeze vents**: columns of air that lift you | 3 | 4 | 3 | 5 | 15 | IN |
| 16 | Stethoscope as a grapple | 3 | 4 | 3 | 3 | 13 | cut, fights with carrying |
| 17 | Fever meter that rises near heat | 3 | 2 | 3 | 3 | 11 | cut, punishes standing still |
| 18 | X-ray lens that shows hidden blocks | 3 | 3 | 3 | 3 | 12 | cut, slows the run |
| 19 | Bandage roll that draws bridges | 4 | 4 | 3 | 2 | 13 | cut, bubble does it faster |
| 20 | Gravity flip rooms | 1 | 4 | 3 | 4 | 12 | cut, wants its own game |
| 21 | Shrinking syringe, tiny levels | 2 | 3 | 3 | 4 | 12 | cut |
| 22 | Rideable ostrich ambulance | 2 | 4 | 4 | 4 | 14 | cut, too close to Yoshi |
| 23 | Contagious sneezes that spread between critters | 5 | 3 | 2 | 2 | 12 | cut, hard to read |
| 24 | Wall jump | 1 | 4 | 4 | 4 | 13 | cut, breaks SMW-style walls |
| 25 | Paint the floor sticky or slippery | 2 | 3 | 3 | 2 | 10 | cut |

The set hangs together because almost everything feeds idea 1: the critters are the toolbox, the level is the puzzle,
and the tonics are three different ways to cheat.

**Feel**: walk 1.25, run 2.25, sprint 3.0 pixels a frame, with a meter to reach the sprint. A standing jump clears 4 tiles and a
sprint jump 5.5. Holding jump halves gravity. Coyote time and jump buffering are 5 frames each.

## 2. Map: ten shapes

1. One island read as a clockwise loop, home in the south-west, the Baron in the middle of the south coast. **Picked.**
2. A straight line west to east. Clear, but it is NSMB with extra steps.
3. A spiral up one mountain. Pretty, no room for side routes.
4. An archipelago with a ferry. Every gap needs a cutscene.
5. A tree with nine branches. Dead ends feel like chores.
6. A figure eight. You cross the middle twice, which confuses "where next".
7. A city hospital with nine wards. Funny, but indoors is not cheerful.
8. A body, organ by organ. Been done, and not bright.
9. Layered: underground, surface, sky. Good idea, kept as a detail (the Waiting Room, Cloud Nine).
10. A free open field of levels. No difficulty curve.

The loop wins because it is one continuous map, you can always see where you have been, and secret exits can cut across it.

| Area | Where | Levels | What it is about |
|---|---|---|---|
| Sniffle Shores | south-west, start | 10 | running, bopping, carrying |
| Pancake Meadows | west | 12 | syrup, hills, frogs, moving platforms |
| Crystal Cellar | north-west | 12 | shells, bombs, tight ceilings |
| Bubble Bay | the middle lake | 11 | swimming, puffs, gurneys |
| Clockwork Orchard | north | 12 | gears, conveyors, stampers, falling platforms |
| Pillow Peaks | north-east | 12 | ice, sneeze vents, towers |
| Jukebox Jungle | east | 12 | beat blocks, vines, jelly |
| Cocoa Crater | south-east | 12 | hot cocoa, spitters, flip blocks |
| Grumble Manor | south, the end | 13 | dozers, everything at once, Baron Grumbold |
| The Waiting Room | behind secret doors | 6 | the shortcut hub: its doors lead across the island |
| Cloud Nine | past the Waiting Room | 8 | the hard ones |

120 levels: 8 bosses, 4 clinics, and secret exits that open clinics, side levels, shortcuts and the Waiting Room.
You can finish by skipping most of it, or clear all of it.

## 3. Music

Eight voices, 32 kHz, 4-bit BRR samples, gaussian interpolation, ADSR and one echo line, like the console. Every instrument is a
real recording from VSCO 2 CE or VCSL (both CC0). `tools/bake_audio.cpp` auditions ten or more takes per instrument, tears each one
apart (tuning, loop seam, hiss, brightness, how badly 4 bits hurt it) and keeps the best. Reports land in `test_results/`.

One tune, the house-call theme, comes back all over the island in new clothes, the way the best SNES scores did it.

## 4. Levels

A level is a hand-written sequence of set pieces (`src/levels.h`). Each sequence is built ten ways from ten seeds. A solver then
plays every build in the real physics, a critic marks what is left (pace, rest between scares, height, repeats, lollipops, stickers in reach),
and the best build ships. A build the solver cannot finish without a tonic is thrown out.

## 5. Tilesets

Eleven sets. Each is drawn ten ways (edge shape, body pattern, colors), laid out on one sheet, and picked by eye.
The ten candidates and the winner of each are the `TSETS` and `PICK` tables in `src/tiles.h`.

## 6. What the reviews caught

- **Samples**: every take that hissed, drifted out of tune or clicked at its loop was dropped. 575 takes went in, 39 came out.
- **Tracks**: ten arrangements of each of the 17 were scored on clashes, masking of the tune and loudness, and the best kept. This is
  measurement, not ears.
- **Levels**: every shipped level is finished by the solver without a tonic and without taking a hit, then replayed from the start inside
  the finished game. Eight stickers nobody could prove reachable were moved onto the walked path.
- **Boss fights**: a replay check failed on all eight. The fights were fine, the solver's recording slipped by a few frames. Fixed.
- **Pictures**: the doctor's face was too cluttered, the mole's dirt pile sat under the floor, grass grew beneath the jelly, the win text
  covered the goal, stray crumbs of land floated off the coast, and the cave ground on the map was too noisy to read a road on.

Still open: the difficulty curve was set by design and by a machine player. People may find some levels easier or harder than their spot.
