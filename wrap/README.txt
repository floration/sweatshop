CURIO
=====
Start with a rock. End with a museum.

You have a rented shed, $220 and one lump of granite. Put it on display, open the
doors, and spend what people pay on something better to look at. Six kinds of
exhibits (minerals, insects, animals, fossils, artifacts, sky & space), 60 pieces,
twelve rooms and seven ranks, from Rented Shed to Wonder of the World.

Run wrap_prebuilt.exe. Needs Windows and a graphics card with Vulkan 1.3.


A DAY
-----
Mornings are for buying, placing and building; nothing moves until you open the
doors. Then visitors walk in, look around, get tired and thirsty, drop litter and
review you. In the evening the Ledger shows the money and what people said.

- Appeal brings visitors and lets you charge more. Better exhibits, better stands
  and floors, good condition and matching things in the same room all add to it.
- If the ticket costs more than the museum is worth, people turn round at the door
  ("balked") and the rest leave worse reviews.
- Your good name (the stars) follows the reviews. Benches, drinks, restrooms, bins
  and enough space keep it up.
- Ranks need appeal, exhibits and a good name. Each one opens rarer stock.
- Collections: certain pieces shown together in one room are worth a lot more.
  The Handbook lists them.
- Some sellers have fakes. Compare their papers with the Handbook before you pay,
  or hire a Registrar.
- Auctions, expeditions, loan requests by letter, advertising and the bank are
  there when you can afford them.
- Thieves come once you own something worth taking. Click them, or hire guards.
- Three days in a row in debt and the bank takes the keys.


CONTROLS
--------
Left click          select, buy, place, sweep litter, catch a thief
Right drag          turn and tilt the camera
Right click / Esc   cancel placing
Middle drag         slide the camera
W A S D / arrows    move the camera
Q E                 turn the camera
Wheel               zoom, or scroll a list
R                   turn what you're placing
Shift + click       place several of the same furniture
Space               open the doors, then pause and resume
1 to 6              Dealers, Storage, Build, Staff, Office, Handbook
Esc                 close, or the menu
F11 / Alt+Enter     fullscreen
F12                 save a screenshot

The game saves by itself to curio.sav next to the exe.


BUILDING
--------
Run build.bat. It uses Visual Studio or its Build Tools, or g++ if that's what you
have. Raw C++17 and Vulkan, no libraries: vulkan-1.dll is loaded at run time and the
headers are in vkheaders\. With the Vulkan SDK installed the shaders are recompiled
into src\spv\; otherwise the committed ones are used.

Each build then tests itself (about 7 seconds):
- six bots each run a museum for up to 150 days. The five careful ones must reach
  the top rank, and the careless one must survive.
- a click-through plays the first day with the real buttons, then saves and loads.
If a file called shots.req exists, it also renders a tour of the game into shots\.

src\sim.h       the rules            src\models.h   every exhibit, sculpted in code
src\items.h     all the data         src\mesh.h     the modeling kit
src\game.h      panels and input     src\scene.h    camera, rooms, people
src\render.h    Vulkan               src\audio.h    music and sound, synthesized
src\ui.h, src\font_vitrine.h         interface and its own font, "Vitrine"
src\selftest.h  the bots
