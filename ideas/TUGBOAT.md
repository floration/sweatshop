# Tugboat (working title)

You're a tiny tug pushing ships 100 times your size through a cramped harbor. Nothing stops quickly, so you have to start braking a minute before you need to.

usbTypeF said yes to the idea. The pitch is agreed. Everything below it is a proposal, so change whatever doesn't feel right.

## The feel

- **You're small, strong and quick. The ship is none of those things.** The tug turns on the spot, and the ship takes a minute to notice you.
- **Slow, but never idle.** The ship is slow; you're racing around it to be at the next spot in time.
- **It's always your own doing.** A crash is something you started a minute ago. You see it coming, and sometimes you can still save it.
- The best moment: 50,000 tons touching the dock so gently that nothing makes a sound.

## The numbers

Real ones are a good place to start, because they already give the feel in the pitch:

- The tug weighs 500 tons and pushes with about 60 tons of force.
- The ship weighs 50,000 tons.
- One tug pushing flat out changes the ship's speed by about 0.012 m/s every second. So from a walking pace of 1 m/s, stopping takes about **80 seconds and 40 meters**, and a bit more in reality, because the ship drags water along with it.

If that turns out to be boring instead of tense, make the ships lighter or the harbor tighter. Don't add a brake.

## What you do

- **Push** with your padded bow. Where you push matters: near the middle moves it sideways, near an end turns it.
- **Pull** on a line. It stretches, hums, and snaps if you jerk it. You can hang on behind as a living brake.
- **Get around.** You can't push both sides at once, so every plan is about where you need to be next.
- **Wash:** the water from your propellers pushes things too. It nudges small boats, clears floating junk, and shoves you off course if you're careless.
- **Radio:** the ship's captain can give you dead slow ahead, dead slow astern or rudder. It takes them a while, and not all of them are good at it.

**Controls:** the tug has two thrusters that turn all the way around, like many real harbor tugs. Simple mode: point the stick or WASD and it goes there, mouse to look. Expert mode: each thruster by itself. Hold a button to lean on the ship and keep pushing.

**Camera:** behind the tug, pulling up and out when you're working, so you can see the ship's far end and the gap you're aiming for.

## What works against you

- **Wind** on tall ships. A car carrier is a sail with a garage in it.
- **Current and tide,** stronger in the channel, slack behind the pier.
- **Shallow water,** where big ships get sluggish.
- **Other traffic:** ferries on a schedule, sailboats that think they have right of way.
- **Fog and night,** with lights, horns and buoys to go by.

You can see all of it in the flags, the smoke and the water, without arrows on the screen.

## Jobs

Each one is a different problem, not the same one with a bigger ship:

- Bring a freighter in and lay it against the dock.
- Turn a tanker around in a basin only slightly longer than it is.
- Take a barge with a house on it under a low bridge at the right tide.
- Hold a cruise ship against the wind while it ties up.
- Catch a ship that lost its engine before it drifts into the pier.
- Tow a very old battleship to the scrapyard without breaking it.
- Bring an iceberg in from the sea, melting and rolling over as you go.

You're paid for the job, minus what you broke, with extra for a gentle landing. Every scrape stays on your tug.

One harbor for the whole game, which you get to know by heart: the bad corner, the calm spot, the bridge.

## Build this first

One basin with a dock and a bend, one tug, one 50,000 ton ship. Push only, no lines yet. Bring the ship from the entrance to its berth.

Plain water that shows wake and wash. No jobs list, no money, no weather.

**It works if**
- after five minutes you start slowing the ship down before you need to
- a first try ends in a crash, a third try ends in a bad docking, and a good one takes an hour of practice
- you're moving nearly all the time, not waiting
- a soft landing makes you let out your breath

**Test it without graphics:** a careful bot and a careless bot bringing in the same ship. The careful one should dock and the careless one should hit something. If both dock, it's too easy.

**Biggest risks**
- **Boredom.** This is the big one. If you spend more than about ten seconds just waiting, the distances are too long.
- **Contact between tug and ship.** Leaning on a moving hull has to feel solid: no jittering, no bouncing off, no sliding along it like ice.
- **Judging speed.** 0.2 m/s and 0.6 m/s look alike from a distance, and one of them wrecks the dock. Wake, sound and how the pier slides past have to tell you. A speed readout can be an option.

## Making it

- Look: not decided, ask usbTypeF. Suggestion: a rusty, busy harbor at golden hour, with a stubby, well-worn tug you get fond of.
- Make the models in Blender from the start. In Tall Order the ones built from simple shapes in code were rejected.
- Sky from UniverseBox (`../operand` shows how to use it).
- Sound: engine note that strains under load, steel groaning, the line humming before it snaps, horns across the water.
- An original hand-made font, not Determination.

## For later, if it's good

- **Two to four players, each in their own tug, on one ship.** It fits perfectly: one at each end, and you have to talk to each other. Keep it in mind when writing the physics, even though it comes later.
- Other tugs, and a harbor that grows busier as you get known.
