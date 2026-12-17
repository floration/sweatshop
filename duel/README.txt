DUEL
====
A 1v1 arena shooter in the Quake 3 mould. Three weapons, each with two attacks. Mouse 1 and mouse 2 spend the
same ammo and wait on the same refire timer, so a rail shot also locks the laser for 1.5 s.

  1  LASER / RAIL       M1 lightning beam, 768 range, 7 dmg every 0.05 s (1 cell)
                        M2 railgun, hitscan, 100 dmg, 1.5 s refire (10 cells)
  2  ROCKET / GRENADE   M1 rocket, 900 u/s, 100 direct + 100 splash, 0.8 s
                        M2 grenade, bounces, 2.5 s fuse or bursts on a player, 0.8 s
  3  PLASMA / SHOTGUN   M1 plasma bolts, 2000 u/s, 20 dmg + small splash, 0.1 s (1 cell)
                        M2 shotgun, 11 pellets x 10, 1.0 s (10 cells)

MOVEMENT (F4 or the menu switches VQ3 / CPM, as in DeFRaG)
  Both run Quake 3's pmove at a fixed 125 fps: gravity 800, jump 270, max speed 320, stop speed 100, step 18,
  overclip 1.001, crouch (box 16 high, 25% speed), velocity snapped to whole units every frame (why 125 fps
  jumps go higher), PM_CmdScale (holding jump in the air trims wishspeed), no ground friction for 50-200 ms
  after being knocked back.
  VQ3: ground accel 10, friction 6, air accel 1. Strafe-jump: W + A or D, turn the mouse into the strafe.
  CPM: ground accel 15, friction 8, air accel 1, air stop accel 2.5 when pushing against your velocity,
       A or D alone in the air = wishspeed 30 at accel 70 (sharp air turns), W alone = air control 150
       (steer velocity with the mouse), double jump +100 within 0.4 s of the last jump.
  The strafe HUD (CGaz style) under the crosshair shows where to aim with the keys you hold: dim green = gaining
  speed, bright green = the optimal angle zone. Toggle it in the menu.

Rules are Quake 3's: 125 health on spawn, health and armour over 100 tick down, armour soaks 2/3 of a hit,
your own splash hurts you for half but knocks you back fully (rocket jumps).

The test room: a hall with long ledges along the north and south walls (stairs at opposite ends), a centre
platform with stairs and two floating slabs either side, cover walls, two pillars, and high walkways on the east
and west walls reached by the orange jump pads. Mega health on the centre platform, red armour west walkway,
yellow armour east walkway, health and ammo on the ledges and floor.

CONTROLS
  WASD            move (strafe-jumping works; hold SPACE to keep hopping)
  SPACE           jump
  C or CTRL       crouch
  F4              physics VQ3 / CPM
  Mouse 1 / 2     the weapon's two attacks
  1 2 3           pick a weapon; Q swaps to the last one; mouse wheel cycles
  TAB             scores
  ESC             menu (sensitivity, FOV, volume, bot, fullscreen, host / join)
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
  The players are a Mixamo character (uploads\Idle.zip.001-003, an FBX with a 181-frame idle) plus the clips
  in uploads\ (Run_Forward/Backward/Left/Right, Jump, Death). In Blender, tools\export_model.py turns them into
  assets\heraklios.mdl (vertices in game units, 4 bone weights each, per clip a 3x4 skin matrix per bone per
  frame and the right hand's path for the gun) and assets\heraklios.jpg (the diffuse map):
    blender -b -P tools\export_model.py -- obj\idle\Idle.fbx assets\heraklios 1024 single
      run_f=uploads\Run_Forward.fbx run_b=uploads\Run_Backward.fbx run_l=uploads\Run_Left.fbx
      run_r=uploads\Run_Right.fbx !jump=uploads\Jump.fbx !death=uploads\Death.fbx
  In game the clips cross-fade: idle, a 4-way run blended by which way the player is actually moving (sped up
  or slowed with speed, all four sharing one stride phase), the jump pose while airborne, and on death the
  corpse plays the fall and stays until respawn.
  Both go into the exe as resources; the game decodes the JPEG with Windows' WIC, builds mipmaps, and skins the
  mesh on the CPU each frame. A rim glow in each player's colour (green you, red them) keeps them readable.

BUILD
  build.bat finds Visual Studio (or its Build Tools) with vswhere, falling back to g++, and builds duel.exe,
  then copies it to duel_prebuilt.exe. If the Vulkan SDK's glslc is installed the shaders in shaders\ are
  recompiled to SPIR-V in src\spv first; otherwise the committed ones are used. Needs a Vulkan 1.3 GPU driver.
  No external libraries: Win32 for the window, input, sound (waveOut) and sockets.
