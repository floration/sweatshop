# Tall Order

You're a waiter carrying a stupidly tall, wobbling stack of plates through a packed restaurant. Every table adds more, and nobody gets out of your way.

usbTypeF picked the idea ("aha yes yes"). Everything below the pitch is a proposal, so change whatever doesn't feel right.

## The feel

- One physical thing that is simple to understand and hard to control.
- Funny because you're being careful, not because the controls are bad. When the stack falls, you should know why.
- The best moment is the long, awful lean when you might still save it.

## Controls

- **WASD:** walk. You have weight, so stopping is harder than going.
- **Mouse:** tilt the tray. Lean it into a turn or a stop to keep the stack over your hand.
- **Shift:** hurry. **Space:** brace, which steadies the tray but slows you to a shuffle.
- **E or left click:** take dishes from a table, or set the stack down at the kitchen.

Camera: third person, behind and a little above, so you see the whole stack and the room ahead. It pulls back as the stack grows.

## The stack

- Every plate, bowl, glass and leftover is its own physics object with its own weight, size and grip.
- Order matters. Big plates at the bottom are steady; a soup bowl under a platter is a mistake you carry all the way back.
- Losing a few off the top is a setback, not the end. Losing the lot is a spectacular crash, and the whole room claps.

## The room

- Chairs slide out, kids run past, the kitchen door swings both ways, someone stands up to give a toast.
- Every hazard gives a warning first: a chair scrapes, a kid giggles, a glass is tapped.
- People react: they duck, gasp, lean away and stare at the stack.

## A shift

1. Tables finish eating and need clearing.
2. Pick up as much as you dare. A taller stack in one trip pays a much bigger tip.
3. Get it to the kitchen, then go again until closing.
4. Breakages come out of your pay. At the end you see your money, your tallest delivery and what you broke.

The question all shift long: **one more table, or go back now?**

## Later places

Diner, wedding, train dining car, cruise ship in a storm, and a revolving restaurant that turns too fast. Each one changes how the floor moves or how people behave.

## Build this first

One diner, one tray, plates, bowls and glasses, about eight tables, a kitchen door, seated customers, and two hazards: chairs sliding out and people walking around. Plus the tip rule and the crash.

No menus full of upgrades and no second location until carrying the stack is fun by itself.

**It works if:**
- five plates is easy, fifteen is tense, and thirty is possible but only with practice
- a resting stack stays still and doesn't jitter or creep
- a good player can visibly save a bad lean by tilting
- after a crash you want to go again right away

The stack is the main technical risk. Tall piles of loose objects tend to jitter or slide apart in a physics engine, so get that solid before building the restaurant. Test it with a bot that carries stacks of 5, 15 and 30 along the same route.

## Look and sound

- Look: not decided, ask usbTypeF. Suggestion: a warm, slightly shabby 1970s diner with chunky, expressive customers.
- Sound carries a lot here: china clinking faster as the wobble gets worse, the room going quiet during a big lean, then the crash and applause.
- Text: an original hand-made font, as in usbTypeF's other projects, not Determination.

## Related idea for later

Long Ladder: carrying a 30-foot ladder through a busy town, where the far end wrecks things behind you. usbTypeF liked that one too, and it could reuse the people, furniture and breakables from this game.
