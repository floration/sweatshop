ZEGGLE
======

An endless peg drop. Your yellow ball falls forever through a field of white pegs, slanted bars, spinners and
bumpers. A ceiling of teeth chases you down; if it catches you, it's over. The camera is locked on the ball.
The side walls wander: slopes, ledges that jut in and back out, bumpers set into the wall, and every so often a
strip of spikes (touch them and you're dead).

Hit pegs to light them (they pop a moment later). Chain hits quickly for a combo: each peg is worth 10 x combo,
and the notes climb a scale as the combo grows.

CONTROLS
  Hold left mouse     time slows to 1/10 and an arrow appears around the ball (aim with the mouse)
  Release             dash in the arrow's direction (1 second cooldown, shown as a ring around the ball)
  R                   restart
  F11 / Alt+Enter     fullscreen
  Esc                 leave fullscreen / quit

LOOK
  1-bit pixel art with 16x16 sprites (src/sprites.h): white on black, the player is the only yellow thing.
  The game renders at a native 640x360 and is blown up with nearest-neighbour at the largest whole-number scale
  that fits the window (letterboxed). Fades and see-through things are ordered (Bayer) dithering, never blending.

PLAY
  Run zeggle_prebuilt.exe. Needs a GPU with Vulkan 1.3 (any recent driver).

BUILD
  build.bat   finds Visual Studio / Build Tools via vswhere (falls back to g++), builds zeggle.exe and copies it
              to zeggle_prebuilt.exe. If the Vulkan SDK's glslc is installed the shaders in shaders\ are
              recompiled into src\spv\*.inc, otherwise the committed SPIR-V is used.
  Raw C++17 + Vulkan (vulkan-1.dll loaded at runtime, headers in vkheaders\), Win32 window/input, waveOut synth
  audio. No external libraries.

SOURCE
  src/main.cpp    window, input, main loop
  src/vk.h        Vulkan setup: one pipeline into a 640x360 image, nearest blit to the window
  src/draw.h      2D shape batching + 3x5 pixel font
  src/sprites.h   the 16x16 sprites
  src/game.h      generation, physics, dash, the chasing ceiling, drawing
  src/audio.h     tiny synth
