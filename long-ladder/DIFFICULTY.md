# What people find hard in puzzles

Research notes for Long Ladder, about Sokoban and its relatives first and other puzzles second.

Second version, 2026-12-30. The first version was attacked on purpose: its claims were compared with the original papers again, its quotes with their pages, and its advice with our own levels. Section 11 lists what was wrong.

How far to trust each claim:

- **[study]** a published study that was read in full
- **[abstract]** only the summary was read
- **[second-hand]** from search excerpts or another paper's description
- **[designer]** an experienced designer's opinion, not a measurement
- **[ours]** our own reasoning, tested on nobody

Numbers in [brackets] point to the sources at the end.

---

## 1. The short version

1. **How much length matters depends on the puzzle.** It predicts solving time well in Rush Hour, moderately in a sliding game called Move, and less well in Sokoban. It is never useless and never the whole story. **[study]** [1, 2, 12]
2. **Woven-together levels are the harder ones in Sokoban.** How often a solution switches between two groups of boxes was the best predictor of which levels are harder. **[study]** [1]
3. **Solutions with moves that look wrong are harder.** This showed up in two different games. **[study]** [1, 12]
4. **A silent assumption can block a one-move puzzle for minutes.** Once people know the trick, that block is mostly gone. **[study]** [7]
5. **How the rules are shown matters.** The same puzzle is harder when its rules must be memorized than when the picture makes them obvious. **[study]** [10]
6. **Slow is not the same as hard.** Time and felt difficulty can come apart. **[study]** [12]
7. **All of this is about what goes together, not what causes what,** and none of it was measured on a ladder puzzle. Watching people play beats every formula here. **[ours]**

---

## 2. The numbers

### Sokoban

35 levels with four boxes each and a similar maze size. 294 people solved at least one; together they spent 785 hours. The middle solving time ran from about one minute to nearly an hour. [1]

1 is a perfect prediction, 0 is none. "Time" predicts how long it takes, "order" only which level is harder.

| What was measured | Time | Order |
|---|---|---|
| Number of possible positions | -0.11 | -0.07 |
| Number of safe moves per position | -0.24 | -0.36 |
| Length of the shortest solution, in pushes | 0.30 | 0.47 |
| Pushes that take a box away from its goal | 0.52 | 0.69 |
| How often you change to another box | 0.51 | 0.74 |
| Switches between two groups of boxes | 0.63 | 0.82 |
| Simulated player, tuned on these same levels | 0.76 | 0.66 |

**How solid is that?** With only 35 levels the uncertainty is large. Our own rough 95% ranges: **[ours]**

| | Time | Order |
|---|---|---|
| Length | about 0 to 0.6 | 0.2 to 0.7 |
| Switches between groups | 0.4 to 0.8 | 0.7 to 0.9 |

So for *time* the ranges overlap, and length may be better than it looks. For *order* the lead of the switches is fairly convincing. The authors tried at least nine measures on the same 35 levels and report no check on fresh ones, so the winners are probably a bit flattered.

Other limits: times only count successful attempts, and the hardest levels were solved by about 15 people. The simulated player did worse in the follow-up paper (0.39 and 0.61).

### Solution length in five sets of puzzles

| Puzzle | Compared with | Length |
|---|---|---|
| Rush Hour, 45 boards [2] | time | 0.77 |
| Rush Hour, 21 boards [4] | extra moves | 0.77 |
| Move, 80 levels [12] | felt difficulty | 0.37 |
| Sokoban, 35 levels [1, 2] | time | 0.30 and 0.19 |
| Replacement puzzle, 40 boards [2] | time | 0.28 |

**[study]** The rows measure different things, so compare them only loosely. In Move, wrong-looking moves did slightly better than length (0.45).

Why do they differ? The authors of [2] have three guesses: the particular levels chosen (they think this explains only a small part), how easily a move can be pictured, and whether moves can be reversed.

The authors of [12] put it like this: "sometimes a level requires many moves in its solution that are all simple."

---

## 3. How people solve

**Backward from the goal.** In Rush Hour, 80 to 90% of moves fit a chain like "the car must get out, so this truck must move first". Random moves would fit about 65% of the time far from the goal and 25% close to it, so the evidence is strong near the end and weaker at the start. **[study]** [5]

**Worse far away, good up close.** Far from the goal people make many more mistakes, though still fewer than chance. Close to it about 85% of moves are the best possible. **[study]** [5]

**Slow start, quick finish.** In Sokoban most of the time is spent far from the goal. **[study]** [1]

**They notice a lost position.** About 74% of the positions can't be won anymore, but people spend only about 15% of their time in them. They had a back button. **[study]** [1, 2]

**They may see groups as one thing.** With neighboring parallel cars on a Rush Hour board, 31% planned the shortest solution, against 77% without. Whether they solved it at all hardly changed. The authors have a second explanation and can't rule it out. **[study]** [6]

**The first idea sticks.** Chess players who had found a familiar solution said they were looking for a better one, while their eyes stayed on the first. **[second-hand]** [9]

**Do people search like a computer?** Disputed. The Sokoban authors say people are poor at systematic search, but state it rather than test it. One Rush Hour study found behavior consistent with a search. **[study]** [1] **[abstract]** [3]

---

## 4. What goes together with difficulty

### Parts that depend on each other
Sokoban's best predictor of order. As an illustration the authors show one level that splits into two jobs (3 minutes) and one that is woven together (54 minutes). It is a chosen, extreme pair: other levels with just as many switches took from about 9 minutes. **[study]** [1]

In Rush Hour, boards with more subgoals and cars blocking each other in a circle took more extra moves, but length predicted that at least as well. **[study]** [4]

*In a ladder game:* the plank that opens the gate is also the bridge you need behind it. **[ours]**

### Moves that look like a step back
Found in Sokoban and in Move. **[study]** [1, 12]
*In a ladder game:* carrying the ladder away from the outline to turn it. **[ours]**

### A silent assumption
Matchstick puzzles that take exactly one move. 20 people, middle time, cut off at 300 seconds:

| What you have to drop | First time | Second time |
|---|---|---|
| "The numbers stay as they are" | 40 s | 33 s |
| "The signs stay as they are" | 155 s | 38 s |
| "It must be an ordinary equation" | 300 s (11 of 20 failed) | 10 s |
| "An X is one thing, not two sticks" | 140 s | 42 s |

**[study]** [7]

Important: **anyone who failed was told the answer.** So this doesn't show that people learn a trick by being stuck on it. It shows that knowing the trick removes the block. The pattern came back in a second experiment with 78 people.

### Rules you have to remember
Three versions of the Tower of Hanoi with the same structure: the classic one was easiest. The hardest was the one where every rule had to be memorized because the picture didn't suggest it. First time, roughly 90 against 35 seconds, read off a chart. **[study]** [10]

*In a ladder game:* a plate, a gate and a saw should look like what they do. **[ours]**

### Few places to go on
In Sudokus that need only the simplest steps, those with fewer possible next steps took longer. **[study]** [8]

### Number of choices: unclear
In Rush Hour, more possible moves went with more errors and giving up. **[abstract]** [3] In Sokoban, the number of safe moves showed no reliable link. **[study]** [1]

### Turning things in your head
The first version missed this completely, and it may matter most for a ladder. People take longer to compare two shapes the further one has to be turned in the mind. In Tetris, players turn pieces on screen partly to spare themselves that effort. **[second-hand]** [13, 14]

Studies of people moving a large object through a virtual building exist too, but we could not open them. **[second-hand]** [15]

Every turn of our ladder is this kind of problem, with obstacles on top. That can be good depth or plain eye strain. Testing has to show which. **[ours]**

---

## 5. Difficulty that isn't worth having

This table is our own summary. The designers below support parts of it. **[ours]**

| Looks like depth | What it may really be | What to try |
|---|---|---|
| Long solution | Work, if the idea was understood long ago | End soon after the idea |
| Big level | More to look at | Shrink it until something breaks |
| Many mechanics at once | Overload at first sight | Fewer parts that do more |
| Useless objects | A trick at the player's expense | Remove, or give them a use |
| A rule nobody could know | Guessing | Teach it somewhere harmless first |
| A mistake you notice ten moves later | Punishment | Unlimited undo, visible consequences |

- Stuart Burfield, on testers who quit a level of Puzzledorf, most of them not puzzle players: "It was not the difficulty that scared people off, but having too much information to take in at a glance." [18]
- Patrick Traynor (Patrick's Parabox) tries to "make the easiest possible version of a puzzle, that still features the interesting idea or point, and still showcases it or teaches it with a lot of impact." He adds that this philosophy isn't watertight. [16]
- Arvi Teikari (Baba Is You) finds puzzle games most satisfying in "simple but hard-to-wrap-your-head-around situations." [17]
- He also says levels "very easily become overwhelming" as the number of rules active at the start grows. [19]
- Saman Bemel-Benrud, on limiting undo in Wilderplace: "It mostly just made the game more stressful." The game later got unlimited undo. [20]
- Tom Hermans disagrees with us on length: the minimum number of steps "is a good measurement of how difficult a puzzle is." He also says playtesting is needed. [21]

These are a handful of designers found by searching, not a survey.

---

## 6. Difficulty and fun

In a school math game (about 10,000 and 70,000 plays), children played longer the easier it was. More variety also kept them playing, and very short time limits drove them away most. The authors say they had too little data on nearly perfect scores to rule out "too easy". **[study]** [11]

Online chess players enjoyed games most against somewhat stronger opponents. **[second-hand, described in 11]**

Neither group is a puzzle fan who chose a puzzle game, and playing longer isn't the same as enjoying it more. So what follows is opinion: **[ours]**

- Make the opening easy. It teaches and builds trust.
- Start easy again with each new idea.
- Always leave another puzzle open for someone who is stuck.
- Treat a repeated trick as practice, not as a surprise.

---

## 7. Checklist for a level

All of this is our advice, not a tested recipe. **[ours]**

- [ ] What will the player understand afterward that they didn't before? One sentence.
- [ ] Which wrong idea comes first, and does the level show *why* it fails?
- [ ] Do two parts depend on each other, or are they two jobs in a row?
- [ ] Does the right path look worse at some point?
- [ ] What can be removed without breaking it?
- [ ] How many steps are left once the idea is clear?
- [ ] Can you tell a lost position by looking at it?
- [ ] Has every mechanic been seen alone before?

---

## 8. Our own rating under attack

`src/hard.h` sends a stand-in player at each job who tries whatever looks closest to the outline, and counts the detours.

- **Steps are still in it.** Over all 102 jobs, the middle rating is 4.1 for jobs up to 12 steps, 6.2 for 13 to 17 and 8.3 for 18 and more. That may be right, since length counts for something, but the rating is not independent of steps.
- **It is closer to a search than to a person.** In Sudoku, counting the steps of a blind computer search predicted human time badly (0.16 and 0.25 in two sets of puzzles). Models of human reasoning reached up to 0.70 and 0.87 on their own. **[study]** [8] Our stand-in isn't blind, but it never forgets, tires or guesses.
- **Its top places are suspicious.** The two jobs it calls hardest, *In two trips* and *The window*, both use the saw and the welder, and they have the most possible positions of all jobs. The stand-in has no idea that a ladder can be cut to fit, so it may simply be lost there. A person might see it at once.
- **Same for *Paperweight*:** it tried 1226 set-ups in a job of only 1296 positions, so it went through nearly everything.
- **It doesn't count switches** between ladders, blocks and workers.
- **"The computer proves each job needs its trick"** only means that a mechanic can't be left out. It doesn't mean the player has to understand anything.

---

## 9. A test that could prove us wrong

The first version suggested six jobs. That was a bad test: in five of the six, more steps also meant a higher rating (or the same one), so the result could hardly have told the two apart.

These eight can. Steps and rating say opposite things about them:

| Short, but rated hard | Steps | Rating | | Long, but rated easy | Steps | Rating |
|---|---|---|---|---|---|---|
| End to end | 10 | 8.8 | | Two off the top | 20 | 3.7 |
| Overshoot | 10 | 8.0 | | Offcut | 20 | 3.9 |
| Paperweight | 11 | 9.5 | | Two gates | 18 | 4.3 |
| Three ladders | 13 | 10.6 | | Double shift | 20 | 5.2 |

**How to do it**
1. Play the first job or two of a chapter before its test job, so nobody is stuck on the rules.
2. Alternate between the two sides, and let different people start on different sides.
3. After each job note: solved or not, rough time, and **how hard it felt from 1 to 10**. The feeling matters more than the time, because long jobs take longer just to walk.
4. Say in one sentence what the trick was.

**How to read it**
- The left side feels harder: the rating is on to something.
- The right side feels harder: steps were the better guide, and the order of the jobs should be changed back.
- No difference: neither is worth much, and we should sort by what people say.

Three to five people can only show a large difference. Anyone who has already played these jobs doesn't count.

### First result: the rating failed

One player, 2026-12-30, felt difficulty out of 10, played in this order. Two jobs were added to the eight above, one we expected to be easy and one hard.

| | Job | Felt | Rating | Steps | Claude's guess |
|---|---|---|---|---|---|
| 1 | Cold morning | 2 | 2.1 | 10 | 2 |
| 2 | Double shift | 3 | 5.2 | 20 | 5 |
| 3 | Overshoot | 3 | 8.0 | 10 | 6 |
| 4 | Two gates | 3 | 4.3 | 18 | 4 |
| 5 | Three ladders | 2 | 10.6 | 13 | 7 |
| 6 | Offcut | 1 | 3.9 | 20 | 4 |
| 7 | Paperweight | 0 | 9.5 | 11 | 4 |
| 8 | Two off the top | 1 | 3.7 | 20 | 3 |
| 9 | End to end | 0 | 8.8 | 10 | 4 |
| 10 | In two trips | 0 | 14.2 | 19 | 8 |

The player's scale: 0 means "could serve as the tutorial for a mechanic". So a 0 is not a bad level, as long as it stands where a tutorial belongs. *End to end* opens the welder chapter and *Paperweight* is third in the saw chapter, so both fit. *In two trips* closes the welder's first five and was meant to be a real challenge.

How well each predicted the feeling (1 perfect, 0 useless, below 0 backward): steps 0.07, Claude's guess 0.03, rating -0.46.

- **Everything is too easy for this player.** Nothing got more than 3, and the job rated hardest of all 102 got 0. This matters more than the order.
- **The player never spent more than 100 steps in total on a level**, wrong tries included, even with a mechanic they had never seen. For *In two trips* our stand-in went through 21,237 set-ups. It doesn't play anything like a person.
- **The player's proposal for a better measure: total steps taken divided by the fewest possible.** That takes the walking out of it, so long and short jobs can be compared. Two weak spots: on very short jobs one wrong try already looks big, and someone who thinks first and moves later looks as if it was easy. Not tried yet.
- **The rating pointed the wrong way.** Steps didn't predict anything either.
- **All five saw and welder jobs got 0 or 1**, the others 2 or 3. Possibly the machine on the board gives the answer away. **[ours]**
- **The test had a flaw:** those five came last, so practice could explain the low numbers just as well.
- One player and ten jobs is little. It is enough to stop trusting the rating, not enough to build a new one.

---

### Second test: One to ten

Ten new jobs (103 to 112), meant to be a 1 to a 10. The game now counts all steps until the first solution and divides them by the fewest possible.

They were found by a new stand-in (`src/player.h`) that walks the board, thinks 40, 150 or 500 positions ahead and has its steps counted the same way. These are its ratios. It is a program, not a person. On the ten rated jobs it fits only roughly: it gave Double shift 133 (rated 3) and End to end 88 (rated 0), so it is far off where two ladders or a welder are involved.

| Job | Fewest steps | Ratio, thinking 40 / 150 / 500 ahead |
|---|---|---|
| One, Two | 12, 12 | not measured, picked by eye |
| Three | 12 | 8 / 4 / 7 |
| Four | 17 | 10 / 8 / 6 |
| Five | 25 | 11 / 13 / 11 |
| Six | 19 | 74 / 78 / 36 |
| Seven | 35 | 37 / 41 / 22 |
| Eight | 45 | 48 / 25 / 19 |
| Nine | 31 | 194 / 155 / 53 |
| Ten | 47 | 70 / 75 / 21 |

The order from Six on is a judgement and not the ratio: number of parts that hang together, and steps that can't be taken back. The harder jobs are also longer, so this test can't tell length from difficulty.

**The results.** One player, the same one as before. "Still solvable" is the share of all reachable positions from which the job can still be done.

| Job | Fewest steps | Player's ratio | Still solvable | Ladders, crates |
|---|---|---|---|---|
| One | 12 | 2 | not measured | 1, none (two men) |
| Two | 12 | 3 | not measured | 1, none |
| Three | 12 | 7 | 28% | 1, two |
| Four | 17 | 23 | 37% | 1, two |
| Five | 25 | 14 | 46% | 1, three |
| Six | 19 | 19 | 40% | 1, two |
| Seven | 35 | 5 | 100% | 2, none |
| Eight | 45 | 21 | 26% | 1, one |
| Nine | 31 | 2 | 100% | 2, one |
| Ten | 47 | 4 | 80% | 2, one |

- **The player's ratio agrees with the player's feeling.** Four, Six and Eight were "the hardest by far", and they have the three highest ratios. So it is a usable measure.
- **Length predicted nothing** (correlation 0.07). The longest job, Ten, was "stupidly easy".
- **My order was wrong.** Seven, Nine and Ten were aimed at 7, 9 and 10 and came out as easy as One to Three. The stand-in's highest ratio, on Nine, belongs to one of the player's lowest.
- **The player's own explanation:** the hard ones were hard "because i didnt instantly see the thing it needed". One idea that stays hidden, not a long chain of steps.
- **Nine took 0 restarts and "0 minutes"**, which means under 30 seconds of counted time for about 60 steps: no stopping to think along the way. The timer of that build missed looking at the board before the first step (beyond about 20 seconds), but the player says the gimmick was clear "within like 5 seconds" of entering, so there was no long planning up front either. Fixed since.
- **Nine and Ten are the same idea**, says the player, and "you instantly see" it: weigh down the switches with one ladder, then keep the gate open with the other. Earlier jobs had already taught both halves (Doorstop, Leave one here). So a known trick stays easy however many steps it is wrapped in, and two jobs with the same trick count as one. The search didn't notice, because it compares boards and not ideas.
- **What separates the two groups here:** one ladder and crates that can be spoiled (ratio 7 to 23) against two ladders, or no crates (ratio 2 to 5). In the first group fewer than half of all positions can still be solved. With so few jobs that can be chance, and it doesn't explain the order inside the group.

### Third test: one job by hand

**This part gives away the solution of job 113, Slipway.**

The player asked for a job that takes 40 times the fewest steps, reasoned out instead of searched for. Slipway is one ladder, two crates, one plate, one gate and an ice field, 16 steps. The reasoning:

- **The idea in one sentence:** the gate has to be shut again behind you, because the shut gate is the only thing that stops your slide in the row of the goal.
- **A gate is something you open.** Every earlier job with a gate teaches that. Using it as a wall is a new use for a familiar thing, and people are slow to see those (section 4, a silent assumption).
- **The right step looks like a blunder.** You push the crate off the plate yourself, from the far side, and lock yourself in.
- **There is a decoy.** The second crate glides into the puddle and fills it by itself, which looks like progress. The solver needs no filled puddle.
- **The start goes well.** Getting through the gate is quick, so the doubt falls on what you do on the ice and not on the gate.

The solver confirms that it can't be done with a gate that never shuts. It says nothing about how hard that is to notice. What speaks against 40: the board is small (1617 positions), and somebody who tries everything on the ice may shut the gate by accident.

**Result: 4x, 58 seconds, 0 restarts.** Nowhere near 40, and below my own guess of 10 to 25. The reasoning about the hidden idea did not carry the job. Likely reasons, not confirmed by the player:

- On the ice there are only a few things to try, so the idea can be found by trying instead of by understanding.
- The ladder never has to turn. Four, Six and Eight (ratio 19 to 23) all need turning, pushing and changing grip in the same yard. Slipway left out what makes the ladder awkward.
- There is one idea and nothing after it. Once it is seen, the job is over.

The player confirmed the second one: "the ladder was too long to rotate so it cut the options massively".

### Fourth test: an open yard

**This part gives away the solution of job 114, Half done.**

A yard of 6 by 5 in which a ladder of 4 can turn, two plates, two crates, 29 steps. One crate stands on its plate from the start.

- **The idea in one sentence:** the crate that is already right has to be knocked off its plate, because it stands in the ladder's way, and you are the weight there yourself.
- **Undoing what is already done** is the kind of step people avoid (section 4, moves that look like a step back).
- **The obvious plan never works out.** Of the 107,866 positions that can be reached, none has a crate on both plates.
- **It can't be avoided.** With that crate fixed in its place the job has no solution.
- **Room to go wrong:** only 12% of the positions can still be solved. In Four, Six and Eight it was 26 to 40%.

The room and the kind of idea were thought up. That the crate on its plate has to go was noticed in one of the boards the solver found while trying the crates in every place, and was then built on. The stand-in of `src/player.h` gives it a ratio of about 6, but it has been wrong before.

**Result: 4x, 1 minute, 1 restart.** The same as Slipway, although the yard is open, has 67 times as many positions and far more dead ends. So neither the number of options nor the share of dead ends makes a job hard by itself.

- **Both jobs by hand came out at 4, the searched Four, Six and Eight at 19 to 23.** An idea that fits into one sentence may be just what this player sees quickly. With two jobs that is a guess.
- **The player's own explanation:** "i just knew the length of the ladder made it where the 2nd block didnt need to be on the left pressure plate which was the entire trick of the level". The plate and the gate are one ladder apart, so you stand on one and reach into the other. Foot in the door and other early jobs already teach that. The wrapping was new, the trick was not.
- **Hints were not the reason.** The texts that came with both jobs gave something away, but the player says they didn't really read them. The 4 counts.

## 10. Proposals

The step counter and a stand-in that walks (section 9) are built since; the rest is not.

1. Make jobs that are really hard, and have them rated before adding more.
2. Since the rating failed: count switches between objects instead of detours and compare again.
3. Record time, restarts and a 1 to 10 vote per job in a small local file that testers choose to send.
4. Look for jobs with many steps left after the last real decision.

---

## 11. What the first version got wrong

- It said that far from the goal moves "look almost random". The study found the opposite of chance: worse, but still sensible.
- It called the simulated player "half random and half perfect". It isn't, and it was tuned on the same levels.
- It called woven-together parts the best measured *cause*. It is the best predictor of order, in one study.
- It gave "83% and 0%" for two equal Rush Hour boards as if one were far harder. That was only about the shortest solution. 83% and 77% found some solution.
- It left out that failed matchstick solvers were told the answer.
- It left out the Move study, which found length moderately useful, and the difference between time and felt difficulty.
- It left out mental rotation.
- It said people don't search like computers as if that were settled.
- It promised a trust mark on every claim, but several tables had none.
- It shortened Traynor's quote and applied Teikari's to his own levels.
- Its six test jobs couldn't have tested anything.

What held up: nearly all the figures in the two tables, the 74% and 15%, the matchstick times and the wording of the quotes.

---

## 12. Sources

**Read in full**

1. Jarušek & Pelánek 2010, *Human Problem Solving: Sokoban Case Study*. https://www.fi.muni.cz/adaptivelearning/documents/sokoban.pdf
2. Jarušek & Pelánek 2011, *What Determines Difficulty of Transport Puzzles?* https://cdn.aaai.org/ocs/2518/2518-11200-1-PB.pdf
4. Ragni, Steffenhagen & Fangmeier 2011, on Rush Hour (20 people, 21 tasks). https://escholarship.org/uc/item/1wr6b29g
5. Olieslagers, Bnaya, Li & Ma 2024, on backward reasoning in Rush Hour (42 people). https://escholarship.org/uc/item/9h4863xm
6. Bennati, Brüssow, Ragni & Konieczny 2014, on Rush Hour planned in the head (30 people). https://escholarship.org/uc/item/8458c8hj
7. Knoblich, Ohlsson, Haider & Rhenius 1999, *Constraint Relaxation and Chunk Decomposition in Insight Problem Solving*, Journal of Experimental Psychology: Learning, Memory, and Cognition 25(6), 1534-1555. The table is from experiment 1A.
8. Pelánek 2014, *Difficulty Rating of Sudoku Puzzles*. https://arxiv.org/abs/1403.7373
10. Gunzelmann & Blessing 2000, *Why Are Some Problems Easy? New Insights into the Tower of Hanoi* (37 people, one page). https://escholarship.org/uc/item/1z35z517
11. Lomas, Patel, Forlizzi & Koedinger 2013, *Optimizing Challenge in an Educational Game Using Large-Scale Design Experiments*, CHI 2013, 89-98.
12. van Kreveld, Löffler & Mutser 2015, *Automated Puzzle Difficulty Estimation*. Move: 57 people, 80 levels picked evenly from 3 to 10 moves. Also Flow and Lazors. In Flow, level size went with felt difficulty (0.60) but hardly with time (0.14).

**Summary or excerpts only**

3. Li, Bnaya & Ma 2019, on errors and giving up in Rush Hour. https://escholarship.org/uc/item/2nx113qk
9. Sheridan & Reingold 2013, on the first idea in chess. https://www.ncbi.nlm.nih.gov/pmc/articles/PMC3790829/
13. Mental rotation, encyclopedia entry on the work of Shepard & Metzler. https://plato.stanford.edu/archives/spr2012/entries/mental-imagery/mental-rotation.html
14. Kirsh & Maglio 1994, *On Distinguishing Epistemic from Pragmatic Action* (Tetris). https://adrenaline.ucsd.edu/kirsh/Articles/CogsciJournal/DistinguishingEpi_prag.pdf
15. Ruddle and colleagues 2002, on moving large objects through virtual buildings. https://eprints.whiterose.ac.uk/4965/1

**Designers**

16. Patrick Traynor, interview 2023. https://gamedeveloper.com/design/patrick-s-parabox-
17. Arvi Teikari, interview 2018. https://www.gamedeveloper.com/disciplines/road-to-the-igf-hempuli-oy-s-i-baba-is-you-i-
18. Stuart Burfield 2021. https://www.gamedeveloper.com/game-platforms/reflections-on-puzzle-design-in-puzzledorf
19. Arvi Teikari, interview 2019. https://www.gamedeveloper.com/design/designing-i-baba-is-you-i-s-delightfully-innovative-rule-writing-system
20. Joel Goodwin 2023, *Puzzle Muddle*. https://www.electrondance.com/?p=16930
21. Tom Hermans 2018, *How to Make a Good Puzzle*. https://gamedeveloper.com/design/how-to-make-a-good-puzzle---an-explorable-explanation
