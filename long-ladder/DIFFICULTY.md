# What people find hard in puzzles

Research notes for Long Ladder, about Sokoban and its relatives first and other puzzles and games second. Written 2026-12-30.

Every claim has a mark that says how far to trust it:

- **[study]** a published study that was read in full for this document
- **[abstract]** only the study's summary was read
- **[second-hand]** taken from search excerpts or from another paper's description; check it before relying on it
- **[designer]** what an experienced designer says; experience, not measurement
- **[ours]** our own conclusion or proposal, not tested on anybody

Numbers in [brackets] point to the sources at the end.

---

## 1. The short version

1. **Length is a poor measure in Sokoban.** The shortest solution predicts solving time only weakly there. It does predict it well in Rush Hour, so this depends on the game. **[study]** [1, 2]
2. **Interlocking is the best measured cause of difficulty in Sokoban.** A level is easy when you can finish one part and then the other. It is hard when you must keep switching between parts because each depends on the other. **[study]** [1]
3. **Moves that look wrong are hard.** Pushing something away from its goal, or undoing what you just achieved, costs people a lot of time. **[study]** [1]
4. **What people assume blocks them more than what they have to work out.** Many one-move puzzles go unsolved for five minutes because the solver silently ruled the move out. **[study]** [7]
5. **That kind of difficulty works once.** After one encounter with the idea, the same kind of puzzle is easy. **[study]** [7]
6. **People don't search like computers.** They work backward from the goal in short chains, notice patterns and give up on dull searching. How long a program searches is not how hard it is for a person. **[study]** [1, 5, 8]
7. **Harder is not the same as better.** A puzzle can be hard because it is deep, or because it is cluttered, tedious or unclear. Only the first kind is worth having. **[designer]** [12, 13, 15]
8. **No formula replaces watching people play.** The best Sokoban measures still miss a good part of the differences. **[study]** [1]

---

## 2. What predicts difficulty, in numbers

The main source is a study of 35 Sokoban levels that look alike: four boxes each, similar size. 294 people spent 785 hours on them. The typical time to solve ranged from about one minute to nearly an hour, although the levels look equally big. [1]

A value of 1 means a perfect prediction of solving time, 0 means none. The second column only compares the order of the levels.

| What was measured in the level | Time | Order |
|---|---|---|
| Number of possible positions | -0.11 | -0.07 |
| Choices per position | -0.24 | -0.36 |
| Length of the shortest solution | 0.30 | 0.47 |
| Moves that take a box away from its goal | 0.52 | 0.69 |
| How often you change to another box | 0.51 | 0.74 |
| **How often you switch between two groups of boxes** | **0.63** | **0.82** |
| Simulated player, half random and half perfect | 0.76 | 0.66 |

The study's clearest example: a level that splits into two separate jobs took 3 minutes. One where the two halves are woven together took 54 minutes. The first needs 2 switches between the halves, the second 7. **[study]** [1]

### The same measure in different puzzles

| Shortest solution against solving time | Time | Order |
|---|---|---|
| Rush Hour (45 boards) | 0.77 | 0.90 |
| Sokoban (35 levels) | 0.19 | 0.41 |
| Replacement puzzle (40 boards) | 0.28 | 0.21 |

**[study]** [2]. The Sokoban figures differ a little from the first table because this is a separate paper by the same authors.

They offer two possible reasons: in Rush Hour it is easy to picture what a move does, and every move can be taken back. Neither is proven.

Even in Rush Hour, length is not everything. Two boards with equally long solutions and about the same number of positions were solved perfectly by 83% and by 0% of people. **[study]** [6]

---

## 3. How people actually solve

**Backward from the goal.** "The car must get out, so this truck must move, so that car must move first." In a Rush Hour study with 42 people, 80 to 90% of moves fit this kind of chain. **[study]** [5]

**In short chains.** People prefer a short train of thought to a better long one. Far from the goal their moves look almost random, and close to it they make few mistakes. **[study]** [5]

**Wander, then run.** In Sokoban most of the time goes into the first part. Many hard levels have a narrow passage: people drift around in front of it, and once they are through they finish quickly. **[study]** [1]

**They sense a lost position.** About 74% of the possible Sokoban positions can no longer be won, but people spend only about 15% of their time in them. They notice and start over. **[study]** [1]

**They see groups, not pieces.** Neighboring parallel cars in Rush Hour are seen as one object. With such a group on the board, only 31% found the best solution, against 77% without. About as many still found some solution. **[study]** [6]

**The first idea sticks.** Chess experts who had spotted a familiar solution said they were looking for a better one, while their eyes stayed on the squares of the first. When the familiar move was plainly a blunder, they let go of it. **[second-hand]** [9]

---

## 4. The causes of difficulty

Good causes give the player something to understand.

### Interlocking
A needs B first, and B needs A out of the way. Rush Hour tasks with more subgoals, and with circles in which cars block each other, took more extra moves. **[study]** [4]
*In a ladder game:* the plank that opens the gate is also the bridge you need behind it. **[ours]**

### Moves that look like a step back
People judge a position by how close it looks to the goal. A solution that has to get worse first runs against that. **[study]** [1]
*In a ladder game:* carrying the ladder away from the outline to turn it around. **[ours]**

### A hidden assumption
Matchstick puzzles show this very cleanly, because each one takes exactly one move. Typical time to solve, with a limit of 300 seconds:

| What you have to drop | First time | Second time |
|---|---|---|
| Nothing unusual: move a stick between numbers | 40 s | 33 s |
| "The signs stay as they are" | 155 s | 38 s |
| "It must be an ordinary equation" | 300 s (more than half failed) | 10 s |
| "An X is one thing, not two sticks" | 140 s | 42 s |

The more fundamental the assumption, the longer people are stuck. A single encounter removed the difference. **[study]** [7]
*In a ladder game:* "a ladder is for carrying", until you use it to hold a gate open. **[ours]**

### Few places to continue
Two Sudokus that need only the simplest steps can differ by a factor of two in difficulty. The harder one offers fewer places where a step is possible at that moment. **[study]** [8]

### Too much to hold in your head
Puzzles with the same structure as the Tower of Hanoi but a different story can take far longer, because each step is harder to picture. The effect is well known. The often quoted "16 times" was not confirmed. **[second-hand]** [10]

### Many choices
In Rush Hour, more possible moves led to more errors, restarts and giving up. **[abstract]** [3] In Sokoban, more choices did not make levels harder. **[study]** [1] So adding options is not a reliable way to add depth.

---

## 5. Difficulty that isn't worth having

| Looks like depth | What it really is | What to do |
|---|---|---|
| Long solution | Work, if the idea was understood long ago | End the level soon after the idea |
| Big level | More to look at, not more to think about | Shrink it until something breaks |
| Many mechanics at once | Overload at first sight | Fewer parts that do more |
| Useless objects | A trick at the player's expense | Remove them, or give them a second use |
| A rule nobody could know | Guessing | Teach it in a harmless place first |
| A mistake you notice ten moves later | Punishment | Unlimited undo, visible consequences |
| Fiddly controls | Difficulty in the hands | Make each decision one key press |

What designers say:

- Stuart Burfield (Puzzledorf), on testers who gave up: "It was not the difficulty that scared people off, but having too much information to take in at a glance." [15]
- Patrick Traynor (Patrick's Parabox): "make the easiest possible version of a puzzle, that still features the interesting idea or point." [12]
- Arvi Teikari (Baba Is You) likes levels that present "simple but hard-to-wrap-your-head-around situations." [14]
- Saman Bemel-Benrud (Wilderplace), on limiting undo: "It mostly just made the game more stressful." [16]
- Notes on a talk by Elyot Grant: a eureka moment followed by "a slog of uninteresting steps" weakens a puzzle. These are the note-taker's words. **[second-hand]** [17]

They don't all agree. Tom Hermans calls the minimum number of steps "a good measurement of how difficult a puzzle is" [13]. The Sokoban data speaks against that as a general rule, the Rush Hour data speaks for it there.

---

## 6. Difficulty and fun

**Beginners want easy.** In two experiments with about 10,000 and 70,000 plays of a school math game, people played longer the easier it was. No level of "too easy" showed up. More variety also kept them playing. **[study]** [11]

**Experienced players want a stretch.** Online chess players enjoyed games most against somewhat stronger opponents, and close games most of all. **[second-hand, described in 11]**

The authors suggest that experience, free choice and knowing the difficulty beforehand may explain the gap. They did not test this. Neither group is the typical puzzle fan, and playing longer is not the same as enjoying it more.

What this suggests for a puzzle game **[ours]**:

- Make the opening chapter truly easy. It is there to teach and to build trust.
- Let the difficulty rise in waves: a new idea starts easy again.
- Always leave another puzzle open for someone who is stuck.
- Tell people when a level is a hard one, so that failing feels fair.
- Don't use one surprise twice as if it were new. The second time it is practice, which is fine if it is meant as practice.

---

## 7. Other kinds of games

This part is mostly reasoning from the findings above and was researched far less. **[ours]**

- **Deduction puzzles** (Sudoku): hard when the needed step is complex and when there are few places to go on. **[study]** [8]
- **Rule-changing puzzles** (Baba Is You): hard through assumptions. Teikari says levels "very easily become overwhelming" as the number of active rules grows. **[designer]** [18]
- **Action games:** time limits hit hard. In the math game, very short limits drove players away more than anything else that was changed. **[study]** [11]
- **Strategy games:** many interlocking goals with delayed results, so it is hard to tell which decision was the mistake.

---

## 8. Checklist for a level

**Before building**
- [ ] What will the player understand afterward that they didn't before? One sentence.
- [ ] Which wrong idea will they try first, and does the level show them *why* it fails?

**To make it harder in a good way**
- [ ] Make two parts depend on each other, instead of adding a third part.
- [ ] Make the right path look worse at one point.
- [ ] Use a known object for something new.
- [ ] Remove the alternative routes, so the idea can't be avoided.

**To remove bad difficulty**
- [ ] Take away every tile and object that isn't needed. Still a puzzle?
- [ ] How many steps are left once the idea is clear? Cut them.
- [ ] Is a lost position recognizable as lost?
- [ ] Is everything that matters visible, and clearly separate from decoration?

**Order**
- [ ] Has each mechanic been seen alone before it is combined?
- [ ] Is there an easier level after each hard one?

---

## 9. Measuring it with real people

A designer can't judge their own level, because they know the answer. Traynor found through testing that his difficulty curve was "way too steep". **[designer]** [19]

**What to write down for each level:** time until solved, whether it was solved at all, restarts, and where the player sat still for a long time.

**How to read it:**
- Use the typical (middle) time, not the average. One person who leaves for coffee ruins an average.
- Time and the number of people who finish tell almost the same story in Sokoban (-0.95). **[study]** [1] With few testers, "did they finish" may be enough.
- Ask one question afterward: "What was the trick?" Somebody who solved it but can't say got there by luck.
- Quiet thinking is good. Repeating the same failed move is a sign that the level doesn't explain itself.

Even five people who play the same ten levels would tell us more than our formula does. **[ours]**

---

## 10. What this means for Long Ladder

### What already fits
- Unlimited undo, and one key is one step.
- Red crosses show why a turn is blocked.
- Every job is open from the start, so nobody is locked in.
- The computer proves that each job needs its trick, so the idea can't be avoided.
- The hard jobs are no longer ordered by steps.

### Where our rating (`src/hard.h`) is weak
It sends a stand-in player at each job who always tries what looks closest to the outline, and counts the detours. That covers "the right path looks worse at first". It doesn't cover the rest:

- **It ignores interlocking**, the strongest measured cause in Sokoban.
- **It never gets tired or forgets.** In Sudoku, counting the steps of a blind computer search predicted human time very badly (0.16 and 0.25 in two sets of puzzles), while a simple imitation of human reasoning reached 0.74 and 0.88. **[study]** [8] Our stand-in is not blind, but it is closer to a search than to a person.
- **It knows no surprise.** To the program, the first gate held open with a ladder is a move like any other.
- **Nobody has checked it.** The ratings are guesses until people play.

### Jobs worth testing first
These are the ones where our rating and the step count disagree most, so real players would settle it quickly:

| Job | Steps | Our rating |
|---|---|---|
| Two off the top | 20 | 3.7 (long but easy) |
| Skating partners | 9 | 5.0 |
| Three ladders | 13 | 10.6 |
| The short way | 14 | 10.6 |
| The window | 17 | 12.3 |
| In two trips | 19 | 14.2 (hardest) |

### Proposals, none of them built
1. **Count the switches** between ladders, blocks and workers in the shortest solution, and add that to the rating.
2. **Count the steps back**, where something already in place has to be moved again.
3. **Write down times.** The game could keep time, restarts and undos per job in a small local file that testers choose to send.
4. **Look for the slog.** Find jobs where many steps remain after the last real decision, and shorten them.
5. **Mark the hard jobs** in the list, so people know what they are walking into.

---

## 11. How far to trust this

- The Sokoban results come from 35 levels with four boxes and unpaid volunteers on the internet. The authors themselves warn against reading too much into the exact numbers.
- These figures show what goes together with difficulty. They don't prove what causes it.
- Rush Hour and Sokoban disagree on something as basic as length. Long Ladder is neither, so nothing here is certain to carry over. Every Long Ladder move can be undone, but many can't simply be walked back, which makes it closer to Sokoban. **[ours]**
- Nobody has studied a ladder puzzle, as far as this search found.

---

## 12. Sources

**Read in full**
1. Jarušek & Pelánek 2010, *Human Problem Solving: Sokoban Case Study*. https://www.fi.muni.cz/adaptivelearning/documents/sokoban.pdf
2. Jarušek & Pelánek 2011, *What Determines Difficulty of Transport Puzzles?* https://cdn.aaai.org/ocs/2518/2518-11200-1-PB.pdf
4. Ragni, Steffenhagen & Fangmeier 2011, on Rush Hour and structural complexity. https://escholarship.org/uc/item/1wr6b29g
5. Olieslagers, Bnaya, Li & Ma 2024, on backward reasoning in Rush Hour. https://escholarship.org/uc/item/9h4863xm
6. Bennati, Brüssow, Ragni & Konieczny 2014, on perception in Rush Hour. https://escholarship.org/uc/item/8458c8hj
7. Knoblich, Ohlsson, Haider & Rhenius 1999, *Constraint Relaxation and Chunk Decomposition in Insight Problem Solving*, Journal of Experimental Psychology: Learning, Memory, and Cognition 25(6), 1534-1555. The table in section 4 is from experiment 1A, with 20 people.
8. Pelánek 2014, *Difficulty Rating of Sudoku Puzzles: An Overview and Evaluation*. https://arxiv.org/abs/1403.7373
11. Lomas, Patel, Forlizzi & Koedinger 2013, *Optimizing Challenge in an Educational Game Using Large-Scale Design Experiments*, CHI 2013, 89-98.

**Summary or excerpts only**

3. Li, Bnaya & Ma 2019, on errors and giving up in Rush Hour. https://escholarship.org/uc/item/2nx113qk
9. Sheridan & Reingold 2013, on the first idea in chess. https://www.ncbi.nlm.nih.gov/pmc/articles/PMC3790829/ and the earlier study by Bilalić, McLeod & Gobet 2008. https://pubmed.ncbi.nlm.nih.gov/18565505/
10. Kotovsky, Hayes & Simon 1985, *Why Are Some Problems Hard?*, Cognitive Psychology 17, 248-294. Follow-up: https://escholarship.org/content/qt1z35z517/qt1z35z517.pdf

**Designers**

12. Patrick Traynor, interview 2023. https://gamedeveloper.com/design/patrick-s-parabox-
13. Tom Hermans 2018, *How to Make a Good Puzzle*. https://gamedeveloper.com/design/how-to-make-a-good-puzzle---an-explorable-explanation
14. Arvi Teikari, interview 2018. https://www.gamedeveloper.com/disciplines/road-to-the-igf-hempuli-oy-s-i-baba-is-you-i-
15. Stuart Burfield 2021, *Reflections on Puzzle Design in Puzzledorf*. https://www.gamedeveloper.com/game-platforms/reflections-on-puzzle-design-in-puzzledorf
16. Joel Goodwin 2023, *Puzzle Muddle*, with several designers. https://www.electrondance.com/?p=16930
17. Notes on Elyot Grant's *30 Puzzle Design Lessons*. https://diplograph.net/notes/games/puzzle-design/puzzles-should-have-a-rewarding-ending (the talk itself: https://gdcvault.com/play/1027306/30-Puzzle-Design-Lessons-From)
18. Arvi Teikari, interview 2019. https://www.gamedeveloper.com/design/designing-i-baba-is-you-i-s-delightfully-innovative-rule-writing-system
19. Patrick Traynor, interview 2020. https://www.gamedeveloper.com/disciplines/road-to-the-igf-patrick-traynor-s-i-patrick-s-parabox-i-
