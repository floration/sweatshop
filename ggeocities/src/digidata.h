// digidata.h - what the digicam can take pictures of, and the choices for its knobs. Included by gen.h.
#pragma once

enum { DG_TRAVEL, DG_PARTY, DG_CHILD, DG_PEOPLE, DG_THINGS, DG_EVERY, DG_COUNT };
static const char* const DG_NAMES[] = { "Travel", "Parties", "Childhood", "People", "Animals and things", "Everyday" };
enum { Q_P = 1, Q_L = 2, Q_T = 4, Q_S = 8, Q_X = 16 };   // people, landmark, time of day, weather, your words show up somewhere
struct DgDef { int group, use; std::vector<const char*> opts; };
static const DgDef& dgDef(int kind) {   // in the order of the kinds in styles.h
    static const int O = Q_T | Q_S; static const DgDef D[] = {
        { DG_TRAVEL, Q_P | Q_L | O, { "in front of it", "holding it up", "just the view", "tour group" } },
        { DG_TRAVEL, Q_P | O, { "at the water", "on the towels", "sandcastle", "under the palms", "over the net" } },
        { DG_TRAVEL, Q_P | O, { "hiking", "at the lake", "skiing", "camping", "picnic" } },
        { DG_TRAVEL, Q_P | O | Q_X, { "shopping street", "skyline", "on the square", "from the window", "on the bench" } },
        { DG_TRAVEL, Q_P | O, { "sailboats", "lighthouse", "on deck", "fishing" } },
        { DG_TRAVEL, Q_T, { "the wing", "above the clouds", "coming in to land" } },
        { DG_TRAVEL, Q_P | O | Q_X, { "by the car", "world's largest thing", "back seat", "open road" } },
        { DG_TRAVEL, Q_P | Q_T, { "jumping on the bed", "the view", "packing" } },
        { DG_TRAVEL, Q_P, { "dinosaur", "marble statue", "paintings", "old pots" } },
        { DG_TRAVEL, Q_P | O | Q_X, { "on the platform", "out of the window", "in the seats" } },
        { DG_TRAVEL, Q_P, { "big tank", "jellyfish", "in front of the shark" } },
        { DG_PARTY, Q_P | Q_X, { "the whole room", "on the couch", "in the kitchen", "too close", "pizza on the floor" } },
        { DG_PARTY, Q_P | Q_X, { "blowing out candles", "presents", "at the table", "garden party", "bunch of balloons" } },
        { DG_PARTY, Q_P, { "fireworks", "the toast", "sparklers" } },
        { DG_PARTY, Q_P, { "dance floor", "the dj", "posing" } },
        { DG_PARTY, Q_P | Q_X, { "the band", "singer", "from the crowd", "karaoke" } },
        { DG_PARTY, Q_P, { "the couple", "with everybody", "first dance", "cutting the cake", "confetti" } },
        { DG_PARTY, Q_P | O, { "at the grill", "picnic table", "long table" } },
        { DG_PARTY, Q_P, { "costumes", "trick or treat", "pumpkins" } },
        { DG_PARTY, Q_P, { "under the tree", "in front of the tree", "dinner", "by the fire" } },
        { DG_PARTY, Q_P | Q_X, { "a good throw", "with the ball", "everybody" } },
        { DG_PARTY, Q_P | Q_X, { "between the desks", "at the copier", "the meeting", "cake at the desk" } },
        { DG_CHILD, Q_P | O, { "swings", "slide", "sandpit", "seesaw" } },
        { DG_CHILD, Q_P | O, { "tent", "sprinkler", "with the ball", "with the dog" } },
        { DG_CHILD, Q_P | O, { "snowman", "sledding", "snowball fight", "snow fort" } },
        { DG_CHILD, Q_P | Q_X, { "portrait", "class photo", "science fair" } },
        { DG_CHILD, Q_P | O, { "riding", "standing proud" } },
        { DG_CHILD, Q_P, { "on the carpet", "train set", "with the teddies" } },
        { DG_CHILD, Q_P | O, { "big wheel", "carousel", "stalls", "the arcade" } },
        { DG_CHILD, Q_P, { "two players", "bedroom", "on the family tv" } },
        { DG_CHILD, Q_P | O, { "jumping in", "on the edge", "just the pool" } },
        { DG_CHILD, Q_P | Q_X, { "on stage", "taking a bow", "choir" } },
        { DG_CHILD, Q_P, { "blanket fort", "movie night", "pillow fight" } },
        { DG_PEOPLE, Q_P | O, { "outside", "at home", "against a wall" } },
        { DG_PEOPLE, Q_P | O, { "in the park", "at home", "on the steps", "jumping", "on the wall" } },
        { DG_PEOPLE, Q_P, { "indoors", "outside", "at night" } },
        { DG_PEOPLE, Q_P, { "bathroom", "bedroom" } },
        { DG_PEOPLE, Q_P, { "on the sofa", "generations", "with the pet" } },
        { DG_PEOPLE, Q_P | O, { "with the family", "hats in the air", "alone" } },
        { DG_PEOPLE, Q_P, { "silly faces", "with hats", "squeezed in" } },
        { DG_PEOPLE, Q_P | O, { "team photo", "with the cup", "playing", "on the bench" } },
        { DG_THINGS, Q_P, { "outside", "on the carpet", "eyes glowing" } },
        { DG_THINGS, 0, { "on the sofa", "on the floor", "windowsill" } },
        { DG_THINGS, Q_P | O, { "elephants", "giraffe", "ducks" } },
        { DG_THINGS, Q_X, { "beige tower", "whole room", "at night", "lan party" } },
        { DG_THINGS, 0, { "pizza", "burger", "breakfast", "sundae", "cake", "barbecue plate", "box of donuts", "sushi" } },
        { DG_THINGS, Q_X, { "on the table", "on the carpet" } },
        { DG_THINGS, Q_P | O | Q_X, { "in the driveway", "on the street", "washing it" } },
        { DG_THINGS, O, { "flower bed", "vase", "whole garden", "pots on the sill", "sunflowers" } },
        { DG_THINGS, 0, { "hamster", "fish tank", "rabbit", "turtle" } },
        { DG_THINGS, Q_P | Q_X, { "trophies", "toy cars", "teddies", "sneakers", "bottles", "records", "mugs" } },
        { DG_EVERY, Q_P, { "tv corner", "bookshelf", "bedroom", "kitchen" } },
        { DG_EVERY, Q_P | Q_S, { "sea", "rooftops", "field", "mountains", "from the pier" } },
        { DG_EVERY, Q_P | Q_S | Q_X, { "street lamps", "shop windows", "parked cars", "bus stop", "fairground" } },
        { DG_EVERY, Q_P | Q_X, { "the aisle", "with the cart", "checkout", "fruit stall" } },
        { DG_EVERY, Q_P | Q_X, { "in the booth", "at the counter", "outside at night", "milkshakes" } },
        { DG_EVERY, Q_P, { "boxes everywhere", "empty room", "loading the van" } },
        { DG_EVERY, 0, { "my feet", "the ceiling", "the floor", "in the pocket" } } };
    static_assert(sizeof D / sizeof *D == KD_SMILE - KD_CAM, "a subject has no definition"); return D[clampv(kind - KD_CAM, 0, KD_SMILE - KD_CAM - 1)];
}
static const char* const PEOPLE_NAMES[] = { "to fit", "nobody", "one", "two", "a few", "a group", "a crowd" };
enum { WH_FIT, WH_KIDS, WH_TEENS, WH_ADULTS, WH_OLD, WH_FAMILY, WH_FRIENDS, WH_WOMEN, WH_MEN, WH_MIXED };
static const char* const WHO_NAMES[] = { "to fit", "kids", "teenagers", "grown-ups", "grandparents", "family", "friends", "women", "men", "all ages" };
enum { PO_FIT, PO_AROUND, PO_PEACE, PO_THUMBS, PO_WAVE, PO_UP, PO_HIPS, PO_STIFF, PO_JUMP, PO_SILLY, PO_HORNS, PO_CROUCH, PO_POINT, PO_CLAP, PO_CHEER, PO_WALK, PO_DANCE, PO_FISTUP, PO_PEACE2, PO_TURNED, PO_THUMBS2, PO_COUNT };
static const char* const POSE_NAMES[] = { "to fit", "arms around", "peace signs", "thumbs up", "waving", "hands up", "hands on hips", "standing stiffly", "jumping", "everyone silly", "rock hands", "crouching", "pointing", "clapping", "cheering", "walking past", "dancing", "one fist up", "double peace", "over the shoulder", "both thumbs" };
static_assert(sizeof POSE_NAMES / sizeof *POSE_NAMES == PO_COUNT, "a pose has no name");
enum { DT_FIT, DT_MORNING, DT_NOON, DT_GOLD, DT_SUNSET, DT_DUSK, DT_NIGHT, DT_COUNT };
static const char* const TIME_NAMES[] = { "to fit", "morning", "midday", "golden hour", "sunset", "dusk", "night" };
enum { SK_FIT, SK_CLEAR, SK_SOME, SK_GRAY, SK_FOG, SK_RAIN, SK_SNOW, SK_COUNT };
static const char* const SKY_NAMES[] = { "to fit", "clear", "some clouds", "overcast", "fog", "rain", "snow" };
static const char* const FLASH_NAMES[] = { "automatic", "always", "never" };
static const char* const ZOOM_NAMES[] = { "to fit", "too far away", "normal", "close" };
static const int YEAR0 = 1997, YEARS = 11;
static const int CAM_ORDER[] = { R_KIND, R_LAYOUT, R_LAND, R_PEOPLE, R_WHO, R_POSE, R_WEAR, R_TIME, R_SKYW, R_FLASH, R_ZOOM, R_SIZE, R_YEAR, R_CAM, R_GOOF, R_STAMP, R_SEED };   // rolled and listed in this order
