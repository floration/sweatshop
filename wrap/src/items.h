// items.h - everything a curator can collect, build, hire and complete. All plain data.
#pragma once
#include "base.h"

enum { C_MIN, C_BUG, C_ANI, C_FOS, C_ART, C_SKY, C_N };
static const char* CATS[C_N] = { "Minerals", "Insects", "Animals", "Fossils", "Artifacts", "Sky & Space" };
static const u32 CATCOL[C_N] = { 0x7a5c9a, 0x5f8a3c, 0xa8693a, 0x8a7a5c, 0xa8433c, 0x3a6a94 };
static const char* TIERS[6] = { "", "Common", "Uncommon", "Rare", "Exceptional", "Legendary" };
static const u32 TIERCOL[6] = { 0, 0x7d7466, 0x3f7a54, 0x35639c, 0x7c4a9c, 0xb8842a };
static const char* FACTN[4] = { "Found in", "Age", "Made of", "Measures" };

struct ItemDef { const char* name; u8 cat, tier, size, low; int price; const char* fact[4]; const char* blurb; };
static const ItemDef ITEMS[] = {
    // ---- minerals
    {"Granite Lump",C_MIN,1,1,0,35,{"Cornwall, England","About 280 million years","Quartz, feldspar, mica","21 cm across"},"Cooled slowly, deep underground, which is why you can see the crystals."},
    {"Pyrite Cubes",C_MIN,1,1,0,90,{"Navajun, Spain","About 100 million years","Iron sulfide","14 cm across"},"Fool's gold. The cubes grow this square all by themselves."},
    {"Rose Quartz",C_MIN,1,1,0,130,{"Minas Gerais, Brazil","About 500 million years","Quartz","18 cm across"},"The pink comes from tiny fibers of another mineral inside the quartz."},
    {"Desert Rose",C_MIN,2,1,0,420,{"Sahara, Tunisia","A few thousand years","Gypsum and sand","25 cm across"},"Grows under the sand where salty water dries out."},
    {"Amethyst Geode",C_MIN,2,1,0,700,{"Artigas, Uruguay","About 130 million years","Quartz with iron","48 cm tall"},"Once a gas bubble in lava. Water filled it with crystals, one drop at a time."},
    {"Malachite",C_MIN,2,1,0,950,{"Katanga, DR Congo","About 60 million years","Copper carbonate","30 cm across"},"Egyptians ground it up for green eye paint."},
    {"Bismuth Crystal",C_MIN,3,1,0,3400,{"A laboratory, Germany","Grown last year","Bismuth metal","22 cm across"},"The staircase shape is natural. The rainbow is a skin of rust, thinner than a soap film."},
    {"Watermelon Tourmaline",C_MIN,3,1,0,6800,{"Paprok, Afghanistan","About 30 million years","Boron silicate","19 cm tall"},"The fluid it grew from changed partway through, so the color did too."},
    {"Black Opal",C_MIN,4,1,0,42000,{"Lightning Ridge, Australia","About 100 million years","Silica and water","11 cm across"},"Stacks of tiny glass spheres split the light into colors."},
    {"The Star of Kimberley",C_MIN,5,1,0,240000,{"Kimberley, South Africa","About 3 billion years","Carbon","243 carats"},"Older than fish, older than leaves. It was already old when the first animals appeared."},
    // ---- insects
    {"House Cricket",C_BUG,1,1,0,30,{"A kitchen, everywhere","Caught last summer","Chitin","2 cm long"},"Count the chirps in 14 seconds, add 40, and you have the temperature in Fahrenheit."},
    {"Ladybird Family",C_BUG,1,1,0,65,{"Kent, England","Caught last spring","Chitin","8 mm long"},"One ladybird can eat 5,000 aphids in its life. Gardeners send thank-you notes."},
    {"Monarch Butterfly",C_BUG,1,1,0,120,{"Michoacan, Mexico","Caught last autumn","Chitin scales","10 cm wingspan"},"Flies up to 4,800 km to a forest it has never seen."},
    {"Stag Beetle",C_BUG,2,1,0,380,{"New Forest, England","Collected in 1954","Chitin","7 cm long"},"The jaws are for wrestling. They are too clumsy to bite with."},
    {"Emperor Dragonfly",C_BUG,2,1,0,560,{"Camargue, France","Collected in 1961","Chitin","8 cm long"},"Catches nearly everything it chases, and it eats on the wing."},
    {"Orchid Mantis",C_BUG,2,1,0,980,{"Penang, Malaysia","Collected in 1988","Chitin","6 cm long"},"Looks more like a flower than the flowers do. Bees agree, briefly."},
    {"Blue Morpho",C_BUG,3,1,0,3200,{"Madre de Dios, Peru","Collected in 1932","Chitin scales","15 cm wingspan"},"There is no blue in it. The scales are shaped to throw back only blue light."},
    {"Hercules Beetle",C_BUG,3,1,0,5600,{"Guadeloupe","Collected in 1908","Chitin","17 cm long"},"Half of its length is horn."},
    {"Queen Alexandra's Birdwing",C_BUG,4,1,0,38000,{"Oro, Papua New Guinea","Collected in 1906","Chitin scales","25 cm wingspan"},"The largest butterfly there is. The first one collected was brought down with a shotgun."},
    {"Leafcutter Colony",C_BUG,5,2,0,170000,{"Soberania, Panama","Founded nine years ago","Two million living ants","2 m across"},"They don't eat the leaves. They farm fungus on them, and have for 50 million years."},
    // ---- animals
    {"Field Mouse",C_ANI,1,1,0,45,{"Yorkshire, England","Mounted in 1974","Fur over wood wool","9 cm long"},"Builds little signposts out of leaves and twigs so it can find its way."},
    {"Herring Gull",C_ANI,1,1,0,95,{"Whitby, England","Mounted in 1969","Feathers over cork","60 cm long"},"Stamps on grass to sound like rain, and eats the worms that come up."},
    {"Red Fox",C_ANI,1,1,0,180,{"Bavaria, Germany","Mounted in 1958","Fur over wood wool","70 cm long"},"May use the Earth's magnetic field to judge a pounce."},
    {"Barn Owl",C_ANI,2,1,0,640,{"Castile, Spain","Mounted in 1937","Feathers over cork","36 cm tall"},"Its face is a dish that collects sound. It can hunt in total darkness."},
    {"Emperor Penguin",C_ANI,2,1,1,1150,{"Ross Island, Antarctica","Mounted in 1911","Feathers over plaster","1.1 m tall"},"Dives deeper than 500 meters on one breath."},
    {"Nile Crocodile",C_ANI,2,2,0,1600,{"Lake Nasser, Egypt","Mounted in 1926","Hide over iron frame","4 m long"},"Carries its babies to the water in its mouth. Very gently."},
    {"Gray Wolf",C_ANI,3,2,0,5200,{"Carpathians, Romania","Mounted in 1899","Fur over wood wool","1.3 m long"},"Every dog you have ever met is a cousin of this one."},
    {"Giant Tortoise",C_ANI,3,2,0,8600,{"Aldabra, Seychelles","Mounted in 1890","Shell and hide","1.2 m long"},"It was about 150 when it died. It had met people born in the 1700s."},
    {"Polar Bear",C_ANI,4,2,0,52000,{"Svalbard, Norway","Mounted in 1884","Fur over iron frame","2.6 m long"},"The fur is see-through and the skin under it is black."},
    {"African Elephant",C_ANI,5,3,0,270000,{"Laikipia, Kenya","Mounted in 1921","Hide over iron frame","3.3 m tall"},"The trunk has some 40,000 muscles. Your whole body has about 650."},
    // ---- fossils
    {"Ammonite",C_FOS,1,1,0,50,{"Lyme Regis, England","About 190 million years","Limestone","16 cm across"},"A relative of the squid that lived in the last room of its own shell."},
    {"Trilobite",C_FOS,1,1,0,100,{"Alnif, Morocco","About 390 million years","Limestone","9 cm long"},"Its eyes had lenses of solid crystal."},
    {"Megalodon Tooth",C_FOS,1,1,0,150,{"South Carolina, USA","About 10 million years","Enamel and phosphate","16 cm tall"},"The shark had about 276 of these at a time and dropped them constantly."},
    {"Fossil Fern",C_FOS,2,1,0,390,{"Mazon Creek, USA","About 308 million years","Ironstone","34 cm tall"},"From the swamp forests that turned into coal."},
    {"Fly in Amber",C_FOS,2,1,0,850,{"Kaliningrad, Russia","About 44 million years","Tree resin","7 cm across"},"It sat down for one second."},
    {"Dinosaur Nest",C_FOS,2,1,0,1700,{"Gobi Desert, Mongolia","About 75 million years","Sandstone","55 cm across"},"Named for an egg thief, until one was found sitting on eggs. They were its own."},
    {"Ichthyosaur",C_FOS,3,2,0,7400,{"Holzmaden, Germany","About 180 million years","Slate","2.1 m long"},"A reptile that went back to the sea and ended up shaped like a dolphin."},
    {"Triceratops Skull",C_FOS,3,2,0,13500,{"Hell Creek, USA","About 67 million years","Mineralized bone","2.3 m long"},"The holes in the frill of some skulls match the horns of others."},
    {"Woolly Mammoth",C_FOS,4,3,0,64000,{"Yakutia, Russia","About 28,000 years","Bone and ivory","3.1 m tall"},"The last ones were still alive when the pyramids were being built."},
    {"Tyrannosaurus Rex",C_FOS,5,3,0,340000,{"Hell Creek, USA","About 66 million years","Mineralized bone","12 m long"},"Closer in time to you than to Stegosaurus."},
    // ---- artifacts
    {"Flint Arrowhead",C_ART,1,1,0,40,{"Norfolk, England","About 4,000 years","Flint","4 cm long"},"Made in minutes by someone who had made thousands."},
    {"Roman Coin Hoard",C_ART,1,1,0,90,{"Somerset, England","About 1,700 years","Bronze and silver","312 coins"},"Buried by somebody who planned to come back."},
    {"Clay Oil Lamp",C_ART,1,1,0,140,{"Jerusalem","About 1,900 years","Fired clay","10 cm long"},"The soot on the spout is original."},
    {"Greek Amphora",C_ART,2,1,0,780,{"Attica, Greece","About 2,500 years","Fired clay","52 cm tall"},"Won at the games in Athens. It came full of olive oil."},
    {"Viking Sword",C_ART,2,1,0,1350,{"Trondelag, Norway","About 1,100 years","Pattern-welded steel","91 cm long"},"Bent double and buried with its owner, then straightened by a farmer."},
    {"Samurai Helmet",C_ART,2,1,0,1900,{"Kyoto, Japan","About 400 years","Lacquered iron","44 cm tall"},"The horns broke off easily, on purpose, so they wouldn't snag."},
    {"Suit of Armor",C_ART,3,1,1,6400,{"Augsburg, Germany","About 500 years","Steel and leather","1.8 m tall"},"You could do a cartwheel in it. People did, to show off."},
    {"Painted Sarcophagus",C_ART,3,2,0,14500,{"Thebes, Egypt","About 3,000 years","Painted cedar","1.9 m long"},"The eyes are painted open so its owner can watch the sunrise."},
    {"Terracotta Warrior",C_ART,4,1,1,58000,{"Xi'an, China","About 2,200 years","Fired clay","1.8 m tall"},"One of about 8,000. No two of the faces are quite the same."},
    {"Golden Funerary Mask",C_ART,5,1,0,310000,{"Valley of the Kings, Egypt","About 3,300 years","Gold and lapis lazuli","54 cm tall"},"Ten kilos of gold, made to be seen once and then never again."},
    // ---- sky and space
    {"Tektite",C_SKY,1,1,0,60,{"Khorat, Thailand","About 790,000 years","Natural glass","6 cm long"},"Splashed out of the ground by a meteorite, and landed as glass rain."},
    {"Pocket Sundial",C_SKY,1,1,0,110,{"Nuremberg, Germany","About 400 years","Gilt brass","7 cm across"},"A wristwatch for people without wristwatches. Useless at night."},
    {"Iron Meteorite",C_SKY,1,1,0,170,{"Campo del Cielo, Argentina","About 4.5 billion years","Iron and nickel","23 cm across"},"The heart of a small world that broke up before the Earth was finished."},
    {"Brass Telescope",C_SKY,2,1,0,720,{"London, England","About 240 years","Brass and glass","1.1 m long"},"Good enough to see Saturn's rings, and the neighbors."},
    {"Pallasite Slice",C_SKY,2,1,0,1300,{"Fukang, China","About 4.5 billion years","Iron and olivine","36 cm across"},"Space gemstones set in space iron."},
    {"Star Globe",C_SKY,2,1,0,1850,{"Amsterdam, Netherlands","About 350 years","Paper, plaster, brass","68 cm tall"},"Shows the sky from the outside, so every constellation is backward."},
    {"Grand Orrery",C_SKY,3,2,0,9200,{"Derby, England","About 250 years","Brass and mahogany","1.4 m across"},"Turn the handle and a year goes by. Neptune is missing. Nobody had found it yet."},
    {"Moonwalk Suit",C_SKY,3,1,1,16000,{"Delaware, USA","Sewn in 1969","21 layers of fabric","1.9 m tall"},"Stitched by hand by people who normally made bras and girdles."},
    {"Moon Rock",C_SKY,4,1,0,72000,{"Sea of Tranquility, the Moon","About 3.7 billion years","Basalt","9 cm across"},"Older than nearly every rock on Earth. It has never been rained on."},
    {"Lunar Lander",C_SKY,5,3,0,390000,{"New York, USA","Built in 1968","Aluminum and foil","7 m tall"},"A test article that never flew. Parts of the hull are as thin as kitchen foil."},
};
static const int IT_N = sizeof ITEMS / sizeof ITEMS[0];

struct SetDef { const char* name; int n; u8 it[4]; const char* line; };
enum { I_GRANITE, I_PYRITE, I_ROSEQ, I_DROSE, I_AMETH, I_MALA, I_BISM, I_TOURM, I_OPAL, I_DIAM, I_CRICK, I_LADY, I_MONAR, I_STAG, I_DRAGON, I_MANTIS, I_MORPHO, I_HERC, I_BIRDW, I_COLONY,
    I_MOUSE, I_GULL, I_FOX, I_OWL, I_PENG, I_CROC, I_WOLF, I_TORT, I_BEAR, I_ELEPH, I_AMMON, I_TRILO, I_MEGAL, I_FERN, I_AMBER, I_NEST, I_ICHTH, I_TRICE, I_MAMM, I_TREX,
    I_ARROW, I_COINS, I_LAMP, I_AMPH, I_SWORD, I_HELM, I_ARMOR, I_SARCO, I_WARR, I_MASK, I_TEKT, I_DIAL, I_IRON, I_SCOPE, I_PALL, I_GLOBE, I_ORRERY, I_SUIT, I_MOON, I_LANDER };
static const SetDef SETS[] = {
    {"Fool's Gold",3,{I_PYRITE,I_COINS,I_DIAL},"Shiny, and mostly not what it looks like."},
    {"The Garden at Dusk",4,{I_CRICK,I_LADY,I_MOUSE,I_OWL},"Everyone here is about to eat somebody."},
    {"Wings",4,{I_MONAR,I_DRAGON,I_GULL,I_MORPHO},"Four different answers to the same problem."},
    {"Deep Time",4,{I_AMMON,I_TRILO,I_FERN,I_ICHTH},"The world before anyone was watching."},
    {"The Armory",3,{I_SWORD,I_HELM,I_ARMOR},"What to wear, and what to wear it against."},
    {"Night Sky",4,{I_IRON,I_SCOPE,I_GLOBE,I_ORRERY},"How we worked out where we are."},
    {"Glitter",4,{I_ROSEQ,I_AMETH,I_TOURM,I_DIAM},"Bring sunglasses."},
    {"The Nile",3,{I_CROC,I_SARCO,I_MASK},"Gold, gods and teeth."},
    {"Ice Age",4,{I_ARROW,I_WOLF,I_FOX,I_MAMM},"Cold, hungry and well dressed."},
    {"Cold Feet",3,{I_GULL,I_PENG,I_BEAR},"These two never met. Look it up."},
    {"Thunder Lizards",3,{I_NEST,I_TRICE,I_TREX},"The reason half of your visitors came."},
    {"One Small Step",4,{I_TEKT,I_SUIT,I_MOON,I_LANDER},"There and back."},
};
static const int SET_N = sizeof SETS / sizeof SETS[0];

enum { A_BENCH, A_PLANT, A_BIN, A_BOX, A_LAMP, A_INFO, A_VEND, A_CAM, A_WC, A_SHOP, A_CAFE, A_FOUNT, A_N };
struct AmenDef { const char* name; int size, price, upkeep, rank; const char* line; };
static const AmenDef AMEN[A_N] = {
    {"Bench",1,45,0,0,"Tired visitors sit down, and then stay longer."},
    {"Potted Palm",1,60,1,0,"Makes a room nicer to stand in."},
    {"Bin",1,30,0,0,"Far less litter within four tiles."},
    {"Donation Box",1,110,0,0,"Happy visitors who pass it drop something in."},
    {"Floor Lamp",1,80,1,0,"Warm light. Makes a room nicer to stand in."},
    {"Info Panel",1,160,0,1,"Exhibits within two tiles are worth 10% more to visitors."},
    {"Vending Machine",1,380,3,1,"Cures thirst and makes a little money."},
    {"Security Camera",1,900,6,2,"Thieves seen within six tiles are marked before they strike."},
    {"Restroom",2,850,8,1,"Nobody gives five stars while crossing their legs."},
    {"Gift Shop",2,2600,20,2,"Visitors buy souvenirs on the way out. The happier, the more."},
    {"Cafe",2,6500,45,3,"Cures thirst and tired feet, and earns well."},
    {"Fountain",2,11000,15,3,"The grandest way to make a room nicer to stand in."},
};
enum { S_JAN, S_GUARD, S_GUIDE, S_REST, S_REG, S_N };
struct StaffDef { const char* name; int wage, rank, max; const char* line; };
static const StaffDef STAFF[S_N] = {
    {"Janitor",22,0,6,"Sweeps up litter, so you don't have to click it."},
    {"Guard",55,1,6,"Walks the floor. Catches any thief who comes close."},
    {"Guide",70,1,6,"Visitors standing nearby enjoy exhibits more."},
    {"Restorer",110,2,3,"Slowly repairs whatever is in the worst condition."},
    {"Registrar",95,2,1,"Checks every seller's papers and stamps the fakes."},
};
struct RankDef { const char* name; int appeal, count, rep; };
static const RankDef RANKS[] = { {"Rented Shed",0,0,0},{"Curiosity Room",28,5,0},{"Village Museum",95,11,35},{"Town Museum",230,18,45},{"City Museum",560,26,55},{"National Museum",1200,36,60},{"Wonder of the World",2200,48,70} };
static const int RANK_N = 7;
static const char* STANDS[4] = { "Bare Crate", "Painted Plinth", "Glass Case", "Lit Marble" };
static const char* FINISH[4] = { "Bare Concrete", "Floorboards", "Parquet", "Marble" };
static const int FINCOST[4] = { 0, 280, 2600, 18000 };
static const float FINMUL[4] = { 1.0f, 1.08f, 1.18f, 1.32f };
struct AdDef { const char* name; int price, days, rank; float mul; const char* line; };
static const AdDef ADS[] = { {"Flyers",50,2,0,1.35f,"Two boys and a bucket of glue."},{"Newspaper Ad",450,3,1,1.5f,"Page nine, under the crossword."},{"Radio Spot",2600,3,2,1.7f,"With a jingle. You can't stop the jingle."},{"Television",16000,4,4,1.95f,"Thirty seconds, in color."} };
struct TripDef { const char* name; int price, days, rank, tmin_, tmax_, n; const char* line; };
static const TripDef TRIPS[] = { {"A Weekend Dig",220,2,0,1,1,2,"A shovel, a tent, a hopeful student."},{"Field Season",2400,3,1,1,2,3,"Trucks, permits and a cook."},{"Grand Expedition",19000,4,3,2,3,3,"Two ships and a brass band to see them off."},{"The Big One",98000,5,4,3,4,3,"Nobody has gone that far. You're paying for that."} };
static const char* PLACES[C_N] = { "the mountains", "the rainforest", "the wild coast", "the badlands", "the old cities", "the impact craters" };
static const int ROOMCOST[12] = { 0, 350, 900, 2400, 5500, 11000, 20000, 34000, 52000, 76000, 105000, 140000 };
