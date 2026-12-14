MUSKISM
=======
A launch game in the old flash tradition (fling the guy, buy upgrades, fling him further), about one man's
career and its logical conclusion: becoming the immortal leader of the universe.

Fling a certain rocket billionaire off a ramp. Every launch pays out for distance, altitude, the Dogecoins,
satellites and crypto vaults you grab, career milestones, and stunts. Spend it on eight upgrade lines,
then fling him again.

The road runs through five places: the Pretoria savanna, Canada, Silicon Valley (past the Gigafactory),
Texas (past Starbase) and finally the Gulf, where you can skip across the water like a stone.
The career runs along the road and up the sky:
  1989 Canada, 1999 Zip2, 2000 PayPal, 2002 SpaceX, 2004 Tesla, 2008 Falcon 1, 2018 Boring Co.,
  2019 Cybertruck, 2022 the bird app (= reaching space), 2025 Starlink, 2031 the Moon, 2040 Mars,
  2077 Jupiter, 2500 the Galaxy, and FOREVER: the Throne of the Universe, three million metres up.
The throne bounces you back unless you bought MIND UPLOAD (IMMORTAL) under LIFESPAN.

Upgrades
  LAUNCHER  Garage Ramp -> Zip2 Slingshot -> PayPal Catapult -> Ludicrous Mode Rail -> Mechazilla Chopsticks -> Hyperloop Mass Driver
  WINGS     lift for gliding: hold UP to pull up, DOWN to dive
  ENGINE    rocket thrust while you hold SPACE (the jetpack and flame change with every tier)
  FUEL      seconds of rocket burn
  LIFESPAN  how long you survive above the sky before you die of old age (the last level never runs out)
  WARP      exponential acceleration in space while you hold SPACE, costs no fuel
  ARMOR     how much speed you keep when you smash into things
  MAGNET    an aura that pulls loot in from further away

Scoring extras
  COMBO       grab loot quickly in a row; every 5 raises the multiplier (up to x4). Getting hit resets it.
  FLIPS       spin a full loop in the air (UP/DOWN) for a stunt bonus
  SKIPS       hit the Gulf at a shallow angle and speed to skip across it
  SONIC BOOM  break Mach 1 inside the atmosphere
  PERFECT     launch at the very top of the power bar: +12% speed and a slow-motion moment

Things in the air
  Gold coins, satellites, black X vaults   money
  A red roadster in orbit                  a lot of money
  Red cans                                 fuel
  Cyan rings / purple wormholes            speed boost
  Green $ balloons                         bounce up + money
  Red SHORT blimps, blue birds, asteroids  slow you down
  SEC saucers                              slow you down and fine you 10% of the run's loot
  Cybertrucks parked along the road        bounce pads

Controls
  UP / DOWN (W / S)    aim on the launcher, tilt and flip in flight
  SPACE                launch (at the top of the power bar for a PERFECT launch), then hold for rocket / warp
  SHIFT or left mouse  also rocket / warp
  B                    bail out and cash in
  ESC / P              pause (title from the shop)
  Shop: arrow keys + ENTER, keys 1-8, or the mouse to buy; SPACE or the LAUNCH card launches
  Results: hold SPACE to count faster
  M                    music on/off
  F11 or ALT+ENTER     fullscreen
  DEL twice on the title screen wipes the save

Progress is saved to muskism.sav next to the exe (saves from the first version carry over).

Under the hood
  Everything is drawn as triangles into a 4x MSAA HDR target with a parallax 2.5D landscape (real
  perspective depth layers, so mountains linger while the ground falls away), then a bloom pass
  (threshold + two separable blurs at quarter resolution) and a composite pass with speed zoom-blur,
  impact chromatic aberration, grading, vignette, film grain and flashes. Text is a signed-distance-field
  font baked at startup from Arial Black and Segoe UI. The interface is drawn crisp on top.
  Music is a live synthesised sequencer (pad, FM e-piano, arp, lead, bass, drums) whose instruments
  crossfade between shop, flight, space and victory moods, through a ping-pong delay and a reverb.

Building
  Run build.bat. It finds Visual Studio (or the Build Tools) through vswhere, falls back to g++, builds
  muskism.exe and copies it to muskism_prebuilt.exe. If the Vulkan SDK is installed it first recompiles
  shaders\ into src\spv\*.h with glslangValidator; otherwise the committed SPIR-V headers are used.
  Raw C++17 and Vulkan 1.3 (vulkan-1.dll is loaded at runtime), Win32 window/input, GDI for baking the font,
  waveOut for synthesised sound. No external libraries.

This is a parody. It is not affiliated with or endorsed by any real person, company, rocket or bird.
