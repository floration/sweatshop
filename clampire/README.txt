CLAMPIRE
========

An undead vampire clam holds a trench on the abyssal floor. It's a survivors-like
(weapons fire on their own, the horde never stops) where you also build a fortress:
coral walls, pearl turrets, urchin beds, mortars, eel coils and more. Endless, with
a boss every five minutes.

Art: risograph print. Two-ink overprint with misregistration, halftone seabed,
paper grain. All sound and music is synthesized live with WebAudio.

PLAY
  Open index.html in any modern browser. Single file, no install, works offline.

CONTROLS
  WASD / arrows      move
  Space              clam-snap dash (brief invulnerability)
  1-8 / wheel / Q E  pick a blueprint (0 or Esc to put it away)
  Left click         build on the tile under the cursor (drag to paint walls / urchin beds)
  Click a structure  upgrade it (up to Lv5, also fully repairs it)
  Right click        sell a structure for half of what you spent
  P / Esc            pause
  M                  mute
  N                  toggle damage numbers
  Level-up screen:   1-4 pick, R reroll, X skip

TOUCH (phones / tablets)
  Drag anywhere      floating joystick (works with a second finger tapping)
  DASH button        bottom right, ring shows the cooldown
  Bottom bar         tap a blueprint, then tap the seabed to build; tap it again to put it away
  Tap a structure    inspect it: UP (upgrade) or SELL buttons
  Pause button       top right (pause menu also has a sound toggle)
  Goes fullscreen on start where the browser allows it. Landscape shows the most.

HOW IT WORKS
  - Blood pearls give XP. Each level offers 3 cards: weapons (7), passives (12),
    blueprints (unlock new structures) and, later, endless blessings.
  - Every weapon evolves at Lv8 if you own its partner passive
    (Fang+Regrowth, Pearl+Quickening, Ink+Tidal Reach, Shards+Thick Shell,
     Pulse+Undertow, Leech+Bloodlust, Mine+Architect).
  - Nacre (orange diamonds) pays for building. Blood Altars make more over time.
  - Enemies use a flow field: they path around your walls and chew through
    the cheapest wall when you've sealed yourself in. You slip through your own walls.
  - Hermit crabs hunt your structures. Jellyfish float over walls. Anglers snipe.
  - A surge rings you every minute, golden elites drop chests, and a titan
    (Crab King, Mother Kraken, Leviathan) rises every 5 minutes. Past 12 minutes
    "deep" variants show up. The trench never ends.

BUILD NOTES
  There is nothing to compile. build.bat runs a headless smoke test
  (tools/smoke.js) with Node.js if it's installed: it plays the game with a
  bot for 40 simulated minutes plus a few mortal runs, and prints BUILD OK.
