ZEGGLE
======

An endless peg drop. Your yellow ball falls forever through a field of white pegs, slanted bars, spinners and
bumpers. A red ceiling of teeth chases you down; if it catches you, it's over. The camera is locked on the ball.
The side walls wander: slopes, ledges that jut in and back out, bumpers set into the wall, and every so often a
strip of red spikes. Everything that can kill you is red.

Shoot pegs or bounce into them to pop them. Chain pops quickly for a combo: each peg is worth 10 x combo, and the
notes climb a scale as the combo grows. Every popped peg adds XP to the bar at the bottom right away; fill it to level up. Each level
blows every peg on screen into 1px rainbow fireworks, pauses the game and offers 3 permanent powerups (for this run).
Every 25-75m a solid barrier of gray X pegs spans wall to wall with no gaps; you have to bounce, shoot or dash your
way through it. It starts as 1 row and gains a row every 150m (up to 8). Its pegs give nothing, but pop EVERY peg
in a barrier for a full refill: max ammo, all dashes, and your shields back up.
X pegs (a darker shade of the current wall) also start showing up among the normal pegs past ~80 m (up to ~45% of them by ~1500 m). They pop like
any peg but give no XP and never drop ammo.

UFO MINIBOSS
  At 500 m a UFO slides in from the side and hugs the bottom of the screen, patrolling left and right between the
  walls. Every 2 s it drops a RED peg: touching one kills you (a shield eats it), but you can shoot them. Shoot the
  UFO itself down (health bar under it; missiles hit hard) for big XP and score. If you don't, it gives up after
  50 s. The next one comes 750 m after a kill (500 m after one leaves), with more health each time.
  Phase Dash (level-up powerup, 3 levels): for a moment after each dash you pass through 1/2/3 red pegs, which pop
  and give XP instead of killing you.

PEG SHAPES (pop every peg in one; each pop flings the shape's symbol off the HUD: green plus, blue shield,
yellow thunderbolt, orange star)
  Yellow line    4 touching pegs, common, +1 per 400 m refills 1 dash
  Green circle   8 pegs, spinning, ~every 100 m       a 3-card SMALL UPGRADE pick
  Blue square    8 pegs, spinning, ~every 100 m       +1 shield charge
  Orange X       9 pegs, spinning, ~every 150 m       every peg on screen bursts into orange fireworks, and
                                                      unlike the level-up burst those pegs DO give XP
  Shapes grow every 400 m: circles +2 pegs (max 24), squares +1 per side (max 24), X's +1 per arm (max 25).
  They are tight (no gap the ball fits through) and survive the level-up fireworks.
  The XP bar always starts empty after a level-up. The first 5 levels come quickly (6 to 20 XP), after that
  each level costs a lot more (44, 76, 116, 164, 220 ...).

DASHES
  You start with 2 dashes and they do NOT come back on their own. Yellow lines (and the Rush upgrade) refill it.
  Extra Dash raises how many you can hold; Quick Dash shortens the wait between two dashes.

CONTROLS
  Hold left mouse     auto-fire toward the mouse (the yellow ring crosshair)
  Hold right mouse    time slows to 1/10 and an arrow appears around the ball (aim with the mouse)
  Release right       dash in the arrow's direction (uses a dash charge; see DASHES)
  Level up            click a card or press 1 / 2 / 3
  R                   restart
  F11 / Alt+Enter     fullscreen
  Esc                 leave fullscreen / quit

HUD
  Top centre          distance to the red ceiling (red arrows blink when it's close)
  Right               minimap of the whole run: a line every 500 m, red spike strips, the red ceiling, you in yellow
  Bottom              XP bar and level

SMALL UPGRADES (stat bumps, only offered by green circles)
  Rapid Fire, Long Shot, Quick Dash, Extra Dash, Wisdom (+XP), Lead Ball (fall faster),
  Dull Teeth (slower ceiling), Bandolier (more ammo).

POWERUPS (level-up picks; each stacks up to its max level)
  Spread Shot, Piercing, Ricochet, Big Shot, Homing, Explosive,
  Chain Pop (popped pegs zap neighbours that can chain again; 5 levels: 25% > 40% > 55% > 70% > 85% chance,
  longer reach, 2 zaps per pop from lv3 and 3 from lv5), Orbiter (satellites that pop pegs),
  Shockwave (dashing pops every peg around you), Shield (each pick = one single-use charge that blocks a spike or
  ceiling hit, no recharge), Super Bumpers.
  "Every Nth" upgrades (3 levels each, N drops per level):
    Blast Rounds   every Nth peg you shoot explodes        5th > 4th > 3rd
    Bump Bomb      every Nth peg you bounce off explodes   4th > 3rd > 2nd
    Jackpot        every Nth peg gives double XP           5th > 4th > 3rd
    Scavenger      every Nth peg refills some ammo       8th > 6th > 4th
    Slug           every Nth shot is a huge piercing slug  6th > 5th > 4th
    Rush           every Nth combo hit refills a dash      10th > 8th > 6th
    Backfire       every Nth shot also fires backwards     4th > 3rd > 2nd
    Missiles       every Nth shot also launches a homing   8th > 6th > 4th
                   missile that blows up on impact
  Spike Breaker (each pick = 1 charge): touching a wall spike trap smashes the whole strip instead of killing
  you. It does nothing against the falling ceiling.

AMMO
  Shots vanish once they fly a little past the edge of the view, so nothing off screen gets popped.
  Shots strobe green/yellow every frame. You start with 40 bullets. Ammo pegs (little ammo crates) refill 14 shots the instant
  they pop (Bandolier makes it more).

LOOK
  1-bit pixel art with 16x16 sprites (src/sprites.h): white on black, the player is yellow, danger is red.
  The walls are the layers of the earth, a new texture and tint every 250 m: the shaft's bricks, topsoil, clay,
  cobbles, slate, crystal, basalt, magma rock (then the deep layers repeat). The depth marker names each new layer.
  Rocks, gems (with a glint) and skulls are set into the walls here and there.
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
  The text font is assets\Early_GameBoy.ttf, embedded in the exe as a resource (src\zeggle.rc). At startup GDI loads
  it from memory, the game finds the pixel size it renders perfectly at, and rasterizes it into 1-bit glyphs.
  If it can't load, the built-in 3x5 font is used.

SOURCE
  src/main.cpp    window, input, main loop
  src/vk.h        Vulkan setup: one pipeline into a 640x360 image, nearest blit to the window
  src/draw.h      2D shape batching + text
  src/font.h      loads the embedded TTF through GDI into a 1-bit glyph atlas
  src/sprites.h   the 16x16 sprites
  src/game.h      generation, physics, shooting, dash, powerups, the chasing ceiling, HUD
  src/audio.h     tiny synth
