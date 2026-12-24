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
    float track_time = 0.60f;                                                      // seconds from the box to a full track
    float response = 6.0f;                                                         // how fast his turning follows, 1/s at 55 m/s. Less air, less grip
    float spin_rate = 2.4f, track_turn = 0.95f, roll_rate = 3.6f, pitch_rate = 1.8f; // rad/s
    float track_pitch = -17.0f, steep_pitch = -45.0f, dive_pitch = -80.0f;         // where the nose points, degrees. steep: track and dive together
    float pitch_up = 8.0f, pitch_down = -86.0f;                                  // as far as the mouse gets him
    float lean = 0.42f, wobble = 0.9f;                                             // how much he banks into a turn (rad per rad/s), and the degrees he never quite holds still
    float wind_scale = 0.4f, wind_x = 0, wind_y = 0, wind_z = 0;                   // the zone's wind up here, and wind of your own on top (m/s)
};
struct PhysName { const char* name; float Phys::* at; };
static const PhysName PHYS_NAMES[] = {
#define P_(n) { #n, &Phys::n }
    P_(gravity), P_(air_density), P_(mass), P_(drag_coefficient), P_(neutral_belly), P_(neutral_along), P_(neutral_side), P_(brake_belly), P_(brake_along), P_(brake_side),
    P_(track_belly), P_(track_along), P_(track_side), P_(track_force), P_(max_horizontal), P_(max_vertical), P_(track_time), P_(response), P_(spin_rate), P_(track_turn), P_(roll_rate), P_(pitch_rate),
    P_(track_pitch), P_(steep_pitch), P_(dive_pitch), P_(pitch_up), P_(pitch_down), P_(lean), P_(wobble), P_(wind_scale), P_(wind_x), P_(wind_y), P_(wind_z)
#undef P_
};
// physics.cfg: "name value" lines. Lines that start with # are left alone, and that is how the file starts out, so the game's own numbers count
static void loadPhys(Phys& p, const char* path) {
    p = Phys(); FILE* f = fopen(path, "r"); if (!f) return; char line[200], k[64]; float v;
    while (fgets(line, sizeof line, f)) if (line[0] != '#' && sscanf(line, "%63s %f", k, &v) == 2 && v == v) for (const PhysName& n : PHYS_NAMES) if (!strcmp(k, n.name)) p.*n.at = v;
    fclose(f); p.mass = tmax(p.mass, 1.0f); p.track_time = tmax(p.track_time, 0.02f); p.max_horizontal = tmax(p.max_horizontal, 1.0f); p.max_vertical = tmax(p.max_vertical, 1.0f);
}
static void savePhys(const char* path) {
    FILE* f = fopen(path, "r"); if (f) { fclose(f); return; } f = fopen(path, "w"); if (!f) return; Phys p;
    fprintf(f, "# DIVERS freefall physics. Take away the # in front of a line to change it. Read again at the start of every jump.\n"); for (const PhysName& n : PHYS_NAMES) fprintf(f, "#%s %g\n", n.name, p.*n.at); fclose(f);
}

struct Fly {   // what he is told to do
    float spin, roll, dive, brake; bool track; float mx, my;      // -1..1, 0..1. mx, my: how far the mouse asks him to turn (right) and pitch (up), radians, once
};
struct Body {
    vec3 pos, vel; float yaw, pitch, roll, wy, wp, wr;            // where he points and how fast that changes. Nothing here touches vel
    float pose, brake, aimYaw, aimPitch, t;                       // pose: 0 the box, 1 the track
    vec3 F, U, R;                                                 // his head, his back, his right
    vec3 air, drag, lift; float strength, terminal;               // last step's forces in newtons, for the debug display
    void reset(vec3 p, vec3 v, float y) { pos = p; vel = v; yaw = y; pitch = roll = wy = wp = wr = pose = brake = aimYaw = aimPitch = t = strength = terminal = 0; air = drag = lift = V(0, 0, 0); axes(); }
    float ease() const { return pose * pose * (3 - 2 * pose); }
    void axes(float dp = 0, float dr = 0) {
        F = dirFrom(yaw, pitch + dp); vec3 r0 = V(cosf(yaw), 0, sinf(yaw)), u0 = cross(r0, F); float c = cosf(roll + dr), s = sinf(roll + dr); U = u0 * c + r0 * s; R = r0 * c - u0 * s;
    }
    void step(const Phys& P, const Fly& in, vec3 wind, float dt) {
        const float D = PI / 180; t += dt; bool lean_in = in.track || in.dive > 0.15f;
        pose = approach(pose, lean_in ? 1.0f : 0.0f, dt / P.track_time); brake = approach(brake, lean_in ? 0 : clampf(in.brake, 0, 1), 3.5f * dt); float e = ease();
        air = vel - wind; float s = len(air), grip = clampf(s / 55, 0.35f, 1.3f), follow = 1 - expf(-P.response * grip * dt);
        // the mouse asks, the body follows at its own pace
        float base = (in.track ? lerpf(in.brake > 0 ? lerpf(P.track_pitch, 4, in.brake) : P.track_pitch, P.steep_pitch, clampf(in.dive, 0, 1)) : in.dive > 0 ? P.dive_pitch * smooth(0, 1, in.dive) : 0) * D;
        if (lean_in) { aimPitch = clampf(base + aimPitch + in.my, P.pitch_down * D, P.pitch_up * D) - base; aimYaw = clampf(aimYaw + in.mx, -0.7f, 0.7f); } else { aimPitch = damp(aimPitch, 0, 4, dt); aimYaw = damp(aimYaw, 0, 6, dt); }
        float asked = clampf(aimYaw * 4, -P.track_turn, P.track_turn); aimYaw -= asked * dt;
        wy += (clampf(in.spin, -1, 1) * lerpf(P.spin_rate, P.track_turn, e) + asked - wy) * follow;
        wp += (clampf((base + aimPitch - pitch) * 3.5f, -P.pitch_rate, P.pitch_rate) - wp) * follow;
        float level = clampf(wy * P.lean * (0.3f + 0.7f * e), -0.6f, 0.6f), off = wrapAngle(roll - level);                        // belly down is where he settles, and he leans into turns
        wr += ((in.roll ? clampf(in.roll, -1, 1) * P.roll_rate : -(fabsf(off) > PI / 2 ? (off > 0 ? 1.0f : -1.0f) : sinf(off)) * P.roll_rate) - wr) * follow;
        yaw = wrapAngle(yaw + wy * dt); pitch = clampf(pitch + wp * dt, -88 * D, 60 * D); roll = wrapAngle(roll + wr * dt);
        float w = P.wobble * D * grip; axes(w * (sinf(t * 2.3f) + 0.5f * sinf(t * 5.1f + 1)), w * (sinf(t * 1.7f + 2) + 0.5f * sinf(t * 4.3f)));
        // the air
        float belly = lerpf(lerpf(P.neutral_belly, P.brake_belly, brake), P.track_belly, e), along = lerpf(lerpf(P.neutral_along, P.brake_along, brake), P.track_along, e), side = lerpf(lerpf(P.neutral_side, P.brake_side, brake), P.track_side, e);
        float q = 0.5f * P.air_density * P.drag_coefficient * s, af = dot(air, F), au = dot(air, U), ar = dot(air, R); vec3 all = (F * (af * along) + U * (au * belly) + R * (ar * side)) * -q; lift = V(0, 0, 0); strength = 0;
        if (s > 0.5f) { vec3 a = air * (1 / s); float nose = dot(F, a), face = -dot(U, a); vec3 to = F - a * nose; float l = len(to); drag = a * dot(all, a); lift = all - drag;
            if (face > 0 && nose > 0 && l > 1e-3f) { strength = e * 2 * nose * face; lift += to * (0.5f * P.air_density * s * s * P.track_force * strength / l); } }
        else drag = all;
        vel += ((drag + lift) * (1 / P.mass) + V(0, -P.gravity, 0)) * dt;
        float h = len2d(vel); if (h > P.max_horizontal) { vel.x *= P.max_horizontal / h; vel.z *= P.max_horizontal / h; } vel.y = clampf(vel.y, -P.max_vertical, P.max_vertical);
        terminal = sqrtf(2 * P.mass * P.gravity / tmax(P.air_density * P.drag_coefficient * (belly * U.y * U.y + along * F.y * F.y + side * R.y * R.y), 1e-3f));
        pos = pos + vel * dt;
    }
};
