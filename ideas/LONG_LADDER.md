# Long Ladder

A grid puzzle game about carrying a ladder that is much too long. You can turn it, and you can shift where along it you're holding it. Both change what you can fit through, reach and push.

**From usbTypeF:** the idea of a very long ladder in a busy town ("aha yeah"), and making it a puzzle game: *"you can shift where on the ladder you are holding it and rotate, very interesting sokoban implications."*

Everything else here is a proposal.

## The rules

One key press is one step, and nothing moves unless you do. Unlimited undo.

You take up one tile. The ladder is a straight line of tiles, 5 long to begin with, held at shoulder height. You're always at one of its tiles, called the **grip**.

| Move | What happens | Not possible when |
|---|---|---|
| **Walk** | you and the ladder move one tile, any of four directions, ladder keeps pointing the same way | you or any part of the ladder would enter a wall |
| **Shift grip** | you stand still, the ladder slides one tile along its length | you're already at the end, or something fixed is in its way |
| **Turn** | the ladder swings a quarter circle around you, left or right | anything is in the area it sweeps |
| **Put down / pick up** | it lies where it was; pick it up at whichever tile you're on or next to | |

**The world has two heights.**
- **High** things (walls, stacked crates, people) stop you and the ladder.
- **Low** things (fences, benches, ditches, water) stop you, but the ladder passes over them.

**Pushing:** walking or shifting the grip pushes loose high things the ladder runs into, one tile, if there's room behind them. In the first version turning never pushes, it's just blocked. Pushing with a swing could be great or a mess, so try it once the rest is solid.

## Why this is interesting

These all follow from the rules above, with nothing special added:

- **Where you hold it decides whether you can turn.** Hold the end and you need one big empty quarter circle. Hold the middle and you need two small ones, on opposite sides.
- **Shifting your grip is a push.** You can shove a crate from two tiles away without taking a step, even across water.
- **The ladder is a bridge.** Put it down over a gap and walk across it. When you pick it up on the other side, you're holding the *other end*, so crossing changed your grip.
- **Every tight corner is a question.** A one-wide corner with walls all around can't be turned at all. So you need space on the inside of the corner, or to go through sideways, or to move the thing that's in the way first.
- **The back end counts.** The half behind you pushes, blocks and gets stuck as much as the half in front. That's the joke of the original idea, turned into a rule.
- **Putting it down is a move.** You can go through a gap alone and pull it after you, or leave it as a bridge you'll need later.

The closest relative is Stephen's Sausage Roll, where you carry a long fork. The difference here is the changing grip, and that you can let go. Puzzles should lean on those two.

## Rules to add later, one at a time

Each gets its own part of town, and each must make the old rules do something new:

1. **Leaning:** stand it against a wall and climb. A longer ladder reaches higher, and you can pull it up after you.
2. **Hanging things:** a bucket hooked on a rung travels with that rung. Turning swings it, shifting carries it.
3. **Other lengths:** 3, 4 and 7. Choosing which to bring, or needing two.
4. **People:** they take one step whenever you do, along a path you can see, and duck or don't.
5. **Turntables, conveyor belts, a revolving door.**
6. **A second person** on the other end: two grips, one ladder, and you control both.

Leave out rules that can be rewritten and levels inside levels. usbTypeF already ruled those out for Travelling Spaceman.

## The town

- Each puzzle is a small job in a town: change the streetlamp bulb, get the cat down, hang the banner, rescue the man on the roof.
- **Goal:** you and the ladder at the marked spot. Easy to see at a glance, and it means you can't just abandon the ladder.
- The town is one connected place with several jobs open at once, so being stuck on one never stops you.
- Slapstick is in the animation, never in the rules. Hats get knocked off, a cat rides the far end, someone ducks and straightens up just in time for the other end. None of it changes the puzzle.

## Controls

WASD walks. Q and E turn. Mouse wheel or Shift + W/S shifts the grip. Space puts down and picks up. Z undoes, R restarts.

- Before a turn, show the area it would sweep. When it's blocked, light up what's in the way, so a refused move always explains itself.
- Seen from above at an angle, with every tile and both ladder ends always visible.

## Build this first

The four moves, walls, low fences, gaps and crates, plain blocks for graphics, and **12 levels**. Plus a solver.

The whole position is small (where you are, which way it points, your grip, where the crates are), so a solver can check every level: that it's possible, the shortest solution, and that **it can't be done without the trick it's about**. That last check matters most. The tools in `../travelling-spaceman` and `../banban` do this already.

A rough order for the 12: walk through a door lengthwise, turn in the open, turn holding the middle, shift to fit, shift to push, push over water, bridge, bridge and pick up from the other end, then four that mix them.

**It works if**
- the first level needs no text
- at least three of the 12 make you say "oh, *that's* why"
- you never lose track of which end is which
- you blame yourself when you're stuck, not the controls

**Biggest risks**
- **Fiddliness.** If the right idea takes 40 key presses to carry out, the level is too big. Keep them small and the solutions short.
- **Turning.** Players have to be able to predict the sweep. If they can't after ten minutes, simplify the rule before making more levels.

After that: fewer, longer and more inventive levels beat lots of similar ones. That was usbTypeF's verdict on Travelling Spaceman.

## Making it

- Everything in one step happens at the same time, in the rules and in the animation. Animations run on time, not on frames.
- Look: not decided, ask usbTypeF. Suggestion: a sunny toy-like town with chunky little people, very readable from above. Make the models in Blender, not from simple shapes in code.
- Sound: a wooden clonk that tells you which end hit.
- An original hand-made font, not Determination.
