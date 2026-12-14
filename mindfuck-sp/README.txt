MINDFUCK
A single-player island mystery. Fog, synth drones, raw concrete. Raw Win32 + Vulkan 1.3 in C++, no libraries.
Same clothes as murk: 270-line chunky pixels, murk's fog and crushed colour, the Determination HUD font.

You are the relief operator for Station THALASSA, a research station on a small island. The boat drops you
at the pier at 18:00 and leaves. The previous shift stopped answering on the 14th. Read what they left lying
around, find the ways down, and find out what the station is broadcasting.

THE ISLAND
The coastline is traced from an aerial map. Where the villa, pools, tennis court and gazebo stood there is now:
  LAB 1           brutalist admin block on the north point, cooling pond, gatehouse, antenna mast
  HANGAR 2        corrugated shed on the neck, workshops, fuel tanks, the helipad
  radio shack     and its 34 m mast (press e on the receiver)
  W-2             water tank on the central hill
  transformer yard   chain-link, three transformers, two pylons
  pumphouse       settling tank and a silo on the west point
  observatory     blockhouse under a radome, south-west
  beacon          22 m tower on the south-east tip
Hidden ways down (nothing marks them):
  a manhole behind a transformer in the yard, a storm-drain culvert in the rocks of the south shore,
  and the observatory's service lift (it wants a level-2 card).
Under the island: B1, a 1980s brutalist service level (assembly hall, dormitory, control room, generator hall),
and further down B4, a studio that is still on air.

THE FIGURE
Something tall stands in the fog sometimes. It only moves while you are not looking at it.
Hold your eyes on it and it goes away. Let it reach you and you lose time.

THE LANDING (second option in the main menu)
A separate scenario built from scratch. You start on a sandbank with the sea at your back (you can't go in the
water) between two 30 m cliffs. Concrete stairs zig-zag up the back wall in five flights,
each one set further back into the cliff than the one below, solid concrete all the way down. At the top there is
one path; the jungle either side is low-poly trees in front of a painted backdrop, and you can't go into it.
Before the clearing, a small concrete hut (W-7) sits on the left with its back in the trees: press e at its
door to go in or out.
Things you can pick up or read (notes you haven't read, cards, the pistol, the key) glint: a small twinkling
star you can catch from about 14 m that grows brighter and bigger as you get close. Walls and terrain hide it.
At the mouth of the clearing a zombie stands with its back to you. It has three ranges (turn them on as circles on the ground in the F1 debug menu):
  pale, dotted (22 m): noise. Running inside it wakes it. This is also how far a distraction carries.
  yellow, dashed (12 m): hearing. Walking inside it wakes it. Sneaking doesn't.
  red (5 m): smell. Inside it, even sneaking wakes it.
It also notices you if you walk in front of it. Once it's after you it's faster than walking, slower than
running. Lose it by getting inside the hut or far enough away. If it catches you, you're back at the top of the stairs.
It stands right in the narrow mouth of the clearing: there is no sneaking past it.
On the crates in the clearing there is a pistol. It holds 12 rounds but is found with only 3 in it. Left click fires (E still uses things).
Only a head shot puts it down; a body shot just staggers it and wakes it. The shot is loud: anything
within 45 m turns around. Watch the dark behind it the moment it drops.
A small spider hangs from a branch over the path, about halfway to the clearing. The F1 debug menu can circle it
on the HUD (pinned to the screen edge with a pointer when it's out of view). Shoot it and it drops a
key onto the path; pick it up with e. It is far enough from the zombie that the shot doesn't wake it,
as long as you fire from this side of it.

The monsters are the uploaded PSX killer and monster models (rigged, low-poly). The zombie is Character_Monster_05:
it sways where it stands, hunches and reaches for you when it hunts, and pitches forward face-down when it dies. Its eyes glow: white while it waits, red once it's after you, smearing a short trail
when it moves. The closer it is, the harder the picture shakes.
The other thirteen (Killer to Killer_07, Monster to Monster_04) stand on the track behind the clearing's gate,
not moving, every one of them turned to face you wherever you are.
(The FBX files point at textures that weren't uploaded, so for now each is dressed by body part: skin,
top, trousers, shoes. Drop Character_Killer_XX.png into assets\killers, delete src\killers.inc and build to use them.)
The hut has a note on the table: his last page, written before he turned. The terminal next to it is dead
without the right access card. The zombie drops his card (W7-114) when it goes down. With it the terminal lets you:
  read the log    (the breaches at Sector 2, and what happened to him)
  open the gate   (the shut gate on the far side of the clearing; beyond it a track to a sealed bunker door)
  save            (writes mindfuck.sav next to the exe; "load the save" appears in the main menu)
Saving only happens at computers, and only with the card that computer accepts.

THE PISTOL
The pistol is a 2D sprite, like the old shooters: the uploaded Glock 17 model was posed, animated and
rendered offline, frame by frame, and baked into the exe. No hands: just the gun, small in the bottom right corner, turned well
in so you see the back of the slide, the rear sight and its left side.
  idle, fire (flash, slide back, the case flies out), last round (the slide locks back and stays back),
  dry fire, reload (r: the mag drops out, a fresh one rises into the grip, the slide racks), draw
Without the pistol nothing is in your hands and nothing is on screen.
The sprites get the same colour grade as the scene (mono, blood) and sit darker in the hut.

COLOUR
By default the game is mono, and goes to blood red while something is after you (the zombie hunting
you, or the figure being out on the island). Settings > colour still offers the other palettes and full colour.

KEYS
wasd walk, shift run, ctrl / c sneak, mouse look (no jumping)
(speeds: sneak 1.2 m/s, walk 5.6 m/s (the old run speed), run 8 m/s)
e use / read     left click fire (with the pistol; without it, it uses things like e)
r reload     f torch     tab journal (every note you've read)
esc menu     f11 window / fullscreen     f12 screenshot
f1           debug menu: show the zombie's hearing / smell ranges, reveal the spider (both off by default),
             give me the gun (full magazine), refill the magazine
Settings: mouse speed, field of view, volume, pixels (coarse / normal / fine), fullscreen, vsync, invert mouse,
colour (mono / blood (default), night vision, sepia, blood, cold, mono, full colour), posterize, dither.

There are two endings.

BUILD
build.bat compiles mindfuck-sp.exe with Visual C++ (found with vswhere) or g++, and copies it to mindfuck-sp_prebuilt.exe.
If the Vulkan SDK's glslc is installed the shaders in shaders\ are recompiled into src\spv\*.inc; without it the
committed .inc files are used. The HUD font is baked in as src\font_determination.inc (from assets\determination.ttf, drawn at its 12px base size, where its pixels land on whole pixels).
vkheaders\ is Khronos' own declaration of the Vulkan API (Apache 2.0 / MIT).
The hand sprites are src\sprites.inc, made by tools\bake.cpp (its own FBX, glTF/GLB, PNG and inflate readers,
skinning, two-bone IK and a software rasterizer) from assets\hands (copied from uploads\). build.bat only runs the
baker when src\sprites.inc or src\killers.inc is missing or obj\rebake exists; it writes contact sheets to test_results\hands_*.png.
The killers are src\killers.inc, baked by the same tool from assets\killers\*.fbx: each bone, and every triangle with
the bone it follows (rigid, PSX-style skinning); the game poses the bones itself and smooth-shades them
(corners at the same spot share a normal, averaged from the posed faces every frame).
mindfuck-sp.exe --shots renders test pictures into test_results\ (build.bat does this when obj\autotest exists).

SOURCE
world.h   the island (coastline, terrain, buildings, plants), B1 / B4 from character maps, and the landing
game.h    you, the notes, the figure, the endings          audio.h  synthesised sound and the live synth score
render.h  Vulkan                                           main.cpp window, menu, HUD, journal, hand sprites
tools\bake.cpp  the offline hand / pistol sprite baker
