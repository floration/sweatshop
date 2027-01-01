# Discovery journal

**This file gives away the solutions of jobs 115 to 121.** It lists what has been found out about the rules, so that no idea is used twice. No rule was added or changed for any of it.

Two things in the assignment aren't in the game, and were left out because no mechanics were to be added: cutting a ladder at any point (saws have fixed places), and plates that only react to a carried full ladder (they react to a man, a crate or a lying ladder; a ladder in the hands weighs on nothing).

## How it was done

A discovery is written as an exact question about one single step, for example "did this step push a crate while the man stayed on a plate?". There are 35 of them in `src/truth.h`. Then:

1. **What is known.** Every finished job is explored completely, once with those steps forbidden. If it can't be done any more, the job needs that discovery. 21 of the first 34 weren't needed by any job.
2. **Experiments.** For each of those 21, `src/lab.h` builds random rooms, visits every position that can be reached, and looks for places the ladder only gets to with that step. It then changes the room bit by bit and takes out everything that isn't needed. Together: 6.3 million rooms, 6.0 billion positions, 24 seconds for each of the 21.
3. **Choice.** A person's question, not a computer's: what does the player try first, why does it fail, and what do they understand afterwards? Most of what the search found failed this. Four of the seven boards that stayed were drawn by hand, because the search had none or only a dull one.
4. **Proof.** The self-test in every build forbids the step again and shows that the job is then impossible (`SHOWS` in `src/truth.h`). Five of the seven need only that one thing out of the 35. Job 116 also needs the ladder to pass over the other man, and 119 also needs a crate to hold a gate open.

What nobody has tested yet is whether they feel like discoveries. The proof says a player must *do* it, not that they are surprised.

Reading the solutions: `r d l u` walk, `+ -` slide the ladder, `Q E` turn left and right, `x` put down or pick up, `/` the other man. In the maps `@` is you, `H` your ladder, `l` a lying one, `o` a crate, `M` the other man, `A` a gate, `a` its plate, `~` water, `,` ice, `=` a fence.

## The seven that became jobs

### 1. The crate is the far bank (job 115, Halfway)

**Truth:** a gap doesn't have to be filled, only made short enough. A crate that has sunk is land, so a bridge can end on it.

```
#HH@o~~.#    goal: 3 long, down the right side, from the top
#....~~.#
#....~~.#
#....~~.#
```
`rr++xrrxQ`, 9 steps. Push the crate into the near half of the water, slide the ladder out over the other half, put it down, cross, pick it up behind you.

**Surprising because** crates and bridges were two separate answers to water, and one crate is clearly not enough for two tiles. **As a foundation:** any gap that is one too wide for what you have.

### 2. Put it down under him (job 116, Cut off)

**Truth:** a man with empty hands is no obstacle for a ladder, not even for one that is put down where he stands. Afterwards he is standing on it.

```
#@HHH..#    goal: 4 long, third row, at the right
#M~....#    (the water is: second tile of rows 1 and 2, fourth of row 1,
#~~....#     first two of row 3)
#......#
```
`Ex/ddxrrEu`, 9 steps. Turn the ladder over his head, put it down, and he walks off over it and picks it up on the other side.

**Surprising because** he looks like he is in the way, and he is the one who gets out. **As a foundation:** giving a ladder to somebody who has no room to take it.

### 3. Don't go and get it (job 117, The other half)

**Truth:** once a piece is welded to yours, it comes along wherever you pick yours up. You never have to be where the piece is.

```
#ll.~....#    goal: 5 long, down the right side
#~~~~..H.#    the welder is at the right end of the lying piece
#~~~~..@.#
#~~~~..H.#
#~~~~....#
```
`llu+uExxrrrQ`, 12 steps.

**Surprising because** the bridge invites you to walk across, and that leads nowhere: the answer is to stay and pick the bridge up again. **As a foundation:** pulling things out of places nobody can enter.

### 4. Holding is enough (job 118, After you)

**Truth:** a gate can't close on a ladder that is only being held in it, and an empty-handed man walks underneath.

```
#######.#    goal: 3 long, down the right side, from the top
#######l#
#####a#l#
#####.#l#
#H@HHM.A#    there is a fence under the ladder's fourth tile
```
`r/uu/+/ddrruxu`, 11 steps. He opens the gate, you slide the ladder into it, he leaves the plate and goes through.

**Surprising because** the obvious thing, laying the ladder in the gate, is refused: the fence is in the way. That it was never necessary is the discovery. **As a foundation:** two men who are each other's door. The search found this one 0 times in 93,165 rooms, since the ladder can nearly always be put down instead; the fence is what makes it necessary.

### 5. Push without leaving (job 119, Cupboard)

**Truth:** sliding the ladder through your hands pushes, and your feet stay where they are. So you can weigh down a plate and push a crate at the same time.

```
#....H..#    goal: 4 long, second column, where the crate is
#....H..#
##...@..#
#Ao~aH..#
```
`lEd-uEll`, 8 steps. Stand on the plate and push the crate into the open gate with the ladder.

**Surprising because** every push so far was a step, and a step leaves the plate. **As a foundation:** you are a weight and a tool at once, at up to six tiles' distance.

### 6. One for both (job 120, One each)

**Truth:** a ladder is as heavy at one end as at the other. One that is long enough holds down two plates.

```
#H@HHH#...#    goal: 3 long, down the right side, from the top
#.lll.A...#
#.....#...#
#a...a#...#
```
`dddxruuxrrrrrEr`, 15 steps.

**Surprising because** two plates and two ladders look like one each, and then nothing is left to carry. **As a foundation:** length as a way to be in two places.

### 7. A ladder is a wall for a crate (job 121, Too far)

**Truth:** a crate on ice stops in front of a ladder that lies there. You decide where it stops.

```
#@....ll#    goal: 2 long, bottom left
#H......#
#.o,,,..#
####~####
#.......#
#.......#
```
`drrxrrrrxQdll-ldddllQ`, 21 steps, one of several ways. Lay one ladder on the ice, push the crate against it with the other, then down into the hole.

**Surprising because** a lying ladder is something you walk on, not something that stands in the way. **As a foundation:** any exact place on ice.

## Found, true, and not used

| Name | Truth | Why not |
| --- | --- | --- |
| Four and two is five | One ladder put down across a saw and against a welder is cut and joined at once: 4 and 2 become 5 with 1 left over | A real one, and forced in `########\|#..~...#\|#..~~~~#\|#..~~~~#\|#..~~~~#\|#..~~~~#\|########`, `V4 1 2 1 0, h2 5 1 0, s1 1 1, w1 4 1`, goal `2 1 1 5`, `ruQuxxE`. The hands do exactly what job 117 asks for. Good for another set, not next to it |
| Bridge and goods | A cut can leave a bridge behind and a piece already on the far side | Six older jobs need it: 56, 59, 60, 92, 97, 99 |
| Take on ice | Taking the ladder from him puts you on an icy tile without sliding | You do it without noticing, so there is nothing to understand |
| Picking up is a brake | Lay a ladder on ice, pick it up from the edge, and you stand still in the middle | Close to what job 95 and the Ice row show |
| Man as a brake | The other man stops your slide | Where it is necessary he already stands there or has nowhere else to go. With more room the ladder on the ice does the same |
| His ladder as a brake | The ladder he holds stops yours | The same, less clear to see |
| Man, or held ladder, stops a crate | Anything stops a gliding crate | One idea with job 121, which is the clearest of the three |
| Gate stops a crate | A shut gate stops a gliding crate | The idea of job 113 with a crate instead of a man |
| Bridge through a gate | One ladder is the bridge and holds the gate | In the boards found, another ladder already held the plate, so the gate part didn't matter |
| Hand over on a bridge | The ladder changes hands over the water | Long and busy, with two or three other things needed as well |
| Slide with a crate | One slide pushes a crate several tiles | Happens by itself, nobody has to have the idea |
| Two cuts at once | One ladder put down across two saws becomes three | Nothing to discover: you see two saws |
| Weight on a rod | A weld joins the ladder on the plate to yours | The gate made no difference in the boards found |
| Post by cutting | A cut leaves a piece only the other man can reach | 0 of 294,206 rooms. The ladder can be handed over whole and cut there |
| The missing middle | One piece joins three | 0 of 97,178 rooms. The pieces can also be joined one after the other |
| The bad weld | Joining two ladders can take away the bridge you were about to leave behind | Only thought through, not built. The answer would be "do it somewhere else", which is a detour and not a discovery |

"0 of so many rooms" means it was never the only way there. It isn't a proof that no such room exists: jobs 118 and 120 had 0 hits as well and turned out to be possible.

## What older jobs already show

Job numbers as in the game. Don't build these again.

- a shut gate stops your slide: 113
- a ladder on the ice catches you: 95
- a crate in a gate holds it open: 32, 33, 111, 113
- one step pushes two crates: 20
- a man and a held ladder pass each other: 88
- a ladder lying in a gate lets a man through: 93
- pushing from a bridge: 82
- turning on a bridge: 45, 46, 48, 49, 51, 52, 88, 91, 109
- a stuck crate stops your slide: 94
- the ladder changes hands and with it the grip: 69, 70, 72 to 77, 83, 85, 87, 88, 90, 98, 102, 103
- cutting yourself free: 53, 57, 58, 59, 95
- leaving the ladder in the gate and walking away: 35
- a crate stops another gliding crate: 43

## Try-out: what if a lying ladder could be pushed?

goochie asked which one mechanic would open up the most. The proposal: a lying ladder can be pushed, and a man standing on it rides along. **It is not in the game.** The rule sits behind a switch (`g_tryPush` in `src/sim.h`) that only the lab turns on.

The proposal had a hole: a carried ladder passes *over* lying ones, which is how a ladder gets carried across a bridge. So the question is what does the pushing. Five versions, all 121 jobs solved again under each:

| Version | Jobs untouched | Impossible | Shorter | Longer | Lose the trick they are about |
| --- | --- | --- | --- | --- | --- |
| 1. A crate pushes it, both ends must stay on land | 120 | 0 | 0 | 0 | 1 (job 121) |
| 2. A carried ladder pushes it too, and passes over when it can't | 100 | 2 | 8 | 5 | 7 |
| 3. A carried ladder pushes it and never passes over | 87 | 10 | 5 | 15 | 7 |
| 4. Like 1, but it may lose the land and float | 120 | 0 | 0 | 0 | 1 (job 121) |
| 5. Like 2, but it floats | 98 | 2 | 10 | 6 | 9 |

Then random rooms, 22 to 30 seconds for each idea and version (all but 3), about 15 billion positions. Can the idea be the only way?

| Idea | 1 | 2 | 4 | 5 |
| --- | --- | --- | --- | --- |
| push a ladder onto a plate | yes | yes | yes | yes |
| push it off a plate | yes | yes | yes | yes |
| shift a bridge along the water | yes | yes | yes | yes |
| push a ladder out over water, so that it becomes a bridge | yes | yes | yes | yes |
| push a bridge ashore | yes | yes | yes | yes |
| a crate pushes the bridge away and sinks where it was | yes | no | yes | yes |
| the other man rides along | yes | no | yes | yes |
| he rides over the water | no | no | yes | yes |
| the ladder glides over ice | no | yes | no | yes |
| weld by pushing | no | yes | no | yes |
| the man who rides carries a ladder himself | no | no | no | yes |
| push it into a gate | no | no | no | no |
| glide over ice with a man on it | no | no | no | no |

"No" means not found, not impossible.

**What it says.** Version 4 is the one to try: eight new ideas for the price of one old job. The ferry only works because the ladder floats. As long as both ends have to stay on land, there is land all along the way, and he can walk there. Version 5 can do the most, but every walk past a ladder moves it, and 23 old jobs change.

**What it doesn't say.** That these are good puzzles. In many of the boards found, the ladder is simply in the way of a crate and gets shoved aside. That is necessary, and still no aha. The hopeful ones are the bridge that is moved while it is in use, and the crate that takes the bridge's place.

Repeat it with `gen.req`: `-4 4 0` goes through the finished jobs under version 4, `-4 4 22` searches, `-2 1 4` solves the boards in `obj/draft.txt` with it.

*Mistake found on the way:* with two men, the search didn't notice when the other man was already holding the ladder at the goal, and called some ideas necessary that weren't. Fixed, and the four two-man ideas above were searched again. Jobs 115 to 121 weren't affected, since the self-test proves them in a different way, nor were the results "0 of so many rooms", since the mistake could only add hits.

## The test rooms

Other rules (`src/room.h`): two equal men, ladders at three heights, lever blocks, saws and welders. The search (`src/hunt.h`) went through about 1.5 million random and bred rooms, some 10 billion positions, and looked for goals that can't be reached without a certain trick. 39 rooms are in the game now (`src/rooms.h`).

What came out, best first:

- **Floor key.** A man locked in a ladder at hip height isn't stuck if there is a lever block under him. It lifts him 0.5 and he stands *on* the ladder that locked him in. He can work the lever himself (**Prison guard**), so one man alone can use his own cage as an elevator.
- **Trapdoor.** Lower the block under a man on a ladder and he stays up there on the rungs.
- **Tower.** One man lifts the other while that one holds a ladder himself. Two ladders on two floors, moving separately.
- **Underpass.** A man walks through under the other one's feet, since the ladder he stands on is a roof.
- **Crane and Jailbreak.** Whoever stands on the ladder is swung round with it. Whoever is locked in it is let out by the other one picking it up. Laying the ladder down around yourself is often the point and not a mistake.
- **Booster and Sinker.** A block under the carrier adds to his arms: a ladder gets as high as 3.0, or comes to rest lower than hip height.
- **Guillotine.** A lever sets a ladder down on a saw while a man stands on the piece he wants to keep.
- **A split ladder has to be used as two short ones first.** In nearly every room with a welder, the halves are bridges on the way to where they are joined.

Not found: a room where one man's cage *has to be* the other one's bridge (52,887 rooms), or where a lever *has to* bring two ends together (21,924 rooms). Both happen, there was just always another way. "Not found" isn't "impossible".

**Rule change after playing.** At first a man could only step onto a held ladder if it also touched a block ("it would tip"). goochie ran into that in One on top of the other: he may stand on it while it is being lifted, but not step onto it. It made no sense and is gone. Stepping onto a ladder that only hands hold up is now a trick of its own (**Good grip**). All 18 rooms still had one way only, but several of the last ones got shorter and needed fewer tricks, so three were bred further (`gen.req` "-5 60 r") and replaced: Dry dock, Everything but the sink, Sixteen tiles of hell. Hold still is new and built around Good grip.

**Walls with a height.** goochie found it "meh" that outer walls looked low and still stopped the ladder at every height. Now a wall blocks as high as it looks: low ones (0.5, 1.0, 1.5) can be swung over and laid on, the ladder may hang out over the pit around the room, and only pillars, chimneys, scaffolding and raw walls go all the way up. With the new rule the rooms had to be bred again or replaced. 20 rooms now, and 18 of them can't be solved without swinging the ladder out over the wall (**Over the wall**; the other two are The floor leaves and Guillotine). A man carried out over the pit on the ladder (**Man overboard**) can happen, but none of about 45,000 rooms needed it.

**The first rooms are back.** goochie liked those better, so the 19 rooms from before the low walls are in the game again, before the 20 newer ones. Their outer walls were cut down piece by piece (`gen.req` "-5 w"). A cut stayed only if the known solution still worked and was still the shortest, every trick was still needed, and every ladder laid down and lever moved was still forced. Under his boots and Guillotine need no high outer wall at all; the others keep two to five single posts (some with a lever on them), each of which would open a shortcut or a second way if it were lower. The check also showed that the written solutions of Locked in, let out, Human crane and Under his boots laid the ladder down once more than needed; the rooms were fine, the solutions are corrected.

The numbers of rooms and "not found" results further up are from before the walls got their heights.

**More floor, fewer dull ways.** goochie found the rooms cramped and some solutions dumb ("raise a platform twice and then walk over to the goals"). A second search (`src/spice.h`, `src/tidy.h`) measured it: 25 of the 39 rooms had at most one spot of two by two open tiles, and some had only one or two things to do before a long walk. Then it did two things.

1. *Wider.* Rows, columns and open ground are added as long as the same ladders are laid at the same heights and the same levers moved in the same order, all still forced, all tricks still needed. Only floor next to the way counts, because at first it just built empty halls next door. Afterwards everything is thrown out that the puzzle doesn't need. 27 rooms have their old solution and more floor; only Dry dock and Ship in a bottle still have no open spot, since nearly every tile more opens a second way there.
2. *Worth finding.* Twelve rooms have another solution now: Locked in, let out; Under his boots; The floor leaves; Longer arms; Guillotine; The other half is up there; Everything but the sink; and the second ones of One on top of the other, Lock, lift, swing, The floor leaves, Going down and Guillotine. What counted was how often the thing to do changes, how often the men depend on each other and how little is left to walk at the end.

What it taught about the rules, asked as "can it be done if nobody ever does this?":

- **A lever is only interesting when it goes both ways.** In 15 of the 16 rooms with a lever the lift has to go up and also come down. Where up was enough, the rest was walking.
- **Freight.** A lift can lower a ladder that nobody holds, so that hands on the ground can reach it. Needed in 6 rooms, most clearly in Longer arms: first the ladder comes down to him, then he goes up with it.
- **Prop.** A raised lift can be all that a ladder rests on, so the lever decides whether the bridge is there. Needed in 4 rooms.
- **Step stool.** A lying ladder is also a stair: step on it and from it onto a block that was too high. Needed in 2 rooms, Locked in, let out is one.
- **Taking turns.** Each man has to be carried by the other one once. Needed in 5 rooms, and the rarest to come by: 670 new random rooms had none, all five grew out of finished ones.
- **From the rungs** and **Roofer.** Taking and laying a ladder while standing on another one. Needed in 2 and 3 rooms.

Not every room took to it: Human crane stayed the short opener it was, and a more elaborate Going down was thrown out because one man ended up standing on the lever.

Proof: each room is searched completely once per trick with that trick forbidden, and once per ladder laid down and lever moved with exactly that forbidden. The self-test repeats it for every room. Walking can still be done in a different order. Whether they are fun or give an aha is for people to say.

*Mistakes found on the way:* a saw and a welder on the same line cut and joined the ladder forever, which is now refused. The search itself sometimes called a trick necessary that wasn't, so only the separate proof counts.
## Adding one

Write the truth as a question about one step in `src/truth.h`. `gen.req` with `-3 0` lists which jobs need which truths, `-3 24 6 18` searches 24 seconds each for numbers 6 and 18, and `-2 1` solves boards written by hand in `obj/draft.txt` and says what they need. Add the job at the end of `src/levels.h` and a line to `SHOWS`, then write it down here, also when it didn't work.
