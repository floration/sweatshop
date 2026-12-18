re - a PS1 survival-horror rendering engine + scene maker
=========================================================

Video filter (O in play, on by default): the whole frame - the 3D and the HUD / text alike - goes through a
composite-video pass at the end: luma softened over ~2 pixels, colour smeared wider (chroma bleed), a touch of
vertical blur, then back to the GPU's 15-bit colour with its 4x4 ordered dither. O turns it off for a sharp picture.

Windows have a pane of glass in a colour you pick (editor: "glass colour" presets - grey-blue, clear, green, amber,
red, frosted, black - or the r g b fields; "glass" toggles it off for an open hole; in the file: glass r g b /
noglass). The pane is drawn live, half see-through over the baked view. Shine the flashlight on it and the glass
lights up where the beam lands, a few smeared streaks catch the light, and the torch itself shows as a bright
reflected hot spot (mirrored through the pane toward your eye).

The yard (floor "yard"): through the steel door on the storage room's east wall. 80 m of mud between nine-metre
concrete slabs, open to the rain, with a watchtower past the far end. Its searchlight and laser dot sweep at random;
come within 54 m and the laser locks onto your chest, at 40 m a siren warns you off, at 28 m it fires - one shot
kills. Back off and it lets go. Rooms get "roof: open night sky" in the editor (sky in the file): no ceiling, a
cloudy night sky in the bake, rain on screen. A light can be made a "watchtower searchlight" (sentry in the file)
with its aim / siren / fire distances; the editor draws the three rings when it's selected. Materials mud and slab.
While it isn't locked on, a searchlight can be kept to one camera's zone ("sweeps" in its panel, "scan <camera>" in the
file): the yard's tower only sweeps yardB, then swings onto you once it locks on.
Point the flashlight at the fixed camera and it flares the lens: a white star with streaks where the torch is, ghost
rings and the view washed out, stronger the more squarely and closely you aim it (not through walls).
Only the room you're in is live: rooms joined by open doorways count as one place, a transition door or stairs
separate two. Enemies elsewhere don't move and aren't drawn (and can't cross a transition door), and the items and
realtime geometry of other rooms are skipped.
The searchlight's beam is a cone from the lamp to the ground drawn with front faces only (no back faces doubling up),
each face brighter the more squarely it faces you and fading at the silhouette; cut cleanly at the lens. Where it lands
there is no decal: the searchlight is a real spot light lit exactly like the flashlight (per vertex on the world mesh,
shadow ray per vertex, added over the baked picture), so the mud, walls and boxes light up and you light up in it too. The cone itself can be limited to some cameras
(light panel "cone shown in cameras", saved as cones "yardA yardB"); the light it casts shows from every camera.
Baked depth only reaches 65 m, so anything live further away than that (the tower's laser seen from yardA) is
never hidden by it - that used to cut the laser off from its lamp.

Dying: the game drops into slow motion while you go down (about 3.3 s), fades to black (about 4 s in), then the death screen: the world is
switched off, only the figures are drawn, and the camera circles your body as the blood spreads under it, with
YOU JUST DIED running blood down the screen. Enter tries again from the last door you came through.
The siren and the rifle shot are synthesized at start-up and played with PlaySound (winmm).

Fonts: the editor uses Determination; everything in play (HUD, speech, notes) uses the typewriter font
atwriter.ttf (assets\, baked into the exe; characters it lacks come from Determination).

Run re_prebuilt.exe. It opens the default scene (a placeholder wing with two floors until real floor plans arrive).
Every new build, on its first launch, writes a fresh copy of the default scene to scenes\scene<n+1>.scn and
opens that, so you always start from the current default; your older scene files are left alone. Launching the
same build again reopens that same scene with your edits (scenes\build.txt remembers it; the window title shows
the file). Baked pictures that still match are reused from the other scenes' bake folders instead of rebaking.
Drag a .scn onto the window (or pass it on the command line) to open another one. scenes\sample.scn is the
default itself (it is built into the exe) - don't edit that one, send changes as a diff ("Copy changes").
Other scenes: re_prebuilt.exe path\to\scene.scn, drag a .scn onto the window, or ctrl+O.
re_prebuilt.exe --play starts straight in the test mode. Architecture and roadmap: DESIGN.md.

WORKFLOW
  1. Pick a floor (Floor dropdown, top left; "+ new floor" adds one above). ctrl+I loads a floor-plan image
     for it; with nothing selected, set its px/m and x z offset in the property list.
  2. Draw rooms with the Room tool, put doors / windows on walls, drop boxes, lights, cameras and the spawn.
     Select anything to move, rotate, rename, recolour and describe it in the property list.
     Every number has its own box (position x / y / z, size w / d / h, rotation, colour r / g / b, door
     centre / width / ends, light radius / power, camera position and aim, fov...). Click a box to type,
     or hover it and roll the mouse wheel: shift = 10x steps, ctrl = 0.1x. A burst of scrolling on one box
     is a single undo step. Rooms get position and size too (moves / stretches the whole outline).
  3. Cameras: aim them, draw their switch zones (Z). The panel previews through the PS1 pipeline.
  4. B bakes every stale camera into bake_<scene>\<camera>.rbg (+ a .png): 320x240, 15-bit, MDEC-style.
  5. Enter walks it. Walk into a transition door (or press E facing it) for the door-opening scene.
  6. "Copy changes" (ctrl+C) copies only what you changed since this run of the exe started (first time each scene file was opened; F5, automatic reloads
     and saves don't reset it - restart the exe to start a fresh list)
     and saves <scene>_changes.txt: one line per changed thing, "~" changed, "+" new, "-" deleted, "=" the
     old name of something renamed (paint as compact hex rows). Paste it (or drop the .txt if it says it's too
     long) in Discord and the scene gets updated from it. Shift+click / ctrl+shift+C copies the whole scene
     instead (<scene>_share.txt). "Paste" (ctrl+V) takes either a whole scene or a changes list.

EDITOR
  Tools (toolbar or keys): 1 Select  2 Room  3 Door  4 Window  5 Box  6 Light  7 Camera  8 Spawn  9 Zombie  0 Paint  P Prop
  PROPS (P): a picker opens on the left with every model in the models\ folder, grouped by category (click a
  category to open it, wheel scrolls). Click a model, then click the map to place it (shift keeps placing).
  Q/E turns it, PgUp/PgDn (or the side view) lifts it onto a desk or a wall. In the property list a prop has
  model (wheel / click cycles through the folder) and scale instead of size and material; its size follows the
  model. Props are baked into the backgrounds with their own textures and drawn in the real-time mesh as
  8-bit textured polygons (128x128 per texture, PS1 style). A missing model shows as a small pink box.
  Scene line: prop <name> <model.glb> f <floor> x z yaw <deg> y <base> scale <s> [look "line"] [desc]

ASSETS (models\ and textures\ next to the exe)
  Models and textures goochie provides are NOT built into the exe - they are read at run time from the models\
  and textures\ folders beside re_prebuilt.exe, laid out like in the asset zips. Models are glTF binary (.glb);
  their textures are usually inside the .glb, otherwise they're looked up in textures\. The build unpacks any
  split zip in uploads\ (name.zip.001, .002 ...) and copies its models\ / textures\ folders next to the exe.
  Both folders are git-ignored (the zips in uploads\ are the source), so keep them beside the exe you play.
  VERTEX PAINT (0): the camera view switches to an unlit paint view. Drag on any surface in it (or on the map
  for floors and tops) to paint; shift+drag cleans back to plain, alt+click picks up a colour, [ ] brush size.
  The panel has presets (grime, soot, blood, moss, rust, damp, warm/cold glow), colour (1 1 1 = unchanged,
  up to 2 = brighter), radius, strength and "wipe this floor". Paint lives on a 25 cm lattice in the scene
  file, tints the real-time mesh's vertex colours at once, and goes into the backgrounds on the next bake (B).
  Zombies are red circles on the map (the line shows which way they face): drag to move, Q/E to turn,
  "shots to kill" in the panel. "speed (all <type>s)" is a multiplier shared by every enemy of that type
  (guard, clerk, drifter, janitor, crawler, worm): change it on one and they all change. Saved as "speed <type> <x>" lines. "turning (all <type>s)" works the
  same way for how fast they come round to face you (saved as "turn <type> <x>"; the crawler starts at x2.5). The sample scene's crawler speed is x5 (its top setting: about 5.75 m/s, faster than
  you can run).
  Stun: enemies aren't knocked back by every hit. Each one has a hidden stun bar: a hit adds the weapon's stun value
  (pistol: 1), the bar drains over time, and when it fills the enemy is stunned (the knock-back), the bar empties and
  a new threshold is rolled. "stun (all <type>s)" sets the threshold range min..max (rolled per spawn and after each
  stun) and the drain per second; saved as "stun <type> <min> <max> <drain>". Defaults: clerk/drifter 1-3, drain .5;
  guard/janitor 2-4, .6; crawler 3-5, .7; worm 2-4, .5.
  Awareness: each enemy has three rings, drawn on the map (faint dotted for all, solid for the selected one) and set
  in "aware rings (m)": red "always" - step inside and it notices you whatever you do; orange "run" - you may walk
  but running or a loud noise gives you away; yellow "loud" - move freely but a loud noise (a gunshot) still does.
  Defaults 3 / 7 / 14 m, saved as "aware a b c" on the enemy line. Noises go through one makeNoise(place, level)
  call (running = NOISE_STEP, guns = NOISE_LOUD) so distraction items like firecrackers can plug in later.
  They show up idle in the camera preview but aren't baked into backgrounds.
     Room: drag a rectangle. On empty floor it is a new room; dragged over a room it merges into that room's
           outline (into the one it overlaps most, and is cut out of any other room it touches, keeping the wall
           gap), so overlapping drags build L, U and S shaped hallways. Ctrl+drag cuts the rectangle out of rooms
           instead. Corners snap to 10 cm and line up with other rooms' walls (alt = free), shift keeps the tool.
           Or click instead of dragging to place corners one by one: click the first corner, Enter or right
           click to close. Door/Window: click a wall, or drag along it for the width; between
           two rooms it sits in the gap and cuts both walls. Shift keeps a tool after placing.
  Select: click an object, drag to move it (a room carries its doors, boxes, lights, cameras along).
     SIDE VIEW (bottom right of the map, V toggles, "turn" flips north/east): an elevation of the selected
     thing's room. Drag boxes, lights, camera bodies and aim points up and down in it; drag a door's top or
     a window's sill/top (middle moves the whole window); drag a room's ceiling line to change its height.
     Snaps to 5 cm, alt = free, the height shows next to the mouse.
     Drag any room's edge (it lights up yellow under the mouse) to push that wall in or out: the walls either
     side stretch, doors on it come along, and it snaps one wall gap from a facing neighbour or flush with a
     parallel wall (alt = free). Drag a room's white corner dots to reshape it, a door's end squares to resize it, a camera's ring to aim.
     Q / E rotate 15 degrees (shift: 1)   arrows nudge 5 cm (shift: 50 cm)   Del / Backspace delete   ctrl+D duplicate
     shift+click adds an object to the selection (or drops it); Del, Backspace or the panel's "delete" button removes
     everything selected at once, ctrl+Z brings it all back
     F2 rename   click a field to type (Enter sets, Tab next, Esc cancels)   blue < > fields: click to cycle
  Wall gap: neighbouring rooms always keep the same gap (= wall thickness, 0.3 m by default; "wall gap" in the
     floor properties). New corners snap onto the dashed blue guide one wall thickness outside nearby rooms,
     finished rooms get their corners corrected, and dragged rooms settle at the gap. ctrl+T tidies every room
     to the current gap. Alt turns snapping off.
  Doors: click one (or near it) to select; drag it to slide along its wall or onto another wall; drag its end
     squares to resize it along the wall; arrows nudge it along the wall.
     Q / E (or the "swing" field) set which end the hinge is on (A / B, labelled on the selected door) and
     which room it opens into; the map arc shows it, and the door-opening scene pushes or pulls the door and
     puts the hinge on the correct side for whichever way you walk through. "auto" = hinged left, pushed open.
  Door types: "transition door" (closed, plays the door scene) or "open doorway". "link to door" names
     another door, on any floor: going through puts you at that door (that's how stairs work).
  Floors: ctrl+N new floor   ctrl+PgUp/PgDn change floor   a floor's elevation moves its lights and cameras too.
  Room window: R or the Room view button. Orbits the selected room in real time (drag, wheel) and
     lists its doors, objects, lights and cameras.
  Cameras: Tab next   Z draw zone   X clear zone   Backspace remove a zone point   [ ] or ctrl+wheel fov
     PgUp/PgDn height   Home/End aim height (shift = fine). A camera with no zone takes over when it
     can see the player.
  Lights: +/- radius   ctrl +/- power   PgUp/PgDn height.  C / L / G place a camera / light / spawn at the mouse.
  B bake stale   shift+B all   ctrl+B selected camera   space live/baked preview   W walk mask   I plan   F fit
  ctrl+Z undo   ctrl+Y redo   ctrl+S save   F5 reload   ctrl+O open   right/middle drag pan   wheel zoom
  Enter play from the spawn   shift+Enter play from the mouse

TEST MODE (30 fps, like the original hardware games)
  arrows / WASD  tank controls    shift  run    space or right mouse  aim    left click, ctrl or F (while aiming)  fire
  E  facing a door: go through it
  F  flashlight on/off. The sample scene is night now (moonlight through the windows, a dying tube, a desk
  lamp). The flashlight is a spot light from your chest: it lights the world mesh's vertices (with a shadow
  ray each), and over a pre-rendered background those lit, textured polygons are added on top, depth-tested
  against the background's depth so pillars and crates still hide what is behind them. Zombies in the beam
  get lit too. In real-time mode (R) the same light goes straight into the vertex colours.
  Distance fog: each room can have its own (room panel: "fog: own", start / end in metres, colour); rooms
  without it use the scene default (floor panel with nothing selected). The live figures get it per vertex
  like the PS1's depth cue, and the baked picture gets the exact same curve per pixel from a depth map of
  its camera, so a zombie walking into the dark fades with the walls around it. It eases over when you walk
  between rooms and never needs a rebake. The corridor in the sample has black fog from 2.5 to 10 m.
  The flashlight pushes the fog back inside its cone (walls, floor, figures, blood alike): the clearing
  trails the beam slightly and fades in and out with the switch, so the fog drifts away from the light.
  Zombies: one waits behind the hall counter. It wakes when it sees you, when you get close, or at a
  gunshot, then shambles over and bites (25 damage, 4 bites kill). Four kinds, each with its own build and a
  256-colour 256x128 atlas (8-bit CLUT pages at VRAM x320/x448). The sheets are made like the photo-sourced
  texture sheets of late-90s PS1 horror (src/zphoto.h): realistic albedo (pores, blotches, veins, stubble, weave,
  grime, wet and dried blood) over a relief (brow, sockets, nose, lips, fingers, cloth folds, pockets, buttons),
  lit once with baked shading, cavity darkening and wet highlights, rendered at 3x, averaged down and median-cut
  to the CLUT - no pixel art; the low-fi look comes from the resolution, CLUT, dithering and filters.
  test_results/zombie_sheets.png shows the four sheets.
  Body shape (player and zombies): built after the proportions of a late-90s PS1 survival-horror character model -
  every part is a loft of rounded 8-sided rings instead of a box: a chest that tapers from sloped shoulders to the
  waist with pecs in front and shoulder blades behind, hips and seat, upper arms, forearms with a swell, flat hands,
  thighs, knees, calves, and shoes lofted heel to toe. Textures wrap round each part in sectors (chest front, sides,
  back; limbs front and back mirrored). Every part reaches past its joint into the next one (a rounded, 80%-wide extra
  ring, 2-5 cm long) and every end is capped, the zombies' necks too, so bending a knee, elbow, hip or neck never
  opens a gap (test_results/joints_run_side.png / joints_run_front.png). test_results/player_stage.png and zombie_lineup.png show them. guard (bulky, short-sleeved uniform, brass
  badge, forehead wound), clerk (shirt and striped tie, rolled cuffs, one eye gone), drifter (thin, open mottled
  jacket over bare ribs, bald) and janitor (coverall with a name patch, rubber boots, receding hair). Zombies have a
  rounded 12-sided head with a jaw and nose, the face wrapped round it. An enemy line takes "kind guard|clerk|
  drifter|janitor"; plain "zombie" takes turns. The editor's enemy panel cycles the look.
  The crawler ("kind crawler", src/crawler.h, waiting in the yard): a bare skeleton torso and oversized skull on four
  long jointed spider legs, walking on two full bony hands, a heart of glowing red veins behind the breastbone. Rigid
  textured boxes and two lathed meshes (skull, heart) on one 8-bit atlas (VRAM x320 y256), posed procedurally: a
  tripod gait with 2-bone IK to every foot, a chattering jaw, a rear-up-and-slam attack (40 damage, longer reach),
  and a collapse when it dies. Its eyes burn red deep in the sockets, each dragging a short glowing trail as the
  skull moves; when it dies they flicker and go out, trails and all (the heart's glow fades too, and over two seconds the heart and its veins go grey - stepped greyer CLUTs on its atlas,
  the bone keeps its colour). It scuttles twice as fast as a zombie. When something is in the way (pillars, boxes,
  counters, props, walls) it paths around it over the walk mask instead of pushing into it.
  The bone worm ("kind worm", src/worm.h, further down the yard by the rubble): a 4.2 m worm of overlapping bony
  plates, the front end reared into an arch with a human skull hanging off the top, a beard of red root-like tendrils
  under the neck and rows of short legs along the belly that ripple like a centipede's. A procedural spine (26 nodes)
  slithers: a side-to-side wave runs down the body as it moves, a hump rolls along its back, and it sways idly when
  still. It slithers in to about 4 m and keeps its distance; when it can see you within 6.5 m it rears back and sprays
  a stream of green bile (arcing gobs, a little wild). A gob that reaches you costs 8 health and POISONS you: for 30 s
  you lose 1 health every 1.2 s, the condition reads POISON in purple and the ECG trace turns purple (same animation,
  still following your health). More bile restarts the 30 s. Poison wears off by itself and never takes your last
  point of health. Shot dead it collapses over 1.1 s and then lies completely still. Its eyes burn orange-red like the crawler's (same glow, same trails, same dying flicker); it uses its own 8-bit atlas (VRAM x448 y256). Speed and turning come from the
  editor's per-type settings like the others.
  Both monsters wear StarkCrafts' PSX bone skull (goochie's uploads\PSX_BoneSkull_byStarkCrafts.zip): build.bat
  unpacks the zip and puts models\PSX_BoneSkull.obj, .mtl and BoneSkull_128px.png next to the exe (or drop those three
  in models\ yourself), read at run time like the props, never embedded. The model loader reads Wavefront .obj as well
  as .glb now. An .obj's texture is the mtl's map_Kd found by file name beside the model; when the mtl points at some
  other PC's disk (this one says C:/Users/stark/Downloads/Head (2).png) it takes the image beside the model whose name
  shares the most with the model's (BoneSkull_128px.png for PSX_BoneSkull.obj). re_log.txt says which it used.
  The crawler's bones (and the worm's legs) take their colour from the skull: its texture is averaged over the texels the
  model uses, and the bone is painted in that tone, smooth like the skull (soft blotches, no brown stains, cracks or pores). It is scaled to each head, its colour
  texture resampled into the monster's atlas, and it brings its own jaw. Without the file they fall back to the old
  lathed skull with the box jaw. Aiming turns you toward the nearest
  zombie you can see; 5 handgun hits put it down. Condition (STABLE/INJURED/CRITICAL, green/orange/red) is top right with a
  sweeping ECG under it - every point of damage makes it more violent (faster, taller
  spikes punching out of the box, noise, skipped and ectopic beats, fibrillation bursts, the monitor
  jolting and the label flashing on each beat near death); when you die it turns blue, the label reads DEAD and the trace is a plain flatline; when you
  die, Enter starts again from the spawn.
  FIRST PERSON: Q, anywhere. The screen fades to black while a camera at your eyes is baked on the spot
  (same quality as the editor's bake, ~0.1 s on a worker thread), then fades in. Within 5 m of a zombie
  you can see, the view aims at it and fades back out by itself once it is down; otherwise it looks the
  way you face and Q leaves. A / D (or left / right) turn 45 degrees, W / S look up / ahead / down - each
  is a quick fade and a fresh bake.
    Gun down (default): the mouse moves an investigate ring; it lights up blue over something worth a
    look (yellow over an item) and names it. Left click investigates: a comment line, written into your
    notes the first time, and items are picked up (within reach). Walls, floors, doors, windows and
    zombies get comments too.
    Hold right mouse (or space / Z): the gun comes up, the ring becomes a crosshair, click / ctrl
    fires (head = double damage, red crosshair over the head). Raising the gun takes 0.45 s and lowering it 0.35 s;
    you can only fire once it's all the way up. Each shot kicks the crosshair up 19-27 px and 5-12 px to a random
    side, and the gun jumps up to 26 px. In the room view your arms flip up, the shoulders rock back. The kick stays when you move the mouse (you aim on from the kicked spot), creeps back slowly (a couple of
    seconds), stacks with quick shots, and is gone the moment you lower the gun. The zombie keeps coming and can bite.
    The handgun is goochie's PSX Colt 1911 (models\psx_old_colt_1911.glb, read at run time; build.bat copies it from
    uploads\). Its texture is box-filtered to 64x64, pulled a little darker and greyer and cut to 16 colours (4-bit
    CLUT) in the spare corner of the player's texture page; the mesh is scaled to 22 cm and set in the right fist. Aiming is a
    two-handed stance: the gun arm straight and angled in so the gun is in front of the right eye, forearm rolled
    thumb-up, the left hand cupping the right round the grip, barrel level and dead ahead (the angles are checked by a
    small solver in the tests: test_results/aim_side/front/top/hands.png). Walking or running the gun hand is turned
    thumb-forward so the Colt hangs at your side. In first person you see your own forearms, hands and the Colt (lower
    right, its barrel on whatever the crosshair is on, kicking up on each shot): test_results/fp_gun_up.png, fp_shot.png.
    Without the model the old box gun and the hand-drawn first-person gun come back.
  Tab: notes and items (also in third person).  F: flashlight.
  In the editor a box's "look line" is what you say when you investigate it, and "investigate: item"
  makes it a pickup (drawn live with a glint, never baked). The hall has a stopped clock on the west
  wall and a small key on the bench.
  C  camera-relative controls (direction held through cuts)   T  hard cut / fade between cameras
  [ ]  lock and cycle cameras  L  automatic cameras again      H  help overlay   F12  screenshot
  Renderer toggles: 1 affine/perspective UVs  2 GTE integer snapping  3 dither  4 15/24-bit framebuffer
  5 ordering table / z-buffer  6 depth mask off/polygon/pixel  7 gouraud/flat  8 fog  9 textures
  0 16mm vertex quantisation   P polygon size limits   N stepped 15fps animation
  R real-time room polygons instead of the baked background   V VRAM viewer   M depth mask   K zones/walls
  Esc  back to the editor

SCENE FILE
  Plain text, written by the editor and safe to edit by hand (it hot-reloads). The comment block at the top
  of every saved scene lists the line formats: level, room, door, window, box, light, camera, spawn, enemy, paint.
  Every object has a name and an optional desc "...".

BUILD
  build.bat: Visual Studio Build Tools (found via vswhere), falling back to g++. Raw C++17, Win32,
  Vulkan loaded from vulkan-1.dll at runtime (GDI fallback), no libraries, no shaders.
  If obj\autotest exists, the build also runs re.exe --shots: bakes the sample scene, walks through doors,
  exercises the editor and renders test frames into test_results\.
