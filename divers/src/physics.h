// physics.h - freefall. Forces only: gravity, and air pushing on a body that is long and flat. How hard it pushes depends on
// which side of him it meets, so tipping the nose down is what makes him glide, and nothing ever sets his velocity directly.
//   air    = velocity - wind
//   drag   = -1/2 * density * drag_coefficient * |air| * (area along the body, its belly and its sides, each times the air along it)
//   track  =  1/2 * density * |air|^2 * track_force * how squarely the air meets the belly, at right angles to the air, toward his head
//   velocity += (drag + track) / mass * dt - gravity * dt
// Every number that shapes it is in Phys and can be changed without building: see physics.cfg in README.txt.
#pragma once
#include "base.h"

struct Phys {
    float gravity = 9.81f, air_density = 1.10f, mass = 85.0f, drag_coefficient = 1.0f;
    // effective areas in m2: belly = air from below, along = air from the head or feet, side = air from the left or right
    float neutral_belly = 0.50f, neutral_along = 1.00f, neutral_side = 1.00f;      // the box: arms and legs out catch air every way
    float brake_belly = 1.00f, brake_along = 1.60f, brake_side = 1.60f;            // spread as wide as he can
    float track_belly = 0.68f, track_along = 0.20f, track_side = 0.50f, track_force = 0.17f;
    float max_horizontal = 75.0f, max_vertical = 110.0f;                           // m/s, only there to catch nonsense: air resistance stops him well before
    float track_time = 0.60f;                                                      // seconds from the box to a full track at terminal speed
    float track_time_slow = 2.6f;                                                  // the same with hardly any air yet, right after the jump. In between it goes by his airspeed
    float response = 6.0f;                                                         // how fast his turning follows, 1/s at 55 m/s. Less air, less grip
    float spin_rate = 2.4f, track_turn = 0.95f, roll_rate = 3.6f, pitch_rate = 1.8f; // rad/s
    float track_pitch = -17.0f, steep_pitch = -45.0f, dive_pitch = -80.0f;         // where the nose points, degrees. steep: track and dive together
    float pitch_up = 8.0f, pitch_down = -86.0f;                                  // as far as the mouse gets him
    float lean = 0.42f, wobble = 0.9f;                                             // how much he banks into a turn (rad per rad/s), and the degrees he never quite holds still
    float inertia_pitch = 11.0f, inertia_yaw = 12.0f, inertia_roll = 2.4f;         // kg m2: head over heels, flat spin, along his length
    float tumble = 1.0f, tail = 0.16f;                                             // how hard the air twists him, and how far behind his middle it catches him from the side in a track (m)
    float roll_strength = 45.0f;                                                   // how hard he can throw himself over with Q and E, rad/s2
    float lost_control = 0.15f, roll_hold = 0.2f;                                 // what he can still do on his back, and how well he holds pitch and heading while he throws himself around
    // the aerials
    float tuck_area = 0.40f;                                                       // m2 from every side, rolled up small: he falls faster and hardly anything slows a spin
    float flip_throw = 135.0f, flip_tuck = 32.0f, flip_rate = 9.0f;                // Nm he gets out of throwing his arms while he is still long, Nm once he is small, and the rad/s he stops pushing at
    float tuck_roll = 24.0f, tuck_roll_rate = 8.0f;                                // the same along his length: rad/s2 and rad/s
    float back_belly = 0.62f, back_along = 0.80f, back_side = 0.90f, back_force = 0.72f, back_control = 0.62f, back_pitch = -14.0f;      // skydiving on his back: areas, how well he glides and steers next to a real track, where the nose is by itself
    float back_track = 0.80f;                                                      // tracking on his back, in the same position as on his belly: how much of the track's lift is left
    float twist_rate = 5.6f;                                                       // rad/s, the half twist between belly and back
    float lay_rate = 3.6f, stand_rate = 6.2f;                                      // rad/s off the edge: the laid out gainer, and the standing twist
    float dodge_area = 0.95f, dodge_time = 0.34f, dodge_rest = 0.95f, dodge_cost = 0.85f;      // m2 of air he throws to the side, for how long, and seconds until he can again. cost: how much of what carries him he spills for it
    float swoop_force = 1.6f, swoop_time = 1.5f;                                   // how much harder the air carries him when he pulls out of a dive, and how long that lasts at most
    float wind_scale = 0.4f, wind_x = 0, wind_y = 0, wind_z = 0;                   // the zone's wind up here, and wind of your own on top (m/s)
};
struct PhysName { const char* name; float Phys::* at; };
static const PhysName PHYS_NAMES[] = {
#define P_(n) { #n, &Phys::n }
    P_(gravity), P_(air_density), P_(mass), P_(drag_coefficient), P_(neutral_belly), P_(neutral_along), P_(neutral_side), P_(brake_belly), P_(brake_along), P_(brake_side),
    P_(track_belly), P_(track_along), P_(track_side), P_(track_force), P_(max_horizontal), P_(max_vertical), P_(track_time), P_(track_time_slow), P_(response), P_(spin_rate), P_(track_turn), P_(roll_rate), P_(pitch_rate),
    P_(track_pitch), P_(steep_pitch), P_(dive_pitch), P_(pitch_up), P_(pitch_down), P_(lean), P_(wobble), P_(inertia_pitch), P_(inertia_yaw), P_(inertia_roll), P_(tumble), P_(tail), P_(roll_strength), P_(lost_control), P_(roll_hold), P_(tuck_area), P_(flip_throw), P_(flip_tuck), P_(flip_rate), P_(tuck_roll), P_(tuck_roll_rate), P_(back_belly), P_(back_along), P_(back_side), P_(back_force), P_(back_control), P_(back_pitch), P_(back_track), P_(twist_rate), P_(lay_rate), P_(stand_rate), P_(dodge_area), P_(dodge_time), P_(dodge_rest), P_(dodge_cost), P_(swoop_force), P_(swoop_time), P_(wind_scale), P_(wind_x), P_(wind_y), P_(wind_z)
#undef P_
};
// The tracking suit: the same body and the same laws, in cloth that fills with air. Everything that is not in here is as it is in the slick.
//   more lift for the air he meets, so he glides about 1.45 instead of 1.1 and falls a quarter slower
//   more area every way: a slower box and a slower dive
//   he is wider and there is more air to move out of the way: he turns, rolls and nods slower and banks less, he slides through a turn instead of cutting it, and the suit takes longer to fill
struct SuitNum { float Phys::*at; float v; };
static const SuitNum SUIT[] = {
    { &Phys::neutral_belly, 0.62f }, { &Phys::neutral_along, 1.10f }, { &Phys::neutral_side, 1.10f }, { &Phys::brake_belly, 1.15f }, { &Phys::brake_along, 1.75f }, { &Phys::brake_side, 1.75f },
    { &Phys::track_belly, 0.78f }, { &Phys::track_along, 0.23f }, { &Phys::track_side, 0.36f }, { &Phys::lean, 0.22f }, { &Phys::track_force, 0.36f }, { &Phys::track_pitch, -13.0f },
    { &Phys::track_time, 0.75f }, { &Phys::track_time_slow, 3.0f }, { &Phys::response, 5.2f }, { &Phys::spin_rate, 2.05f }, { &Phys::track_turn, 0.66f }, { &Phys::roll_rate, 3.0f }, { &Phys::pitch_rate, 1.5f },
    { &Phys::wobble, 0.6f }, { &Phys::inertia_pitch, 12.5f }, { &Phys::inertia_yaw, 14.0f }, { &Phys::inertia_roll, 3.0f }, { &Phys::tail, 0.14f }, { &Phys::roll_strength, 36.0f },
    { &Phys::tuck_area, 0.48f }, { &Phys::tuck_roll, 19.0f }, { &Phys::twist_rate, 4.8f }, { &Phys::back_belly, 0.74f }, { &Phys::back_along, 0.88f }, { &Phys::back_side, 1.0f }, { &Phys::back_pitch, -11.0f },
    { &Phys::swoop_force, 0.9f }, { &Phys::swoop_time, 1.8f } };
static void wearSuit(Phys& p) { for (const SuitNum& n : SUIT) p.*n.at = n.v; }
// physics.cfg: "name value" lines. Lines that start with # are left alone, and that is how the file starts out, so the game's own numbers count
static void loadPhys(Phys& p, const char* path, bool suit = false) {      // suit_ in front of a name: only in the tracking suit
    p = Phys(); FILE* f = fopen(path, "r"); if (!f) { if (suit) wearSuit(p); return; } char line[200], k[64]; float v;
    for (int pass = 0; pass <= (suit ? 1 : 0); pass++) { if (pass) { wearSuit(p); rewind(f); }
        while (fgets(line, sizeof line, f)) if (line[0] != '#' && sscanf(line, "%63s %f", k, &v) == 2 && v == v) { const char* name = k; if (pass) { if (strncmp(k, "suit_", 5)) continue; name = k + 5; } for (const PhysName& n : PHYS_NAMES) if (!strcmp(name, n.name)) p.*n.at = v; } }
    fclose(f); p.mass = tmax(p.mass, 1.0f); p.track_time = tmax(p.track_time, 0.02f); p.max_horizontal = tmax(p.max_horizontal, 1.0f); p.max_vertical = tmax(p.max_vertical, 1.0f);
}
static void savePhys(const char* path) {
    FILE* f = fopen(path, "r"); if (f) { fclose(f); return; } f = fopen(path, "w"); if (!f) return; Phys p;
    fprintf(f, "# DIVERS freefall physics. Take away the # in front of a line to change it. Read again at the start of every jump.\n"); for (const PhysName& n : PHYS_NAMES) fprintf(f, "#%s %g\n", n.name, p.*n.at);
    fprintf(f, "# The tracking suit. suit_ goes in front of any name above and counts only in the suit.\n"); for (const SuitNum& s : SUIT) for (const PhysName& n : PHYS_NAMES) if (n.at == s.at) fprintf(f, "#suit_%s %g\n", n.name, s.v); fclose(f);
}

struct Fly {   // what he is told to do
    float spin, roll, dive, brake; bool track; float mx, my; bool tuck, back, pull; float flip; int dodge; int air;      // -1..1, 0..1. mx, my: how far the mouse asks him to turn (right) and pitch (up), radians, once
    // air: goes on with the exit trick he is in (Body::stunt) for another turn. Without it he finishes the one he is in
    // tuck: rolled up small while it is held. flip: head over heels, 1 forward, -1 backward, only in a tuck. back: fly on his back. dodge: 1 to his right, -1 left, once
};
