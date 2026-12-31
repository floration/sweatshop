DIVERS
======

A skydiving game in the style of the 32-bit consoles: wobbly snapped vertices, warped affine textures,
dithered 15-bit colour, 240 lines blown up with big square pixels.

Step off a cliff. The rock drops 200 m straight down, then the mountain slopes out, flatter and flatter, until it
glides 1.5 to 1. Track away from the wall, fly down one of the paths cut through the forest or go looking for hidden rings, get
clear of the trees, pull, fly your canopy through the gates and flare onto the target. The first mountain is a
short one of 2250 m, the other eight are 4700 to 7000 m high. All but the last end with a 400 m cliff: that is the room to open the canopy in. Each has eight hidden rings:

  1 PATCHWORK VALLEY   2250 m, pines over the farms, wide paths, light wind
  2 RED WALL           4700 m, an autumn forest under red rock at golden hour
  3 GULL FJORD         5100 m, land on the shore; too far and you swim
  4 WHITE WALL         5500 m, snow on the pines, narrow paths, strong wind
  5 NEON DUSK          6000 m, lanterns in the trees, the city below
  6 BASE CLIFF         6400 m, no gates, a whole mountain range: snow and dwarf pines, green spruce and
                       golden larch, red autumn with birches, then broad trees over the valley. Rocks and peaks stick
                       into the paths, cliff bands drop away under you, and some plateaus are flatter than you can
                       glide, so save height before them (the guide does). In the open woods the trees stand far enough
                       apart to fly between them. About 100 seconds of freefall, points for staying close to the ground
  7 LONG SHELF         6900 m, no gates, and much flatter. Over and over: a cliff drops away, then a shelf that is
                       flatter than you can glide closes in under you and you have to make it over its edge, then a long
                       run almost exactly as steep as your best track. Ravines beside the paths are the other way
                       through a shelf. About 130 seconds of freefall
  8 WHITEOUT           6600 m in deep winter, no gates. Snow is falling and streaks past you as you get fast, and the fog gets
                       thicker the deeper you go, all the way down into the valley. About 110 seconds of freefall
  9 PLUMB LINE         7000 m of sheer granite straight down into a fjord, no gates, made for tricks: over two minutes of
                       freefall. A waterfall comes down on the left. Below the edge is a small meadow with the target; a
                       full track flies far over it. On the right a deep gorge winds away between the wall and a
                       mountain as thin as a blade, with a second meadow and target where it ends

  TIME OF DAY under the list of zones switches all of them between day and night: moonlight, lit windows, lamps around the targets.
  The zones, goals, rings and best scores are the same ones. The diver is lit by where he is: paler in the snow, duller in the city, dark and blue at night.


CAREER
------
  Only PATCHWORK VALLEY is open at first. Every zone has three goals or four (rings, gates, time close to the ground, tricks, landings,
  medals), and any two of them open the next zone. Two in RED WALL also open PLUMB LINE. CAREER in the main menu shows all zones, what is done and what is missing;
  the goals also stand on the screen before you jump. The mountain behind the list is made in the background while you go through it. They are in src\career.h and kept in divers_career.sav.
  The goals with a purple star are trick goals, and harder: a quintuple front flip in PATCHWORK VALLEY, and in RED WALL a quadruple gainer
  and the ring KING OF THE HILL in one jump. PLUMB LINE has two, an 8x backflip and a quintuple standing twist. All the turns have to be in one go, and a sloppy stop doesn't count.
  A jump only counts if you walk away from it. If he dies or crash lands (hits the ground, a tree or a building, or comes down
  too hard) there is no score, no medal, no rings and no goals. A landing in the water counts, but costs points.
  After a jump Space goes again in the same zone. Left / Right picks NEXT ZONE (once it is open) or LEVEL OVERVIEW instead.


THE HIDDEN RINGS
----------------
  Every mountain has eight, each on a way down of its own, so you need several jumps to get them all. Nothing points at them.
    ON THE PATH         two: one straight ahead, one low over another path further down
    OVER THE RIDGE      turn for it the moment you jump and glide well, or you don't clear the saddle
    FAR OUT             far off to one side, takes nearly the best glide he has
    IN THE CANYON       down between two walls (in RED WALL it is called KING OF THE HILL)
    THROUGH THE ARCH    under a natural bridge of rock
    THE TIGHT GAP       between two rock towers
    BETWEEN THE TREES   low in a lane through dense forest
  PLUMB LINE has its own: two STRAIGHT DOWN along the wall, BESIDE THE FALLS, OVER THE FJORD, DOWN THE CORNER, INTO THE GORGE, DEEP IN THE GORGE
  and BEHIND THE BLADE.
  They are gold until you have flown through them once and landed it, then blue. Which ones you have is kept in divers_rings.sav and
  shown in the career. They pay 200 to 800 points and more the faster you go. Missing one costs nothing.

Run divers_prebuilt.exe. Needs Windows 10/11 and a GPU with Vulkan 1.3.


THE EXIT
--------
  He stands on the end of the plank, or on the base cliff right on the rock at the edge.
  Look around him with the mouse, turn him to the path you want with A / D, look where the green spot in the circle is, and click: he jumps. The exit happens while he
  does it. As he crouches and pushes a line shoots across the circle, and as he leaps out another one drops through it. Each
  passes once and takes half of the jump, about half a second. Click each one as it crosses the green; the first sets how he
  pushes off, the second how he lies in the air. One you don't stop runs through to the far side, and that is ugly. The
  target starts near the middle, somewhere else each time, and never sits still: a line counts by where the target is when
  you click it. If the first one was off, he is wobbling, and the target shakes harder for the second.
  On the green is a PERFECT exit: on heading, +200. In
  the yellow ring is a CLEAN one, +100. Anything else he takes with him into the air:
  right or left of the target he turns and rolls that way, above it he tips over backwards, below it he goes over his
  head, and the farther off, the weaker the push and the longer it takes him to get it under control. The wall is right
  behind you, so turn back before you track.


SLICK OR TRACKING SUIT
----------------------
  On the edge, before the click, 1 puts him in the slick (orange) and 2 in the tracking suit (blue). The game remembers it, and
  keeps best scores for each. The slick is the diver as he always was.
  The suit fills with air and carries him: settled he goes as fast across but falls a quarter slower.
                              slick        tracking suit
    across / down, m/s        44 / 40      44 / 30
    glide, at the flattest    1.1          1.5
    first 900 m down          540 m out    840 m out
    box / dive, m/s           55 / 85      49 / 80
  What it costs: he turns about a third slower and rolls and nods a fifth slower, slides through a turn, takes longer to get into the track, and
  can't dive as fast. Push the nose down and most of the extra glide is gone; pull it up level and he stalls like in the slick.
  He holds steadier, and the guide knows what he wears: aggressive lines run lower and stay with the mountain longer.


AERIALS
-------
  Tricks need no mode, you just fly them. Hold the right mouse button to roll up into a tuck, and give a direction with it:
  W front flip, S back flip, A / D or Q / E barrel roll. Rolled up small he spins faster, stretched out he slows down, so
  the whole trick is when you let go: open up a little before he is around and he stops belly down on his heading.
  F flips him over onto his back and home again. In a track that is just half a barrel roll: he stays in the track position, steers the
  same and keeps about nine tenths of his glide, slick or suit (back_track in physics.cfg). It works the same whether you clicked
  into the track or only hold W. Out of the box he lies back with his arms
  and legs out, the way skydivers do. Staying close to the
  ground that way pays more than twice as much.
  CLEAN STOP pays half as much again, a SLOPPY one a quarter, tumbling pays nothing and ends the streak. More turns in one go
  pay more, the same trick over and over pays less.
  The lower you are when you do it the more it pays, up to 5 times, and every trick that is not sloppy counts toward the same
  streak as the rings.
  TRICK EXITS: hold the keys when the first line stops and he does it right off the edge, for as long as you hold them:
    W                  front flip, rolled up
    S                  backflip, rolled up
    Shift + S          gainer: over backward laid out long with his arms wide, while he flies forward
    Shift + A / D      standing twist to the left / right: upright and narrow, around his own length (Shift + W: the way he pushed off)
  In the gainer and the twist he always finishes the turn he is in and stops by himself, belly down (the gainer) or upright and then
  over onto his belly (the twist). Hold on for a second or third turn. Let go too late to stop in time and he goes around once more.
  After a standing twist he catches himself in the box for a moment before he goes into the track.
  The exit game still decides: from an ugly exit there is no clean trick, and a perfect one pays double. It also bends the trick itself:
  head low, a standing twist tips over until he spins head down, a front flip goes around too fast and a gainer or backflip hardly gets around;
  leaning back it is the other way around; off to one side he twists tilted, and flips and gainers go over his shoulder.
  SWOOP: dive steeply for a second or two, then pull the nose up. For about a second the speed carries him almost flat.
  NEAR MISS: a tree or rock within 4 m of him pays, closer pays more.
  DODGE: Z / C throws him about 5 m to the left or right in a second. Then he needs a second before the next one. It spills air:
  he ends up about 7 m lower than without it in the slick, 11 m in the suit, and loses some speed.


THE BALANCING ACT
-----------------
  In the box position you fall straight down, and straight down is rock. Click right after the
  jump: he sweeps his arms back, straightens his legs and tracks. Click again and he is back in the box. Speed takes seconds to build, so start early.
  The slope is always a little steeper than what a good track glides, so you choose: fly flat and get away from it,
  or put the nose down (mouse down) and skim it. Three paths go all the way down; cross paths join them.
  The guide in the middle shows the best angle for the path you are over: the cross is where you point, the diamond is
  where you should. Move the mouse toward the diamond until it sits on the cross and turns green. The words say how many
  degrees are missing. It shows while you track and can be turned off in the options (F1).
  Small diamonds with an arrow are other ways you could track to, left and right of the main one. Blue: from here it
  should go all the way down, if you turn cleanly. Orange: clear for the next few seconds, but you may not outfly what
  comes after. Turn toward one and it becomes the main one.
  PATH STYLE in the options: NORMAL keeps a margin, AGGRESSIVE takes you lower over the ground and along the cliffs.
  Under 32 m over the ground every second is worth points. Trees and ground end the jump.
  A full track glides about 1.1 at best in the slick, less than the 1.5 the slope ends on: you can't stay ahead of it forever.
  Near the end of the path fly flat to get clear, then pull (Space). The canopy takes 4 to 6.5 seconds and 120 to 190 m to open, so pull between 230 and 450 m over
  the ground: past the edge of the last cliff there is room for it. Above 62 m/s (223 km/h) it slams open: line twists, no steering for a few seconds, and a penalty.
  GETTING THE HANDLE: Space doesn't open the canopy right away, he has to reach back and find the handle. Three lines cross the circle one after
  the other, from any side and at any angle. Stop each one while it touches the green target (Space or a click). Miss one and he lets go and
  reaches again with three new lines. Out of a full track the lines are faster and the target is smaller. Every miss and every second makes him
  shakier, until he tumbles, and a canopy that opens then has line twists. A good one takes a good second and 40 to 75 m, so start early.
  Under canopy, fly through the pink gates, then land on the target. They zigzag down, so you have to turn back between them. Hold Space
  to flare 3 to 4 m off the ground (higher with a small canopy): too early and it stalls and drops you, too late and you hit hard.
  SKIP THE LANDING: under the open canopy press Enter, or pick it in the pause menu, and he stands on the target. LANDING in the options (F1) set to
  AUTOMATIC always does it. It pays nothing for gates you haven't flown, the landing, the accuracy or the time, and doesn't count for landing goals.
  The smoke and the windsock at the target show the wind. Coming in under par time earns a bonus.
  Medals: BRONZE, SILVER, GOLD and ACE. Best scores are saved.


THE CANOPY
----------
  Nine sizes, 97 to 260 square feet, picked on the edge with Q / E or the wheel (or in the options, F1). The same man hangs under each, 85 kg with
  his gear, so a big one is slow and lazy and a small one is fast and snappy:
                                    260        170        97
    opens in                        6.4 s      5.1 s      4.0 s
    and loses                       187 m      173 m      157 m
    hands off, m/s                  11         14         18
    glide, hands off                3.2        3.0        2.6
    all the way around, one toggle  10 s       7.5 s      4.9 s
  A / D               pulls that toggle all the way down: a deep, banked turn that costs height
  Shift + A / D       pulls it carefully: a wide, flat turn
  W                   both front risers a little, with Shift all the way: a dive, faster and steeper
  Shift + W + A / D   one front riser: a quick turn straight into a dive. Let go and it swoops out by itself. The faster it goes the less he can hold
  S                   brakes: slower. With A / D he turns from there
  Shift + S (+ A / D) the rear risers (or one): flatter turns that keep the height
  Space               both toggles all the way: the flare. Held for about six seconds the wing falls behind him and stalls; let go and it flies again
  F3 shows what the wing is doing. Nothing sets its speed or how fast it turns (src\canopy.h): eight panels across the span each meet the air on their own, with
  the toggle and risers they hang on, and a man swings on lines under them. The opening is the slider: the cloth fills by the meters of air it goes
  through, slowly at first and all at once at the end. It is drawn with plain boxes until it flies the way it should.


CONTROLS
--------
  Left click               on the edge: jump, then once for each line. In freefall: from the box into the track, and back
  Mouse                    on the edge: the camera, all around him. While tracking or diving: up / down pitches, left / right turns the heading
  Q / E                    on the edge: canopy size (or the wheel). Roll (freefall): tap to carve, hold to go over and tumble, let go to recover
  A / D or Left / Right    turn him (on the edge) / spin (freefall) / that toggle down deep, with Shift carefully (canopy)
  W or Up                  dive (freefall) / front risers, with Shift all the way (canopy). With the track: a steep 45 degree track
  S or Down                spread out and slow down (freefall) / brakes, with Shift the rear risers (canopy)
  Right mouse or Shift     hold to tuck. With W / S a flip, with A / D or Q / E a roll. Let go to open up and stop
  F or wheel button        over onto his back, and back again. A click also takes him home, into the track
  Z / C or side buttons    dodge left / right
  1 / 2                    on the edge: slick / tracking suit
  Space                    reach for the handle, stop each line, and (hold) flare for landing. On the edge the same as a click. After a jump: again
  F1                       options, also in the middle of a jump (it pauses): flight path indicator on / off, path style normal /
                           aggressive, 1 to 3 paths shown, canopy size, landing by hand or automatic, drone cam, physics display, mouse speed, volume, key hints. F1 again goes back
  F3                       show the physics: speeds, forces, body angles, wind, and what the canopy is doing
  Esc or P                 pause menu (resume, restart jump, settings, level overview)
  Enter                    under the open canopy: skip the landing
  R                        retry the zone, after landing or on the results screen
  F11 or Alt+Enter         fullscreen
  Gamepad (XInput)         left stick spin / dive / slow, RT the same as a click, LT slow down, right stick pitch and heading,
                           LB / RB roll, A lines/pull/flare, X tuck (left stick for the direction), Y back flying,
                           press the left / right stick to dodge, D-pad up / down on the edge for slick / tracking suit, B back, Start pause

The mouse is locked to the window during a jump and free in every menu and when you switch away.
SETTINGS has volume, vertex wobble, dither, fullscreen, mouse speed, which way mouse up pitches, the angle guide and KEY HINTS:
the texts that say which key does what. They are off unless you turn them on.
TEXT STYLE (in SETTINGS and in the F1 options) picks the font and what it wears:
  FONT          Drop Zone, Digital Drip, Pixel Cards, Smacky Formula, Smacky Shade, Bitween
  FILL COLOR    game colors (every text keeps its own, so warnings stay red and so on), or one of 24 for everything
  STROKE COLOR  one of 24, or none
  SHADOW X, Y   how far the shadow falls to the right and down, -6 to 6 pixels of the font
  SHADOW SIZE   how much fatter than the letters it is, 0 to 4
  SHADOW COLOR  one of 24, or none
These and the F1 options live in divers.cfg and best scores in divers_cliff.sav, next to the exe.


FREEFALL PHYSICS
----------------
src\physics.h. Only forces move him: gravity, and air resistance against his belly, along his body and from the side,
each with its own area, plus the lift of a tracking body. It all works on the air's speed past him, so wind counts.
Terminal speeds come out of that: about 55 m/s in the box, 39 spread out, 86 head down; a flat track settles at
about 43 m/s across and 40 down. Pitch, roll and yaw are separate from the direction of travel.
He turns as a real body too (src\body.h): the air pushes on his torso, head, arms, thighs and shins where each of them is, and
that twists him. A tap on Q / E carves. Hold it and he goes over: on his side or back his hands and legs barely steer, the
wind swings his legs downwind, drops the nose, tumbles him and leaves him on another heading. Let go and the arch brings him
back belly down in a second or two.
Going into the track takes 0.6 s at terminal speed and up to 2.6 s right after the jump, by how much air there is to hold
him (track_time and track_time_slow in physics.cfg), so he eases over instead of pitching past where you point him. Head down, Q / E rolls him around his own length and he stays in control.
Pulling while tumbling means line twists and a penalty.
Rolled up his weight sits closer together, so the same swing turns him faster: nothing sets the spin, it comes from the throw of his
arms and what the air leaves of it. His way from one position to the next (src\poses.h) sets his size, his weight and his picture
together, and he can turn around anywhere on that way. The numbers are in physics.cfg: tuck_, flip_, twist_, back_, dodge_ and swoop_.
The camera is mounted on his back and rolls and pitches with him. The faster he goes, the wider the lens, the closer he is and
the more exactly it lies the way he lies. In a fast track, from a little before full speed on, it hangs right behind and above him and looks 8 degrees
farther down than he does: he sits at the bottom of the picture, cut off at the thighs, and what he is flying toward is in view over his helmet
(tvHead, tvTilt and tvSize in src\game.h). The picture of him only changes to another view once that one fits clearly better, by 10 degrees
(SPR_HOLD in src\sprites.h), so it doesn't flicker on the border between two. The word hold in obj\autotest counts that. The lens opens up with his speed across, slowly at first and more and more toward full speed: about
76 degrees up and down when the track starts to carry, 90 flat out up high, and the last stretch to 103 only comes flat out close to the ground
(lensFor and lensTick). It swings upright again once the canopy is out.
When you jump, the camera starts exactly where you were looking and swings around behind him, starting and stopping gently. The farther it
has to go the longer it takes, 1.1 to 2.8 seconds (swing in src\game.h). Close to the wall it slides in toward him to stay out of the rock.
It always rattles a little in freefall, more the faster the air goes by.
The window in the corner is a camera drone (src\drone.h). It circles the exit point, hangs over the drop when you jump, dives after
you and then changes places every few seconds: behind, ahead of you looking back, beside, below, above, around. Now and
then it backs about 15 m away for a wide shot and flies back in to a closeup. You can see it fly. While he turns over it goes by his
heading, not his head, and after a crash it stays ahead of him or beside him, never between him and your own view.
When he gets close to the ground, or a second or two before a tight gap, the window switches to the camera on his helmet, with a burst of
TV noise. It sits on an arm in front of his face and looks back at him and up the mountain: a fisheye lens, about 145 degrees across, and the number is his height over the ground (fpvTick in src\game.h, shaders\lens.frag).
Hitting the mountain at an angle throws him off it again: he folds up on the side that took the hit (chest, back, left, right or head), is flung
through the air limbs first and bounces on down the slope, off trees too, until he hits something square or runs out of speed and stays lying
there (src\tumble.h; DIRECT is how square a hit has to be for a splat, 0.62 is 38 degrees to the slope;
once he is tumbling it takes AGAIN, 55 degrees). Falling nearly straight down and faster than 36 m/s he splats too, on anything up to 53 degrees
steep; steeper than that and he bounces off it. R tries again at any time.
Hitting it straight on without a canopy (or with one that opened too late to slow him down) squashes him like the clay he is made of. There are
three ways, by how he hits: flat on his belly, head first or on his back, each one lump of clay that bursts outward and settles, without a shadow of him left on the ground. He stays on the slope the way it
leans, skids a little along it, and leaves a crater in the color of the ground with bits of clay and dirt flying (src\splat.h). All of it moves in
steps of a twelfth of a second like stop motion, only the camera is smooth. In water there is just a splash. The words come up after a second.
His shadow falls on the mountain, the trees and the ground he stands on: the ground shader looks up along the light and checks whether his
sprite, as the light sees it, is in the way, so it is always the pose he is in. It gets sharper and closer the lower he is. On the
edge the light is the sun. In the air the sun would put it behind his back, so there the light comes from over his shoulder and the
shadow runs down the slope beside him, drawn up to twice its size while it is far off. The canopy has one too.
Under the canopy an arrow at the edge of the screen shows which way to turn when the next gate or the target is out of sight.
The first jump writes physics.cfg next to the exe with every number in it (gravity, air density, mass, areas, track force,
speed limits, how fast he changes position and turns, wind...). Take away the # in front of a line to change it; it is read
again at the start of every jump. Delete the file to get everything back.
The tracking suit is the same body under the same forces with 34 other numbers (SUIT in src\physics.h). In physics.cfg those start
with suit_, and any other name works with suit_ in front too. If your physics.cfg is older than the suit you can add such lines yourself.


SPRITE VIEWER (for development)
-------------------------------
Main menu > SPRITE VIEWER (DEV), or F2 on the title screen. The clay diver hangs in the box position over the drop
zone and the camera swings around him; the game shows whichever of the prerendered views is nearest.
  Drag, arrows/WASD, stick  swing the camera
  Wheel, + / -              zoom (at 1.0 one sprite pixel is one game pixel)
  Space                     keep turning
  T                         play all poses, from standing on the edge to the track, then the aerials, and back
  B / N, POSE slider        one pose back / on
  1 2 3 4 5 6               front, his left, back, his right, top, bottom
  Q / E                     previous / next sprite, looked at straight on
  M                         hide the ball of dots (every view, the lit one is in use)
  R                         reset the camera     Esc  back
  H ANGLES, V ANGLES        fewer angles, to see how few will do: drag the sliders, or Z / X and C / V. H is how many
                            views go around him, V how many rows there are. Nothing is rendered again, it only leaves
                            some out: H 12, 6, 4, 3 and V 7, 3 have equal gaps, the rest come close. WORST OFF is the most the camera can be away from a view, in degrees.
                            The setting is remembered in divers.cfg.

There are 12 views around and 7 heights, all 30 degrees apart, so front, back, both sides, eye level, straight above and
straight below are exact. Straight above and below need one view each (the other 11 would be the same picture turned,
and the game turns it itself), which makes 62 sprites for a pose. There are 190 poses: 7 from standing on
the edge through the push to the box, 8 from the box to the track, and 128 for the aerials: tuck, back, flip start, flip catch,
dodge to either side, the reach for the handle, the laid out gainer, the standing twist, and two or three in between for every change from one to another, 25 for being thrown down the mountain, and 22 for hitting the ground
(those have nothing to see from below). That is 11780
sprites, and the standing twist, the gainer and the curl have 240 more each, because he turns too fast there for 30 degree steps: 48 around the line he turns about, from five heights.
The game shows only every 4th of those, 12 to a turn, so spins step like everything else he does (SPR_SPIN_SKIP in src\sprites.h; 1 shows them all)
 (the exit poses are shown lying down here).
Between two of those pictures the line he spins around stays fixed on the screen, and in the standing twist that is the measured middle of his bent body (TWIST_AXIS and TWIST_MID
in src\sprites.h). The word axis in obj\autotest checks it (src\axistests.h).
Each is 128x128 pixels, all share one palette of 255 colors.


The first font is DIVERS' own: "Drop Zone", a hand-drawn chunky stencil face in src/font.h. The other five come from the files in src/fonts:
DigitalDrip (MWalkerNVlasic), PixelCards (GrigoriySviridov), SmackyFormulaOut and SmackyFormulaSha (Zoo977) and bitween 10 A2 (Keisuke Asami, 2001).
They are outlines with nothing inside, so tools/bakefonts.py reads their pixels, fills the letters in and writes src/fonts.inc, which is compiled into the exe:
  blender -b -P tools/bakefonts.py
Text is drawn in window pixels over the finished picture (src/type.h, src/ui.h).


BUILDING
--------
Run build.bat. It finds Visual Studio (or the Build Tools) through vswhere and falls back to g++.
Output: divers.exe, copied to divers_prebuilt.exe on success.
If the Vulkan SDK's glslc is installed, shaders\*.vert/frag are recompiled into src\spv\*.inc
(embedded SPIR-V); otherwise the committed .inc files are used. Vulkan headers are vendored in
vkheaders\. No other libraries: vulkan-1.dll and XInput are loaded at runtime, sound goes through
winmm, and every sound is synthesised at startup.

Developer self-test: create an empty file obj\autotest and build.bat runs "divers.exe --shots",
which has a bot jump every zone through the real game loop, logs its scores and writes screenshots
to test_results\.

Clay art: tools\clay_diver.py (with clay_box.py, the poses, clay_aero.py, the ones for the aerials, clay_hurl.py, being thrown down the mountain, clay_splat.py, hitting the ground, and clay_sprites.py, the pictures) sculpts and renders the
diver with Blender (not needed to build).
  blender -b -P tools/clay_diver.py -- sculpt:boxbody,boxshoes,boxhead,boxhand     the clay of all 15 poses (frames:0,7 for some)
  blender -b -P tools/clay_diver.py -- draft strip                                 a quick look at them
  blender -b -P tools/clay_diver.py -- sprites fresh pack                          the views into obj\pack.raw, sheets into renders\
  blender -b -P tools/clay_diver.py -- spin pack                                   the fine steps around the standing twist
  blender -b -P tools/clay_diver.py -- sculpt:aero aerocheck aerostrips draft      the aerials: clay, what runs into what, every change
  blender -b -P tools/clay_diver.py -- splat draft                                 hitting the ground (clay_splat.py), splatclose: up close
The next build.bat packs obj\pack.raw into src\sprites.bin (tools\sprpack.cpp, format in src\sprcodec.h), and that goes into the exe.

Source: src\main.cpp (window, input, loop), game.h (the jump, scoring, HUD, menus, bot, sprite viewer), physics.h (freefall numbers), body.h (the falling body), poses.h (his positions and the ways between them),
sprites.h (picks and draws the clay diver's views), sprites_box.inc and sprites.bin (the views themselves), aerotests.h (the self test of the aerials), splat.h (hitting the ground: the crater and what flies), splattests.h (its self test), tumble.h (bouncing down the mountain), tumbletests.h (its self test: the word tumble in obj\autotest), turntests.h (self test of the camera's swing after the jump: put the word turn in obj\autotest), dronetests.h (the drone and the helmet camera: drone, fish), ringtests.h (the rings and the gates: ring, ringpick24, ringseed2, gate), pull.inc (getting the handle), canopy.h (how the canopy flies), fly.inc (his hands, the gates, the landing and the bot under it), canopytests.h (the words canopyb for the numbers, canopyn for flights in every zone and size, canopyp for pictures), stunttests.h (trick goals, bad exits, dodge, handle: stunt, stuntk picks a RED WALL where both trick goal parts can be done), world.h (the nine mountains, their paths and forests, and nightOf, what night does to them), sheer.inc (PLUMB LINE), sheertests.h (the words sheer and night), route.h (finds the flight paths the indicator shows), render.h (Vulkan), mesh.h, ui.h, font.h, type.h and fonts.inc (the fonts), fonttests.h (their self test: the word font in obj\autotest), career.h (the goals), careertests.h (their self test and the sound's: the word career, and load for the loading in the background), audio.h (keeps 70 ms of sound ready, more if that ever gets tight; divers.log says at the end if it ran dry).
