WARR
====
Command a war from the map table. You are the general: you never move a soldier yourself.
The battle plays out live on the field above; below it is your war table, a paper map
with wooden tokens. Push the tokens and your orders travel to the regiments: by runner
and horseman in early ages (they can be killed on the way and the order is lost), then
telephone, radio and datalink. The table only shows what your army can see.

Run warr_prebuilt.exe.

MODES
  New Nation (story)  Start as a Stone Age tribe among four rival peoples. Each season pick
                      one neighbouring province to attack while rivals hit your borders.
                      Command a front yourself or delegate it. Land feeds research, and
                      research brings new ages of war. Hold 70% of the land or take every
                      rival capital to become the superpower. Lose your capital and you fall.
  History             12 battles: Kadesh, Marathon, Thermopylae, Gaugamela, Cannae, Hastings,
                      Agincourt, Waterloo, the Somme, Kursk, 73 Easting, and Olympus Mons
                      (2187). Pick either side. These are not balanced; they are as they were.
  Skirmish            Pick an age, field type, climate and army size, then muster your army.
                      Maps are random but mirrored and budgets equal, so the odds are even.
  Online 1v1          One player hosts (UDP port 27183), the other types the host's address.
                      Deterministic lockstep, so both games run the same battle.
  AI vs AI (watch)    Two computer generals fight while you watch with the whole map
                      revealed. Pick an age for each side (they can differ: knights vs
                      tanks), or a historical battle. Speed buttons x0.5-x4, pause, and it
                      can roll straight on to the next battle by itself.
  Tutorial            A small guided battle that teaches every control.

THE AGES
  Stone Age, Bronze Age, Classical, Medieval, Gunpowder, Great War, World War, Modern, Future.
  Each has its own regiments, general, way of sending orders, war table and command cards.

New here? Pick TUTORIAL on the main menu: a small guided battle that walks through
every control one step at a time.

CONTROLS (BATTLE)
  Left click            select a token (on the table) or soldiers (on the field)
  Shift + click         add to the selection
  Left drag             box select
  1-9 / 0               select a regiment by the number on its token / the general
  Ctrl + A              select the whole army
  Right click ground    advance there (fight on the way)
  Ctrl + right click    march there (fast, no stopping)
  Right drag            draw the line the selected regiments should form on
  Right click an enemy  attack it
  H / F / R             hold (dig in over time) / fall back to the general / change formation
  Z / X                 command cards (barrages, smoke, recon, rally...); left click aims
  Doctrine buttons      target priority, stance, and how hard to spend lives
  Deploy phase          drag tokens inside the blue zone (or select + right click),
                        then BEGIN BATTLE (or Enter)
  Orders still on their way show as a dashed line on the map, with the arrival time
  in the regiment panel.
  TAB                   layout: split / field only / table only
  WASD or arrows        pan the field camera (the map in table-only layout)
  Q E, wheel            turn, zoom the field; wheel over the table zooms the map
  Middle drag           orbit the field / slide the map
  Space                 look at the selection
  P, + / -              pause, speed (not online)
  Esc                   menu (resume, surrender, leave)
  F11 or Alt+Enter      fullscreen,  F12 screenshot,  Ctrl+N music on/off

HOW BATTLES ARE WON
  Each army has resolve. It drains as men fall, when the general is killed, and while the
  enemy holds more of the three objectives (A B C). At zero the army breaks.
  Spears and pikes stop cavalry, cavalry runs down missile troops and guns, missiles wear
  down infantry, armour shrugs off small arms. Regiments rout when hurt, flanked or alone;
  routed tokens fall over on the table and may rally near the general.

BUILD
  build.bat finds Visual Studio (or its Build Tools) via vswhere, otherwise g++.
  It builds warr.exe and copies it to warr_prebuilt.exe. If the Vulkan SDK is installed it
  recompiles shaders\ into src\spv\ first; otherwise the committed SPIR-V headers are used.
  Optional: create obj\selftest.flag to run every age and every history battle headless
  after building (report in warr_selftest.txt).
  Raw C++17, Win32 and Vulkan (vulkan-1.dll loaded at runtime), no other libraries.
  Command line: --shot file.png --frames N --state 1..4 --era 0..8 --layout 0..2 for screenshots.
