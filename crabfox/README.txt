CRABFOX
An endless forward-scrolling bullet-hell rail shooter. You are a flying crab over a sunset sea.
Raw Win32 + Vulkan 1.3 in C++, no libraries. Run crabfox_prebuilt.exe to play without building.

CONTROLS
WASD          fly
mouse         aim the crosshair (the claws fire where it points)
left click    claw laser, hold for auto fire. Hitscan: it hits the instant you shoot
space/shift   barrel roll: a quick dodge, nothing can hit you while you spin (1.1 s cooldown)
E / right click   next comms line      ENTER   skip the intro briefing
esc           pause (Q in the pause screen gives up)
- / +         volume, M mutes
F11           fullscreen (alt+enter too)
F12           screenshot next to the exe

LEVELS
Level 1, the CORAL DEEP: under water. God rays slant down from the surface, blue fog closes in,
caustics crawl over the sand, and kelp, coral and glowing anemones scroll past. Pop the first
Big Puff and you swim up into level 2, the SUNSET SEA, which goes on forever.

COMMS
Every run opens with a radio briefing from your squad: Cmdr Barnacle (an old lobster who doesn't
understand a word they say), Shrimpy and Octavia (who only speak in brainrot), and Big Puff cutting
in to trash talk. They keep chattering through the flight: when you get hit, clear a formation,
max the chain, graze a lot, pop Big Puff, or crack your shell.

HOW IT PLAYS
Enemies arrive in groups and formations (line, V, arc, grid, rotating ring, column, diamond,
wave). They come in from far ahead, from the sides, from the sky, or rise out of the sea.
They hold station a fixed distance ahead of you and throw bullet patterns, then peel off one by
one (they flash and a red ring locks on) and dive at you. Shoot them on the dive for double points.
  darts     aimed 3-way and 5-way fans
  spinners  rotating spiral streams
  jellies   rings that curl as they come at you
  lancers   fast aimed streams
  BIG PUFF  turns up every 80 s or so: double spirals, walls of bullets with one gap,
            flower rings, wide aimed fans. Popping it mends 2 shell and clears every bullet.
Only the crab's soft centre counts against bullets (the pink dot that shows when bullets are
close). A bullet that crosses your plane within about 1.7 units of it without hitting is a
graze: +10 points. F1 opens the debug settings (the game holds still): "impact rings" (off by default) draws
rings on your plane where bullets about to arrive will cross it. Saved in crabfox.cfg.
MUSIC: both tracks are original and were made in REAPER (through usbTypeF's claude_bridge.lua) with the
sampled instruments in usbTypeF's library ("I:\AI LAB\Studio\lib", ReaSamplOmatic5000 track templates).
The sessions are "I:\AI LAB\Studio\bridge\Crabfox_Coral_Deep.rpp" and "Crabfox_Sunset_Sea.rpp".
  Coral Deep (underwater, 72 bpm, 32 bars, ~107 s loop): warm analog pad, string ensemble, ooh choir on the
  second half, fretless bass, sine sub, a tine e-piano figure through a delay, glockenspiel, pan flute lead,
  brush kit, shaker and triangle, bell-pluck bubbles, a dark drone, one shared ReaVerbate.
  Sunset Sea (surface synthwave, 140 bpm, Am F C G, 32 bars, ~55 s loop): 808 kick, snare+clap and hats,
  analog pluck bass, sine sub, synth-pluck arpeggio, string machine, saw lead in the second half.
  Tidepool Breaks (music\tidepool_breaks_loop.ogg, session Tidepool_Breaks.rpp): a 5:39 underwater liquid
  jungle loop, 170 bpm in F minor. Not in the game yet: at 32 kHz stereo it would make the exe about 20 MB.
Each render holds the piece twice; tools\bake_music.ps1 cuts the loop from the second pass (so tails wrap
seamlessly) and packs it as 32 kHz stereo IMA ADPCM into assets\music_*.cfm / src\music_*.inc.
The game crossfades between them when you surface. F9 starts/stops recording the game's actual
sound output to crabfox_rec.wav (next to the exe); crabfox.log reports audio underruns on exit.
--shots writes test_results\seam_*.wav (the loop point of each track) and logs the seam size.
TREASURE: three chests sit on reef tops somewhere in the Coral Deep (gold bracket when in range).
Shoot one 3 times to pop it open: a gold coin spins up out of it and flies to you (+2500 x coins).
New enemies get a rectangular bracket that snaps in round them. When a bracket starts spinning and
blinking, that enemy is about to fire (red: it's winding up to dive at you).
Chained kills build a multiplier up to x8. Wipe out a whole formation for a bonus.
You have 6 shell. It gets harder the longer you last. Best score is kept in crabfox.sav.

BUILDING
build.bat compiles crabfox.exe with Visual Studio / Build Tools (found with vswhere) or g++,
then copies it to crabfox_prebuilt.exe. If the Vulkan SDK is installed it also recompiles the
GLSL in shaders\ into src\spv\*.inc; otherwise the committed SPIR-V is used.
Needs a GPU and driver with Vulkan 1.3.
The Vulkan headers live in vkheaders\. The fonts are baked in from assets\: Bigdex (by Khurasan, free for
personal use) for the HUD and menus, Bakso Sapi for what the squad says over the comms, and Determination
only to fill in the few characters Bigdex doesn't have (/ < > [ ] and so on).
LOOK: the N64 pipeline from carpet. The world renders at 360 lines. Lighting, fog and the matcaps' texture
coordinates are worked out per vertex (Gouraud, per-vertex fog, texgen) and the matcaps use N64 3-point
filtering. Then the RDP pass writes a 16-bit picture (5 bits a channel, magic-square dither, anti-dither,
divot filter) and the VI pass scales it up with 5-bit horizontal interpolation and gamma 1.15. The HUD goes
on after the VI at a whole-number scale, so text stays crisp. The sea and the water's surface are grids, so
the per-vertex fog has vertices to work with. Screenshots from --shots are window-sized.
Everything is smooth shaded. The crab and the enemy bullets use matcaps: assets\matcap_crab.png
and assets\matcap_red.png (goochie's red-magenta ball) are baked into src\matcap_*.inc (256x256 RGB)
on the first build.
Delete those .inc files to re-bake after changing a PNG.
If obj\autotest exists, build.bat also runs "crabfox.exe --shots": the game plays itself for 90
seconds and saves pictures and a log into test_results\.
