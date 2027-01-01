// places.h - the tables of step 5: where one can go and with what, which animals can be tracked, what breaks in the museum.
#pragma once
#include "items.h"
#include "pack.h"

enum Ride { RIDE_BIKE, RIDE_TRUCK, RIDE_MOTOR, RIDE_DIVE, RIDE_PLANE, RIDES, RIDE_PUNT = RIDES /* the swamp boat: free, always there, goes only to the swamp and back */, RIDE_UFO /* the beam of the saucer, see alien.inc */, RIDE_GUIDE /* with Atlas, see guide.inc */ };     // the order of the wares from W_BIKE on
static const int RIDE_ICON[RIDES] = { IC_BIKE, IC_TRUCK, IC_MOTOR, IC_HELMET, IC_PLANE };
static const char* RIDE_NAME[RIDES] = { "bicycle", "truck", "motorboat", "diving gear", "seaplane" };
enum { BY_TRUCK = 1 << RIDE_TRUCK, BY_MOTOR = 1 << RIDE_MOTOR, BY_PLANE = 1 << RIDE_PLANE };
struct PlaceDef { const char *name, *line, *needs; int by; u32 color; };
static const PlaceDef PLACE[PLACES] = {
    { "Town", "Home, with the museum in the middle of it", "", BY_TRUCK | BY_MOTOR | BY_PLANE, 0x6bb548 },
    { "The island", "Palms, dark rock and hard ground", "Needs a boat or the seaplane", BY_MOTOR | BY_PLANE, 0x2fa8a0 },
    { "Desert", "Dunes without an end. Easy to get lost in", "Needs the truck", BY_TRUCK, 0xe0a03c },
    { "Jungle", "A temple nobody has the key to", "Needs the motorboat or the seaplane", BY_MOTOR | BY_PLANE, 0x3f8f3a },
    { "Snowy island", "Always winter. Do not wake the big one", "Needs the seaplane", BY_PLANE, 0x7fb6d6 },
    { "Volcano", "Warm feet, black sand, yellow stones", "Needs the motorboat or the seaplane", BY_MOTOR | BY_PLANE, 0xc9483a },
    { "City", "The flea market changes every day", "Needs the truck", BY_TRUCK, 0x8f74c8 },
    { "Reef", "Under water, around a wreck", "Needs the motorboat and the diving gear", BY_MOTOR, 0x1f7fa6 },
    { "Swamp", "It never stops raining. Wear boots", "The green boat on the south beach goes there", BY_MOTOR | BY_PLANE, 0x7c8440 },
    { "Cave", "Cool, dark, and larger than the town above it", "On foot, from the quarry or the volcano", 0, 0x4b5499 },
};

// Animals. scale: the models are about 1.2 long. hears: how far away it hears somebody running
struct BeastDef { int item, place; const char* model; float hip, front, rear, chest, scale, hears; };
static const BeastDef BEAST[] = {
    { FOX, P_TOWN, "fox", 0.44f, 0.0713f, 0.0651f, 0.115f, 0.95f, 9 }, { FENNEC, P_DESERT, "fennec", 0.36f, 0.0682f, 0.0651f, 0.110f, 0.72f, 10 }, { JAGUAR, P_JUNGLE, "jaguar", 0.42f, 0.0930f, 0.0868f, 0.150f, 1.40f, 9 },
    { POLARBEAR, P_SNOW, "polarbear", 0.42f, 0.1116f, 0.1240f, 0.180f, 1.90f, 8 }, { GOAT, P_VOLCANO, "goat", 0.50f, 0.0868f, 0.0806f, 0.140f, 1.25f, 9 },
};
static const int BEASTS = sizeof BEAST / sizeof BEAST[0]; static const float LEG_F = 0.30f, LEG_R = -0.36f;      // where the legs are fixed, along the body

// What breaks in the museum. Every one of them costs a tenth of a star until it is fixed; fixing costs nothing but a moment
static const float BROKEN_COSTS = 0.1f; static const int BROKEN_MAX = 2;
struct BreakDef { const char *model, *news, *fix, *done; }; static const int BREAKS = 3;
static const BreakDef BREAK[BREAKS] = { { "puddle", "The roof of the museum leaks", "Mop up the puddle", "Dry again" }, { "shards", "A window broke in the museum", "Sweep up the glass", "All swept up" }, { "looseboard", "A floorboard came loose in the museum", "Nail the board down", "That will hold" } };
