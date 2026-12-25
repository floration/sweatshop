CARLAND - an endless procedural driving game
=============================================

A world that is a pure function of its seed: cities, suburbs, desert, mountains, forest, farmland and coast, joined
by a real road network. Drive anywhere. Earn money from races, time trials, speed traps, vista points, discoveries and
skill chains (drift, big air, flips, near misses, top speed), and spend it on 17 vehicles, from a
motorcycle to an 18 wheeler, and their upgrades.

THE CITY SANDBOX
  The city is the game. Races happen out on the open streets, and you can ignore them and roam anywhere.
  - Four modes. CHECKPOINT: a chain of beacons across town against five rivals. Take any roads you like, cut
    through parks and alleys. A compass at the top points to the next one. CIRCUIT: laps of a city loop against
    rivals, following the chevrons. BLITZ: you alone against a countdown, checkpoints along the way, gold if you
    beat the par time. CRUISE (on the title screen): free roam with no events and no career, just the city.
  - You start in an exurb: a winding lane on the edge of a town, with open country close by and a garage near.
  - Police (src/police.h). Black and white patrol cars drive the streets at the speed limit. If one sees you speeding,
    running a red light, hitting cars or pedestrians, or ramming them, a pursuit starts: 1 to 5 stars, more cops the
    hotter it gets. They only know what they can see. In a chase they follow the line you drove, share where you
    were last seen, and every other car goes round to cut you off. They're ordinary sedans: about 110 km/h flat out
    at one star, 160 at five, and they only lean on you from three stars. Stop and they box you in; stopped near one
    for 2 s and you're BUSTED (a fine). Get out of sight, behind buildings or over a hill, and they search the streets
    where they lost you; stay out of sight for 12 s and you ESCAPE (cash and rep). Ducking into a garage also ends it.
  - Traffic stops at red lights. The busier town junctions have signals on a 22 s cycle.
  - Damage. Crashes dent the bodywork where they hit, and the car loses power as it gets battered. A little smoke
    under 30% health, fire near the end, and at zero it's totalled: towed back to the road, patched up just enough to
    drive, and billed. The parts behind the metal break too, and repairs cost money (see LIVING WITH A CAR).
  - Pedestrians (flat billboard sprites in coats, hats and dresses) walk the pavements and dive out of your way.
  - Trees and palms are flat camera-facing billboards in a poster style, and they sway in the wind.
  - Career. Wins, escapes and challenges earn REP. The ranks are ROOKIE, STREET RACER, PRO, ACE and LEGEND.
    Higher ranks unlock the faster cars in the garage and the tougher events further out. There are 8 challenges
    (win one of each race type, escape the police, a 3-star escape, smash 100 props, drive 50 km, win 10). See
    them under CAREER in the pause menu.
  - Settings: POLICE on/off, PEDESTRIANS on/off, TRAFFIC off/normal/heavy.

LIVING WITH A CAR (src/car.h, src/trade.h, src/life.h)
  Wheels      Each of the four has its own spring, load, grip, wear and slip. Load moves about as you brake, turn and hit
              bumps, tyres squash under it, and the grip depends on the ground under that one wheel. The panel by the
              speedo shows the load on each wheel and turns orange, then red, as the tyre goes.
  Damage      Engine (power), radiator (it overheats, then cooks the engine), gearbox (slow shifts, then no top gears),
              steering (pulls to one side), suspension, brakes, and each tyre. Where you hit decides what breaks.
              With a flat, stop and hold T to fit the spare.
  Setup       Tyre compound, differential, drivetrain, final drive, engine map, springs, ride height and brake bias. They
              are trade-offs, not upgrades. Going back to factory is free.
  Places      GARAGE (cars, upgrades, paint, setup, repairs), DEALERSHIP (cars 10% off, buys yours), REPAIR SHOP (cheap
              repairs, setup) and JUNKYARD (three wrecks a day, used parts good for 75%).
  Ownership   Every car keeps its own dents, worn parts, setup, distance and paint between sessions. Bring a wreck from the
              junkyard back to 100% and it counts as RESTORED.
  Business    THIS PLACE buys the place you're standing in. It earns by the game day (16 minutes), the till holds two days,
              it can be built up twice, and repairs there are half price.
  Work        J: DELIVERY, TRUCKING, TOWING, AMBULANCE and FIRE CREW. No truck of your own? You get one on hire for 70% of
              the pay. Each kind pays 6% more per job done, up to 20 jobs.

GHOSTS AND POSTCARDS (src/ghost.h, src/main.cpp)
  Ghosts      Your best run in each BLITZ is recorded and saved to ghosts\. Next time a see-through car drives it with you,
              and the race panel shows how many seconds ahead (-) or behind (+) you are.
  Postcards   P (or COPY POSTCARD in the pause menu) puts the world's seed, the spot you're at, which way you're facing and
              the time of day on the clipboard as one line of text. OPEN POSTCARD on the title screen goes there. If it's
              from another world you visit in your own car, nothing there is saved, and GO HOME takes you back.

WEATHER AND TRAFFIC (src/weather.h, src/life.h)
  Clear, cloudy, rain, storm, snow and fog follow on from each other every few minutes (SETTINGS > WEATHER turns it off).
  Rain wets the road, a storm floods the dips (hit one fast and you aquaplane), and snow settles and has to melt. The
  puddles and snow you see are the ones the tyres feel. Traffic slows down for it. It never rains in the desert: there
  the wind blows up dust storms instead.
  Roads are busiest around 8 am and 5 pm (with GRAPHICS on NORMAL; RETRO is always night). Drivers have accidents, more
  on bad roads: they block the lane, others go round, and an ambulance or fire engine drives there and clears it up.
  From three stars the police also lay spike strips ahead of you.

MULTIPLAYER (src/net.h)
  Up to 8 cars in one world: MULTIPLAYER on the title screen or in the pause menu. HOST, or FIND ONE ON THIS NETWORK, or
  type an address. Over the internet the host has to forward UDP port 27964. Guests grow the host's world from its seed
  and keep their own cars and money. Cars, clock, weather and waypoints are shared. When somebody starts an event the
  others get an offer: ENTER to line up with them.
  Traffic and police aren't shared: everybody has their own. Tested between two connections on one PC only.

THE CARS
  Eight racers, then the working fleet below. Every racer has a body of its own, about 20,000 triangles up close:
    PELLA HATCH     an upright eighties box           BRUTUS V8       a long bonnet, coke-bottle hips and a fastback
    CORVAN SEDAN    goochie's Volvo 142               KESTREL GT      a sixties grand tourer on wire wheels
    MAKO PICKUP     tall, square, chromed, real bed   VANTOR R        a wide modern coupe with a wing
    RASCA RALLY     flares, roof scoop, spotlights    ZEPHYR X        a mid-engined wedge
  - All of them have see-through glass with seats, a dash and a driver inside, real wheel arches, panel gaps, handles,
    mirrors, wipers, badges, number plates and wheels with brake discs. Each car has its own wheel design.
  - src/coach.h builds seven of them from curves (width, shoulder, underside, tuck-in, cabin ring), then projects the
    trim onto the finished surface so it follows the bodywork. src/volvo.h dresses the Volvo for the sedan, the police
    cars and the cab. To re-bake it after editing uploads/Volvo_142.fbx (headless Blender, writes src/car142.h):
      blender -b -P tools/fbx_to_car.py -- uploads/Volvo_142.fbx src/car142.h
  - Each model comes in three levels of detail: up close (your own car always), past 14 m and past 48 m.

THE WORKING FLEET (src/vehicles.h)
  Nine more to meet in traffic, buy in the garage, upgrade, paint, drive and race. They're all built in code.
    HORNET 750      a V-twin motorcycle with a rider. It leans into corners. Wreck it and the rider goes over the bars.
    CHECKER CAB     a taxi                            PARCEL VAN      a step van
    AMBULANCE       lights and a siren                MULE BOX TRUCK  a delivery truck with a roller door
    SCHOOL BUS      yellow, of course                 CITY BUS        slow and very hard to stop
    LADDER 9        a fire engine: ladder, lights and a siren
    LONGHAUL 18     an 18 wheeler. The trailer swings on its hitch, cuts corners and can jackknife, so turn in late.
  - Weight counts: a truck shoves a sedan aside and hardly feels it, and a bike comes off worst.
  - Siren: in the ambulance or the fire engine, H turns it on and off. Traffic ahead slows and pulls over for you.
    Some of the ones in traffic are on a call too, and they don't stop for red lights.
  - Traffic depends on where you are: 18 wheelers mostly on the motorways, cabs and city buses in town, vans, trucks
    and bikes anywhere. Rival racers still drive the eight racers.

CLEAN PICTURE (both graphics modes)
  Depth       The depth buffer runs backwards (1 near, 0 far), which keeps it exact out to the horizon, and every kind of
              road surface has a level of its own, 6 mm apart, so overlapping ones never flicker through each other. The self
              test shoots rays at every chunk it builds and fails if two surfaces lie in the same place.
  Patterns    Siding, bricks, windows, roof tiles and grain are averaged over the area a pixel covers (pulse, gone and grain
              in shaders/world.frag), so they fade to their mean color far away instead of making moire.
  Edges       The scene is drawn with 4 samples a pixel (MSAA) where the graphics card supports it.
  Shadows     A 4096 map read through a smooth 3x3 filter, from a point just off the surface, so nothing shadows itself.

GROUND TEXTURES (shaders/surface.glsl)
  Worked out per pixel from the position in the world, so there are no image files and nothing tiles or repeats.
  Tarmac      Stones in the surface, blotches of old and new, cracks that start and stop, oil stains, and two dark wheel
              tracks to every lane (they stop at junctions). Road paint is rubbed through in places.
  Grass       Blades and clumps, lush and dry patches (the standing grass takes the same colors), soil showing through.
  The rest    Pebbly soil, rippled sand, nearly smooth snow, layered rock on steep banks, stained and cracked paving.
  Country roads and lanes have earth verges that run into the grass. world.h marks each ground vertex as grass, earth or
  paved, and each road vertex with how far across the road it is (MB::kind). Detail finer than a pixel fades out.

NORMAL GRAPHICS
  SETTINGS > GRAPHICS switches between RETRO (the default: everything in the next four sections) and NORMAL. NORMAL
  draws at the window's full resolution in true colours, lit per pixel, with smoothed edges (FXAA in place of the RDP
  pass), a sharp UI, light bloom and hardly any vignette. It also swaps the permanent noir night for a real day and
  night, so SETTINGS > TIME OF DAY works. RESOLUTION, PALETTE and LIGHTING only apply to RETRO and keep their values.
  The self-test saves a _normal twin of each land's screenshot.

THE PALETTE
  Everything is printed in goochie's 39-ink base palette (muted ochres, oxbloods, slate blues, sage greens, a cream
  and a near-black). The post pass maps each pixel to its nearest two inks and ordered-dithers between them; the UI's
  paper, ink and accent colours are palette inks too. SETTINGS > PALETTE: FULL, SOFT (blended halfway) or OFF.

PER-VERTEX LIGHTING
  By default the world is lit per vertex (Gouraud), the N64 way: world.vert works out the sky/ground fill, street
  lamps, headlights, the sun, its highlight and the reflection vector at each corner, and the triangle blends them
  (shaders/lighting.glsl holds the light maths both stages share). Shadows, the window patterns and the textures stay
  per pixel. Headlight pools and lamp light go soft and blotchy over big triangles, like they did on the hardware.
  SETTINGS > LIGHTING switches back to PER PIXEL. The self-test saves city_noon/city_night with a _pixel twin to compare.

THE N64 LOOK (the pipeline from crabfox and carpet)
  The world draws at 360 lines (SETTINGS > RESOLUTION also has 240, 480 and native). The finished picture then goes
  through the RDP pass: written as a 16-bit framebuffer, 5 bits a channel with the magic-square dither, then the
  VI's anti-dither reconstruction and the divot filter. The VI pass scales it up to the window with 5-bit horizontal
  interpolation (nearest vertically) and gamma 1.15. The fine grain on the ground, asphalt, rock and leaves is read
  like a small N64 texture with 3-point filtering, and the film grain is gone. The paper UI is drawn on its own layer
  (up to 900 lines) and laid over the VI output through a soft blur, wider sideways than up and down. Lighting,
  shadows and fog are still per pixel, not per vertex like crabfox's.

JAZZ NOIR
  In RETRO graphics it's always night (the clock runs 9 pm to 3 am). An inky navy sky over a crimson haze, amber and red-orange windows,
  palm trees, teal light catching the stone, and a cool moon throwing long shadows; teal shadows and warm highlights in
  the grade, with film grain and a heavy vignette. The music is a little jazz combo (walking upright bass,
  brushes and ride, Rhodes comping and a muted horn) playing slow swung minor changes, all synthesised live.
  g_noir (src/game.h) switches the old day/night cycle back on.

Run carland_prebuilt.exe (Windows 10/11, any GPU with Vulkan 1.3). Saves go next to the exe (carland.sav, carland.cfg).

CONTROLS
  W / Up            throttle
  S / Down          brake, then reverse once stopped
  A D / Left Right  steer
  Space             handbrake (with the wheel turned it throws the tail out into a drift)
  Shift             nitro (every car has some; the upgrade adds more)
  R                 reset onto the nearest road        C  cycle camera
  M                 full-screen world map (Enter / right click sets a waypoint, F fast-travels to a garage, Tab
                    cycles places). Ground you haven't driven near (or seen from a vista) is under a fog of war:
                    mottled grey cloud with engraved hatching that fades off over the edge of what you've charted.
  Enter             enter a race or a garage when you're stopped near one
  F1                debug menu (also in the pause menu): give money, break / fix the car, blow up nearby cars,
                    teleport on the map or to your waypoint, fill / infinite nitro, god mode, super jump,
                    launch forward, max upgrades, unlock all cars, skip time. On the map, T teleports to the
                    cursor at any time.
  H                 horn (the siren in an ambulance or fire engine)
  J                 work: pick a job, or end your shift
  T (hold)          fit the spare when you're stopped with a flat
  P                 copy a postcard of where you are
  Esc               pause / settings
  F11 / Alt+Enter   fullscreen
  Gamepad (XInput): left stick steer, RT throttle, LT brake/reverse, A handbrake, B nitro, X enter, RB reset,
                    Y camera, Back map, Start pause.
  In the air        steer rolls (and yaws) the car, holding gas keeps it level, lifting off dips the nose,
                    brake lifts it. A nudge only: the hill or ramp does the flipping, you save the landing.

HANDLING (the sphere handling from the "car" prototype)
  Every car is a rolling ball with a handling layer on top. The layer keeps its own heading and yaw rate, apart
  from where the ball is rolling, so the car can point one way while it slides another. It runs a two-axle tyre
  model with slip angles, a grip peak and a slide level, a friction circle, load transfer and wheelspin.
  - Grip: the nose follows the steering up to a cornering limit. Steer harder than that and you push wide.
  - Drift: at speed, pull the handbrake with the wheel turned. While you're sliding, the throttle and steering set
    the drift angle and how tight the arc is. Steer in for more angle. Centre the wheel or countersteer to
    straighten out. A clean exit from a drift longer than ~1 s fires a DRIFT BOOST, and the longer the drift,
    the longer the boost.
  - Nitro: every car has 2.5 s of it (more with the upgrade), on SHIFT. Drifting, air time, landed flips and near
    misses refill it.
  - Flips: off a crest or a jump the body spins freely on every axis and keeps some of the ground's own rotation.
    Land within ~55 degrees of upright and you drive away (each full turn scores a FLIP in your skill chain).
    While a flip or roll is going, a flip assist speeds up or slows down the spin by up to a third so the car comes
    round onto its wheels as it lands. Committed flips land, but half-hearted ones still need a save.
    Land on your roof or side and you're WRECKED: the car burns out, its wheels fly off, the chain is lost and
    you're put back on the road.
  - Stunt ramps: wooden ramps sit beside the country roads and out in open fields. They show as orange dots on the
    map and minimap, and the ground under each one is levelled with a clear landing past it.
      KICKER     a long low ramp, for big air
      CURL       a steep curled lip that throws a backflip at about 90 km/h
      CORKSCREW  a banked lip that throws a barrel roll
      TABLE TOP  up, a flat top, and down again: jump it or drive over it
    Each ramp has a lane of cones into it and hay bales or barrels by the lip.
  - Knock things over: cones, barrels, round hay bales and the street furniture (hydrants, trash cans, mailboxes,
    parking meters, benches, stop signs, fences, scarecrows) go flying and score a SMASH in your skill chain. They're
    back in place once you've driven far enough away.
  - Feel: the body squats and bounces on landings, big landings shake the camera, the camera swings round to look
    down your line in a drift, the view widens on nitro and boosts, and tyres leave skid marks (rubber on the
    tarmac, ruts on dirt, sand and snow).
  Power, gearing, top speed, grip and drive layout (FWD / RWD / AWD) come from each car and its upgrades. Dirt,
  sand, grass and snow have less grip, and AWD copes best off the tarmac.

THE WORLD (src/maps.h, src/roads.h, src/town.h, src/world.h)
  Noise maps    Everything about a place is read off a table of named noise maps (MAP_LAND, MAP_MOUNT, MAP_URBAN...):
                sea, mountains, climate, farmland, woods, towns. They share a warp that bends their edges into bays and
                tongues. A relief map then eases the cliffs out, so any road that follows the land stays drivable.
  Zoning        Towns are zoned by maps of their own: DOWNTOWN, MARKET, HEIGHTS (flats), WORKS (industry), PARK and
                OUTSKIRTS. Each superblock takes the zone most of it is in, which picks its street pattern and what
                gets built. The HUD names it.
  Roads         Laid out in layers, the way US road maps are. First the main roads, about 960 m apart: dead straight
                "section line" roads over farmland, winding and sparser in hills and woods, and in town the avenues,
                knocked out of line. Then each superblock between them is filled in by itself, at its own angle and with
                its own pattern (see TOWNS); some are laid out along an old diagonal highway. A main road gathers up the
                streets from both sides and makes the junctions. A road only ever ends in a cul-de-sac. Away from the
                flat farmland roads wander from side to side as they go (wander in src/roads.h): most in the hills, a
                little on the avenues, and the lanes in the suburbs snake.
  Junctions     Every road runs dead straight through a junction and lines up with the one opposite. Most are square;
                about one in six is skewed, by up to 27 degrees, where the roads really come together at a slant, and
                some neighborhoods are platted askew altogether. Streets that reach a main road from both sides at
                nearly the same place are lined up into one crossroads, and on a hill all the roads at a junction share
                one slope, so their surfaces and pavements meet cleanly.
  Roundabouts   Small ones inside the neighborhoods, and big ones with trees on the island where some main roads meet,
                in town and out in the country. Everyone goes round to the right of the island (counterclockwise).
                How common they and the skewed junctions are is set in CityGenCfg (src/roads.h).
  Motorways     Every 5.8 km or so, both ways: two one-way carriageways, always bridged over what they cross, with
                barriers, piers, lamps and signs. Slip roads join them to the streets at interchanges, and
                cloverleafs join them to each other. Traffic, police, races and the GPS all use them.
  Hitbox        You drive on the very surface that's drawn (segPatch and roadAt in src/world.h). Where roads overlap in a
                junction it runs smoothly from one to the next. The road check drives over the steepest junctions of each
                area and fails on any ledge over 15 cm, or if the road felt isn't where it's drawn.
  Road check    The self test checks 48 areas of 4 km in six worlds (src/roadtest.h) for dead ends, places you can't
                reach or leave, crossings with no junction, low bridges, junctions that are too sharp (over 30
                degrees from square, or 15 for a slip road) or too close together, opposite roads that don't
                line up, steep roads, anything standing on a carriageway, and ground poking up through one.
  Saves from before this keep their cars, money and career. The map, finds and race results start again, because the
  places they were about have moved.

TOWNS
  Street patterns are taken from American cities, one per superblock, so two neighbors rarely line up:
    DOWNTOWN   tight square blocks, all turned to one angle that has nothing to do with the avenues (like Denver or
               Minneapolis, whose old grids follow the river and the railroad), packed with towers
    MARKET     smaller blocks square to a main road, shops wall to wall
    HEIGHTS    long narrow blocks of apartment buildings
    WORKS      a few big blocks: sheds, silos and stacks of containers in yards
    OUTSKIRTS  mostly curving lanes, loops and cul-de-sacs with only a few ways in; some older, plain grids
  Lots are then parcelled out along both sides of every street (src/town.h). The avenues get the commercial strip:
  stores at the back of their own parking lots, small shops up at the road, and gaps. Houses face the lanes and fan out
  round the end of a cul-de-sac. The odd junction inside a neighborhood is a roundabout with a lawn, flowers and a
  fountain or a big tree. Traffic lights stand where main roads meet and at the busier crossings, not on every corner.
  Towns are hilly: the streets roll up and down over crests a few hundred metres apart (around 4% on average, with the
  odd steep bit to catch air over), and the roundabout islands tilt with the road.
  The ground is graded for every building: each plot is cut and filled to a nearly level terrace that meets its street,
  with a bank down or up to the next one. Floors sit at the highest ground along the walls, so nothing is buried; a
  concrete foundation shows under the low side, and houses get front steps. Farmyards and garages are leveled the same
  way. The self test measures the ground along every wall it builds and fails if any building is cut into it.
  g_townHill (src/maps.h) sets how big the hills are.

THE SMALL STUFF (src/details.h)
  35 kinds of detail, placed by the seed like everything else and drawn within about 320 m of you:
    on the road    crosswalks with stop lines (traffic stops short of them), manholes (a few steam), patches and tar cracks,
                   storm drains, turn arrows, roadworks with cones and a barrier
    sidewalks      hydrants (hit one and it bursts into a fountain), trash cans, mailboxes, parking meters, benches,
                   bus shelters, phone booths, stop signs, street name signs, speed limits, planters, newspaper boxes,
                   bags of trash
    lots           parked cars, garden fences and hedges, driveways and front paths, swimming pools
    buildings      rooftop water tanks, fire escapes, striped shop awnings
    country        guard rails round bends and along drops, bend warnings and chevrons, billboards, power lines, farm fences, windpumps and scarecrows, grass and wild flowers and bushes,
                   logs and stumps
    water          sailboats and buoys
  Greenery is thickest where people live and in the parks: trees line both sides of the streets there (each street keeps
  to one kind of tree), more stand in the gardens, houses and flats have bushes and flowers along their walls, some
  gardens end in a hedge, and the parks are half woodland, half flower meadow (greenery and beds in src/world.h).
  There are twenty kinds of tree (src/trees.h), each with its own shape, size and color: oak, maple in autumn red, birch,
  willow, poplar, cypress, cherry in blossom, purple jacaranda, golden ginkgo, fruit trees, acacia, stone pine,
  eucalyptus, spruce, snowy spruce, redwood, fan palm, date palm, joshua tree and dead ones. They grow where they'd like
  it: redwoods, birches and spruces in the forests, spruces on the mountains, palms on the coast, joshua trees in the
  desert, fruit trees and poplars round the farms. In parks and out in the wild they gather in stands of mostly one kind.
  (test_results\tree_types.png has one of each; trees_*.png show them growing.)
  And fourteen kinds of bush (src/bushes.h): boxwood balls, clipped cones, hydrangeas, roses, lavender, azaleas,
  forsythia, juniper, holly with berries, burning bush, ferns, pampas grass, sagebrush and agave. Each house plants two
  kinds along its walls; in the parks and the country they grow in thickets, mostly one kind to a drift: ferns under the
  forest trees, juniper on the hills, pampas grass by the sea, sagebrush and agave in the desert. You can drive through
  them. (test_results\bush_types.png has one of each.)
  And sixteen kinds of flower (src/flowers.h): daisies, poppies, tulips, sunflowers, dandelions, cornflowers, bluebells,
  foxgloves, lupins, daffodils, irises, marigolds, crocuses, lilies, edelweiss and desert gold. Each house grows one kind
  along its walls, roundabouts have two rings of them, and elsewhere they come up in drifts of mostly one kind: bluebells
  in the forests, poppies and cornflowers in the meadows and along the field edges, edelweiss in the mountains, lilies by
  the sea, desert gold on the sand, and some fields are all sunflowers. They sway with the grass and go down under the
  car (drawFlowers in src/grass.h). (test_results\flower_types.png has a clump of each; flowers_*.png are the drifts.)
  Real grass grows out to 70 m round the camera (src/grass.h): short on lawns, longer in parks, long in meadows and under
  the forest trees, and tall in the wheat fields. It takes the color of the ground it stands on, sways in the wind in
  gusts, and lies down under your car. The blades are made afresh each frame, thinning out with distance.
  (test_results\grass_*.png)
  The self test counts every kind (of detail, tree and bush), notes a PROBLEM if any is missing or if street furniture
  stands on a road, and photographs one of each (test_results\detail_01..35.png, all together in details_sheet.png).

CITY CIRCUITS
  Circuit races in town are found in the street network, not drawn freehand. For each race the generator walks about
  100 random closed loops over the town streets (no street or junction used twice, round the roundabouts properly),
  then checks each one: closed, no crossings or overlapping sections, no impossible turns, no straight much over 230 m.
  The survivors are scored on corner count (aim 13-22) and variety (25%), shape (20%), straight lengths (20%),
  left/right balance (15%), corner radius variety (10%) and flow (10%, fewer hairpins and repeats). The best one wins.
  The knobs live in CityGenCfg (src/roads.h) and TrackGenCfg (src/game.h). It's all seeded, so a world's circuits are
  always the same.
  Debug menu (F1): TRACK DEBUG ON MAP draws the junctions, roundabouts, every candidate loop (red = rejected) and the
  last built circuit coloured by corner (red tight < 20 m, orange < 45 m, green sweeping) with direction arrows and
  the score breakdown. REROLL CITY CIRCUITS makes every city race pick a new loop.

UPGRADES YOU CAN SEE
  Every upgrade level changes how the car looks. On the garage's UPGRADES tab, the car on the turntable wears the
  next level of whatever you've highlighted, and the camera swings round to that part.
    ENGINE   bonnet vents and twin exhausts, then a scoop, then a supercharger and quad exhausts
    TYRES    (stock: that car's own wheels) wider tyres on alloys, then gold mesh wheels, then
             the fattest tyres on black race wheels
    WEIGHT   a carbon bonnet, then a carbon roof, then a carbon boot and wing
    GEARBOX  a front splitter, then a rear diffuser, then a big rear wing
    NITRO    bonnet stripes, then stripes over the roof and boot, then side stripes
  Rival racers show their upgrades too. The bike, vans, trucks and buses have parts of their own; the garage says what
  each level adds.

BUILD
  build.bat finds Visual Studio Build Tools via vswhere (falls back to g++), builds carland.exe and copies it to
  carland_prebuilt.exe. Raw C++17 + Vulkan loaded from vulkan-1.dll at runtime, Win32 window/input/waveOut audio,
  no libraries. Shaders are embedded as SPIR-V (src/spv, recompiled when the Vulkan SDK's glslc is installed).
  The UI is styled like jazz-age paper prints: opaque cream cards with ink double rules and hard print shadows,
  ink, mustard and vermillion type, a printed speedo dial and a printed map. Colours drawn onto paper are turned
  into printing inks automatically (ui.h inkOf).
  The text is set in Park Lane (fonts/parklane.ttf, baked into the exe as src/font_parklane.inc; build.bat regenerates
  that when it's missing). GDI rasterises it anti-aliased at each text size the HUD uses, and each glyph is stored as
  a few merged rectangles. The hand-drawn "Redline" pixel font (src/font_redline.h) is the fallback.
  Developer test: create obj\autotest and build.bat runs the self test, in sixteen parts, five at a time
  ("carland.exe --shots=roads", race, motorway, fleet, police, checkpoints, town, map, lands, worlds, stunts, garage, cars, details, life, ghosts; plain --shots
  does the lot in one go). It checks the road network, drives an 11 km motorway trip and two whole races on autopilot, three police chases,
  drag-tests every car, jumps the stunt ramps, and writes screenshots and logs to test_results\. Name parts in
  obj\autotest (say: details) to run only those: that one is enough after adding plants, props and other small things.
