DUEL
====
A 1v1 arena shooter in the Quake 3 mould. Three weapons, each with two attacks. Mouse 1 and Shift (attack 2,
on Shift for now; mouse 2 is dash / walljump) spend the same ammo and wait on the same refire timer, so a rail
shot also locks the laser for 1.5 s.

  1  LASER / RAIL       M1 lightning beam, 768 range, 7 dmg every 0.05 s (1 cell)
                        SHIFT railgun, hitscan, 100 dmg, 1.5 s refire (10 cells)
  2  ROCKET / GRENADE   M1 rocket, 900 u/s, 100 direct + 100 splash, 0.8 s
                        SHIFT grenade, bounces, 2.5 s fuse or bursts on a player, 0.8 s
  3  PLASMA / SHOTGUN   M1 plasma bolts, 2000 u/s, 20 dmg + small splash, 0.1 s (1 cell)
                        SHIFT shotgun, 11 pellets x 10, 1.0 s (10 cells)

MOVEMENT (F4 or the menu switches VQ3 / CPM, as in DeFRaG)
  Both run Quake 3's pmove at a fixed 125 fps: gravity 800, jump 270, max speed 320, stop speed 100, step 18,
  overclip 1.001, no crouching (disabled), velocity snapped to whole units every frame (why 125 fps
  jumps go higher), PM_CmdScale (holding jump in the air trims wishspeed), no ground friction for 50-200 ms
  after being knocked back.
  VQ3: ground accel 10, friction 6, air accel 1. Strafe-jump: W + A or D, turn the mouse into the strafe.
  CPM: ground accel 15, friction 8, air accel 1, air stop accel 2.5 when pushing against your velocity,
       A or D alone in the air = wishspeed 30 at accel 70 (sharp air turns), W alone = air control 150
       (steer velocity with the mouse), double jump +100 within 0.4 s of the last jump.
  DASH and WALLJUMP (mouse 2, both physics modes), ported from Warfork's gs_pmove.c (PM_CheckDash /
  PM_CheckWallJump), checked right after the jump each frame like Warfork does:
    Dash - tap M2 on the ground: you're launched in the direction of your movement keys (forward if none) at
      450 ups, or your current speed if that's faster, plus 174 up. 1 s cooldown. Not during knockback.
    Walljump - tap M2 in the air next to a wall (12 probes around your box, steep surfaces only): your speed is
      turned along the wall and pushed 0.3 off it, at least 240 ups, and you go up at 330 (or keep a faster
      rise). One per airtime / 1.3 s cooldown; landing resets it. Not within a step of the floor unless jump is
      held or you're rising faster than 450, and not in the first 0.1 s of a dash. Each is one tap: let go of
      M2 before the next.
    (Warfork's up speeds are 174 / 330 x 850/800 to make up for its 850 gravity; at duel's 800 the raw values
    give the same heights.)
  RAMP SLIDING (also from Warfork, PM_CategorizePosition / PM_StepSlideMove): hit an up-ramp fast and you slide
    up it instead of running. Warfork's rule: moving up faster than 180 ups there's no ground, so no friction.
    Running into a ramp turns your speed into up speed of (speed x sin x cos of the slope); past 180 the ground
    lets go and you carry on up the ramp. Sliding up a ramp keeps your horizontal speed (Warfork's "preserve
    speed when sliding up ramps"). A normal 320 run stays on most ramps; a dash or strafe-jump speed launches.
  ROCKET / GRENADE TRAILS: one jointed ribbon each, thickest right behind the projectile and tapering to a
    point at the far end; once the projectile's gone the trail fades and thins out.
  LG / RAIL BEAMS: opaque, not additive glow: the lightning bolt is a solid blue jagged ribbon with a white
    core, the rail a solid beam in the shooter's colour with a white core that thins away (the rail's spiral
    dots and the impact flares still glow).
  MUZZLE FLASH: in first person every gun's flash sits where the LG beam starts on screen.
  FOOT TRAIL: every player leaves a short glowing trail from each foot in their colour, starting inside the
    heel (the heels are found on the model's mesh at load and follow the animation). Each is the last 0.25 s
    of where that heel was, drawn as one jointed ribbon like the rocket trails, so it never breaks or doubles
    up; thin and clear at the old end, a white core at the heel. Cut on death, respawn and teleport. F1
    HITBOXES marks the heel points with small cyan crosses.
  Players are 1.25x Quake 3 size (PSCALE in world.h): a 37.5 x 37.5 x 70 box with the eye 32.5 above the
  origin, and the hit capsule and drawn model scaled to match. Speeds, jump, step height, weapons and the map
  are unchanged. The F1 CHARACTER knobs are in Quake 3 size and get scaled by the same 1.25.
  Walking follows the floor's plane like Quake 3's PM_WalkMove (slopes keep your speed instead of being
  rammed), a slide that hits the same plane twice is nudged off it (Q3 PM_SlideMove), and every map brush gets
  bevel planes at load (axial + vertical-edge, as q3map2 would add) so sharp brush corners don't turn into
  invisible spikes that snag you where a diagonal wall meets a straight one.
  The strafe HUD (CGaz style) under the crosshair shows where to aim with the keys you hold: dim green = gaining
  speed, bright green = the optimal angle zone. Toggle it in the menu.

Rules are Quake 3's: 125 health on spawn, health and armour over 100 tick down, armour soaks 2/3 of a hit,
your own splash hurts you for half but knocks you back fully (rocket jumps).

THE MAP: "UNBALANCED BY ACID" (goochie's uploads\acidwdm2_converted.map)
  The .map source itself (Quake 3 brush format) is baked into the exe as text (assets\acidwdm2.map, copied by
  build.bat) and built at startup, no external tools: every brush's planes for collision (traced exactly like
  Quake 3's CM_TraceThroughBrush), its faces clipped into polygons for the mesh (editor/discard, trigger and
  clip faces aren't drawn), its spawns, items and two teleporters (the trigger boxes shimmer faintly).
  Everything is one seamless concrete texture, generated in code (tiling noise, stains, grit and small air
  pits; one tile per 256 units, projected on the world axes so it runs on across neighbouring brushes). The only
  thing baked in is soft ambient occlusion, no light, in a per-texel lightmap (not per vertex): every face
  gets lightmap texels on a world-aligned 4-unit grid, each texel shoots 64 stratified cosine-weighted rays out to
  96 units, a hit darkens by (1 - distance / 96), and the result is squared, gap-filled, blurred twice and
  sampled bilinearly, so corners, creases and undersides fade in as smooth gradients. It's baked at startup on
  every CPU core (~3 million texels, about a second). Rocket / rail flashes light it for a moment. By default the texture is swapped for flat floor / wall / ceiling colours you pick in the
  F1 menu (FLAT WORLD).
  Warsow items map onto this game's: electrobolt/rail -> slot 1, rocket/grenade -> 2, riotgun/plasma -> 3,
  plus mega, red/yellow/green armour, shards, +25 and +5 health. The func_plat lift rests lowered under the floor,
  so it's left out. (Aerowalk and tools\export_map.py are no longer built in; the box test room is still the
  fallback.)
  The practice bot finds its way with a walking graph built at load: standing spots on a 32-unit grid, links
  for walking, stepping and dropping, plus stairs and running jumps tried out with the real player movement,
  and the teleporters as one-way links. It can't route to the red armour or the lowest spawn (those take jumps
  it doesn't attempt), but goes everywhere else.

CONTROLS
  WASD            move (strafe-jumping works; hold SPACE to keep hopping)
  SPACE           jump
  F4              physics VQ3 / CPM
  Mouse 1 / 2     the weapon's two attacks
  1 2 3           pick a weapon; Q swaps to the last one; mouse wheel cycles
  TAB             scores
  ESC             menu (sensitivity, FOV, volume, bot, fullscreen, host / join)
  F1              debug menu (mouse is freed while it's open; click or Up/Down + Enter):
                    HITBOXES - the opponent's hit capsule (what shots and splash test) as a yellow wireframe;
                               against the world a player is an upright cylinder (radius 15, 56 tall);
                               players bumping into each other still use the 30x30x56 box
                    MATCAP   - matcap shading on players (off = the plain texture with a rim glow)
                    WORLD DEPTH - the map is drawn as its z-buffer: view depth as high-contrast grey, black
                               close up rising to white far away (off by default; off = the map's textures
                               and lightmaps). Players, items and glows fade into the same ramp at their
                               distance, so it works as fog on them too.
                    DISTANCE FOG - thickness of the distance fog, 0-100 (default 0, off)
                    VOLUME FOG - amount of drifting volumetric haze, 0-100 (default 0); rocket and rail
                               flashes light it up. Sliders: Left/Right, mouse wheel, or click left/right half.
                    COLOUR GRADING (a post pass on the 3D frame; the HUD is never graded):
                      EXPOSURE (+-2 stops), CONTRAST and SATURATION (percent), TEMPERATURE (cool/warm),
                      TINT (green/magenta), SHADOWS / MIDTONES / HIGHLIGHTS (lift / gamma / gain),
                      SHADOW HUE + HIGHLIGHT HUE + SPLIT TONE (split toning), VIGNETTE,
                      Defaults (goochie's look): contrast 125, the rest neutral. Goochie's default look also
                      has posterize 4, dither 35 (Bayer 2x2, 1 px), halftone dot 2, outlines 40 (width 1,
                      detail 55, distance 80), ambient occlusion 25, text shadow 1, no fog, and grey flat
                      colours: floor 20/0/25, walls 200/5/65, ceiling 230/0/30 (hue/sat/brightness).
                    STYLIZE (after the grade):
                      POSTERIZE - brightness in N bands, hue kept (0/1 off).
                      QUANTIZE BITS - each colour channel snapped to 2^bits levels (1 = 8 colours, 2 = 64).
                      DITHER - dithers into those steps; on its own it dithers to 4 levels per channel.
                      DITHER TYPE - the pattern: BAYER 8X8 / 4X4 / 2X2 (ordered), CLUSTER DOT (45-degree
                        print dots), LINES, DIAGONAL, CROSSHATCH, IGN NOISE (interleaved gradient noise),
                        R2 BLUE NOISE (golden-ratio sequence, even and patternless), WHITE NOISE, ANIMATED
                        NOISE (re-rolled 30 times a second). (Error diffusion like Floyd-Steinberg needs each
                        pixel to wait on its neighbours, so it isn't one of them.)
                      DITHER PIXEL - the dither's block size in screen pixels.
                      HALFTONE - print-style dot screens, one per channel at 15/75/45 degrees, dot area =
                        the channel's value, mixed in by the amount. HALFTONE DOT - the dot cell in pixels.
                    WORLD OUTLINES (off by default), black ink lines read from the world's depth buffer
                      (the view model has its own depth buffer, so it never gets lines): silhouettes where
                      something stands in front of something farther away, and creases where two faces
                      meet (1/depth runs straight across any flat face, so a kink in it is an edge).
                      OUTLINES - strength. OUTLINE WIDTH - pixels. OUTLINE DETAIL - higher picks up
                      shallower creases and smaller steps. OUTLINE DISTANCE - lines fade out by this many
                      hundred units. They're drawn before STYLIZE, so dithering and halftone apply to them.
                    WORLD: FLAT COLOURS (on by default) draws the map untextured in three flat colours,
                      FLOOR / WALLS / CEILING (set in the COLOURS panel; slopes count as walls). Off brings
                      the concrete texture back. AMBIENT OCCLUSION - how strongly the baked soft AO darkens
                      corners (default 100, 0 = completely flat).
                      RESET GRADING puts all of these back to defaults. Everything is saved in duel.cfg.
                    COLOURS (second panel, right edge; hue / saturation / brightness each, with a swatch):
                      DISTANCE FOG (also the background), VOLUME FOG, DEPTH NEAR / DEPTH FAR (the
                      z-buffer view is drawn as a blend from the near colour to the far one, default
                      black -> white), and FLOOR / WALLS / CEILING for the flat world. RESET COLOURS puts
                      them back.
                    TEXT SHADOW - length of the HUD text's black shadow, down and to the right, in
                               pixels x the UI scale (0 = none, default 2, up to 20)
                    CHARACTER (right panel, under the colours) - MODEL FORWARD / RIGHT / UP shift the drawn
                      model (defaults forward -2, right -4: the fit for this model), MODEL WIDTH % /
                      HEIGHT % scale it (visual only; width 125% by default), HITBOX RADIUS / HEIGHT / UP
                      size and lift the hit capsule (radius 14, height 56).
                      RAGDOLL STIFFNESS - how hard a corpse holds the pose it died in, whichever way
                      it's lying (default 0 = fully ragdoll, completely limp).
                      ENEMY HUE - turns the hue of the enemy's shiny green matcap (and its rail / trail / name
                      colour) by this many degrees (default 0 = green).
                      RESET CHARACTER puts them back. All saved in duel.cfg.
                    THIRD PERSON - the camera sits behind your character and the mouse orbits it around
                               them (you still aim and shoot where it looks; it pulls in front of walls)
  F2              bot: off / dummy (runs and strafes, never shoots) / fighter
  F3              reset the match (practice)
  F11, Alt+Enter  borderless fullscreen
  Click or SPACE  respawn after dying

ONLINE
  One player picks HOST GAME (UDP port 27960; the menu lists your addresses). The other types the host's
  address into JOIN and presses Enter. On one PC you can run two copies and join 127.0.0.1. Over the internet
  the host must forward UDP 27960. Each side moves its own player, the shooter judges hits, and the hit is
  sent to the victim. Settings are saved to duel.cfg next to the exe.

PLAYER MODEL
  The players are goochie's hooded soldier on the UE5 skeleton (uploads\duel_skel.fbx). It has no game clips
  of its own, so tools\export_ue5.py (run in Blender by build.bat whenever assets\duel_skel.mdl is missing or
  from an older exporter) retargets the Mixamo clips below onto it by bone name: both rigs are posed in a
  T-pose (the FBX's "T-Pose" action, the Mixamo bind), each mapped UE5 bone takes the same world-space turn its
  Mixamo bone makes from there (52 bones: spine, neck, head, clavicles, arms, hands, all fingers, legs, feet,
  toes), and twist / metacarpal / face bones keep their T-pose offset from their parent. The gun stays turned
  like the Mixamo hand it was set up on. Output: assets\duel_skel.mdl (format v3), .jpg and .log (what it
  found). v3 adds the ragdoll bodies by name: pelvis, belly (spine_02-03), chest (spine_04-05 + clavicles),
  head (neck + head), upper arms, forearms (+ hand + fingers), thighs, shins (+ foot + toes), with the
  skeleton's own parent for each, so the ragdoll no longer guesses its skeleton from the skin weights. The FBX
  doesn't carry its diffuse textures, so the non-matcap look is plain grey. (src\model_res.rc, written by
  build.bat, falls back to the old Mixamo Heraklios below when there's no duel_skel.mdl.)
  Before that the players were a Mixamo character (uploads\Idle.zip.001-003, an FBX with a 181-frame idle) plus the clips
  in uploads\ (Run_Forward/Backward/Left/Right, Jump, Death). In Blender, tools\export_model.py turns them into
  assets\heraklios.mdl (vertices in game units, 4 bone weights each, per clip a 3x4 skin matrix per bone per
  frame and the right hand's path for the gun) and assets\heraklios.jpg (the diffuse map):
    blender -b -P tools\export_model.py -- obj\idle\Idle.fbx assets\heraklios 1024 single
      run_f=uploads\Run_Forward.fbx run_b=uploads\Run_Backward.fbx run_l=uploads\Run_Left.fbx
      run_r=uploads\Run_Right.fbx !jump=uploads\Jump.fbx !death=uploads\Death.fbx
  In game the clips cross-fade: idle, a 4-way run blended by which way the player is actually moving (sped up
  or slowed with speed, all four sharing one stride phase), the jump pose while airborne, and on death the
  body goes fully ragdoll from whatever pose it was in (the Death clip is no longer played) and stays until
  respawn.
  RAGDOLL: the .mdl has no bone hierarchy, so the rig is read off the skin weights at load: every bone that
  owns enough of the mesh gets a particle at its weighted centre, and each pair of such bones that share
  blended vertices gets a joint particle where they meet (21 bodies, 59 points for this model). Each body's
  points are held rigid by distance constraints and shared joint particles act as ball joints, solved
  position-based (Verlet at a fixed 240 Hz, 6 constraint passes), with gravity, the body's velocity at death
  (the hit's normal knockback included, nothing extra: no death throw, topple kick or jiggle) and swept collision against the map (friction on contact). FULLY RAGDOLL: the pose is frozen
  the instant the player dies, so no animation clip touches the body (or its hands and fingers) after that, and
  the muscle tone below is off by default. An optional "muscle tone" (RAGDOLL STIFFNESS) pulls the
  particles toward the shape the body died in, turned to however it now lies (best-fit rotation of the whole
  pose), so it never props the body up. Each bone is refitted to its simulated points (best-fit rotation by
  polar decomposition), and fingers, toes and other small bones follow the body they're weighted with most.
  SKELETON + JOINT LIMITS: joints only sit on a proper skeleton tree (the maximum spanning tree of how much skin
  each pair of bones shares, so a thigh hangs off the hips only, not the spine too). From that tree the legs,
  arms and head are found, and each thigh / shin / upper arm / forearm gets an extra particle along its hinge
  axis so its twist is simulated. Limits, solved inside the constraint passes against the torso's current frame:
  knees and elbows are one-way hinges (straight to 150 degrees, only the natural way, forearm / shin twist
  locked to the upper bone), hips keep the thigh in an 85 degree cone pointing down and a bit forward, shoulders
  stop the upper arm swinging in through the chest, thigh (35 deg) and upper-arm (90 deg) twist is limited, and
  the head stays within 50 degrees of the torso's up. -shot writes shots\duel_rig.txt (what the rig found) and
  shots\duel_ragzoom.png (a 2x look at a fresh corpse).
  Hands and feet are locked: they get no body of their own and ride rigidly on the forearm / shin (found from
  the T-pose bind: bones centred in the bottom tenth of the model, or out past 78% of the arm span).
  The whole simulation runs in the drawn shape's space (the model's 125% width and height already applied), so
  a body lying down keeps its proportions; the fitted bones are mapped back into model space with matching
  normals. Simple joint limits stop two bones meeting at a joint from folding closer than 80% of their death-pose
  spacing (10 constraint passes). A limb's twist, which its points on one line can't pin down, is steered by the
  whole body's rotation, and bones with too few points turn with the body. (The old 4x death throw and topple kick
  are gone: a corpse only carries the velocity the player really had.)
  Both go into the exe as resources; the game decodes the JPEG with Windows' WIC, builds mipmaps, and skins the
  mesh on the CPU each frame.
  Players are shaded with matcaps: enemies the shiny green one (assets\matcap_green.png, hue-rotatable with
  ENEMY HUE), friendlies (you) orange. A matcap is a picture of a lit sphere;
  the shading is hughsk's matcap.frag / matcap.glsl (github.com/hughsk/matcap): the eye ray reflected off the
  normal in view space picks the spot on the sphere, and that texel is the colour (no texture or lights on top).
  assets\matcap_red.png (resource 106) is the enemy one. The friendly one is assets\matcap_orange.png (resource
  105), taken from uploads\matcap_orange.png or uploads\orange.png; until that exists the game recolours the red
  matcap to orange.
  The matcaps share one texture array with the diffuse map (layers 0 diffuse, 1 enemy, 2 friendly).

BUILD
  build.bat finds Visual Studio (or its Build Tools) with vswhere, falling back to g++, and builds duel.exe,
  then copies it to duel_prebuilt.exe. If the Vulkan SDK's glslc is installed the shaders in shaders\ are
  recompiled to SPIR-V in src\spv first; otherwise the committed ones are used. Needs a Vulkan 1.3 GPU driver.
  No external libraries: Win32 for the window, input, sound (waveOut) and sockets.
  Text is goochie's Glamorous font (uploads\GLAMOROUS.otf -> assets\glamorous.otf, baked in as
  src\font_glamorous.inc). Pixel-font grid detection is switched off (it once mistook a smooth font for a pixel
  one). Each glyph is drawn 4x bigger (less for huge text) and averaged down,
  so edges are smooth at every size. Characters the font lacks (brackets, colon, hyphen...) come from Windows'
  Impact, slanted, through the same smoothing. Each glyph's drop shadow is baked the same way: the 4x glyph is
  extruded down-right into one solid shape and averaged down, so the shadow's slanted sides are smooth too (it
  used to be the glyph stamped at every whole-pixel step, which gave them stair steps). The game is DPI-aware,
  so Windows display scaling never stretches the frame. The glyph atlas is 4096x4096 so every size a 4K UI
  uses fits at once: at 2048x1024 a high-res screen filled it, and a new size (the item pickup message) wiped
  and rebuilt it every frame, garbling text and dropping to ~10 fps. If it ever does fill, it starts over once
  and drops that frame's already-queued text instead of drawing it garbled. -shot writes shots\duel_font.txt
  (sizes, rows used, resets) with a pickup message on screen. -shot also saves shots\duel_textzoom.png, a 4x zoom of HUD text. Each text size is rasterised by GDI at its real pixel size the first time it's used
  (no scaling) and drawn one texel per pixel. Text is always white, with a solid black shadow extruded straight down
  and to the right from every letter, the same everywhere on screen (2 pixels x the UI scale by default, stamped
  at every pixel so it's one continuous shape). All shadows of a UI layer go down before all its
  letters (textFlush), so shadows never cover other text;
  characters it lacks fall back to a built-in 5x7 font at a whole-number scale. Fog lives in shaders\fog.glsl (shared by the world, map and skin shaders).
  After building, build.bat runs "duel.exe -selftest obj\selftest.txt" (headless, no window) and prints it:
  spawns clear and landing, run speed, the jump pad, every teleporter, bot routes, and a 60 s bot roam.
  Then "duel.exe -shot shots\duel" renders two frames in a hidden 1280x720 window (the bot standing still, you in
  third person, then first person) and saves shots\duel_third.png and shots\duel_first.png.
