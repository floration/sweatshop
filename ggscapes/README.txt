GGSCAPES
A generator, editor and catalog of landscapes, skies and world objects for making games.
Windows, Vulkan. Run ggscapes_prebuilt.exe, nothing to install.

WHAT IS IN IT
  Lands     start here          106 worlds made of nodes, six caves, five seas, six in outer space, 52 wonders of nature
                                and great works, four for skiing, sculptures and graffiti, one beyond nature and one to walk in (see below)
                                among them, from a blank sheet to a village,
                                a refinery, a valley full of power stations, a factory floor, a suburb,
                                a garden of geometry,
                                a sea of flowers, a garden with lily ponds, a wood that blooms at night,
                                mountain roads with bridges, farmland full of power lines,
                                a world where land, sky, roads and things all lead to each other,
                                a building site with pits, cranes and trains, a balloon festival
            Fort Worth, Texas   the city from its freeways to the Stockyards, five places to start (see below)
            hangtown, hanging   the upside-down city as the game grows it, ten districts
            hangtown, standing  the same city the right way up: same seed, same streets
            the other projects  47 grounds by the games' own formulas, each one a node world to change
            bryce               Bryce's whole world generator with the settings it ships with, at 24
                                places in its first world, from where you wake up to its snowy peaks.
                                "Bryce, its first world" in a Game ground node: east and south go
                                up to 20 km either way, another seed is another world
  Skies     hangtown's, more in the spirit of the other projects, seven with several suns, planets
            and moons, twelve with weather, four for caves and water, seven of outer space, one beyond every evening, one late in the day, thirteen worked out by UniverseBox, and any .hdr of yours
  Objects   991 models grown from knobs (trees, conifers, palms, flowers, bushes, cacti, rocks, crystals, mushrooms,
            columns, houses, towers, walls, bridges, ruins, paths and roads, radio masts, cell towers,
            dishes, telephone poles, pylons, vehicles, trains, machines, aircraft, balloons,
            birds, clouds, things for vaporwave, synthwave and barber beats, things for caves
            and under water, spaceships, moon bases, asteroids and alien life, industry, energy,
            factories, homes, geometry, ski slopes, sculptures, graffiti, Fort Worth and the Earth, what the styles are made with), shapes, plants and stones, 46 things from hangtown, and the ones you make
  Styles    32 looks to turn any land into, after it has grown (see below)
  Saved     what you kept

LETTING AN AI WORK IT (the AI button at the bottom of the tools)
  An AI can do whatever you can: press every button, move every slider, fly, brush, place, build roads and whole graphs of
  nodes, look at the picture, save and export. It works through the window itself, so you see its pointer move and click, and
  the Live page lists every step while it happens, with the time it took. Slow, Normal and Fast set how quickly it moves.
  Pause waits, Stop ends it (so does Esc while it works), and Undo takes its steps back like yours.
  Connecting is off until you switch it on, and only programs on this PC can reach it; web pages from the internet are turned away.

  Claude Desktop, LM Studio, Cursor    AI, Connect, Copy the setup, and paste that into the program's MCP settings file:
      { "mcpServers": { "ggscapes": { "command": "C:\\where it is\\ggscapes_prebuilt.exe", "args": ["--mcp"] } } }
    ggscapes opens by itself when it is needed. If it is open already with connecting switched off, it asks you first.
  Claude Code                          switch connecting on, then
      claude mcp add --transport http ggscapes http://127.0.0.1:47800/mcp
    Any other program that speaks MCP over HTTP takes the same address. If 47800 is taken it is the next free one, up to
    47809: the Connect page says which.
  llama-server's own web page          switch connecting on, then add http://127.0.0.1:47800/mcp to its MCP servers, without its
    proxy. This goes for every web page this PC serves itself, opened by 127.0.0.1 or localhost; pages from anywhere else stay out.
  A model of your own, no other program needed    AI, Model: Ollama, LM Studio, OpenAI, Claude, or any address that speaks
    OpenAI's way (llama.cpp, vLLM, OpenRouter ...). Then type what you want at the bottom of the Live page. The model has to
    be able to use tools. If it cannot look at pictures, switch that off and it works by names and numbers. A key is kept in
    ggscapes.cfg, locked so that only your Windows user can open it. With a model on the internet, what you type, the state
    of the land and the pictures it asks for go to that company, and it costs what they charge.
  Scripts                              plain HTTP, JSON in and out:
      GET  /api/tools      all 29 tools with their parameters, the way OpenAI wants functions
      POST /api/<tool>     does one:  curl http://127.0.0.1:47800/api/show -d "{\"what\":\"skies\",\"name\":\"before dawn\"}"
      GET  /events         every step as it happens (server-sent events)
  Started with --ai, connecting is on for that time only.
  Tools   state screenshot controls click set drag scroll key type catalog show camera ground nodes node_types node_add
          node_set node_connect node_remove graph_write place brush road undo save export drop wait say
  Only the frame of the window (moving, sizing, closing it) is out of its reach.

WAYS TO LAY A LAND OUT
  Loop      one 512 m tile that meets itself on every side
  Endless    no two tiles the same, and the edges always meet
  Surface    wrapped onto a cylinder, a sphere or a torus, outside or inside, 1 to 4 tiles around
             (on a torus a standing land is outside and a hanging one is inside the tube)
  Set piece  a square or round piece cut out of a tile; pick the spot on the little map.
             A saved piece is stored stone for stone, so it never changes.

STYLES (the Styles tab)
  The last step after a land has grown: click a card and the ground is reshaped, trees and stones are swapped, things are
  put about, and colors, light, sky and picture follow. The land underneath is kept, so "as it is" brings it back.
  Games                    Team Fortress 2, Minecraft, Halo, Mario Galaxy, The Wind Waker, Breath of the Wild, Borderlands,
                           PlayStation, Nintendo 64, Game Boy, Obra Dinn, LEGO, Journey, Firewatch, Limbo, Okami, Tron, Yoshi's yarn
  From the other projects  moles, Grim Troop, ggcanvas, chest-nut, GOOCHIE 64, ascii
  Made of something else   low poly, claymation, cut paper, comic book, candy, gingerbread night, vaporwave, blueprint
  They are in the spirit of those games: every model and color is ggscapes' own, nothing is taken out of a game.
  Knobs     on the right, above "sky", while a style is on: ground, trees and things, colors ("colors from" borrows another
            style's), light, surface, picture (ink lines, paint, glow, few colors, dither, dots, printing, grain)
  Minecraft and LEGO switch the blocks on by themselves, and off again when you leave them.
  Works with every layout, the tools, undo and saving. Exported models have the new shapes and colors, but not what is done to
  the picture (ink, dither, letters, light in bands).
  Cities and caves keep their shape, and so does the ground of an endless land with roads. Picture skies stay as they are,
  and clear water keeps its color.

PICTURE (in the panel on the right)
  How the land is lit and developed. "Before" switches all of it off at once, "After" back on.
  Curve     how light becomes a picture: ACES (Hill, Narkowicz), AgX (plain, punchy, golden), Uncharted 2, Hable 2017,
            Hejl Burgess-Dawson, Hejl 2015, Uchimura, Gran Turismo 7 (the default), Lottes, Reinhard (plain, with a white point,
            Jodie), Khronos neutral, Drago, Unreal 3, exponential, linear and "As before". They are matched so that
            a middle gray stays the same, so you compare their character and not their brightness.
  Knobs     exposure, contrast, how bright bright things are, sun shadows and their softness, darker corners, bloom, sun rays,
            water that mirrors things, fine ground and rock, light through leaves, darker grass roots, soft shores
  Smoothing takes several frames together instead of drawing everything four times as large
  The time each part takes on the graphics card stands below. Everything is remembered in ggscapes.cfg.
  Not touched by it: the styles, the Earth, cards and exports. No sun shadows in lands that hang (the sun is below them); no
  mirroring in clear water or on bent worlds.

VOXELS (V, or "voxels" in the panel on the right)
  Turns any land or object into blocks of 1, 2, 4 or 8 m: the ground becomes columns with flat tops, roads are painted
  onto them, and every tree, house and car is built again out of cubes. Small things get smaller cubes, a half or a
  quarter and so on, so they can still be told apart. Things turn to the nearest quarter turn to line up with the blocks.
  Wires, strings and falling water stay smooth.
  It works with every layout, every tool and undo. The smooth land is kept underneath, so switching it off loses nothing.
  Export model writes the blocks as .glb, Height maps the steps, and "Export .vox" is for MagicaVoxel and other voxel
  programs: up to 255 colors, only the blocks that can be seen (a thing's inside is left hollow), big lands in several models.
  1 m blocks on an endless land are a lot to draw; take 2 m on a slow graphics card.

LOOKING AROUND
  left drag          orbit (with the Look tool)
  right drag + WASD  look and fly (Q/E down and up, Shift faster)
  middle drag        pan
  wheel              closer / further
  G                  on foot: eyes 1.65 m over the ground, W A S D walks, Shift runs, any drag looks around. Bridges
                     carry you, in deep water you swim. G again, Q, E or the wheel and you fly
  F  frame it    R  new seed    H  hide the panels    N  nodes    V  voxels
  F12  picture into exports\
  sliders            double click to type a number, right click for the default
  drop a .hdr on the window to add it as a set sky

CHANGING A LAND BY HAND (the strip on the left of the view, keys 1 to 9 and 0)
  Look  Pick  Place  Raise  Lower  Smooth  Flatten  Paint  Clear  Restore
  Pick      choose a thing, grown or placed; drag it, turn it, resize it, delete it
            Ctrl+D doubles it
  Place     puts down whatever object is chosen. With "each one grown differently" on, a grown thing
            comes up in six shapes
  Clear     takes the things away under the brush
  Restore   gives back what grew there
  [ ]       brush size       Del  delete      Esc  let go
  Ctrl+Z    undo             Ctrl+Y or Ctrl+Shift+Z  redo           Ctrl+S  save
  Works on every land, hangtown too, and hand-made changes are saved with it.

PATHS AND ROADS (P, or Road in the strip)
  Click from place to place on the ground. Enter or a double click ends the road, a click on its first dot
  closes it into a ring, Backspace takes the last dot back. It finds its own way round hills between your
  clicks; switch that off for straight lines.
  The ground is dug and filled to fit, trees and houses in the way go, and where it is too far down or wet
  a bridge is built. Start or end one on another road and the two join.
  Click a road to choose it, drag its dots, click on it for one more, Del takes away the dot or the road.
  Shift+click starts a new one on top of another. Raise or lower the ground under a road and it follows.
  20 kinds, from a deer trail to a highway and a railway, all made of the same knobs: width, what it is made
  of, ruts, grass, wear, edges, painted lines, lamps, houses or telephone poles beside it, how steep it may climb, bridges.
  The Roads node grows a whole net of them by itself: how many places it joins (they lie where the mask
  is 1), ways round, whether it goes on into the next tile. Several of them join up into one net.

POWER AND PHONE LINES
  The same Road tool: pick one under "kind", second column, and click from place to place. A pole goes where
  you click and as many between as it takes. Start one at a pole of another line and they share it.
  8 kinds, from crooked telephone poles to high voltage pylons. Knobs: height, what it stands on, arms, wires,
  insulators, sag, red balls, how far apart, transformers, torn wires, birds, how far it clears the trees.
  The ground stays as it is. Poles nobody clicked keep off roads, houses and water where they can (not when
  drawn by hand in an endless land).
  In a Roads node a line grows by itself, straight from place to place and on into the next tile.
  Masts, cell towers and dishes are objects: place them or scatter them. Their warning lights blink.

VEHICLES AND MACHINES
  34 vehicles, from a small car to a freight train, and 21 machines, from a mini digger to a harbor crane.
  They are grown from knobs like the trees, so a car can become a van or a truck on the way.
  Vehicle   wheels, tracks or rails, nose, cab, what is behind it (bed, box, tank, logs, seats), trailers,
            what is on the roof, lights
  Machine   what it stands on, its house, its arm and the tool on the end of it: any of them together
  Both have "rust and dirt" and "wrecked", for the ones somebody left behind. Place them or scatter them.
  Traffic   the "traffic" knob of a road puts vehicles on it that fit: cars and trucks on a highway, tractors on
            a farm track, trains on rails. They keep right and follow bridges and slopes. "More traffic" on the
            Roads node does it for a whole net. They are parked there: nothing drives.

FLOWERS AND FOLIAGE
  90 objects in Objects, all grown from knobs. Four new kinds make most of them:
  Flower       21 sorts: sunflowers, poppies, roses, peonies, lilies, irises, orchids, daffodils, thistles, foxgloves, lupins,
               water lilies, lotus, pitcher plants, flytraps, and two that glow at night. "field of ..." are wide patches
               for covering a lot of ground
  Bush         rose bushes, hydrangea, berries, heather, hedges and clipped shapes, ivy, wisteria, a rose arch, grapevine,
               bamboo, banana plants, monstera, cattails, pampas grass, tumbleweed
  Cactus       saguaro, barrels, prickly pear, organ pipe, houseleeks, aloe, ocotillo, living stones
  On the ground  fallen leaves, twigs, pine cones, stumps, logs, moss, clover, pebbles, driftwood, pumpkins, flower beds, pots,
               window boxes, hanging baskets, a wheelbarrow, a bird's nest
  Three worlds show them off: a sea of flowers, the lily garden, what blooms at night. Most of the other lands got some too.
  The wind moves them, harder when it blows harder.
  A scatter's "held by" can be the ground, a cave's roof, both, or the water: lilies lie on it.
  Small flowers thin out with distance; paint the ground in their color to see a meadow from far away.

VAPORWAVE, SYNTHWAVE AND BARBER BEATS
  74 objects under those three headings in Objects, all grown from knobs. Five new kinds make most of them:
  Statue       marble busts, heads, hands and robed figures: hair, beard, cloth, sunglasses, blindfold, laurel, headphones,
               flowers or a veil, cut into slices, broken off, veins in the stone
  Electronics  computer, television, boombox, cassette, synthesizer, drum machine, arcade cabinet, turntable, tape machine,
               floppy disks, windows that won't close. Screens show one of eight pictures, and can glitch
  Neon sign    20 shapes and words, on a board, a frame or a brick wall, repeated behind, with tubes burned out
  Scenery      checkered floors, grid hills, a pool, arches, stairs to nowhere, a light tunnel, a dolphin, a wedge car
  Barber shop  pole, chair, mirror with bulbs, scissors, combs, razor, saxophone, armchair, records, whiskey, blinds, lamp
  Screens, neon and bulbs shine by themselves, so they stay bright at night. They do not light what is around them.

CAVES
  Six to start from: the dark cavern, the crystal cave, a forest under the holes, the lava tubes, the flooded cave, the old mine.
  You start inside. Fly around as anywhere else; walls stop you, and where the roof has fallen in you can fly out.
  Any land becomes a cave with the Cave roof node (purple): plug in how high the roof is and, if you like, where it has holes.
  Its knobs: how thick, how dark, the lamp you carry, dust in the air, how wet the walls are. Lava, crystals, lanterns, fires
  and glow worms light what is around them. Seen from outside, or as a set piece, the roof is left off.
  A scatter has "stands, hangs from the roof, or reaches from the floor to the roof", and "on the walls and cliffs": flat against
  them, or with "leans" at 1 growing straight out of them. That one works on cliffs under the open sky too.
  The rock itself has knobs on the same node: which kind (limestone, lava, crystal, hewn, sandstone, ice), how rough, how many
  veins, their color and glow, moss and lichen. It covers walls, floor, roof and every loose rock: layers, cracks, flowstone,
  wet streaks, pebbles and puddles. Rough at 0 brings back the plain rock.
  36 objects under "cave walls and floors": ledges, buttresses, rubble, slabs, hanging rock, flowstone falls, cave pearls and
  popcorn, helictites, gypsum flowers, fungi, roots, lava crust and columns, torches, boards, barrels, sacks, pipes, chains,
  skulls, a candle niche, egg sacs and red hands. All six caves are full of them.
  Red hands is a cave painting: sprayed and printed hands with a spiral and dots, or an aurochs. On a wall or on the ground it
  is only paint, in the rock itself, with its cracks and grain showing through, and nothing else grows over it. Anywhere else
  it comes on a slab of its own. In a cave, stones take on the color of the ground they lie on.

UNDER WATER
  Five to start from: the coral reef, the kelp forest, the bottom of the sea, where the ships lie, the sunken city.
  Give a World node water and turn up "clear": now you can look into it and dive. Its other knobs are the color and how deep
  daylight goes; colors fade with depth, and where the day is gone you carry a lamp.
  A scatter can keep to dry land, to the water, or both.
  Creatures   the Creatures node lets things live there: shoals, reef fish, tuna, sharks, manta rays, turtles, a whale, jellyfish,
              squid, bats, fireflies and sparks, bubbles, drips, dust. They look for a place with enough room and move about.
  101 objects under "caves" and "under water" in Objects: dripstone, crystals, geodes, mine gear, bones, corals, sponges,
  seaweed, fish, sharks, whales, jellyfish, octopus, crabs, wrecks, a diving bell, a treasure chest and more.
  Creatures are not in an exported model; objects you place are.

OUTER SPACE
  Six worlds to start from: the moon base, the red planet, the asteroid belt, the skin of a great ship, the ice moon,
  behind the star gate.
  83 objects under "spacecraft", "space bases" and "asteroids and alien life" in Objects, grown from knobs like the rest.
  Three new kinds make them:
  Spacecraft   rockets, a shuttle, capsules, a moon lander, probes, satellites, space stations, haulers, fighters, cruisers,
               colony ships, a wreck
  Space base   domes, habitats, greenhouse, solar field, rovers, launch pad, astronauts, a robot, gun turrets, hull plates and
               towers, a reactor, a radio telescope
  Asteroid or alien  asteroids, a meteorite in its crater, monoliths, star gates, eggs, tentacles, glowing trees, eye stalks, crystals,
               a skeleton, visitors, a hive, a geyser, a star whale
  Seven skies: a nebula, the red planet by day and in its blue evening, over the rings, a galaxy, shooting stars, a black hole.
  "far away in space", under the weather in the panel on the right, puts a nebula (and its color), a galaxy or shooting
  stars into any drawn sky; they need the dark to show. "Black hole" is a kind of its own among the suns, planets and moons.
  Floating things are scattered with "floats up to, m". They stay where they are: nothing flies around by itself.

INDUSTRY, ENERGY, FACTORIES, HOMES AND GEOMETRY
  142 objects under those five headings in Objects. "What" picks the thing, "how many" makes it longer, taller or fuller,
  the rest is size, width, dirt, lights and three colors. For geometry also: spikes, twist, whole, open or only edges.
  Industry       refineries, tanks, gas spheres, pipe bridges, silos, halls, a blast furnace, chimneys, containers and
                 their crane, a dust filter, a water tower, settling basins, a flare, drums, ore heaps
  Energy         cooling towers, nuclear and coal plants, a dam, a substation, mirror troughs, a solar tower, trackers,
                 batteries, an oil platform, a gas station, geothermal wells, a fusion reactor, a tesla coil, turbines
  Manufacturing  assembly lines, welding robots, presses, lathes, a steel ladle, a printing press, a loom, bottling,
                 pallet racks, coils, gears, a workbench, a 3D printer, a rotary kiln, a control desk
  Homes          houses, row houses, a villa, flats, a trailer, what stands in the garden and on the street, and sofas,
                 beds, a kitchen, a bathroom, a dinner table, washing machines and a bookshelf
  Geometry       the regular solids and their relatives, stars, frames, geodesic balls, knots, one-sided bands, a Klein
                 bottle, sponges, fractals, gyroids, a cube in four dimensions, rings, string surfaces, columns
  Worlds         "the refinery", "the power valley", "the factory floor", "the suburb", "the geometry garden"

WONDERS OF NATURE AND GREAT WORKS (Lands, under "start here", at the end)
  Nature     travertine terraces, geysers and sulfur springs, the basalt coast, hoodoos, fairy chimneys, tiankengs, cenotes,
             salt polygons, a field of lava, moulins in the ice, danxia, the glowing beach, frozen waterfalls, where the
             meteorite fell
  Built      lines in the desert, canals and locks, rice terraces, the rock-cut city, halls cut under the hill, the great dam,
             behind the storm barrier, the palm island, the open pit, the marble quarry, labyrinths and sunken gardens,
             stepwells, the dry docks, bunkers on the coast, skybridges, the seed vault, a thousand torii, mountain tunnels,
             breakwaters and levees, spiral towers, fortified islands, the treehouse village, hanging monasteries, sunken
             plazas, the last furnaces (abandoned ironworks), silos on the plain, the listening valley (a giant dish and
             arrays of telescopes), the reservoir, the ornamental lake, infinity pools, amphitheaters
  Ancient    the pyramids, ziggurats, temples in the jungle, dolmens and menhirs, the valley of tombs
  By the sea the artificial reef (dive in), the lagoon
  99 objects under "wonders of nature" and "great works" in Objects go with them, all of one kind with knobs for what it is,
  size, how many, width, how rough, and lights or steam.
  Every one is a board of ordinary nodes, to change or to take apart. A World node's water that glows and is blue is living
  light: it shines along the shore and on the waves. Any other glowing water is lava.
  A road or power line clears what stands in its way, a whole dam too: lead it well around large things. It runs through
  tunnel portals and torii, though, and under a "Layer above" with whatever stands on that.
  Tunnels    "tunnel portal", "twin tunnel portals" and "railway tunnel portal" go at both ends of a "stone tunnel", "concrete
             tunnel" or "railway tunnel", which are 160 m long and lit inside ("how many" is its length, 5 m each). Roads that
             run through one do not dig up the hill over it. The floor in there is paved from wall to wall (gravel
             for a railway), and no posts, lamps or trees grow in it. Put portals and tunnels at the same height. Under 0.5,
             "rough" makes them concrete; a width under 0.9 makes them for a railway.

BEYOND NATURE (Lands, under "start here", the last but one: "the last flower"; Objects under "beyond nature")
  Mountains that open like a flower in three rings, up to 170 m high, with water running down every petal; in the middle a
  lake and a tree of light, 150 m high; two rivers that run up round it through the air; gardens that float and lose their
  water; lotuses as large as houses; meadows in bands of color. Its sky is "beyond every evening".
  Everything is an ordinary object with knobs: how many petals, how high, how far opened, how wide, how ruffled, with water
  or without. Petals, tree and river fit into each other when they are put down on one spot.
  Any sky can make bright things glow now: "bright things glow", among the sky's sliders for outer space.
  Best seen from above the outer petals, from the lake, and from between two rings of petals.

THE WAY HOME (Lands, under "start here", the very last one)
  A valley to walk in, not to look at from above: it opens at the height of your eyes, on foot, under an oak beside a bench.
  A footpath goes down through the meadow, over a brook, past a cottage with its lights on, round the lake and over a second
  bridge to a tree nearly 200 m high. That tree is the only thing in it that could not be. Its sky is "late in the day".
  New among the objects under "beyond nature": the oldest tree, spreading oak, young oak, old cherry in bloom, meadow grass,
  grass at the wayside, waterfall, footpath, rowing boat.
  A meadow needs patches about as wide as they stand apart: Scatter thins itself out over 24000 places, so closer than 3.3 m
  gives less grass, not more.

SKI SLOPES, SCULPTURE PARKS AND GRAFFITI (Lands, under "start here", the four before the last two; Objects under the same names)
  Skiing     "ski slopes" and "the ski jump". Chairlifts and gondola lifts are laid like power lines, with the Road tool or an
             Exact road node, and climb any slope. "lift station" fits the chairlift, "gondola station" the gondola lift: put the
             first pole 8.5 m (gondolas 10.6 m) in front of its middle. Also a lodge, snow cannons, slalom gates, skiers, a
             snowboarder, a ski jumper, jumps and rails, a piste map, nets, an igloo, a snowman
  Sculptures "the sculpture park". Bent steel, a mobile, boulders, rings, a mirror bean, balloon dogs, a giant spider, cubes,
             pierced stones, walking figures, an arch of chairs, big letters, needles, wind vanes; knobs for how many, how
             twisted, how thick, a plinth and rust. The mirror bean shows a painted sky and trees, not the land around it
  Graffiti   "the painted yard". Pieces, bubble letters, chrome, tags and five murals to put on any wall, and things that
             are painted already: walls, an underpass, houses, a train, a skate park. Another seed writes other words in
             other colors. The abandoned factory has got some too. The words come from a list, you cannot type your own

FORT WORTH, TEXAS (Lands, under "start here")
  Five places to start: downtown, the Stockyards, the Cultural District, where the forks meet, TCU. All five are the same
  map, so you can fly from one to the next. It opens as an endless land with fair weather; the other layouts work too.
  Downtown      the courthouse on its bluff, Main Street, Sundance Square, Bass Hall, Burnett Plaza, 777 Main, the City
                Center pair, The Tower, Frost Tower, the convention center, the Water Gardens, the T&P station
  Further out   the Stock Yards sign over Exchange Avenue, the coliseum, cattle pens and longhorns; the Kimbell, the Modern,
                Will Rogers, Dickies Arena, Montgomery Plaza and the West 7th arches; the stadium at TCU
  In between    both forks of the Trinity with trails and bridges, I-30 and I-35W with ramps, freight trains, homes
  Knobs         traffic, parked cars, trees, lamps and signals, trains, how high it is built
  It is a rendition, not a survey. The districts are closer together than they really are, some buildings are narrower, and
  everything between the landmarks is made up. Another seed changes only that part.
  39 objects under "Fort Worth" in Objects are its landmarks, houses and storefronts, to place anywhere.
  Vehicles and trains stand still. It is a lot to draw: on a slow graphics card take a set piece or less traffic.

THE EARTH, 1 TO 100,000 (Objects, under "the Earth")
  A globe 127.42 m across, a little flat at the poles like the real one: 1 cm on it is 1 km. Place it on any land to see
  how big that is. At this scale Everest is 9 cm high, the air you can breathe ends around there too, and the Moon would
  be a ball of 35 m, 3.8 km away. The coasts, rivers, colors, heights, sea floor, clouds and lights are measured ones.
  Seven to start from: as it is, under its clouds, mountains 15 times as high, without its water, cut open, with map
  lines, and a desk globe on a stand.
  Knobs     as it is / without its water / cut open; how big; how high the mountains are; clouds; lights on the night
            side; map lines (every 15 degrees, the equator, Greenwich, tropics and polar circles); the tilt; a stand
  Cut open shows the layers at their true depth: crust, upper mantle, lower mantle, liquid core, solid core.
  It opens in space, with the sun and the Moon as big as they look from here. Turn the sun to move the night around.
  How exact it is: a point of the map is 10 km wide for colors and coasts, 20 km for heights and 37 km for the sea floor.
  Narrow peaks come out lower than they are, Everest at about 5.5 km. The slopes are shaded stronger than they really are,
  or nothing would be seen of them at true height.
  Exported models and voxels have a color for each corner instead of the maps, so they are coarser than on screen.
  Another seed changes nothing: there is only one Earth.
  Maps: Natural Earth and NASA, prepared by thematicmapping.org (github.com/turban/webgl-earth); ETOPO by NOAA and city
  lights by NASA, from github.com/matplotlib/basemap.

THE EARTH, 1 TO 1,000 (Objects, under "the Earth")
  The same Earth 12.742 km across: 1 m on it is 1 km. Everest is 8.85 m high, the clouds hang at 5 m and 10 m, and Fort
  Worth to New York is a walk of 2.3 km. It is looked at by itself, and you can go from space down to 30 cm over a street.
  Left drag      turns the globe                         Wheel            down to what is under the mouse, or back up
  Right drag     looks around                            W A S D E Q      fly, Shift for faster
  In the panel   where you are and how high; "go to" with 161 cities, peaks and sights (type part of a name); morning, noon,
                 evening and night at the place where you are; names of places on or off
  Close by there are fields, woods, dunes, streets and blocks, the towers of the nearest city, waves, and windows and street
  lamps at night. Its knobs are those of the globe above, except its size, the stand and the cut; "without its water" lets
  you walk the sea floor.
  Measured  coasts (a point every 4.6 m), larger rivers, heights and colors (every 20 m and 10 m), the sea floor, clouds,
            lights at night, 24 famous peaks at their true height, where the cities are
  Made up   everything smaller: hills, fields, streets and houses, how rivers bend between their points, the steps of the
            Grand Canyon. Most mountains besides the 24 are rounder and lower than they are.
  It cannot be placed on a land or turned into blocks, and an exported model is a coarse globe without cities.
  Coasts and rivers: GSHHG and WDBII by Paul Wessel and Walter H. F. Smith, under the LGPL, as they come with
  github.com/matplotlib/basemap. src\earthfine.inc holds them, thinned out by tools\pack.cpp.

SUNS, PLANETS AND MOONS
  Any sky, a set one too, has room for eight more besides its own sun. "+ sun", "+ planet" and "+ moon" are in
  the panel on the right, below the knobs of the sky; "Surprise me with a sky full" puts up a handful.
  7 kinds: sun, rocky planet, moon, gas giant, living world, lava world, black hole. Knobs for size, colors, light, glow,
  rings, tilt, spin, seed and how much the air fades it.
  Click one in the list to open it, then drag it across the sky with Look. Pick takes hold of any of them, the
  sky's own sun too. Del takes it away, Esc lets go.
  "Nearer" and "Further away" change which one stands in front.
  Every sun lights the land, colors the air, glints on water and shines on the planets, which gives them phases.
  Put a moon right before the sun and it gets dark, unless there is another sun.
  The sky's own sun has a size and a strength now; size 0 hides it.
  Ready-made: two suns, ringed giant, red giant, earthrise, crowded sky, eclipse, another sun.
  Suns and planets are in everything that is exported. "Keep as a set sky" bakes them into the picture; after that
  only the brightest sun in it lights the land.

UNIVERSEBOX SKIES (Skies, under "UniverseBox")
  UniverseBox is a sky renderer that follows real physics: sunlight scattered in air, a planet below, real star colors
  and a whole galaxy around it. Thirteen to start from: clear morning, sunset, earth's shadow, dark night, low orbit,
  orbital sunrise, on a moon, deep space, near the core, above the galaxy, red dwarf, green air, red air.
  Its knobs are in the panel on the right, under "sky":
    sun               direction, height, temperature, size
    air and planet    how high up you are (from 1 m to out in space), thickness and color of the air, dust, airglow,
                      size of the planet, its seas and clouds, how bright the ground is
    stars and galaxy  stars by daylight, faintest stars, where the middle of the galaxy stands and how it leans, how far
                      out and how far above it you are, spiral arms, dark lanes. "Other stars" deals new ones.
  While you drag you see a small version, and a sharp one (4096 x 2048) follows a few seconds after you let go. Exports
  wait for the sharp one. More suns, planets and moons can be added on top, and rain, snow and fog too;
  clouds cannot, as with any set sky.
  Brightness is not to scale: a day sky is millions of times brighter than the Milky Way, so each is shown the way eyes that
  got used to it would see it.

CLOUDS AND WEATHER
  Under "weather" in the panel on the right are 15 buttons: Clear, Fair, Wisps, Cloudy, Overcast, Fog, Rain, Storm,
  Hail, Snow, Blizzard, Sandstorm, Ash, Petals, Leaves. They change the weather and leave the sun and colors alone.
  Below them the same thing in single knobs, for any mixture you like:
    gloom, what falls (rain, snow, hail, sand, ash, embers, petals, leaves, fireflies) and how much of it, fog and how
    high it stands, lightning, wet ground with puddles, lying snow, rainbow (opposite the sun), aurora (needs a dark sky)
  Clouds come in 6 kinds: flat sheet, puffs, towers, wisps, small ripples, gray blanket. Puffs and towers are solid,
  you can fly through them. They move with the wind, and their shadows go over the land.
  Ready-made skies: fair weather, thunderstorm, steady rain, after the rain, first snow, blizzard, morning fog, sandstorm,
  mackerel evening, northern lights, ash and embers, balloon morning. Their weather goes when you pick another sky,
  but weather you changed yourself stays.
  On a set piece it snows and rains on the piece only. On a cylinder, sphere or torus nothing falls.
  An exported sky has the clouds, fog, rainbow and aurora in it, but not what falls or flies. A cubemap "with the
  land" has all of it.

IN THE AIR
  Below the weather: how many airplanes, balloons and flocks of birds there are, and how high they fly. Airplanes and
  helicopters fly across or in circles with their propellers and lights going, balloons drift with the wind and glow at
  night, geese pass in a V, gulls and crows circle. They keep clear of hills and houses, and fly under hangtown.
  No airplanes over a set piece.
  44 models of things in the air are in Objects: 20 aircraft (airliner to camera drone), 15 balloons, airships, kites,
  parachutes and lanterns, 4 kinds of birds, 5 solid clouds. Place them with "off the ground, m", up to 300 m, or
  let a scatter node do it with "floats up to, m". Those stay where you put them.

NODES (N, for "start here" and the other projects' lands)
  Every node shows a small picture of what it gives. Rest the mouse on a node, a dot or a wire to read what it is.
  Adding      Tab, a double click or a right click on the board opens the list: type a few letters, Enter takes the
              first. All the longer lists can be searched like that, and the arrow keys work in them.
  Wires       drag from the dot on the right of a node to a dot on the left of another, or the other way round. What fits
              stays bright and the wire jumps to the nearest dot. Let go on nothing to add a node there. Click a dot for
              a list of what goes there. Right click a dot on the left to pull its wire out.
              Dots for things are red-brown, dots for numbers are black: they do not go into each other.
  How they run  "Wires" over the board, or right click a wire: Curved, Manhattan (right angles) or Subway (corners cut at 45
              degrees, each line in the color of the node it starts from). The last two go round the nodes and keep wires
              of different nodes apart. It is remembered in ggscapes.cfg next to the program.
  In between  double click a wire, or drop a loose node on it. The others move over to make room.
  Several     Shift and drag draws a frame, Shift and a click adds one or takes one out, Ctrl+A takes all. Drag one and
              all go along. They line up with their neighbors as you drag; hold Ctrl for no snapping.
  Right click a node for its menu: switch off, rename, wires off, numbers back, choose all that leads to it, and so on.
  On the land "Show on the land" (L) colors the ground by what the chosen node gives, dark blue for its lowest and yellow
              for its highest, with nothing standing in the way. Click through the nodes to see each. A node that only
              ends somewhere (Paint, Scatter) shows its mask. A model exported meanwhile has these colors too.
  Keys        Ctrl+C / X / V / D  copy, cut, paste at the mouse, double        Del  delete       M   off and on
              F  look at the chosen ones (mouse on the board)                  F2   rename       L   on the land
  Wheel zooms, drag moves the board, pull its upper edge to make it taller (double click there: as it was).
  Blue    makes something: noise, cells, waves, stamps, path, ramp, number, game ground, exact spot, exact line,
          whole city, real Earth
  Green   changes it: warp, levels, curve, terraces, smooth, rain, crumble, steepness, between,
          hollows, where water runs, spread, change
  Brown   joins two: combine, blend, formula
  Purple  the result: world (height and water), paint (ground color), scatter (any object),
          roads (power and phone lines too), weather, put here, exact road, layer above
  Violet  links land, sky and things: sky, sun and wind, near, shape of a thing, round again (see below), clock
  Red     builds things: a thing, together, repeat, move, turn a knob, lamp on it
  Teal    the sky and the look: this sky, turn a sky knob, sky color, sun or planet, this style, layout
  "Game ground" is the ground of one of the other projects, so they can be mixed with each other.
  Surprise me changes a few things at random; undo brings it back.
  Whatever you plug together still loops and still joins its neighbors.

EVERYTHING OUT OF NODES
  Things      "A thing" is any model or object. Together, Repeat (row, ring, grid, spiral, pile, stack), Move, Turn a knob
              and Lamp on it build with it. The end goes into Put here, Scatter or Shape of a thing.
              "Open as an object" in the panel turns what a node built into an object of your own.
  Exactly     Put here, Exact spot, Exact line and Exact road have a map in the panel: drag the dots.
  Cities      "Whole city" is hangtown, standing or hanging, or Fort Worth. Its mask says where, so a town can lie in
              your own hills. A street goes where the ground under it is no longer the city's.
              "Open as nodes" in the panel of those lands puts them on the board.
  Layers      "Layer above" is a second ground over the first: arches, ledges, bridges, floating islands. As many as you
              like, down to half a meter fine. Scatter "held by" a layer stands things on them. You can fly through them.
  Real Earth  a piece of the Earth as height, for any place. The map has a height every 20 km.
  Formula     your own sum. x and z are meters east and south; a b c what is plugged in; p q r s the numbers below it;
              seed and pi. + - * / ^ < > and brackets, sin cos abs sqrt floor fract sign exp log min max mod atan
              noise(x, z) hills(x, z) cells(x, z) clamp(v, low, high) mix(a, b, t) smooth(from, to, v) if(what, yes, no)
              Example: 20 * sin(x / 40) + 6 * noise(x / 25, z / 25)
  Clock       a number that changes by itself. The sky follows it smoothly; land and things grow again at every step.
  The sky     This sky, This style and Layout set them; Turn a sky knob turns any knob of the sky, a UniverseBox sky or the
              style by a number; Sky color and Sun or planet do the rest.
  To see them at work, under Lands: "a city as nodes", "arches and ledges", "standing stones" (a day that goes by),
  "the Alps, from the maps".
  Not in nodes: the inside of a model that is grown (its knobs are), the formulas of the other games (Game ground takes them
  whole), what you do by hand with the tools, and the Earth at 1 to 1,000 as a globe.

ONE THING LEADS TO ANOTHER (Connect, on the board and in the panel on the right)
  The land, the sky, the roads and the things can listen to each other. "Connect" has 21 ready-made links, a click each:
    from the roads    flowers along the roads
    from the things   fallen leaves under trees, mushrooms around trees, a forest floor under trees, gardens around
                      houses, streets to the houses, petals where the trees are, hills shaped like a rock
    from the sky      moss out of the sun, snowdrifts out of the wind, trees go bare in snow, greener when it is wet
    from the land     trees smaller higher up, reeds along the water, lilies on the water, it snows on the heights,
                      fog over the water
    round in a circle roots against the rain, trees keep each other company, houses and streets, water digs its own bed
  Each puts a few ordinary nodes on the board, to change as you like. These are the nodes they are made of:
    Near              how close something is: plug in Roads, Scatter, or World for its water
    Sky               a number out of the sky: lying snow, wind, wet ground, night, clouds and nine more
    Sun and wind      the slopes in the sun, in the shade, in the wind or out of it
    Shape of a thing  any object as a hill
    Weather           one of the 15 weathers, only where the mask is 1. It comes up as you get there and goes again
  Scatter has two more inputs. "Size" sets how big the things get. "Turns into" makes them another object; two grown
  ones of the same kind pass through everything in between, like an oak that slowly becomes a maple.
  A land that looks at the sky grows again when you change that part of the sky, and only then.
  They can go round in a circle, too: trees hold the ground, and the ground decides where trees stand. Plug the end back into
  the beginning and a "Round again" node puts itself in between. The land is then grown several times, and each time that
  node hands on what came out of the time before. Its knobs:
    times round             1 to 12. It is slower the more there are
    goes in                 in place of the first input, added to it, the higher, the lower, or the two multiplied
    how much of it          0 is as if there were no circle
    keeps of the time before  turn it up when something flips back and forth instead of settling
  In an endless land the neighbors have to agree at their borders. If a circle looks too far around itself it goes round
  fewer times there, and one with roads in it fades out toward the borders of the tile. Loops have no such limit.
  To see three circles at work: "round and round" under Lands. Switch its Round again nodes off to see what they do.
  To see it all at work: "one leads to another" under Lands. Give it Snow, or move the sun.

MAKING AN OBJECT
  Objects, New object. Add pieces (shapes or any model in the catalog), move, turn and stretch them
  with the handles or by number, color them, repeat them in a ring or a row, mirror them, add lights.
  Hold Ctrl while dragging for even steps; Ctrl+D duplicates a piece. Save puts it into the catalog, for placing or scattering.
  Any object there can be taken apart and changed as well.

GROWN FROM KNOBS
  Open one of the cards at the top of Objects and the panel on the right shows how it grows: height,
  crown, branches, wind, leaves, chips, layers and so on. It regrows while you drag.
  New seed (or R)   another one of the same kind
  Surprise me       changes a handful of knobs and colors at once; undo brings it back
  Save              puts yours into the catalog. Place it by hand or give it to a scatter node, which
                    uses three differently grown ones of it.
  Buildings         from a hut on stilts to a skyscraper: floors, roof, side wing, windows, balconies
  Towers            castle, lighthouse, onion dome, chimney: sides, lean, twist, what sits on top
  Walls             "bends round" closes one into an arena, "arched back" makes it a bridge, openings
                    and stories make an aqueduct
  "Broken" turns any of these three into a ruin and "overgrown" lets the ivy in.
  Grown pieces mix with shapes and other models in one object. Each has a simpler version that is
  drawn from afar. Export model writes the full one.

FILES (next to the exe)
  saved\     lands with their nodes and changes     assets\    your objects
  hdri\      set skies                              exports\   everything below
  Export model   .glb with vertex colors; the layout you see (tile, surface or piece)
  Export .vox    the land or object in blocks, for MagicaVoxel (with voxels on)
  Height maps    16-bit heights plus masks
  Export sky     .hdr panorama plus six cube sides
  Export cubemap six square pictures that close around one point, for skyboxes and reflections.
                 Size and kind of file are under "cubemap", at the end of the panel on the right:
                   Six sides   _px _nx _py _ny _pz _nz .png, 256 to 2048 wide
                   Cross       one .png, unfolded: up on top, then -x +z +x -z, down at the bottom
                   .dds, HDR   one file, 16-bit float, linear light, all six sides and mipmaps
                 "With the land" takes it from where the camera is, so fly to the spot first.
                 Without it you get the sky by itself.
                 Sides follow the usual order and turn of Direct3D, Vulkan and OpenGL: look up a direction
                 of the exported land (y is up) and you get what lies there. Signs read backwards on them.
                 "Flipped" swaps east and west, for Unity and three.js, which turn x round themselves.
                 With the land and a set sky, the sun in the .dds is no brighter than on screen.
  Keep as a set sky   the sky becomes a fixed .hdr in hdri\

BUILDING
  build.bat finds Visual Studio Build Tools (or g++), builds ggscapes.exe and copies it to
  ggscapes_prebuilt.exe. Shaders are embedded; with the Vulkan SDK's glslc around they are recompiled.
  tools\pack.cpp runs first and squeezes the shaders together. It also made src\earthdata.inc; to make that again, put the
  two repositories named under "the Earth" into obj\earthsrc\ (webgl-earth, basemap) and an empty file obj\repack.
  The coasts and rivers in src\earthfine.inc are made again with an empty file obj\refine.
  ggscapes.exe --validate turns on the Vulkan validation layer and writes ggscapes.log.

  Self-test: put words in obj\autotest (check lands street layouts objects skies ui files cube grown graphs
  roads wires machines orbs air links editor worlds voxels universe waves deep flora space works wonder cowtown earth style circles nodes, or all) and run build.bat. Log and pictures go to obj\test_results\.
  "robot" connects to the program over MCP and HTTP, works all of it, and puts a made-up model behind the Model page.
  "lookat curves parts moving" is the picture before and after, every curve, and what each effect costs.
  "earth models" is the Earth at 1 to 1,000. "check" compares hangtown's ten districts with the game's own generator.

SOURCE
  src\ai.h             the AI: what it asked for, done one small step per frame, its page, the models, the --mcp bridge;
                       src\aitools.h the list of tools and MCP; src\wire.cpp the network; src\json.h; src\aitest.h
  src\graph.h          the nodes: what each one does, and how a tile grows out of them
  src\things.h         things out of things, formulas, dots and lines, and tiles of the cities for the nodes; src\layers.h the
                       layers above; src\worldnodes.h the worlds that show them; src\nodetest.h their self-tests
  src\links.h          the ready-made links; src\shapes.h things as hills, and what lies between two things
  src\grounds.h        the other projects' ground formulas
  src\brycegen.h       Bryce's generator (the height of its land) and its default settings, as they are in the game
  src\worlds.h         the ready-made node worlds and their skies
  src\grow.h           models grown from knobs: a kind is a list of knobs and a function, a ready-made
                       one is a line in PRESETS
  src\growbuild.h      the houses, towers and walls among them
  src\growroad.h       what a path or road is built of; src\roads.h lays it over the land (heights, digging,
                       bridges, finding a way); src\roadtool.h draws it by hand
  src\growwire.h       masts, poles, pylons and their wires; src\wires.h strings them over the land
  src\growmach.h       vehicles and machines; src\growrides.h decides who is on a road, and where
  src\orbs.h           suns, planets and moons; shaders\orbs.glsl draws them
  src\ubxsky.h         the knobs and starting points of the UniverseBox skies; src\ubxsky.cpp turns them into a picture
  universebox_src\     the core of UniverseBox, by floration, unchanged (copied from ..\spak)
  src\weather.h        kinds of weather and the skies that come with it; shaders\weather.glsl draws clouds, fog,
                       snow and puddles, src\air.h what falls and who flies
  src\growair.h        aircraft, balloons, birds and solid clouds
  src\growstatue.h     statues; src\growwave.h electronics, neon, scenery and the barber shop; src\growwaves.inc the
                       ready-made ones of vaporwave, synthwave and barber beats
  src\deep.h           light in caves, clear water, and who lives there; shaders\deep.glsl draws both
  src\growdeep.h       cave things; src\growreef.h corals and plants; src\growsea.h animals and wrecks; src\growdeeps.inc the
                       ready-made ones
  src\growcave.h       what covers the walls and floors of caves; src\growcave.inc the ready-made ones; shaders\rock.glsl the
                       rock from close by
  src\growflora.h      flowers; src\growbush.h bushes, climbers, cacti and what lies on the ground; src\growfloras.inc the
                       ready-made ones
  src\growspace.h      spacecraft, moon bases, asteroids and alien life; src\growspace.inc the ready-made ones; src\worldspace.h
                       the six worlds; shaders\space.glsl nebula, galaxy and shooting stars
  src\growworks.h      industry and energy; src\growmake.h factories and homes; src\growsolid.h geometry; src\growworks.inc
                       the ready-made ones; src\worldworks.h their five worlds
  src\growwonder.h     wonders of nature and great works; src\growwonder.inc the ready-made ones; src\worldwonder.h their
                       worlds, written as text: a line for each node; src\growgreat.h and src\worldgreat.inc the later great works
  src\growplay.h       skiing, sculptures and graffiti; src\growplay.inc the ready-made ones; src\worldplay.inc their four worlds;
                       the lifts are in src\growwire.h
  src\growmarvel.h     what is beyond nature; src\growmarvel.inc the ready-made ones; src\worldmarvel.inc their world; running
                       water and petals that let light through are "flowing" and "opal" in shaders\mesh.frag
  src\gen_fortworth.h  the map of Fort Worth; src\growcowtown.h its landmarks, src\growcowtown.inc the ready-made ones
  src\growearth.h      the Earth; src\earth.cpp unpacks its maps and the shaders; shaders\globe.glsl draws its surface
  src\planet.h         the Earth at 1 to 1,000: its ground, which squares of it are drawn, places and towns; src\flight.h getting
                       about on it; shaders\planet.* and planetnear.glsl ground, sea, streets, clouds and air
  src\style.h          the stylizer: a finished tile in, a restyled one out; src\styles.inc the styles, one entry each;
                       src\growtoken.h and .inc the pieces they use; shaders\style.glsl and post.frag light and picture
  src\looks.h          the curves and knobs under "picture"; src\renderlook.inc the sun's shadows and what is done to a finished
                       scene; shaders\curves.glsl, ao.frag, glow.frag, mix.frag, taa.frag (self-test: src\looktest.h)
  src\plants.h         the fixed plants, stones and shapes
  src\tracks.h         how the wires of the node board find their way (self-test: tracks)
  src\editor.h         tools, node board, object editor
  src\cubemap.h        the sides of a cubemap and its files; src\export.h everything else that goes out
  src\voxel.h          a finished tile once more in blocks, and .vox files; shaders\voxel.vert draws the columns
  src\edits.h          changes made by hand; src\assets.h your own objects
  src\scape.h          what a land is made of: TileData, parts, meshes, layouts
  src\gen_hangtown.h   how hangtown does it; src\hangtown\ is its own generator and models
  A new noise landscape is a formula in grounds.h and a line in worlds.h.

FONT
  Datum, drawn for this program (src\font_datum.h).
