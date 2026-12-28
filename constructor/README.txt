CONSTRUCTOR
===========

A construction sandbox. Build real structures out of real materials at their real sizes, then tear them
down with hammers, saws, fire, explosives and heavy machines.

Run constructor_prebuilt.exe (Windows 10/11, any graphics card with Vulkan 1.3).
It opens on the construction yard: a shed, a block wall, a deck, a concrete portal and a steel frame to
practice on, with a tower crane, scaffolding and a half-built house around them.

Esc > CHOOSE A SITE has thirty-seven sites to wreck, nearly all of them furnished inside:
  CONSTRUCTION YARD        the above
  TWO-STORY HOUSE          44' x 30' of stud framing with a porch, a garage, a chimney and a shed
  STEEL OFFICE BUILDING    five stories of steel frame behind brick, full of desks
  GRANITE KEEP             48' square, four oak floors, two round towers
  DAIRY BARN               110' long: oak posts, a glulam roof, a loft of straw, two silos
  PARKING DECK             five levels of reinforced concrete, mostly full of cars
  FACTORY AND SMOKESTACK   a 120' tilt-up hall full of machines and a 110' brick stack
  SHANTY TOWN              adobe, sandbags, straw, and a crowd of tin shacks
  STEEL HIGH-RISE          sixteen stories of W14 and W24 steel behind a glass curtain wall
  LIMESTONE COURTHOUSE     limestone ashlar, a marble portico, courtrooms under a copper dome
  TIMBER TOWER             eight stories of cross-laminated timber, and a pine log lodge
  BRICK ROW HOUSES         six three-story brick houses sharing party walls, on a street
  WATER TOWER              a welded steel tank 105' up on four braced legs
  TRUSS BRIDGE             three 100' steel truss spans over a river, with traffic on them
  BRICK LIGHTHOUSE         95' of round brick, a glass lantern and the keeper's house
  GRAIN TERMINAL           eight 95' concrete silos, a 130' elevator tower and a freight train
  BRICK CHURCH             an 80' brick nave, stained glass, a slate roof, a tall steeple, a graveyard
  TRUCK STOP               a steel canopy, eight pumps, a stocked shop, a car wash, trucks
  SUBURBAN STREET          six houses with garages, cars and picket fences
  CASTLE                   four round towers, 24' granite walls, a gatehouse, a great hall
  AIRCRAFT HANGAR          120' steel portal frames over an airliner, and a control tower
  STEP PYRAMID             over 3,000 dry-laid stone blocks, a temple and obelisks
  GIANT BLOCK TOWERS       eight towers of glulam blocks, the tallest 108', some already pulled out
  GRANITE DOMINOES         over 200 granite slabs on end
  STADIUM                  two grandstands, a press box, a scoreboard and light towers
  BROADCAST TOWER          a 200' steel lattice with dishes, two shelters and a fence
  MARBLE TEMPLE            42 marble drum columns under a tiled roof, a statue inside
  WAREHOUSE                fourteen loaded steel racks under one roof, forklifts, trucks
  STRIP MALL               six stocked shops behind storefront glass, and their parking lot
  TIMBER TRESTLE           oak bents 40' high and 196' long with a steam train on top
  PANEL BLOCK APARTMENTS   nine stories of precast panels, 54 furnished apartments
  MIDRISE APARTMENTS      seven furnished stories, 8,567 pieces: concrete frame and slabs,
                          brick outside, stud partitions, oak floors, balconies, stairs, an elevator shaft, a
                          lobby, and apartments with kitchens, bathrooms, beds, sofas and TVs
  32-STORY SKYSCRAPER     460' to the tip, 12,830 pieces: steel columns spliced floor by floor,
                          W24 girders, composite slabs, steel spandrels carrying a glass
                          curtain wall, and antenna masts. Blowing the ground-floor columns
                          brings the whole thing down (frames get heavy while it falls)
  102-STORY TOWER         a full-size 1930s-style art deco office tower, 1,450' to the tip and 420' wide at the
                          foot: 16,602 pieces and 135,000 tonnes of built-up steel columns, W24 girders,
                          concrete floors, limestone piers and strip windows, four setbacks, a mast and a
                          spire. It stands with a street column gone; take out half the base and it falls.
                          Expect slow motion while it comes down
  4,000-FOOT RADIO MAST   a guyed steel lattice mast, 4,000' to the tip and only 12' wide, held up by 36 steel
                          cables from 12 concrete anchor blocks, the outer ones 2,000' out. Blow up an anchor,
                          cut its foot, or shoot the cables. Press C to fly: it is a long way up
  THE BRAID: 800 STORIES  our own design: 10,000' to the roof. Three glass towers wind around an empty middle
                          like the strands of a rope, their steel columns on the outside and ten feet or more
                          thick at the foot. Every 100 stories a small town hangs between them, with lawns,
                          houses, trees and a square (a pond, an obelisk, a soccer field, a pool, a greenhouse,
                          a stepped temple, one giant tree), and three gold ribs carry a lantern at the top.
                          13,786 pieces with a city around its feet. Bring the 10,000 kg charges: cut one
                          strand and all of it goes over, cut it halfway up and the top crushes the rest
  BASALT: 800 STORIES     our own design too, and solid where the Braid is hollow: nineteen six-sided towers packed
                          wall against wall like the stone columns of the Giant's Causeway, sharing their columns.
                          Each ends 40 stories above the one before, so the roofs are a spiral stair to 10,000'
                          with a garden on all eighteen steps and a waterfall running down the whole of it into
                          the street. Dark glass at the foot, white and gold at the top, a crown of crystals.
                          34,146 pieces, 6 million tons. Put 10,000 kg charges around the foot or halfway up
  EMPTY LOT               nothing but dirt


HOW IT WORKS
------------
Every piece is a box of a real material at its real size: a 2x4 is 1-1/2" x 3-1/2", a CMU is 7-5/8"
nominal 8x8x16, a W12x26 is 12-1/4" deep. Mass, stiffness and strength come from the material:
SPF lumber, white oak, glulam, cross-laminated timber, pine logs, plywood, OSB, gypsum board, rigid foam,
concrete block, clay brick, hollow clay tile, granite, marble, limestone, adobe, glass block, concrete
(cast or precast hollow-core plank), structural steel (W8, W12, W14x90 columns, W24x84 girders, HSS 4
and 6, plate, built-up tower columns, honeycomb panels), aluminum mullions, copper roofing, corrugated steel, glass, straw bales and sandbags.

Pieces that touch are tied by a JOINT made of whatever holds them: nails, screws, a glue line, a mortar bed,
cast concrete, anchors, bolts, a weld, a moment connection (the high-rise frame), or nothing at all
(friction: straw bales and sandbags are always just stacked). Each joint can take so much pull, shear,
bending and twist, and how much goes by the AREA where the two pieces touch: twice the contact holds twice
as much, and cutting a piece down weakens what is left of its joint. Aim at a piece and the info box lists
its joints that way ("16 SQ IN WELD, HOLDS 104,000 LB": the lower of its pull and its shear, all spots of
that kind together). While you are placing a piece the same line under the crosshair says how it will be held.

FASTENERS (F steps forward, Shift+F back). What one square inch of contact holds, wood to wood
(much less into drywall and foam):
  BRAD NAILS              6 lb pull / 16 lb shear        tiny finish nails
  STAPLES                 18 / 34                        fine for sheathing
  8D NAILS                17 / 51                        the everyday choice
  20D SPIKES              31 / 85                        big framing nails
  WOOD SCREWS             84 / 62                        hold much better against pulling apart
  LAG SCREWS              169 / 126                      timber, ledgers, wood to steel or block
  THROUGH-BOLTS           562 / 337                      bolts, nuts and washers
  STEEL STRAPS AND TIES   183 / 141                      hangers and hurricane ties
  WOOD GLUE               116 / 174                      strong on a wide flat face
  CONSTRUCTION ADHESIVE   232 / 319                      sticks to block and glass too
  EPOXY                   725 / 1,015                    the strongest glue, bonds anything
  BOLTED STEEL            899 / 674                      steel to steel, unless you pick WELDED
  WELDED                  8,700 / 6,500                  steel and aluminum to each other only
  DUCT TAPE               4 / 7                          it holds. For now.
  NO FASTENERS            resting, held only by friction and weight
Nail-type fasteners into steel, block or concrete become anchors. Steel to steel is bolted unless you
pick WELDED. Glass only takes the glues and tape. Masonry and concrete always bed in mortar or cast
together. The pry bar pulls tape, brads and staples in a moment and lags and straps slowly. Bolts,
epoxy and welds won't pry.

Everything connected to the ground is solved as a frame, 6 degrees of freedom per piece, for the force in
every joint under gravity and whatever is pushing on it (debris resting on it, a blade, a bucket, a
blast). A joint pulled, sheared, bent or twisted past its capacity lets go. A piece whose own bending,
tension, crushing, shear or buckling capacity is exceeded snaps where the moment is worst. A block that
is only resting tips over when its load leaves the middle of its base.

The radio mast's cables only pull. They are tensioned to about 150 kN, stretch, go slack, and part when
overloaded, when a charge goes off right beside them, or after five bullets. The wind leans on the mast, and
the solver counts what the lean itself adds to the load, so without enough cables it goes over. When a cable
parts the mast swings: it survives losing a few, not a whole outer anchor.
The mast and the Braid don't burst: they give way at one spot, the lengths on either side stay joined by the
bent steel and fold over it, and the damage spreads out from there.
Basalt is too thick to fold. Once it moves it goes down through itself: every story it lands on is flattened,
costs it part of its speed and bursts out sideways, most of it as dust.

Whatever loses its path to the ground falls as rigid-body debris, and a hard landing breaks it up: the ground
only stops the part that touches it, the rest keeps coming with whatever speed crushing that part didn't use
up, and lands on the next layer. Long members struck from the side fold. A very big lump that has gone over
is also checked slice by slice along its length, height and depth, and breaks wherever a slice carries more
push and bending than everything fastened across it can take.
Fresh concrete needs 10 seconds to cure and is weak (and held by its formwork) until then. Wood, straw
and foam burn, char and lose strength; fire climbs through what it touches. Steel softens above 400 C.
Explosives use TNT-equivalent overpressure (Kinney-Graham): close in they pulverize (brittle stuff
first), further out they push. Press V for the stress view to see how hard every piece is working.

Speed: the contact search and the contact solver run on all CPU cores (the solver splits the contacts into
colors that share no moving body), box manifolds are trimmed to their 4 best points, and every box is drawn
as one GPU instance instead of 36 rebuilt vertices. Bringing down the high-rise (about 5,000 pieces of
debris early on, 13,000 at the end) averages 21-26 ms a frame of simulation. The midrise (17,500 loose
pieces) averages 22-34 ms and the skyscraper (20,000) 29-53 ms while they come down. The solver takes four
small steps for each big one, so stacks stand still, heaps settle and nothing passes through a floor. The frame solver eliminates
most pieces exactly and iterates only on a small core, so a failure runs through a whole building at once
instead of creeping. Loose things that come to rest turn back into scenery, from the bottom of a heap up:
they cost next to nothing, ignore small knocks (the info box says AT REST) and come loose again when
something really hits them, a blast goes off nearby, or what they stand on no longer holds them up. Half a
minute after the midrise comes down, about 97% of its rubble is at rest. A site holds up to 100,000 pieces.
Rubble mostly stops breaking smaller at 12,000, or at about 1.6 times what was standing on bigger sites (Basalt:
10,000 more than what still stands). Standing things are cheap, moving ones are not: the 102-story tower costs
under 1 ms a frame standing and 44-57 ms coming down, Basalt about 5 ms standing (with drawing) and 30-60 ms
coming down, so both fall in slow motion. All of that on a fast desktop CPU.


CONTROLS
--------
Esc              menu (choose a site, restart it, save, load, settings, controls)
WASD / mouse     walk and look     Shift run     Space jump     C fly (Space / Ctrl up and down; faster the higher you are)
1-5              materials: lumber, sheets, masonry, concrete, steel
6 hammers   7 saws   8 fire   9 bombs   0 machines   - weapons   (the wheel picks within each)

Building (1-5)
  LMB place      RMB remove      wheel pick the item      Z / X shorter / longer
  R turn (which way the length runs)    T roll (which way the width faces)
  F / Shift+F fasteners (see FASTENERS below)      G grid: 1/2", 4", 8", 16"      hold Shift for a 1/2" grid
  B rebar / grout for concrete and block      Q copy the piece you are looking at      Ctrl+Z undo

Hammers  sledgehammer: hold LMB to swing
         pry bar: hold LMB on a piece to pull its fasteners, glue or mortar one joint at a time
         jackhammer: hold LMB to chip concrete, block and stone away a fistful at a time
Saws     circular saw: hold LMB on a piece to cut it where you aim (sheets are cut across your view)
         chainsaw: fast through wood, straw and foam, won't touch masonry or steel
         cut-off saw: an abrasive disc for concrete, block, stone and steel, slow in wood
Fire     propane torch (LMB), flamethrower (hold LMB, 9 m), molotov (LMB throws one); RMB extinguisher
Bombs    TNT 0.1 / 0.5 / 2 / 10 / 50 / 1,000 / 10,000 kg: LMB sticks one on, RMB fires them all in sequence, Z clears
         dynamite: LMB throws a lit 0.25 kg stick on a 3 s fuse; it sticks where it lands
         thermite: LMB sticks it on, RMB lights it: 8 s of white heat that cuts through what it sits on
Weapons  (the minus key) slingshot: LMB looses a 1" steel ball at 55 m/s; breaks windows, dents drywall
         hunting rifle: LMB fires a .30-06; shatters glass, holes drywall and wood, chips block and
           concrete (now and then a chunk comes away), sparks and ricochets off steel
         automatic rifle: hold LMB, 10 rounds a second with a little spread and recoil
         RPG: LMB fires a rocket that flies nearly flat and bursts on impact like 2 kg of TNT
Machines wheel picks one, LMB delivers it where you look, RMB sends it away, E gets in and out
  Bulldozer    W/S drive, A/D steer
  Crane        A/D swing, W/S boom up and down, Space/Ctrl hoist the wrecking ball
  Excavator    WASD drive, hold RMB to swing the breaker head to where you aim, Space/Ctrl raise and
               lower it, LMB hammers with the hydraulic breaker
  Dump truck   W/S drive, A/D steer; ram things, haul debris in the bed

V stress view    M slow motion    P pause physics    F5 save    F9 load    F11 fullscreen    F12 screenshot

The picture is drawn 720 lines high by default; PIXEL SIZE in the settings makes it chunkier or finer.
Settings (pixel size, ink outlines, field of view, vsync, mouse, volume) are kept in constructor.cfg and
the saved site in constructor_site.txt next to the exe.


BUILDING FROM SOURCE
--------------------
Run build.bat. It uses Visual Studio or its Build Tools (found with vswhere), or g++ if that is all there is,
and on success copies constructor.exe to constructor_prebuilt.exe. If the Vulkan SDK is installed the
shaders in shaders\ are recompiled into src\spv\ first; otherwise the committed SPIR-V is used.

Raw C++17, Win32 and Vulkan (vulkan-1.dll is loaded at runtime; the Khronos headers are in vkheaders\).
No other libraries. All sound is synthesized. The HUD font, "Plate", is drawn by hand in src\font_plate.h.

src\sim.h       materials, the catalogue, joints, the frame solver, rigid bodies, fire, blasts
src\guys.h      steel cables, wind and sway for the radio mast
src\kit.h       the parts the sites are made of: walls, roofs, stairs, houses, furniture, cars, trees, streets
src\sites5.h    most of the sites; the skyscraper is in sites2.h, the midrise in sites3.h, the big tower in sites4.h,
                the Braid in sites6.h, Basalt in sites7.h
src\main.cpp    player, tools, machines, particles, HUD, menus, save/load
src\phystest.h  physics measurements for the developer checks
src\render.h    the Vulkan renderer (shadows, low-res HDR scene, ink outlines, blended smoke and fire)
src\audio.h     the synthesizer and mixer

Developer checks (obj\ is never committed): create an empty file obj\selftest and build.bat also runs a
windowless test that builds every site, lets it settle, drives the machines, burns, cuts and blows things
up, and prints what stood and what fell. Create obj\takeshots and it renders a screenshot tour into
obj\shots\ from a window parked off the edge of the desktop. The parts run side by side, the timing ones
alone, and everything they print ends up in obj\tests.txt.
