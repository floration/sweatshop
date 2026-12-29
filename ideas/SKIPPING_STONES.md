# Skipping Stones (working title)

A quiet forest, a big lake in the middle, a wide pebbly beach, mountains all around. The whole point is to skip rocks, alone or with friends.

**From usbTypeF** marks what was asked for. **Proposal** marks details filled in here, which are free to change.

## The place

**From usbTypeF**
- Forest with a big lake in the middle, a large rocky/pebbly beach, surrounded by mountains.
- World made with ggscapes, sky from UniverseBox.
- Medium poly, textured, like a PC game from the mid 2010s.

**Proposal**
- One hand-tuned map, not a random one, so people learn its spots: the main beach, a sheltered cove with glassy water, a windy point, a river mouth with current, a quarry, a scree slope, a high mountain pond.
- The lake is big enough that nobody reaches the far shore early on. Skipping one all the way across is the legend throw.
- Time of day changes, and it matters: dawn is still and misty, afternoon is windy, evening goes calm again.

**Using ggscapes and UniverseBox here**
- `../operand` already does both: ggscapes' ground and plant generators copied into `ggs/`, and UniverseBox in `universebox_src/`. Look there first. Copy the code; never edit the other projects.
- ggscapes' exported `.glb` models only have vertex colors, so they won't give the textured look. Its height maps (16-bit, plus masks) or its generator code are the better start, with real textures on top: albedo, normal and roughness for rock, pebbles, bark, forest floor and moss.
- ggscapes can't put its clouds on a UniverseBox sky. If we want moving clouds, the game has to draw them itself.
- Mid 2010s look: normal maps, one crisp sun with cascaded shadows, ambient occlusion, light fog in the valleys, soft bloom, alpha-tested foliage, water with real reflections. No pixelation, no low-res filter.

## Stones

**From usbTypeF**
- Pick up rocks and other things from the beach and the surrounding area.
- Explore the mountains for more.
- Use a pickaxe and other tools to break rocks into pieces.

**Proposal**
- A stone is a real shape, not an item type. Mass, balance, flatness, edge and roughness are all worked out from its mesh and its rock, and those are what the physics uses. No hidden "skip power" number.
- Rock types behave differently: slate splits into thin flat plates, granite is heavy and chunky, sandstone wears smooth but crumbles, pumice floats, obsidian is thin and sharp and shatters.
- Breaking follows the rock: where you hit and how hard decides the crack, and layered rock splits along its layers. Every piece is a stone you can throw.
- Tools: **pickaxe** to break big rock, **hammer and chisel** to split and trim, **a rough stone to grind on** for rounding an edge. Shaping takes care, and one bad hit ruins a good one.
- Turn a stone over in your hand before you throw. You learn to judge it by eye; there are no star ratings.
- A small pouch, so you choose what to carry. A favorite can be kept on a shelf at camp, but thrown stones are gone, unless you wade in or find them washed up.
- Other things can be thrown too: sticks, pine cones, bark, bottle caps, ice in winter. Most are terrible, and that's the fun of it.

## The throw

**From usbTypeF**
- Trace a profile line with the mouse. Faster and more accurate means a better throw.
- Easy to start, very hard to master.
- Wind, water surface and the stone itself all affect it too.

**Proposal**
1. **Aim:** look where you want it to go. Wind shows in the grass, trees and ripples, not in an arrow.
2. **Grip:** pick how you hold it. This sets the stone's tilt. Scroll to adjust.
3. **Trace:** hold the mouse button and a curved line appears, the path of a sidearm swing. Follow it and release at the end.

What each part of the trace does:

| What you do | What it changes |
|---|---|
| Speed along the line | throw speed |
| Speed through the final flick | spin |
| Straying from the line | wobble, and a tilt that's a little off |
| Height of your line at the end | how steeply it comes down |
| When you let go | direction, left or right |

- The line depends on the stone and the grip: a heavy one wants a longer, slower swing, a small one a quick snap.
- **Easy start:** a short, wide line that forgives a lot. Anyone gets three or four skips in the first minute.
- **Hard to master:** the guide fades as you get better, or can be switched off, until you throw from memory. Experts leave the line on purpose to curve a throw around a rock or into the wind.
- Same input, same throw. No random spread: if it went wrong, it was you, the wind, the water or the stone.
- Mouse movement must be read raw and by time, so it feels the same at any frame rate. Sensitivity and line size are settings.

## The skip

**From usbTypeF:** very detailed, physically simulated stones on water that realistically reacts to the stones, the wind, fish and everything else.

**Proposal, the stone**
- A full rigid body at a small fixed time step, with the real mass and inertia of its mesh.
- In the air: drag, lift, and wind that varies by place and height.
- On the water: work out the force on each wet triangle from its angle and speed against the moving water, then add it all up. Skips should come out of that sum. Never script "bounce if the angle is good".
- Spin has to matter by itself, by holding the stone's tilt steady between hits. A stone without spin should tumble and sink.
- Every hit costs speed, so skips get shorter and closer together until it skitters, settles and sinks. You should see it go down in clear water.

Real numbers to check against:
- Lab experiments found that about **20 degrees** between stone and water works best.
- The world record is **88 skips** (Kurt Steiner, 2013). A perfect throw with a perfect stone on glassy water should land in that region, and an average beach throw should get about 3 to 8.

**Proposal, the water**
- A real wave simulation in a fine grid around the stone, blended into cheaper wind waves for the rest of the lake.
- Each hit pushes the water, leaving a dent, a splash crown and rings that spread, cross each other and bounce off rocks and shore.
- Those rings are real to the next stone. Throwing into your own ripples, or a friend's, changes the throw.
- Wind roughens the lake in moving patches, with calm water behind islands and in coves.
- Fish swim below, scatter from splashes and sometimes jump. A stone can bounce off one. Ducks, floating logs, reeds, lily pads, drifting leaves and rain all touch the water the same way.
- What you see and what the stone hits must be the same surface.

## Playing

**Proposal**
- **Alone:** wander, collect, break rocks, throw. A notebook keeps your best throws: skips, distance, which stone, where, and the wind that day. Replay any of them from the water's surface.
- **Together, 2 to 8 players:** everyone on the same beach, free to do what they like. Hand someone a good stone. Watch their throw.
- **Optional contests** started from a campfire: most skips, longest throw, hit the floating target, closest to the log, same stone for everyone, or everyone throws at once.
- No shop, no experience points, no upgrades. You get better, and you find better stones.

**Multiplayer notes**
- One player hosts. The host decides on wind, waves, fish and time.
- Send the stone's shape, the throw and the starting state, and let the host's result count. Other players see the host's flight, so everyone agrees on the skip count.
- Big ripples have to match for everyone, because they change throws. Small foam and spray can differ.
- `../operand` has working LAN and internet hosting to learn from.

## Sound

It carries half the game: the tick, tick, tick-tick-tikikik of a good throw, a different note per rock and speed, the echo off the mountains, pebbles crunching, wind in the trees, a loon far away. Little or no music.

## Build this first

A stretch of beach, the lake, the sky, ten different stones lying around, and the throw. Nothing else until throwing is fun.

1. Stone physics with a test that throws thousands of stones without drawing anything, and prints skips against angle, speed and spin.
2. The mouse trace, and tuning it.
3. Water that reacts and looks right up close.
4. The full world, picking up and breaking rocks.
5. Multiplayer.

**It works if**
- a first-time player gets a few skips within a minute
- after an hour you're clearly better, and you can feel why
- round, flat, heavy and lopsided stones all fly differently without special rules
- the best angle in the test comes out near 20 degrees on its own
- you throw one more, then one more

**Biggest risks:** the trace feeling like a chore instead of a throw, and the water: it has to be detailed near the stone, cheap across the lake, and the same for every player.

## House notes

- Windows, C++17 and Vulkan, no external libraries, laid out like the other games here.
- An original hand-made font, not Determination. Keep text off the screen while playing.
- First person: lock the mouse to the window while the cursor is hidden, and release it in menus and on alt-tab.
