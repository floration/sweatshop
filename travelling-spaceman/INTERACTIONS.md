# Test lab: every piece and every pair

Written by the game itself: each line is what really happens when that room is played in the lab.
**Bold** ones do something special, in the others things just behave as usual. 1508 rooms, 541 of them special.

## Pieces

Every single piece. Say no here and all rooms with that piece are skipped.

- Regular ground: The default. Holds everything on every side, whatever it looks like.
- Bare metal: You walk on it as normal. Cargo gets no grip and slides straight off.
- Wet moss: The other way round: you slip, cargo stays put.
- Ice: Everything slides, round edges too, until something stops it.
- Snow: Stops whatever slides. Pressed flat into ice once something has been on it.
- Thin ice: Ice that breaks up behind whatever crosses it, and leaves water.
- Dust: Holds once. Crumbles when what stood on it leaves.
- Goo: Holds and sticks. Getting out takes one extra push.
- Spikes: Deadly for you, bursts packages and balloons. Everything else rests on top.
- Lava: Deadly for you. Most things that fall in fill it up.
- Acid: Deadly for you. Eats what falls in and can't be filled, except with glass.
- Still water: You can't swim. Most crates float and become a bridge.
- Flowing water: Water with a current. What floats is carried one tile each step.
- Belt: Carries what is on it one tile each step.
- Hot coals: You can run across, but never wait. Burns what can burn.
- Glass floor: Light goes through. Stone and iron break it.
- Rubber: What flies into it bounces straight back.
- Magnetic floor: Iron and magnets stick to it for good.
- Plate: Wants something heavy on it. Switches everything of its color.
- Laser: Harmless light in a straight line. An eye that sees it switches its color.
- Hot sunbeam: Light that burns: deadly for you, melts and dries things.
- Hard light: A floor that is only there while it is switched on.
- Force field: A wall that is only there while it is switched off.
- Gravity panel: Holds everything while it is on, and nothing while it is off.
- Railing: A low fence on the line between two tiles.
- Gate: A railing that a switch opens.
- One-way flap: Lets things through one way only.
- Turner: Turns whatever comes to rest on it a quarter.
- Spring: Throws up what is pushed on to it.
- Fan: Blows things in front of it one tile each step.
- Teleporter: Two rings. In at one, out at the other.
- You: You: a push moves one thing one tile.
- Clone: Repeats what you do, three steps late. It is solid and can push.
- Ghost: Takes a step towards you whenever you do something. Weighs nothing.
- Wooden crate: The plain crate. One push, one tile.
- Package: What a delivery is about. Easy to lose.
- Stone: Too heavy to push without strong arms. In this lab you may borrow them.
- Iron block: Its sides are bare metal, so nothing cargo stays on top of it.
- Ice block: Slides on any firm ground until something stops it.
- Honey block: Sticks to every crate it touches, and they move as one from then on.
- Glass block: Light goes through it. Heavy things smash it.
- Rubber block: Bounces back from whatever it runs into.
- Sponge: Drinks a whole pool of water dry.
- Magnet: Pulls iron from three tiles away.
- Bomb: Goes off when something knocks into it, or when it gets hot.
- Barrel: Pushed from the side it rolls on and on. Pushed from the end it moves one tile.
- Balloon: No ground holds it. One push and it floats until something stops it.
- Mirror: Turns a beam of light. Rolls over when it goes round an edge.
- Pink glass: Splits a beam in two.
- Spiked crate: Spikes on top and on one side.
- Long block: Two tiles long. Hangs on as long as one half is on the ground.
- Corner block: Three tiles round a corner. Otherwise like the long block.
- Tied crate: Always falls the same way, whatever you do. It never goes round an edge.
- Infection: Follows your trail, one tile each step. An infected tile is deadly.
- Strong arms: Push two in a row, and things that are too heavy otherwise.
- Walking sticks: Walk over liquids, spikes, anything. But you can't push or go round edges.
- Ice cleats: Stop wherever you like on ice and moss.
- Long jump: Jump over two tiles from firm ground.
- Grapple hook: Reel light things to you, and yourself to heavy things and walls.
- Turntable: Turn what is in front of you a quarter.
- Step stool: Climb one step, on to crates too.
- Ladder: Climb up to three steps.

## Rules

How things move when nothing special is about.

- Round the edge: The wooden crate goes round the edge and stays on. Then you can walk out on to it.
- Nothing holds it: The metal doesn't hold the wooden crate. It goes straight on until something is in the way or other ground catches it.
- Riding along: The package rides along.
- Scraped off: The package rides along. The package has no room and is left behind.
- A stack round the edge: The package rides along.
- You ride too: You ride along. The belt carries the wooden crate one tile each step.
- Long block over the edge: With no tile of it on the ground any more, the long block swings round the edge in one piece.
- Tied crate over the edge: The tied crate always falls the same way. It never goes round an edge.
- Two in a row: The wooden crate can't be pushed any further.
- On a raft: You ride along on it. The current carries it one tile each step.
- The ground goes away: Nothing pulls at the wooden crate, so it floats where it was.
- Tied, and the ground goes away: The tied crate always falls the same way. The tied crate drifts off into space.

## On the grounds

What is on the left goes on to the ground at the top.


### You

- **You + Regular ground**: You walk over regular ground and nothing special happens.
- **You + Bare metal**: You walk on bare metal as if it were regular ground.
- **You + Wet moss**: You slip on the moss and can't stop until something is in the way or other ground catches you.
- **You + Ice**: You slide over the ice, round edges too, until something is in the way or other ground stops you.
- **You + Snow**: Snow stops whatever comes, but is pressed into ice as soon as you leave.
- **You + Thin ice**: You slide over the ice, round edges too, until something is in the way or other ground stops you. The thin ice breaks up behind you. Water is left.
- **You + Dust**: The dust crumbles away behind you.
- **You + Goo**: You are stuck in the goo. The first pull only gets you loose, the second one moves you.
- **You + Spikes**: The spikes get you.
- **You + Lava**: The lava gets you.
- **You + Acid**: The acid gets you.
- **You + Still water**: You can't swim.
- **You + Flowing water**: You can't swim.
- **You + Belt**: The belt carries you one tile each step.
- **You + Hot coals**: You can run across the coals, but waiting on them burns you. You waited on the coals.
- **You + Glass floor**: You walk over the glass floor and nothing special happens.
- **You + Rubber**: You bounce straight back.
- **You + Magnetic floor**: You walk over the magnetic floor and nothing special happens.

### Clone

- Clone + Regular ground: The clone does what you did three steps ago.
- **Clone + Bare metal**: Your clone walks on bare metal as if it were regular ground.
- Clone + Wet moss: Your clone slips on the moss and can't stop until something is in the way or other ground catches it.
- Clone + Ice: Your clone slides over the ice, round edges too, until something is in the way or other ground stops it.
- Clone + Snow: Snow stops whatever comes, but is pressed into ice as soon as your clone leaves.
- Clone + Thin ice: Your clone slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind your clone. Water is left.
- Clone + Dust: The dust crumbles away behind your clone.
- Clone + Goo: Your clone is stuck in the goo. The first pull only gets it loose, the second one moves it.
- **Clone + Spikes**: The spikes get your clone.
- **Clone + Lava**: The lava gets your clone.
- **Clone + Acid**: The acid gets your clone.
- **Clone + Still water**: Your clone can't swim.
- **Clone + Flowing water**: Your clone can't swim.
- Clone + Belt: The belt carries your clone one tile each step.
- **Clone + Hot coals**: Your clone can run across the coals, but waiting on them burns it.
- Clone + Glass floor: The clone does what you did three steps ago.
- Clone + Rubber: Your clone bounces straight back.
- Clone + Magnetic floor: The clone does what you did three steps ago.

### Ghost

- Ghost + Regular ground: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Bare metal: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Wet moss: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Ice: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Snow: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Thin ice: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Dust: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Goo: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Spikes: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Lava: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Acid: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Still water: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Flowing water: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Belt: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Hot coals: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Glass floor: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Magnetic floor: The ghost takes a step towards you every time you do something. It touches no ground.

### Wooden crate

- **Wooden crate + Regular ground**: The wooden crate moves over regular ground and nothing special happens.
- **Wooden crate + Bare metal**: The metal doesn't hold the wooden crate. It goes straight on until something is in the way or other ground catches it.
- **Wooden crate + Wet moss**: The moss holds the wooden crate like regular ground.
- **Wooden crate + Ice**: The wooden crate slides over the ice, round edges too, until something is in the way or other ground stops it.
- **Wooden crate + Snow**: Snow stops whatever comes, but is pressed into ice as soon as the wooden crate leaves.
- **Wooden crate + Thin ice**: The wooden crate slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the wooden crate. Water is left.
- **Wooden crate + Dust**: The dust crumbles away behind the wooden crate.
- **Wooden crate + Goo**: The wooden crate is stuck in the goo. The first pull only gets it loose, the second one moves it.
- **Wooden crate + Spikes**: The wooden crate rests on the spikes unharmed.
- **Wooden crate + Lava**: The wooden crate sinks into the lava and turns into regular ground.
- **Wooden crate + Acid**: The acid eats the wooden crate and stays as it was.
- **Wooden crate + Still water**: The wooden crate floats with its top level with the ground, so you can walk on it.
- **Wooden crate + Flowing water**: The wooden crate floats with its top level with the ground, so you can walk on it. The current carries it one tile each step.
- **Wooden crate + Belt**: The belt carries the wooden crate one tile each step.
- **Wooden crate + Hot coals**: The wooden crate burns up on the coals.
- **Wooden crate + Glass floor**: The wooden crate moves over the glass floor and nothing special happens.
- **Wooden crate + Rubber**: The wooden crate bounces straight back.
- **Wooden crate + Magnetic floor**: The wooden crate moves over the magnetic floor and nothing special happens.

### Package

- **Package + Regular ground**: The package moves over regular ground and nothing special happens.
- Package + Bare metal: The metal doesn't hold the package. It goes straight on until something is in the way or other ground catches it.
- Package + Wet moss: The moss holds the package like regular ground.
- Package + Ice: The package slides over the ice, round edges too, until something is in the way or other ground stops it.
- Package + Snow: Snow stops whatever comes, but is pressed into ice as soon as the package leaves.
- Package + Thin ice: The package slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the package. Water is left.
- Package + Dust: The dust crumbles away behind the package.
- Package + Goo: The package is stuck in the goo. The first pull only gets it loose, the second one moves it.
- **Package + Spikes**: The package bursts on the spikes.
- **Package + Lava**: The package burns up in the lava.
- **Package + Acid**: The acid eats the package and stays as it was.
- **Package + Still water**: The package floats with its top level with the ground, so you can walk on it.
- **Package + Flowing water**: The package floats with its top level with the ground, so you can walk on it. The current carries it one tile each step.
- Package + Belt: The belt carries the package one tile each step.
- **Package + Hot coals**: The package burns up on the coals.
- Package + Glass floor: The package moves over the glass floor and nothing special happens.
- Package + Rubber: The package bounces straight back.
- Package + Magnetic floor: The package moves over the magnetic floor and nothing special happens.

### Stone

- **Stone + Regular ground**: The stone moves over regular ground and nothing special happens.
- Stone + Bare metal: The metal doesn't hold the stone. It goes straight on until something is in the way or other ground catches it.
- Stone + Wet moss: The moss holds the stone like regular ground.
- Stone + Ice: The stone slides over the ice, round edges too, until something is in the way or other ground stops it.
- Stone + Snow: Snow stops whatever comes, but is pressed into ice as soon as the stone leaves.
- Stone + Thin ice: The stone slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the stone. Water is left.
- Stone + Dust: The dust crumbles away behind the stone.
- Stone + Goo: The stone is stuck in the goo. The first pull only gets it loose, the second one moves it.
- Stone + Spikes: The stone rests on the spikes unharmed.
- **Stone + Lava**: The stone sinks into the lava and turns into regular ground.
- **Stone + Acid**: The acid eats the stone and stays as it was.
- **Stone + Still water**: The stone sinks and fills the water up to the top.
- **Stone + Flowing water**: The stone sinks and fills the water up to the top.
- Stone + Belt: The belt carries the stone one tile each step.
- Stone + Hot coals: The stone stands on the coals unharmed.
- **Stone + Glass floor**: The stone is too heavy for glass and breaks it.
- Stone + Rubber: The stone bounces straight back.
- Stone + Magnetic floor: The stone moves over the magnetic floor and nothing special happens.

### Iron block

- **Iron block + Regular ground**: The iron block moves over regular ground and nothing special happens.
- Iron block + Bare metal: The metal doesn't hold the iron block. It goes straight on until something is in the way or other ground catches it.
- Iron block + Wet moss: The moss holds the iron block like regular ground.
- Iron block + Ice: The iron block slides over the ice, round edges too, until something is in the way or other ground stops it.
- Iron block + Snow: Snow stops whatever comes, but is pressed into ice as soon as the iron block leaves.
- Iron block + Thin ice: The iron block slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the iron block. Water is left.
- Iron block + Dust: The dust crumbles away behind the iron block.
- Iron block + Goo: The iron block is stuck in the goo. The first pull only gets it loose, the second one moves it.
- Iron block + Spikes: The iron block rests on the spikes unharmed.
- **Iron block + Lava**: The iron block melts into the lava and leaves a tile of bare metal.
- **Iron block + Acid**: The acid eats the iron block and stays as it was.
- **Iron block + Still water**: The iron block sinks and leaves a tile of bare metal.
- **Iron block + Flowing water**: The iron block sinks and leaves a tile of bare metal.
- Iron block + Belt: The belt carries the iron block one tile each step.
- Iron block + Hot coals: The iron block stands on the coals unharmed.
- **Iron block + Glass floor**: The iron block is too heavy for glass and breaks it.
- Iron block + Rubber: The iron block bounces straight back.
- **Iron block + Magnetic floor**: The iron block sticks to the magnet for good. Nothing pushes it off again. The iron block won't come off the magnet.

### Ice block

- **Ice block + Regular ground**: The ice block slides over any firm ground until something is in the way. The ice block drifts off into space.
- Ice block + Bare metal: The metal doesn't hold the ice block. It goes straight on until something is in the way or other ground catches it.
- Ice block + Wet moss: The ice block slides over any firm ground until something is in the way.
- Ice block + Ice: The ice block slides over the ice, round edges too, until something is in the way or other ground stops it.
- **Ice block + Snow**: Snow stops even the ice block. Snow stops whatever comes, but is pressed into ice as soon as the ice block leaves.
- Ice block + Thin ice: The ice block slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the ice block. Water is left.
- Ice block + Dust: The dust crumbles away behind the ice block.
- Ice block + Goo: The ice block is stuck in the goo. The first pull only gets it loose, the second one moves it.
- Ice block + Spikes: The ice block rests on the spikes unharmed.
- **Ice block + Lava**: The ice block cools the lava. Both turn into regular ground.
- **Ice block + Acid**: The acid eats the ice block and stays as it was.
- **Ice block + Still water**: The ice block freezes the water it falls into.
- **Ice block + Flowing water**: The ice block freezes the water it falls into.
- Ice block + Belt: The ice block slides over any firm ground until something is in the way.
- **Ice block + Hot coals**: The ice block melts and puts the coals out. Regular ground is left.
- Ice block + Glass floor: The ice block slides over any firm ground until something is in the way.
- Ice block + Rubber: The ice block bounces straight back.
- Ice block + Magnetic floor: The ice block slides over any firm ground until something is in the way.

### Honey block

- **Honey block + Regular ground**: The honey block moves over regular ground and nothing special happens.
- **Honey block + Bare metal**: The honey block sticks to the metal and doesn't slide.
- Honey block + Wet moss: The moss holds the honey block like regular ground.
- **Honey block + Ice**: The honey block is too sticky to slide on ice.
- Honey block + Snow: Snow stops whatever comes, but is pressed into ice as soon as the honey block leaves.
- **Honey block + Thin ice**: The honey block is too sticky to slide on ice. The thin ice breaks up behind the honey block. Water is left.
- Honey block + Dust: The dust crumbles away behind the honey block.
- Honey block + Goo: The honey block moves over goo and nothing special happens.
- Honey block + Spikes: The honey block rests on the spikes unharmed.
- **Honey block + Lava**: The honey block melts away in the lava.
- **Honey block + Acid**: The acid eats the honey block and stays as it was.
- **Honey block + Still water**: The honey block spreads out on the water as a tile of goo.
- **Honey block + Flowing water**: The honey block spreads out on the water as a tile of goo.
- Honey block + Belt: The belt carries the honey block one tile each step.
- **Honey block + Hot coals**: The honey block melts away on the coals.
- Honey block + Glass floor: The honey block moves over the glass floor and nothing special happens.
- Honey block + Rubber: The honey block never flies, so there is nothing to bounce.
- Honey block + Magnetic floor: The honey block moves over the magnetic floor and nothing special happens.

### Glass block

- **Glass block + Regular ground**: The glass block moves over regular ground and nothing special happens.
- Glass block + Bare metal: The metal doesn't hold the glass block. It goes straight on until something is in the way or other ground catches it.
- Glass block + Wet moss: The moss holds the glass block like regular ground.
- Glass block + Ice: The glass block slides over the ice, round edges too, until something is in the way or other ground stops it.
- Glass block + Snow: Snow stops whatever comes, but is pressed into ice as soon as the glass block leaves.
- Glass block + Thin ice: The glass block slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the glass block. Water is left.
- Glass block + Dust: The dust crumbles away behind the glass block.
- Glass block + Goo: The glass block is stuck in the goo. The first pull only gets it loose, the second one moves it.
- Glass block + Spikes: The glass block rests on the spikes unharmed.
- **Glass block + Lava**: The glass block sinks into the lava and turns into regular ground.
- **Glass block + Acid**: Acid does nothing to glass. The glass block sinks in and becomes a glass floor.
- **Glass block + Still water**: The glass block sinks and leaves a glass floor.
- **Glass block + Flowing water**: The glass block sinks and leaves a glass floor.
- Glass block + Belt: The belt carries the glass block one tile each step.
- Glass block + Hot coals: The glass block stands on the coals unharmed.
- Glass block + Glass floor: The glass block moves over the glass floor and nothing special happens.
- Glass block + Rubber: The glass block bounces straight back.
- Glass block + Magnetic floor: The glass block moves over the magnetic floor and nothing special happens.

### Rubber block

- **Rubber block + Regular ground**: The rubber block moves over regular ground and nothing special happens.
- Rubber block + Bare metal: The metal doesn't hold the rubber block. It goes straight on until something is in the way or other ground catches it.
- Rubber block + Wet moss: The moss holds the rubber block like regular ground.
- Rubber block + Ice: The rubber block slides over the ice, round edges too, until something is in the way or other ground stops it.
- Rubber block + Snow: Snow stops whatever comes, but is pressed into ice as soon as the rubber block leaves.
- Rubber block + Thin ice: The rubber block slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the rubber block. Water is left.
- Rubber block + Dust: The dust crumbles away behind the rubber block.
- Rubber block + Goo: The rubber block is stuck in the goo. The first pull only gets it loose, the second one moves it.
- Rubber block + Spikes: The rubber block rests on the spikes unharmed.
- **Rubber block + Lava**: The rubber block burns up in the lava.
- **Rubber block + Acid**: The acid eats the rubber block and stays as it was.
- **Rubber block + Still water**: The rubber block floats with its top level with the ground, so you can walk on it.
- **Rubber block + Flowing water**: The rubber block floats with its top level with the ground, so you can walk on it. The current carries it one tile each step.
- Rubber block + Belt: The belt carries the rubber block one tile each step.
- **Rubber block + Hot coals**: The rubber block burns up on the coals.
- Rubber block + Glass floor: The rubber block moves over the glass floor and nothing special happens.
- Rubber block + Rubber: The rubber block bounces straight back.
- Rubber block + Magnetic floor: The rubber block moves over the magnetic floor and nothing special happens.

### Sponge

- **Sponge + Regular ground**: The sponge moves over regular ground and nothing special happens.
- Sponge + Bare metal: The metal doesn't hold the sponge. It goes straight on until something is in the way or other ground catches it.
- Sponge + Wet moss: The moss holds the sponge like regular ground.
- Sponge + Ice: The sponge slides over the ice, round edges too, until something is in the way or other ground stops it.
- Sponge + Snow: Snow stops whatever comes, but is pressed into ice as soon as the sponge leaves.
- Sponge + Thin ice: The sponge slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the sponge. Water is left.
- Sponge + Dust: The dust crumbles away behind the sponge.
- Sponge + Goo: The sponge is stuck in the goo. The first pull only gets it loose, the second one moves it.
- Sponge + Spikes: The sponge rests on the spikes unharmed.
- **Sponge + Lava**: The sponge burns up in the lava.
- **Sponge + Acid**: The acid eats the sponge and stays as it was.
- **Sponge + Still water**: The sponge drinks the whole pool dry and drops into the empty bed.
- **Sponge + Flowing water**: The sponge drinks the whole pool dry and drops into the empty bed.
- Sponge + Belt: The belt carries the sponge one tile each step.
- **Sponge + Hot coals**: The sponge burns up on the coals.
- Sponge + Glass floor: The sponge moves over the glass floor and nothing special happens.
- Sponge + Rubber: The sponge bounces straight back.
- Sponge + Magnetic floor: The sponge moves over the magnetic floor and nothing special happens.

### Magnet

- **Magnet + Regular ground**: The magnet moves over regular ground and nothing special happens.
- **Magnet + Bare metal**: The magnet sticks to the metal and doesn't slide.
- Magnet + Wet moss: The moss holds the magnet like regular ground.
- Magnet + Ice: The magnet slides over the ice, round edges too, until something is in the way or other ground stops it.
- Magnet + Snow: Snow stops whatever comes, but is pressed into ice as soon as the magnet leaves.
- Magnet + Thin ice: The magnet slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the magnet. Water is left.
- Magnet + Dust: The dust crumbles away behind the magnet.
- Magnet + Goo: The magnet is stuck in the goo. The first pull only gets it loose, the second one moves it.
- Magnet + Spikes: The magnet rests on the spikes unharmed.
- **Magnet + Lava**: The magnet melts into the lava and leaves a tile of bare metal.
- **Magnet + Acid**: The acid eats the magnet and stays as it was.
- **Magnet + Still water**: The magnet sinks and leaves a tile of bare metal.
- **Magnet + Flowing water**: The magnet sinks and leaves a tile of bare metal.
- Magnet + Belt: The belt carries the magnet one tile each step.
- Magnet + Hot coals: The magnet stands on the coals unharmed.
- **Magnet + Glass floor**: The magnet is too heavy for glass and breaks it.
- Magnet + Rubber: The magnet never flies, so there is nothing to bounce.
- **Magnet + Magnetic floor**: The magnet sticks to the magnet for good. Nothing pushes it off again. The magnet won't come off the magnet.

### Bomb

- **Bomb + Regular ground**: The bomb moves over regular ground and nothing special happens.
- Bomb + Bare metal: The metal doesn't hold the bomb. It goes straight on until something is in the way or other ground catches it.
- Bomb + Wet moss: The moss holds the bomb like regular ground. You slip on the moss and can't stop until something is in the way or other ground catches you. A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. You are caught in the blast.
- Bomb + Ice: The bomb slides over the ice, round edges too, until something is in the way or other ground stops it. You slide over the ice, round edges too, until something is in the way or other ground stops you. A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. You are caught in the blast.
- Bomb + Snow: Snow stops whatever comes, but is pressed into ice as soon as the bomb leaves. You slide over the ice, round edges too, until something is in the way or other ground stops you. A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. You are caught in the blast.
- Bomb + Thin ice: The bomb slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the bomb. Water is left.
- Bomb + Dust: The dust crumbles away behind the bomb.
- Bomb + Goo: The bomb is stuck in the goo. The first pull only gets it loose, the second one moves it.
- Bomb + Spikes: The bomb rests on the spikes unharmed.
- **Bomb + Lava**: The lava sets the bomb off. The bomb blows away the six tiles around it, ground and crates alike.
- **Bomb + Acid**: The acid eats the bomb and stays as it was.
- **Bomb + Still water**: Wet, the bomb is harmless. It floats, and you can walk on it.
- **Bomb + Flowing water**: Wet, the bomb is harmless. It floats, and you can walk on it. The current carries it one tile each step.
- Bomb + Belt: The belt carries the bomb one tile each step.
- **Bomb + Hot coals**: The coals set the bomb off. The bomb blows away the six tiles around it, ground and crates alike.
- Bomb + Glass floor: The bomb moves over the glass floor and nothing special happens.
- Bomb + Rubber: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike.
- Bomb + Magnetic floor: The bomb moves over the magnetic floor and nothing special happens.

### Barrel

- **Barrel + Regular ground**: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile. The barrel drifts off into space.
- Barrel + Bare metal: The metal doesn't hold the barrel. It goes straight on until something is in the way or other ground catches it.
- **Barrel + Wet moss**: The moss stops the barrel from rolling.
- Barrel + Ice: The barrel slides over the ice, round edges too, until something is in the way or other ground stops it.
- **Barrel + Snow**: Snow stops even the barrel. Snow stops whatever comes, but is pressed into ice as soon as the barrel leaves.
- Barrel + Thin ice: The barrel slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the barrel. Water is left.
- Barrel + Dust: The dust crumbles away behind the barrel.
- Barrel + Goo: The barrel is stuck in the goo. The first pull only gets it loose, the second one moves it.
- Barrel + Spikes: The barrel rests on the spikes unharmed.
- **Barrel + Lava**: The barrel sinks into the lava and turns into regular ground.
- **Barrel + Acid**: The acid eats the barrel and stays as it was.
- **Barrel + Still water**: The barrel floats with its top level with the ground, so you can walk on it.
- **Barrel + Flowing water**: The barrel floats with its top level with the ground, so you can walk on it. The current carries it one tile each step.
- Barrel + Belt: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.
- **Barrel + Hot coals**: The barrel burns up on the coals.
- Barrel + Glass floor: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.
- Barrel + Rubber: The barrel bounces straight back.
- Barrel + Magnetic floor: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.

### Balloon

- **Balloon + Regular ground**: No ground holds the balloon. It floats on, over anything, until something is in the way. The balloon drifts off into space.
- Balloon + Bare metal: No ground holds the balloon. It floats on, over anything, until something is in the way.
- Balloon + Wet moss: No ground holds the balloon. It floats on, over anything, until something is in the way.
- Balloon + Ice: No ground holds the balloon. It floats on, over anything, until something is in the way.
- Balloon + Snow: Snow stops whatever comes, but is pressed into ice as soon as you leave.
- Balloon + Thin ice: The thin ice breaks up behind you. Water is left.
- Balloon + Dust: The dust crumbles away behind you.
- Balloon + Goo: No ground holds the balloon. It floats on, over anything, until something is in the way.
- Balloon + Spikes: No ground holds the balloon. It floats on, over anything, until something is in the way.
- Balloon + Lava: No ground holds the balloon. It floats on, over anything, until something is in the way.
- Balloon + Acid: No ground holds the balloon. It floats on, over anything, until something is in the way.
- Balloon + Still water: No ground holds the balloon. It floats on, over anything, until something is in the way.
- Balloon + Flowing water: No ground holds the balloon. It floats on, over anything, until something is in the way.
- Balloon + Belt: No ground holds the balloon. It floats on, over anything, until something is in the way.
- Balloon + Hot coals: No ground holds the balloon. It floats on, over anything, until something is in the way.
- Balloon + Glass floor: No ground holds the balloon. It floats on, over anything, until something is in the way.
- Balloon + Rubber: The balloon bounces straight back. The balloon stops against you.
- Balloon + Magnetic floor: No ground holds the balloon. It floats on, over anything, until something is in the way.

### Mirror

- **Mirror + Regular ground**: The mirror moves over regular ground and nothing special happens.
- Mirror + Bare metal: The metal doesn't hold the mirror. It goes straight on until something is in the way or other ground catches it.
- Mirror + Wet moss: The moss holds the mirror like regular ground.
- Mirror + Ice: The mirror slides over the ice, round edges too, until something is in the way or other ground stops it.
- Mirror + Snow: Snow stops whatever comes, but is pressed into ice as soon as the mirror leaves.
- Mirror + Thin ice: The mirror slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the mirror. Water is left.
- Mirror + Dust: The dust crumbles away behind the mirror.
- Mirror + Goo: The mirror is stuck in the goo. The first pull only gets it loose, the second one moves it.
- Mirror + Spikes: The mirror rests on the spikes unharmed.
- **Mirror + Lava**: The mirror sinks into the lava and turns into regular ground.
- **Mirror + Acid**: The acid eats the mirror and stays as it was.
- **Mirror + Still water**: The mirror sinks and leaves a glass floor.
- **Mirror + Flowing water**: The mirror sinks and leaves a glass floor.
- Mirror + Belt: The belt carries the mirror one tile each step.
- Mirror + Hot coals: The mirror stands on the coals unharmed.
- Mirror + Glass floor: The mirror moves over the glass floor and nothing special happens.
- Mirror + Rubber: The mirror bounces straight back.
- Mirror + Magnetic floor: The mirror moves over the magnetic floor and nothing special happens.

### Pink glass

- **Pink glass + Regular ground**: The pink glass moves over regular ground and nothing special happens.
- Pink glass + Bare metal: The metal doesn't hold the pink glass. It goes straight on until something is in the way or other ground catches it.
- Pink glass + Wet moss: The moss holds the pink glass like regular ground.
- Pink glass + Ice: The pink glass slides over the ice, round edges too, until something is in the way or other ground stops it.
- Pink glass + Snow: Snow stops whatever comes, but is pressed into ice as soon as the pink glass leaves.
- Pink glass + Thin ice: The pink glass slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the pink glass. Water is left.
- Pink glass + Dust: The dust crumbles away behind the pink glass.
- Pink glass + Goo: The pink glass is stuck in the goo. The first pull only gets it loose, the second one moves it.
- Pink glass + Spikes: The pink glass rests on the spikes unharmed.
- **Pink glass + Lava**: The pink glass sinks into the lava and turns into regular ground.
- **Pink glass + Acid**: The acid eats the pink glass and stays as it was.
- **Pink glass + Still water**: The pink glass sinks and leaves a glass floor.
- **Pink glass + Flowing water**: The pink glass sinks and leaves a glass floor.
- Pink glass + Belt: The belt carries the pink glass one tile each step.
- Pink glass + Hot coals: The pink glass stands on the coals unharmed.
- Pink glass + Glass floor: The pink glass moves over the glass floor and nothing special happens.
- Pink glass + Rubber: The pink glass bounces straight back.
- Pink glass + Magnetic floor: The pink glass moves over the magnetic floor and nothing special happens.

### Spiked crate

- **Spiked crate + Regular ground**: The spiked crate moves over regular ground and nothing special happens.
- Spiked crate + Bare metal: The metal doesn't hold the spiked crate. It goes straight on until something is in the way or other ground catches it.
- Spiked crate + Wet moss: The moss holds the spiked crate like regular ground.
- Spiked crate + Ice: The spiked crate slides over the ice, round edges too, until something is in the way or other ground stops it.
- Spiked crate + Snow: Snow stops whatever comes, but is pressed into ice as soon as the spiked crate leaves.
- Spiked crate + Thin ice: The spiked crate slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the spiked crate. Water is left.
- Spiked crate + Dust: The dust crumbles away behind the spiked crate.
- Spiked crate + Goo: The spiked crate is stuck in the goo. The first pull only gets it loose, the second one moves it.
- Spiked crate + Spikes: The spiked crate rests on the spikes unharmed.
- **Spiked crate + Lava**: The spiked crate sinks into the lava and turns into regular ground.
- **Spiked crate + Acid**: The acid eats the spiked crate and stays as it was.
- **Spiked crate + Still water**: The spiked crate floats with its top level with the ground, so you can walk on it.
- **Spiked crate + Flowing water**: The spiked crate floats with its top level with the ground, so you can walk on it. The current carries it one tile each step.
- Spiked crate + Belt: The belt carries the spiked crate one tile each step.
- **Spiked crate + Hot coals**: The spiked crate burns up on the coals.
- Spiked crate + Glass floor: The spiked crate moves over the glass floor and nothing special happens.
- Spiked crate + Rubber: The spiked crate bounces straight back.
- Spiked crate + Magnetic floor: The spiked crate moves over the magnetic floor and nothing special happens.

### Long block

- **Long block + Regular ground**: The long block moves over regular ground and nothing special happens.
- Long block + Bare metal: The metal doesn't hold the long block. It goes straight on until something is in the way or other ground catches it.
- Long block + Wet moss: The moss holds the long block like regular ground.
- Long block + Ice: The long block slides over the ice, round edges too, until something is in the way or other ground stops it.
- Long block + Snow: Snow stops whatever comes, but is pressed into ice as soon as the long block leaves.
- Long block + Thin ice: The long block slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the long block. Water is left.
- Long block + Dust: The dust crumbles away behind the long block.
- Long block + Goo: The long block is stuck in the goo. The first pull only gets it loose, the second one moves it.
- Long block + Spikes: The long block rests on the spikes unharmed.
- **Long block + Lava**: The long block sinks into the lava and turns into regular ground.
- **Long block + Acid**: The acid eats the long block and stays as it was.
- **Long block + Still water**: The long block floats with its top level with the ground, so you can walk on it.
- **Long block + Flowing water**: The long block floats with its top level with the ground, so you can walk on it. The current carries it one tile each step. You ride along on it.
- Long block + Belt: The belt carries the long block one tile each step. The belt carries you one tile each step.
- **Long block + Hot coals**: The long block burns up on the coals.
- Long block + Glass floor: The long block moves over the glass floor and nothing special happens.
- Long block + Rubber: The long block bounces straight back.
- Long block + Magnetic floor: The long block moves over the magnetic floor and nothing special happens.

### Corner block

- **Corner block + Regular ground**: The corner block moves over regular ground and nothing special happens.
- Corner block + Bare metal: The metal doesn't hold the corner block. It goes straight on until something is in the way or other ground catches it.
- Corner block + Wet moss: The moss holds the corner block like regular ground.
- Corner block + Ice: The corner block slides over the ice, round edges too, until something is in the way or other ground stops it.
- Corner block + Snow: Snow stops whatever comes, but is pressed into ice as soon as the corner block leaves.
- Corner block + Thin ice: The thin ice breaks up behind the corner block. Water is left. The corner block slides over the ice, round edges too, until something is in the way or other ground stops it.
- Corner block + Dust: The dust crumbles away behind the corner block.
- Corner block + Goo: The corner block is stuck in the goo. The first pull only gets it loose, the second one moves it.
- Corner block + Spikes: The corner block rests on the spikes unharmed.
- **Corner block + Lava**: The corner block sinks into the lava and turns into regular ground.
- **Corner block + Acid**: The acid eats the corner block and stays as it was.
- **Corner block + Still water**: The corner block floats with its top level with the ground, so you can walk on it.
- **Corner block + Flowing water**: The corner block floats with its top level with the ground, so you can walk on it. The current carries it one tile each step. You ride along on it.
- Corner block + Belt: The belt carries the corner block one tile each step. The belt carries you one tile each step.
- **Corner block + Hot coals**: The corner block burns up on the coals.
- Corner block + Glass floor: The corner block moves over the glass floor and nothing special happens.
- Corner block + Rubber: The corner block bounces straight back.
- Corner block + Magnetic floor: The corner block moves over the magnetic floor and nothing special happens.

### Tied crate

- **Tied crate + Regular ground**: The tied crate moves over regular ground and nothing special happens.
- Tied crate + Bare metal: The metal doesn't hold the tied crate. It goes straight on until something is in the way or other ground catches it.
- Tied crate + Wet moss: The moss holds the tied crate like regular ground.
- Tied crate + Ice: The tied crate slides over the ice, round edges too, until something is in the way or other ground stops it.
- Tied crate + Snow: Snow stops whatever comes, but is pressed into ice as soon as the tied crate leaves.
- Tied crate + Thin ice: The tied crate slides over the ice, round edges too, until something is in the way or other ground stops it. The thin ice breaks up behind the tied crate. Water is left.
- Tied crate + Dust: The dust crumbles away behind the tied crate.
- Tied crate + Goo: The tied crate is stuck in the goo. The first pull only gets it loose, the second one moves it.
- Tied crate + Spikes: The tied crate rests on the spikes unharmed.
- **Tied crate + Lava**: The tied crate sinks into the lava and turns into regular ground.
- **Tied crate + Acid**: The acid eats the tied crate and stays as it was.
- **Tied crate + Still water**: The tied crate floats with its top level with the ground, so you can walk on it.
- **Tied crate + Flowing water**: The tied crate floats with its top level with the ground, so you can walk on it. The current carries it one tile each step.
- Tied crate + Belt: The belt carries the tied crate one tile each step.
- **Tied crate + Hot coals**: The tied crate burns up on the coals.
- Tied crate + Glass floor: The tied crate moves over the glass floor and nothing special happens.
- Tied crate + Rubber: The tied crate bounces straight back.
- Tied crate + Magnetic floor: The tied crate moves over the magnetic floor and nothing special happens.

### Infection

- **Infection + Regular ground**: The infection follows your trail, one tile each step. An infected tile is deadly.
- **Infection + Bare metal**: The infection can't grow on bare metal.
- Infection + Wet moss: The infection follows your trail, one tile each step. An infected tile is deadly.
- **Infection + Ice**: The infection can't grow on ice.
- **Infection + Snow**: Snow stops whatever comes, but is pressed into ice as soon as you leave. The infection can't grow on ice.
- Infection + Thin ice: The thin ice breaks up behind you. Water is left.
- **Infection + Dust**: The dust crumbles away behind you. The ground is gone, so the infection can't get any further.
- Infection + Goo: You are stuck in the goo. The first pull only gets you loose, the second one moves you. The infection has you.
- Infection + Belt: The belt carries you one tile each step.
- **Infection + Glass floor**: The infection can't grow on the glass floor.
- **Infection + Rubber**: The infection can't grow on rubber.
- **Infection + Magnetic floor**: The infection can't grow on the magnetic floor.

## With machines

What is on the left meets the machine at the top.


### You

- **You + Plate**: You hold the plate down.
- **You + Laser**: You stop the beam.
- **You + Hot sunbeam**: The heat gets you.
- **You + Hard light**: While it is switched on, hard light carries you like regular ground.
- **You + Force field**: While the field is on, you can't get through.
- **You + Gravity panel**: The panel is on and holds you.
- **You + Railing**: The railing stops you.
- **You + Gate**: The gate is open while its plate is down, so you get through.
- **You + One-way flap**: You get through this way, but never back.
- **You + Turner**: You turn a quarter on the spot.
- **You + Spring**: The spring throws you straight up. You land on whatever is overhead.
- **You + Fan**: The wind blows you one tile each step.
- **You + Teleporter**: You come out of the other ring and keep the same direction.

### Clone

- Clone + Plate: Your clone holds the plate down.
- Clone + Laser: Your clone stops the beam.
- **Clone + Hot sunbeam**: The heat gets your clone.
- Clone + Force field: While the field is on, your clone can't get through.
- Clone + Railing: The railing stops your clone.
- Clone + Gate: The gate is open while its plate is down, so your clone gets through.
- Clone + One-way flap: Your clone gets through this way, but never back.
- Clone + Turner: Your clone turns a quarter on the spot.
- **Clone + Spring**: The spring throws your clone straight up. It lands on whatever is overhead.
- Clone + Fan: The wind blows your clone one tile each step.
- Clone + Teleporter: Your clone comes out of the other ring and keeps the same direction.

### Ghost

- **Ghost + Plate**: The ghost weighs nothing. The plate stays up.
- **Ghost + Laser**: Light goes straight through the ghost.
- **Ghost + Hot sunbeam**: The ghost dissolves in the sun.
- Ghost + Hard light: While it is switched on, hard light carries the ghost like regular ground.
- Ghost + Force field: While the field is on, the ghost can't get through.
- Ghost + Gravity panel: The ghost has caught you.
- Ghost + Railing: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Gate: The gate is open while its plate is down, so the ghost gets through.
- Ghost + One-way flap: The ghost gets through this way, but never back.
- Ghost + Turner: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Spring: The ghost takes a step towards you every time you do something. It touches no ground.
- Ghost + Fan: The ghost has caught you.
- Ghost + Teleporter: The ghost takes a step towards you every time you do something. It touches no ground.

### Wooden crate

- **Wooden crate + Plate**: The wooden crate holds the plate down.
- **Wooden crate + Laser**: The wooden crate stops the beam.
- **Wooden crate + Hot sunbeam**: The wooden crate is a shield: behind it there is shade.
- **Wooden crate + Hard light**: While it is switched on, hard light carries the wooden crate like regular ground.
- **Wooden crate + Force field**: While the field is on, the wooden crate can't get through.
- **Wooden crate + Gravity panel**: The panel is on and holds the wooden crate.
- **Wooden crate + Railing**: The railing stops the wooden crate. The wooden crate can't be pushed any further.
- **Wooden crate + Gate**: The gate is open while its plate is down, so the wooden crate gets through.
- **Wooden crate + One-way flap**: The wooden crate gets through this way, but never back.
- **Wooden crate + Turner**: The wooden crate turns a quarter on the spot.
- **Wooden crate + Spring**: The spring throws the wooden crate straight up. It lands on whatever is overhead.
- **Wooden crate + Fan**: The wind blows the wooden crate one tile each step.
- **Wooden crate + Teleporter**: The wooden crate comes out of the other ring and keeps the same direction.

### Package

- Package + Plate: The package holds the plate down.
- Package + Laser: The package stops the beam.
- **Package + Hot sunbeam**: The package catches fire.
- Package + Hard light: While it is switched on, hard light carries the package like regular ground.
- Package + Force field: While the field is on, the package can't get through.
- Package + Gravity panel: The panel is on and holds the package.
- Package + Railing: The railing stops the package. The package can't be pushed any further.
- Package + Gate: The gate is open while its plate is down, so the package gets through.
- Package + One-way flap: The package gets through this way, but never back.
- Package + Turner: The package turns a quarter on the spot.
- **Package + Spring**: The spring throws the package straight up. It lands on whatever is overhead.
- Package + Fan: The wind blows the package one tile each step.
- Package + Teleporter: The package comes out of the other ring and keeps the same direction.

### Stone

- Stone + Plate: The stone holds the plate down.
- Stone + Laser: The stone stops the beam.
- Stone + Hot sunbeam: The stone is a shield: behind it there is shade.
- Stone + Hard light: While it is switched on, hard light carries the stone like regular ground.
- Stone + Force field: While the field is on, the stone can't get through.
- Stone + Gravity panel: The stone holds the plate down. The panel is on and holds the stone.
- Stone + Railing: The railing stops the stone. The stone can't be pushed any further.
- Stone + Gate: The gate is open while its plate is down, so the stone gets through.
- Stone + One-way flap: The stone gets through this way, but never back.
- Stone + Turner: The stone turns a quarter on the spot.
- **Stone + Spring**: The stone is too heavy, the spring just stays down.
- **Stone + Fan**: The stone is too heavy for the wind and shelters what is behind it.
- Stone + Teleporter: The stone comes out of the other ring and keeps the same direction.

### Iron block

- Iron block + Plate: The iron block holds the plate down.
- Iron block + Laser: The iron block stops the beam.
- Iron block + Hot sunbeam: The iron block is a shield: behind it there is shade.
- Iron block + Hard light: While it is switched on, hard light carries the iron block like regular ground.
- Iron block + Force field: While the field is on, the iron block can't get through.
- Iron block + Gravity panel: The panel is on and holds the iron block.
- Iron block + Railing: The railing stops the iron block. The iron block can't be pushed any further.
- Iron block + Gate: The gate is open while its plate is down, so the iron block gets through.
- Iron block + One-way flap: The iron block gets through this way, but never back.
- Iron block + Turner: The iron block turns a quarter on the spot.
- **Iron block + Spring**: The iron block is too heavy, the spring just stays down.
- **Iron block + Fan**: The iron block is too heavy for the wind and shelters what is behind it.
- Iron block + Teleporter: The iron block comes out of the other ring and keeps the same direction.

### Ice block

- Ice block + Plate: The ice block holds the plate down.
- **Ice block + Laser**: Light goes straight through the ice block.
- **Ice block + Hot sunbeam**: The ice block melts away in the heat.
- Ice block + Hard light: While it is switched on, hard light carries the ice block like regular ground.
- Ice block + Force field: While the field is on, the ice block can't get through.
- **Ice block + Gravity panel**: The panel is on and holds the ice block.
- Ice block + Railing: The railing stops the ice block. The ice block can't be pushed any further.
- Ice block + Gate: The gate is open while its plate is down, so the ice block gets through.
- Ice block + One-way flap: The ice block gets through this way, but never back.
- Ice block + Turner: The ice block slides over any firm ground until something is in the way.
- **Ice block + Spring**: The spring throws the ice block straight up. It lands on whatever is overhead.
- Ice block + Fan: The wind blows the ice block one tile each step.
- Ice block + Teleporter: The ice block comes out of the other ring and keeps the same direction.

### Honey block

- Honey block + Plate: The honey block holds the plate down.
- **Honey block + Laser**: Light goes straight through the honey block.
- **Honey block + Hot sunbeam**: The honey block melts away in the heat.
- Honey block + Hard light: While it is switched on, hard light carries the honey block like regular ground.
- Honey block + Force field: While the field is on, the honey block can't get through.
- Honey block + Gravity panel: The panel is on and holds the honey block.
- Honey block + Railing: The railing stops the honey block. The honey block can't be pushed any further.
- Honey block + Gate: The gate is open while its plate is down, so the honey block gets through.
- Honey block + One-way flap: The honey block gets through this way, but never back.
- Honey block + Turner: The honey block turns a quarter on the spot.
- **Honey block + Spring**: The spring throws the honey block straight up. It lands on whatever is overhead.
- Honey block + Fan: The wind blows the honey block one tile each step.
- Honey block + Teleporter: The honey block comes out of the other ring and keeps the same direction.

### Glass block

- Glass block + Plate: The glass block holds the plate down.
- **Glass block + Laser**: Light goes straight through the glass block.
- **Glass block + Hot sunbeam**: Light goes straight through the glass block.
- Glass block + Hard light: While it is switched on, hard light carries the glass block like regular ground.
- Glass block + Force field: While the field is on, the glass block can't get through.
- Glass block + Gravity panel: The panel is on and holds the glass block.
- Glass block + Railing: The railing stops the glass block. The glass block can't be pushed any further.
- Glass block + Gate: The gate is open while its plate is down, so the glass block gets through.
- Glass block + One-way flap: The glass block gets through this way, but never back.
- Glass block + Turner: The glass block turns a quarter on the spot.
- **Glass block + Spring**: The spring throws the glass block straight up. It lands on whatever is overhead.
- Glass block + Fan: The wind blows the glass block one tile each step.
- Glass block + Teleporter: The glass block comes out of the other ring and keeps the same direction.

### Rubber block

- Rubber block + Plate: The rubber block holds the plate down.
- Rubber block + Laser: The rubber block stops the beam.
- Rubber block + Hot sunbeam: The rubber block is a shield: behind it there is shade.
- Rubber block + Hard light: While it is switched on, hard light carries the rubber block like regular ground.
- Rubber block + Force field: While the field is on, the rubber block can't get through.
- Rubber block + Gravity panel: The panel is on and holds the rubber block.
- Rubber block + Railing: The railing stops the rubber block. The rubber block can't be pushed any further.
- Rubber block + Gate: The gate is open while its plate is down, so the rubber block gets through.
- Rubber block + One-way flap: The rubber block gets through this way, but never back.
- Rubber block + Turner: The rubber block turns a quarter on the spot.
- **Rubber block + Spring**: The spring throws the rubber block straight up. It lands on whatever is overhead. The rubber block bounces straight back.
- Rubber block + Fan: The wind blows the rubber block one tile each step.
- Rubber block + Teleporter: The rubber block comes out of the other ring and keeps the same direction.

### Sponge

- Sponge + Plate: The sponge holds the plate down.
- Sponge + Laser: The sponge stops the beam.
- Sponge + Hot sunbeam: The sponge is a shield: behind it there is shade.
- Sponge + Hard light: While it is switched on, hard light carries the sponge like regular ground.
- Sponge + Force field: While the field is on, the sponge can't get through.
- Sponge + Gravity panel: The panel is on and holds the sponge.
- Sponge + Railing: The railing stops the sponge. The sponge can't be pushed any further.
- Sponge + Gate: The gate is open while its plate is down, so the sponge gets through.
- Sponge + One-way flap: The sponge gets through this way, but never back.
- Sponge + Turner: The sponge turns a quarter on the spot.
- **Sponge + Spring**: The spring throws the sponge straight up. It lands on whatever is overhead.
- Sponge + Fan: The wind blows the sponge one tile each step.
- Sponge + Teleporter: The sponge comes out of the other ring and keeps the same direction.

### Magnet

- Magnet + Plate: The magnet holds the plate down.
- Magnet + Laser: The magnet stops the beam.
- Magnet + Hot sunbeam: The magnet is a shield: behind it there is shade.
- Magnet + Hard light: While it is switched on, hard light carries the magnet like regular ground.
- Magnet + Force field: While the field is on, the magnet can't get through.
- Magnet + Gravity panel: The panel is on and holds the magnet.
- Magnet + Railing: The railing stops the magnet. The magnet can't be pushed any further.
- Magnet + Gate: The gate is open while its plate is down, so the magnet gets through.
- Magnet + One-way flap: The magnet gets through this way, but never back.
- Magnet + Turner: The magnet turns a quarter on the spot.
- **Magnet + Spring**: The magnet is too heavy, the spring just stays down.
- **Magnet + Fan**: The magnet is too heavy for the wind and shelters what is behind it.
- Magnet + Teleporter: The magnet comes out of the other ring and keeps the same direction.

### Bomb

- Bomb + Plate: The bomb holds the plate down.
- **Bomb + Laser**: The light sets the bomb off. The bomb blows away the six tiles around it, ground and crates alike. You are caught in the blast.
- **Bomb + Hot sunbeam**: The light sets the bomb off. The bomb blows away the six tiles around it, ground and crates alike. You are caught in the blast.
- Bomb + Hard light: While it is switched on, hard light carries the bomb like regular ground.
- Bomb + Force field: While the field is on, the bomb can't get through.
- Bomb + Gravity panel: The panel is on and holds the bomb.
- Bomb + Railing: The railing stops the bomb. The bomb can't be pushed any further.
- Bomb + Gate: The gate is open while its plate is down, so the bomb gets through.
- Bomb + One-way flap: The bomb gets through this way, but never back.
- Bomb + Turner: The bomb turns a quarter on the spot.
- **Bomb + Spring**: The spring throws the bomb straight up. It lands on whatever is overhead. A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike.
- Bomb + Fan: The wind blows the bomb one tile each step.
- Bomb + Teleporter: The bomb comes out of the other ring and keeps the same direction.

### Barrel

- Barrel + Plate: The barrel holds the plate down.
- Barrel + Laser: The barrel stops the beam.
- Barrel + Hot sunbeam: The barrel is a shield: behind it there is shade.
- Barrel + Hard light: While it is switched on, hard light carries the barrel like regular ground.
- Barrel + Force field: While the field is on, the barrel can't get through.
- **Barrel + Gravity panel**: The panel is on and holds the barrel.
- Barrel + Railing: The railing stops the barrel. The barrel can't be pushed any further.
- Barrel + Gate: The gate is open while its plate is down, so the barrel gets through.
- Barrel + One-way flap: The barrel gets through this way, but never back.
- Barrel + Turner: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.
- **Barrel + Spring**: The spring throws the barrel straight up. It lands on whatever is overhead.
- Barrel + Fan: The wind blows the barrel one tile each step.
- Barrel + Teleporter: The barrel comes out of the other ring and keeps the same direction.

### Balloon

- **Balloon + Plate**: The balloon weighs nothing. The plate stays up.
- **Balloon + Laser**: The light pops the balloon.
- **Balloon + Hot sunbeam**: The light pops the balloon.
- Balloon + Hard light: While it is switched on, hard light carries the balloon like regular ground.
- Balloon + Force field: While the field is on, the balloon can't get through.
- **Balloon + Gravity panel**: The panel is on and holds the balloon. The panel is strong enough to hold even the balloon.
- Balloon + Railing: No ground holds the balloon. It floats on, over anything, until something is in the way.
- Balloon + Gate: The gate is open while its plate is down, so the balloon gets through.
- Balloon + One-way flap: The balloon gets through this way, but never back.
- Balloon + Turner: No ground holds the balloon. It floats on, over anything, until something is in the way.
- **Balloon + Spring**: The spring throws the balloon straight up. It lands on whatever is overhead.
- Balloon + Fan: The wind blows the balloon one tile each step.
- Balloon + Teleporter: The balloon comes out of the other ring and keeps the same direction.

### Mirror

- Mirror + Plate: The mirror holds the plate down.
- **Mirror + Laser**: The mirror turns the beam.
- **Mirror + Hot sunbeam**: The mirror turns the beam.
- Mirror + Hard light: While it is switched on, hard light carries the mirror like regular ground.
- Mirror + Force field: While the field is on, the mirror can't get through.
- Mirror + Gravity panel: The panel is on and holds the mirror.
- Mirror + Railing: The railing stops the mirror. The mirror can't be pushed any further.
- Mirror + Gate: The gate is open while its plate is down, so the mirror gets through.
- Mirror + One-way flap: The mirror gets through this way, but never back.
- **Mirror + Turner**: The mirror turns a quarter on the spot.
- **Mirror + Spring**: The spring throws the mirror straight up. It lands on whatever is overhead.
- Mirror + Fan: The wind blows the mirror one tile each step.
- Mirror + Teleporter: The mirror comes out of the other ring and keeps the same direction.

### Pink glass

- Pink glass + Plate: The pink glass holds the plate down.
- **Pink glass + Laser**: The pink glass splits the beam: half goes on, half turns off.
- **Pink glass + Hot sunbeam**: The pink glass splits the beam: half goes on, half turns off.
- Pink glass + Hard light: While it is switched on, hard light carries the pink glass like regular ground.
- Pink glass + Force field: While the field is on, the pink glass can't get through.
- Pink glass + Gravity panel: The panel is on and holds the pink glass.
- Pink glass + Railing: The railing stops the pink glass. The pink glass can't be pushed any further.
- Pink glass + Gate: The gate is open while its plate is down, so the pink glass gets through.
- Pink glass + One-way flap: The pink glass gets through this way, but never back.
- **Pink glass + Turner**: The pink glass turns a quarter on the spot.
- **Pink glass + Spring**: The spring throws the pink glass straight up. It lands on whatever is overhead.
- Pink glass + Fan: The wind blows the pink glass one tile each step.
- Pink glass + Teleporter: The pink glass comes out of the other ring and keeps the same direction.

### Spiked crate

- Spiked crate + Plate: The spiked crate holds the plate down.
- Spiked crate + Laser: The spiked crate stops the beam.
- Spiked crate + Hot sunbeam: The spiked crate is a shield: behind it there is shade.
- Spiked crate + Hard light: While it is switched on, hard light carries the spiked crate like regular ground.
- Spiked crate + Force field: While the field is on, the spiked crate can't get through.
- Spiked crate + Gravity panel: The panel is on and holds the spiked crate.
- Spiked crate + Railing: The railing stops the spiked crate. The spiked crate can't be pushed any further.
- Spiked crate + Gate: The gate is open while its plate is down, so the spiked crate gets through.
- Spiked crate + One-way flap: The spiked crate gets through this way, but never back.
- **Spiked crate + Turner**: The spiked crate turns a quarter on the spot.
- **Spiked crate + Spring**: The spring throws the spiked crate straight up. It lands on whatever is overhead.
- Spiked crate + Fan: The wind blows the spiked crate one tile each step.
- Spiked crate + Teleporter: The spiked crate comes out of the other ring and keeps the same direction.

### Long block

- Long block + Plate: The long block holds the plate down.
- Long block + Laser: The long block stops the beam.
- Long block + Hot sunbeam: The long block is a shield: behind it there is shade.
- Long block + Hard light: While it is switched on, hard light carries the long block like regular ground.
- Long block + Force field: While the field is on, the long block can't get through.
- Long block + Gravity panel: The panel is on and holds the long block.
- Long block + Railing: The railing stops the long block. The long block can't be pushed any further.
- Long block + Gate: The gate is open while its plate is down, so the long block gets through.
- Long block + One-way flap: The long block gets through this way, but never back.
- **Long block + Turner**: The long block turns a quarter on the spot.
- **Long block + Spring**: The long block is held down by its other end, so the spring can't throw it.
- Long block + Fan: The wind blows the long block one tile each step.
- **Long block + Teleporter**: The long block doesn't fit through the ring.

### Corner block

- Corner block + Plate: The corner block holds the plate down.
- Corner block + Laser: The corner block stops the beam.
- Corner block + Hot sunbeam: The corner block is a shield: behind it there is shade.
- Corner block + Hard light: While it is switched on, hard light carries the corner block like regular ground.
- Corner block + Force field: While the field is on, the corner block can't get through.
- Corner block + Gravity panel: The panel is on and holds the corner block.
- Corner block + Railing: The railing stops the corner block. The corner block can't be pushed any further.
- Corner block + Gate: The gate is open while its plate is down, so the corner block gets through.
- Corner block + One-way flap: The corner block gets through this way, but never back.
- **Corner block + Turner**: The corner block turns a quarter on the spot.
- **Corner block + Spring**: The corner block is held down by its other end, so the spring can't throw it.
- Corner block + Fan: The wind blows the corner block one tile each step.
- **Corner block + Teleporter**: The corner block doesn't fit through the ring.

### Tied crate

- Tied crate + Plate: The tied crate holds the plate down.
- Tied crate + Laser: The tied crate stops the beam.
- Tied crate + Hot sunbeam: The tied crate is a shield: behind it there is shade.
- Tied crate + Hard light: While it is switched on, hard light carries the tied crate like regular ground.
- Tied crate + Force field: While the field is on, the tied crate can't get through.
- Tied crate + Gravity panel: The panel is on and holds the tied crate.
- Tied crate + Railing: The railing stops the tied crate. The tied crate can't be pushed any further.
- Tied crate + Gate: The gate is open while its plate is down, so the tied crate gets through.
- Tied crate + One-way flap: The tied crate gets through this way, but never back.
- Tied crate + Turner: The tied crate turns a quarter on the spot.
- **Tied crate + Spring**: The spring throws the tied crate straight up. It lands on whatever is overhead. The tied crate always falls the same way.
- Tied crate + Fan: The wind blows the tied crate one tile each step.
- Tied crate + Teleporter: The tied crate comes out of the other ring and keeps the same direction.

## Into each other

What is on the left is pushed across bare metal and runs into what is at the top.


### Wooden crate

- **Wooden crate into Wooden crate**: The wooden crate stops against the wooden crate.

### Package

- Package into Wooden crate: The package stops against the wooden crate.
- Package into Package: The package stops against the package.

### Stone

- Stone into Wooden crate: The stone stops against the wooden crate.
- Stone into Package: The stone stops against the package.
- Stone into Stone: The stone stops against the stone.

### Iron block

- Iron block into Wooden crate: The iron block stops against the wooden crate.
- Iron block into Package: The iron block stops against the package.
- Iron block into Stone: The iron block stops against the stone.
- Iron block into Iron block: The iron block stops against the iron block.

### Ice block

- Ice block into Wooden crate: The ice block stops against the wooden crate.
- Ice block into Package: The ice block stops against the package.
- Ice block into Stone: The ice block stops against the stone.
- Ice block into Iron block: The ice block stops against the iron block.
- Ice block into Ice block: The ice block stops against the ice block.

### Honey block

- **Honey block into Wooden crate**: The wooden crate sticks to the honey. From now on they move as one piece.
- Honey block into Package: The package sticks to the honey. From now on they move as one piece.
- Honey block into Stone: The stone sticks to the honey. From now on they move as one piece.
- **Honey block into Iron block**: The iron block sticks to the honey. From now on they move as one piece.
- **Honey block into Ice block**: The ice block sticks to the honey. From now on they move as one piece.
- Honey block into Honey block: The honey block sticks to the honey. From now on they move as one piece.

### Glass block

- Glass block into Wooden crate: The glass block stops against the wooden crate.
- Glass block into Package: The glass block stops against the package.
- **Glass block into Stone**: The glass block shatters against the stone.
- **Glass block into Iron block**: The glass block shatters against the iron block.
- Glass block into Ice block: The glass block stops against the ice block.
- Glass block into Honey block: The glass block stops against the honey block. The glass block sticks to the honey. From now on they move as one piece.
- Glass block into Glass block: The glass block stops against the glass block.

### Rubber block

- **Rubber block into Wooden crate**: The rubber block bounces straight back.
- Rubber block into Package: The rubber block bounces straight back.
- Rubber block into Stone: The rubber block bounces straight back.
- Rubber block into Iron block: The rubber block bounces straight back.
- Rubber block into Ice block: The rubber block bounces straight back.
- **Rubber block into Honey block**: The rubber block sticks to the honey. From now on they move as one piece.
- Rubber block into Glass block: The rubber block bounces straight back.
- **Rubber block into Rubber block**: The rubber block bounces straight back.

### Sponge

- Sponge into Wooden crate: The sponge stops against the wooden crate.
- Sponge into Package: The sponge stops against the package.
- Sponge into Stone: The sponge stops against the stone.
- Sponge into Iron block: The sponge stops against the iron block.
- Sponge into Ice block: The sponge stops against the ice block.
- Sponge into Honey block: The sponge stops against the honey block. The sponge sticks to the honey. From now on they move as one piece.
- Sponge into Glass block: The sponge stops against the glass block.
- Sponge into Rubber block: The sponge bounces straight back.
- Sponge into Sponge: The sponge stops against the sponge.

### Magnet

- Magnet into Wooden crate: Nothing special: they stop next to each other.
- Magnet into Package: Nothing special: they stop next to each other.
- Magnet into Stone: Nothing special: they stop next to each other.
- **Magnet into Iron block**: The iron block snaps on to the magnet. The magnet pulls iron towards it from up to three tiles away. The magnet can't be pushed any further.
- Magnet into Ice block: Nothing special: they stop next to each other.
- Magnet into Honey block: The magnet sticks to the honey. From now on they move as one piece.
- Magnet into Glass block: Nothing special: they stop next to each other.
- Magnet into Rubber block: Nothing special: they stop next to each other.
- Magnet into Sponge: Nothing special: they stop next to each other.
- Magnet into Magnet: Nothing special: they stop next to each other.

### Bomb

- **Bomb into Wooden crate**: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The wooden crate is caught in the blast.
- Bomb into Package: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The package is caught in the blast.
- **Bomb into Stone**: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The stone survives the blast.
- **Bomb into Iron block**: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The iron block survives the blast.
- Bomb into Ice block: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The ice block is caught in the blast.
- Bomb into Honey block: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The honey block is caught in the blast.
- Bomb into Glass block: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The glass block is caught in the blast.
- Bomb into Rubber block: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The rubber block is caught in the blast.
- Bomb into Sponge: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The sponge is caught in the blast.
- **Bomb into Magnet**: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The magnet survives the blast.
- **Bomb into Bomb**: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike.

### Barrel

- Barrel into Wooden crate: The barrel stops against the wooden crate.
- Barrel into Package: The barrel stops against the package.
- Barrel into Stone: The barrel stops against the stone.
- Barrel into Iron block: The barrel stops against the iron block.
- Barrel into Ice block: The barrel stops against the ice block.
- Barrel into Honey block: The barrel stops against the honey block. The barrel sticks to the honey. From now on they move as one piece.
- Barrel into Glass block: The barrel stops against the glass block.
- Barrel into Rubber block: The barrel bounces straight back.
- Barrel into Sponge: The barrel stops against the sponge.
- Barrel into Magnet: The barrel stops against the magnet.
- Barrel into Bomb: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The barrel is caught in the blast.
- Barrel into Barrel: The barrel stops against the barrel.

### Balloon

- Balloon into Wooden crate: The balloon stops against the wooden crate.
- Balloon into Package: The balloon stops against the package.
- Balloon into Stone: The balloon stops against the stone.
- Balloon into Iron block: The balloon stops against the iron block.
- Balloon into Ice block: The balloon stops against the ice block.
- **Balloon into Honey block**: The balloon stops against the honey block. The balloon sticks to the honey. From now on they move as one piece.
- Balloon into Glass block: The balloon stops against the glass block.
- Balloon into Rubber block: The balloon bounces straight back. The balloon stops against you.
- Balloon into Sponge: The balloon stops against the sponge.
- Balloon into Magnet: The balloon stops against the magnet.
- Balloon into Bomb: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The balloon is caught in the blast.
- Balloon into Barrel: The balloon stops against the barrel.
- Balloon into Balloon: The balloon stops against the balloon.

### Mirror

- Mirror into Wooden crate: The mirror stops against the wooden crate.
- Mirror into Package: The mirror stops against the package.
- Mirror into Stone: The mirror stops against the stone.
- Mirror into Iron block: The mirror stops against the iron block.
- Mirror into Ice block: The mirror stops against the ice block.
- Mirror into Honey block: The mirror stops against the honey block. The mirror sticks to the honey. From now on they move as one piece.
- Mirror into Glass block: The mirror stops against the glass block.
- Mirror into Rubber block: The mirror bounces straight back.
- Mirror into Sponge: The mirror stops against the sponge.
- Mirror into Magnet: The mirror stops against the magnet.
- Mirror into Bomb: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The mirror is caught in the blast.
- Mirror into Barrel: The mirror stops against the barrel.
- Mirror into Balloon: The mirror stops against the balloon.
- Mirror into Mirror: The mirror stops against the mirror.

### Pink glass

- Pink glass into Wooden crate: The pink glass stops against the wooden crate.
- Pink glass into Package: The pink glass stops against the package.
- Pink glass into Stone: The pink glass stops against the stone.
- Pink glass into Iron block: The pink glass stops against the iron block.
- Pink glass into Ice block: The pink glass stops against the ice block.
- Pink glass into Honey block: The pink glass stops against the honey block. The pink glass sticks to the honey. From now on they move as one piece.
- Pink glass into Glass block: The pink glass stops against the glass block.
- Pink glass into Rubber block: The pink glass bounces straight back.
- Pink glass into Sponge: The pink glass stops against the sponge.
- Pink glass into Magnet: The pink glass stops against the magnet.
- Pink glass into Bomb: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The pink glass is caught in the blast.
- Pink glass into Barrel: The pink glass stops against the barrel.
- Pink glass into Balloon: The pink glass stops against the balloon.
- Pink glass into Mirror: The pink glass stops against the mirror.
- Pink glass into Pink glass: The pink glass stops against the pink glass.

### Spiked crate

- Spiked crate into Wooden crate: The spiked crate stops against the wooden crate.
- **Spiked crate into Package**: The package is run through by the spikes.
- Spiked crate into Stone: The spiked crate stops against the stone.
- Spiked crate into Iron block: The spiked crate stops against the iron block.
- Spiked crate into Ice block: The spiked crate stops against the ice block.
- Spiked crate into Honey block: The spiked crate stops against the honey block. The spiked crate sticks to the honey. From now on they move as one piece.
- Spiked crate into Glass block: The spiked crate stops against the glass block.
- Spiked crate into Rubber block: The spiked crate bounces straight back.
- Spiked crate into Sponge: The spiked crate stops against the sponge.
- Spiked crate into Magnet: The spiked crate stops against the magnet.
- Spiked crate into Bomb: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The spiked crate is caught in the blast.
- Spiked crate into Barrel: The spiked crate stops against the barrel.
- **Spiked crate into Balloon**: The balloon is run through by the spikes.
- Spiked crate into Mirror: The spiked crate stops against the mirror.
- Spiked crate into Pink glass: The spiked crate stops against the pink glass.
- Spiked crate into Spiked crate: The spiked crate stops against the spiked crate.

### Long block

- Long block into Wooden crate: The long block stops against the wooden crate. The long block can't be pushed any further.
- Long block into Package: The long block stops against the package. The long block can't be pushed any further.
- Long block into Stone: The long block stops against the stone. The long block can't be pushed any further.
- Long block into Iron block: The long block stops against the iron block. The long block can't be pushed any further.
- Long block into Ice block: The long block stops against the ice block. The long block can't be pushed any further.
- **Long block into Honey block**: The long block stops against the honey block. The long block sticks to the honey. From now on they move as one piece.
- Long block into Glass block: The long block stops against the glass block. The long block can't be pushed any further.
- Long block into Rubber block: The long block bounces straight back.
- Long block into Sponge: The long block stops against the sponge. The long block can't be pushed any further.
- Long block into Magnet: The long block stops against the magnet. The long block can't be pushed any further.
- Long block into Bomb: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The long block is caught in the blast.
- Long block into Barrel: The long block stops against the barrel. The long block can't be pushed any further.
- Long block into Balloon: The long block stops against the balloon. The long block can't be pushed any further.
- Long block into Mirror: The long block stops against the mirror. The long block can't be pushed any further.
- Long block into Pink glass: The long block stops against the pink glass. The long block can't be pushed any further.
- Long block into Spiked crate: The long block stops against the spiked crate. The long block can't be pushed any further.
- Long block into Long block: The long block stops against the long block. The long block can't be pushed any further.

### Corner block

- Corner block into Wooden crate: The corner block stops against the wooden crate. The corner block can't be pushed any further.
- Corner block into Package: The corner block stops against the package. The corner block can't be pushed any further.
- Corner block into Stone: The corner block stops against the stone. The corner block can't be pushed any further.
- Corner block into Iron block: The corner block stops against the iron block. The corner block can't be pushed any further.
- Corner block into Ice block: The corner block stops against the ice block. The corner block can't be pushed any further.
- Corner block into Honey block: The corner block stops against the honey block. The corner block sticks to the honey. From now on they move as one piece.
- Corner block into Glass block: The corner block stops against the glass block. The corner block can't be pushed any further.
- Corner block into Rubber block: The corner block bounces straight back.
- Corner block into Sponge: The corner block stops against the sponge. The corner block can't be pushed any further.
- Corner block into Magnet: The corner block stops against the magnet. The corner block can't be pushed any further.
- Corner block into Bomb: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The corner block is caught in the blast.
- Corner block into Barrel: The corner block stops against the barrel. The corner block can't be pushed any further.
- Corner block into Balloon: The corner block stops against the balloon. The corner block can't be pushed any further.
- Corner block into Mirror: The corner block stops against the mirror. The corner block can't be pushed any further.
- Corner block into Pink glass: The corner block stops against the pink glass. The corner block can't be pushed any further.
- Corner block into Spiked crate: The corner block stops against the spiked crate. The corner block can't be pushed any further.
- Corner block into Long block: The corner block stops against the long block. The corner block can't be pushed any further.
- Corner block into Corner block: The corner block stops against the corner block. The corner block can't be pushed any further.

### Tied crate

- Tied crate into Wooden crate: The tied crate stops against the wooden crate.
- Tied crate into Package: The tied crate stops against the package.
- Tied crate into Stone: The tied crate stops against the stone.
- Tied crate into Iron block: The tied crate stops against the iron block.
- Tied crate into Ice block: The tied crate stops against the ice block.
- **Tied crate into Honey block**: The tied crate stops against the honey block. The tied crate sticks to the honey. From now on they move as one piece.
- Tied crate into Glass block: The tied crate stops against the glass block.
- Tied crate into Rubber block: The tied crate bounces straight back.
- Tied crate into Sponge: The tied crate stops against the sponge.
- Tied crate into Magnet: The tied crate stops against the magnet.
- Tied crate into Bomb: A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The tied crate is caught in the blast.
- Tied crate into Barrel: The tied crate stops against the barrel.
- Tied crate into Balloon: The tied crate stops against the balloon.
- Tied crate into Mirror: The tied crate stops against the mirror.
- Tied crate into Pink glass: The tied crate stops against the pink glass.
- Tied crate into Spiked crate: The tied crate stops against the spiked crate.
- Tied crate into Long block: The tied crate stops against the long block.
- Tied crate into Corner block: The tied crate stops against the corner block.
- Tied crate into Tied crate: The tied crate stops against the tied crate.

## On each other

What is on the left ends up standing on what is at the top.


### You

- **You on top of Wooden crate**: Nothing special: you stand on top as if it were regular ground.
- **You on top of Package**: Nothing special: you stand on top as if it were regular ground.
- **You on top of Stone**: Nothing special: you stand on top as if it were regular ground.
- **You on top of Iron block**: You walk on bare metal as if it were regular ground.
- **You on top of Ice block**: You slide over the ice, round edges too, until something is in the way or other ground stops you.
- **You on top of Honey block**: You are stuck in the goo. The first pull only gets you loose, the second one moves you.
- **You on top of Glass block**: Nothing special: you stand on top as if it were regular ground.
- **You on top of Rubber block**: Nothing special: you stand on top as if it were regular ground.
- **You on top of Sponge**: Nothing special: you stand on top as if it were regular ground.
- **You on top of Magnet**: Nothing special: you stand on top as if it were regular ground.
- **You on top of Bomb**: Nothing special: you stand on top as if it were regular ground.
- **You on top of Barrel**: You slip off the round barrel. You drift off into space.
- **You on top of Balloon**: Nothing can stand on the balloon. It is only in the way.
- **You on top of Mirror**: Nothing special: you stand on top as if it were regular ground.
- **You on top of Pink glass**: Nothing special: you stand on top as if it were regular ground.
- **You on top of Spiked crate**: The spikes get you.
- **You on top of Long block**: Nothing special: you stand on top as if it were regular ground.
- **You on top of Corner block**: Nothing special: you stand on top as if it were regular ground.
- **You on top of Tied crate**: Nothing special: you stand on top as if it were regular ground.

### Wooden crate

- **Wooden crate on top of Wooden crate**: Nothing special: the wooden crate rests on top as if it were regular ground.
- **Wooden crate on top of Package**: Nothing special: the wooden crate rests on top as if it were regular ground.
- **Wooden crate on top of Stone**: Nothing special: the wooden crate rests on top as if it were regular ground.
- **Wooden crate on top of Iron block**: The metal doesn't hold the wooden crate. It goes straight on until something is in the way or other ground catches it. The wooden crate drifts off into space.
- **Wooden crate on top of Ice block**: The wooden crate slides over the ice, round edges too, until something is in the way or other ground stops it.
- **Wooden crate on top of Honey block**: The wooden crate is stuck in the goo. The first pull only gets it loose, the second one moves it. The wooden crate sticks to the honey. From now on they move as one piece.
- **Wooden crate on top of Glass block**: Nothing special: the wooden crate rests on top as if it were regular ground.
- **Wooden crate on top of Rubber block**: Nothing special: the wooden crate rests on top as if it were regular ground.
- **Wooden crate on top of Sponge**: Nothing special: the wooden crate rests on top as if it were regular ground.
- **Wooden crate on top of Magnet**: Nothing special: the wooden crate rests on top as if it were regular ground.
- **Wooden crate on top of Bomb**: Nothing special: the wooden crate rests on top as if it were regular ground.
- **Wooden crate on top of Barrel**: The wooden crate slips off the round barrel. The wooden crate drifts off into space.
- **Wooden crate on top of Balloon**: Nothing can stand on the balloon. It is only in the way.
- **Wooden crate on top of Mirror**: Nothing special: the wooden crate rests on top as if it were regular ground.
- **Wooden crate on top of Pink glass**: Nothing special: the wooden crate rests on top as if it were regular ground.
- **Wooden crate on top of Spiked crate**: The wooden crate rests on the spikes unharmed.
- **Wooden crate on top of Long block**: Nothing special: the wooden crate rests on top as if it were regular ground.
- **Wooden crate on top of Corner block**: Nothing special: the wooden crate rests on top as if it were regular ground.
- **Wooden crate on top of Tied crate**: Nothing special: the wooden crate rests on top as if it were regular ground.

### Package

- Package on top of Wooden crate: Nothing special: the package rests on top as if it were regular ground.
- Package on top of Package: Nothing special: the package rests on top as if it were regular ground.
- Package on top of Stone: Nothing special: the package rests on top as if it were regular ground.
- **Package on top of Iron block**: The metal doesn't hold the package. It goes straight on until something is in the way or other ground catches it. The package drifts off into space.
- Package on top of Ice block: The package slides over the ice, round edges too, until something is in the way or other ground stops it.
- Package on top of Honey block: The package is stuck in the goo. The first pull only gets it loose, the second one moves it. The package sticks to the honey. From now on they move as one piece.
- Package on top of Glass block: Nothing special: the package rests on top as if it were regular ground.
- Package on top of Rubber block: Nothing special: the package rests on top as if it were regular ground.
- Package on top of Sponge: Nothing special: the package rests on top as if it were regular ground.
- Package on top of Magnet: Nothing special: the package rests on top as if it were regular ground.
- Package on top of Bomb: Nothing special: the package rests on top as if it were regular ground.
- **Package on top of Barrel**: The package slips off the round barrel. The package drifts off into space.
- Package on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Package on top of Mirror: Nothing special: the package rests on top as if it were regular ground.
- Package on top of Pink glass: Nothing special: the package rests on top as if it were regular ground.
- **Package on top of Spiked crate**: The package bursts on the spikes.
- Package on top of Long block: Nothing special: the package rests on top as if it were regular ground.
- Package on top of Corner block: Nothing special: the package rests on top as if it were regular ground.
- Package on top of Tied crate: Nothing special: the package rests on top as if it were regular ground.

### Stone

- Stone on top of Wooden crate: Nothing special: the stone rests on top as if it were regular ground.
- Stone on top of Package: Nothing special: the stone rests on top as if it were regular ground.
- Stone on top of Stone: Nothing special: the stone rests on top as if it were regular ground.
- **Stone on top of Iron block**: The metal doesn't hold the stone. It goes straight on until something is in the way or other ground catches it. The stone drifts off into space.
- Stone on top of Ice block: The stone slides over the ice, round edges too, until something is in the way or other ground stops it.
- Stone on top of Honey block: The stone is stuck in the goo. The first pull only gets it loose, the second one moves it. The stone sticks to the honey. From now on they move as one piece.
- **Stone on top of Glass block**: The stone is too heavy for glass and breaks it. The stone drifts off into space.
- Stone on top of Rubber block: Nothing special: the stone rests on top as if it were regular ground.
- Stone on top of Sponge: Nothing special: the stone rests on top as if it were regular ground.
- Stone on top of Magnet: Nothing special: the stone rests on top as if it were regular ground.
- Stone on top of Bomb: Nothing special: the stone rests on top as if it were regular ground.
- **Stone on top of Barrel**: The stone slips off the round barrel. The stone drifts off into space.
- Stone on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Stone on top of Mirror: Nothing special: the stone rests on top as if it were regular ground.
- Stone on top of Pink glass: Nothing special: the stone rests on top as if it were regular ground.
- Stone on top of Spiked crate: The stone rests on the spikes unharmed.
- Stone on top of Long block: Nothing special: the stone rests on top as if it were regular ground.
- Stone on top of Corner block: Nothing special: the stone rests on top as if it were regular ground.
- Stone on top of Tied crate: Nothing special: the stone rests on top as if it were regular ground.

### Iron block

- Iron block on top of Wooden crate: Nothing special: the iron block rests on top as if it were regular ground.
- Iron block on top of Package: Nothing special: the iron block rests on top as if it were regular ground.
- Iron block on top of Stone: Nothing special: the iron block rests on top as if it were regular ground.
- **Iron block on top of Iron block**: The metal doesn't hold the iron block. It goes straight on until something is in the way or other ground catches it. The iron block drifts off into space.
- Iron block on top of Ice block: The iron block slides over the ice, round edges too, until something is in the way or other ground stops it.
- **Iron block on top of Honey block**: The iron block is stuck in the goo. The first pull only gets it loose, the second one moves it. The iron block sticks to the honey. From now on they move as one piece.
- **Iron block on top of Glass block**: The iron block is too heavy for glass and breaks it. The iron block drifts off into space.
- Iron block on top of Rubber block: Nothing special: the iron block rests on top as if it were regular ground.
- Iron block on top of Sponge: Nothing special: the iron block rests on top as if it were regular ground.
- **Iron block on top of Magnet**: The iron block sticks to the magnet for good. Nothing pushes it off again.
- Iron block on top of Bomb: Nothing special: the iron block rests on top as if it were regular ground.
- **Iron block on top of Barrel**: The iron block slips off the round barrel. The iron block drifts off into space.
- Iron block on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Iron block on top of Mirror: Nothing special: the iron block rests on top as if it were regular ground.
- Iron block on top of Pink glass: Nothing special: the iron block rests on top as if it were regular ground.
- Iron block on top of Spiked crate: The iron block rests on the spikes unharmed.
- Iron block on top of Long block: Nothing special: the iron block rests on top as if it were regular ground.
- Iron block on top of Corner block: Nothing special: the iron block rests on top as if it were regular ground.
- Iron block on top of Tied crate: Nothing special: the iron block rests on top as if it were regular ground.

### Ice block

- Ice block on top of Wooden crate: The ice block slides over any firm ground until something is in the way.
- Ice block on top of Package: The ice block slides over any firm ground until something is in the way.
- Ice block on top of Stone: The ice block slides over any firm ground until something is in the way.
- **Ice block on top of Iron block**: The metal doesn't hold the ice block. It goes straight on until something is in the way or other ground catches it. The ice block drifts off into space.
- Ice block on top of Ice block: The ice block slides over the ice, round edges too, until something is in the way or other ground stops it.
- **Ice block on top of Honey block**: The ice block is stuck in the goo. The first pull only gets it loose, the second one moves it. The ice block sticks to the honey. From now on they move as one piece.
- Ice block on top of Glass block: The ice block slides over any firm ground until something is in the way.
- Ice block on top of Rubber block: The ice block slides over any firm ground until something is in the way.
- Ice block on top of Sponge: The ice block slides over any firm ground until something is in the way.
- Ice block on top of Magnet: The ice block slides over any firm ground until something is in the way.
- Ice block on top of Bomb: The ice block slides over any firm ground until something is in the way.
- **Ice block on top of Barrel**: The ice block slips off the round barrel. The ice block drifts off into space.
- Ice block on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Ice block on top of Mirror: The ice block slides over any firm ground until something is in the way.
- Ice block on top of Pink glass: The ice block slides over any firm ground until something is in the way.
- Ice block on top of Spiked crate: The ice block rests on the spikes unharmed.
- Ice block on top of Long block: The ice block slides over any firm ground until something is in the way.
- Ice block on top of Corner block: The ice block slides over any firm ground until something is in the way.
- Ice block on top of Tied crate: The ice block slides over any firm ground until something is in the way.

### Honey block

- **Honey block on top of Wooden crate**: The wooden crate sticks to the honey. From now on they move as one piece.
- Honey block on top of Package: The package sticks to the honey. From now on they move as one piece.
- Honey block on top of Stone: The stone sticks to the honey. From now on they move as one piece.
- **Honey block on top of Iron block**: The honey block sticks to the metal and doesn't slide. The iron block sticks to the honey. From now on they move as one piece.
- **Honey block on top of Ice block**: The honey block is too sticky to slide on ice. The ice block sticks to the honey. From now on they move as one piece.
- Honey block on top of Honey block: The honey block sticks to the honey. From now on they move as one piece.
- Honey block on top of Glass block: The glass block sticks to the honey. From now on they move as one piece.
- **Honey block on top of Rubber block**: The rubber block sticks to the honey. From now on they move as one piece.
- Honey block on top of Sponge: The sponge sticks to the honey. From now on they move as one piece.
- Honey block on top of Magnet: The magnet sticks to the honey. From now on they move as one piece.
- Honey block on top of Bomb: The bomb sticks to the honey. From now on they move as one piece.
- **Honey block on top of Barrel**: The honey block slips off the round barrel. The honey block drifts off into space.
- Honey block on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Honey block on top of Mirror: The mirror sticks to the honey. From now on they move as one piece.
- Honey block on top of Pink glass: The pink glass sticks to the honey. From now on they move as one piece.
- Honey block on top of Spiked crate: The honey block rests on the spikes unharmed. The spiked crate sticks to the honey. From now on they move as one piece.
- **Honey block on top of Long block**: The long block sticks to the honey. From now on they move as one piece.
- Honey block on top of Corner block: The corner block sticks to the honey. From now on they move as one piece.
- **Honey block on top of Tied crate**: The tied crate sticks to the honey. From now on they move as one piece.

### Glass block

- Glass block on top of Wooden crate: Nothing special: the glass block rests on top as if it were regular ground.
- Glass block on top of Package: Nothing special: the glass block rests on top as if it were regular ground.
- Glass block on top of Stone: Nothing special: the glass block rests on top as if it were regular ground.
- **Glass block on top of Iron block**: The metal doesn't hold the glass block. It goes straight on until something is in the way or other ground catches it. The glass block drifts off into space.
- Glass block on top of Ice block: The glass block slides over the ice, round edges too, until something is in the way or other ground stops it.
- Glass block on top of Honey block: The glass block is stuck in the goo. The first pull only gets it loose, the second one moves it. The glass block sticks to the honey. From now on they move as one piece.
- Glass block on top of Glass block: Nothing special: the glass block rests on top as if it were regular ground.
- Glass block on top of Rubber block: Nothing special: the glass block rests on top as if it were regular ground.
- Glass block on top of Sponge: Nothing special: the glass block rests on top as if it were regular ground.
- Glass block on top of Magnet: Nothing special: the glass block rests on top as if it were regular ground.
- Glass block on top of Bomb: Nothing special: the glass block rests on top as if it were regular ground.
- **Glass block on top of Barrel**: The glass block slips off the round barrel. The glass block drifts off into space.
- Glass block on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Glass block on top of Mirror: Nothing special: the glass block rests on top as if it were regular ground.
- Glass block on top of Pink glass: Nothing special: the glass block rests on top as if it were regular ground.
- Glass block on top of Spiked crate: The glass block rests on the spikes unharmed.
- Glass block on top of Long block: Nothing special: the glass block rests on top as if it were regular ground.
- Glass block on top of Corner block: Nothing special: the glass block rests on top as if it were regular ground.
- Glass block on top of Tied crate: Nothing special: the glass block rests on top as if it were regular ground.

### Rubber block

- Rubber block on top of Wooden crate: Nothing special: the rubber block rests on top as if it were regular ground.
- Rubber block on top of Package: Nothing special: the rubber block rests on top as if it were regular ground.
- Rubber block on top of Stone: Nothing special: the rubber block rests on top as if it were regular ground.
- **Rubber block on top of Iron block**: The metal doesn't hold the rubber block. It goes straight on until something is in the way or other ground catches it. The rubber block drifts off into space.
- Rubber block on top of Ice block: The rubber block slides over the ice, round edges too, until something is in the way or other ground stops it. The rubber block bounces straight back.
- **Rubber block on top of Honey block**: The rubber block is stuck in the goo. The first pull only gets it loose, the second one moves it. The rubber block sticks to the honey. From now on they move as one piece.
- Rubber block on top of Glass block: Nothing special: the rubber block rests on top as if it were regular ground.
- Rubber block on top of Rubber block: Nothing special: the rubber block rests on top as if it were regular ground.
- Rubber block on top of Sponge: Nothing special: the rubber block rests on top as if it were regular ground.
- Rubber block on top of Magnet: Nothing special: the rubber block rests on top as if it were regular ground.
- Rubber block on top of Bomb: Nothing special: the rubber block rests on top as if it were regular ground.
- **Rubber block on top of Barrel**: The rubber block slips off the round barrel. The rubber block drifts off into space.
- Rubber block on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Rubber block on top of Mirror: Nothing special: the rubber block rests on top as if it were regular ground.
- Rubber block on top of Pink glass: Nothing special: the rubber block rests on top as if it were regular ground.
- Rubber block on top of Spiked crate: The rubber block rests on the spikes unharmed.
- Rubber block on top of Long block: Nothing special: the rubber block rests on top as if it were regular ground.
- Rubber block on top of Corner block: Nothing special: the rubber block rests on top as if it were regular ground.
- Rubber block on top of Tied crate: Nothing special: the rubber block rests on top as if it were regular ground.

### Sponge

- Sponge on top of Wooden crate: Nothing special: the sponge rests on top as if it were regular ground.
- Sponge on top of Package: Nothing special: the sponge rests on top as if it were regular ground.
- Sponge on top of Stone: Nothing special: the sponge rests on top as if it were regular ground.
- **Sponge on top of Iron block**: The metal doesn't hold the sponge. It goes straight on until something is in the way or other ground catches it. The sponge drifts off into space.
- Sponge on top of Ice block: The sponge slides over the ice, round edges too, until something is in the way or other ground stops it.
- Sponge on top of Honey block: The sponge is stuck in the goo. The first pull only gets it loose, the second one moves it. The sponge sticks to the honey. From now on they move as one piece.
- Sponge on top of Glass block: Nothing special: the sponge rests on top as if it were regular ground.
- Sponge on top of Rubber block: Nothing special: the sponge rests on top as if it were regular ground.
- Sponge on top of Sponge: Nothing special: the sponge rests on top as if it were regular ground.
- Sponge on top of Magnet: Nothing special: the sponge rests on top as if it were regular ground.
- Sponge on top of Bomb: Nothing special: the sponge rests on top as if it were regular ground.
- **Sponge on top of Barrel**: The sponge slips off the round barrel. The sponge drifts off into space.
- Sponge on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Sponge on top of Mirror: Nothing special: the sponge rests on top as if it were regular ground.
- Sponge on top of Pink glass: Nothing special: the sponge rests on top as if it were regular ground.
- Sponge on top of Spiked crate: The sponge rests on the spikes unharmed.
- Sponge on top of Long block: Nothing special: the sponge rests on top as if it were regular ground.
- Sponge on top of Corner block: Nothing special: the sponge rests on top as if it were regular ground.
- Sponge on top of Tied crate: Nothing special: the sponge rests on top as if it were regular ground.

### Magnet

- Magnet on top of Wooden crate: Nothing special: the magnet rests on top as if it were regular ground.
- Magnet on top of Package: Nothing special: the magnet rests on top as if it were regular ground.
- Magnet on top of Stone: Nothing special: the magnet rests on top as if it were regular ground.
- **Magnet on top of Iron block**: The magnet sticks to the metal and doesn't slide.
- Magnet on top of Ice block: The magnet slides over the ice, round edges too, until something is in the way or other ground stops it.
- Magnet on top of Honey block: The magnet is stuck in the goo. The first pull only gets it loose, the second one moves it. The magnet sticks to the honey. From now on they move as one piece.
- **Magnet on top of Glass block**: The magnet is too heavy for glass and breaks it. The magnet drifts off into space.
- Magnet on top of Rubber block: Nothing special: the magnet rests on top as if it were regular ground.
- Magnet on top of Sponge: Nothing special: the magnet rests on top as if it were regular ground.
- **Magnet on top of Magnet**: The magnet sticks to the magnet for good. Nothing pushes it off again.
- Magnet on top of Bomb: Nothing special: the magnet rests on top as if it were regular ground.
- **Magnet on top of Barrel**: The magnet slips off the round barrel. The magnet drifts off into space.
- Magnet on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Magnet on top of Mirror: Nothing special: the magnet rests on top as if it were regular ground.
- Magnet on top of Pink glass: Nothing special: the magnet rests on top as if it were regular ground.
- Magnet on top of Spiked crate: The magnet rests on the spikes unharmed.
- Magnet on top of Long block: Nothing special: the magnet rests on top as if it were regular ground.
- Magnet on top of Corner block: Nothing special: the magnet rests on top as if it were regular ground.
- Magnet on top of Tied crate: Nothing special: the magnet rests on top as if it were regular ground.

### Bomb

- Bomb on top of Wooden crate: Nothing special: the bomb rests on top as if it were regular ground.
- Bomb on top of Package: Nothing special: the bomb rests on top as if it were regular ground.
- Bomb on top of Stone: Nothing special: the bomb rests on top as if it were regular ground.
- **Bomb on top of Iron block**: The metal doesn't hold the bomb. It goes straight on until something is in the way or other ground catches it. The bomb drifts off into space.
- Bomb on top of Ice block: The bomb slides over the ice, round edges too, until something is in the way or other ground stops it. A knock is enough to set the bomb off. The bomb blows away the six tiles around it, ground and crates alike. The ice block is caught in the blast.
- Bomb on top of Honey block: The bomb is stuck in the goo. The first pull only gets it loose, the second one moves it. The bomb sticks to the honey. From now on they move as one piece.
- Bomb on top of Glass block: Nothing special: the bomb rests on top as if it were regular ground.
- Bomb on top of Rubber block: Nothing special: the bomb rests on top as if it were regular ground.
- Bomb on top of Sponge: Nothing special: the bomb rests on top as if it were regular ground.
- Bomb on top of Magnet: Nothing special: the bomb rests on top as if it were regular ground.
- Bomb on top of Bomb: Nothing special: the bomb rests on top as if it were regular ground.
- **Bomb on top of Barrel**: The bomb slips off the round barrel. The bomb drifts off into space.
- Bomb on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Bomb on top of Mirror: Nothing special: the bomb rests on top as if it were regular ground.
- Bomb on top of Pink glass: Nothing special: the bomb rests on top as if it were regular ground.
- Bomb on top of Spiked crate: The bomb rests on the spikes unharmed.
- Bomb on top of Long block: Nothing special: the bomb rests on top as if it were regular ground.
- Bomb on top of Corner block: Nothing special: the bomb rests on top as if it were regular ground.
- Bomb on top of Tied crate: Nothing special: the bomb rests on top as if it were regular ground.

### Barrel

- Barrel on top of Wooden crate: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.
- Barrel on top of Package: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.
- Barrel on top of Stone: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.
- **Barrel on top of Iron block**: The metal doesn't hold the barrel. It goes straight on until something is in the way or other ground catches it. The barrel drifts off into space.
- Barrel on top of Ice block: The barrel slides over the ice, round edges too, until something is in the way or other ground stops it.
- Barrel on top of Honey block: The barrel is stuck in the goo. The first pull only gets it loose, the second one moves it. The barrel sticks to the honey. From now on they move as one piece.
- Barrel on top of Glass block: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.
- Barrel on top of Rubber block: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.
- Barrel on top of Sponge: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.
- Barrel on top of Magnet: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.
- Barrel on top of Bomb: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.
- **Barrel on top of Barrel**: The barrel slips off the round barrel. The barrel drifts off into space.
- Barrel on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Barrel on top of Mirror: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.
- Barrel on top of Pink glass: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.
- Barrel on top of Spiked crate: The barrel rests on the spikes unharmed.
- Barrel on top of Long block: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.
- Barrel on top of Corner block: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.
- Barrel on top of Tied crate: The barrel rolls on and on over firm ground. Pushed from its end it only moves one tile.

### Balloon

- **Balloon on top of Wooden crate**: The balloon drifts off into space.
- Balloon on top of Package: The balloon drifts off into space.
- Balloon on top of Stone: The balloon drifts off into space.
- Balloon on top of Iron block: The balloon drifts off into space.
- Balloon on top of Ice block: The balloon drifts off into space.
- Balloon on top of Honey block: The balloon drifts off into space.
- Balloon on top of Glass block: The balloon drifts off into space.
- Balloon on top of Rubber block: The balloon drifts off into space.
- Balloon on top of Sponge: The balloon drifts off into space.
- Balloon on top of Magnet: The balloon drifts off into space.
- Balloon on top of Bomb: The balloon drifts off into space.
- Balloon on top of Barrel: The balloon drifts off into space.
- Balloon on top of Balloon: The balloon drifts off into space.
- Balloon on top of Mirror: The balloon drifts off into space.
- Balloon on top of Pink glass: The balloon drifts off into space.
- Balloon on top of Spiked crate: The balloon drifts off into space.
- Balloon on top of Long block: The balloon drifts off into space.
- Balloon on top of Corner block: The balloon drifts off into space.
- Balloon on top of Tied crate: The balloon drifts off into space.

### Mirror

- Mirror on top of Wooden crate: Nothing special: the mirror rests on top as if it were regular ground.
- Mirror on top of Package: Nothing special: the mirror rests on top as if it were regular ground.
- Mirror on top of Stone: Nothing special: the mirror rests on top as if it were regular ground.
- **Mirror on top of Iron block**: The metal doesn't hold the mirror. It goes straight on until something is in the way or other ground catches it. The mirror drifts off into space.
- Mirror on top of Ice block: The mirror slides over the ice, round edges too, until something is in the way or other ground stops it.
- Mirror on top of Honey block: The mirror is stuck in the goo. The first pull only gets it loose, the second one moves it. The mirror sticks to the honey. From now on they move as one piece.
- Mirror on top of Glass block: Nothing special: the mirror rests on top as if it were regular ground.
- Mirror on top of Rubber block: Nothing special: the mirror rests on top as if it were regular ground.
- Mirror on top of Sponge: Nothing special: the mirror rests on top as if it were regular ground.
- Mirror on top of Magnet: Nothing special: the mirror rests on top as if it were regular ground.
- Mirror on top of Bomb: Nothing special: the mirror rests on top as if it were regular ground.
- **Mirror on top of Barrel**: The mirror slips off the round barrel. The mirror drifts off into space.
- Mirror on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Mirror on top of Mirror: Nothing special: the mirror rests on top as if it were regular ground.
- Mirror on top of Pink glass: Nothing special: the mirror rests on top as if it were regular ground.
- Mirror on top of Spiked crate: The mirror rests on the spikes unharmed.
- Mirror on top of Long block: Nothing special: the mirror rests on top as if it were regular ground.
- Mirror on top of Corner block: Nothing special: the mirror rests on top as if it were regular ground.
- Mirror on top of Tied crate: Nothing special: the mirror rests on top as if it were regular ground.

### Pink glass

- Pink glass on top of Wooden crate: Nothing special: the pink glass rests on top as if it were regular ground.
- Pink glass on top of Package: Nothing special: the pink glass rests on top as if it were regular ground.
- Pink glass on top of Stone: Nothing special: the pink glass rests on top as if it were regular ground.
- **Pink glass on top of Iron block**: The metal doesn't hold the pink glass. It goes straight on until something is in the way or other ground catches it. The pink glass drifts off into space.
- Pink glass on top of Ice block: The pink glass slides over the ice, round edges too, until something is in the way or other ground stops it.
- Pink glass on top of Honey block: The pink glass is stuck in the goo. The first pull only gets it loose, the second one moves it. The pink glass sticks to the honey. From now on they move as one piece.
- Pink glass on top of Glass block: Nothing special: the pink glass rests on top as if it were regular ground.
- Pink glass on top of Rubber block: Nothing special: the pink glass rests on top as if it were regular ground.
- Pink glass on top of Sponge: Nothing special: the pink glass rests on top as if it were regular ground.
- Pink glass on top of Magnet: Nothing special: the pink glass rests on top as if it were regular ground.
- Pink glass on top of Bomb: Nothing special: the pink glass rests on top as if it were regular ground.
- **Pink glass on top of Barrel**: The pink glass slips off the round barrel. The pink glass drifts off into space.
- Pink glass on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Pink glass on top of Mirror: Nothing special: the pink glass rests on top as if it were regular ground.
- Pink glass on top of Pink glass: Nothing special: the pink glass rests on top as if it were regular ground.
- Pink glass on top of Spiked crate: The pink glass rests on the spikes unharmed.
- Pink glass on top of Long block: Nothing special: the pink glass rests on top as if it were regular ground.
- Pink glass on top of Corner block: Nothing special: the pink glass rests on top as if it were regular ground.
- Pink glass on top of Tied crate: Nothing special: the pink glass rests on top as if it were regular ground.

### Spiked crate

- Spiked crate on top of Wooden crate: Nothing special: the spiked crate rests on top as if it were regular ground.
- Spiked crate on top of Package: Nothing special: the spiked crate rests on top as if it were regular ground.
- Spiked crate on top of Stone: Nothing special: the spiked crate rests on top as if it were regular ground.
- **Spiked crate on top of Iron block**: The metal doesn't hold the spiked crate. It goes straight on until something is in the way or other ground catches it. The spiked crate drifts off into space.
- Spiked crate on top of Ice block: The spiked crate slides over the ice, round edges too, until something is in the way or other ground stops it.
- Spiked crate on top of Honey block: The spiked crate is stuck in the goo. The first pull only gets it loose, the second one moves it. The spiked crate sticks to the honey. From now on they move as one piece.
- Spiked crate on top of Glass block: Nothing special: the spiked crate rests on top as if it were regular ground.
- Spiked crate on top of Rubber block: Nothing special: the spiked crate rests on top as if it were regular ground.
- Spiked crate on top of Sponge: Nothing special: the spiked crate rests on top as if it were regular ground.
- Spiked crate on top of Magnet: Nothing special: the spiked crate rests on top as if it were regular ground.
- Spiked crate on top of Bomb: Nothing special: the spiked crate rests on top as if it were regular ground.
- **Spiked crate on top of Barrel**: The spiked crate slips off the round barrel. The spiked crate drifts off into space.
- Spiked crate on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Spiked crate on top of Mirror: Nothing special: the spiked crate rests on top as if it were regular ground.
- Spiked crate on top of Pink glass: Nothing special: the spiked crate rests on top as if it were regular ground.
- Spiked crate on top of Spiked crate: The spiked crate rests on the spikes unharmed.
- Spiked crate on top of Long block: Nothing special: the spiked crate rests on top as if it were regular ground.
- Spiked crate on top of Corner block: Nothing special: the spiked crate rests on top as if it were regular ground.
- Spiked crate on top of Tied crate: Nothing special: the spiked crate rests on top as if it were regular ground.

### Long block

- Long block on top of Wooden crate: Nothing special: the long block rests on top as if it were regular ground.
- Long block on top of Package: Nothing special: the long block rests on top as if it were regular ground.
- Long block on top of Stone: Nothing special: the long block rests on top as if it were regular ground.
- **Long block on top of Iron block**: The metal doesn't hold the long block. It goes straight on until something is in the way or other ground catches it. The long block drifts off into space.
- Long block on top of Ice block: The long block slides over the ice, round edges too, until something is in the way or other ground stops it.
- **Long block on top of Honey block**: The long block is stuck in the goo. The first pull only gets it loose, the second one moves it. The long block sticks to the honey. From now on they move as one piece.
- Long block on top of Glass block: Nothing special: the long block rests on top as if it were regular ground.
- Long block on top of Rubber block: Nothing special: the long block rests on top as if it were regular ground.
- Long block on top of Sponge: Nothing special: the long block rests on top as if it were regular ground.
- Long block on top of Magnet: Nothing special: the long block rests on top as if it were regular ground.
- Long block on top of Bomb: Nothing special: the long block rests on top as if it were regular ground.
- **Long block on top of Barrel**: The long block slips off the round barrel. The long block drifts off into space.
- Long block on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Long block on top of Mirror: Nothing special: the long block rests on top as if it were regular ground.
- Long block on top of Pink glass: Nothing special: the long block rests on top as if it were regular ground.
- Long block on top of Spiked crate: The long block rests on the spikes unharmed.
- Long block on top of Long block: Nothing special: the long block rests on top as if it were regular ground.
- Long block on top of Corner block: Nothing special: the long block rests on top as if it were regular ground.
- Long block on top of Tied crate: Nothing special: the long block rests on top as if it were regular ground.

### Corner block

- Corner block on top of Wooden crate: Nothing special: the corner block rests on top as if it were regular ground.
- Corner block on top of Package: Nothing special: the corner block rests on top as if it were regular ground.
- Corner block on top of Stone: Nothing special: the corner block rests on top as if it were regular ground.
- **Corner block on top of Iron block**: The metal doesn't hold the corner block. It goes straight on until something is in the way or other ground catches it. The corner block drifts off into space.
- Corner block on top of Ice block: The corner block slides over the ice, round edges too, until something is in the way or other ground stops it.
- Corner block on top of Honey block: The corner block is stuck in the goo. The first pull only gets it loose, the second one moves it. The corner block sticks to the honey. From now on they move as one piece.
- Corner block on top of Glass block: Nothing special: the corner block rests on top as if it were regular ground.
- Corner block on top of Rubber block: Nothing special: the corner block rests on top as if it were regular ground.
- Corner block on top of Sponge: Nothing special: the corner block rests on top as if it were regular ground.
- Corner block on top of Magnet: Nothing special: the corner block rests on top as if it were regular ground.
- Corner block on top of Bomb: Nothing special: the corner block rests on top as if it were regular ground.
- **Corner block on top of Barrel**: The corner block slips off the round barrel. The corner block drifts off into space.
- Corner block on top of Balloon: Nothing can stand on the balloon. It is only in the way.
- Corner block on top of Mirror: Nothing special: the corner block rests on top as if it were regular ground.
- Corner block on top of Pink glass: Nothing special: the corner block rests on top as if it were regular ground.
- Corner block on top of Spiked crate: The corner block rests on the spikes unharmed.
- Corner block on top of Long block: Nothing special: the corner block rests on top as if it were regular ground.
- Corner block on top of Corner block: Nothing special: the corner block rests on top as if it were regular ground.
- Corner block on top of Tied crate: Nothing special: the corner block rests on top as if it were regular ground.

### Tied crate

- Tied crate on top of Wooden crate: Nothing special: the tied crate rests on top as if it were regular ground.
- Tied crate on top of Package: Nothing special: the tied crate rests on top as if it were regular ground.
- Tied crate on top of Stone: Nothing special: the tied crate rests on top as if it were regular ground.
- **Tied crate on top of Iron block**: The metal doesn't hold the tied crate. It goes straight on until something is in the way or other ground catches it. The tied crate drifts off into space.
- **Tied crate on top of Ice block**: The tied crate slides over the ice, round edges too, until something is in the way or other ground stops it. The tied crate always falls the same way. It never goes round an edge.
- **Tied crate on top of Honey block**: The tied crate is stuck in the goo. The first pull only gets it loose, the second one moves it. The tied crate sticks to the honey. From now on they move as one piece.
- Tied crate on top of Glass block: Nothing special: the tied crate rests on top as if it were regular ground.
- Tied crate on top of Rubber block: Nothing special: the tied crate rests on top as if it were regular ground.
- Tied crate on top of Sponge: Nothing special: the tied crate rests on top as if it were regular ground.
- Tied crate on top of Magnet: Nothing special: the tied crate rests on top as if it were regular ground.
- Tied crate on top of Bomb: Nothing special: the tied crate rests on top as if it were regular ground.
- **Tied crate on top of Barrel**: The tied crate slips off the round barrel. The tied crate drifts off into space.
- **Tied crate on top of Balloon**: The tied crate always falls the same way. It never goes round an edge. The tied crate stops against the balloon.
- Tied crate on top of Mirror: Nothing special: the tied crate rests on top as if it were regular ground.
- Tied crate on top of Pink glass: Nothing special: the tied crate rests on top as if it were regular ground.
- Tied crate on top of Spiked crate: The tied crate rests on the spikes unharmed.
- Tied crate on top of Long block: Nothing special: the tied crate rests on top as if it were regular ground.
- Tied crate on top of Corner block: Nothing special: the tied crate rests on top as if it were regular ground.
- Tied crate on top of Tied crate: Nothing special: the tied crate rests on top as if it were regular ground.

## Tools

The tool on the left, used with what is at the top.


### Strong arms

- **Strong arms + Wooden crate**: Strong arms push both at once.
- **Strong arms + Package**: Strong arms push both at once.
- **Strong arms + Stone**: Strong arms push both at once.
- **Strong arms + Iron block**: Strong arms push both at once.
- **Strong arms + Ice block**: Strong arms push both at once. The ice block stops against the wooden crate.
- **Strong arms + Honey block**: The wooden crate sticks to the honey. From now on they move as one piece.
- **Strong arms + Glass block**: Strong arms push both at once.
- **Strong arms + Rubber block**: Strong arms push both at once.
- **Strong arms + Sponge**: Strong arms push both at once.
- **Strong arms + Magnet**: Strong arms push both at once.
- **Strong arms + Bomb**: Strong arms push both at once.
- **Strong arms + Barrel**: Strong arms push both at once. The barrel stops against the wooden crate.
- **Strong arms + Balloon**: Strong arms push both at once. The balloon stops against the wooden crate.
- **Strong arms + Mirror**: Strong arms push both at once.
- **Strong arms + Pink glass**: Strong arms push both at once.
- **Strong arms + Spiked crate**: Strong arms push both at once.
- **Strong arms + Long block**: Strong arms push both at once.
- **Strong arms + Corner block**: Strong arms push both at once.
- **Strong arms + Tied crate**: Strong arms push both at once.

### Walking sticks

- Walking sticks + Regular ground: Nothing special happens.
- **Walking sticks + Bare metal**: On sticks you stand above it, whatever it is. You can't push from up there.
- **Walking sticks + Wet moss**: On sticks you stand above it, whatever it is. You can't push from up there.
- **Walking sticks + Ice**: On sticks you stand above it, whatever it is. You can't push from up there.
- **Walking sticks + Snow**: On sticks you stand above it, whatever it is. You can't push from up there. Snow stops whatever comes, but is pressed into ice as soon as you leave.
- **Walking sticks + Thin ice**: On sticks you stand above it, whatever it is. You can't push from up there. The thin ice breaks up behind you. Water is left.
- **Walking sticks + Dust**: On sticks you stand above it, whatever it is. You can't push from up there. The dust crumbles away behind you.
- **Walking sticks + Goo**: On sticks you stand above it, whatever it is. You can't push from up there.
- **Walking sticks + Spikes**: On sticks you stand above it, whatever it is. You can't push from up there.
- **Walking sticks + Lava**: On sticks you stand above it, whatever it is. You can't push from up there.
- **Walking sticks + Acid**: On sticks you stand above it, whatever it is. You can't push from up there.
- **Walking sticks + Still water**: On sticks you stand above it, whatever it is. You can't push from up there.
- **Walking sticks + Flowing water**: On sticks you stand above it, whatever it is. You can't push from up there.
- **Walking sticks + Belt**: On sticks you stand above it, whatever it is. You can't push from up there.
- **Walking sticks + Hot coals**: On sticks you stand above it, whatever it is. You can't push from up there.
- **Walking sticks + Glass floor**: On sticks you stand above it, whatever it is. You can't push from up there.
- **Walking sticks + Magnetic floor**: On sticks you stand above it, whatever it is. You can't push from up there.
- **Walking sticks + Wooden crate**: You can't push while you are on sticks.

### Ice cleats

- Ice cleats + Regular ground: Nothing special happens.
- **Ice cleats + Bare metal**: You walk on bare metal as if it were regular ground.
- **Ice cleats + Wet moss**: With cleats on you stop wherever you like.
- **Ice cleats + Ice**: With cleats on you stop wherever you like.
- Ice cleats + Snow: Snow stops whatever comes, but is pressed into ice as soon as you leave.
- **Ice cleats + Thin ice**: With cleats on you stop wherever you like. The thin ice breaks up behind you. Water is left.
- Ice cleats + Dust: The dust crumbles away behind you.
- Ice cleats + Goo: You are stuck in the goo. The first pull only gets you loose, the second one moves you.
- Ice cleats + Belt: The belt carries you one tile each step.
- **Ice cleats + Hot coals**: You can run across the coals, but waiting on them burns you. You waited on the coals.
- Ice cleats + Glass floor: Nothing special happens.
- Ice cleats + Magnetic floor: Nothing special happens.

### Long jump

- Long jump + Regular ground: You jump over two tiles.
- Long jump + Bare metal: You jump over two tiles.
- Long jump + Wet moss: You slip on the moss and can't stop until something is in the way or other ground catches you. You jump over two tiles.
- **Long jump + Ice**: You slide on round the edge and never get to jump.
- Long jump + Snow: Snow stops whatever comes, but is pressed into ice as soon as you leave. You jump over two tiles.
- **Long jump + Thin ice**: You slide on round the edge and never get to jump.
- Long jump + Dust: The dust crumbles away behind you. You jump over two tiles.
- **Long jump + Goo**: You are stuck in the goo. The first pull only gets you loose, the second one moves you. Goo won't let you jump.
- **Long jump + Hot coals**: You can run across the coals, but waiting on them burns you. You jump over two tiles.
- Long jump + Glass floor: You jump over two tiles.
- **Long jump + Rubber**: Off rubber you jump three tiles far instead of two.
- Long jump + Magnetic floor: You jump over two tiles.

### Grapple hook

- **Grapple hook + Regular ground**: The hook reels you to the wall.
- **Grapple hook + Bare metal**: The hook finds no hold on that.
- **Grapple hook + Wet moss**: The hook reels you to the wall.
- **Grapple hook + Ice**: The hook finds no hold on that.
- **Grapple hook + Snow**: The hook reels you to the wall.
- **Grapple hook + Thin ice**: The hook finds no hold on that.
- **Grapple hook + Dust**: The hook reels you to the wall.
- **Grapple hook + Goo**: The hook reels you to the wall.
- **Grapple hook + Spikes**: The hook reels you to the wall.
- **Grapple hook + Lava**: The hook finds no hold on that.
- **Grapple hook + Acid**: The hook finds no hold on that.
- **Grapple hook + Still water**: The hook finds no hold on that.
- **Grapple hook + Flowing water**: The hook finds no hold on that.
- **Grapple hook + Belt**: The hook reels you to the wall.
- **Grapple hook + Hot coals**: The hook reels you to the wall.
- **Grapple hook + Glass floor**: The hook finds no hold on that.
- **Grapple hook + Rubber**: The hook reels you to the wall.
- **Grapple hook + Magnetic floor**: The hook reels you to the wall.
- **Grapple hook + Wooden crate**: You reel the wooden crate in.
- **Grapple hook + Package**: You reel the package in.
- **Grapple hook + Stone**: The stone is too heavy to reel in, so the hook reels you to it.
- **Grapple hook + Iron block**: The hook slips off the iron block.
- **Grapple hook + Ice block**: The hook slips off the ice block.
- **Grapple hook + Honey block**: You reel the honey block in.
- **Grapple hook + Glass block**: The hook slips off the glass block.
- **Grapple hook + Rubber block**: You reel the rubber block in.
- **Grapple hook + Sponge**: You reel the sponge in.
- **Grapple hook + Magnet**: The magnet is too heavy to reel in, so the hook reels you to it.
- **Grapple hook + Bomb**: The hook sets the bomb off, wherever it is. The bomb blows away the six tiles around it, ground and crates alike.
- **Grapple hook + Barrel**: The hook slips off the barrel.
- **Grapple hook + Balloon**: The hook pops the balloon.
- **Grapple hook + Mirror**: You reel the mirror in.
- **Grapple hook + Pink glass**: You reel the pink glass in.
- **Grapple hook + Spiked crate**: You reel the spiked crate in.
- **Grapple hook + Long block**: You reel the long block in.
- **Grapple hook + Corner block**: You reel the corner block in.
- **Grapple hook + Tied crate**: You reel the tied crate in.

### Turntable

- Turntable + Wooden crate: The wooden crate turns a quarter on the spot.
- Turntable + Package: The package turns a quarter on the spot.
- Turntable + Stone: The stone turns a quarter on the spot.
- Turntable + Iron block: The iron block turns a quarter on the spot.
- Turntable + Ice block: The ice block turns a quarter on the spot.
- Turntable + Honey block: The honey block turns a quarter on the spot.
- Turntable + Glass block: The glass block turns a quarter on the spot.
- Turntable + Rubber block: The rubber block turns a quarter on the spot.
- Turntable + Sponge: The sponge turns a quarter on the spot.
- Turntable + Magnet: The magnet turns a quarter on the spot.
- Turntable + Bomb: The bomb turns a quarter on the spot.
- **Turntable + Barrel**: The barrel turns a quarter on the spot.
- Turntable + Balloon: The balloon turns a quarter on the spot.
- **Turntable + Mirror**: The mirror turns a quarter on the spot.
- **Turntable + Pink glass**: The pink glass turns a quarter on the spot.
- **Turntable + Spiked crate**: The spiked crate turns a quarter on the spot.
- **Turntable + Long block**: The long block turns a quarter on the spot.
- **Turntable + Corner block**: The corner block turns a quarter on the spot.
- Turntable + Tied crate: The tied crate turns a quarter on the spot.

### Step stool

- **Step stool + Wooden crate**: The stool gets you one step higher.
- **Step stool + Package**: The stool gets you one step higher.
- **Step stool + Stone**: The stool gets you one step higher.
- **Step stool + Iron block**: The stool gets you one step higher. You walk on bare metal as if it were regular ground.
- **Step stool + Ice block**: The stool gets you one step higher. You slide over the ice, round edges too, until something is in the way or other ground stops you.
- **Step stool + Honey block**: The stool gets you one step higher. You are stuck in the goo. The first pull only gets you loose, the second one moves you.
- **Step stool + Glass block**: The stool gets you one step higher.
- **Step stool + Rubber block**: The stool gets you one step higher.
- **Step stool + Sponge**: The stool gets you one step higher.
- **Step stool + Magnet**: The stool gets you one step higher.
- **Step stool + Bomb**: The stool gets you one step higher.
- **Step stool + Barrel**: The stool gets you one step higher. You slip off the round barrel.
- Step stool + Balloon: The balloon can't be pushed any further.
- **Step stool + Mirror**: The stool gets you one step higher.
- **Step stool + Pink glass**: The stool gets you one step higher.
- **Step stool + Spiked crate**: The stool gets you one step higher. The spikes get you.
- **Step stool + Long block**: The stool gets you one step higher.
- **Step stool + Corner block**: The stool gets you one step higher.
- **Step stool + Tied crate**: The stool gets you one step higher.

### Ladder

- **Ladder + Wooden crate**: The ladder gets you up to three steps higher.

## Light on ground

The light on the left is switched on and falls on the ground at the top.


### Laser

- Laser + Regular ground: The beam stops here and does nothing to it.
- Laser + Bare metal: The beam stops here and does nothing to it.
- Laser + Wet moss: The beam stops here and does nothing to it.
- **Laser + Ice**: Light goes through clear ice.
- Laser + Snow: The beam stops here and does nothing to it.
- **Laser + Thin ice**: Light goes through clear ice.
- Laser + Dust: The beam stops here and does nothing to it.
- Laser + Goo: The beam stops here and does nothing to it.
- Laser + Spikes: The beam stops here and does nothing to it.
- Laser + Lava: The beam stops here and does nothing to it.
- Laser + Acid: The beam stops here and does nothing to it.
- Laser + Still water: The beam stops here and does nothing to it.
- Laser + Flowing water: The beam stops here and does nothing to it.
- Laser + Belt: The beam stops here and does nothing to it.
- Laser + Hot coals: The beam stops here and does nothing to it.
- **Laser + Glass floor**: Light goes through a glass floor.
- Laser + Rubber: The beam stops here and does nothing to it.
- Laser + Magnetic floor: The beam stops here and does nothing to it.

### Hot sunbeam

- Hot sunbeam + Regular ground: The beam stops here and does nothing to it.
- Hot sunbeam + Bare metal: The beam stops here and does nothing to it.
- **Hot sunbeam + Wet moss**: The heat dries out the moss. Regular ground is left.
- **Hot sunbeam + Ice**: The heat melts the ice into water.
- **Hot sunbeam + Snow**: The heat melts the snow into water.
- **Hot sunbeam + Thin ice**: The heat melts the ice into water.
- Hot sunbeam + Dust: The beam stops here and does nothing to it.
- **Hot sunbeam + Goo**: The heat bakes the goo hard. Regular ground is left.
- Hot sunbeam + Spikes: The beam stops here and does nothing to it.
- Hot sunbeam + Lava: The beam stops here and does nothing to it.
- Hot sunbeam + Acid: The beam stops here and does nothing to it.
- Hot sunbeam + Still water: The beam stops here and does nothing to it.
- Hot sunbeam + Flowing water: The beam stops here and does nothing to it.
- Hot sunbeam + Belt: The beam stops here and does nothing to it.
- Hot sunbeam + Hot coals: The beam stops here and does nothing to it.
- **Hot sunbeam + Glass floor**: Light goes through a glass floor.
- Hot sunbeam + Rubber: The beam stops here and does nothing to it.
- Hot sunbeam + Magnetic floor: The beam stops here and does nothing to it.
