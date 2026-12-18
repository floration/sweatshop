CASH & FREEDOM
==============

Captain Murica versus everything that flies. A fast, wave-based shooting gallery in a Windows 3.1 window,
in the spirit of the 1992 bow-and-arrow games: you stand at the left edge, things come from the right.

Run murica_prebuilt.exe.


CONTROLS
--------
Mouse up/down     Captain Murica's height. It is the mouse's height, exactly - no smoothing, no lag.
Left click        Shoot - hold it down for full auto. Space also shoots.
Right click / R   Reload early
Right click       While reloading: QUICK RELOAD. A bar appears over the Captain (and in the panel) with a
                  yellow marker at 50%. Right click while the needle is on it and the clip is full at once.
                  Miss it and the reload takes 25% longer. One try per reload.
P / Esc           Pause
F2                New game
F1                How to play
B                 Bestiary (also in the Help menu): every enemy, one page each. Wheel/arrows flip
                  pages, PgUp/PgDn jump the thumbnail strip, click a thumbnail to jump to it.
                  Mouse wheel / arrow keys flip pages, or click a thumbnail to jump.
Drag the blue title bar to move the window; the arrow button in its corner minimizes.
Options menu: sound, music, window 1x / 2x / 3x (whole multiples only, pixel perfect), FPS counter.


THE GAME
--------
- 22 waves, then endless "Freedom Forever" waves. Wave 11 brings the Mothership, wave 22 the Taxman King.
- Balloons are free money. Vultures, bee swarms, redcoats in hot-air balloons, drones that dash at you,
  jetpack taxmen, UFOs and blimps are not.
- Waves don't wait for you: when a wave has finished spawning (and its boss is dead) the next one rolls
  in on top of whatever is still flying.
- Leveling is separate from waves: kills give XP (combo boosts it), and every level-up freezes the
  fight and opens the Freedom Store. "Back to it" resumes exactly where you were.
- Street crew: burgers with eyes bounce across (and later spit pickles), propeller-beanie clowns hover and
  lob cream pies, and a big guy on a mobility scooter floors it at your row and rams you.
- Frenchmen (beret, stripes, pencil mustache) stroll in and hurl spinning baguettes you can shoot down;
  VW Beetles putter down their lane and gun it for the last stretch.
- The 1960s dad-joke division: rubber chickens (flocks), hot dogs (wiener dogs in buns, packs of three),
  couch potatoes (fly the sofa in, throw the TV remote), Jell-O molds (shoot a big one, it splits into two),
  the mother-in-law (curlers, nagging, rolling pins) and The Square (moves only in straight lines, fires
  square volleys). Remotes and rolling pins can be shot out of the air.
- The Americana division: cowboy hats on the wind, sweet tea (ice cubes; hurt it for a SUGAR RUSH),
  fried chicken buckets (drumsticks), Doc Soda cans (shaken, then blast off at you), the Stock Market
  (jumps at random, sometimes CRASHES), police cars (pull up, fire, floor it past you), longhorns (paw,
  snort, charge down your row), bull and bear markets (diagonal charges, up and down), and the donkey
  (bucks horseshoes) and elephant (trunk spray) for election season. The Constitution floats by as a
  bonus target: shoot it for a power-up, a feather and a bag of cash.
- Presidents, money, NASA and the holidays: George Washington (hatchets), Abe Lincoln (pennies), Teddy
  Roosevelt (charges with the big stick), Uncle Sam (I WANT YOU, then a fan of stars), flapping dollar bills
  (shoot for a pile of cash), moon rockets (launch from the ground; reach the top and they rain debris), the
  lunar lander (sets down to your height, fires lasers), moon-bouncing astronauts, snowmen (snowballs),
  gingerbread men, Christmas trees (obstacle, fire ornaments), turkeys, pumpkin pies, firecrackers (blow up
  in a ring of shots; shoot one near other enemies and the blast hurts them), bottle rockets and the
  Liberty Bell (rings out a full ring of shots). Santa's sleigh is a bonus: shoot it for two power-ups.
- Treasure, sports, Hollywood and the open road: gold bars (rare, three money bags) and silver dollars,
  Old Glory (bonus: shoot it for a Star Shield and a power-up), curveballs that break toward you, pitchers
  (fastballs), spiraling footballs, linebackers (blitz and juke down your row), apple pies (lob hot apples),
  lifted pickup trucks (the dog in the back throws spare tires) and the Hollywood sign (a huge obstacle
  whose spotlights fire beams at you).
- The air force, and lunch: F-22s (one heat-seeking missile that steers after you), F-35s (hover on the lift
  fan and fire bursts), Chinooks (drop supply crates), B-2 bombers (fade in and out of stealth while
  carpet-bombing), the SR-71 (rare bonus: crosses the field in under a second, power-up + money bag),
  Bulk Club carts (fling toilet-paper 48-packs) and chicken sandwiches (spray waffle fries; closed on
  Sundays by your PC's clock).
- The cookout and the open road: s'mores (catch fire and flick flaming goo), PB&Js (lob grape jelly),
  Route 66 shields (fast, sharp switchbacks), ranch bottles (squirt a sweeping stream), backyard grills
  (fling racks of ribs) and hot dog carts (park and launch live hot dogs at you).
- The big roster (53 more, defined as data in src/roster.h and run by one generic mover/shooter):
  lumberjacks (spinning hatchets), walking bombs (blow up near you or hurt their neighbours when shot),
  kickboxing kangaroos (hop-kicks and fireballs), riding mowers, garden gnomes, lawn flamingos, mailboxes
  (junk mail fans), jukeboxes (rings of notes), muscle cars, big rigs, corn dogs, donut boxes, popcorn
  buckets, milkshakes, pizza slices, pancake stacks, bowling balls, tumbleweeds, cacti, rattlesnakes,
  armadillos, raccoons, skunks (stink rings), alligators, bison, mosquito and lightning-bug swarms, fire
  hydrants, vending machines, slot machines, Mount Rushmore (laser eyes), scarecrows, tractors, hay bales,
  prize pigs, blue ribbons (bonus), Ferris wheels, roller coaster cars, cotton candy, bucking broncos,
  tornadoes (fling cows), flying cows, electric guitars, banjos, Bigfoot, jackalopes, Mothman, Mars rovers,
  yellow cabs, pigeons, lava lamps, ketchup bottles and toasters. Adding one is a row in roster.h plus a
  sprite function in art.h.
- The State Fair (19 more roster rows): blue-ribbon giant pumpkins (seed fans, money bag), prize
  watermelons (seed rings), prize zucchini, fried butter on a stick (grease lobs), deep-fried sandwich
  cookies, ice cream cones (lob scoops), funnel cakes (powdered-sugar rings), turkey legs, show goats
  (headbutt charge), the Butter Cow (a huge obstacle in its glass case), prize roosters, show sheep, giant
  show rabbits, pick-a-duck ducks (in flocks), the High Striker (rings its bell, fires the puck),
  carousel horses, bumper cars, giant lemonades and the Giant Plush Prize (bonus, like the blue ribbon).
- Working folks (13 more roster rows): firefighters (water jets), lawyers (fans of legal papers), bull
  riders, beat cops (throw donuts), paramedics (heal every hurt enemy near them - shoot them first),
  plumbers (lob plungers), basketball players (jump and shoot), country singers (rings of notes), movie
  stars (autographed stars), G.I.s (rifle bursts), farmers (lob eggs), batters (line drives) and
  quarterbacks (throw live footballs).
- The Bait Shop Pyramid (wave 11+, one at a time): a giant glass megastore mini-boss that slides in along
  the ground, casts fans of fishing lures from its tip and releases largemouth bass that flop at you.
  Bring it down for three money bags and a power-up.
- Obstacles: trash cans (lid pops, garbage flies), CCTV camera poles (fire tracers at you) and traffic lights
  (green rolls in, red stops and fires a volley). They're tough and soak up bullets; ramming one hurts,
  but letting one drift past is free.
- Anything hostile that gets past you costs a feather, so shoot it before it reaches the left edge.
- Tax forms don't hurt you - they AUDIT you (you lose 15% of your cash).
- Feathers are your health. Shoot (or touch) a feather to get one back.
- Kills drop tumbling dollar bills that fly to you. Kill fast for a combo: more cash per kill.
- Shoot the blue star badges for power-ups: Minigun, Spread Shot, Fireworks, Slow-mo, Star Shield,
  Double Cash, Eagle Squad, Freedom Nuke. Golden eagles and blue balloons carry them.
- Between waves the Freedom Store sells upgrades that stack: Rapid Fire, Extended Mag, Speed Loader,
  Extra Barrel, Armor Piercing, Hollow Points, Explosive Rounds, Bald Eagle wingmen,
  Thick Plumage, Cash Magnet, Ricochet, Smart Rounds, Patriot Missiles, Grand Finale, First Aid.
  You start with a sad (but fully automatic) rifle. You will not end with one.
- Funky guns fire on their own, each in its own pattern, and get faster/bigger per level:
  Double Helix (twin shots weaving round each other), Zig-Zag Rounds, Freedom Frisbee (flies out,
  curves back, hits on the way back too), Star Spiral, Orbiting Stars (circle you and grind anything
  close), Pinball Wizard (bounces off every wall), Firecrackers (pop into a ring of sparks),
  Hot Dog Mortar (explosive wieners lobbed in an arc) and Air Raid (bombs rain from the sky).
  More guns: Pump Shotgun (buckshot cone), Six-Shooter (fans six quick shots), Laser Rifle (instant beam
  through everything), Gatling Gun (a sweeping stream), Bazooka (one big boom) and Roman Candle (arcing
  balls of colored fire).
  The store offers at most two funky guns per roll, so the basics keep turning up.

The high score and options are kept in murica.sav next to the exe.


BUILDING
--------
Run build.bat. It finds Visual Studio (or the Build Tools) with vswhere and falls back to g++.
It produces murica.exe and copies it to murica_prebuilt.exe.

- Windows only, C++17, Vulkan 1.3 (vulkan-1.dll is loaded at run time, nothing is linked), Win32 for the
  window, input and audio (waveOut). No external libraries.
- The whole window (the Win 3.1 frame, menus and status panel included) is painted on the CPU into an
  Palette: every finished frame is snapped to goochie's 20-colour palette (main.cpp PALETTE) through a
  15-bit lookup table, so nothing on screen is ever off-palette.
  Frame cap: 2x the monitor refresh (120-288 fps) only while actually playing; store, menus, pause, title
  and game over run at 60, and a background window at 20, so the CPU idles there.
  Captain Murica's picture is 2x pixel art, so the game takes one pixel per 2x2 block (exact 1:1 art, no
  resampling). His keyframes are made only from whole-pixel moves and nearest-pixel turns of the barrel,
  and the death pose is an exact quarter turn, so no frame has blended or invented colours.
  800x560 canvas, copied into a texture and drawn by one shader pass with a NEAREST sampler at a whole-number
  scale (centred, black around it if the window is ever bigger) - pixel perfect, no filtering.
- Low latency: the swapchain prefers MAILBOX, and each frame grabs its swapchain image first and only then
  reads the cursor, so what gets presented always has the newest mouse position.
- Shaders: shaders\*.vert/*.frag. If the Vulkan SDK's glslc is installed, build.bat recompiles them into
  src\spv\*.inc; otherwise the committed SPIR-V is used.
- Captain Murica is goochie's picture (uploads\image.png -> assets\captain.png), turned into
  src\captain_img.inc by tools\img2inc.ps1 on the first build. The game keys out its green, scales it and
  cuts it at the waist to make the keyframes (shooting, reloading, dying).
- Text uses the Determination font (assets\determination.ttf, baked into src\font_determination.inc).
- Every other sprite is clipart drawn from shapes in src\art.h; every sound is synthesised in src\audio.h.

Self test: create an empty file obj\autotest and build. The exe then runs with --shots (plays headless,
writes screenshots and a log to test_results\, including four bot runs for balance) and --vktest
(opens the window off-screen and presents 120 Vulkan frames).
