// city.h - the city: 53 x 68 blocks with an interstate down the middle. The 25 x 40 in the center are downtown, around it lie homes
// (west), works (east), shops (north) and offices (south), unless the recipe (recipe.h) says otherwise: those, the roads up in the air, the skyport and the airport are in
// districts.inl. It all started as the Fort Worth generator in ..\ggscapes
// (src\gen_fortworth.h: a net of streets, a kind for every block, blocks cut into one, two or four lots, setbacks, clutter on the
// roofs) and grew from there: many more building styles, and towers that were never in it.
// x is east, z is south, y is up, in meters. Street i runs along x = 96 i, street j along z = 96 j; a street is 20 m wide with its
// sidewalks, so a block is 76 m and a lot is always a whole number of 4 m tiles.
//
// A building is a stack of "masses": boxes whose outer 3 m are filled from the tiles in tiles.h. Nothing of that is stored. vox() says
// what is in any voxel, here for feet and wheels, and the same sums in common.glsl for the picture. Change both.
#pragma once
#include "tiles.h"
#include "font.h"
#include "recipe.h" // how large all of it is

enum Kind { K_WALLS, K_SOLID, K_DECK, K_SLAB, K_GLOW, K_EARTH, K_PAVE }; // K_PAVE: roads, runways and aprons. What is painted on them is in the first numbers of their look
enum { LK_G0, LK_GN, LK_GROW, LK_GUP, LK_MID, LK_PW, LK_PH, LK_ALT, LK_ALTP, LK_BAND, LK_BANDN, LK_TOP, LK_PIER, LK_PIERN, LK_MEGA, LK_MEGAP, LK_CORNER, LK_CORNERD, LK_PARAPET, LK_ROOF, LK_ROOFN, LK_UNDER, LK_TAG, LK_WORN };

struct Box { int x0, y0, z0, sx, sy, sz, base, H; u32 look, bld, kind, seed, inner, bank, door[2], hole; };      // what the card gets: at most 64 m high, so that it can lean
struct Look { float wall[4], trim[4], acc[4], glass[4]; int k[24]; };                // wall[3]: how many windows are lit at night. glass[3]: how much it mirrors
// in voxels. The last five say what is inside, see City::interiors. inner: how many floors one can walk on (0: it is solid), what they are used for << 16.
// bank: where the elevators are, x | z << 12, how many - 1 << 24, which way they open << 26, how many floors the lobby is high << 28, thin walls << 31.
// door: for each side where its entrance begins + 1, 16 bits each. hole: the mass + 1 that this one makes room for
struct Mass { int x0, y0, z0, x1, y1, z1; u32 look, bld, kind, seed, inner, bank, door[2], hole; };
struct Bld { float cx, cz, H, amp, period, dirx, dirz, phase; int size; std::string name; int floors; float hx, hz; };
struct Prop { int mesh; float x, y, z, yaw; int bld; u32 tint; };
struct Spot { vec3 p; int bld, floor, kind, m; };                                    // kind 0: street door, 1: up there, with a lift, 2: a roof one can land on, 3: on a floor inside mass m
struct Lift { int bld; float x, z; float dir; std::vector<float> stop; float y, v; int to; float vmax; };
struct Pad { vec3 p; int bld; };

enum PropMesh { P_LAMP, P_SIGNAL, P_HYDRANT, P_BENCH, P_BIN, P_SHELTER, P_TREE, P_TREE_B, P_TREE_C, P_TANK, P_MAILBOX, P_PLANTER, P_LAMP2, P_SIGN0, P_SIGN1, P_SIGN2, P_SIGN3, P_SIGN4, P_SIGN5, P_CART, P_JET, P_DUMPSTER, P_TRASH, P_WRECK, P_BARREL, P_HOOP, P_LAUNDRY, P_SOFA, P_FOUNTAIN, P_STATUE, P_URN, P_PARASOL, P_LOUNGER, P_STALL, P_FENCE, P_SWING, P_DISH, P_KINDS };
enum Layer { G_STREET, G_PLAZA, G_PARK, G_LOT, G_UNDER, G_DECK, G_FIELD, G_YARD, G_LAWN, G_WORKS, G_POOR, G_RICH, G_STREET_P, G_STREET_R, G_STONE, G_ART, G_LAYERS = G_ART + 3 }; // box.glsl knows them by number. G_ART: the pages of art.h
// what someone is doing there. Drawn by life.h
enum ActKind { A_TALK, A_SIT, A_BALL, A_KIDS, A_FIRE, A_MUSIC, A_DANCE, A_SPRAY, A_DOORMAN, A_DOG, A_JOG, A_SKATE, A_SUN, A_SWIM, A_VEND, A_PIGEONS, A_WAIT, A_KINDS };
struct Act { int kind; vec3 p; float yaw; u32 h; };

// Bld::size: 0 a building, 1 huge, 2 mega, 3 ultra, 4 a fab, 5 large (the districts' own), 6 wide and low, 7 the airport and the skyport. 4, 6 and 7 do not sway

struct City {
    std::vector<Look> looks;
    std::vector<Mass> mass;
    std::vector<Box> box;
    std::vector<Bld> bld;
    Field<std::vector<Prop>> prop;
    std::vector<Prop> high; // props that stand on buildings
    std::vector<Spot> spot;
    std::vector<Lift> lift;
    std::vector<Pad> pad;
    Field<int> own, layer; // own: which big building a block belongs to, -1: none, -2: the interstate
    std::vector<u32> cells; // for the card, with a rim of one block
    Recipe rc; // what it was made from
    u32 seed = 1;
    float wind = 1;
    double t = 0;
    int count[8] = {};
    Field<std::vector<Act>> act;
    struct Drive { vec3 p; float yaw; int kind; }; std::vector<Drive> drive; // cars in front of a house. kind: 0 loud, 1 long, 2 rusty
    std::vector<Prop> smoke, crane;                       // chimneys (yaw: how large), and masts (yaw: which way the arm looks at first)
    struct Gondola { int bld; float x, z, y0, y1; int face; }; // window cleaners. face: 0 west, 1 east, 2 north, 3 south
    std::vector<Gondola> gondola;

    // ---- chance
    u32 salt = 0;
    float rn() { return hf(seed, ++salt, 77); }
    int ri(int n) { return tmin(n - 1, (int)(rn() * n)); }
    bool hit(float p) { return rn() < p; }

    // ---- how tall, by the recipe. With the standard one these give back what they get
    int FU(int f) const { return f * rc.fUltra / 1310; }
    int FM(int f) const { return tmax(1, f * rc.fMega / 500); }
    int FH(int f) const { return f * rc.fHuge / 190; }
    int FL(int f) const { return f * rc.fLarge / 74; }
    float green() const { return rc.parks / 100.f; }

    // ---- looks
    static vec3 lin(float r, float g, float b) { return V(powf(r, 2.2f), powf(g, 2.2f), powf(b, 2.2f)); }
    static void put4(float* o, vec3 c, float a) { o[0] = c.x; o[1] = c.y; o[2] = c.z; o[3] = a; }
    Look mk(vec3 wall, vec3 trim, vec3 acc, vec3 glass, float lit, float mirror, int mid, int pw = 1, int ph = 1) {
        Look l;
        memset(&l, 0, sizeof l);
        put4(l.wall, wall, lit); put4(l.trim, trim, 0); put4(l.acc, acc, 0); put4(l.glass, glass, mirror);
        int* k = l.k;
        k[LK_G0] = T_LOBBY; k[LK_GN] = 2; k[LK_GROW] = 2; k[LK_GUP] = T_LOBBY_UP; k[LK_MID] = mid; k[LK_PW] = pw; k[LK_PH] = ph; k[LK_ALT] = mid; k[LK_TOP] = mid; k[LK_CORNER] = 3; k[LK_CORNERD] = 3; k[LK_PARAPET] = 4; k[LK_ROOF] = R_BARE; k[LK_ROOFN] = 5;
        return l;
    }
    u32 add(const Look& l) { looks.push_back(l); return (u32)looks.size() - 1; }

    // ---- putting things down (in meters, floors are 4 m)
    std::vector<int> giants; // the mega- and ultrascrapers so far
    int newBld(float x0, float z0, float x1, float z1, int floors, int size, const std::string& name) {
        Bld b;
        b.cx = (x0 + x1) / 2; b.cz = (z0 + z1) / 2; b.hx = (x1 - x0) / 2; b.hz = (z1 - z0) / 2; b.H = floors * 4.0f; b.size = size; b.name = name; b.floors = floors;
        b.amp = size == 4 || size > 5 || floors < 15 ? 0 : b.H > 8000 ? 14 * powf(8000 / 4500.f, 1.25f) * powf(b.H / 8000, .25f) : 14 * powf(b.H / 4500, 1.25f); // above two thousand floors they get stiffer, or the top would be in the next district
        b.period = 4 + b.H / 90;
        float a = rn() * 2 * PI;
        b.dirx = cosf(a); b.dirz = sinf(a); b.phase = rn() * 100;
        bld.push_back(b); if (size == 2 || size == 3) giants.push_back((int)bld.size() - 1);
        count[size]++;
        return (int)bld.size() - 1;
    }
    static int vx(float m) { return (int)floorf(m * 4 + .5f); }
    void solid(int b, float x0, float y0, float z0, float x1, float y1, float z1, u32 look, u32 kind = K_SOLID) {
        Mass m = { vx(x0), vx(y0), vx(z0), vx(x1), vx(y1), vx(z1), look, (u32)b, kind, hs3(seed, ++salt, 5) };
        if (m.x1 > m.x0 && m.y1 > m.y0 && m.z1 > m.z0) mass.push_back(m);
    }
    void walls(int b, float x0, float z0, float w, float d, int f0, int f1, u32 look) {
        if (w < 8 || d < 8 || f1 <= f0) return;
        Mass m = { vx(x0), f0 * 16, vx(z0), vx(x0 + w), f1 * 16 + 12, vx(z0 + d), look, (u32)b, K_WALLS, hs3(seed, ++salt, 6) };
        mass.push_back(m);
    }
    void centered(int b, float cx, float cz, float w, float d, int f0, int f1, u32 look) { walls(b, floorf(cx - w / 2), floorf(cz - d / 2), w, d, f0, f1, look); }
    void letters(int b, const char* s, float x, float y, float z, float px, bool alongX, float thick, u32 look, bool north = false) { // y: the lower edge. north: to be read from the north
        const float turn = 2 * x + textW(s) * px;
        for (; *s; s++) {
            const Glyph* g = glyphOf(*s);
            if (!g) { x += alongX ? 3 * px : 0; z += alongX ? 0 : 3 * px; continue; }
            for (int r = 0; r < 9; r++)
                for (int u = 0; u < g->w;) {
                    if (!(g->r[r] >> (7 - u) & 1)) { u++; continue; }
                    int e = u;
                    while (e < g->w && (g->r[r] >> (7 - e) & 1)) e++;
                    float y0 = y + (8 - r) * px;
                    if (alongX && north) solid(b, turn - x - e * px, y0, z, turn - x - u * px, y0 + px, z + thick, look, K_GLOW);
                    else if (alongX) solid(b, x + u * px, y0, z, x + e * px, y0 + px, z + thick, look, K_GLOW);
                    else solid(b, x, y0, z + u * px, x + thick, y0 + px, z + e * px, look, K_GLOW);
                    u = e;
                }
            (alongX ? x : z) += (g->w + 2) * px;
        }
    }
    void place(int mesh, float x, float y, float z, float yaw, u32 tint = 0xffffff, int b = 0) {
        Prop p = { mesh, x, y, z, yaw, b, tint };
        int i = ifloor(x / CELL), j = ifloor(z / CELL);
        if (b || i < 0 || j < 0 || i >= GX || j >= GZ) high.push_back(p); else prop[j][i].push_back(p);
    }
    void door(float x, float z) { Spot s = { V(x, .25f, z), 0, 1, 0 }; spot.push_back(s); }
    void roofSpot(int b, float x, float z, int f, int kind) { Spot s = { V(x, f * 4 + .25f, z), b, f, kind }; spot.push_back(s); if (kind == 2) { Pad p = { s.p, b }; pad.push_back(p); } }

    // A glass lift on the outside of a wall that faces dir (+1: south, -1: north). Every stop is a roof or a terrace of 1.5 m parapet
    void addLift(int b, float x, float face, float dir, float from, const std::vector<int>& stops, u32 track) {
        Lift l;
        l.bld = b; l.x = x; l.z = face + dir * 2.0f; l.dir = dir; l.v = 0; l.to = 0;
        l.stop.push_back(from);
        float top = 0;
        for (int f : stops) l.stop.push_back(f * 4 + 1.5f), top = tmax(top, f * 4 + 1.5f);
        l.y = from;
        l.vmax = clampf((top - from) / 38, 10, tmax(105.f, tmin(400.f, (top - from) / 60)));
        auto zs = [&](float a, float c, float y0, float y1, float w) { float p = face - dir * a, q = face - dir * c; solid(b, x - w, y0, tmin(p, q), x + w, y1, tmax(p, q), track); };
        float low = tmax(0.0f, from - .25f);
        for (int f : stops) zs(0, 1, low, f * 4 + 1.5f, 2.5f), low = f * 4 + 5.0f; // open where one gets out
        for (int f : stops) { // two steps down from the parapet
            float y = f * 4.0f;
            zs(1.5f, 2.75f, y, y + 1.25f, 2);
            zs(2.75f, 4, y, y + .75f, 2);
            solid(b, x - 3, y + 4.5f, tmin(face, face - dir * 3), x + 3, y + 5, tmax(face, face - dir * 3), track); // and a little roof
            solid(b, x - 3, y, face - dir * 1.5f - .25f, x - 2.5f, y + 4.5f, face - dir * 1.5f + .25f, track), solid(b, x + 2.5f, y, face - dir * 1.5f - .25f, x + 3, y + 4.5f, face - dir * 1.5f + .25f, track);
        }
        lift.push_back(l);
    }

    // ---- styles
    vec3 brick() {
        static const float P[][3] = { { .62f, .36f, .28f }, { .70f, .46f, .34f }, { .78f, .66f, .50f }, { .84f, .77f, .64f }, { .66f, .62f, .56f }, { .52f, .30f, .24f }, { .80f, .78f, .73f }, { .58f, .50f, .42f }, { .47f, .26f, .22f }, { .74f, .57f, .42f } };
        const float* p = P[ri(10)];
        return lin(p[0], p[1], p[2]) * (.88f + .24f * rn());
    }
    vec3 concrete() { float g = .55f + .22f * rn(); return lin(g * 1.02f, g, g * .95f); }
    vec3 accent() {
        static const float P[][3] = { { .72f, .22f, .16f }, { .14f, .42f, .40f }, { .88f, .58f, .14f }, { .18f, .30f, .55f }, { .34f, .42f, .22f }, { .60f, .28f, .40f }, { .86f, .78f, .60f }, { .24f, .52f, .62f } };
        const float* p = P[ri(8)];
        return lin(p[0], p[1], p[2]);
    }
    vec3 glassy() {
        static const float P[][3] = { { .30f, .42f, .48f }, { .22f, .36f, .42f }, { .42f, .46f, .46f }, { .34f, .30f, .24f }, { .20f, .28f, .42f }, { .28f, .40f, .34f }, { .16f, .18f, .20f } };
        const float* p = P[ri(7)];
        return lin(p[0], p[1], p[2]);
    }
    enum Style { S_WALKUP, S_BRICK, S_DECO, S_CURTAIN, S_FIN, S_RIBBON, S_BALCONY, S_BRUT, S_CAPSULE, S_OFFICE, S_HEX, S_GARDEN, S_GARAGE, S_STRIP, S_SOLAR, S_LOFT, S_ARCH, S_BAY, S_SHUT, S_PANEL, S_DIAG, S_SLAT, S_GREENW, S_SCALLOP, S_LED, S_DARKG, S_HOUSE, S_DATA, S_MALL, STYLES };
    Look style(int s, bool shops) {
        vec3 w = brick(), t = mix(w * 1.2f, lin(.80f, .76f, .68f), .5f), a = accent(), g = glassy();
        Look l;
        switch (s) {
        case S_WALKUP: l = mk(w, t, a, g, .45f, .35f, T_SASH, 1, 1); l.k[LK_ALT] = hit(.5f) ? T_AC : T_SASH_B; l.k[LK_ALTP] = 60; l.k[LK_TOP] = T_CORNICE; l.k[LK_GROW] = 1; l.k[LK_ROOF] = R_BARE; if (hit(.5f)) l.k[LK_PIER] = T_ESCAPE, l.k[LK_PIERN] = 5; break;
        case S_BRICK: l = mk(w, t, a, g, .42f, .4f, hit(.5f) ? T_PUNCH : T_SASH); l.k[LK_ALT] = l.k[LK_MID] + 1; l.k[LK_ALTP] = 70; l.k[LK_TOP] = T_CORNICE; l.k[LK_BAND] = T_CORNICE; l.k[LK_BANDN] = 12 + ri(8); break;
        case S_DECO: l = mk(mix(w, lin(.78f, .72f, .60f), .6f), t, mix(a, lin(.62f, .46f, .20f), .6f), g, .4f, .4f, T_DECO); l.k[LK_ALT] = T_DECO_B; l.k[LK_PH] = 1; l.k[LK_PIER] = T_DECO_PIER; l.k[LK_PIERN] = 4 + ri(3); l.k[LK_TOP] = T_CROWN; l.k[LK_CORNER] = 6; l.k[LK_CORNERD] = 2; break;
        case S_CURTAIN: l = mk(concrete() * .6f, hit(.5f) ? lin(.20f, .22f, .24f) : lin(.60f, .62f, .62f), mix(g, a, .3f), g, .5f, .85f, hit(.5f) ? T_CURTAIN : T_CURTAIN_B); l.k[LK_BAND] = T_LOUVER; l.k[LK_BANDN] = 18 + ri(12); l.k[LK_CORNER] = 1; l.k[LK_CORNERD] = 4; break;
        case S_FIN: l = mk(concrete(), lin(.52f, .54f, .55f), a, g, .5f, .8f, hit(.5f) ? T_FIN : T_FIN_B); l.k[LK_BAND] = hit(.4f) ? T_SKYL_B : T_LOUVER; l.k[LK_BANDN] = 14 + ri(12); l.k[LK_CORNER] = 2; l.k[LK_CORNERD] = 1; break;
        case S_RIBBON: l = mk(concrete() * 1.15f, t, a, g, .5f, .6f, hit(.5f) ? T_RIBBON : T_RIBBON_B); l.k[LK_ALT] = l.k[LK_MID]; l.k[LK_CORNER] = 0; break;
        case S_BALCONY: l = mk(mix(concrete(), w, .35f) * 1.15f, lin(.82f, .80f, .76f), a, g, .5f, .4f, T_BALC_B, 1, 1); l.k[LK_MID] = hit(.5f) ? T_BALC : T_BALC_B; l.k[LK_ALT] = hit(.5f) ? T_PUNCH_B : T_BALC_C; l.k[LK_ALTP] = 256 + 90; l.k[LK_CORNER] = 2; break;
        case S_BRUT: l = mk(concrete() * .85f, concrete(), a, g, .4f, .35f, T_BRUT, 2, 1); l.k[LK_GUP] = T_PIER; l.k[LK_CORNER] = 5; l.k[LK_CORNERD] = 1; break;
        case S_CAPSULE: l = mk(concrete(), lin(.7f, .7f, .7f), a, g, .55f, .4f, T_CAPSULE); l.k[LK_ALT] = T_CAPSULE_B; l.k[LK_ALTP] = 50; l.k[LK_CORNER] = 0; l.k[LK_BAND] = T_LOUVER; l.k[LK_BANDN] = 9; break;
        case S_OFFICE: l = mk(mix(concrete(), w, .5f), t, a, g, .55f, .5f, T_OFFICE); l.k[LK_ALT] = T_OFFICE_B; l.k[LK_ALTP] = 80; l.k[LK_CORNER] = 4; l.k[LK_CORNERD] = 2; break;
        case S_HEX: l = mk(concrete() * 1.3f, lin(.55f, .56f, .56f), a, g, .5f, .5f, T_HEX); l.k[LK_ALT] = T_HEX_B; l.k[LK_ALTP] = 70; l.k[LK_CORNER] = 2; break;
        case S_GARDEN: l = mk(lin(.84f, .83f, .79f), lin(.62f, .52f, .40f), a, g, .5f, .4f, T_GARDEN); l.k[LK_ALT] = T_GARDEN_B; l.k[LK_ALTP] = 110; l.k[LK_CORNER] = 2; l.k[LK_ROOF] = R_GREEN; break;
        case S_GARAGE: l = mk(concrete(), t, a, g, .1f, .1f, T_GARAGE); l.k[LK_G0] = T_GARAGE_IN; l.k[LK_GN] = 1; l.k[LK_GROW] = 1; l.k[LK_CORNER] = 6; break;
        case S_STRIP: l = mk(w, t, a, g, .5f, .3f, T_SHOP); l.k[LK_TOP] = T_SHOP; l.k[LK_CORNER] = 1; break;
        case S_LOFT: l = mk(w, t, a, g, .4f, .4f, T_LOFT); l.k[LK_BAND] = T_CORNICE; l.k[LK_BANDN] = 20; l.k[LK_TOP] = T_CORNICE; l.k[LK_CORNER] = 3; break;
        case S_ARCH: l = mk(mix(w, lin(.80f, .70f, .56f), .4f), t, a, g, .42f, .4f, T_ARCH); l.k[LK_ALT] = T_PUNCH; l.k[LK_ALTP] = 30; l.k[LK_TOP] = T_CORNICE; l.k[LK_BAND] = T_CORNICE; l.k[LK_BANDN] = 9 + ri(6); break;
        case S_BAY: { static const float C[][3] = { { .82f, .74f, .62f }, { .62f, .70f, .72f }, { .80f, .62f, .56f }, { .70f, .74f, .60f }, { .84f, .82f, .78f }, { .58f, .44f, .40f } }; const float* c = C[ri(6)]; l = mk(lin(c[0], c[1], c[2]), lin(.88f, .86f, .82f), a, g, .45f, .4f, T_BAY); l.k[LK_ALT] = T_SASH; l.k[LK_ALTP] = 70; l.k[LK_TOP] = T_CORNICE; l.k[LK_CORNER] = 1; break; }
        case S_SHUT: l = mk(mix(w, lin(.86f, .76f, .60f), .6f), t, a, g, .42f, .35f, T_SHUT); l.k[LK_ALT] = T_SHUT; l.k[LK_CORNER] = 2; l.k[LK_TOP] = hit(.5f) ? T_CORNICE : T_SHUT; break;
        case S_PANEL: l = mk(concrete() * 1.15f, lin(.70f, .69f, .66f), a, g, .5f, .35f, T_PANEL, 2, 1); l.k[LK_ALT] = T_BALC_B; l.k[LK_ALTP] = 256 + 60; l.k[LK_CORNER] = 1; l.k[LK_BAND] = T_PANEL_B; l.k[LK_BANDN] = 5; break;
        case S_DIAG: l = mk(concrete() * .7f, lin(.46f, .48f, .50f), a, g, .5f, .85f, T_DIAG, 2, 1); l.k[LK_ALT] = T_DIAG; l.k[LK_MID] = T_DIAG; l.k[LK_CORNER] = 2; l.k[LK_CORNERD] = 1; l.k[LK_BAND] = T_LOUVER; l.k[LK_BANDN] = 21 + ri(9); break;
        case S_SLAT: l = mk(concrete() * 1.2f, lin(.84f, .82f, .78f), a, g, .55f, .5f, T_SLAT); l.k[LK_ALT] = T_CURTAIN; l.k[LK_ALTP] = 90; l.k[LK_CORNER] = 1; l.k[LK_ROOF] = hit(.5f) ? R_GREEN : R_BARE; break;
        case S_GREENW: l = mk(concrete() * 1.2f, t, a, g, .5f, .4f, T_GREENW); l.k[LK_ALT] = hit(.5f) ? T_GARDEN_B : T_BALC_B; l.k[LK_ALTP] = 70; l.k[LK_CORNER] = 2; l.k[LK_ROOF] = R_GREEN; break;
        case S_SCALLOP: l = mk(lin(.86f, .85f, .82f), lin(.80f, .79f, .76f), a, g, .5f, .5f, T_SCALLOP); l.k[LK_ALT] = T_SCALLOP; l.k[LK_CORNER] = 0; break;
        case S_LED: l = mk(lin(.16f, .16f, .19f), lin(.24f, .24f, .28f), a * 1.3f, g, .6f, .6f, T_LED); l.k[LK_ALT] = T_DARKG; l.k[LK_ALTP] = 60; l.k[LK_CORNER] = 1; l.k[LK_BAND] = T_BANDL; l.k[LK_BANDN] = 8 + ri(6); break;
        case S_DARKG: l = mk(lin(.12f, .13f, .15f), lin(.18f, .19f, .21f), a, lin(.13f, .16f, .19f), .45f, .95f, T_DARKG); l.k[LK_ALT] = T_DARKG; l.k[LK_CORNER] = 1; l.k[LK_CORNERD] = 4; break;
        case S_HOUSE: { static const float C[][3] = { { .86f, .84f, .78f }, { .66f, .74f, .78f }, { .84f, .78f, .60f }, { .70f, .76f, .66f }, { .78f, .62f, .56f }, { .60f, .60f, .62f }, { .88f, .87f, .85f } }; const float* c = C[ri(7)]; l = mk(lin(c[0], c[1], c[2]), lin(.88f, .87f, .84f), a, g, .5f, .35f, T_HOUSE); l.k[LK_G0] = T_HOUSE; l.k[LK_GN] = 2; l.k[LK_GROW] = 1; l.k[LK_CORNER] = 1; break; }
        case S_DATA: l = mk(concrete() * .8f, lin(.34f, .36f, .40f), lin(.12f, .60f, .85f), g, .3f, .3f, T_DATA); l.k[LK_ALT] = T_LOUVER; l.k[LK_ALTP] = 256 + 60; l.k[LK_CORNER] = 3; l.k[LK_ROOF] = R_FANS; break;
        case S_MALL: l = mk(lin(.84f, .83f, .80f), lin(.60f, .61f, .62f), a, g, .75f, .6f, T_MALL); l.k[LK_G0] = T_MALL; l.k[LK_GN] = 2; l.k[LK_MID] = l.k[LK_ALT] = T_CURTAIN_B; l.k[LK_TOP] = T_MALL; l.k[LK_CORNER] = 2; break;
        default: l = mk(concrete() * .7f, lin(.5f, .5f, .52f), a, g, .45f, .5f, T_SOLARW, 1, 2); l.k[LK_ALT] = T_OFFICE; l.k[LK_MID] = T_SOLARW; l.k[LK_ALTP] = 128; break;
        }
        l.k[LK_TAG] = s == S_GARAGE ? 60 : s == S_LOFT ? 38 : s == S_WALKUP ? 30 : s == S_STRIP ? 22 : 0;
        if (s != S_GARAGE && s != S_MALL && (shops || s == S_STRIP)) { l.k[LK_G0] = T_SHOP; l.k[LK_GN] = hit(.15f) ? 5 : 4; l.k[LK_GROW] = 1; }
        if (l.k[LK_ROOF] == R_BARE && s != S_GARAGE) { static const int R[] = { R_AC, R_VENT, R_DUCT, R_SKYL, R_SOLAR, R_FANS }; l.k[LK_ROOF] = R[ri(6)]; }
        l.k[LK_ROOFN] = s == S_GARDEN ? 1 : 3 + ri(4);
        return l;
    }
    static Look noStreet(Look l) { l.k[LK_G0] = l.k[LK_MID]; l.k[LK_GN] = 1; l.k[LK_GROW] = 1; return l; }
    void helipad(Look& l) { l.k[LK_ROOF] = -1; }

    std::string numbered(const std::string& n) const { int k = 1; for (const Bld& b : bld) k += b.name.compare(0, n.size(), n) == 0; return k > 1 ? n + " " + std::to_string(k) : n; } // the second of a name says so
    std::string towerName() {
        static const char* const A[] = { "Meridian", "Halcyon", "Atlas", "Corvane", "Ostrander", "Lodestar", "Kessler", "Vantage", "Bellwether", "Marrow", "Quillon", "Sable", "Tallgrass", "Umber", "Wexford", "Northgate", "Pallas", "Juniper", "Ironwood", "Calloway", "Denholm", "Everest", "Fathom", "Gantry" };
        static const char* const B[] = { "Tower", "Spire", "Center", "Heights", "Exchange", "House", "Plaza", "Arcology", "Terrace", "Works" };
        return std::string(A[ri(24)]) + " " + B[ri(10)];
    }

    // ---- ordinary buildings
    void roofStuff(int b, float x, float z, float w, float d, int f, u32 look, bool pad_) {
        float y = f * 4 + .25f;
        if (pad_) { roofSpot(b, x + w / 2, z + d / 2, f, 2); return; }
        if (w >= 20 && d >= 20 && hit(.65f)) { Look m = mk(concrete(), concrete(), accent(), glassy(), 0, 0, T_LOUVER); m = noStreet(m); m.k[LK_MID] = m.k[LK_G0] = m.k[LK_TOP] = hit(.5f) ? T_LOUVER : T_PLAIN; walls(b, x + 4 + 4 * ri((int)(w - 16) / 4), z + 4 + 4 * ri((int)(d - 16) / 4), 8, 8, f, f + 1 + ri(2), add(m)); }
        if (f < 25 && w >= 12 && d >= 12 && hit(.5f)) place(P_TANK, x + w - 5, y, z + d - 5, rn() * 6, 0xffffff, b);
        if (f > 14 && hit(.4f)) { float h = 8 + rn() * 20, cx = floorf(x + w / 2), cz = floorf(z + d / 2); solid(b, cx - .5f, y, cz - .5f, cx + .5f, y + h, cz + .5f, look); solid(b, cx - .25f, y + h, cz - .25f, cx + .25f, y + h * 1.6f, cz + .25f, look); }
    }
    void ordinary(float x, float z, float w, float d, int floors, bool shops, int want = -1) {
        int s; const int ci = ifloor(x / CELL), cj = ifloor(z / CELL), pct = rc.tall[sideOf(ci, cj)]; if (pct != 100) floors = tmax(1, (floors * pct + 50) / 100);
        if (skyY < 1100 && beneath(ci, cj, 1, 1)) floors = tmin(floors, tmax(1, (int)(skyY / 4) - 30));
        if (floors <= 2) s = hit(.6f) ? S_STRIP : hit(.6f) ? S_BRICK : S_ARCH;
        else if (floors <= 7) { static const int P[] = { S_WALKUP, S_WALKUP, S_BRICK, S_BRICK, S_BALCONY, S_OFFICE, S_GARDEN, S_RIBBON, S_DECO, S_LOFT, S_ARCH, S_BAY, S_SHUT, S_SLAT }; s = P[ri(14)]; }
        else if (floors <= 22) { static const int P[] = { S_BRICK, S_DECO, S_DECO, S_RIBBON, S_BALCONY, S_BALCONY, S_BRUT, S_OFFICE, S_CAPSULE, S_HEX, S_GARDEN, S_FIN, S_LOFT, S_ARCH, S_SCALLOP, S_GREENW, S_LED, S_SLAT, S_PANEL }; s = P[ri(19)]; }
        else { static const int P[] = { S_CURTAIN, S_CURTAIN, S_FIN, S_FIN, S_DECO, S_BALCONY, S_OFFICE, S_HEX, S_CAPSULE, S_BRUT, S_SOLAR, S_GARDEN, S_DIAG, S_DARKG, S_SCALLOP, S_GREENW, S_LED }; s = P[ri(17)]; }
        if (hit(.08f) && floors > 2 && floors < 11 && w > 28) s = S_GARAGE;
        if (want >= 0) s = want;
        Look l = style(s, shops && s != S_GARAGE);
        bool land = floors > 16 && w >= 24 && d >= 24 && hit(.30f);
        int b = newBld(x, z, x + w, z + d, floors, 0, "");
        Look top = noStreet(l);
        if (land) helipad(top);
        u32 L = add(l), T = add(top);
        int f1 = floors;
        const bool step = floors > 9 && tmin(w, d) >= 24 && s != S_GARAGE && s != S_CAPSULE;
        if (!step || hit(.25f)) {
            if (land) { Look q = l; helipad(q); L = add(q); }
            if (floors > 4) foot.push_back({ x, z, x + w, z + d, floors });
            walls(b, x, z, w, d, 0, floors, L);
            roofStuff(b, x, z, w, d, floors, L, land);
        } else if (s == S_DECO || s == S_BRICK || s == S_OFFICE || hit(.4f)) { // setbacks, one after the other
            float X = x, Z = z, W = w, D = d;
            int f0 = 0, n = 2 + ri(3);
            for (int i = 0; i < n; i++) {
                f1 = i == n - 1 ? floors : (int)(floors * (.45f + .5f * i / n)) + ri(3);
                f1 = tmax(f1, f0 + 1);
                walls(b, X, Z, W, D, f0, f1, i ? T : L);
                if (!i && f1 > 4) foot.push_back({ x, z, x + w, z + d, f1 });
                f0 = f1;
                if (i == n - 1 || W < 20 || D < 20) break;
                X += 4; Z += 4; W -= 8; D -= 8;
            }
            bld[b].floors = f1; bld[b].H = f1 * 4.0f;
            roofStuff(b, X, Z, W, D, f1, T, land && W >= 16 && D >= 16);
        } else { // a slab on a podium
            int p = 2 + ri(4);
            float W = tmax(16.0f, floorf(w * (.5f + .3f * rn()) / 4) * 4), D = tmax(16.0f, floorf(d * (.5f + .4f * rn()) / 4) * 4), X = x + 4 * ri((int)(w - W) / 4 + 1), Z = z + 4 * ri((int)(d - D) / 4 + 1);
            Look g = l;
            g.k[LK_ROOF] = R_GREEN;
            g.k[LK_ROOFN] = 2;
            walls(b, x, z, w, d, 0, p, add(g));
            walls(b, X, Z, W, D, p, floors, T);
            roofStuff(b, X, Z, W, D, floors, T, land && W >= 20 && D >= 20);
        }
        if (!shops) return;
        if (floors > 5 && hit(.35f)) { // a sign down the front
            vec3 c = accent() * 1.5f;
            Look q = mk(c, c, c, c, 0, 0, T_PLAIN);
            float h = 4.0f * tmin(floors - 3, 6);
            bool side = hit(.5f);
            if (side) solid(b, x - 1.5f, 8, z + 4, x, 8 + h, z + 4.5f, add(q), K_GLOW); else solid(b, x + 4, 8, z - 1.5f, x + 4.5f, 8 + h, z, add(q), K_GLOW);
        }
    }
    void block(int i, int j) {
        const float X = i * CELL + 10.0f, Z = j * CELL + 10.0f;
        float near_ = 1e9f; // how far to something that is really tall
        for (int g : giants) { const Bld& b = bld[g]; near_ = tmin(near_, sqrtf((b.cx - X) * (b.cx - X) + (b.cz - Z) * (b.cz - Z)) * (b.size == 3 ? .7f : 1)); }
        if (near_ > 1e8f) near_ = hypotf(HWY_X - X, JX * CELL - Z); // no towers: it is densest in the middle
        const float dense = clampf(1.15f - near_ / 1100, .12f, 1) * (.55f + .75f * hf((i - I0) / 3, (j - J0) / 3, seed + 9)), h = rn();
        layer[j][i] = G_PLAZA;
        if (rn() < .018f) { site(X, Z); return; }
        if (h < .045f * green()) { // a park
            layer[j][i] = G_PARK;
            for (int k = 0; k < 26; k++) { float x = X + 3 + 70 * rn(), z = Z + 3 + 70 * rn(); if (fabsf(x - X - 38) < 4 || fabsf(z - Z - 38) < 4) continue; place(P_TREE + ri(3), x, .25f, z, rn() * 6, 0xffffff - ri(40) * 0x010101); }
            for (int k = 0; k < 8; k++) place(P_BENCH, X + 14 + 16 * (k % 4), .25f, Z + (k < 4 ? 33 : 43), k < 4 ? PI : 0);
            place(P_CART, X + 38, .25f, Z + 30, 1);
            door(X + 38, Z + 38);
            return;
        }
        if (h < .09f) { layer[j][i] = G_LOT; for (int k = 0; k < 4; k++) place(P_LAMP2, X + 20 + 36 * (k & 1), .25f, Z + 20 + 36 * (k >> 1), 0); return; }
        auto high = [&] { return tmax(1, (int)(lerpf(3, 46, dense * dense) * (.35f + 1.15f * rn()))); };
        if (hit(.10f)) { // shops around a yard
            const int f = 1 + ri(3);
            ordinary(X, Z, 76, 20, f, true); ordinary(X, Z + 56, 76, 20, f + ri(2), true); ordinary(X, Z + 20, 20, 36, f, true);
        } else {
            static const int CUT[6][4] = { { 76, 0, 0, 0 }, { 36, 40, 0, 0 }, { 24, 28, 24, 0 }, { 20, 20, 36, 0 }, { 44, 32, 0, 0 }, { 20, 16, 20, 20 } };
            const bool turn = hit(.5f);
            const int rows = hit(.18f) ? 1 : 2, a = ri(76) % 3 == 0 ? 36 : 40;
            for (int r = 0; r < rows; r++) {
                const int rz = r ? a : 0, rd = rows == 1 ? 76 : r ? 76 - a : a;
                const int* c = CUT[rows == 1 ? (hit(.5f) ? 0 : 1) : hit(.08f) ? 0 : 1 + ri(5)];
                float at = 0;
                for (int k = 0; k < 4 && c[k]; k++) {
                    const int f = high();
                    if (f > 1 || hit(.9f)) { if (turn) ordinary(X + rz, Z + at, (float)rd, (float)c[k], f, f < 12 || hit(.6f)); else ordinary(X + at, Z + rz, (float)c[k], (float)rd, f, f < 12 || hit(.6f)); }
                    else for (int q = 0; q < 3; q++) place(P_TREE + ri(3), X + at + 4 + 8 * q, .25f, Z + rz + 8, q * 2.f);
                    at += c[k];
                }
            }
        }
    }

    // ---- the big ones. Every one gets the ground of its blocks, and its name
    struct Area { float x0, z0, x1, z1; float w() const { return x1 - x0; } float d() const { return z1 - z0; } float cx() const { return (x0 + x1) / 2; } float cz() const { return (z0 + z1) / 2; } };
    Area claim(int i, int j, int w, int d, int who) {
        for (int b = j; b < j + d; b++) for (int a = i; a < i + w; a++) own[b][a] = own[b][a] == -2 ? -2 : who, layer[b][a] = G_PLAZA;
        Area r = { i * CELL + 10.0f, j * CELL + 10.0f, (i + w) * CELL - 10.0f, (j + d) * CELL - 10.0f };
        return r;
    }
    void terrace(int b, float x0, float z0, float x1, float z1, int f, int n) { // trees far up
        for (int k = 0; k < n; k++) place(P_TREE + ri(3), lerpf(x0, x1, rn()), f * 4 + .25f, lerpf(z0, z1, rn()), rn() * 6, 0xffffff, b);
    }
    void spire(int b, float x, float z, float w, float y, float h, u32 look) { // thinner with every stretch
        int n = 6;
        for (int i = 0; i < n; i++) { float r = tmax(.5f, floorf(w * (1 - i / (float)n))) / 2; solid(b, x - r, y + h * i / n, z - r, x + r, y + h * (i + 1) / n, z + r, look); }
    }
    void crossed(int b, float cx, float cz, float w, float d, int f0, int f1, u32 look, float cut = .72f) { // two slabs through each other: a plan with notched corners
        const float a = floorf(w * cut / 8) * 8, c = floorf(d * cut / 8) * 8;
        centered(b, cx, cz, w, c, f0, f1, look);
        centered(b, cx, cz, a, d, f0, f1, look);
    }
    void ultraStraddle(int i, int j) { // stands on two legs over the interstate
        Area r = claim(i, j, 5, 5, 1);
        const int F = rc.fUltra;
        int b = newBld(r.x0, r.z0, r.x1, r.z1, F, 3, "Straddle Center");
        vec3 stone = lin(.80f, .74f, .64f), bronze = lin(.55f, .38f, .20f);
        Look l = mk(stone, lin(.88f, .84f, .76f), bronze, lin(.30f, .34f, .36f), .5f, .6f, T_DECO);
        l.k[LK_ALT] = T_DECO_B; l.k[LK_ALTP] = 40; l.k[LK_PIER] = T_DECO_PIER; l.k[LK_PIERN] = 6; l.k[LK_BAND] = T_SKYL_B; l.k[LK_BANDN] = 30; l.k[LK_TOP] = T_CROWN; l.k[LK_CORNER] = 12; l.k[LK_CORNERD] = 0; l.k[LK_MEGA] = 2; l.k[LK_MEGAP] = 480; l.k[LK_GROW] = 5; l.k[LK_ROOF] = R_GREEN; l.k[LK_ROOFN] = 6;
        Look t = noStreet(l);
        Look last = t; helipad(last);
        Look in = l; in.k[LK_MID] = in.k[LK_ALT] = T_OFFICE; in.k[LK_PIER] = T_PIERL; in.k[LK_PIERN] = 6; in.k[LK_MEGA] = 0; // along the tunnel
        u32 L = add(l), T = add(t), U = add(last);
        Look span = t; span.k[LK_UNDER] = 1;
        u32 S = add(span);
        const float w = 200, x0 = HWY_X - 228, x1 = HWY_X + 28, z0 = r.z0 + 2, d = 456, hl = HWY_X - 28, hr = HWY_X + 28;
        walls(b, x0, z0, w, d, 0, 18, L); walls(b, x1, z0, w, d, 0, 18, L);
        walls(b, hl, z0, 56, d, 12, 18, S); // over the road
        for (float x : { x0, hl, x1 }) { const float W = x == hl ? 56.0f : w; walls(b, x, z0, W, 168, 18, 25, T); walls(b, x, z0 + 192, W, d - 192, 18, 25, T); walls(b, x, z0, W, d, 25, 60, S); } // and a second road goes through it 80 m up, from side to side
        for (int k = 0; k < 4; k++) { float o = 2.0f * (k + 1); solid(b, hl, 48 - 10 + 2.5f * k, z0 - 2, hl + o * o * .5f, 48 - 7.5f + 2.5f * k, z0 + d + 2, T); solid(b, hr - o * o * .5f, 48 - 10 + 2.5f * k, z0 - 2, hr, 48 - 7.5f + 2.5f * k, z0 + d + 2, T); }
        const float cx = HWY_X, cz = r.cz();
        struct { float w, d; int f; } S_[] = { { 400, 400, FU(300) }, { 328, 328, FU(560) }, { 256, 264, FU(830) }, { 192, 200, FU(1070) }, { 128, 128, FU(1240) }, { 80, 80, F } };
        int f0 = 60;
        addLift(b, x0 + 40, z0 + d, 1, .25f, { 60 }, T);
        for (int k = 0; k < 6; k++) {
            const float W = S_[k].w, D = S_[k].d;
            const int f1 = S_[k].f;
            if (k == 5) centered(b, cx, cz, W, D, f0, f1, U); else crossed(b, cx, cz, W, D, f0, f1, k & 1 ? T : add(t));
            if (k < 4) for (int q = 0; q < 4; q++) { float o = W / 2 - 20; centered(b, cx + (q & 1 ? o : -o), cz + (q & 2 ? o : -o), 32, 32, f0, f0 + (f1 - f0) * 2 / 3, T); }
            const float south = floorf(cz - D / 2) + D;
            addLift(b, cx - 24, south, 1, f0 * 4 + .25f, { f1 }, T);
            roofSpot(b, cx + 20, south + 12, f0, 1);
            terrace(b, cx - W / 2, south + 6, cx - 50, south + 14, f0, 10);
            terrace(b, cx + 50, south + 6, cx + W / 2, south + 14, f0, 10);
            f0 = f1;
        }
        roofSpot(b, cx, cz, F, 2);
        for (int q = 0; q < 4; q++) spire(b, cx + (q & 1 ? 34 : -34), cz + (q & 2 ? 34 : -34), 6, F * 4, 120, T);
        letters(b, "MEGALOBE", HWY_X - 63, 60 * 4 + 12, z0 + d - 3, 2, true, 1, glow(1, .72f, .35f));
        letters(b, "MEGALOBE", HWY_X - 63, 60 * 4 + 12, z0 + 2, 2, true, 1, glow(1, .72f, .35f), true);
    }
    u32 glow(float r, float g, float bl) { vec3 c = V(r, g, bl); return add(mk(c, c, c, c, 0, 0, T_PLAIN)); }
    static int lower(int n) { return n < 5 ? 100 - 6 * n : 66 + n * 11 % 29; } // in percent
    void ultraBundle(int i, int j, int n = 0, const char* name = "Ninefold") { // nine tubes that give up one after the other. n: which copy of it. Every one is a little lower, of another color and turned round
        Area r = claim(i, j, 4, 4, n ? (int)++ids : 2);
        int F[9] = { 620, 1104, 480, 860, 1212, 990, 540, 1104, 700 }; if (n & 1) std::swap(F[0], F[8]), std::swap(F[3], F[5]); for (int& f : F) f = FU(f * lower(n) / 100);
        const int f = F[4], fN = F[1], fW = F[6], fE = F[2];
        int b = newBld(r.x0, r.z0, r.x1, r.z1, f, 3, name);
        static const float K[5][3] = { { .17f, .17f, .18f }, { .42f, .26f, .18f }, { .20f, .32f, .34f }, { .66f, .63f, .56f }, { .30f, .22f, .30f } }; const float* c = K[n % 5];
        vec3 steel = lin(c[0], c[1], c[2]);
        Look l = mk(steel, lin(.13f, .13f, .14f), lin(.8f, .42f, .12f), lin(.24f, .20f, .15f), .55f, .8f, T_FIN);
        l.k[LK_ALT] = T_FIN; l.k[LK_MEGA] = 1; l.k[LK_MEGAP] = 480; l.k[LK_BAND] = T_LOUVER; l.k[LK_BANDN] = 40; l.k[LK_CORNER] = 6; l.k[LK_CORNERD] = 0; l.k[LK_GROW] = 4; l.k[LK_TOP] = T_CROWN;
        Look p = l; helipad(p);
        u32 L = add(l), P = add(p);
        const float x = r.x0 + 2, z = r.z0 + 2;
        for (int k = 0; k < 9; k++) {
            const float X = x + 120 * (k % 3), Z = z + 120 * (k / 3);
            walls(b, X, Z, 120, 120, 0, F[k], k == 4 ? L : P);
            if (k == 4) continue;
            roofSpot(b, X + 60, Z + 60, F[k], 2);
        }
        for (int s = 0; s < 2; s++) spire(b, x + 180 + (s ? 34 : -34), z + 180, 14, f * 4, 300, L);
        walls(b, x + 156, z + 156, 48, 48, f, f + 14, L);
        addLift(b, x + 180, z + 360, 1, .25f, { fN }, L);
        addLift(b, x + 60, z + 360, 1, .25f, { fW }, L);
        addLift(b, x + 300, z, -1, .25f, { fE }, L);
        roofSpot(b, x + 180, z + 346, fN, 1); roofSpot(b, x + 60, z + 346, fW, 1); roofSpot(b, x + 300, z + 14, fE, 1);
    }
    void ultraShelf(int i, int j, int n = 0, const char* name = "The Shelves") { // four towers with a park every hundred floors, and the wind goes through in between
        Area r = claim(i, j, 3, 4, n ? (int)++ids : 3);
        const int k_ = lower(n), F = FU(1060 * k_ / 100), low = FU(30);
        int b = newBld(r.x0, r.z0, r.x1, r.z1, F, 3, name);
        static const float K[4][3] = { { .86f, .85f, .82f }, { .78f, .60f, .46f }, { .52f, .58f, .62f }, { .74f, .72f, .52f } }; const float* c = K[n % 4];
        Look l = mk(lin(c[0], c[1], c[2]), lin(.78f, .78f, .76f), lin(.30f, .52f, .48f), lin(.34f, .46f, .48f), .5f, .6f, T_BALC_B);
        l.k[LK_ALT] = T_GARDEN_B; l.k[LK_ALTP] = 60; l.k[LK_PIER] = T_PIER; l.k[LK_PIERN] = 5; l.k[LK_BAND] = T_SKYL_B; l.k[LK_BANDN] = 25; l.k[LK_CORNER] = 8; l.k[LK_CORNERD] = 0; l.k[LK_GROW] = 4; l.k[LK_ROOF] = R_GREEN; l.k[LK_ROOFN] = 3; l.k[LK_MEGA] = 3; l.k[LK_MEGAP] = 320;
        Look s = noStreet(l); s.k[LK_MID] = T_GARDEN; s.k[LK_ALT] = T_SKYL; s.k[LK_UNDER] = 1; s.k[LK_MEGA] = 0; s.k[LK_ROOFN] = 4; s.k[LK_PIERN] = 7;
        Look core = noStreet(l); core.k[LK_MID] = core.k[LK_ALT] = T_TRUSS; core.k[LK_PIER] = T_PIERL; core.k[LK_MEGA] = 0;
        Look p = l; helipad(p);
        u32 L = add(l), S = add(s), P = add(p), C_ = add(core);
        const float W = 268, D = 364, t = 80;
        (void)L;
        for (int q = 0; q < 4; q++) {
            const float X = r.x0 + (q & 1 ? W - t : 0), Z = r.z0 + (q & 2 ? D - t : 0);
            walls(b, X, Z, t, t, 0, F - low * q, P);
            roofSpot(b, X + t / 2, Z + t / 2, F - low * q, 2);
        }
        centered(b, r.cx(), r.cz(), 48, 48, 0, F - 4 * low, C_);
        std::vector<int> st;
        for (int e = 1; e < 10; e++) {
            const int f = FU(100 * e * k_ / 100);
            walls(b, r.x0 + 4, r.z0 + 4, W - 8, D - 8, f - 8, f, S);
            st.push_back(f);
            terrace(b, r.x0 + 90, r.z0 + 14, r.x1 - 90, r.z0 + 100, f, 18);
            terrace(b, r.x0 + 90, r.z1 - 100, r.x1 - 90, r.z1 - 24, f, 14);
            roofSpot(b, r.cx() + 14, r.z1 - 22, f, 1);
        }
        addLift(b, r.cx(), r.z1 - 4, 1, .25f, st, C_);
    }
    void mega(int kind, int i, int j, int w, int d) {
        Area r = claim(i, j, w, d, (int)++ids);
        const float cx = r.cx(), cz = r.cz(), W = r.w(), D = r.d();
        std::string name = towerName();
        if (kind == 0) { // turns on its way up
            const int F = FM(440), n = FM(10);
            int b = newBld(r.x0, r.z0, r.x1, r.z1, F, 2, name);
            Look l = style(S_FIN, false); l.k[LK_GROW] = 4; l.k[LK_CORNER] = 4; l.k[LK_CORNERD] = 0; l.k[LK_ROOF] = R_GREEN;
            Look t = noStreet(l); t.k[LK_UNDER] = 1;
            Look q = t; helipad(q);
            u32 L = add(l), T = add(t), P = add(q);
            const float s = floorf((tmin(W, D) - 56) / 4) * 4;
            for (int f = 0, k = 0; f < F; f += n, k++) { float a = k * .20f, o = f ? 26.0f : 0, z = s - 4 * (k / 6); centered(b, cx + floorf(cosf(a) * o), cz + floorf(sinf(a) * o), z, z, f, tmin(F, f + n), f + n >= F ? P : f ? T : L); }
            int k = (F - 1) / n; float a = k * .20f;
            roofSpot(b, cx + floorf(cosf(a) * 26), cz + floorf(sinf(a) * 26), F, 2);
        } else if (kind == 1) { // a wall with a gate for the wind
            const int F = FM(330), f1 = FM(120), f2 = FM(210);
            int b = newBld(r.x0, r.z0, r.x1, r.z1, F, 2, name);
            Look l = mk(concrete() * 1.2f, lin(.72f, .71f, .68f), accent(), glassy(), .55f, .5f, T_BALC); l.k[LK_ALT] = T_BALC_C; l.k[LK_ALTP] = 120; l.k[LK_PIER] = T_PIER; l.k[LK_PIERN] = 8; l.k[LK_BAND] = T_SKYL; l.k[LK_BANDN] = 22; l.k[LK_CORNER] = 8; l.k[LK_CORNERD] = 0; l.k[LK_GROW] = 3; l.k[LK_ROOF] = R_GREEN;
            Look t = noStreet(l); t.k[LK_UNDER] = 1;
            Look q = t; helipad(q);
            u32 L = add(l), T = add(t), P = add(q);
            const bool wide = W >= D;
            const float A = floorf((wide ? W : D) / 4) * 4, B = floorf((wide ? D : W) / 4) * 4 - 40, h = floorf(A * .32f / 4) * 4;
            auto slab = [&](float u, float n, int f0, int f1, u32 lk) { if (wide) walls(b, r.x0 + u, r.z0 + 20, n, B, f0, f1, lk); else walls(b, r.x0 + 20, r.z0 + u, B, n, f0, f1, lk); };
            slab(0, A, 0, f1, L); slab(0, h, f1, f2, T); slab(A - h, h, f1, f2, T); slab(0, A, f2, F, P);
            roofSpot(b, cx, cz, F, 2);
            if (wide) { addLift(b, r.x0 + 30, r.z0 + 20 + B, 1, .25f, { F }, T); roofSpot(b, r.x0 + 30, r.z0 + 8 + B, F, 1); addLift(b, cx, r.z0 + 20 + B, 1, .25f, { f1 }, T); roofSpot(b, cx, r.z0 + 8 + B, f1, 1); }
            else { addLift(b, r.x0 + 20 + 40, r.z1, 1, .25f, { F }, T); roofSpot(b, r.x0 + 60, r.z1 - 14, F, 1); }
            terrace(b, cx - 40, cz - 20, cx + 40, cz + 20, f1, 16);
        } else if (kind == 2) { // a mountain of terraces
            int b = newBld(r.x0, r.z0, r.x1, r.z1, FM(280), 2, name);
            Look l = style(S_GARDEN, false); l.k[LK_GROW] = 3; l.k[LK_CORNER] = 6; l.k[LK_CORNERD] = 0; l.k[LK_ROOFN] = 5;
            Look t = noStreet(l), q = t; helipad(q);
            u32 L = add(l), T = add(t), P = add(q);
            float w_ = floorf(W / 8) * 8, d_ = floorf(D / 8) * 8;
            int f = 0;
            for (int k = 0; w_ >= 40 && d_ >= 40; k++) {
                int e = f + FM(8 + k);
                const bool end = w_ - 16 < 40 || d_ - 16 < 40;
                centered(b, cx, cz, w_, d_, f, e, end ? P : f ? T : L);
                float s = floorf(cz - d_ / 2) + d_;
                terrace(b, cx - w_ / 2 + 4, s - 5, cx + w_ / 2 - 4, s - 4, e, 5);
                if (k < 6 || end) addLift(b, cx + (k & 1 ? 12 : -12), s, 1, f * 4 + .25f, { e }, T);
                f = e; w_ -= 16; d_ -= 16;
            }
            bld[b].floors = f; bld[b].H = f * 4.0f;
            roofSpot(b, cx, cz, f, 2);
        } else if (kind == 3) { // a pair that holds hands
            const int F = FM(380), low = F - FM(40);
            int b = newBld(r.x0, r.z0, r.x1, r.z1, F, 2, name);
            Look l = style(S_CURTAIN, false); l.k[LK_MEGA] = 1; l.k[LK_MEGAP] = 320; l.k[LK_GROW] = 4; l.k[LK_CORNER] = 4; l.k[LK_CORNERD] = 0;
            Look q = l; helipad(q);
            Look br = noStreet(l); br.k[LK_MID] = br.k[LK_ALT] = T_SKYL; br.k[LK_MEGA] = 0; br.k[LK_UNDER] = 1; br.k[LK_ROOF] = R_GREEN;
            u32 P = add(q), B = add(br);
            const bool wide = W >= D;
            const float s = floorf(tmin(tmin(W, D) - 24, tmax(W, D) * .38f) / 4) * 4, o = floorf((tmax(W, D) - s) / 2) - 6;
            for (int k = -1; k <= 1; k += 2) { float X = cx + (wide ? k * o : 0), Z = cz + (wide ? 0 : k * o); centered(b, X, Z, s, s, 0, k > 0 ? F : low, P); roofSpot(b, X, Z, k > 0 ? F : low, 2); }
            for (int f = FM(60); f < F - FM(60); f += FM(90)) centered(b, cx, cz, wide ? 2 * o : 28.f, wide ? 28.f : 2 * o, f, f + 4, B);
            addLift(b, floorf(cx + (wide ? o : 0)), floorf(cz + (wide ? 0 : o) - s / 2) + s, 1, .25f, { F }, P);
        } else { // round, as far as blocks go
            const int F = FM(500);
            int b = newBld(r.x0, r.z0, r.x1, r.z1, F, 2, name);
            Look l = style(S_HEX, false); l.k[LK_MEGA] = 2; l.k[LK_MEGAP] = 256; l.k[LK_GROW] = 4; l.k[LK_CORNER] = 3; l.k[LK_CORNERD] = 0; l.k[LK_BAND] = T_BANDL; l.k[LK_BANDN] = 25;
            Look t = noStreet(l), q = t; helipad(q);
            u32 L = add(l), T = add(t), P = add(q);
            const float R = tmin(W, D) / 2 - 6;
            static const float C[4] = { .98f, .90f, .72f, .45f };
            int f0 = 0;
            for (int s = 0; s < 4; s++) {
                const float q_ = R * (1 - .17f * s);
                const int f1 = s == 3 ? F : FM(150 + 120 * s);
                for (int k = 0; k < 4; k++) { float a = floorf(q_ * C[k] / 4) * 8, c = floorf(q_ * sqrtf(1 - C[k] * C[k] * .98f) / 4) * 8; centered(b, cx, cz, tmax(a, 16.f), tmax(c, 16.f), f0, f1, s == 3 ? P : s ? T : L); }
                f0 = f1;
            }
            roofSpot(b, cx, cz, F, 2);
        }
    }
    void huge(int kind, int i, int j, int w, int d) {
        Area r = claim(i, j, w, d, (int)++ids);
        const float W = floorf(r.w() / 4) * 4, D = floorf(r.d() / 4) * 4, cx = r.cx(), cz = r.cz();
        const int F = FH(95 + ri(95));
        int b = newBld(r.x0, r.z0, r.x1, r.z1, F, 1, towerName());
        if (kind % 4 == 0) {
            Look l = style(S_DECO, true); l.k[LK_BAND] = T_BANDL; l.k[LK_BANDN] = 30;
            Look t = noStreet(l), q = t; helipad(q);
            u32 L = add(l), T = add(t), P = add(q);
            float w_ = W, d_ = D;
            int f = 0;
            for (int k = 0; k < 5; k++) { int e = k == 4 ? F : (int)(F * (.14f + .19f * k)); walls(b, floorf(cx - w_ / 2), floorf(cz - d_ / 2), w_, d_, f, e, k == 4 ? P : k ? T : L); f = e; if (k < 4) w_ -= 8, d_ -= 8; }
            roofSpot(b, cx, cz, F, 2);
            spire(b, floorf(cx - w_ / 2) + 6, floorf(cz - d_ / 2) + 6, 3, F * 4, 50, T);
        } else if (kind % 4 == 1) { // boxes that did not quite line up
            Look l = style(hit(.5f) ? S_CURTAIN : S_BALCONY, true);
            Look t = noStreet(l); t.k[LK_UNDER] = 1; t.k[LK_ROOF] = R_GREEN; t.k[LK_ROOFN] = 2;
            Look q = t; helipad(q);
            u32 L = add(l), T = add(t), P = add(q);
            walls(b, r.x0, r.z0, W, D, 0, 8, L);
            int f = 8;
            float X = 0, Z = 0;
            const float w_ = tmin(W, 64.f) - 16, d_ = tmin(D, 64.f) - 16;
            while (f < F) { int e = tmin(F, f + (4 + ri(9)) * tmax(1, rc.fHuge / 570)); X = 4.0f * (ri(7) - 3); Z = 4.0f * (ri(7) - 3); centered(b, cx + X, cz + Z, w_, d_, f, e, e == F ? P : T); f = e; }
            roofSpot(b, cx + X, cz + Z, F, 2);
        } else if (kind % 4 == 2) {
            Look l = style(S_OFFICE, false); l.k[LK_MEGA] = 1; l.k[LK_MEGAP] = 192; l.k[LK_CORNER] = 5; l.k[LK_CORNERD] = 0;
            Look q = l; helipad(q);
            const float w_ = W - 16, d_ = D - 16;
            walls(b, r.x0 + 8, r.z0 + 8, w_, d_, 0, F, add(q));
            roofSpot(b, cx, cz, F, 2);
            addLift(b, floorf(cx), r.z0 + 8 + d_, 1, .25f, { F }, add(noStreet(l)));
            roofSpot(b, floorf(cx), r.z0 - 4 + d_, F, 1);
        } else {
            Look l = style(S_CAPSULE, true);
            Look t = noStreet(l), q = t; helipad(q);
            u32 L = add(l), T = add(t), P = add(q);
            walls(b, r.x0, r.z0, W, D, 0, 6, L);
            centered(b, cx, cz, tmin(W, 48.f) - 16, tmin(D, 48.f) - 16, 6, F, P);
            for (int k = 0; k < 4; k++) centered(b, cx + (k & 1 ? 18 : -18), cz + (k & 2 ? 18 : -18), 20, 20, 6, tmax(F / 3, F - 10 - ri(50)), T);
            roofSpot(b, cx, cz, F, 2);
        }
    }
    void fab(int i, int j, int w, int d, const char* name) { // so wide that one forgets it has corners
        Area r = claim(i, j, w, d, (int)++ids);
        const float W = floorf(r.w() / 4) * 4, D = floorf(r.d() / 4) * 4;
        const int F = 24;
        int b = newBld(r.x0, r.z0, r.x1, r.z1, F, 4, name);
        Look l = mk(lin(.80f, .81f, .80f), lin(.36f, .38f, .40f), lin(.70f, .16f, .10f), lin(.30f, .40f, .42f), .7f, .4f, T_FAB, 1, 1);
        l.k[LK_G0] = T_DOCK; l.k[LK_GN] = 2; l.k[LK_GROW] = 1; l.k[LK_ALT] = T_FAB_PIPE; l.k[LK_ALTP] = 256 + 40; l.k[LK_BAND] = T_FAB_WIN; l.k[LK_BANDN] = 6; l.k[LK_PIER] = T_FAB_DUCT; l.k[LK_PIERN] = 0; l.k[LK_CORNER] = 8; l.k[LK_CORNERD] = 1; l.k[LK_ROOF] = R_FANS; l.k[LK_ROOFN] = 2;
        Look a = l; a.k[LK_MID] = T_FAB_PIPE; a.k[LK_ALT] = T_FAB_FAN; a.k[LK_ALTP] = 90; a.k[LK_G0] = T_FAB_DOOR; a.k[LK_GN] = 1; a.k[LK_ROOF] = R_PIPES;
        u32 L = add(l), A = add(a);
        walls(b, r.x0, r.z0, W, D, 0, 20, L);
        Look up = noStreet(l), sq = noStreet(a); // halls on top, with their backs to each other
        up.k[LK_ROOF] = R_SKYL; up.k[LK_MID] = T_FAB_WIN; sq.k[LK_TOP] = T_FAB_DUCT;
        u32 U = add(up), Q = add(sq);
        for (float x = 24; x + 60 < W; x += 80) walls(b, r.x0 + x, r.z0 + 24, 56, D - 48, 20, 22 + ((int)(x / 80) % 3), (int)(x / 80) % 3 == 2 ? Q : U);
        for (float z = 40; z + 40 < D; z += 96) { // plant that was bolted on later, all along the sides
            walls(b, r.x0 - 4, r.z0 + z, 12, 24, 0, 8 + ri(12), A); walls(b, r.x0 + W - 8, r.z0 + z + 32, 12, 24, 0, 8 + ri(12), A);
        }
        for (int k = 0; k < (int)(W * D / 26000); k++) { // chimneys
            float x = floorf(r.x0 + 40 + rn() * (W - 80)), z = floorf(r.z0 + 40 + rn() * (D - 80)), h = 60 + 90 * rn();
            Prop p = { 0, x, 80 + h, z, 2, b, 0xffffff }; if (k < 9) smoke.push_back(p);
            solid(b, x - 4, 80, z - 3, x + 4, 80 + h, z + 3, L); solid(b, x - 3, 80, z - 4, x + 3, 80 + h, z + 4, L); solid(b, x - 4.5f, 76 + h, z - 3.5f, x + 4.5f, 78 + h, z + 3.5f, A);
        }
        for (int k = 0; k < 6; k++) { float z = floorf(r.z0 + 30 + rn() * (D - 60)); solid(b, r.x0 + 8, 100 + k * 2.f, z, r.x0 + W - 8, 103 + k * 2.f, z + 3, A); } // pipes from end to end
        u32 red = glow(1, .22f, .10f);
        float px = 5, tw = textW(name) * px;
        letters(b, name, r.x0 - 1, 28, r.cz() - tw / 2, px, false, 2, red);
        if (W > tw) letters(b, name, r.cx() - tw / 2, 28, r.z0 + D, px, true, 2, red);
        for (int k = 0; k < 5; k++) door(r.x0 - 3, r.z0 + 60 + k * D / 6);
    }

#include "districts.inl"
#include "quarters.inl"

    // ---- which streets there are
    bool open(bool alongZ, int i, int j) const { // is there a street on the west (alongZ) or north side of this block?
        if (alongZ) { if (i <= 0 || i >= GX) return true; int a = own[j][i - 1], b = own[j][i]; return !((a > 0 && a == b) || (a > 0 && b == -2 && own1(j)) || (b > 0 && a == -2 && own1(j))); }
        if (j <= 0 || j >= GZ) return true;
        int a = own[j - 1][i], b = own[j][i];
        return !((a > 0 && a == b) || (a == -2 && b == -2 && own1(j) && own1(j - 1)));
    }
    int strad0 = 31;
    bool own1(int j) const { return rc.ultra && j >= strad0 && j < strad0 + 5; } // rows the straddling tower stands in
    bool beneath(int i, int j, int w, int d) const { for (const Strip& q : sky2) if (i * CELL < q.x + 60 && (i + w) * CELL > q.x - 60 && j * CELL < q.z1 + 60 && (j + d) * CELL > q.z0 - 60) return true; return false; } // the skyport
    u32 made = 0; // how many cities there have been so far
    int asked[8] = {}; // how many of each size there should be. count: how many there was room for

    void build(u32 s) { const Recipe r = rc; build(s, r); }
    void build(u32 s, const Recipe& r) {
        made++; rc = r; tidy(rc); layout(rc); SK = GX * GZ > 10000 ? 2 : 1; SX = GX * 4 / SK; SZ = GZ * 4 / SK; HX = GX * 12; HZ = GZ * 12; quarters();
        memset(asked, 0, sizeof asked); asked[3] = rc.ultra; for (int z = 0; z < 5; z++) if (!z || rc.deep[z - 1]) { asked[2] += rc.mega[z]; asked[1] += rc.huge[z]; asked[!z || rc.kind[z - 1] == 2 ? 4 : 6] += rc.wide[z]; asked[5] += rc.large[z]; }
        seed = s; salt = 0; sky2.clear(); skyS = FU(300); skyY = skyS * 4 + 2.f; rampUp.clear();
        looks.clear(); mass.clear(); box.clear(); bld.clear(); high.clear(); spot.clear(); lift.clear(); pad.clear(); smoke.clear(); crane.clear(); gondola.clear(); route.clear(); foot.clear(); drive.clear(); giants.clear(); act.make(GX, GZ); prop.make(GX, GZ); own.make(GX, GZ, -1); layer.make(GX, GZ, G_PLAZA); cells.assign((size_t)(GX + 2) * (GZ + 2), 0);
        memset(count, 0, sizeof count); memset(paved, 0, sizeof paved); ids = 100;
        for (int j = 0; j < GZ; j++) own[j][HC] = -2, layer[j][HC] = G_UNDER;
        Bld none = {}; none.period = 1; bld.push_back(none); // 0: what does not move
        looks.push_back(mk(concrete(), concrete(), accent(), glassy(), 0, 0, T_PLAIN)); // 0: the ground
        solid(0, -14000, -8, -14000, tmax(19100.f, CITY_X + 14012), 0, tmax(20600.f, CITY_Z + 14072), 0, K_EARTH);
        { Look c = mk(lin(.66f, .64f, .60f), lin(.6f, .6f, .58f), accent(), glassy(), 0, 0, T_PLAIN); c.k[LK_TAG] = 100; c.k[LK_WORN] = 1; conc = add(c); }
        // downtown: the three, then five, then eight
        const int I1 = I0 + DGX, J1 = J0 + DGZ; auto within = [&](int i, int j, int w, int d) { return i >= I0 && j >= J0 && i + w <= I1 && j + d <= J1 && fits(i, j, w, d); };
        strad0 = JX - 7;
        if (rc.ultra) ultraStraddle(HC - 2, strad0);
        ninI = IW - 6 + ri(3); ninJ = JX - 20 + ri(4); shI = IE + 1 + ri(4); shJ = JX + 6 + ri(4);
        if (TRIO) {
            ultraBundle(ninI, ninJ);
            ultraShelf(shI, shJ);
            auto ground = [&](int i, int j, int w, int d) { Area r = { i * CELL + 10.0f, j * CELL + 10.0f, (i + w) * CELL - 10.0f, (j + d) * CELL - 10.0f }; return r; };
            if (rc.skyport) skyport(ground(ninI, ninJ, 4, 4), ground(HC - 2, strad0, 5, 5), ground(shI, shJ, 3, 4));
        }
        reserve();
        auto clears = [&](int floors, int i, int j, int w, int d) { return floors * 4 + 90 < skyY || !beneath(i, j, w, d); }; // nothing may grow into the skyport
        for (int k = TRIO ? 3 : 1; k < rc.ultra; k++) { // more of the tallest, wherever there is room
            static const char* const N[9] = { "", "Ninefold", "The Shelves", "Highwater", "Hanging Gardens", "Long Tall", "Seven Orchards", "Cloudbreak", "The Ladders" }; const std::string nm = k < 9 ? N[k] : std::string(N[1 + (k - 1) % 8]) + " " + std::to_string((k - 1) / 8 + 1); const int copy = TRIO || k > 2 ? (k - 1) / 2 : 0, w = k & 1 ? 4 : 3; int i, j; bool ok = false;
            for (int n = 0; n < 9000 && !ok; n++) { i = I0 + ri(DGX); j = J0 + ri(DGZ); ok = within(i, j, w, 4) && !beneath(i, j, w, 4); } if (!ok) continue; if (k & 1) ultraBundle(i, j, copy, nm.c_str()); else ultraShelf(i, j, copy, nm.c_str());
        }
        for (int k = 0; k < rc.wide[0]; k++) { // the first two have their place
            static const char* const N[6] = { "TERAFAB", "GIGAWELD", "EXAPRESS", "PETACAST", "MEGALOOM", "OMNIMILL" }; static const int WS[6][2] = { { 6, 10 }, { 7, 5 }, { 5, 6 }, { 4, 6 }, { 6, 4 }, { 4, 4 } }; const int w = WS[k % 6][0], d = WS[k % 6][1];
            int i = k ? I0 + 1 : IE + 2, j = k > 1 ? 0 : k ? JX + 6 + ri(3) : JX - 15 + ri(2); bool ok = k < 2 && within(i, j, w, d); for (int n = 0; n < 9000 && !ok; n++) i = I0 + ri(DGX), j = J0 + ri(DGZ), ok = within(i, j, w, d); if (ok) fab(i, j, w, d, numbered(N[k % 6]).c_str());
        }
        static const int MS[5][2] = { { 3, 3 }, { 4, 2 }, { 4, 4 }, { 2, 3 }, { 3, 3 } };
        for (int k = 0; k < rc.mega[0]; k++) for (int n = 0; n < 9000; n++) { int i = I0 + ri(DGX), j = J0 + 1 + ri(DGZ - 2), w = MS[k % 5][0], d = MS[k % 5][1]; if (within(i, j, w, d) && !beneath(i, j, w, d)) { mega(k % 5, i, j, w, d); break; } }
        static const int HS[8][2] = { { 2, 2 }, { 1, 1 }, { 1, 2 }, { 2, 1 }, { 2, 2 }, { 1, 1 }, { 1, 2 }, { 1, 1 } };
        for (int k = 0; k < rc.huge[0]; k++) for (int n = 0; n < 9000; n++) { int i = I0 + ri(DGX), j = J0 + ri(DGZ), w = HS[k % 8][0], d = HS[k % 8][1]; if (within(i, j, w, d) && clears(rc.fHuge, i, j, w, d)) { huge(k, i, j, w, d); break; } }
        for (int k = 0; k < rc.large[0]; k++) for (int n = 0; n < 9000; n++) { const int w = k % 5 == 4 ? 2 : 1, i = I0 + ri(DGX), j = J0 + ri(DGZ); if (within(i, j, w, 1) && clears(rc.fLarge, i, j, w, 1)) { large(4, k, i, j, w, 1); break; } }
        for (int j = J0; j < J0 + DGZ; j++) for (int i = I0; i < I0 + DGX; i++) if (own[j][i] == -1) block(i, j);
        // and what grew around it
        for (int z = 1; z < 5; z++) if (rc.deep[z - 1]) district(z);
        for (int j = 0; j < GZ; j++) for (int i = 0; i < GX; i++) if (own[j][i] == -1 && quarterOf(i, j) >= 0) quarter(i, j, quarterOf(i, j)); else if (own[j][i] == -1) switch (zoneOf(i, j)) { case 1: homes(i, j); break; case 2: works(i, j); break; case 3: shops(i, j); break; case 4: offices(i, j); break; }
        interstate();
        skyways();
        bridges();
        airport();
        outskirts();
        streets();
        gateways();
        finish();
        settle();
    }
    void streets() {
        for (int j = 0; j < GZ; j++)
            for (int i = 0; i < GX; i++) {
                const float X = (float)i * CELL, Z = (float)j * CELL;
                const bool w = open(true, i, j), n = open(false, i, j), e = open(true, i + 1, j), s = open(false, i, j + 1);
                solid(0, X + (w ? 6 : 0), 0, Z + (n ? 6 : 0), X + 96 - (e ? 6 : 0), .25f, Z + 96 - (s ? 6 : 0), 0, K_SLAB);
                for (int k = 0; k < 4; k++) { // lamps stand every 24 m, now on one side and now on the other: also in common.glsl
                    const float o = 12 + 24.0f * k, sd = k & 1 ? -7.0f : 7.0f;
                    if (w) place(P_LAMP, X + sd, .25f, Z + o, sd > 0 ? -PI / 2 : PI / 2);
                    if (n) place(P_LAMP, X + o, .25f, Z + sd, sd > 0 ? 0 : PI);
                }
                if (w && n) for (int k = 0; k < 4; k++) { float sx = k & 1 ? 7.0f : -7.0f, sz = k & 2 ? 7.0f : -7.0f; if (X + sx > 0 && Z + sz > 0) place(P_SIGNAL, X + sx, .25f, Z + sz, k == 0 ? -PI / 2 : k == 1 ? 0 : k == 2 ? PI : PI / 2); }
                if (own[j][i] == -2) continue;
                for (int k = 0; k < 4; k++) { // the sidewalk
                    const bool have = k == 0 ? w : k == 1 ? n : k == 2 ? e : s;
                    if (!have) continue;
                    auto at = [&](int mesh, float t, float in, float yaw) { float x = k == 0 ? in : k == 2 ? 96 - in : t, z = k == 1 ? in : k == 3 ? 96 - in : t, y = k == 0 ? -PI / 2 : k == 1 ? 0 : k == 2 ? PI / 2 : PI; place(mesh, X + x, .25f, Z + z, y + yaw); };
                    if (hit(.5f)) for (int q = 0; q < 6; q++) if (hit(.75f)) at(P_TREE_C - (hit(.2f) ? 1 : 0), 18 + 12.0f * q, 6.9f, rn() * 6);
                    if (hit(.6f)) at(P_HYDRANT, 14, 6.5f, 0);
                    if (hit(.7f)) at(P_BIN, 16 + 60 * rn(), 6.7f, 0);
                    auto on = [&](int kind, float t, float in, float yaw) { const float x = k == 0 ? in : k == 2 ? 96 - in : t, z = k == 1 ? in : k == 3 ? 96 - in : t, y = k == 0 ? -PI / 2 : k == 1 ? 0 : k == 2 ? PI / 2 : PI; doing(kind, X + x, Z + z, y + yaw); };
                    if (hit(.4f)) { const float t = 22 + 50 * rn(); at(P_BENCH, t, 7.0f, PI); if (hit(.5f)) on(A_SIT, t - .35f, 6.95f, PI); if (hit(.25f)) on(A_SIT, t + .4f, 6.95f, PI); if (hit(.2f)) on(A_PIGEONS, t, 8.6f, 0); }
                    if (hit(.12f)) { at(P_SHELTER, 48, 7.3f, 0); on(A_WAIT, 48, 7.0f, 0); }
                    if (hit(.16f)) on(A_TALK, 20 + 56 * rn(), 8.3f, rn() * 6);
                    if (hit(.05f)) on(A_PIGEONS, 20 + 56 * rn(), 8.4f, 0);
                    if (hit(.07f)) on(A_DOG, 48, 8.4f, 0);
                    if (hit(.05f)) on(A_JOG, 48, 9.0f, 0);
                    if (hit(.02f)) on(A_MUSIC, 30 + 36 * rn(), 9.0f, 0);
                    if (hit(.3f)) at(P_MAILBOX, 20 + 50 * rn(), 6.6f, 0);
                    if (hit(.35f)) for (int q = 0; q < 3; q++) at(P_PLANTER, 34 + 14.0f * q, 9.2f, 0);
                    if (hit(.12f)) { const float t = 30 + 30 * rn(); at(P_CART, t, 7.4f, 0); on(A_VEND, t, 7.4f, 0); }
                    if (layer[j][i] == G_POOR) { if (hit(.45f)) at(P_TRASH, 18 + 60 * rn(), 7.0f, rn() * 6); if (hit(.25f)) at(P_DUMPSTER, 20 + 54 * rn(), 9.2f, 0); if (hit(.12f)) { const float t = 20 + 54 * rn(); at(P_SOFA, t, 8.9f, 0); on(A_SIT, t, 8.8f, 0); } }
                    if (hit(.5f)) door(X + (k == 0 ? 8.5f : k == 2 ? 87.5f : 48), Z + (k == 1 ? 8.5f : k == 3 ? 87.5f : 48));
                }
            }
        for (int j = 0; j < GZ + 2; j++)
            for (int i = 0; i < GX + 2; i++) {
                const int a = i - 1, b = j - 1;
                const bool in = a >= 0 && b >= 0 && a < GX && b < GZ;
                u32 f = in ? layer[b][a] : (u32)G_FIELD;
                if (in) f |= (open(true, a, b) ? 16 : 0) | (open(false, a, b) ? 32 : 0) | (open(true, a + 1, b) ? 64 : 0) | (open(false, a, b + 1) ? 128 : 0);
                else f |= (a == GX && b >= 0 && b < GZ ? 16 : 0) | (b == GZ && a >= 0 && a < GX ? 32 : 0) | (a == -1 && b >= 0 && b < GZ ? 64 : 0) | (b == -1 && a >= 0 && a < GX ? 128 : 0);
                cells[j * (GX + 2) + i] = f;
            }
    }

    // ---- voxels
    static int megaAt(const Look& l, int u, int y, int d) {
        const int P = l.k[LK_MEGAP], t = l.k[LK_MEGA], y_ = y + 4096 * P;
        if (t == 1) { int a = (u + y_) % P, b = (y_ - u) % P; return (a < 12 || b < 12) && d >= 1 && d < 5 ? TRIM : 0; }
        if (t == 2) { int a = u % P, b = y_ % P; return (a < 14 || b < 14) && d < 5 ? TRIM : 0; }
        if (t == 3) return u % P < 2 && d >= 1 && d < 4 ? NEON : 0;
        return 0;
    }
    static int pick(const Look& l, u32 sd, bool street, int col, int row, int face, int rows) {
        const int* k = l.k;
        const u32 h = hs3(col + face * 977, row, sd);
        if (street && row == 0) return k[LK_G0] + (int)(h % (u32)k[LK_GN]);
        if (street && row < k[LK_GROW]) return k[LK_GUP];
        if (row == rows - 1) return k[LK_TOP];
        if (k[LK_BANDN] > 0 && row % k[LK_BANDN] == k[LK_BANDN] - 1) return k[LK_BAND];
        if (k[LK_PIERN] > 0 && col % k[LK_PIERN] == 0) return k[LK_PIER];
        const int p = k[LK_ALTP];
        if (p >= 256 ? (int)(hs3(col + face * 977, 0, sd) & 255) < p - 256 : (int)(h & 255) < p) return k[LK_ALT];
        return k[LK_MID] + col % k[LK_PW] + (row % k[LK_PH]) * k[LK_PW];
    }
    // ---- inside. Every floor of every building that is large enough: a lobby or whatever the floor is used for, and in the middle of it a
    // bank of elevators, at the same place on all floors. Rooms are laid out on the same 4 m tiles as the walls. All this is in box.glsl too
    static int rowsIn(const Mass& m) { return m.inner & 65535; }
    static int shellOf(const Mass& m) { return m.bank >> 31 ? 8 : 12; } // how thick the outside wall is
    static int tallOf(const Mass& m) { return m.bank >> 28 & 7; }
    static int doorOf(const Mass& m, int face) { return (int)(m.door[face >> 1] >> (face & 1) * 16 & 65535) - 1; }
    enum { RK_OPEN, RK_CELLS, RK_FLATS, RK_LOBBY, RK_EMPTY, RK_MACHINES, RK_SERVERS, RK_CANTEEN, RK_GARDEN, RK_SHOP };
    static int roomKind(const Mass& m, int row) {
        const int use = m.inner >> 16 & 7, h = (int)(hs3(row, 7, m.seed) % 16);
        if (m.y0 == 0 && row < tallOf(m)) return use == 2 ? RK_MACHINES : use == 3 ? RK_SHOP : use == 5 ? RK_EMPTY : RK_LOBBY;
        if (use == 0) return h < 6 ? RK_OPEN : h < 12 ? RK_CELLS : h == 12 ? RK_CANTEEN : h == 13 ? RK_SERVERS : h == 14 ? RK_EMPTY : RK_GARDEN;
        if (use == 1) return h < 14 ? RK_FLATS : h == 14 ? RK_GARDEN : RK_EMPTY;
        if (use == 2) return h < 12 ? RK_MACHINES : h < 14 ? RK_OPEN : RK_EMPTY;
        if (use == 3) return row < 3 ? RK_SHOP : h < 5 ? RK_OPEN : h < 10 ? RK_CELLS : h < 13 ? RK_SHOP : RK_CANTEEN;
        return use == 4 && h < 14 ? RK_SERVERS : RK_EMPTY;
    }
    static int furniture(int kind, u32 h) { // what stands on a tile, 0: nothing
        static const u8 F[10][8] = { { 2, 2, 1, 2, 9, 2, 8, 3 }, { 1, 1, 3, 8, 1, 9, 4, 1 }, { 5, 4, 6, 7, 8, 4, 5, 9 }, { 0, 16, 0, 9, 0, 16, 0, 17 }, { 0, 0, 18, 0, 0, 12, 0, 0 }, { 11, 11, 12, 0, 11, 12, 10, 11 }, { 10, 10, 10, 10, 10, 0, 10, 10 }, { 7, 7, 13, 7, 9, 7, 7, 16 }, { 15, 9, 16, 15, 15, 9, 0, 15 }, { 14, 14, 14, 13, 14, 9, 14, 14 } };
        return F[kind][h & 7];
    }
    struct Bank { int x, z, n, f, w, k[4]; }; // f: which way the doors open (0 west, 1 east, 2 north, 3 south), k: the ground around it that stays free, x0 z0 x1 z1
    static Bank bankOf(const Mass& m) {
        Bank b; b.x = m.bank & 4095; b.z = m.bank >> 12 & 4095; b.n = (m.bank >> 24 & 3) + 1; b.f = m.bank >> 26 & 3; b.w = b.n * 14; const bool ax = b.f < 2;
        b.k[0] = b.x - (b.f == 0 ? 14 : 6); b.k[1] = b.z - (b.f == 2 ? 14 : 6); b.k[2] = b.x + (ax ? 14 : b.w) + (b.f == 1 ? 14 : 6); b.k[3] = b.z + (ax ? b.w : 14) + (b.f == 3 ? 14 : 6); return b;
    }
    struct Gate { int m = -1, row = 0, k = 0, gap = 0; } gate; // the one elevator whose door is open right now, by gap voxels to either side
    int cabin(const Mass& m, int row, int a, int b, int v) const { // a: along the doors, b: from the back wall to the front, v: up
        const int k = a / 14, l = a % 14;
        if (v >= 12) return b == 13 ? (v == 12 && l >= 5 && l < 9 ? LIGHT : MARBLE) : v == 12 && b >= 4 && b < 10 && l >= 4 && l < 10 ? LIGHT : STEEL;
        const bool gap = l >= 4 && l < 10 && v < 11;
        if (b == 13) return gap ? AIR : l == 11 && v == 5 ? LIGHT : MARBLE;
        if (b == 12) { if (gap) return gate.gap && &m == &mass[tmax(0, gate.m)] && gate.row == row && gate.k == k && abs(2 * l - 13) < 2 * gate.gap ? AIR : LDOOR; return l == 11 && v >= 4 && v < 8 ? (v & 1 ? STEEL : LIGHT) : STEEL; }
        if (a == 0 || a == bankOf(m).w - 1 || b == 0) return MARBLE;
        if (l < 2 || l >= 12 || b < 2) return v == 4 ? STEEL : b < 2 ? WHITE : WOOD;
        return AIR;
    }
    int inside(const Mass& m, int x, int y, int z) const {
        const int sx = m.x1 - m.x0, sz = m.z1 - m.z0, row = y >> 4, v = y & 15, SH = shellOf(m), tall = tallOf(m); if (row >= rowsIn(m)) return CORE;
        const bool lobby = m.y0 == 0 && row < tall; const Bank B = bankOf(m); const int kind = roomKind(m, row), rx = x - B.x, rz = z - B.z, a = B.f < 2 ? rz : rx, b = B.f == 0 ? 13 - rx : B.f == 1 ? rx : B.f == 2 ? 13 - rz : rz;
        static const u8 FLOOR[10] = { CARPET, CARPET, WOOD, MARBLE, CONC, CONC, GREY, MARBLE, PLANT, WHITE };
        if (v == 0 && !(lobby && row)) return FLOOR[kind];
        if (a >= 0 && a < B.w && b >= 0 && b < 14) return lobby && row ? (int)MARBLE : cabin(m, row, a, b, v);
        const int c = x >> 4, e = z >> 4, u = x & 15, w = z & 15; const bool keep = x >= B.k[0] && z >= B.k[1] && x < B.k[2] && z < B.k[3], mid = x >= 32 && x < sx - 32, midz = z >= 32 && z < sz - 32;
        if (v == 15 && !(lobby && row < tall - 1)) return kind == RK_FLATS ? (u >= 6 && u < 10 && w >= 6 && w < 10 ? LIGHT : CEIL) : kind == RK_EMPTY ? ((c + e) % 3 == 0 && u >= 7 && u < 9 && w >= 7 && w < 9 ? LIGHT : CEIL) : u >= 6 && u < 10 && w >= 3 && w < 13 ? LIGHT : CEIL;
        if (c % 3 == 0 && e % 3 == 0 && u < 3 && w < 3 && mid && midz && !keep) return lobby ? MARBLE : PLASTER;
        if (lobby && row) return AIR;
        const bool parted = (kind == RK_CELLS || kind == RK_FLATS) && sx >= 112; const int q = e % 5; // rooms, two rows of them back to back, and a corridor
        if (parted && mid && !keep) {
            if (w == 0 && (q == 2 || q == 3)) return c % 3 == 1 && u >= 5 && u < 11 && v < 11 ? AIR : PLASTER;
            if (w == 0 && q == 0 && e && (e + 2) * 16 < sz - SH) return PLASTER;
            if (u == 0 && c % 3 == 0 && q != 2) return PLASTER;
        }
        if (v > 12 || c * 16 < SH || e * 16 < SH || c * 16 + 16 > sx - SH || e * 16 + 16 > sz - SH) return AIR;
        if (parted && (q == 2 || c < 2 || (c + 1) * 16 > sx - 32 || (c % 3 == 1 && (q == 1 || q == 3)))) return AIR;
        if (c * 16 < B.k[2] && c * 16 + 16 > B.k[0] && e * 16 < B.k[3] && e * 16 + 16 > B.k[1]) return AIR;
        const u32 h = hs3(c + e * 997, row, m.seed + 9); const int f = furniture(kind, h); if (!f) return AIR;
        int U = h >> 12 & 1 ? w : u, W = h >> 12 & 1 ? u : w; if (h >> 13 & 1) U = 15 - U; if (h >> 14 & 1) W = 15 - W;
        return g_tile[I_DESK - 1 + f].c[v - 1][W][U];
    }
    int vox(const Mass& m, int x, int y, int z) const { // counted from the corner of the mass
        const int sx = m.x1 - m.x0, sy = m.y1 - m.y0, sz = m.z1 - m.z0;
        if (x < 0 || y < 0 || z < 0 || x >= sx || y >= sy || z >= sz) return 0;
        if (m.kind) return WALL;
        const Look& l = looks[m.look];
        const int dx = tmin(x, sx - 1 - x), dz = tmin(z, sz - 1 - z), d = tmin(dx, dz), yr = y - (sy - 12);
        if (m.hole) { const Mass& h = mass[m.hole - 1]; const int X = x + m.x0 - h.x0, Y = y + m.y0 - h.y0, Z = z + m.z0 - h.z0; if (X >= 4 && Z >= 4 && Y >= 0 && X < h.x1 - h.x0 - 4 && Z < h.z1 - h.z0 - 4 && Y < h.y1 - h.y0 - 12) return 0; }
        if (yr >= 0) {
            if (d < 4) return 0;
            if (yr == 0) return ROOF;
            if (d < 6) return yr <= l.k[LK_PARAPET] ? TRIM : 0;
            if (l.k[LK_ROOF] < 0 || d < 14) return 0;
            const int c = x >> 4, e = z >> 4;
            if (tmin(tmin(c * 16, sx - 16 - c * 16), tmin(e * 16, sz - 16 - e * 16)) < 14) return 0;
            const u32 h = hs3(c, e, m.seed + 5);
            if (h % (u32)l.k[LK_ROOFN]) return 0;
            const int t = (h >> 8) % 3 ? l.k[LK_ROOF] : R_BARE + 1 + (int)((h >> 12) % 6);
            return g_tile[t].c[yr][z & 15][x & 15];
        }
        if (rowsIn(m) && d >= shellOf(m)) return inside(m, x, y, z);
        if (d >= 12) return CORE;
        const bool xf = dx <= dz;
        const int u = xf ? z : x, len_ = xf ? sz : sx, face = xf ? (x < sx / 2 ? 0 : 1) : (z < sz / 2 ? 2 : 3);
        if (y < 16) { const int e = u - doorOf(m, face); if (e >= 0 && e < 16 && doorOf(m, face) >= 0) return g_tile[T_ENTRY].c[d][y][e]; }
        if (u < l.k[LK_CORNER] || u >= len_ - l.k[LK_CORNER]) return d >= l.k[LK_CORNERD] ? TRIM : 0;
        if (l.k[LK_MEGA]) { const int q = megaAt(l, u, y, d); if (q) return q; }
        const int t = pick(l, m.seed, m.y0 == 0, u >> 4, y >> 4, face, (sy - 12) >> 4);
        return g_tile[t].c[d][y & 15][u & 15];
    }

    // ---- sway. A building bends like a reed: a slow swing of the whole thing and a quicker one in the shape of an S. Every storey
    // slides a little over the one below, so the voxels stay cubes.
    struct Sway { float ax, az, bx, bz; };
    Sway swayNow(const Bld& b) const {
        if (b.amp <= 0) { Sway s = {}; return s; }
        const float w = 2 * PI / b.period, p = (float)fmod(t * w + b.phase, 2 * PI * 1000), q = (float)fmod(t * w * 3.7 + b.phase, 2 * PI * 1000), g = .8f + .2f * sinf((float)t * .11f + b.phase);
        const float a = b.amp * wind * g, m = a * .16f;
        Sway s = { a * (b.dirx * sinf(p) + .4f * b.dirz * cosf(p) + .25f), a * (b.dirz * sinf(p) - .4f * b.dirx * cosf(p) + .12f), m * b.dirz * sinf(q), m * b.dirx * cosf(q) };
        return s;
    }
    std::vector<Sway> now; // for this frame
    vec3 focus = { 0, 0, 0 }; u32 turn_ = 0; // from where one looks
    void tick(double t_, float w) {
        const bool all = bld.size() < 20000 || now.size() != bld.size() || fabs(t_ - t) > .3 || fabsf(w - wind) > .05f; t = t_; wind = w; now.resize(bld.size()); turn_++;
        for (size_t i = 0; i < bld.size(); i++) { const Bld& b = bld[i]; if (all || b.size || ((i + turn_) & 15) == 0 || (fabsf(b.cx - focus.x) < 900 && fabsf(b.cz - focus.z) < 900)) now[i] = swayNow(b); } // of a hundred thousand houses the far ones take turns
    }
    vec3 off(int b, float y) const { // also in common.glsl
        if (!b || bld[b].amp <= 0) return V(0, 0, 0);
        const float k = clampf(y / bld[b].H, 0, 1.15f), f = k * k * (3 - k) * .5f, g = f * (1 - 1.25f * k) * 4;
        const Sway& s = now[b];
        return V(s.ax * f + s.bx * g, 0, s.az * f + s.bz * g);
    }

    // ---- finding things
    static const int BIN = 32, BM = 768; int BX = 1, BZ = 1; // from -BM on, to beyond the airport
    Field<std::vector<int>> bin; // masses. A tower that swings far is in there as a whole, as minus its number in tower - 1
    std::vector<int> far_; // reach beyond
    struct Tower { int bld; float x0, z0, x1, z1; std::vector<int> all; std::vector<std::vector<int>> lv; }; // lv: what of it there is in every SLAB voxels of height, if it is worth sorting
    static const int SLAB = 512; std::vector<Tower> tower;
    std::vector<u8> sky;   // how open it is: SX x SY x SZ
    static const int SY = 48; static inline int SK = 1, SX = 212, SZ = 272; // every 24 m, or 48 in a giant one
    std::vector<float> top; // of the city, every 8 m
    static inline int HX = 636, HZ = 816;
    static float levelY(int k) { float q = k / (float)(SY - 1); return SKY_H * q * q; }
    float leanAt(const Bld& b, float y) const { const float t_ = clampf(y / b.H, 0, 1.15f); return 6 + b.amp * 14 * tmin(1.f, t_ * t_ * (3 - t_) * .5f + .15f); } // how far it may stick out of where it stands, in the worst wind there is (9.6)

    // ---- who gets rooms, where one walks in, and where the elevators go
    struct Entry { vec3 p; int m, face; }; // p: on the sidewalk in front of it
    std::vector<int> door0; // the entrances of building b are entry[door0[b]] up to door0[b + 1]
    std::vector<Entry> entry; std::vector<std::vector<int>> rooms; // rooms: for every building the masses one can walk around in, the largest first
    int useFor(const Look& l) const {
        static const int H[] = { T_SASH, T_BALC, T_BALC_B, T_BALC_C, T_BAY, T_SHUT, T_GARDEN, T_SCALLOP, T_HOUSE, T_CAPSULE, T_PUNCH, T_ARCH, T_GREENW, T_PANEL, T_TIN, T_PILA }, W[] = { T_FAB, T_FAB_PIPE, T_FAB_DUCT, T_FAB_WIN, T_DOCK, T_PLAIN, T_PIER, T_LOUVER, T_TRUSS };
        const int t = l.k[LK_MID]; if (t == T_DATA) return 4; if (t == T_GARAGE) return 5; if (l.k[LK_G0] == T_MALL || t == T_SHOP) return 3; for (int q : H) if (q == t) return 1; for (int q : W) if (q == t) return 2; return 0;
    }
    static bool meet(const Mass& a, const Mass& b) { return a.x0 < b.x1 && b.x0 < a.x1 && a.z0 < b.z1 && b.z0 < a.z1 && a.y0 < b.y1 - 12 && b.y0 < a.y1 - 12; }
    void doors(Mass& m, int id, std::vector<Entry>& got) const {
        const int sx = m.x1 - m.x0, sz = m.z1 - m.z0, SH = shellOf(m), cn = looks[m.look].k[LK_CORNER];
        for (int f = 0; f < 4; f++) {
            const int L = f < 2 ? sz : sx, mid = ((L - 16) / 2) & ~3;
            for (int n = 0; n < tmax(15, L / 16 + 1); n++) {
                const int u = mid + (n & 1 ? 1 : -1) * ((n + 1) / 2) * 16; if (u + 4 < SH || u + 12 > L - SH || u < cn || u + 16 > L - cn) continue;
                const vec3 o = f == 0 ? V(-1, 0, 0) : f == 1 ? V(1, 0, 0) : f == 2 ? V(0, 0, -1) : V(0, 0, 1), s = f < 2 ? V(0, 0, 1) : V(1, 0, 0); const float c = (u + 8) * VX; const vec3 w = f == 0 ? V(m.x0 * VX, 0, m.z0 * VX + c) : f == 1 ? V(m.x1 * VX, 0, m.z0 * VX + c) : f == 2 ? V(m.x0 * VX + c, 0, m.z0 * VX) : V(m.x0 * VX + c, 0, m.z1 * VX);
                bool ok = true; for (float q : { .3f, 1.0f, 1.7f, 2.4f }) for (float t_ = -.9f; t_ < 1 && ok; t_ += .45f) { const vec3 p = w + o * q + s * t_; ok = solidAt(p + V(0, .1f, 0)) != 0 && !solidAt(p + V(0, .4f, 0)) && !solidAt(p + V(0, 1.1f, 0)) && !solidAt(p + V(0, 1.9f, 0)) && !solidAt(p + V(0, 2.6f, 0)); }
                for (float q : { 1.5f, 3.0f }) { const vec3 p = w + o * q; if (ok) around(p.x, 1, p.z, [&](const Mass& n_) { const int x = ifloor(p.x * 4), z = ifloor(p.z * 4); if (n_.kind == K_WALLS && n_.y0 < 8 && x >= n_.x0 && z >= n_.z0 && x < n_.x1 && z < n_.z1) ok = false; }); }
                for (float t_ : { -1.f, 0.f, 1.f }) for (float q : { .4f, 2.0f, 3.4f }) { const vec3 p = w - o * q + s * t_; if (ok) around(p.x, 1, p.z, [&](const Mass& n_) { const int x = ifloor(p.x * 4), z = ifloor(p.z * 4); if (n_.kind == K_SOLID && n_.y0 < 10 && n_.y1 > 2 && x >= n_.x0 && z >= n_.z0 && x < n_.x1 && z < n_.z1) ok = false; }); } // nor onto the back of a glass lift, or the shop window of the neighbors
                if (!ok) continue; Entry e = { w + o * 1.4f + V(0, .25f, 0), id, f }; got.push_back(e); m.door[f >> 1] |= (u32)(u + 1) << (f & 1) * 16; break;
            }
        }
    }
    bool elevators(Mass& m, int tall, std::vector<Entry>& got) const { // no door may open onto the back of them
        const int sx = m.x1 - m.x0, sz = m.z1 - m.z0, SH = shellOf(m), ix = sx - 2 * SH, iz = sz - 2 * SH;
        auto set = [&](int x, int z, int n, int f) { m.bank = (m.bank & 1u << 31) | (u32)x | (u32)z << 12 | (u32)(n - 1) << 24 | (u32)f << 26 | (u32)tall << 28; };
        if (tmin(ix, iz) >= 48) { int f = iz >= ix ? 3 : 1; for (int q : { 3, 2, 1, 0 }) if (doorOf(m, q) >= 0) f = q; const int n = tmax(1, tmin(4, (f < 2 ? iz : ix) / 34)), w = n * 14; if (f < 2) set((sx - 14) / 2, (sz - w) / 2, n, f); else set((sx - w) / 2, (sz - 14) / 2, n, f); return true; }
        for (int pass = 0; pass < 2; pass++) for (int f = 0; f < 4; f++) { // with its back to wall f
            const int deep = f < 2 ? ix : iz, along = f < 2 ? iz : ix; if (deep < 24 || along < 14) continue; if (!pass && doorOf(m, f ^ 1) < 0 && m.y0 == 0) continue;
            for (int k = 0; k < 3; k++) {
                const int a = SH + (k == 0 ? (along - 14) / 2 : k == 1 ? 0 : along - 14); bool ok = true;
                for (int g = 0; g < 4 && ok; g++) { const int d = doorOf(m, g); if (d < 0 || g == (f ^ 1)) continue; if (g == f) ok = d + 14 <= a || d + 2 >= a + 14; else { const int lo = f & 1 ? (f < 2 ? sx : sz) - SH - 18 : SH, hi = lo + 18; const bool near_ = (g & 1) ? (f < 2 ? sz : sx) - SH - (a + 14) < 7 : a - SH < 7; ok = !near_ || d + 14 <= lo || d + 2 >= hi; } }
                if (!ok) continue; const int b = f & 1 ? (f < 2 ? sx : sz) - SH - 14 : SH; if (f < 2) set(b, a, 1, f ^ 1); else set(a, b, 1, f ^ 1); return true;
            }
        }
        for (size_t k = 0; k < got.size() && got.size() > 1; k++) { std::vector<Entry> less = got; const int f = got[k].face; less.erase(less.begin() + k); const u32 was = m.door[f >> 1]; m.door[f >> 1] &= f & 1 ? 65535u : ~65535u; if (elevators(m, tall, less)) { got = less; return true; } m.door[f >> 1] = was; }
        return false;
    }
    void interiors() {
        entry.clear(); rooms.assign(bld.size(), std::vector<int>()); gate = Gate(); now.assign(bld.size(), Sway()); std::vector<std::vector<int>> of(bld.size());
        for (size_t i = 0; i < mass.size(); i++) if (mass[i].kind == K_WALLS && (mass[i].bld || mass[i].y0 == 0)) of[mass[i].bld].push_back((int)i);
        auto size = [&](int i) { const Mass& m = mass[i]; return (float)(m.x1 - m.x0) * (m.y1 - m.y0) * (m.z1 - m.z0); };
        Field<std::vector<int>> lot; lot.make(GX + 40, GZ + 40); // the low houses, of which there are thousands, by the block they stand on
        auto cover = [&](const Mass& m, auto f) { auto at = [](int v, int n) { return tmax(0, tmin(n + 39, ifloor(v / (float)(CELL * 4)) + 20)); }; for (int j = at(m.z0, GZ); j <= at(m.z1, GZ); j++) for (int i = at(m.x0, GX); i <= at(m.x1, GX); i++) f(lot[j][i]); };
        auto note = [&](const Mass& m, int k) { cover(m, [&](std::vector<int>& c) { c.push_back(k); }); };
        door0.assign(bld.size() + 1, 0);
        for (size_t b = 0; b < of.size(); b++) {
            door0[b] = (int)entry.size(); std::vector<int>& l = of[b]; std::stable_sort(l.begin(), l.end(), [&](int p, int q) { return size(p) > size(q); }); std::vector<int>& in = rooms[b];
            for (int i : l) {
                Mass& m = mass[i]; const int w = tmin(m.x1 - m.x0, m.z1 - m.z0), d = tmax(m.x1 - m.x0, m.z1 - m.z0), sh = w < 64 ? 8 : 12, rows = (m.y1 - m.y0 - 12) >> 4; bool ok = w - 2 * sh >= 16 && d - 2 * sh >= 24 && rows > 0;
                if (b) { for (int h : in) if (meet(m, mass[h])) { ok = false; m.hole = h + 1; break; } }
                else { int first = 1 << 30; cover(m, [&](std::vector<int>& c) { for (int q : c) if (q < first && meet(m, mass[in[q]])) first = q; }); if (first < 1 << 30) ok = false, m.hole = in[first] + 1; }
                if (!ok) continue; const Look& k = looks[m.look]; std::vector<Entry> got; m.bank = sh == 8 ? 1u << 31 : 0; if (m.y0 == 0) doors(m, i, got);
                if ((!b && got.empty()) || !elevators(m, m.y0 ? 1 : k.k[LK_G0] == T_LOBBY ? tmax(1, tmin(tmin(4, k.k[LK_GROW]), rows - 1)) : 1, got)) { m.door[0] = m.door[1] = m.bank = 0; continue; }
                m.inner = tmin(rows, 65535) | (u32)useFor(k) << 16; in.push_back(i); if (!b) note(m, (int)in.size() - 1); for (const Entry& e : got) entry.push_back(e);
            }
        }
        door0[bld.size()] = (int)entry.size();
    }
    // which buildings are near a place
    Field<std::vector<int>> here; std::vector<int> bigs; // by the block; and all the large ones that sway
    static int blockOf(float v, int n) { return tmax(0, tmin(n - 1, ifloor(v / CELL))); }
    template <class F> void homes(vec3 p, float R, F f) const { // those within R of p, sideways, each of them once
        const int a0 = blockOf(p.x - R, GX), a1 = blockOf(p.x + R, GX), b0 = blockOf(p.z - R, GZ), b1 = blockOf(p.z + R, GZ);
        for (int j = b0; j <= b1; j++) for (int i = a0; i <= a1; i++) for (int k : here[j][i]) { const Bld& b = bld[k]; if (i != tmax(a0, blockOf(b.cx - b.hx, GX)) || j != tmax(b0, blockOf(b.cz - b.hz, GZ)) || fabsf(p.x - b.cx) > b.hx + R || fabsf(p.z - b.cz) > b.hz + R) continue; f(k); }
    }
    void census() {
        here.make(GX, GZ); bigs.clear(); for (size_t k = 1; k < bld.size(); k++) { const Bld& b = bld[k]; if (b.size && b.amp > 0) bigs.push_back((int)k); for (int j = blockOf(b.cz - b.hz, GZ); j <= blockOf(b.cz + b.hz, GZ); j++) for (int i = blockOf(b.cx - b.hx, GX); i <= blockOf(b.cx + b.hx, GX); i++) here[j][i].push_back((int)k); }
    }
    int indoors(vec3 p) const { // the mass one is inside of, 0: none
        int r = 0; around(p.x, p.y, p.z, [&](const Mass& m) { if (r || !rowsIn(m)) return; const float y = p.y * 4 - m.y0; if (y < 0 || y >= rowsIn(m) * 16) return; const vec3 q = (p - off(m.bld, p.y)) * 4; const float s = (float)shellOf(m); if (q.x >= m.x0 + s && q.z >= m.z0 + s && q.x < m.x1 - s && q.z < m.z1 - s) r = (int)(&m - &mass[0]); }); return r;
    }
    vec3 bankAt(int i, float a, float b, int row) const { // a place counted from its elevators, as in cabin(), in the world. Without the sway
        const Mass& m = mass[i]; const Bank B = bankOf(m); const float x = B.f == 0 ? 14 - b : B.f == 1 ? b : a, z = B.f == 2 ? 14 - b : B.f == 3 ? b : a; return V((m.x0 + B.x + x) * VX, (m.y0 + row * 16 + 1) * VX, (m.z0 + B.z + z) * VX);
    }
    void bankFrom(int i, vec3 p, float& a, float& b) const { const Mass& m = mass[i]; const Bank B = bankOf(m); p -= off(m.bld, p.y); const float x = p.x * 4 - m.x0 - B.x, z = p.z * 4 - m.z0 - B.z; a = B.f < 2 ? z : x; b = B.f == 0 ? 14 - x : B.f == 1 ? x : B.f == 2 ? 14 - z : z; }
    static float faceYaw(int f) { return f == 0 ? -PI / 2 : f == 1 ? PI / 2 : f == 2 ? 0 : PI; }
    // the first thing in the way, to the voxel
    mutable std::vector<u32> mark, seen; mutable u32 marks = 0;
    bool ray(vec3 p, vec3 d, float most, vec3& hit_, int* who = 0, vec3* side = 0) const {
        if (mark.size() != mass.size() || seen.size() != tower.size()) mark.assign(mass.size(), 0), seen.assign(tower.size(), 0), marks = 0; marks++; bool any = false; float best = most;
        if (d.y < 0 && -p.y / d.y < best) { best = tmax(0.f, -p.y / d.y); any = true; if (who) *who = 0; if (side) *side = UP; }
        const vec3 e = p + d * most; const int a0 = tmax(0, ifloor((tmin(p.x, e.x) + BM) / BIN)), a1 = tmin(BX - 1, ifloor((tmax(p.x, e.x) + BM) / BIN)), b0 = tmax(0, ifloor((tmin(p.z, e.z) + BM) / BIN)), b1 = tmin(BZ - 1, ifloor((tmax(p.z, e.z) + BM) / BIN));
        const float ylo = tmin(p.y, e.y), yhi = tmax(p.y, e.y);
        auto test = [&](int i) {
            if (mark[i] == marks) return; mark[i] = marks; if (mass[i].y0 * VX > yhi || mass[i].y1 * VX < ylo) return; const Mass& m = mass[i]; const float lean = m.bld ? bld[m.bld].amp * wind * 1.8f + .1f : .1f; float t0 = 0, t1 = best;
            const float lo[3] = { m.x0 * VX - lean, m.y0 * VX, m.z0 * VX - lean }, hi[3] = { m.x1 * VX + lean, m.y1 * VX, m.z1 * VX + lean };
            for (int k = 0; k < 3; k++) { const float s = (&d.x)[k], o = (&p.x)[k]; if (fabsf(s) < 1e-6f) { if (o < lo[k] || o > hi[k]) t1 = -1; continue; } float u = (lo[k] - o) / s, v = (hi[k] - o) / s; if (u > v) std::swap(u, v); t0 = tmax(t0, u); t1 = tmin(t1, v); }
            int was[3] = { 0, 0, 0 }; bool have = false;
            for (float t_ = t0; t_ < t1; t_ += .12f) { const vec3 s = p + d * t_, o = off(m.bld, s.y); const int c[3] = { ifloor((s.x - o.x) * 4) - m.x0, ifloor(s.y * 4) - m.y0, ifloor((s.z - o.z) * 4) - m.z0 }; if (vox(m, c[0], c[1], c[2])) { best = t_; any = true; if (who) *who = m.bld; if (side) { int ax = 0; if (have) { ax = c[0] != was[0] ? 0 : c[2] != was[2] ? 2 : 1; } else ax = fabsf(d.x) > fabsf(d.z) ? 0 : 2; *side = ax == 0 ? V(d.x > 0 ? -1.f : 1.f, 0, 0) : ax == 1 ? V(0, d.y > 0 ? -1.f : 1.f, 0) : V(0, 0, d.z > 0 ? -1.f : 1.f); } break; } was[0] = c[0]; was[1] = c[1]; was[2] = c[2]; have = true; }
        };
        for (int b = b0; b <= b1; b++) for (int a = a0; a <= a1; a++) for (int i : bin[b][a]) {
            if (i >= 0) { test(i); continue; } const Tower& w = tower[-i - 1]; if (seen[-i - 1] == marks) continue; seen[-i - 1] = marks;
            if (w.lv.empty()) for (int k : w.all) test(k); else for (int s = tmax(0, ifloor(ylo * 4 / SLAB)); s <= tmin((int)w.lv.size() - 1, ifloor(yhi * 4 / SLAB)); s++) for (int k : w.lv[s]) test(k);
        }
        hit_ = p + d * best; return any;
    }

    void landings(const std::vector<std::vector<int>>& own_) { // nothing may stand on a roof where people get out of a glass lift: roll its furniture again until the way is free
        struct Free { int m; float x0, x1, z0, z1; }; std::vector<Free> way;
        for (const Lift& l : lift) for (size_t k = l.stop[0] > 1 ? 0 : 1; k < l.stop.size(); k++) {
            const float a = l.z - l.dir * 11.5f, b = l.z + (k ? 0 : l.dir * 7.5f), y = l.stop[k] - (k ? 1.25f : 0.f); Free f = { 0, l.x - 1.8f, l.x + 1.8f, tmin(a, b), tmax(a, b) };
            for (int i : own_[l.bld]) { const Mass& m = mass[i]; if (m.kind != K_WALLS || fabsf(m.y1 * VX - 2.75f - y) > .8f || m.x0 * VX > f.x1 || m.x1 * VX < f.x0 || m.z0 * VX > f.z1 || m.z1 * VX < f.z0) continue; f.m = i; way.push_back(f); }
        }
        std::vector<std::vector<int>> on(way.size()); { std::vector<int> ord(way.size()); for (size_t k = 0; k < ord.size(); k++) ord[k] = (int)k; std::stable_sort(ord.begin(), ord.end(), [&](int a, int b) { return way[a].m < way[b].m; }); for (size_t a = 0, b; a < ord.size(); a = b) { for (b = a; b < ord.size() && way[ord[b]].m == way[ord[a]].m;) b++; for (size_t k = a; k < b; k++) on[ord[k]].assign(ord.begin() + a, ord.begin() + b); } } // the others on the same roof
        for (size_t w_ = 0; w_ < way.size(); w_++) { const Free& w = way[w_]; Mass& m = mass[w.m]; const int n = tmax(1, (int)looks[m.look].k[LK_ROOFN]);
            for (int t_ = 0; t_ < 400; t_++) {
                bool ok = true; for (int f_ : on[w_]) { const Free& f = way[f_]; for (int e = tmax(0, (ifloor(f.z0 * 4) - m.z0) >> 4); e <= (ifloor(f.z1 * 4) - m.z0) >> 4 && ok; e++) for (int c = tmax(0, (ifloor(f.x0 * 4) - m.x0) >> 4); c <= (ifloor(f.x1 * 4) - m.x0) >> 4 && ok; c++) ok = hs3(c, e, m.seed + 5) % n != 0; }
                if (ok) break; m.seed = hs3(m.seed, t_, 21);
            } }
    }
    void finish() {
        { std::vector<std::vector<int>> of(bld.size()); for (size_t i = 0; i < mass.size(); i++) if (mass[i].bld) of[mass[i].bld].push_back((int)i); landings(of); }
        BX = (GX * CELL + BM + 2432) / BIN; BZ = (GZ * CELL + BM + 2432) / BIN; bin.make(BX, BZ); far_.clear(); tower.clear(); std::vector<int> isTower(bld.size(), -1);
        for (size_t i = 1; i < bld.size(); i++) if (bld[i].amp > 2) { isTower[i] = (int)tower.size(); Tower w; w.bld = (int)i; w.x0 = w.z0 = 1e9f; w.x1 = w.z1 = -1e9f; tower.push_back(w); }
        float high_ = 0; for (const Mass& m : mass) high_ = tmax(high_, m.y1 * VX); SKY_H = tmax(5600.f, high_ * 1.03f + 100); TOP_H = tmax(5300.f, high_);
        const float cutAt = 8000; size_t want_ = 0; int thick = 1; // cut at every 64 m, or less often where that would be too many
        auto slabOf = [&](const Mass& m) { return m.bld && bld[m.bld].amp > 0 ? 256 * thick * tmax(1, (int)ceilf(bld[m.bld].H / cutAt)) : 0; };
        for (;; thick *= 2) { want_ = 0; for (const Mass& m : mass) { const int s = slabOf(m); want_ += s ? (m.y1 - m.y0) / s + 1 : 1; } if (want_ < 3600000 || thick >= 16) break; }
        box.reserve(want_ + 1000);
        std::vector<int> from; // which mass a box is a piece of
        for (size_t i = 0; i < mass.size(); i++) {
            const Mass& m = mass[i];
            if (m.kind == K_EARTH) { box.push_back({ m.x0, m.y0, m.z0, m.x1 - m.x0, m.y1 - m.y0, m.z1 - m.z0, m.y0, m.y1 - m.y0, m.look, m.bld, m.kind, m.seed }); from.push_back((int)i); continue; }
            if (isTower[m.bld] >= 0) { Tower& w = tower[isTower[m.bld]]; w.x0 = tmin(w.x0, m.x0 * VX); w.z0 = tmin(w.z0, m.z0 * VX); w.x1 = tmax(w.x1, m.x1 * VX); w.z1 = tmax(w.z1, m.z1 * VX); w.all.push_back((int)i); }
            const float lean = m.bld ? leanAt(bld[m.bld], m.y1 * VX) : 1.0f;
            if (isTower[m.bld] < 0) { const int a = tmax(0, ifloor((m.x0 * VX - lean + BM) / BIN)), b = tmin(BX - 1, ifloor((m.x1 * VX + lean + BM) / BIN)), c = tmax(0, ifloor((m.z0 * VX - lean + BM) / BIN)), d = tmin(BZ - 1, ifloor((m.z1 * VX + lean + BM) / BIN));
            for (int z = c; z <= d; z++) for (int x = a; x <= b; x++) bin[z][x].push_back((int)i); }
            if (m.x0 < -BM * 4 || m.z0 < -BM * 4 || m.x1 > (BX * BIN - BM) * 4 || m.z1 > (BZ * BIN - BM) * 4) far_.push_back((int)i);
            const Bld& own_ = bld[m.bld]; const int w_ = m.x1 - m.x0, d_ = m.z1 - m.z0; // window cleaners hang on the flat sides of large ones
            if (m.kind == K_WALLS && (own_.size == 5 || (own_.size && own_.size < 4)) && tmin(w_, d_) >= 96 && m.y1 - m.y0 > 400 && hs3((u32)i, 3, seed) % 5 < 2) { const int f = hs3((u32)i, 4, seed) & 3; const float k = .2f + .6f * hf((u32)i, 5, seed); Gondola g = { (int)m.bld, f == 0 ? m.x0 * VX : f == 1 ? m.x1 * VX : lerpf(m.x0 * VX, m.x1 * VX, k), f == 2 ? m.z0 * VX : f == 3 ? m.z1 * VX : lerpf(m.z0 * VX, m.z1 * VX, k), m.y0 * VX, m.y1 * VX - 3, f }; gondola.push_back(g); }
            const int cut_ = slabOf(m);
            for (int y = m.y0; y < m.y1;) {
                int e = tmin(m.y1, cut_ ? ((y + cut_) / cut_) * cut_ : m.y1);
                if (m.y1 - e < 16) e = m.y1;
                box.push_back({ m.x0, y, m.z0, m.x1 - m.x0, e - y, m.z1 - m.z0, m.y0, m.y1 - m.y0, m.look, m.bld, m.kind, m.seed }); from.push_back((int)i);
                y = e;
            }
        }
        for (size_t k = 0; k < tower.size(); k++) {
            Tower& w = tower[k]; const float r = leanAt(bld[w.bld], 1e9f); const int a = tmax(0, ifloor((w.x0 - r + BM) / BIN)), b = tmin(BX - 1, ifloor((w.x1 + r + BM) / BIN)), c = tmax(0, ifloor((w.z0 - r + BM) / BIN)), d = tmin(BZ - 1, ifloor((w.z1 + r + BM) / BIN));
            for (int z = c; z <= d; z++) for (int x = a; x <= b; x++) bin[z][x].push_back(-(int)k - 1);
            if (w.all.size() > 6) for (int i : w.all) { const Mass& m = mass[i]; const int s0 = tmax(0, m.y0 / SLAB), s1 = tmax(0, (m.y1 - 1) / SLAB); if ((int)w.lv.size() <= s1) w.lv.resize(s1 + 1); for (int s = s0; s <= s1; s++) w.lv[s].push_back(i); }
        }
        interiors(); census();
        { std::vector<u32> first(mass.size(), 0); for (size_t k = box.size(); k-- > 0;) first[from[k]] = (u32)k + 1; for (size_t k = 0; k < box.size(); k++) { const Mass& m = mass[from[k]]; Box& b = box[k]; b.inner = m.inner; b.bank = m.bank; b.door[0] = m.door[0]; b.door[1] = m.door[1]; b.hole = m.hole ? first[m.hole - 1] : 0; } }
        // how much of the sky one sees from everywhere, against blocks of 16 m
        const int ny = 360, nx = GX * 6 / SK, nz = GZ * 6 / SK; const float U = 16.f * SK, VY = tmax(16.f, ceilf(high_ / 350)); // giant cities: of larger ones, and high ones: of higher ones
        std::vector<u8> full((size_t)nx * ny * nz, 0);
        top.assign((size_t)HX * HZ, 0);
        for (const Mass& m : mass) {
            if (m.kind == K_EARTH || m.kind == K_SLAB) continue;
            const bool hangs = !m.bld && m.y0 > 20 * 4; // roads up in the air are no reason to think everything below them is wall
            const float x0 = m.x0 * VX, x1 = m.x1 * VX, z0 = m.z0 * VX, z1 = m.z1 * VX, y0 = m.y0 * VX, y1 = m.y1 * VX;
            if (!hangs) for (int z = tmax(0, ifloor(z0 / 8 + .5f)); z < tmin(HZ, ifloor(z1 / 8 + .5f)); z++) for (int x = tmax(0, ifloor(x0 / 8 + .5f)); x < tmin(HX, ifloor(x1 / 8 + .5f)); x++) top[z * HX + x] = tmax(top[z * HX + x], y1);
            for (int z = tmax(0, ifloor(z0 / U + .5f)); z < tmin(nz, ifloor(z1 / U + .5f)); z++) for (int y = tmax(0, ifloor(y0 / VY + .5f)); y < tmin(ny, ifloor(y1 / VY + .5f)); y++) for (int x = tmax(0, ifloor(x0 / U + .5f)); x < tmin(nx, ifloor(x1 / U + .5f)); x++) full[((size_t)z * ny + y) * nx + x] = 1;
        }
        sky.assign((size_t)SX * SY * SZ, 255);
        spread(SZ, [&](int k) {
            for (int j = 0; j < SY; j++)
                for (int i = 0; i < SX; i++) {
                    const vec3 p = V((i + .5f) * 24 * SK, levelY(j) + 3, (k + .5f) * 24 * SK);
                    float sum = 0, all = 0;
                    for (int q = 0; q < 24; q++) {
                        const float e = (q % 3 + .5f) / 3, a = (q / 3 + (q % 3) * .33f) * 2 * PI / 8, y = .12f + .86f * e, c = sqrtf(1 - y * y);
                        const vec3 d = V(cosf(a) * c, y, sinf(a) * c);
                        bool shut = false;
                        for (float t_ = 6, st = 8; t_ < 3000 && !shut; t_ += st, st *= 1.06f) {
                            const vec3 s = p + d * t_;
                            const int x = ifloor(s.x / U), y_ = ifloor(s.y / VY), z = ifloor(s.z / U);
                            if (x < 0 || z < 0 || x >= nx || z >= nz || y_ >= ny) break;
                            if (t_ < 24 * SK && full[((size_t)z * ny + tmin(ny - 1, ifloor(p.y / VY))) * nx + x] && full[((size_t)ifloor(p.z / U) * ny + tmin(ny - 1, ifloor(p.y / VY))) * nx + ifloor(p.x / U)]) continue; // the point itself is inside
                            shut = full[((size_t)z * ny + y_) * nx + x] != 0;
                        }
                        all += y; if (!shut) sum += y;
                    }
                    sky[((size_t)k * SY + j) * SX + i] = (u8)(sum / all * 255);
                }
        });
    }
    template <class F> void around(float x, float y, float z, F f) const { // every mass that may be there. Of the big towers only what is at that height
        const int a = ifloor((x + BM) / BIN), b = ifloor((z + BM) / BIN);
        if (a < 0 || b < 0 || a >= BX || b >= BZ) { for (int i : far_) f(mass[i]); return; }
        for (int i : bin[b][a]) {
            if (i >= 0) { f(mass[i]); continue; } const Tower& w = tower[-i - 1]; const float r = leanAt(bld[w.bld], y); if (x < w.x0 - r || z < w.z0 - r || x > w.x1 + r || z > w.z1 + r) continue;
            if (w.lv.empty()) { for (int k : w.all) f(mass[k]); } else { const int s = tmax(0, ifloor(y * 4)) / SLAB; if (s < (int)w.lv.size()) for (int k : w.lv[s]) f(mass[k]); }
        }
    }
    int solidAt(vec3 p, int* who = 0) const { // the building it belongs to in who
        if (p.y < 0) { if (who) *who = 0; return WALL; }
        int r = 0;
        around(p.x, p.y, p.z, [&](const Mass& m) {
            if (r || p.y < m.y0 * VX || p.y >= m.y1 * VX) return;
            const vec3 o = off(m.bld, p.y);
            const int q = vox(m, ifloor((p.x - o.x) * 4) - m.x0, ifloor(p.y * 4) - m.y0, ifloor((p.z - o.z) * 4) - m.z0);
            if (q) { r = q; if (who) *who = m.bld; }
        });
        return r;
    }
    float floorAt(float x, float z, float from, float most, int* who = 0) const { // the highest floor below from. -1e9: none within reach
        for (int y = ifloor(from * 4); y >= ifloor((from - most) * 4); y--) if (solidAt(V(x, (y + .5f) * VX, z), who)) return (y + 1) * VX;
        return -1e9f;
    }
    bool clearAbove(vec3 p, float h) const { for (float y = p.y; y < p.y + h; y += 3) if (solidAt(V(p.x, y, p.z))) return false; return true; }
    int nearBig(vec3 p, float reach) const { // which of the large buildings is this next to, or on
        int best = 0; float bd = reach;
        for (int i : bigs) { const Bld& b = bld[i]; float dx = tmax(0.0f, fabsf(p.x - b.cx) - b.hx), dz = tmax(0.0f, fabsf(p.z - b.cz) - b.hz), dy = tmax(0.0f, p.y - b.H - 30), d = sqrtf(dx * dx + dz * dz + dy * dy); if (d < bd) bd = d, best = i; }
        return best;
    }
};
