CLAMPIRE
========

An undead vampire clam holds a trench on the abyssal floor. A survivors-like
(weapons fire on their own, the horde never stops) where you also build a fortress:
coral walls, pearl turrets, urchin beds, mortars, eel coils and more. Endless.

Art: risograph print. Two-ink overprint with misregistration, halftone seabed,
paper grain, god rays and marine snow that fade as you sink. All sound and
music is synthesized live with WebAudio and drops in key with each zone.

PLAY
  Open index.html in any modern browser (desktop or phone). Single file, offline.

CONTROLS (keyboard + mouse)
  WASD / arrows      move
  Space              clam-snap dash (brief invulnerability)
  1-8 / wheel / Q E  pick a blueprint (0 or Esc to put it away)
  Left click         build on the tile under the cursor (drag to paint walls / urchin beds)
  Click a structure  upgrade it (up to Lv5, also fully repairs it)
  Right click        sell a structure for half of what you spent
  P / Esc            pause (sound / screen shake toggles, or surface to end the run)
  M                  mute
  N                  toggle damage numbers
  Level-up screen:   1-4 pick, R reroll, X skip

GAMEPAD (standard mapping)
  Stick / d-pad      move
  A                  dash (and pick the highlighted level-up card)
  LB / RB            cycle blueprints, B puts it away
  X or RT            build ahead of you, or upgrade the structure there
  Y                  sell the structure ahead (on level-up: skip; X: reroll)
  Start              pause

TOUCH (phones / tablets)
  Drag anywhere      floating joystick (works with a second finger tapping)
  DASH button        bottom right, ring shows the cooldown
  Bottom bar         tap a blueprint, then tap the seabed to build; tap it again to put it away
  Tap a structure    inspect it: UP (upgrade) or SELL buttons
  Pause button       top right
  Goes fullscreen on start where the browser allows it. Landscape shows the most.

IPHONE FULLSCREEN
  iPhone Safari can't go fullscreen from a page, so install it as a home-screen app:
  open https://floration.github.io/sweatshop/clampire/ in Safari, tap Share,
  then Add to Home Screen. Launched from the icon it runs edge to edge with no
  browser bars; the HUD stays clear of the notch and home indicator.
  (The home-screen app keeps its own save, separate from Safari's.)
  Android Chrome: menu, Add to Home screen / Install app does the same.

THE DEEP
  - Zones: every 5 minutes you sink deeper - Sunlit Shallows, Twilight Reef,
    Midnight Drift, Abyssal Plain, Hadal Trench (and on). Each tints the world,
    darkens the light and shifts which hunters come for you.
  - Titans guard every border: Crab King, Mother Kraken, the Leviathan and the
    Drowned Captain (cannon volleys that hit you AND your fortress).
    Each titan drops a relic chest: pick 1 of 3 relics that bend the rules
    (Blood Pact, Thorned Reef, Diver's Lung, Cursed Doubloon, Spare Shell...).
  - Events halfway through each zone: Blood Moon, Riptide, Feeding Frenzy,
    Golden Shoal, Shipwreck (guarded treasure, follow the arrow).
  - Terrain: rocks block everyone (enemies path around them - use them as
    free walls); kelp forests tangle enemies but not you.
  - Frenzy: kill fast to build a combo. x30 / x80 / x160 give more damage and
    speed; at x160 Blood Frenzy, kills heal you. Getting hit bleeds it off.

BUILD
  - 10 weapons (pick 6 per run), 12 passives, 8 structures, endless blessings.
  - Every weapon evolves at Lv8 if you own its partner passive:
    Fang+Regrowth, Pearl+Quickening, Ink+Tidal Reach, Shards+Thick Shell,
    Pulse+Undertow, Leech+Bloodlust, Mine+Architect, Harpoon+Fortune,
    Maelstrom+Siren Lure, Blood Bats+Spring Tide.
  - Enemies use a flow field: they path around walls and rocks and chew through
    the cheapest wall if you've sealed yourself in. You slip through your own walls.

BLOOD SHRINE (meta progression, saved in the browser)
  Every run earns ichor (time, kills, titans, level, relics). Spend it on
  permanent upgrades (HP, damage, starting nacre, Second Shell revive...)
  and to unlock five more vampires, each with its own weapon and twist:
  Countess Nautila, Baron Urchula, the Leech Lord, Abbess Sepia, the Drowned Harpooner.
  The game-over screen shows what drained you and damage dealt per weapon.
  18 feats pay one-time ichor bounties. Pacts on the title screen (Swarm, Iron,
  Fangs, Haste, Famine, Titans) make the trench harder for an ichor multiplier.
  First runs get short tips. If frames get slow the print effects switch off on
  their own (grain, snow, light rays, plate offset) and come back when it recovers.

BUILD NOTES
  There is nothing to compile. build.bat runs a headless smoke test
  (tools/smoke.js) with Node.js if it's installed: touch controls, shrine and
  unlocks, a 40-minute god-mode run through 7 zones, and a mortal run with
  every vampire. Prints BUILD OK.
