DUEL
====
A 1v1 arena shooter in the Quake 3 mould. Six separate weapons with endless ammo, each with its own refire
timer and a STRONG fire (mouse 1) and a WEAK fire (Shift; mouse 2 is dash / walljump).

Both sides wear the same shiny matcap (assets\matcap_green.png): the enemy green (turned by ENEMY HUE), you /
friendlies turned to bright orange (hue -50 degrees, about 1, 0.55, 0.05), which is also your team color.
Every weapon effect is in the shooter's team color (you orange, the enemy its matcap green turned by ENEMY HUE):
the lightning bolt and its sparks / glow, the rail, shotgun tracers and sparks, plasma bolts and their bursts,
rocket and grenade fire trails and glows, explosions (flash, sparks, light), muzzle flashes and the glowing tip
of the gun players hold. Smoke stays gray; the HUD's weapon colors are unchanged. The lightning bolt and the
rail are see-through additive glows (a team-colored glow with a white-hot core) that blend with what's behind
them; they write no depth, so the outline pass never draws lines around them.

SHADOWS: every living player always has a round blob shadow on whatever is straight under them, however far
down. It grows from 40% to full size (1.1x the hitbox radius) as they come down from 4 player heights to the
ground, but never fades: it's always SHADOW DARKNESS dark (5% by default), fog or not. It's drawn in the
effects pass, which is now premultiplied (vk.h blend 3): glows still add, the shadow darkens.

HUD: a picked-up item's name shows at the bottom center (level with the bottom of the health number) and fades.
The guns are listed top to bottom in the bottom-right corner (the last one level with the bottom of the health
number) as slots with each gun's name in text, the name in the gun's own color and a vertical bar against the slot's left edge in that color (bar and name gray when
not owned) and the refire line along the bottom in that color too; the selected gun's bar and name are white and its
refire line gray (the icons, goochie's SVGs in src\icons.h, are used for the map's
pickups), the current one marked by a white bar at its left (that bar and each gun's line along the bottom carry
the same solid black down-right shadow as the text); no ammo counts and no separate current-weapon name
(the pistol's slot says RELOAD while it reloads); each slot's bottom line shows its refire timer. -shot also saves shots\duel_icons.png (4x zoom). Guns you
haven't picked up are grayed out (0% saturation, 1x1 checkerboard dither).
The score at the top is just "your frags : theirs" (no names). The match clock sits in the top-left corner,
as big as the health number: the seconds left as one number (10 minutes = 600) counting down by 1 every
second and holding at 0. There's no
top-left status line, frag feed or FPS / UPS readout (the bot mode and physics show in the menu and F1 panel).
DAMAGE NUMBERS (every font size their pop passes through is rasterized up front, when the UI scale is set, so the
first hit doesn't stall the game building sizes and re-uploading the font atlas): every hit you land pops a white number off the target that flies up and out to a random side in
an arch, falls back past where it started and fades (0.9 s). Only shotgun hits within 0.12 s add into the same
number; every other hit, each shaft tick included, pops its own (goochie). Every number is the same small size whatever the damage (half the old size).

  1  SHAFT     M1    lightning beam, 768 range, 7 dmg every 0.05 s, knocks the target back
               SHIFT  the same beam, but it pulls the target toward you instead
  2  RAIL      M1     hitscan rail, 80 dmg, 1.5 s refire
               SHIFT  rail bolt: a straight beam projectile, 3000 u/s, 40 dmg, 0.5 s
  3  ROCKET    M1     rocket, 1200 u/s, 80 direct + 80 splash, 0.8 s
               SHIFT  grenade, 80 direct + 80 splash, 1050 u/s throw (was 700), bounces, 2.5 s fuse or bursts on a player, 0.8 s (no grenade launcher any more)
  4  PLASMA    M1     ricochet plasma: bounces off walls up to 3 times, 20 dmg + small splash, 0.1 s
                          (every ricochet goes off like a wall hit, flash, sparks, sound and splash
                          damage, and the ball flies on; once it has bounced it no longer fades out as
                          it nears your camera, so you see it hit you)
               SHIFT  plain plasma, bursts on the first wall
  5  SHOTGUN   M1     wide shot, 23 pellets x 5 in goochie's fixed pattern at the old spread, 0.9 s refire
               SHIFT  tight shot, same pattern, much tighter, 1.25 s refire (goochie swapped the two)
  6  PISTOL    both   hitscan, no tracer, 25 dmg, 0.5 s. 7-round magazine, endless spare ammo: firing the last
                      round starts a 1.5 s reload. You can switch away while it reloads (it keeps reloading in
                      the holster) but you can't switch to it until it's done ("RELOAD" on its slot).
  EXPLOSION SPARKS leave a thin trail in the team color (~0.2 s of where they've been), fading toward the old end.
  EXPLOSION KNOCKBACK (rockets and grenades, after cocainediesel's g_combat.cpp): the push is its own number, not
  the damage. Closeness to the blast goes through a soft sin(80 deg x closeness) curve, knockback = lerp(40, 110)
  by that, speed = 1000 x knockback / 200 mass (200..550 u/s), along blast -> body center with the up part x1.25
  plus an extra 0.15 lift. A direct hit gets the full push. Armor doesn't reduce it.
  F2: KNOCKBACK MAX / MIN under ROCKET and under GRENADE (each its own), VERTICAL SCALE and EXTRA LIFT under
  EXPLOSION PUSH. Other weapons keep Quake 3 knockback.
  AMMO: every gun has endless ammo (no ammo counter). The pistol is the only one that counts rounds, for its magazine.
  WEAPON PICKUPS: you spawn with only the pistol. Each of the map's weapon_* entities gives one gun (lightning ->
  SHAFT, electrobolt / railgun -> RAIL, rocket / grenade launcher -> ROCKET, plasmagun -> PLASMA, riotgun / shotgun
  -> SHOTGUN); its ammo_* boxes are left out. Every gun is on the map at least once: one the map lacks takes over a
  spot of the gun with the most (here the grenade launcher spot is the SHAFT), so this map has SHAFT 1, RAIL 1,
  ROCKET 2, PLASMA 1, SHOTGUN 2 (the selftest checks it). A weapon pickup is drawn as its HUD icon, a camera-
  facing billboard in the gun's color (cut out of the icon atlas in world.frag), bobbing over its hex plate.
  Gun colors (goochie): shaft (was laser) #efac28, rail #3c9f9c, rocket #ef3a0c, plasma #71ad37, shotgun #ef692f, pistol
  #efb775. Pickup icons and plates are kept out of the post pass's posterize / dither so dark colors stay true.
  -shot also saves shots\duel_pickup.png looking at one. Walking over one always takes it, even if you already have those
  guns (holding just the pistol you switch to the new gun), and it respawns after 5 s. Guns you don't have are grayed out in the
  weapon list (no color, a 1x1 checkerboard dither). Every item sits on a glowing hexagonal plate in its color (a weapon's plate and icon
  are drawn in the color the F1 color grade turns back into the gun's own color, game.h gradeUndo, so with the
  grade on they look like the weapon list; the target is the list's color as you see it, with the HUD's 12% gray
  grain mixed in, so a little softer than the raw gun color);
  the plate shrinks to about a third when the item is taken and springs back to full size when it respawns and can't be selected; the wheel skips them. Death takes them.

WEAPON TUNING (F2): a two-column panel with every weapon number: damage, refire, speed, splash, radius,
  grenade fuse, ricochet bounces, shotgun spreads, pistol rounds / reload. Up/Down + Left/Right (Ctrl = 10 steps),
  or click the row's "<" / ">", or the wheel over it. Changes are live and saved in duel.cfg (w_* keys);
  RESET WEAPONS puts every one back. F2 or ESC closes it. (F2 used to toggle the bot; that's in the F1 panel.)

MOVEMENT (F6 or the menu switches VQ3 / CPM, as in DeFRaG)
  Both run Quake 3's pmove at a fixed 125 fps: gravity 800, jump 270, max speed 320, stop speed 100, step 18,
  overclip 1.001, no crouching (disabled), velocity snapped to whole units every frame (why 125 fps
  jumps go higher), PM_CmdScale (holding jump in the air trims wishspeed), no ground friction for 50-200 ms
  after being knocked back.
  VQ3: ground accel 10, friction 6, air accel 1. Strafe-jump: W + A or D, turn the mouse into the strafe.
  CPM: ground accel 15, friction 8, air accel 1, air stop accel 2.5 when pushing against your velocity,
       A or D alone in the air = wishspeed 30 at accel 70 (sharp air turns), W alone = air control 150
       (steer velocity with the mouse), double jump +100 within 0.4 s of the last jump.
  ABILITIES (OPTIONS > GAME, saved): QFUSION or CUTEFUSION, on top of either physics mode.
  QFUSION - jump on its own key, DASH and WALLJUMP on mouse 2, ported from Warfork's gs_pmove.c (PM_CheckDash /
  PM_CheckWallJump), checked right after the jump each frame like Warfork does:
    Dash - tap M2 on the ground: you're launched in the direction of your movement keys (forward if none) at
      450 ups, or your current speed if that's faster, plus 174 up. 0.1 s cooldown. Not during knockback.
      AUTODASH: hold M2 and you dash again every time you touch the ground (once the cooldown is up).
    Walljump - tap M2 in the air next to a wall (12 probes around your box, steep surfaces only): your speed is
      turned along the wall and pushed 0.3 off it, at least 240 ups, and you go up at 330 (or keep a faster
      rise). One per airtime / 1.3 s cooldown; landing resets it. Not within a step of the floor unless jump is
      held or you're rising faster than 450, and not in the first 0.1 s of a dash. A walljump is one tap: let
      go of M2 before the next (a held M2 only repeats the dash).
    (Warfork's up speeds are 174 / 330 x 850/800 to make up for its 850 gravity; at duel's 800 the raw values
    give the same heights.)
  CUTEFUSION - dash, bunny hop and walljump all on the one dash key (mouse 2); the jump key still jumps too:
    - A press on the ground always dashes. Keep holding and every next landing dashes again (autodash).
    - Let go in the air and press again (and hold) before you land: you switch to bunny mode, where every
      landing jumps (autojump). Let go and press again in the air to switch back to dashes. Letting go of the
      key is the mode switch; standing on the ground with it released starts you over on dashes.
    - A fresh press in the air next to a wall walljumps instead (same walljump as QFUSION), and you stay in the
      mode you were in: dash -> walljump lands back into dashes, jump -> walljump back into bunny hops.
    - Dash and walljump share one 0.40 s cooldown: a dash hop on flat ground is in the air about 0.46 s, so
      autodash still fires on every landing, with a little leeway for dashing up onto something higher.
  STAIR SLIDING (both ability sets): a dash flight that steps up a stair measures the flight's slope (the floor
    40 units on) and gets the up speed it would have sliding up a ramp that steep (horizontal speed x slope).
    That's over 180, so the ground lets go like on a ramp, and every next step tops it back up: dash on or into
    a flight of stairs and you slide up the whole thing.
  RAMP SLIDING (also from Warfork, PM_CategorizePosition / PM_StepSlideMove): hit an up-ramp fast and you slide
    up it instead of running. Warfork's rule: moving up faster than 180 ups there's no ground, so no friction.
    Running into a ramp turns your speed into up speed of (speed x sin x cos of the slope); past 180 the ground
    lets go and you carry on up the ramp. Sliding up a ramp keeps your horizontal speed (Warfork's "preserve
    speed when sliding up ramps"). A normal 320 run stays on most ramps; a dash or strafe-jump speed launches.
  ROCKET / GRENADE MODELS: the rocket is a glowing white nose cone pointing along its flight, the grenade a
  glowing white sphere (both flat emissive white meshes with a soft white glow).
  ROCKET / GRENADE TRAILS: one jointed ribbon each, thickest right behind the projectile and tapering to a
    point at the far end; once the projectile's gone the trail fades and thins out.
  LG / RAIL BEAMS: opaque, not additive glow: the lightning bolt is a solid blue jagged ribbon with a white
    core, the rail a solid beam in the shooter's color with a white core that thins away (the rail's spiral
    dots and the impact flares still glow).
  MUZZLE FLASH: in first person every gun's flash sits where the LG beam starts on screen.
  BODY TRAILS: every player leaves glowing trails in their color from six points on the body: each heel,
    each hand, the head and the center of the torso (found on the model's mesh at load: the heels at the back
    of the soles, the hands at the far ends of the T-pose arms, the head at the top, the torso a slice at ~60%
    height; they follow the animation). Each is the last 0.5 s (F3 TRAIL TIME) of where that point was, drawn as one jointed
    ribbon like the rocket trails, so it never breaks or doubles up; thin and clear at the old end, a white core
    at the body. On death they aren't cut: they stop growing, keep fading from the old end as usual, and taper
    to a point over their last 24 units where the player was. Respawning or teleporting doesn't clear them
    either: the old trail is left behind and keeps fading out on its own while a new one starts. Each one can be switched off in F3 TRAILS; F3 HITBOXES
    marks the points with small cyan crosses.
  Players are 1.25x Quake 3 size (PSCALE in world.h): a 37.5 x 37.5 x 70 box with the eye 32.5 above the
  origin, and the hit capsule and drawn model scaled to match. Speeds, jump, step height, weapons and the map
  are unchanged. The F3 MODEL / GUN IN HAND / HITBOX knobs are in Quake 3 size and get scaled by the same 1.25.
  Walking follows the floor's plane like Quake 3's PM_WalkMove (slopes keep your speed instead of being
  rammed), a slide that hits the same plane twice is nudged off it (Q3 PM_SlideMove), and every map brush gets
  bevel planes at load (axial + vertical-edge, as q3map2 would add) so sharp brush corners don't turn into
  invisible spikes that snag you where a diagonal wall meets a straight one.
  (The CGaz-style strafe HUD under the crosshair has been removed, along with its menu toggle.)
  The rail leaves a spiral of small glowing dots around its beam (smaller than before). Where it hits, 24 fast
  streaks (1400-3000 ups, team color to white-hot) fly the way the shot was going: off a wall they glance off it
  (the shot mirrored in the surface, in a cone, never into the wall); through a player they carry on along the shot.

Rules: 100 health on spawn and health never ticks down.
HEALTH REGEN: there are no health pickups. 5 s after your last hit, health climbs back to 100, 1 every 200 ms.
  Starting a regen plays a rising chime that carries across the whole map (you hear the enemy start healing),
  and while regenerating, that player drops one small team-colored plus sign per regen tick (every 200 ms)
  that falls, stops where it lands, stays ~3 s and then shrinks away (a trail of them). Any hit stops it and restarts the 5 s wait.
ROCKETS AND GRENADES carry a twinkling white star glint; grenades also have a fast-pulsing white halo. Your own splash hurts you for its full damage (100% self
damage on everything) and knocks you back fully (rocket jumps).

ARMOR is a powerup, not a stat (there are no armor points, and armor shards are gone from the map). You hold an
armor until you die: GREEN soaks 30% of every hit, YELLOW 50%, RED 70%. Picking up a better one swaps it in (the
one you held goes back to respawning as usual); walking over one that's no better than yours just takes it off the
map (it respawns as usual) and changes nothing on you. An armor that's being held never respawns. When you die it
drops where you died and lies there for 3 s (anyone can grab it), then it reappears at its usual spawn spot. The
HUD shows the held armor's name and percentage next to health.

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
  every CPU core (~3 million texels, about a second). Rocket / rail flashes light it for a moment. By default the texture is swapped for flat floor / wall / ceiling colors you pick in the
  F1 menu (FLAT WORLD).
  Warsow items map onto this game's: electrobolt/rail -> slot 1, rocket/grenade -> 2, riotgun/plasma -> 3,
  plus mega, red/yellow/green armor, +25 and +5 health (shards are skipped). The func_plat lift rests lowered under the floor,
  so it's left out. (Aerowalk and tools\export_map.py are no longer built in; the box test room is still the
  fallback.)
  MORE LEVELS (F1 LEVEL, saved in duel.cfg): REMOVED AGAIN. goochie's three Warfork maps (JH BLUE / GREEN / RED)
  pushed the exe to 13.9 MB, over Discord's 8 MB, so they're no longer baked in and ACID is the only level (the
  exe is about 6 MB again). The loader is still there for a map that comes back; how it works: compiled BSPs read
  by src/map.h bspToEnts. It reads Quake 3 IBSP and Warfork / Qfusion FBSP (q3map2's RBSP layout). The entity lump plus each
  brush entity's brushes, rebuilt from the plane lump, give the same shape as a .map, so a level is built exactly
  like ACID: collision, flat colors, the AO bake, items, spawns, teleporters and the bot's graph. A brush collides
  when its contents are solid or player clip, so water and fog volumes are left out. A side is drawn when the
  brush is solid and its shader isn't nodraw / hint / skip or a tool texture. Curved patches are tessellated
  (4 x 4 quads per 3 x 3 control block) into thin 4-unit triangle prisms, so they're drawn, lit and collided
  with like brushes (JH GREEN: 71 patches, JH RED: 99). misc_model triangles would be drawn only (these maps have
  none). Jump pads (trigger_push -> target_position) get Quake 3's launch speed (AimAtTarget). A spawn the bigger
  player box gets stuck in is moved to the nearest free spot. Changing level rebuilds everything and starts a fresh
  practice match. That takes a moment for the bake and the bot's routes. Not while online. -shot saves
  shots\duel_level_<name>.png from a spawn on each, and -selftest checks that each loads, has free spawns and a
  nav graph.
  The practice bot finds its way with a walking graph built at load: standing spots on a 32-unit grid, links
  for walking, stepping and dropping, plus stairs and running jumps tried out with the real player movement,
  and the teleporters as one-way links. It can't route to the red armor or the lowest spawn (those take jumps
  it doesn't attempt), but goes everywhere else.

CONTROLS (the defaults: every one is an action you can rebind in OPTIONS' HOTKEYS panel, see below)
  WASD            move (strafe-jumping works; hold SPACE to keep hopping)
  SPACE           jump
  Mouse 1         strong fire          SHIFT     weak fire          Mouse 2   dash / walljump
  1 - 6           pick a weapon; Q swaps to the last one; mouse wheel up / down = previous / next
  TAB             scores
  F1 F2 F3 F4     debug panel, weapon tuning, player panel, skeleton panel;  F5 reset match;  F6 physics VQ3 / CPM;
                  F11 fullscreen
  GAMEPAD         (any XInput pad, found automatically) nothing is bound to it by default any more - bind pad
                  buttons, triggers or stick directions with the console's bind2 if you want them. In menus and
                  panels the d-pad or left stick moves, A selects, B goes back.
  ` or ~          CONSOLE: a one-line monospace input bar (Consolas) along the top of the screen, black with
                  64 255 170 text and a ">: " prompt. Enter runs the line, ESC or ` closes it, Up brings back
                  the last line; while it's open nothing else gets any input. The answer shows dimmer at the
                  bar's right end. Commands (action = its config key like fwd, attack1, w3, wnext, lookup, or
                  its label with _ for spaces like strafe_left; key = its name as the hotkeys page shows it,
                  _ or spaces both fine, like w, mouse 4, wheel_up, pad a, r-stick up):
                    bind <action> <key>      primary slot        bind2 <action> <key>    secondary slot
                    unbind <action>          clear primary       unbind2 <action>        clear secondary
                    binds <action>           show both           help
  HOTKEYS         (the left side of OPTIONS) every action with its binding, in groups, each its own dark box
                  with the panels' red bar and red title along its top (MOVEMENT, GUNPLAY (FIRE, ALT FIRE,
                  LAST / NEXT / PREVIOUS WEAPON), WEAPONS, GAME). Each action still has a second slot in the
                  game, set only from the console (bind2); they start empty (older saved gamepad secondaries
                  are cleared once). The debug panel keys (F1-F4), RESET MATCH (F5), SWITCH PHYSICS (F6) and
                  stick look aren't listed but keep working and stay saved. The text shrinks to fit the
                  third, an empty slot shows "-". Up/Down picks a row; Enter or a click on the binding waits
                  for the next input from any device (a key, a mouse button 1-5, the wheel up / down, a
                  gamepad button, trigger or stick direction) and binds it; that input is taken off any other
                  action. ESC cancels the wait, Delete / Backspace clears it, RESET DEFAULTS puts them all back. Saved in duel.cfg as bind_<action> lines. Sticks and
                  triggers are analog for movement and looking. ESC always backs out of menus whatever MENU is
                  bound to.
  (start)         the game opens on the MAIN MENU (currant red, with the left and right thirds of the screen
                  black), with no match running. The DUEL title's four letters are spread evenly across
                  the red middle third, centered. goochie's ring logo (flat concentric slanted rings, one per
                  gun in its color, SHAFT outermost .. PISTOL innermost, no shadow, under the grain; main.cpp
                  drawWeaponLogo) is kept for the menu's bottom-right corner but hidden for now
                  (SHOW_WEAPON_LOGO in drawMenu) (equal margins at both ends; the D-U gap is 75% of the others
                  so the spacing looks balanced). The whole menu (and any F1 / F2 / F3 panel open on it) has
                  film grain laid over it at 12%: monochrome Gaussian noise, one value per pixel, unblurred, drawn
                  procedurally in ui.frag (font.h uiGrain). In a match the same grain is mixed
                  12% into every HUD element's own pixels (text, shadows, bars, numbers, panels), not
                  the 3D view around them (vk.h passes the strength, base.h gHudGrain).
                  The UI has one black (base.h UI_INK), the menu's side-panel black: every text shadow,
                  underline shadow, crosshair outline, weapon slot, scoreboard and debug panel uses it,
                  opaque, so with the grain on top they all read as the menu's not-quite-black. Only
                  the full-screen dims (in-match ESC menu, hotkeys) stay see-through. Between the title and the list sits a white eclipse crescent
                  (goochie's eclipse-svgrepo-com.svg; its path is parsed and filled in
                  src/eye.h) with the title's solid down-right shadow. Under the title, the subtitle "BY AHA CHEERS"
                  in small letters, letter-spaced (every character, spaces too, the same extra gap) so its
                  leftmost to rightmost white pixel spans exactly the title's leftmost to rightmost white pixel
                  (font.h glyphInk gives each glyph's inked columns). The buttons are one line at the bottom
                  of the red middle third, START • OPTIONS • QUIT (RESUME first in a match), centered across
                  it on its white pixels, its letters' bottom as far from the bottom edge as the title's top is
                  from the top. When it's too wide for the third (in a match RESUME joins it) the letters
                  shrink until it fits with a margin. The dots between them are drawn (the font has
                  no bullet): small white discs centered on the capitals' height, with the letters' shadow.
                  Left/Right (or Up/Down) walk the line, Enter / click uses one. START opens a list in the same
                  place, right-aligned: each line's last white pixel on the same column as the end of the
                  START • OPTIONS • QUIT line, the last line on the same bottom line: JOIN <ip> (type the address while it's picked), HOST (UDP 27960), BACK
                  (ESC also goes back). JOIN or HOST starts a match, or PRACTICE in the F1 panel (until then
                  ESC doesn't close the menu and nothing is simulated). In a match ESC brings the same menu
                  back over the dimmed game.
  OPTIONS         laid out like the F1 panels over the main menu: the HOTKEYS boxes (below) in the left black
                  third, the settings panel in the right one (no OPTIONS title: its first heading, PLAYER, sits
                  in the title spot). The title, the eclipse and the START • OPTIONS • QUIT line
                  stay up in the middle (the hovered one underlined, else OPTIONS; clicking START, QUIT or RESUME leaves the page
                  and does that). The crosshair preview is a world-gray disc
                  beside the CROSSHAIR rows: its top level with the top of EDIT LAYER, its bottom with the
                  bottom of COLOR, centered across the pocket between the longest of those rows and the
                  panel's right edge; no title or border, but a long solid shadow down-right like the main
                  title's, in the menu red, half as long. Settings groups: PLAYER (NAME: type
                  while it's picked, Backspace deletes; letters, digits, - _ . up to 15; shown on the scoreboard
                  and sent to the other player online, who sees it instead of ENEMY), MOUSE (SENSITIVITY), SOUND
                  (VOLUME), VIDEO (FOV, FULLSCREEN), GAME (PHYSICS, ABILITIES), CROSSHAIR, then RESET CROSSHAIR and BACK.
                  The mouse works both panels (hover picks, click a value's "<" / ">" to step it, or a button
                  / toggle anywhere on its row; the wheel steps too). The keyboard works whichever panel it last touched: Tab swaps,
                  Left on a plain row (NAME, RESET, BACK) jumps to the hotkeys, Right on a secondary binding
                  jumps back. ESC or BACK returns to the main list.
  CROSSHAIR       (OPTIONS > CROSSHAIR) composable: three layers stacked at the center. EDIT LAYER < 1-3 > picks
                  the layer the rows below change: SHAPE (NONE, DOT, CROSS, X, T, H. LINES, V. LINES,
                  CHEVRON, BOX, FILLED BOX, CIRCLE, DISC), SIZE (arm length / half-width / radius, 0-60),
                  THICKNESS (1-12), GAP (from the center, 0-40; for lines, X, T and the chevron), COLOR (WHITE,
                  BLACK, RED, ORANGE, YELLOW, GREEN, CYAN, BLUE, PURPLE, PINK, or WEAPON = the held gun's color)
                  and OPACITY %. BLACK EDGE < OFF / OUTLINE / SHADOW > puts a UI-black edge round the
                  crosshair: an outline all round, or a solid shadow down-right like the text's. EDGE THICKNESS
                  is 1 or 2 real screen pixels (not scaled). The crosshair is built as a pixel mask (main.cpp
                  xhRaster / xhDraw): every layer is rasterized into whole pixels; the outline is every layer
                  rasterized again grown by the thickness, minus the layers themselves. Straight pieces grow
                  as rectangles (square corners); the X's and chevron's 45-degree lines grow as turned
                  rectangles by lattice steps (0.71 px), so a 1 px outline stays one staircase step thick
                  and its corners are cut at the lines' angle; circles grow by 4-neighbour steps, one step
                  at every angle. The shadow is the layers slid 1-2 px down-right, minus the layers. Sizes are pixels at 720p, scaled with the window height. Every layer still flashes red
                  on a hit. The default is the old one: a white cross (10 long, gap 6, 1 thick) with a 1 px dot,
                  outlined. Saved as xh_out, xh_outw and xh_<layer>_<knob> in duel.cfg.
  ESC             menu (start, options, quit); just the title and
                  the items, no game / controls explanation text. In both menus the hovered / selected
                  item has no background bar and no color change: a white underline (with the text's black
                  shadow) runs the full width of its string. In the panels (OPTIONS, F1, F3) only the label is
                  underlined, never its value, typed field or key bindings.
  F1              debug menu (mouse is freed while it's open; click or Up/Down + Enter). It also opens over
                  the main menu; ESC closes it there. Three columns, sorted into groups (goochie):
                  MATCH, WORLD, WORLD OUTLINES, HUD | GRADING: COLOR GRADING, STYLIZE, RESET GRADING |
                  COLORS at the right edge. Up/Down walk the rows in that order. On every debug panel
                  (F1-F4) the titles, group headings and the bar along the top are the main menu's red
                  (#670C07, main.cpp MENU_RED).
                    MATCH:
                    PRACTICE - start a practice match (RESTART PRACTICE in one; leaves an online game).
                    LEVEL - ACID / JH BLUE / JH GREEN / JH RED: loads that map and starts practice on it
                               (offline only; see MORE LEVELS)
                               Moved here from the ESC menu. Starting it closes the panel.
                    BOT - add / remove the practice bot and pick its skill: OFF / DUMMY (moves, never
                               shoots) / FIGHTER (shoots back) / STILL (stands where it spawned,
                               turns to face you) / JUMPER (hops on the spot, faces you). STILL and
                               JUMPER never shoot. (Moved here from the ESC menu.)
                    BOT IMMORTAL - ON: the practice bot still gets knocked back, flinches and shows every
                               hit (damage numbers, shaft zap) but never loses health or armor, so it
                               never dies. Turning it on tops a hurt bot back up to 100. Saved as
                               bot_immortal. Default OFF. (Moved here from F3.)
                    WORLD: FLAT COLORS (on by default) draws the map untextured in three flat colors,
                      FLOOR / WALLS / CEILING (set in the COLORS panel; slopes count as walls). Off brings
                      the concrete texture back. AMBIENT OCCLUSION - how strongly the baked soft AO darkens
                      corners (default 25, 0 = completely flat).
                    WORLD DEPTH - the map is drawn as its z-buffer: view depth as high-contrast gray, black
                               close up rising to white far away (off by default; off = the map's textures
                               and lightmaps). Players, items and glows fade into the same ramp at their
                               distance, so it works as fog on them too.
                    DISTANCE FOG - thickness of the distance fog, 0-100 (default 0, off)
                    VOLUME FOG - amount of drifting volumetric haze, 0-100 (default 0); rocket and rail
                               flashes light it up. Sliders: Left/Right, mouse wheel, or click its "<" / ">" (in
                               every panel: F1-F4 and OPTIONS; a click elsewhere on a value row does nothing,
                               on a toggle or button it uses it). The wheel over a row steps any "< value >" row,
                               so it flips ON / OFF toggles too (not F1's LEVEL, so a stray scroll can't
                               reload the map).
                    COLOR GRADING (a post pass on the 3D frame; the HUD is never graded):
                      EXPOSURE (+-2 stops), CONTRAST and SATURATION (percent), TEMPERATURE (cool/warm),
                      TINT (green/magenta), SHADOWS / MIDTONES / HIGHLIGHTS (lift / gamma / gain),
                      SHADOW HUE + HIGHLIGHT HUE + SPLIT TONE (split toning), VIGNETTE,
                      Defaults (goochie's look): contrast 125, the rest neutral. Goochie's default look also
                      has posterize 4, dither 35 (Bayer 2x2, 1 px), halftone dot 2, outlines 40 (width 1,
                      detail 55, distance 80), ambient occlusion 25, text shadow 1, no fog, and gray flat
                      colors: floor 20/0/25, walls 200/5/65, ceiling 230/0/30 (hue/sat/brightness).
                    STYLIZE (after the grade):
                      POSTERIZE - brightness in N bands, hue kept (0/1 off).
                      QUANTIZE BITS - each color channel snapped to 2^bits levels (1 = 8 colors, 2 = 64).
                      DITHER - dithers into those steps; on its own it dithers to 4 levels per channel.
                      DITHER TYPE - the pattern: BAYER 8X8 / 4X4 / 2X2 (ordered), CLUSTER DOT (45-degree
                        print dots), LINES, DIAGONAL, CROSSHATCH, IGN NOISE (interleaved gradient noise),
                        R2 BLUE NOISE (golden-ratio sequence, even and patternless), WHITE NOISE, ANIMATED
                        NOISE (re-rolled 30 times a second). (Error diffusion like Floyd-Steinberg needs each
                        pixel to wait on its neighbours, so it isn't one of them.)
                      DITHER PIXEL - the dither's block size in screen pixels.
                      Player models (and their gibs) are never dithered, posterized, quantized or halftoned:
                      skin.frag writes scene alpha 0 and post.frag skips STYLIZE there (they're still graded
                      and outlined).
                      HALFTONE - print-style dot screens, one per channel at 15/75/45 degrees, dot area =
                        the channel's value, mixed in by the amount. HALFTONE DOT - the dot cell in pixels.
                    WORLD OUTLINES (off by default), black ink lines read from the world's depth buffer
                      (the view model has its own depth buffer, so it never gets lines): silhouettes where
                      something stands in front of something farther away, and creases where two faces
                      meet (1/depth runs straight across any flat face, so a kink in it is an edge).
                      OUTLINES - strength. OUTLINE WIDTH - pixels. OUTLINE DETAIL - higher picks up
                      shallower creases and smaller steps. OUTLINE DISTANCE - lines fade out by this many
                      hundred units. They're drawn before STYLIZE, so dithering and halftone apply to them.
                    RESET GRADING (end of the GRADING column) puts the grading, stylize, outline and
                      WORLD knobs back to defaults. Everything is saved in duel.cfg.
                    COLORS (right edge; hue / saturation / brightness each, with a swatch): FLOOR /
                      WALLS / CEILING for the flat world, then DISTANCE FOG (also the background), VOLUME
                      FOG, then DEPTH NEAR / DEPTH FAR (the z-buffer view is drawn as a blend from the near
                      color to the far one, default black -> white). RESET COLORS puts them back.
                    HUD: SHOW SPEED - your horizontal speed (units per second) as a small number just
                      under the crosshair. SHOW FPS - frames per second in the top-right corner (counted
                      every half second). Both off by default, saved as show_speed / show_fps.
                    TEXT SHADOW - length of the HUD text's black shadow, down and to the right, in
                               pixels x the UI scale (0 = none, default 2, up to 20)
  F2              weapon tuning panel (see WEAPON TUNING)
  F3              PLAYER panel (goochie moved everything about the players here from F1; same controls).
                  Two columns, sorted into groups (goochie): VIEW, MODEL, GUN IN HAND, HITBOX | TRAILS,
                  SHAFT HIT, DEATH, RESET CHARACTER.
                    VIEW:
                    THIRD PERSON - the camera sits behind your character and the mouse orbits it around
                               them (you still aim and shoot where it looks; it pulls in front of walls)
                    MATCAP   - matcap shading on players (off = the plain texture with a rim glow)
                    HITBOXES - the opponent's hit capsule (what shots and splash test) as a yellow wireframe;
                               against the world a player is an upright cylinder (radius 15, 56 tall);
                               players bumping into each other still use the 30x30x56 box. Also marks
                               where every body trail starts with a small cyan cross.
                    MODEL: MODEL FORWARD / RIGHT / UP shift the drawn model (defaults forward -2, right -4:
                      the fit for this model), MODEL WIDTH % / HEIGHT % scale it (visual only; width 125% by
                      default). ENEMY HUE - turns the hue of the enemy's shiny green matcap (and its rail /
                      trail / name color) by this many degrees (default 0 = green). SHADOW DARKNESS % - how
                      dark a player's blob shadow is, at any height (default 5, steps of 1).
                    GUN IN HAND: GUN FORWARD / RIGHT / UP - moves the gun a player model holds away from its
                      hand, along the aim (Quake units, default 0 each).
                    HITBOX: HITBOX RADIUS / HEIGHT / UP size and lift the hit capsule (radius 14, height 56).
                    TRAILS: TRAIL TIME - how many seconds back every body trail reaches (default 0.5,
                               0.05 .. 6 in steps of 0.05; saved); then an ON / OFF switch each for LEFT FOOT,
                               RIGHT FOOT, LEFT HAND, RIGHT HAND, HEAD and TORSO (all on by default; see BODY
                               TRAILS)
                    SHAFT HIT:
                    SKELETON FLICKER - how many rendered frames the shaft-electrocution flicker holds
                               each state before switching: N frames body, N frames skeleton, and so on
                               (1 to 30, default 2; saved as zap_frames).
                    INVERTED BODY - ON (default): on the skeleton frames the body is still drawn, color-
                               inverted like a photo negative. OFF: the body vanishes on those frames.
                               Either way the skeleton is drawn over everything (its own depth pass,
                               vk.h gTop), so the body and walls never hide it.
                      ZIGZAG ... - the shaft's electrocution zig-zag rings: RINGS (how many, 0-6, default 1),
                      KINKS (points on the first ring, default 80; each further ring gets 8 more), VIOLENCE %
                      (how far the kinks jut and how ragged their spacing, default 480), THICKNESS % (the
                      line, default 10), BODY GAP (the first ring's distance from the silhouette, default -10)
                      and RING SPACING (extra distance per further ring, default 0). The defaults are
                      goochie's: SHAFT line along the FILL EDGE, NONE fill, spikes ALONG OUTLINE.
                      ZIGZAG LINE / ZIGZAG FILL - the line's and the fill's color, stepping (and wrapping)
                      through WHITE, BLACK, GRAY, RED, ORANGE, YELLOW, LIME, GREEN, CYAN, ELECTRIC, BLUE,
                      PURPLE, MAGENTA, PINK, PLASMA, ROCKET, PLAYER (your color) and ENEMY (the enemy's
                      color, follows ENEMY HUE), NONE (that part isn't drawn) and, for the line, SHAFT: the
                      shaft's beam itself (the shooter's color glow with a white core, crackling). Any other
                      line color is a plain solid line lying exactly on its path. Defaults: SHAFT line,
                      NONE fill.
                      ZIGZAG LINE PATH - EVERY RING (a line on each ring) or FILL EDGE (default: one line
                      around the outside of the whole fill: every ring merged, traced at each ring corner's
                      angle so the tips stay sharp).
                      ZIGZAG SPIKES - ALONG OUTLINE (default: spaced evenly along the outline, spiky all over)
                      or BY ANGLE (OLD) (the old way: evenly by angle around the body's middle, so the spikes
                      come out wider where the outline is far from it, like around the legs).
                      The lines look like the shaft's beam: a wide glow in the LINE color with a thin
                      white-hot core, glow-blended, crackling (each segment re-jittered every frame, more with
                      VIOLENCE). THICKNESS scales the glow and the core.
                      The kinks are spaced evenly along the outline's length (not by angle around the body's
                      middle), so they're just as spiky around the legs as around the upper body.
                    DEATH: GIB FADE MS - how long a gibbed body takes to dissolve away completely (default
                      600). SHAFT BONES HOLD MS - see BONES below (default 250).
                    RESET CHARACTER puts every MODEL / GUN / HITBOX / SHAFT HIT knob / DEATH knob back. All
                      saved in duel.cfg.
  F4              SKELETON panel: goochie's human skeleton (uploads\skeleton_mixamo_model.glb, baked into the exe
                  and read by src/skel.h, a small GLB / JSON reader) fitted into the player model. Both are
                  Mixamo rigs, so all 65 joints match the model's bones by name. AUTO FIT: a rotation, scale and
                  offset take the skeleton into the model's space. Then each joint (parents first) is moved onto
                  its model bone and turned and scaled so its main child lands on that child's bone. A joint
                  whose child sits almost on top of it, like the skeleton's wrist / middle finger root, is only
                  moved. The feet (Foot, ToeBase, Toe_End) aren't matched to anything, since the model has no real
                  toes. The shin still ends on the model's ankle. Each skeleton foot is then fitted inside its shoe
                  (the model vertices on the foot bones). It's turned so heel-to-toe runs along the shoe, scaled to
                  82% of the shoe's length, centered, set just above the sole, and shrunk until the whole bone mesh
                  fits the shoe's box. -shot also saves shots\duel_skel_feet.png, zoomed in on the left foot. Fills the screen with three orthographic views, FRONT / SIDE (from the right) / TOP:
                  the model in its bind pose (MODEL: SOLID / GHOST / OFF), the skeleton's bone mesh over it
                  (SKELETON: MESH / LINES), and the bones and joints on top. The picked joint is orange, the
                  part of the bone mesh it moves is tinted orange, and a red cross marks its model bone.
                  BONE picks a joint (Left/Right, PgUp/PgDn, or click it in any view). POS X / Y / Z moves it
                  in the model's frame (X its left, Y up, Z forward; 0.25 steps), ROT X / Y / Z turns it about
                  its own axes (5 degree steps), SCALE X / Y / Z scales it along them (5% steps); Shift = fine
                  steps (0.05 / 1 / 1%). Children follow. Drag a joint in a view to move it there. Wheel over a
                  view zooms about the cursor, right drag pans, Home resets the views. RESET BONE / RESET ALL
                  go back to the defaults: the auto fit plus goochie's own tuning, which ships in the exe (skel.h
                  SK_DEFS; so far Head: POS Y -0.75, POS Z +0.75, ROT X -5, SCALE 90% on all axes). Joints that
                  differ from their default are saved in duel.cfg as sk_<bone> lines. While it is
                  open the scene isn't drawn. -shot writes shots\duel_skel.png and shots\duel_skel.txt (every
                  joint, its match and its fit).
                  In game: ELECTROCUTION. A player hit by the shaft flickers for 0.3 s after the last hit. On
                  alternating frames (every 2 rendered frames by default, set in F3 SKELETON FLICKER) the body vanishes and this fitted
                  skeleton is drawn in its place, posed by the same animation (each joint rides on its model
                  bone). It's always white (goochie: no blue frames), shaded toward the camera, and throws a few blue
                  sparks. The whole time (skeleton frames or not) the body is ringed by two separate
                  jagged white cartoon zig-zag outlines (a tight inner one and a wider outer one) traced
                  around its silhouette as seen from the camera; both take a new random shape every time
                  the skeleton flicker switches. They're filled solid black and drawn over the whole world
                  (walls, floor, glowing surfaces) but always behind every player model: a list drawn right
                  after the world with no depth test (vk.h gZapBg / worldNoZ), before the players. The body's own ink outline stays black, inverted to white only on the frames the body is inverted
                  (skin.frag marks those pixels, post.frag draws their outline white instead of black). -shot saves shots\duel_zap.png (close up), then moves to the
                  spawn farthest away, holds the shaft on a pinned immortal bot and records 4 s,
                  every rendered frame at full size, into shots\duel_zap.mp4 (H.264 through Windows' own
                  Media Foundation encoder: mfplat / mfreadwrite, part of Windows, no extra libraries).
  F5              reset the match (practice; was F3)
  F6              switch physics VQ3 / CPM (was F4)
  F11, Alt+Enter  borderless fullscreen
  Click or SPACE  respawn after dying
  1..9 0 - =      while dead: pick the next spawn from the NEXT SPAWN list under "CLICK TO RESPAWN": every
                  spawn point by number (10 on this map), then FURTHEST (the spawn farthest from where you died)
                  and RANDOM. The pick is underlined and kept for later deaths (FURTHEST until you pick); once
                  the respawn delay is over, pressing a key spawns you there straight away.
                  Dying cuts straight to TV static (random gray 2x2 blocks at 25% brightness, ~30 new frames a
                  second) behind the HUD and this list; every game sound is cut until you respawn and only a quiet
                  static hiss plays.

ONLINE
  One player picks HOST GAME (UDP port 27960; the menu lists your addresses). The other types the host's
  address into JOIN and presses Enter. On one PC you can run two copies and join 127.0.0.1. Over the internet
  the host must forward UDP 27960. Each side moves its own player, the shooter judges hits, and the hit is
  sent to the victim. Settings are saved to duel.cfg next to the exe.

PLAYER MODEL
  The players are a Mixamo character, Heraklios (uploads\Idle.zip.001-003, an FBX with a 181-frame idle), plus
  the clips in uploads\ (Run_Forward/Backward/Left/Right, Jump, Death). In Blender, tools\export_model.py turns
  them into assets\heraklios.mdl (format v4: vertices in game units, 4 bone weights each, per clip a 3x4 skin
  matrix per bone per frame, the right hand's path for the gun, and the skeleton: every bone's name, parent and
  bind-pose joint position, for the ragdoll) and assets\heraklios.jpg (the diffuse map). build.bat re-runs the
  export (via obj\, copied over only on success) whenever assets\heraklios.log doesn't say "exporter v4":
    blender -b -P tools\export_model.py -- obj\idle\Idle.fbx assets\heraklios 1024 single
      run_f=uploads\Run_Forward.fbx run_b=uploads\Run_Backward.fbx run_l=uploads\Run_Left.fbx
      run_r=uploads\Run_Right.fbx !jump=uploads\Jump.fbx !death=uploads\Death.fbx
  In game the clips cross-fade: idle, a 4-way run blended by which way the player is actually moving (sped up
  or slowed with speed, all four sharing one stride phase), the jump pose while airborne, and on death the
  body GIBS (model.h gibStart / gibDraw, replacing the ragdoll):
  BLOOD (game.h bloodStream / bloodSplash): goochie's red ink stain sheet (uploads\red-ink-stains_1017-9219.png,
  copied to assets\blood_stains.png, resource 109) is cut at startup into its separate blobs (model.h
  buildBloodAtlas: connected red regions, un-mixed from the white paper, packed into layer 3 of the skin texture
  array). Every blood particle is one random blob as a rotated billboard, droplets and big splats mixed. A
  hitscan hit (rail 70, shaft 8 per tick, shotgun 7 per pellet) throws a dense tight stream on through the
  target along the shot; a projectile hit (rocket / grenade 90 direct, plasma 22, splash 25 + damage/2)
  bursts a splash out the way the blast pushed. No dissolve: every drop stays full size for its short life
  (0.3-0.8 s) and then shrinks out fast over its last 0.14 s. Each keeps the angle it was born with (no
  spinning) and drags a tapered solid trail in the same red (up to ~5 drop sizes long, from its last ~0.1 s). Drops stop where they hit the world. A kill
  (game.h gibFx) bursts 260 splats out of the whole body in every direction, carried a little with the
  knockback. The sheet's colors are squeezed into a bright red range so the grade never crushes them to black.
  GIBS: the body's triangles exactly as drawn the frame it died are cut into chunks (by which ~9-unit cube of the
  body each triangle's middle falls in, a few dozen chunks). Each chunk flies off with the velocity the body really
  had (its own movement plus the hit's knockback, x0.8-1.3), a burst outward from the middle of the body and a
  little up, spinning, under gravity, and stops at the floor it died on. They go in a SCREEN-SPACE DISSOLVE
  (shaders\skin.frag): whole blocks of screen pixels (about 3 px at 720p, 4 at 1080p) drop out by a hash of the
  block and the chunk, so the pattern crawls as a chunk moves across the screen, and the blocks next to go glow
  white-hot. The dissolve sweeps the body along the knockback: chunks on the side the hit came from go first, the
  far side last. The chunks get no outlines (skin.frag marks them with scene alpha 0.4 and post.frag skips the
  outline on and around those pixels). Everything is gone after GIB FADE MS (600 ms by default; F3 DEATH). -shot writes
  shots\duel_ragdoll.png / duel_ragzoom.png with a body mid-gib.
  THE BONES (goochie): the skeleton isn't dissolved. At death the F4-fitted skeleton is posed like the body's
  last frame and broken into pieces (skel.h boneBurstStart). Not every joint breaks: each one rolls whether it
  keeps hold of its parent (skel.h boneStickChance): fingers, toes and end bones 95%, wrist / ankle 55%, elbow /
  knee / spine links / neck 50%, skull 45%, upper arm 35%, shoulder / hip 25%. Every joined run of bones is one
  rigid clump (a whole arm, a hand on its forearm, a skull on a spine...) that never comes apart, not even when it
  hits the world; a clump tumbles slower the bigger it is. It's traced from its middle and from its leading point
  (so a limb's end hits the floor instead of sinking in), and every bounce damps its speed (45% back off the
  surface, 70% along it) and spin, knocks it into a fresh tumble (harder hits more), and throws a splash of blood
  off the surface, randomly over the half sphere facing away from it (more drops for a harder hit). It settles
  once it's slow on something floor-like or has bounced 10 times. Blood drops are drawn as a teardrop: the trail
  starts as thick as the drop itself and tapers to a point (about 3.5 drop sizes long), not a ball with a thin tail. The pieces explode out from the body's
  middle, hard and high, pushed mostly the way the killing blow went (killer -> victim; game.h gDeathDir), on top
  of the body's velocity, spinning, under gravity (a SHAFT kill doesn't burst them: every bone keeps the player's
  speed and direction of movement at death, from before the killing tick's knockback, plus one shared throw of
  450 u/s along the killing blow and a 220 u/s lift, identical for every bone, no spin, and falls; for SHAFT
  BONES HOLD MS (F3 DEATH, 250 by default, 0 = off) the skeleton flies as one rigid piece, every bone at its
  offset, and comes apart when the time is up or a bone would hit the world), bouncing off the world (traced) until they settle, each
  leaving a blood trail (a splat every 7 units it travels). They're client-side only and outlive the respawn:
  each bone stays at least 10 s no matter what, then lingers until it has been out of your view (off screen or behind a wall) for 0.3 s and only then
  despawns, never while you can see it (skel.h boneBurstsDraw; a cap of 24 bursts drops the oldest).
  The old ragdoll (below) is still in src\ragdoll.h but no longer used:
  RAGDOLL (src\ragdoll.h, rewritten from scratch on the real skeleton): 16 particles sit on the actual joints,
  found by bone name: pelvis (Hips), mid spine (Spine1), neck, top of the head, shoulders, elbows, wrists, hips,
  knees, ankles. They form 11 bodies: two rigid torso halves (pelvis / mid spine / both hips, and mid spine /
  neck / both shoulders, sharing the mid spine as a ball joint), the head, upper arms, forearms, thighs and
  shins. Every skin bone rides on one body, by walking up its bone names: hands and all fingers are frozen onto
  the forearm, feet and toes onto the shin, in exactly the pose they died in (no physics of their own). The pose
  is frozen the instant the player dies; no animation touches the body after that.
  Joint limits, solved with the stick constraints in every pass and measured in the parent body's current
  frame: the spine bends at most 40 degrees, the neck 45, the upper arm stays within 100 degrees of straight out
  (never in through the chest), the thigh within 80 degrees of down-and-a-bit-forward, and elbows and knees are
  one-way hinges (0-150 degrees, in the plane they were bent in at death, or forward / backward when they died
  straight). Every limit starts at least as wide as the death pose needs, so nothing snaps on the first frame.
  The torso halves get their turn by best-fit rotation of their 4 particles; a limb or the head by turning its
  parent's frame the shortest way onto its new direction, so limbs never twist on their own. Verlet at a fixed
  240 Hz with 8 passes, gravity, the body's own velocity at death (the hit's normal knockback included; no extra
  throw, topple or jiggle), and swept collision against the map with thickness: a box on every joint (6 units
  at the torso down to 2.5 at the wrists) and on the middle of every limb and the head (5.5 head, 5 thighs, 3-3.5
  arms / shins), so bones lie on the floor along their length. A hit leaves the bone touching the surface (never
  popped out past it) and becomes a contact plane that the constraint passes respect too, so sticks can't push a
  limb back into the floor; touching kills the bounce (velocity into / out of the surface dropped) and adds
  friction. Speeds are capped at 2500 ups, and once everything has barely moved for half a second (after the
  first second) the corpse goes to sleep and stops simulating. Everything runs in the drawn shape's space (the 125% width applied), so
  a body keeps its proportions lying down. -shot writes shots\duel_rig.txt (the joints and which bones ride on
  which body) and shots\duel_ragdoll.png / duel_ragzoom.png (a fresh corpse up close).
  (goochie tried a UE5-skeleton soldier, uploads\duel_skel.fbx via tools\export_ue5.py into assets\duel_skel.*,
  then went back to Heraklios; those files are kept but not built in.)
  Both go into the exe as resources; the game decodes the JPEG with Windows' WIC, builds mipmaps, and skins the
  mesh on the CPU each frame.
  Players are shaded with matcaps: enemies the shiny green one (assets\matcap_green.png, hue-rotatable with
  ENEMY HUE), friendlies (you) orange. A matcap is a picture of a lit sphere;
  the shading is hughsk's matcap.frag / matcap.glsl (github.com/hughsk/matcap): the eye ray reflected off the
  normal in view space picks the spot on the sphere, and that texel is the color (no texture or lights on top).
  assets\matcap_red.png (resource 106) is the enemy one. The friendly one is assets\matcap_orange.png (resource
  105), taken from uploads\matcap_orange.png or uploads\orange.png; until that exists the game recolors the red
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
  (sizes, rows used, resets) with a pickup message on screen. -shot also saves shots\duel_textzoom.png, a 4x zoom of HUD text. Each text size is rasterized by GDI at its real pixel size the first time it's used
  (no scaling) and drawn one texel per pixel. Text is always white, with a solid black shadow extruded straight down
  and to the right from every letter, the same everywhere on screen (2 pixels x the UI scale by default, stamped
  at every pixel so it's one continuous shape). All shadows of a UI layer go down before all its
  letters (textFlush), so shadows never cover other text;
  characters it lacks fall back to a built-in 5x7 font at a whole-number scale. Fog lives in shaders\fog.glsl (shared by the world, map and skin shaders).
  After building, build.bat runs "duel.exe -selftest obj\selftest.txt" (headless, no window) and prints it:
  spawns clear and landing, run speed, the jump pad, every teleporter, bot routes, and a 60 s bot roam.
  Then "duel.exe -shot shots\duel" renders two frames in a hidden 1280x720 window (the bot standing still, you in
  third person, then first person) and saves shots\duel_third.png and shots\duel_first.png.
