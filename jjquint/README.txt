JJQUINT
=======

A first-person microgame party. One word flashes on screen, you get about five seconds to do it,
everybody on the floating arena does it at the same time with a pop gun in hand. Fail and you lose
a heart. Every five games the tempo goes up. Every fifteenth game is a boss. Last one standing wins.

Play against bots on your own, or host online and up to 7 friends join (empty seats are bots).


RUN
  jjquint_prebuilt.exe        (needs a graphics driver with Vulkan 1.3)


CONTROLS
  W A S D         move
  mouse           look
  left click      shoot (hold for auto)
  space           jump
  ctrl / c / shift  crouch
  tab             scoreboard
  esc             menu
  f11             fullscreen / window
  f12             screenshot

  Out of hearts? You become a ghost and fly around (space up, ctrl down) until the match ends.
  Shooting another player knocks them back. In any game. Even FREEZE!. Especially near the edge.


THE MICROGAMES
  SHOOT!          pop a balloon (there are only a few more than there are players)
  DON'T SHOOT!    a target dances in front of you; keep your finger off the trigger
  JUMP!           a sweeper arm spins around the arena at ankle height
  DUCK!           ...and at head height
  FRAG!           hit another player (versus only)
  GET IN!         be inside the shrinking circle when the fuse runs out
  STAY ON!        the floor turns into tiles that drop away; don't fall
  FREEZE!         the big eye is watching; don't move
  KEEP MOVING!    the floor is lava; never stand still
  CATCH!          stars fall from the sky; touch one (not enough for everyone)
  DODGE!          cannonballs roll across from the rim; jump the low ones, duck the high ones
  FIND IT!        a few golden bells are hidden around, under and above the arena; shoot one
  CLIMB!          be on top of a staircase at the end
  ONE SHOT!       clay pigeons fly over; you get exactly one bullet
  STAND ON ...    the floor is four spinning colours; be on the right one at the end
  SHOOT x12!      mash the trigger twelve times
  SMASH THE SHOP! shelves of vases, plates and jars; everyone has to break every last one, together
  BULLSEYE!       a spinning dartboard; hit the very middle
  SPIN!           turn around twice
  WATCH IT!       keep your crosshair on the UFO when time runs out
  HOT POTATO!     someone holds a fizzing bomb; shoot a player to pass it on (versus)
  HIGH FIVE!      touch another player
  JUMP OFF!       be off the edge when time runs out
  HIDE!           a giant eye opens at the end; be behind a crate
  SHOOT <COLOR>!  pop only balloons of that color; a wrong one fails you
  TOUCH THE FLAG! run to the flag
  DON'T LOOK!     a gorgon floats around; don't look at it
  GET HIGH!       jump on a glowing pad for a super jump; be up high at the end
  SHRINK!         the floor shrinks under everyone; stay on it
  WHACK!          moles pop out of holes; shoot one
  WATCH YOUR STEP! mines flash for a moment then vanish; reach the green zone without stepping on one
  BOSS!           a giant purple head sprays rings of orbs; everyone shoots it down together
                  (three orb hits and you're out of that one)


ONLINE
  Host: menu > host online. The game listens on UDP port 28577. Tell friends your IP address
  (on another network you need to forward UDP 28577 on your router to this PC).
  Join: menu > join, type the host's address (1.2.3.4 or 1.2.3.4:port), press enter.
  The host's settings decide the bots. People who join mid-match get a full set of hearts.

  How it works: the host owns the clock, which game is on, its random seed, the hearts and scores.
  Everything a microgame does (balloons, sweepers, cannonballs, tiles, the boss) is a pure function
  of (game, seed, time), so every PC simulates it itself and only the clock has to travel. Each player
  moves themselves; contested things (who popped the balloon, who hit whom, boss damage) go to the
  host as acknowledged events and the host decides.


SETTINGS (menu > settings, saved to jjquint.cfg)
  name, number of bots (0-7), bot skill, mouse speed, invert, field of view, volume, music,
  pixel size (240 / 300 / 360 / 480 lines), fullscreen, vsync.


BUILD
  build.bat
  Uses Visual Studio / Build Tools (found with vswhere), falls back to g++ (MinGW).
  Raw C++17 and Vulkan 1.3, no libraries: vulkan-1.dll is loaded at runtime and the Vulkan headers
  are vendored in vkheaders\. Shaders are GLSL in shaders\ and are compiled to SPIR-V headers in
  src\spv\ (embedded in the exe). If the Vulkan SDK's glslangValidator is installed, build.bat
  recompiles them; otherwise the committed SPIR-V is used.
  On success the exe is copied to jjquint_prebuilt.exe.

  Developer extras: jjquint.exe --selftest --log out.log runs a headless test (physics, a full
  8-bot match, every microgame won by bots, host + client over loopback UDP, audio).
  --micro N starts straight into microgame N (0-31) for testing.


SOURCE
  src\main.cpp     window, raw mouse input, camera, drawing, HUD, menu, self test
  src\game.h       rules, the 32 microgames, bots, player physics, netcode
  src\render.h     Vulkan renderer (low-res picture, per-vertex light, post pass)
  src\meshes.h     every model, built from boxes, spheres, frustums and a torus at startup
  src\audio.h      synthesised sound effects and a live chiptune band that speeds up with the game
  src\net.h        UDP sockets and a small reliable-event channel
  src\ui.h         5x7 bitmap font and rectangles
  shaders\         GLSL source
