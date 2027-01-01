// motifs.h - the catalog of every motif, by subject. The list order is the order in the picker; styles refer to motifs by name or to a whole subject as @subject.
#pragma once
#include "clip7.h"
#include "clip8.h"
#include "clip9.h"
#include "sculpt.h"

struct Motif { const char* name; void (*fn)(G&, float); int cat; };
enum { CT_ANIMALS, CT_PEOPLE, CT_FACES, CT_SPOOKY, CT_FOOD, CT_NATURE, CT_SPACE, CT_TECH, CT_MUSIC, CT_TRAVEL, CT_PLAY, CT_MAGIC, CT_THINGS, CT_SIGNS, CT_ABSTRACT, CT_PIXEL, CT_COUNT };
static const char* const CAT_NAMES[] = { "animals", "people", "faces", "spooky", "food", "nature", "space", "tech", "music", "travel", "play", "magic", "things", "signs", "abstract", "pixel" };
#define M_(n) { #n, m_##n, CAT }
static const Motif MOTIFS[] = {
#define CAT CT_ANIMALS
    M_(butterfly), M_(fish), M_(dolphin), M_(duck), M_(frog), M_(cat), M_(wolf), M_(snake), M_(dog), M_(rundog), M_(horse), M_(pig), M_(cow), M_(sheep), M_(chicken), M_(owl), M_(raven), M_(parrot), M_(flamingo), M_(swan), M_(penguin), M_(shark), M_(whale), M_(octopus), M_(jellyfish), M_(crab), M_(seahorse), M_(starfish), M_(fishbowl), M_(turtle), M_(snail), M_(bee), M_(ladybug), M_(moth), M_(caterpillar), M_(scorpion), M_(dragon), M_(unicorn), M_(trex), M_(elephant), M_(monkey), M_(lion), M_(panda), M_(bunny), M_(labmouse), M_(hamsterwheel), M_(fox), M_(pawprints), M_(goose), M_(koala), M_(hedgehog), M_(giraffe), M_(crocodile), M_(toucan), M_(bear), M_(peacock), M_(camel), M_(goat), M_(beetle),
#undef CAT
#define CAT CT_PEOPLE
    M_(wizard), M_(clown), M_(devil), M_(angel), M_(cowboy), M_(ninja), M_(pirate), M_(astronaut), M_(santa), M_(caveman), M_(stickdancer), M_(runningman), M_(digger), M_(moai), M_(marble_bust), M_(statueliberty), M_(robot), M_(handshake), M_(pointhand), M_(thumbsup), M_(peacehand), M_(rockhand), M_(fist), M_(okhand), M_(wavehand), M_(footprints), M_(boxingglove), M_(viking), M_(chef), M_(detective), M_(mermaid),
#undef CAT
#define CAT CT_FACES
    M_(smiley), M_(sadface), M_(angryface), M_(winkface), M_(coolface), M_(laughface), M_(loveface), M_(deadface), M_(lineface), M_(theater), M_(eye), M_(lips), M_(teeth), M_(mustache), M_(sunglasses), M_(brain), M_(nerdface), M_(sleepface), M_(moneyface),
#undef CAT
#define CAT CT_SPOOKY
    M_(skull), M_(bat), M_(spider), M_(ghost), M_(pumpkin), M_(witch), M_(vampire), M_(zombie), M_(mummy), M_(coffin), M_(tombstone), M_(cauldron), M_(bone), M_(candle), M_(dagger), M_(brokenheart), M_(pentagram), M_(ornatecross), M_(razor), M_(hauntedhouse), M_(scythe), M_(gravehand), M_(voodoodoll),
#undef CAT
#define CAT CT_FOOD
    M_(pizza), M_(burger), M_(hotdog), M_(fries), M_(taco), M_(sushi), M_(ramen), M_(friedegg), M_(toaster), M_(cheese), M_(donut), M_(cookie), M_(cupcake), M_(cake), M_(icecream), M_(lollipop), M_(candy), M_(gumball), M_(popcorn), M_(cherry), M_(apple), M_(banana), M_(strawberry), M_(watermelon), M_(pineapple), M_(lemon), M_(grapes), M_(coconut), M_(carrot), M_(chilipepper), M_(avocado), M_(broccoli), M_(coffee), M_(teapotpour), M_(milk), M_(sodacan), M_(beer), M_(wineglass), M_(martini), M_(pretzel), M_(waffle), M_(baguette), M_(corn), M_(eggplant), M_(pancakes), M_(boba), M_(popsicle), M_(peach), M_(soupcan),
#undef CAT
#define CAT CT_NATURE
    M_(rose), M_(flower), M_(sunflower), M_(tulip), M_(lotus), M_(clover), M_(leaf), M_(mapleleaf), M_(tree), M_(pinetree), M_(palm), M_(bonsai), M_(cactus), M_(mushroom), M_(venusflytrap), M_(island), M_(mountain), M_(volcano), M_(bigwave), M_(seashell), M_(raindrop), M_(umbrellarain), M_(cloud), M_(rainbow), M_(tornado), M_(snowflake), M_(snowman), M_(flame), M_(torch), M_(campfire), M_(crystals), M_(gem), M_(bubbles), M_(acorn), M_(dandelion), M_(iceberg), M_(bamboo), M_(snowglobe),
#undef CAT
#define CAT CT_SPACE
    M_(star), M_(shootingstar), M_(sun), M_(moon), M_(eclipse), M_(saturn), M_(comet), M_(globe), M_(rocket), M_(spaceshuttle), M_(satellite), M_(satdish), M_(ufo), M_(alien), M_(telescope), M_(orbit), M_(orbitring), M_(blackhole), M_(moonlander), M_(asteroid), M_(constellation),
#undef CAT
#define CAT CT_TECH
    M_(computer), M_(laptop), M_(keyboard), M_(pcmouse), M_(cursor), M_(printer), M_(modem), M_(floppy), M_(cd), M_(folder), M_(trashcan), M_(windowicon), M_(microchip), M_(calculator), M_(joystick), M_(gamepad), M_(handheld), M_(television), M_(testcard), M_(vhs), M_(camera), M_(film), M_(phone), M_(cellphone), M_(phonebooth), M_(radar), M_(oscilloscope), M_(battery), M_(magnifier), M_(powerbutton), M_(playbuttons), M_(wifi), M_(spinnerload), M_(downloadicon), M_(gear), M_(dna), M_(microscope), M_(flask), M_(magnet), M_(lavalamp), M_(deskfan), M_(bulb), M_(pager), M_(pda), M_(webcam), M_(eggpet), M_(projector), M_(typewriter), M_(serverrack), M_(minidisc), M_(arcadecabinet), M_(vrheadset),
#undef CAT
#define CAT CT_MUSIC
    M_(notes), M_(microphone), M_(guitar), M_(violin), M_(keytar), M_(pianokeys), M_(drum), M_(trumpet), M_(saxophone), M_(maracas), M_(boombox), M_(cassette), M_(walkman), M_(radio), M_(headphones), M_(speaker), M_(turntable), M_(vinyl), M_(equalizer), M_(discoball), M_(accordion), M_(harp), M_(metronome), M_(jukebox), M_(xylophone),
#undef CAT
#define CAT CT_TRAVEL
    M_(car), M_(taxi), M_(monstertruck), M_(motorcycle), M_(bicycle), M_(skateboard), M_(rollerblade), M_(steamtrain), M_(airplane), M_(helicopter), M_(hotairballoon), M_(parachute), M_(sailboat), M_(submarine), M_(anchor), M_(compassrose), M_(lighthouse), M_(windmill), M_(house), M_(castle), M_(tent), M_(trafficlight), M_(cone), M_(barricade), M_(siren), M_(bus), M_(scooter), M_(tractor), M_(ambulance), M_(gondola), M_(suitcase), M_(signpost),
#undef CAT
#define CAT CT_PLAY
    M_(dice), M_(eightball), M_(playingcards), M_(slotmachine), M_(roulette), M_(basketball), M_(soccerball), M_(baseballbat), M_(football), M_(bowling), M_(golf), M_(trophy), M_(target), M_(rubikcube), M_(jackinbox), M_(teddy), M_(pinwheel), M_(kite), M_(yoyo), M_(marblebag), M_(ferriswheel), M_(carousel), M_(balloons), M_(partyhat), M_(gift), M_(fireworks), M_(xmastree), M_(jinglebell), M_(candycane), M_(chessknight), M_(jigsawpiece), M_(dominoes), M_(slinky), M_(pinball), M_(pinata), M_(spinningtop),
#undef CAT
#define CAT CT_MAGIC
    M_(crystalball), M_(potion), M_(spellbook), M_(magicwand), M_(genielamp), M_(dreamcatcher), M_(horseshoe), M_(eyepyramid), M_(ankh), M_(yinyang), M_(scroll), M_(wings), M_(crown), M_(longsword), M_(battleaxe), M_(shieldcrest), M_(treasurechest), M_(key), M_(hourglass), M_(chain), M_(tarotcard), M_(broomstick), M_(goblet),
#undef CAT
#define CAT CT_THINGS
    M_(envelope), M_(mailbox), M_(guestbook), M_(newspaper), M_(pencil), M_(paintpalette), M_(scissors), M_(safetypin), M_(hammer), M_(wrenches), M_(saw), M_(spraycan), M_(lantern), M_(clock), M_(lock), M_(handcuffs), M_(scalesjustice), M_(bomb), M_(boombomb), M_(lighter), M_(pill), M_(toilet), M_(bathtub), M_(lipstick), M_(highheel), M_(perfume), M_(diamondring), M_(sneaker), M_(boot), M_(tshirt), M_(money), M_(moneybag), M_(piggybank), M_(creditcard), M_(pricetag), M_(piechart), M_(ribbon), M_(ribbonbow), M_(vendingmachine), M_(toothbrush), M_(umbrella), M_(stapler), M_(fireextinguisher), M_(lightswitch), M_(alarmclock), M_(backpack), M_(binoculars), M_(sockpair),
#undef CAT
#define CAT CT_SIGNS
    M_(arrow), M_(chevrons), M_(at), M_(heart), M_(bolt), M_(boom), M_(newburst), M_(hotlabel), M_(freelabel), M_(speechbubble), M_(thoughtbubble), M_(questionmark), M_(exclaim), M_(checkmark), M_(xmark), M_(moneysign), M_(warning), M_(stopsign), M_(radioactive), M_(biohazard), M_(hazarddiamond), M_(recycle), M_(peace), M_(anarchy), M_(infinity), M_(genderless), M_(cards4), M_(crosshair), M_(sheriffstar), M_(rosette), M_(checkerflag), M_(jollyroger), M_(barcode), M_(wetfloor), M_(onair), M_(noentry), M_(exitsign), M_(opensign), M_(playwarning),
#undef CAT
#define CAT CT_ABSTRACT
    M_(sigil), M_(thornstar), M_(tribal), M_(chromedrops), M_(asterisk), M_(blobflower), M_(flowerpower), M_(squiggles), M_(bauhaus), M_(spiral), M_(hypnowheel), M_(mandala), M_(penrose), M_(isocubes), M_(wirecube), M_(wiresphere), M_(checkerball), M_(halftoneball), M_(metaballs), M_(splat), M_(lissajous), M_(gridwarp), M_(dotwave), M_(nestedsquares), M_(arrowcircle), M_(starseal), M_(glyphs), M_(tesseract), M_(sierpinski), M_(pulserings), M_(polytunnel), M_(moireburst), M_(cubestack),
#undef CAT
#define CAT CT_PIXEL
    M_(pixelheart), M_(invader), M_(pixelsword), M_(pixelcat), M_(pixelduck), M_(pixeldino), M_(pixelslime), M_(pixelghost), M_(pixelskull), M_(pixeldude), M_(pixelship), M_(pixelcoin), M_(pixelchest), M_(pixelpotion), M_(pixelbomb), M_(pixelmushroom), M_(pixelflower), M_(pixeltree), M_(pixelburger), M_(pixelkey), M_(pixelbat), M_(pixelfish), M_(pixelcactus), M_(pixelrobot), M_(pixelpizza), M_(pixelplanet), M_(pixelgoose),
#undef CAT
    // from here on by age, not by subject: codes hold the position in this table
#define CAT CT_MUSIC
    M_(djbooth), M_(rainbowtape), M_(reeldeck),
#undef CAT
#define CAT CT_TECH
    M_(vcr), M_(wavetv),
#undef CAT
#define CAT CT_ANIMALS
    M_(gatecat), M_(dragonhead),
#undef CAT
#define CAT CT_SPACE
    M_(moonface), M_(suncrest), M_(warpglobe),
#undef CAT
#define CAT CT_TRAVEL
    M_(towerhill),
#undef CAT
#define CAT CT_NATURE
    M_(mushroomtrio), M_(spikyflower),
#undef CAT
#define CAT CT_THINGS
    M_(tablestill),
#undef CAT
#define CAT CT_MAGIC
    M_(curlywizard), M_(goblin), M_(scimitar), M_(flamebanner),
#undef CAT
#define CAT CT_SPOOKY
    M_(skullpile), M_(hornskull),
#undef CAT
#define CAT CT_ABSTRACT
    M_(stripedisc), M_(hourstripes), M_(quartertile), M_(eyestack), M_(fanrays), M_(twistframe), M_(foldribbon), M_(checkerhall), M_(impossiblegate), M_(longsparkle), M_(petalsign), M_(orbitmark), M_(bladeburst), M_(medallion), M_(domestack),
#undef CAT
#define CAT CT_SIGNS
    M_(triarrows), M_(arrowstrip), M_(spraytag),
#undef CAT
#define CAT CT_PIXEL
    M_(pixelstarburst), M_(pixelcassette), M_(pixeltv), M_(pixelmoon), M_(pixeleye), M_(pixelwizard),
#undef CAT
#define CAT CT_FACES
    M_(headframes), M_(headwoven), M_(headsunrise), M_(layeredmask), M_(eyeribbon), M_(starryeye), M_(totemface),
#undef CAT
#define CAT CT_NATURE
    M_(daisy), M_(bellflower), M_(cloudbank),
#undef CAT
#define CAT CT_ABSTRACT
    M_(hyperdisc), M_(prismrays), M_(glassmarble), M_(energytendrils), M_(labyrinthblob), M_(pixelcloud), M_(gridroom), M_(weaveorb), M_(spikyorb),
#undef CAT
#define CAT CT_ANIMALS
    M_(dove), M_(tigerface), M_(echocat), M_(cosmiccat), M_(thirdeyecat), M_(cattotem), M_(atlasmoth),
#undef CAT
#define CAT CT_THINGS
    M_(nesteddoors), M_(cloudladder),
#undef CAT
#define CAT CT_TRAVEL
    M_(stairsarch), M_(compassstar), M_(gardenfountain),
#undef CAT
#define CAT CT_MAGIC
    M_(stormsword),
#undef CAT
#define CAT CT_SPOOKY
    M_(skullcastle),
#undef CAT
#define CAT CT_SPACE
    M_(crackleorb),
#undef CAT
#define CAT CT_FOOD
    M_(milkcarton), M_(halfberry),
#undef CAT
#define CAT CT_TECH
    M_(wirehead), M_(windowstack), M_(crtglobe), M_(crtspectrum), M_(crtwall),
#undef CAT
#define CAT CT_MUSIC
    M_(speakerstack), M_(synthstation),
#undef CAT
#define CAT CT_PIXEL
    M_(pixelgasmask), M_(pixelserpent), M_(pixelchess), M_(pixelcamper), M_(pixelringeye), M_(pixelcarp), M_(pixelcircuiteye), M_(pixelmilk),
#undef CAT
#define CAT CT_ABSTRACT
    M_(scallopring), M_(starhole), M_(petalburst), M_(wonkyburst), M_(liquidstar), M_(softstar), M_(fourpetal), M_(asterisk8), M_(beadcolumn), M_(wavypillar), M_(squiggleworm), M_(shapesheet), M_(bowltotem), M_(pinquarter), M_(archlines), M_(spiroheart), M_(twistdisc), M_(mosaicgrid), M_(spinquarters),
#undef CAT
#define CAT CT_NATURE
    M_(lollyflower), M_(geotulip), M_(leafstem), M_(geopalm), M_(smileflower),
#undef CAT
#define CAT CT_ANIMALS
    M_(geobutterfly), M_(foldbird), M_(sidecroc), M_(slowsnail), M_(furball),
#undef CAT
#define CAT CT_PEOPLE
    M_(topknotgirl), M_(hosestar), M_(hosecup), M_(hosebulb), M_(hosedisc), M_(markerheads), M_(hoselimbs),
#undef CAT
#define CAT CT_FACES
    M_(hoseface), M_(markerhead), M_(smileysun), M_(smileychain), M_(smileystar), M_(smileyrays), M_(yinyangsun), M_(yinyangmoods), M_(flamesmile), M_(meltsmile), M_(halosmile), M_(capsmile), M_(moodswitch), M_(anymouth), M_(toothgrin), M_(fangmouth), M_(tonguemouth), M_(talkingmouths),
#undef CAT
#define CAT CT_FOOD
    M_(geocherries), M_(smilejar), M_(peapod), M_(bananaslices), M_(smilecherry), M_(grumpyegg), M_(carrotfellow), M_(donutfellow),
#undef CAT
#define CAT CT_SPOOKY
    M_(skullsmile), M_(monstermaw), M_(tentaclebeard),
#undef CAT
#define CAT CT_SPACE
    M_(astrosmile), M_(partyplanet),
#undef CAT
#define CAT CT_PLAY
    M_(paddlesmile),
#undef CAT
#define CAT CT_THINGS
    M_(watchhouse), M_(stumpfellow), M_(teapotfellow), M_(pencilfellow), M_(acornfellow), M_(mailfellow), M_(grumpycloud),
#undef CAT
#define CAT CT_PIXEL
    M_(pixelphone), M_(pixelbrain), M_(pixelglass), M_(pixelwifi), M_(pixelsnack), M_(pixelhug), M_(pixelbubble), M_(pixelcycle),
#undef CAT
    // the fourth ten
#define CAT CT_SIGNS
    M_(glyphsheet), M_(glyphrain), M_(penpin), M_(penoxo), M_(penbarbed), M_(starnest), M_(starspiral), M_(starhatch), M_(starcheck), M_(starstripe), M_(starwave), M_(starblack), M_(stardots), M_(starflock), M_(throwyo), M_(throwwow), M_(throwsay), M_(markertag), M_(wildarrow), M_(ovallabel),
#undef CAT
#define CAT CT_THINGS
    M_(pengem), M_(pencrown), M_(penplane), M_(penmug), M_(penladder), M_(penumbrella), M_(throwcrown), M_(paintdrip), M_(brickpiece), M_(atommobile), M_(atomclock), M_(atomlamp), M_(atomtv),
#undef CAT
#define CAT CT_SPOOKY
    M_(penghost), M_(penbones), M_(penskull), M_(penweb),
#undef CAT
#define CAT CT_NATURE
    M_(penplant), M_(tileriver), M_(tilecloud), M_(crashmountain),
#undef CAT
#define CAT CT_ANIMALS
    M_(penwhale),
#undef CAT
#define CAT CT_SPACE
    M_(penufo), M_(atomstar), M_(atomstars3), M_(atomorbit),
#undef CAT
#define CAT CT_FACES
    M_(peneye), M_(sprayeye), M_(meshface), M_(measurehead),
#undef CAT
#define CAT CT_PEOPLE
    M_(beaniekid), M_(meshfigure), M_(contourfigure), M_(sitfigure), M_(walkfigure), M_(ringbody), M_(meshhand),
#undef CAT
#define CAT CT_TRAVEL
    M_(graffititruck), M_(moirestacks),
#undef CAT
#define CAT CT_PLAY
    M_(toya), M_(toyb), M_(toys), M_(toyq), M_(toyx), M_(toyfive), M_(toyeight), M_(toytower), M_(toydumbbell), M_(toycones), M_(toyarch), M_(toydrop),
#undef CAT
#define CAT CT_ABSTRACT
    M_(blobrow), M_(blobtotem), M_(blobsun), M_(blobpair), M_(blobhalo), M_(blobbud), M_(moiredisc), M_(moirefan), M_(boomerangpair), M_(atomstack), M_(mathsaddle), M_(mathbell), M_(mathtube), M_(wireroom), M_(polarflower),
#undef CAT
#define CAT CT_TECH
    M_(crashbox),
#undef CAT
#define CAT CT_PIXEL
    M_(pixelspray), M_(pixelcrash), M_(pixelplane), M_(pixelpin), M_(pixelbeanie), M_(pixelstacks), M_(pixelatom),
#undef CAT
    // the fifth ten
#define CAT CT_ABSTRACT
    M_(y2ksparkle), M_(y2ktwins), M_(y2korbit), M_(y2kcrescent), M_(y2kshuriken), M_(y2klinks), M_(y2kbolt), M_(y2kheartstar), M_(y2krays), M_(y2kflower), M_(y2kcross), M_(chromethorn), M_(chromespine), M_(chromeclaw), M_(chromeweb), M_(chromepuddle), M_(primcylinder), M_(primx), M_(primring), M_(primcubes), M_(primdrop), M_(primprism), M_(primcone), M_(primspring), M_(primarch), M_(primstar),
#undef CAT
#define CAT CT_SPACE
    M_(y2kcomet), M_(y2kgalaxy), M_(y2kglobe), M_(measuremoon), M_(startrail), M_(swooshsphere), M_(orbitlogo),
#undef CAT
#define CAT CT_MAGIC
    M_(sigilwing), M_(sigilspine), M_(sigilheart), M_(sigilcross), M_(sigilstar), M_(sigilcrown), M_(sigileye), M_(sigilmoth), M_(sigilblade), M_(sigilhalo),
#undef CAT
#define CAT CT_PLAY
    M_(pointys), M_(checkershoe), M_(flameeyeball), M_(doodlecube), M_(fortuneteller), M_(passednote), M_(initialsheart), M_(doodlemaze), M_(rocketpencil), M_(googlyglasses), M_(joybuzzer), M_(whoopee), M_(snakecan), M_(rubberchicken), M_(instantpets), M_(disguise),
#undef CAT
#define CAT CT_MUSIC
    M_(doodleguitar), M_(smokebreath), M_(wallofsound),
#undef CAT
#define CAT CT_SIGNS
    M_(tagzerk), M_(tagmoth), M_(tagmop), M_(taghalo), M_(hellosticker), M_(tagcrown), M_(tagarrows), M_(signslip), M_(signzap), M_(signufo), M_(signduck), M_(signdanger), M_(signcaution), M_(signnotice), M_(nofunsign), M_(blockletters), M_(flippedr), M_(hugeamp), M_(letterstack), M_(flamelogo), M_(butterflylogo), M_(splatlogo), M_(heartbeatlogo),
#undef CAT
#define CAT CT_THINGS
    M_(markerpen), M_(rolldowngate), M_(hypnocoin), M_(frogsteps), M_(mailorderbox), M_(tapemeasure), M_(stopwatch), M_(bathscale), M_(blastdoor),
#undef CAT
#define CAT CT_PEOPLE
    M_(adman), M_(beforeafter),
#undef CAT
#define CAT CT_ANIMALS
    M_(measurefish), M_(measuregiraffe), M_(orcalogo),
#undef CAT
#define CAT CT_TECH
    M_(moleculelogo), M_(atomlogo),
#undef CAT
#define CAT CT_PIXEL
    M_(pixelpointys), M_(pixelsparkle), M_(pixelwarning), M_(pixelsigil), M_(pixelbuzzer), M_(pixelstopwatch), M_(pixelflamejob),
#undef CAT
    // the sculpted ones
#define CAT CT_PEOPLE
    M_(marblehead), M_(slicedhead), M_(threefaces), M_(curlybust), M_(pharaoh), M_(medusa), M_(boneskull), M_(reachinghand), M_(eyepalm), M_(hornshand), M_(cuffhand), M_(mudrahand), M_(woodwalker), M_(thinker), M_(hoodedone), M_(stoneangel), M_(spacesuit), M_(gasmask), M_(copperdiver), M_(knighthelm), M_(kabuto), M_(onimask), M_(liddedeye), M_(realheart),
#undef CAT
#define CAT CT_ANIMALS
    M_(templecat), M_(tigerroar), M_(leopardroar), M_(pantherroar), M_(wolfhead), M_(horsehead), M_(bullskull), M_(ramskull), M_(stagskull), M_(cobra), M_(serpent), M_(eaglehead), M_(ravenperch), M_(hornedowl), M_(koi), M_(reefshark), M_(kraken), M_(seajelly), M_(scarab), M_(tarantula), M_(desertscorpion), M_(eyemoth), M_(wyrmhead), M_(wingedswan), M_(hare), M_(crocjaws), M_(gorilla),
#undef CAT
};
#undef M_
static const int NMOTIF = (int)(sizeof MOTIFS / sizeof *MOTIFS);
static int motifId(const std::string& n) { for (int i = 0; i < NMOTIF; i++) if (n == MOTIFS[i].name) return i; return -1; }
// the lists of the newer tabs are written in plain words; this says which picture is meant
static int motifNear(const std::string& n) {
    int m = motifId(n); if (m >= 0) return m; static const char* const A[][2] = { { "sword", "longsword" }, { "shield", "shieldcrest" }, { "gun", "crosshair" }, { "racecar", "car" }, { "flag", "checkerflag" }, { "wheel", "roulette" }, { "book", "spellbook" }, { "pyramid", "eyepyramid" }, { "dinosaur", "trex" }, { "atom", "orbit" }, { "keyboard_", "keyboard" }, { "hand", "wavehand" }, { "fishhook", "anchor" }, { "boat", "sailboat" }, { "ship", "sailboat" }, { "tank", "tractor" }, { "plane", "airplane" }, { "jetplane", "spaceshuttle" }, { "compass", "compassrose" }, { "lighthouse_", "lighthouse" }, { "treasure", "treasurechest" }, { "rabbit", "bunny" }, { "bug", "beetle" }, { "mouse", "labmouse" }, { "tear", "raindrop" }, { "feather", "wings" }, { "lightbulb", "bulb" }, { "lightningbolt", "bolt" }, { "lightning", "bolt" }, { "balloon", "hotairballoon" }, { "missile", "rocket" }, { "cube_", "rubikcube" }, { "cube", "isocubes" }, { "vinyl_", "vinyl" }, { "doctor_", "microscope" }, { "bird", "toucan" }, { "train", "steamtrain" }, { "piano", "pianokeys" }, { "telephone", "phone" }, { "mobilephone", "cellphone" }, { "hamster", "hamsterwheel" }, { "whistle", "stopsign" }, { "diamond", "gem" }, { "kiss", "lips" }, { "spoon", "soupcan" }, { "chair", "house" }, { "gradcap", "scroll" }, { "bell", "jinglebell" }, { "cctv", "webcam" }, { "wrench", "wrenches" }, { "truck", "monstertruck" }, { "house_", "house" }, { "tv", "television" }, { "sock", "sockpair" }, { "planet", "saturn" }, { "speech", "speechbubble" }, { "fire", "flame" }, { "ladder", "saw" }, { "explosion", "boom" }, { "coin", "pixelcoin" }, { "crystal", "crystals" }, { "wave", "bigwave" }, { "mask", "theater" }, { "disc", "cd" }, { "record", "vinyl" }, { "mic", "microphone" }, { "sunglass", "sunglasses" }, { "drop", "raindrop" }, { "note", "notes" }, { "burst", "newburst" }, { "ring", "diamondring" }, { "shoe", "sneaker" }, { "pan", "friedegg" }, { "pot", "teapotpour" }, { "vacuum", "deskfan" }, { "knife", "dagger" }, { "map", "globe" }, { "gorilla", "monkey" }, { "prism", "crystals" }, { "church", "castle" }, { "plant", "bonsai" }, { "teapot", "teapotpour" }, { "sportscar", "car" } };
    for (auto& q : A) if (n == q[0]) return motifId(q[1]); return -1;
}
#ifdef _MSC_VER
#pragma optimize("", on)   // back to fast code
#endif
