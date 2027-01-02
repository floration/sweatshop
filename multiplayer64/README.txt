MULTIPLAYER64
=============

An online free-for-all party for up to 8, like Stick Fight. Every round is a new game, in a shuffled order
(each game once before any repeats). The last one standing takes a star, and 9 stars wins the match.
Then the stars reset and a new match starts.
A round ends the instant one player (or nobody) is left alive.
There are no respawns: if you die you watch someone else until the next round. Any damage at all kills you.

The flow: at the start of a match the blue warning screen off an old rental tape (a white M64 plate
with a starred badge, WARNING, and small print that types itself out naming every player in their colour,
in the TV station's own blocky caption lettering, with colour smear, wobbling lines, tracking noise and head-switching hash), then about two seconds of a TV
station: snow, colour bars with READY? flashing to three 1 kHz pips, a blue slate with FIGHT! on the long tone, and
the channel drops out into the first game. It plays off a worn VHS tape on an old set (the tape look is touch-grass's:
smeared late colour, wobbling lines, tearing, dropouts, head-switching noise). When a game ends you get the scoreboard,
the station again, and the next game. Every player has their own colour in the lenses of their gas mask and the trail
they leave, in slot order: red, teal, green, magenta, yellow, blue, orange, purple. The moment you die the lenses go
grey and the glow and trail go out.

Run multiplayer64_prebuilt.exe (Windows 10/11, any GPU with Vulkan 1.3).

THE GAMES
---------
SUDDEN DEATH  30 seconds into a round (F1 panel: "sudden death after s") every game turns nasty. The words
         flash up for two seconds, then the clock stays red:
           MURK       a thunderstorm: ten times the lightning, three drones per player instead of one, driving
                      rain, and a black sky tearing past with sheet lightning going off inside it
           INFINIGIB  the rail gun reloads 4x faster
           SLOPE      giant snowballs roll and hop down the hill faster than anyone can ski, smashing trees and
                      rocks and flattening skiers. A new one every 1.5 s; each rolls for 20 s, then falls apart
           SPIRES     the ground shakes and the spires sink into the lava, some a little faster than others
           FREIGHT    bats hit twice as hard, and a crosswind swings from side to side (it shoves you in the air)
           POP-A-LOT  every balloon is worth double, but they come loose and rise away
           MOONS      the moon shrinks to 0.6 of its size under your feet, so every frisbee comes round sooner,
                      and you throw twice as fast
           PUNCHBOWL  the gloves glow, and knockback is tripled
           HITBOX     the room throbs red and the ramp leaps ahead: faster, thicker, and climbing three times as quickly
           BLACKOUT   red emergency lamps strobe the room, one corner after another, faster and faster
           CANOPY     the void rises (1.6 m/s) and swallows the jungle from the bottom up
           BULLSEYE   the ring falls away from the rim inward (3.2 m/s), and a fall is final
         Capture the flag has no sudden death.
MURK     The dark map of old: rainy wrapping hills with acid pools, lightning, drones and barbed wire.
         Bolt rifle with a thermal scope, a taped-up clay pistol (17 rounds, about 4-5 shots
         a second; the slide kicks, locks back when it's empty, and the magazine is really swapped),
         skis and a grapple, as in murk.
         The map is 256 x 256 m (wrapping); slope's loop is 256 m too. The other games keep 512 m.
         Lightning winds up for 4 s; standing near where it's about to land, your screen washes
         white-teal and fizzes with static, stronger the closer you are and the nearer the hit.
INFINIGIB  Instagib rails in a cube that wraps on all six sides. You see endless copies of the arena,
         and shots carry on through the walls. Fly in six degrees of freedom; one hit kills.
SLOPE    An endless slope that loops (only ever downhill) under murk's frost look: snow, ice crystals,
         billboard pine trees, rocks and kickers. Rocket launchers only, infinite ammo: rockets fly
         straight, carry your own speed and blow up on whatever they touch.
         No flips. Hitting a tree, rock or crystal at speed kills you, but a rocket blows them
         apart (anything within about 4 m of the blast), so you can clear your own line. Trees burst
         into tumbling branches and clumps of snow; blasts throw fast embers and a cloud of powder.
         Boulders are big, and the kickers are steep (20-30 degrees) for real air. Skiers start spread evenly round the whole loop of the slope.
         Real skis on everyone's feet (tinted their colour), white trails in the snow behind them,
         and the skis can't turn more than 70 degrees off downhill, so nobody climbs back up.
SPIRES   Hell: a lava sea under orange-red fog, flames licking off it and embers rising. Skulls with
         glowing eyes and iron spikes up the sides of the spires, and each top is an iron grate over a
         pit of flowing lava.
         Everybody starts on top of their own tall tower, spaced evenly around a ring (2pi/n apart).
         The ring's size is random each round (the gap between towers is 1x to 2.4x the tuned gap),
         and the grenades fly fast and far enough to reach across it.
         Grenade launchers only: grenades go off on whatever they touch, and the blast throws people
         who are just outside it. Everyone has a jetpack (hold space in the air; about 2.4 s of fuel, which
         refills in 1.6 s once you're standing on something), so falling off only kills you if you reach the lava.
FREIGHT  (the train is a ring: run off the back and you're on the front, and you see it go on forever) A short cargo train rolling through a dusty orange desert at 80 km/h: just 5 cars, 4 m wide, open at
         both ends (flatcars, boxcars, tank cars, hoppers; no walled gondolas) at different heights,
         with crates as steps up to the tall ones. Baseball bats only: a swing throws whoever it
         catches along the swing and up, and in the air the slipstream pushes you toward the back.
         Fall off the train and the ground takes you; whoever batted you last gets the kill.
         Telegraph poles, saguaros, rocks and scrub, sleepers and dust all stream past.
POP-A-LOT  A parking lot that repeats forever under a light grey fog: painted stalls, a few parked
         cars, tall street lanterns every 32 m throwing cones of light. 500 balloons float in one big
         cloud right above where everyone starts: white 1 point, red 5, teal 10 (70:30:10), and the
         better ones sit higher (white low, red in the middle, teal up top), plus one shiny sparkly
         gold balloon worth 50 circling over the top of the cloud. Submachine guns,
         fully automatic, 30 rounds a magazine (2.2 s to reload, endless magazines); a bullet goes through every balloon in its path. A bullet
         that hits a player doesn't hurt them, it nudges them back. Nobody dies: the round ends the
         moment the last balloon pops (or the time runs out), and most points takes the star.
         Everyone starts in a tight ring.
MOONS    One cratered moon under the stars (40 m radius for 8 players, smaller for fewer, down to 24 m
         for 2), and everybody starts on it equally far from everybody else. You throw frisbees, one
         every 1.6 s. They never land and never stop: each one flies round the moon for ever, always the
         same circle at the same height (0.7 m) at 24 m/s, straight through whoever it hits, so the air only gets
         fuller, and yours come back for you too. The one defence is to jump over them. Hit standing or
         coming down, you drop dead. Hit on your way up, you're catapulted into orbit and go round the
         moon for the rest of the round. You can hear them whirr, which helps with the ones behind you.
         The sky: a galaxy, a white sun, a huge ringed gas giant and a smaller planet, in one of three sets of
         colours each round (pink and turquoise with a jade giant, gold and aqua with a raspberry one, emerald and
         pink with a blue one). Everybody starts facing the giant. The AFR-32 palette pull is off here too.
PUNCHBOWL  A small island in a pool of glowing green acid, deep purple fog under a deep blue sky.
         It comes in seven sizes, one for each player count (bots included): 10 m radius for 2,
         then 11.2, 12.4, 13.6, 14.8, 16, and 17.2 m for 8. Everyone starts in a tight ring with their backs to each other. Your weapon is a
         boxing glove floating by your shoulder: it flies 13 m out, bending toward your aim as it goes (about 34 degrees at most), knocks whoever it hits a long way (the way it was flying),
         and has to come back before you can punch or block again. Hold block and the glove goes up in
         front of you: punches from the front (50 degrees to either side) don't move you, but from the side or behind they do, and you
         walk slower. No health: only the acid kills, and whoever hit you last gets the kill.
         The AFR-32 palette pull is off here, because that palette has no purple.
HITBOX   A bullet hell in a huge white room: clean panel floor, white fog, and a ring of laser cages with one
         player in each, only the neon edges showing, so everybody can watch everybody. No weapons. Shots come in
         off the walls of your cage, each marked by a short telegraph, and one touch kills. A cage's shots never
         leave it, and you only see your own (or those of whoever you're watching once you're dead).
         A dead player's cage goes grey, and when somebody wins, the balls left in their cage pop into confetti
         (everybody sees that). Every ball is red. Some are aimed, and show a thin line first: straight
         at you, ahead of you where you're running, or at you with the aim freezing a moment before the shot
         (the line goes solid, with a pip). The rest come in patterns: curtains with a gap, low lines to jump,
         fans, combs, a sweeping hose, spirals, closing rings and pinwheels.
         Everybody gets the same patterns at the same moment (only the aimed shots differ, since they aim at
         you), and it keeps getting faster and thicker until nobody can dodge it. Last one alive wins.
BLACKOUT  A sealed concrete room with pillars, short walls and crates, 16 m across for 2 players and 2 m bigger for
         each one more. The lights are on for two seconds, then they go out for good, and only then can anyone
         shoot. Six-shot revolvers, one bullet kills. The only light is muzzle flashes: every shot lights the whole
         room for a moment, with real shadows of the pillars, the crates and the people, and shows everyone where
         you are. Lenses don't glow in here, but a flash shows their colour. Nobody is told where you are, but running can be heard; crouch to go
         quietly. The bots play fair: they only see what a flash lights up, and otherwise go by gunshots and footsteps.
         When it's over the lights come back on. Once you're dead you can see a little in the dark, but only when
         playing with bots: online the dead stay in the dark too, so they can't tip anyone off.
CANOPY   A gloomy jungle with no floor. Everybody starts in the air at the top, spread out evenly, and falls. You
         have a grapple and a rocket launcher (endless rockets, one at a time): hook one of the hundreds of
         horizontal branches, reel in and you climb up onto it, or keep swinging. Below it all is the void: sink
         into it and it swallows you. A rocket close by kills, one a bit further off throws you and snaps your
         rope, and whoever blew you off gets the kill if the void takes you within 8 s. Your own rockets never
         kill you, they only throw you, so they're good for a jump. The only light is glowing fungus,
         fireflies, a little sky through the leaves and the rockets. The map is bigger with 5 players or more.
BULLSEYE A race with no weapons. Everybody starts on a green pad on the rim of a ring of glowing platforms hanging
         in a dark blue void, 84 m out, facing the middle. The first one to stand on the gold disc in the middle
         takes the star. The ring is eight slices: one is laid out at random every round (rings of pads with
         holes, dead ends, at least two ways through at a walking jump, shortcuts you only make at a sprint or
         by your fingertips, and a few pads nobody can reach) and copied to the other seven, so everyone has
         the same run. Every pad is the same blue, the hard and impossible ones too. The thin lines join pads
         that are near each other. Fall and you're put back on your start pad. An edge you reach with your
         feet up to 0.8 m under it pulls you up.

CAPTURE THE FLAG  (menu: "capture the flag < class >", left/right picks your class. Bots only, offline)
         Murk's map, 4 v 4: green (you and three bots) against red (four bots). No instagib here:
         everyone has health, and you respawn 4 s after dying with your team, together in a line at
         the edge of the map where it loops. The two teams start diagonally across from each other, so
         they're not neighbours through the loop.
         The gimmick: the map loops, and every copy of it is a square on a checkerboard. Each copy has a
         flag in its middle, and that flag belongs to one team. The copy you start in holds green's;
         the four copies next to it (over each edge) hold red's, the diagonal ones green's again,
         and so on. So you take red's flag from the middle of a red square and carry it over an edge
         to the middle of a green square, where your own flag must be home, to score. The middles have
         a glowing ring and a beam in the flag's colour so you can find them in the murk. There are
         only two real flags: take red's anywhere and it's gone from every red square. A killed
         carrier drops it; touch your own dropped flag to send it home, touch theirs to pick it up.
         Dropped flags go home on their own after 25 s. First to 3 captures wins; a new match follows.
         Classes (your bot teammates take the three you didn't pick; red has one of each):
           sniper   80 hp. The thermal rifle (100) and throwing knives (80). No pistol, no grapple,
                    no skis. No glowing eyes, and cold in a thermal scope.
           scout    80 hp. Grapple and skis, the old six-shot revolver (100), two lightning grenades:
                    the bolt lands where it hit one second later (666). Lightning doesn't hurt a scout:
                    it charges them for 10 s (top speed 30 u/s), but they fizz in their team's colour.
           soldier  100 hp. MP5, fully automatic (20 a bullet), three frag grenades that go off on
                    whatever they touch, and a jetpack (hold space in the air). The jetpack only starts
                    refilling once you're back on the ground, after a short moment.
           tank     200 hp. Slope's rocket launcher and a rail gun (150, 3 s to recharge). Walks at
                    6 u/s. Space is a leap that flings you high and far: the screen shakes when you
                    land, and whoever you land on dies.
         Rockets, grenades and drones: 200 on a direct hit, otherwise 100 falling to 0 at the edge of
         the blast. Your own blasts hurt you half as much. No friendly fire. Lightning, drones, acid
         and wire are still out there; health creeps back after 4 s without being hurt.
Spawns: in every game but POP-A-LOT and PUNCHBOWL players start as far apart as the map allows, counting the wrap-around
(Murk's map and Infinigib's cube loop, so the spots are a lattice spread over the whole loop, not a ring).
In MURK there's no barbed wire, stakes or acid within 14 m of any start, and nothing solid within 4 m.
In SLOPE each skier's lane is swept clear for 75 m down the hill, and you drop in already doing 14 m/s.
The title screen and lobby: a flat snowfield under black fog, snow falling, and all eight players
on their backs in a ring, heads to the middle, making snow angels at their own speeds.
All eleven games use the same bodies, ragdolls, gibs and blood (in Infinigib the dead float).
The body is a hazmat soldier sculpted in clay: hood, gas mask with two glowing lenses, filter can, tanks,
gauntlets, a torn coat tail, about 8,000 triangles, 4,000 of them in the gas mask. He's animated on twos like claymation (twelve poses to a stride):
walking, running, leaning, jumping, landing, crouching, crawling, breathing, with his hands on what he holds.
Every weapon is sculpted in the same clay, with hands made to fit it, and what should move does: the rifle's
bolt, the pistol's slide, the magazines and the revolver's cylinder.

CONTROLS
--------
Everywhere: esc menu, tab stars, F1 debug panel, F11 fullscreen, F12 screenshot, F4 fps.
Command line: --solo --mode pop-a-lot (or murk, infinigib, slope, spires, freight, moons, punchbowl, hitbox, blackout, canopy, bullseye) plays only that game
with bots; add --auto to let a bot play you, --shotevery 600 to save a .bmp every 600 frames.
In the lobby, the host presses ENTER to start the party.
When you die you get a couple of seconds of datamoshed death cam (riding your ragdoll's head, through a
blood-red gradient), then you spectate. Spectating starts through the other player's eyes; F switches to
a third-person camera you swing round them with the mouse (F again goes back). Left click watches someone else.
HUD: kept bare; text sits in red-orange segment displays: grainy smoked glass with the unlit segments showing behind every
letter, in a thin speckled black plastic frame (the match-intro tape keeps its blue and white, floating labels have no frame).

MURK     wasd move, shift ski (from a standstill it dashes), space jump, c crouch, z prone,
         e grapple (space reels in), left fire, right scope/aim, wheel zoom, r reload, 1 2 q weapon,
         shift in the scope holds your breath, t thermal colours, v scope position.
INFINIGIB  mouse steer, w s forward/back, a d strafe, space / ctrl up/down, q e roll,
         shift boost, left rail gun, right zoom.
SLOPE    mouse aim, a d carve, w tuck, s brake, hold space to wind up a jump and let go to jump,
         left fire (hold to keep firing).
FREIGHT  wasd move, shift run, space jump (again in the air to double jump), left swing the bat.
         No grapple: the crates are the way up onto the tall cars, for the bots too.
POP-A-LOT  wasd move, shift run, space jump, hold left to fire the SMG, r reload.
SPIRES   wasd move, space jump (again in the air to double jump, hold it in the air for the jetpack, wasd steers),
         shift ski, left fire (hold to keep firing). The thin line under the crosshair is the jetpack's fuel.
MOONS    wasd move, shift run, space jump, left throw a frisbee the way you're facing (hold to keep throwing).
         The line under the crosshair is full when the next one's ready. A red wedge round the middle of the screen
         points at a frisbee that's about to go through where you're standing, but only if it's off your screen and
         within 30 m (F1 panel: "warning range m"). It gets bigger and brighter as the frisbee comes.
PUNCHBOWL  wasd move, shift run, space dash the way you're pressing (on the ground or in the air; there's no
         jump), c crouch, left punch, hold right to block (only while the glove is home). Two lines under the
         crosshair: the glove, full when it's home, and the dash, which takes as long as a full punch to come back.
HITBOX   wasd move, shift run, space jump, c crouch. Red wedges round the middle of the screen point at shots
         coming from where you aren't looking.
BLACKOUT  wasd move, shift run, space jump, c crouch, left fire, right aim, r reload. The ticks in the corner are
         your six rounds, blinking while you reload.
CANOPY   wasd move, shift run, space jump, e grapple, space on the rope reels in and climbs onto the branch, left
         fire (hold to keep firing). The line under the crosshair is full when the next rocket's ready.
BULLSEYE wasd move, shift run (x1.535), space jump. Nothing else.
CTF      as murk, plus: 1 / 2 (or q, wheel) the class's two weapons, G grenade, hold space jetpack
         (soldier), space leap (tank), shift ski and e grapple (scout only). N opens the loadout panel
         (a red-orange terminal with the class spinning on a turntable, a blurb, stat bars and its
         weapons): 1-4 / arrows / wheel to browse, click or enter to deploy as it next life.
         F5-F8 also pick the class for your next life (sniper, scout, soldier, tank). The MP5, knives and rockets fire while held.
         A marker on screen always points at what to do next; tab shows the scoreboard.

PLAYING ONLINE
--------------
"host a game" opens UDP port 28564 and puts you in a lobby. Bots fill in too (set how many in settings).
Friends pick "join", type your address and press enter. On the internet, forward UDP 28564 to the host.
"play with bots" goes straight in, offline.
"level select < GAME >" (left/right or click the arrows to pick, enter to start) plays only that game
with bots, round after round, for testing.

DEBUG PANEL (F1)
----------------
A display with every number in the game, in pages: PARTY, MURK, INFINIGIB, SLOPE, SPIRES, FREIGHT, POP-A-LOT, MOONS, PUNCHBOWL, HITBOX, BLACKOUT, CANOPY, BULLSEYE.
Bot testing (PARTY page): "bots hold fire" (1 = bots never shoot, set by the host),
"bot markers" (1 = a diamond in each bot's colour over every live bot, with its distance,
pinned to the screen edge when it's off screen). K kills every live bot (host or solo only).
L jumps the round's clock straight to sudden death (host or solo only).
up/down pick, left/right adjust (shift x10, ctrl x0.1), backspace resets one, F3 resets all,
[ ] or page up/down change the page. The numbers save to multiplayer64_tune.cfg.
Rule numbers (most of them) come from the host and show "(host)" on a client; your own
(turn speed, zoom, copies drawn, bots) are yours. Numbers marked "(next)" apply from the next round.
Backspace resets instead of R, because R reloads in murk.

SETTINGS
--------
settings: name, mouse speed, field of view, volume, bots, bot temper, pixels, fullscreen, vsync, scope button.
visuals:  depth view, gradient map, dither, cell size, contrast, brightness, posterize,
          fog start (clear air before the fog begins), fog distance (%), vertex jitter (PS1 snapping),
          palette pull (how far every colour is pulled toward the AFR-32 palette; bright eye colours
          are left alone), rope beads.

BUILDING
--------
Run build.bat. It finds Visual Studio (Build Tools are enough) with vswhere, falling back to g++,
compiles the shaders with glslc from the Vulkan SDK if one is installed (the SPIR-V is kept in src/spv,
so you don't need it), builds multiplayer64.exe and copies it to multiplayer64_prebuilt.exe.
No libraries: Win32, winsock, waveOut and vulkan-1.dll loaded at runtime. The Vulkan headers are in vkheaders/.
The engine is murk's (src/render.h, scene.h, game.h); src/modes.inl holds the rounds, INFINIGIB and SLOPE
(some comments still use first names: potark is infinigib, skiibal slope, poplot pop-a-lot, panoptik hitbox),
src/fist.inl is PUNCHBOWL, src/cage.inl is HITBOX, src/dark.inl is BLACKOUT, src/jungle.inl is CANOPY, src/ring.inl is BULLSEYE, src/sudden.inl is sudden death (and spires' jetpacks), src/tune.h is the
debug panel's table and src/pose.h is how the soldier moves.
The soldier is sculpted by tools/clay_soldier.py (Blender, no window) into src/clay_soldier.inc, which is committed, so you
only need Blender to change him: make a file obj\clay.req and run build.bat.
The weapons and the hands on them come from tools/clay_weapons.py the same way, into src/clay_weapons.inc; obj\guns.req redoes only those.
Self-tests: if obj\autotest exists, build.bat runs what it lists, a word a line: pose (the soldier in every pose),
guns (every weapon alone, in your hands, being reloaded and in other people's hands, then every grip, the glove and your hands from close up), perf (four games with vsync off, and where each frame's time goes), simcage
(hitbox with bots, no window), cageend (hitbox won early, for the confetti), simdark (blackout with bots, no window),
simmoon, simjungle, simfreight (moons, canopy, freight with bots, no window), simring (bullseye: 15 layouts raced by bots), ring (bullseye from above, close up and in sudden death), void (canopy: the drop, the void taking
you, spectating, sudden death), sky (moons: the planets and galaxy in all three sets of colours), warn (moons: the frisbee warnings), hotgloves (punchbowl in sudden death), hud (the text, at full size), displays (the menu and
six games' HUDs at 1080p), fontdump (every letter and the unlit cell), orbit (moons: being launched, spectating, sudden death),
flashes (a minute of blackout, a picture at every flash), or a game's name (20 s of it with bots, hidden). Pictures end up in obj\sheet_*.png.
The HUD font is an LCD face in two weights (fonts/lcd_normal.ttf, fonts/lcd_bold.ttf; bold for headings), baked into
src/font_lcd_normal.inc and src/font_lcd_bold.inc by build.bat and rasterised sharp at each size the first time it's used
(delete that file to rebake it). The exe is linked in obj/ first, so a copy of the game left running
doesn't stop the build.
