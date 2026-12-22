# TIMMY: adversarial review

`DESIGN.md` makes claims. This is the attempt to break them.

**How it was done.** Two AI reviewers worked separately from the author, without changing any files, and were told to
prove the plan wrong. One had the rules and the code, the other the pictures, the words and the sounds. Bots also played
105 full games. Below is what was found and what happened to it.

## Where the plan was wrong

| Claim | What was true | Now |
|---|---|---|
| Mixed builds must win | Normal 12 of 24, Hard 2 of 24 | goal rewritten honestly; numbers below |
| No toy wins alone | true, but ducks alone reached round 43 of 45 | ducks slower and dearer; alone they end at 23 |
| Every layer eats a slice | 8 slices, 60 to 150 lives | "takes a bite", and the cake shows "-N" |
| Two items never share a job | Snow Globe and Glue Stick ended in the same upgrade | the globe now slows hardest, the glue makes others hit harder |
| Every blimp and boss announces itself | most entered silently | all make a noise as they enter |
| Losing cake sounds like nothing else | almost the same thump as the cannon | a gulp, and a higher cannon |
| Magic Bunny pops anything | not its fire | text, label and aim fixed |

## Rules

| Finding | Fix |
|---|---|
| Two Snow Globe upgrades froze small balloons forever | stuns have a cooldown |
| Mega Stomp held Parade Floats in place forever | big blimps are pushed back less |
| One leaked pinata could end a game | at most 20 bites per balloon, 50 per blimp |
| Kitchen sink too far from the road for ducks | longer sink |
| Backstage Pass skipped bunny fire and plane bombs | they pop anything too |
| Boombox bonuses skipped bombs, rockets, torpedoes, fire walls and stomps | they count now |
| Splatter made glue worse after Dissolver | it always adds |
| Upgrades did nothing next to fire: Jack's tacks, Strong Magic | they feed the fire |
| Faster Brick Boxes hit the same pile limit | the limit grows with the upgrade |
| Timmy did half of all damage in one build | shorter reach, weaker level 5 |
| Timmy's level 10 needed 46 rounds, Normal has 45 | 41 rounds |
| Coupons ignored unless you had the full price | the shop knows about coupons |
| Upgrade texts with wrong numbers (Shake Harder, Party Anthem, Glue Hose) | numbers made to match |
| Bricks and Rex's stomp hit sneaky balloons, the book said they can't | kept as a perk, and it says so |
| A second Tip Jar adds no interest | kept, and it says so |

## Screens

| Finding | Fix |
|---|---|
| A first-time player got no instructions | three hints before round 1, "How to play" on the title |
| Clicking a map twice started it and wiped the save | only Go! starts, and it asks first |
| Sell was instant, even for Timmy | Timmy and toys worth $2,000 or more ask first |
| Quitting from the book or before round 1 lost purchases | saved |
| Medal rings had no labels, map grades reused "Easy" and "Hard" | E, N, H; other words |
| Tiny pale text | larger and darker |
| "Blimp" was never explained; some British words | explained; American |

## Pictures and sound

| Finding | Fix |
|---|---|
| Eight upgrades changed nothing you could see | each adds a part |
| Army Guy, Yo-Yo, Bunny and Timmy hard to recognize | redrawn; in the shop they face you |
| Water balloon looked like the blue one | half full of dark water, no stripe |
| Sneaky outline vanished on pale maps | dark line under it |
| Two roads stopped short of the cake | they reach it |
| Ducks could be placed on the bathtub's corners | corners are round for the rules too |
| Paper Plane missing from its own page | it is there |
| "This isn't working" tink too quiet | louder, bigger spark |
| Glue and slingshot sounded alike | glue now squelches |

The author then found one more. After the first redraw, Army Guy's helmet looked like a huge grin and the Bunny's hat like
an open mouth. Both were redrawn again.

## Balance after the fixes

Wins out of six maps. The bots buy from a fixed list and never react.

| Build | Easy | Normal | Hard |
|---|---|---|---|
| Cannons, bunny, Rex | 6 | 5 | 0 |
| Yo-yo, Jack, glue, bricks | 6 | 3 | 0 |
| Lemonade first | 6 | 3 | 1 |
| Ducks and planes | 6 | 4 | 3 |
| **Total** | **24 of 24** | **15 of 24** | **4 of 24** |

Twelve toys tried alone on Normal, on three maps each: none wins. The best, the Magic Bunny, ends at round 30.

## Still open

- **The Attic** is the hardest map by far: no bot wins it above Easy.
- **Ducks are still strong** where there is water: three of the four Hard wins.
- **Round 30 is a wall.** Many lost games end at Madame Zeppelina. Bring sight.
- **Bass Drop doesn't help glue's itch damage.** The text says so.
- **Two Snow Globe tiers and some teddy tiers** look only slightly different from the tier before.

## Not tested

The pictures were drawn without a window and the sounds were measured, not heard. Nobody has yet played the real game with
a mouse: the window, clicks and keys, fullscreen, saving and loading, and sound through real speakers are unchecked.
