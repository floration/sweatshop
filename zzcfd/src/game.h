// game.h - you, the doors, the thing that lives in the gaps between them, and every puzzle.
#pragma once
#include "render.h"
#include "audio.h"
#include "font_jamb.h"
#include <algorithm>

struct Input { bool key[256], hit[256]; float mdx, mdy; bool lhit, rhit; int wheel; };
struct Cam { vec3 pos, r, u, f; float tx, ty, zn, zf; };
enum { K_BRASS, K_BONE, K_GLASS };
static const char* KNOBN[3] = { "BRASS", "BONE", "GLASS" };
static const u32 KNOBC[3] = { rgba(0.45f, 0.29f, 0.08f), rgba(0.46f, 0.41f, 0.31f), rgba(0.20f, 0.36f, 0.44f) };
static const int SOCK[3] = { D_HH_S, D_KIT_P, D_LA_S }, KDEST[3] = { D_LA_BR, D_G1_D, D_DO_E };
static const char* DIAL = "ACDFHKXZ"; static const char* CODE = "ZZCFD";

struct Save { int ver; int knob[3]; bool hinge[3], placed[3], hall, ward, cellar, dollOut, land, codeOk; int letters, count, bits, taken, endings; int dial[5]; int room; vec3 pos; float yaw; u32 notes; };
struct Note { int room; vec3 p; int dir; const char* text; };   // dir 4: lying flat
struct Chalk { int room; vec3 p; int dir; float px; const char* text; u32 col; int type; };
struct Shade { bool on; int room; vec3 p, home; float yaw, seen, unseen, moved; int mode; };   // mode 0 stands somewhere, 1 came in through a door, 2 belongs to the Under
enum ActK { A_NONE, A_DOOR, A_NOTE, A_KNOB, A_HINGE, A_STRING, A_DIAL, A_TINY, A_BED, A_ENDDOOR };
struct Act { int kind, id; vec3 p; float r; char prompt[64]; };
enum { ANOM_N = 15 };

struct Game {
    World w; Audio* au = 0; Save s; Input in; std::vector<Note> notes; std::vector<Chalk> chalks; char savePath[600] = "";
    vec3 pos, vel; float yaw = 0, pitch = 0, bob = 0, stepD = 0, landT = 0; int room = R_BED; bool ground = false, lantern = true; float lampF = 1; vec3 entry; float entryYaw = 0; float time = 0;
    Shade sh[7]; float fear = 0, heartT = 0, draft = 0, selfT = 90, groanT = 20, dollTick = 0; int ajarN = 0; bool draftSaid = false;
    int anom = 0, lastAnom[6] = {}, backs = 0, passes = 0; int ajarU = 0; float takenT = -1, fallT = -1, fade = 1, nameT = 0; const char* nameS = ""; int noteOpen = -1; int sel = 0; Act act; float thoughtT = 0; int ending = 0; float endT = 0;
    std::string msg; float msgT = 0; float sens = 1; bool god = false; int tele = 0;

    // ================================================================ set up
    void place(int r, float x, float y, float z, int dir, const char* t) { Note n = { r, w.at(r, x, y, z), dir, t }; notes.push_back(n); }
    void chalk(int r, float x, float y, float z, int dir, float px, const char* t, u32 c, int type = INK) { Chalk k = { r, w.at(r, x, y, z), dir, px, t, c, type }; chalks.push_back(k); }
    void init(Audio* a) {
        au = a; w.build(); const u32 WH = rgba(0.42f, 0.41f, 0.38f), RD = rgba(0.32f, 0.03f, 0.02f), PALE = rgba(0.45f, 0.75f, 0.85f);
        // -- things written down
        place(R_BED, 3.5f, 1.72f, 1.55f, 4, "3:33. I counted the doors again. There were five when I bought this house.\n\nClose them behind you. All of them. Something gets in through the gaps.");
        place(R_KIT, 5.7f, 1.84f, 4.6f, 4, "A brass doorknob was on the table this morning. I have never owned a brass doorknob. It is warm.\n\nA door goes where its knob says it goes.");
        place(R_LAND, 29.5f, 33.5f, 19.02f, 2, "THE LAST DOOR WANTS THREE HINGES.\n\nOne is past the hall that repeats.\nOne is past the dark that holds you up.\nOne it keeps for itself.");
        place(R_LAND, 28.5f, 32.6f, 35.98f, 0, "It lives in the gaps. If you leave doors open, it comes in.\n\nIt only walks while you are looking at it. So don't.\n\nAnd don't be afraid of the edge. Falling is only another door.");
        place(R_LOOP, 1.02f, 2.6f, 6.45f, 1, "If the hall is just as you first saw it, GO ON.\n\nIf anything at all has changed, TURN BACK.\n\nBe right four times in a row.");
        place(R_NARROW, 1.02f, 2.6f, 1.5f, 1, "It is standing in the middle. It isn't there unless you see it.\n\nKeep your eyes on your feet.");
        place(R_G1, 2.0f, 16.7f, 1.02f, 2, "Pale things stand in the dark.\nRed things stand in the light.\n\nF is your lantern.");
        place(R_G3, 2.0f, 16.7f, 1.02f, 2, "Let go of the light while there is nothing under you.");
        place(R_DOLL, 9.0f, 2.6f, 1.02f, 2, "I built the little rooms from memory. The gates move when you pull the strings. Three strings out here, two inside.\n\nWhatever you do to the small one happens to the big one.");
        place(R_CELLAR, 22.0f, 2.6f, 2.02f, 2, "It keeps the third hinge where it keeps everyone. You can't find the way there. You have to be brought.\n\nSo look at it.");
        place(R_UNDER, 49.9f, 7.03f, 46.0f, 4, "Every door down here is shut.\n\nAlmost every door.");
        place(R_L1, 2.0f, 16.7f, 1.02f, 2, "None of the doors past here will move while the one behind you is open.");
        place(R_LAND, 39.98f, 24.0f, 36.5f, 3, "FIVE LETTERS.\nI hid them where it doesn't look. Every one has its number.");
        // -- things written on walls
        chalk(R_HH, 1.02f, 2.9f, 6.75f, 1, 0.028f, "NO KNOB. GOOD.", WH); chalk(R_KIT, 8.98f, 3.6f, 2.0f, 3, 0.022f, "GLASS GOES IN THE KITCHEN", WH); chalk(R_HH, 3.98f, 3.6f, 6.9f, 3, 0.03f, "NOT YET", RD);
        chalk(R_BED, 1.02f, 2.9f, 3.2f, 1, 0.07f, "I  Z", PALE, GLOWC); chalk(R_NARROW, 25.2f, 2.7f, 1.02f, 2, 0.022f, "TURN BACK THREE TIMES", WH); chalk(R_NARROW, 25.2f, 2.4f, 1.02f, 2, 0.022f, "TO SEE WHAT IT HIDES", WH);
        chalk(R_LOOP, 13.2f, 3.6f, 4.02f, 2, 0.09f, "II  Z", PALE); { int x = w.g2letter[0], z = w.g2letter[1], d = 0; for (int k = 0; k < 4; k++) if (w.g2[z - (int)dirN(k).z][x - (int)dirN(k).x] == '#') d = k; vec3 n = dirN(d), r = dirN(d + 1); vec3 c = V(x + 0.5f, 2.2f, z + 0.5f) - n * 0.48f + r * 0.37f; chalk(R_G2, c.x, c.y, c.z, d, 0.030f, "III C", WH); }
        chalk(R_EYE, 2.0f, 3.4f, 1.02f, 2, 0.08f, "IV  F", WH); chalk(R_BEHIND, 3.5f, 2.9f, 1.02f, 2, 0.08f, "V  D", WH); chalk(R_UNHOUSE, 1.02f, 2.4f, 6.2f, 1, 0.03f, "YOU LIVE HERE TOO", RD); chalk(R_L2, 10.0f, 3.3f, 1.02f, 2, 0.035f, "EYES ON YOUR FEET", RD);
        chalk(R_FBED, 1.02f, 2.9f, 4.2f, 1, 0.03f, "3:33", RD);
        memset(&in, 0, sizeof in); fresh();
    }
    void fresh() {
        int e = s.ver == 7 ? s.endings : 0; memset(&s, 0, sizeof s); s.ver = 7; s.endings = e; for (int i = 0; i < 3; i++) s.knob[i] = -2; s.room = R_BED; s.pos = w.at(R_BED, 4.5f, 1.01f, 4.2f); s.yaw = 0.5f; apply();
    }
    void apply() {
        for (int i = 0; i < D_N; i++) { Door& d = w.doors[i]; if (!d.arch) { d.open = 0; d.want = false; } } relink(); w.doors[D_LO_N].hidden = !s.hall; w.carve(D_LO_N, s.hall ? AIR : PAPER); w.setGates(s.bits); w.redo(R_MAZE); for (auto& q : sh) q = Shade();
        lantern = true; anom = 0; backs = 0; draft = 0; ajarN = 0; takenT = fallT = -1; ending = 0; noteOpen = -1; setLoop(); if (s.room == R_UNDER) setUnder(); room = s.room; pos = s.pos; yaw = s.yaw; vel = V(0, 0, 0); pitch = 0; entry = pos; entryYaw = yaw; fade = 1; sel = 0; msgT = 0; msg.clear(); memset(&act, 0, sizeof act); roomShades();
    }
    bool load() { FILE* f = fopen(savePath, "rb"); if (!f) return false; Save t; size_t n = fread(&t, 1, sizeof t, f); fclose(f); if (n != sizeof t || t.ver != 7 || t.room < 0 || t.room >= R_N) return false; for (int i = 0; i < 3; i++) if (t.knob[i] < -2 || t.knob[i] > 2) return false; for (int i = 0; i < 5; i++) if (t.dial[i] < 0 || t.dial[i] > 7) return false; const Room& q = w.rooms[t.room]; if (!(t.pos.x >= q.x0 && t.pos.x <= q.x0 + q.sx && t.pos.z >= q.z0 && t.pos.z <= q.z0 + q.sz && t.pos.y >= q.y0 && t.pos.y <= q.y0 + q.sy)) return false; s = t; apply(); return true; }
    void save() { if (!savePath[0]) return; s.room = room; s.pos = entry; s.yaw = entryYaw; FILE* f = fopen(savePath, "wb"); if (f) { fwrite(&s, 1, sizeof s, f); fclose(f); } }
    void relink() {
        int dest[4] = { D_LA_BR, D_G1_D, D_DO_E, D_EYE }; for (int d : dest) { w.doors[d].link = -1; w.doors[d].own = d; w.doors[d].open = 0; } for (int k : SOCK) { w.doors[k].link = -1; w.doors[k].own = k; }
        for (int k = 0; k < 3; k++) if (s.knob[k] >= 0) w.pair(SOCK[s.knob[k]], k == K_GLASS && s.knob[k] == 1 ? D_EYE : KDEST[k]);
    }
    int sockOf(int d) const { for (int i = 0; i < 3; i++) if (SOCK[i] == d) return i; return -1; }
    int knobIn(int sock) const { for (int k = 0; k < 3; k++) if (s.knob[k] == sock) return k; return -1; }
    void say(const char* t, float secs = 4) { msg = t; msgT = secs; }
    void snd(int id, vec3 p, float g, float rate = 1) { if (au) au->at(id, p - eye(), dirFrom(yaw + PI / 2, 0), g, rate); }
    void sndU(int id, float g, float rate = 1) { if (au) au->ui(id, g, rate); }
    vec3 eye() const { return pos + V(0, 1.62f + sinf(bob) * 0.035f - landT * 0.25f, 0); }

    // ================================================================ solid things
    static float hgt(u8 b) { return b == AIR ? 0.0f : (b == SLABV || b == SLABP) ? 0.5f : 1.0f; }
    bool there(u8 b) const { return b == HUSH ? !lantern : b == EMBER ? lantern : b != AIR; }
    static const float RAD() { return 0.3f; }
    bool hit(vec3 p) const {
        const float R = RAD(), H = 1.75f, E = 0.001f; int x0 = ifloor(p.x - R), x1 = ifloor(p.x + R), y0 = ifloor(p.y + E), y1 = ifloor(p.y + H), z0 = ifloor(p.z - R), z1 = ifloor(p.z + R);
        for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) { u8 b = w.get(x, y, z); if (!b || !there(b)) continue; if (p.y + E >= y + hgt(b)) continue;
            if ((b == HUSH || b == EMBER) && pos.x + R > x && pos.x - R < x + 1 && pos.z + R > z && pos.z - R < z + 1 && pos.y + H > y && pos.y + 0.02f < y + 1) continue;   // it appeared around you: it lets you out
            return true; }
        for (int i = 0; i < D_N; i++) { const Door& d = w.doors[i]; if (!d.exists || d.room != room || d.arch || d.hidden || w.doors[d.own].open > 0.45f) continue; if (inDoor(d, p, R, H) && !inDoor(d, pos, R, H)) return true; }
        return false;
    }
    static bool inDoor(const Door& d, vec3 p, float R, float H) { vec3 q = p - d.c; float a = fabsf(dot(q, dirN(d.dir + 1))), b = fabsf(dot(q, dirN(d.dir))); return a < d.w * 0.5f + R && b < 0.5f + R && q.y < d.h && q.y + H > 0; }
    void move(vec3 d) {
        int n = 1 + (int)(len(d) / 0.12f); d = d * (1.0f / n);
        for (int i = 0; i < n; i++) {
            vec3 before = pos;
            for (int ax = 0; ax < 2; ax++) { vec3 q = pos; (ax ? q.z : q.x) += ax ? d.z : d.x; if (!hit(q)) { pos = q; continue; } if (ground) { vec3 u = q; u.y += 0.53f; vec3 up = pos; up.y += 0.53f; if (!hit(u) && !hit(up)) { for (int k = 0; k < 11 && !hit(V(u.x, u.y - 0.05f, u.z)); k++) u.y -= 0.05f; landT = tmax(landT, 0.0f); stepLift += u.y - pos.y; pos = u; continue; } } (ax ? vel.z : vel.x) = 0; }
            if (d.y != 0) { vec3 q = pos; q.y += d.y; if (!hit(q)) { pos = q; if (d.y < 0) ground = false; } else { if (d.y < 0) { float a = 0; for (int k = 0; k < 7; k++) { float t = a + d.y * powf(0.5f, (float)(k + 1)); if (!hit(V(pos.x, pos.y + t, pos.z))) a = t; } pos.y += a; float f = floorf(pos.y * 2 + 0.5f) * 0.5f; if (fabsf(f - pos.y) < 0.02f && !hit(V(pos.x, f, pos.z))) pos.y = f; if (!ground) { if (vel.y < -6) { landT = clampf(-vel.y / 22, 0, 1); snd(S_LAND, pos, 0.5f * landT + 0.1f); } ground = true; } } vel.y = 0; } }
            if (crossDoor(before)) return;
        }
    }
    float stepLift = 0;
    bool crossDoor(vec3 a) {
        for (int i = 0; i < D_N; i++) { Door& d = w.doors[i]; if (!d.exists || d.room != room || d.hidden || d.link < 0 || (!d.arch && w.doors[d.own].open < 0.45f)) continue; vec3 n = dirN(d.dir); float s0 = dot(a - d.c, n), s1 = dot(pos - d.c, n); if (!(s0 > 0 && s1 <= 0)) continue; vec3 q = pos - d.c; if (fabsf(dot(q, dirN(d.dir + 1))) > d.w * 0.5f || q.y < -0.6f || q.y > d.h) continue;
            int t = d.link; if (i == D_LO_B) { loopStep(true); } if (i == D_LO_A) loopStep(false);
            pos = w.through(i, t, pos); vel = w.through(i, t, vel, true); yaw = wrapAngle(yaw + w.turn(i, t)); pos += dirN(w.doors[t].dir) * 0.002f; enter(w.doors[t].room, t); return true; }
        return false;
    }
    void enter(int r, int via) {
        int from = room; room = r; tele++; const Door& d = w.doors[via]; entry = d.c + dirN(d.dir) * 0.95f; entry.y = d.c.y + 0.01f; entryYaw = d.dir * PI / 2;
        if (from != r) { if (nameS != w.rooms[r].name) { nameS = w.rooms[r].name; nameT = 4; } }
        if (r == R_LAND && !s.land) { s.land = true; }
        if (r == R_G2) { bool L = via == D_G2_X ? w.g2exitL == 1 : true; if (L != lantern) { lantern = L; sndU(L ? S_LON : S_LOFF, 0.5f); } }
        if (r == R_LOOP && via == D_LO_X) { s.count = s.hall ? 4 : 0; anom = 0; backs = 0; passes = 0; setLoop(); }
        if (r != R_UNDER) roomShades(); save();
    }
    void roomShades() {
        for (int i = 1; i < 7; i++) if (sh[i].mode != 2) sh[i].on = false; auto put = [&](int i, int r, float x, float y, float z) { Shade& q = sh[i]; q = Shade(); q.on = true; q.room = r; q.p = q.home = w.at(r, x, y, z); q.unseen = 9; };
        if (room != R_UNDER) for (int i = 1; i < 7; i++) sh[i].on = false;
        if (room == R_NARROW) put(1, R_NARROW, 13.5f, 1, 2.5f); if (room == R_CELLAR && !s.hinge[2]) put(1, R_CELLAR, 23.2f, 1, 6.5f); if (room == R_LOOP && anom == 11) put(1, R_LOOP, 24.5f, 1, 5.5f);
        if (room == R_L2) { put(1, R_L2, 10.5f, 1, 2.5f); put(2, R_L2, 20.5f, 1, 1.9f); put(3, R_L2, 30.5f, 1, 3.0f); }
    }

    // ================================================================ the hall that repeats
    void setLoop() {
        auto& R = w; bool bad = anom == 10; for (int x = 1; x <= 27; x++) { R.put(R_LOOP, x, 0, 5, x >= 3 && x <= 25 && anom != 5 ? RUG : PLANK); for (int y = 2; y <= 4; y++) { if (x > 3) R.put(R_LOOP, x, y, 3, bad && x > 8 ? PAPER2 : PAPER); if (x < 25) R.put(R_LOOP, x, y, 7, bad && x > 8 ? PAPER2 : PAPER); } }
        static const int LX[4] = { 5, 11, 17, 23 }; for (int i = 0; i < 4; i++) R.put(R_LOOP, LX[i], 5, 5, anom == 3 && i == 2 ? PLASTER : anom == 4 && i > 0 ? REDLAMP : LAMP); R.put(R_LOOP, 2, 5, 1, LAMP); R.put(R_LOOP, 26, 5, 9, LAMP); R.doors[D_LO_N].hidden = !s.hall; R.carve(D_LO_N, s.hall ? AIR : PAPER); R.redo(R_LOOP);
    }
    void loopStep(bool on) {
        bool right = on == (anom == 0); if (on) backs = 0; else backs++; passes++;
        if (!s.hall) { if (right) { s.count++; sndU(S_TALLY, 0.5f); if (s.count >= 4) { s.hall = true; sndU(S_THUNK, 0.7f); say("A door that wasn't there."); } } else { s.count = 0; sndU(S_FAIL, 0.6f); } }
        if (s.hall) anom = 0; else { bool any = rnd() < 0.64f; if (any) { for (int k = 0; k < 40; k++) { anom = 1 + rndi(ANOM_N); bool rep = false; for (int q : lastAnom) if (q == anom) rep = true; if (!rep) break; } for (int i = 5; i > 0; i--) lastAnom[i] = lastAnom[i - 1]; lastAnom[0] = anom; } else anom = 0; }
        setLoop();
    }

    // ================================================================ the Under
    void setUnder() {
        ajarU = rndi(9); for (int i = 0; i < 9; i++) { Door& d = w.doors[D_U0 + i]; d.open = i == ajarU ? 0.16f : 0; d.want = false; d.own = D_U0 + i; int o; do o = rndi(9); while (o == i || o == ajarU); d.link = i == ajarU ? (int)D_BED_W : D_U0 + o; vec3 n = dirN(d.dir); for (int y = 0; y < 2; y++) w.put(R_UNDER, d.cx - (int)n.x, d.cy + y, d.cz - (int)n.z, i == ajarU ? AIR : BONEB); }
        const Door& a = w.doors[D_U0 + ajarU]; Door b = a; b.dir = (a.dir + 2) & 3; b.link = D_BEH; b.own = D_U0 + ajarU; b.noLeaf = true; w.doors[D_U_BACK] = b; Door& c = w.doors[D_BEH]; c.link = D_U_BACK; c.own = D_U0 + ajarU; c.noLeaf = true; w.redo(R_UNDER);
        for (int i = 1; i < 7; i++) { Shade& q = sh[i]; q = Shade(); if (i > 5) continue; float an = rnd(0, 6.28f), rr = rnd(17, 30); q.on = true; q.room = R_UNDER; q.mode = 2; q.p = w.at(R_UNDER, 48 + sinf(an) * rr, 0, 48 + cosf(an) * rr); q.p.y = groundY(q.p); q.home = q.p; }
    }
    float groundY(vec3 p) const { int x = ifloor(p.x), z = ifloor(p.z), y = w.rooms[room].y0 + w.rooms[room].sy; if (room != R_UNDER && !(p.x < 0)) y = ifloor(p.y) + 1; else y = w.rooms[R_UNDER].y0 + 14; while (y > 0 && !w.get(x, y - 1, z)) y--; return (float)y; }
    void goUnder() { setUnder(); room = R_UNDER; pos = w.at(R_UNDER, 48.5f, 7.01f, 48.5f); yaw = PI; pitch = 0; vel = V(0, 0, 0); entry = pos; entryYaw = yaw; tele++; if (!s.taken) say("It let you in.", 5); s.taken++; nameS = w.rooms[R_UNDER].name; nameT = 5; lantern = true; draft = 0; for (int i = 0; i < D_N; i++) if (!w.doors[i].arch && w.doors[i].room != R_UNDER) { w.doors[i].want = false; w.doors[i].open = 0; } save(); }

    // ================================================================ doors
    const char* locked(int d) const {
        const Door& q = w.doors[d]; if (d == D_BED_W && !s.ward) return "Held shut from the inside."; if ((d == D_HH_C || d == D_U_H) && !s.cellar) return "Nailed shut."; if (d == D_DO_O && !s.dollOut) return "Bolted on the other side."; if (d == D_LA_CO && !s.codeOk) return "It wants five letters.";
        if (d == D_LA_L && !(s.placed[0] && s.placed[1] && s.placed[2])) return "It has nothing to swing on."; if (d == D_L1_O && w.doors[D_LA_L].want) return "It won't move while the other one is open."; if (d == D_L2_O && w.doors[D_L1_O].want) return "It won't move while the other one is open.";
        if (q.link < 0) return "There is nothing behind it."; return 0;
    }
    void setDoor(int d, bool open) {
        int o = w.doors[d].own; Door& q = w.doors[o]; q.want = open; snd(open ? S_OPEN : S_CLOSE, w.doors[d].c + V(0, 1, 0), open ? 0.55f : 0.7f, open ? rnd(0.85f, 1.15f) : rnd(0.92f, 1.05f));
    }
    void useDoor(int d) {
        Door& q = w.doors[d]; int so = sockOf(d);
        if (so >= 0 && knobIn(so) < 0) { if (s.knob[sel] != -1) for (int k = 0; k < 3; k++) if (s.knob[k] == -1) { sel = k; break; } if (s.knob[sel] != -1) { say("There's a hole where the knob should be."); snd(S_RATTLE, q.c, 0.4f); return; } s.knob[sel] = so; relink(); snd(S_THUNK, q.c, 0.5f, 1.5f); snd(S_PICK, q.c, 0.3f, 0.8f); say(so == 1 && sel == K_GLASS ? "It turns the wrong way." : "It fits. It was always going to fit."); save(); return; }
        if (d == D_LA_L) { bool any = false; for (int i = 0; i < 3; i++) if (s.hinge[i] && !s.placed[i]) { s.placed[i] = true; any = true; } if (any) { int n = s.placed[0] + s.placed[1] + s.placed[2]; snd(S_THUNK, q.c, 1); char b[64]; snprintf(b, sizeof b, n == 3 ? "All three. It moves now." : "%d of 3 hinges are on.", n); say(b); save(); return; } }
        bool open = w.doors[q.own].want; if (!open) { const char* l = locked(d); if (l) { say(l); snd(S_RATTLE, q.c + V(0, 1, 0), 0.5f); return; } if (d == D_NA_X) s.ward = true; if (d == D_MA_O) s.dollOut = true; }
        setDoor(d, !open);
    }
    void takeKnob(int d) { int so = sockOf(d), k = so < 0 ? -1 : knobIn(so); if (k < 0) return; if (w.doors[d].open > 0.02f || w.doors[d].want) { say("Close it first."); return; } s.knob[k] = -1; sel = k; relink(); snd(S_PICK, w.doors[d].c, 0.5f, 0.9f); char b[64]; snprintf(b, sizeof b, "You take the %s knob.", KNOBN[k]); say(b); save(); }

    vec3 stringPos(int i) const { if (i < 3) return w.at(R_DOLL, 3.55f, 2.35f, 4.7f + i * 0.85f); int n = w.dollStr[i - 3]; return w.at(R_MAZE, n % 3 * 4 + 2.5f + 0.9f, 2.35f, n / 3 * 4 + 2.5f + 0.9f); }
    vec3 dialPos(int i) const { vec3 c = w.doors[D_LA_CO].c, r = dirN(w.doors[D_LA_CO].dir + 1), n = dirN(w.doors[D_LA_CO].dir); return c + n * 0.52f + V(0, 2.5f, 0) + r * ((2 - i) * 0.42f); }   // reads left to right for someone facing it
    vec3 tinyPos() const { return w.at(R_MAZE, w.dollGoal % 3 * 4 + 2.5f, 1.9f, w.dollGoal / 3 * 4 + 1.5f); }
    vec3 knobPos(int k) const { return k == K_BRASS ? w.at(R_KIT, 4.8f, 1.93f, 4.5f) : k == K_BONE ? w.at(R_NARROW, 23.5f, 2.02f, 3.4f) : w.at(R_G3, 25.5f, 16.02f, 5.5f); }
    vec3 hingePos(int k) const { return k == 0 ? w.at(R_NARROW, 23.5f, 2.05f, 1.6f) : k == 1 ? w.at(R_G3, 25.5f, 16.05f, 2.5f) : w.at(R_UNHOUSE, 2.5f, 2.05f, 8.5f); }
    int knobRoom(int k) const { return k == 0 ? R_KIT : k == 1 ? R_NARROW : R_G3; } int hingeRoom(int k) const { return k == 0 ? R_NARROW : k == 1 ? R_G3 : R_UNHOUSE; }

    void acts(std::vector<Act>& v) const {
        auto add = [&](int k, int id, vec3 p, float r, const char* t) { Act a; a.kind = k; a.id = id; a.p = p; a.r = r; snprintf(a.prompt, sizeof a.prompt, "%s", t); v.push_back(a); };
        for (int i = 0; i < D_N; i++) { const Door& d = w.doors[i]; if (!d.exists || d.room != room || d.arch || d.hidden || (d.noLeaf && i != D_U_BACK && i != D_BEH) || dot(pos - d.c, dirN(d.dir)) < -0.05f) continue; int so = sockOf(i), k = so < 0 ? -1 : knobIn(so); char b[64]; bool op = w.doors[d.own].want;
            if (room == R_FBED) { add(A_ENDDOOR, i, d.c + V(0, 1.1f, 0), 0.7f, "E  Close it"); continue; }
            if (so >= 0 && k < 0) { bool any = false; for (int j = 0; j < 3; j++) any |= s.knob[j] == -1; int c = s.knob[sel] == -1 ? sel : 0; for (int j = 0; j < 3; j++) if (s.knob[c] != -1 && s.knob[j] == -1) c = j; if (any) snprintf(b, sizeof b, "E  Fit the %s knob", KNOBN[c]); else snprintf(b, sizeof b, "No knob"); }
            else if (so >= 0) { if (op) snprintf(b, sizeof b, "E  Close"); else snprintf(b, sizeof b, "E  Open     R  Take the knob"); } else snprintf(b, sizeof b, op ? "E  Close" : "E  Open");
            if (i == D_LA_L && !op) { int n = 0; for (int j = 0; j < 3; j++) n += s.hinge[j] && !s.placed[j]; if (n) snprintf(b, sizeof b, "E  Fit the hinge%s", n > 1 ? "s" : ""); }
            add(A_DOOR, i, d.c + V(0, d.h * 0.52f, 0), 0.35f + d.w * 0.3f, b); }
        for (size_t i = 0; i < notes.size(); i++) if (notes[i].room == room) add(A_NOTE, (int)i, notes[i].p, 0.24f, "E  Read");
        for (int k = 0; k < 3; k++) { if (s.knob[k] == -2 && room == knobRoom(k)) { char b[64]; snprintf(b, sizeof b, "E  Take the %s knob", KNOBN[k]); add(A_KNOB, k, knobPos(k), 0.25f, b); } if (!s.hinge[k] && room == hingeRoom(k)) add(A_HINGE, k, hingePos(k), 0.28f, "E  Take the hinge"); }
        for (int i = 0; i < 5; i++) if (room == (i < 3 ? R_DOLL : R_MAZE)) add(A_STRING, i, stringPos(i), 0.17f, "E  Pull"); if (room == R_LAND && !s.codeOk) for (int i = 0; i < 5; i++) add(A_DIAL, i, dialPos(i), 0.19f, "E  Turn"); if (room == R_MAZE && !s.cellar) add(A_TINY, 0, tinyPos(), 0.35f, "E  Open the tiny cellar door"); if (room == R_FBED) add(A_BED, 0, w.at(R_FBED, 2.2f, 1.7f, 2.8f), 0.9f, "E  Get in");
    }
    void pickAct() {
        std::vector<Act> v; acts(v); vec3 e = eye(), f = dirFrom(yaw, pitch); float best = 9; act.kind = A_NONE; for (auto& a : v) { vec3 d = a.p - e; float t = dot(d, f), D = len(d); if (D > (a.kind == A_DOOR ? 3.1f : 3.3f) || t < -0.1f) continue; float off = len(d - f * t); float sc = off / a.r; if (sc > 1) continue; sc += a.kind == A_DOOR || a.kind == A_BED || a.kind == A_ENDDOOR ? 1.0f : 0.0f; if (sc < best) { best = sc; act = a; } }
    }
    void doAct(const Act& a) {
        switch (a.kind) {
        case A_DOOR: useDoor(a.id); break;
        case A_NOTE: noteOpen = a.id; s.notes |= 1u << a.id; sndU(S_PAPER, 0.4f); break;
        case A_KNOB: { s.knob[a.id] = -1; sel = a.id; sndU(S_PICK, 0.5f); char b[96]; snprintf(b, sizeof b, "The %s knob. %s", KNOBN[a.id], a.id == 0 ? "It's warm." : a.id == 1 ? "It has a pulse, or you do." : "Somebody is on the other side of it."); say(b, 5); save(); break; }
        case A_HINGE: { s.hinge[a.id] = true; sndU(S_CHIME, 0.35f); int n = s.hinge[0] + s.hinge[1] + s.hinge[2]; say(n == 1 ? "A hinge. One of three." : n == 2 ? "Two of three." : "That's all of them. The last door is on the Landing.", 5); if (a.id == 2) sh[1].on = false; save(); break; }
        case A_STRING: { s.bits ^= 1 << a.id; w.setGates(s.bits); w.redo(R_MAZE); sndU(S_STRING, 0.4f, 0.8f + a.id * 0.1f); snd(S_THUNK, w.at(R_MAZE, 6, 1, 6), room == R_MAZE ? 0.7f : 0.01f); if (room == R_DOLL) sndU(S_THUNK, 0.2f); save(); break; }
        case A_DIAL: { s.dial[a.id] = (s.dial[a.id] + 1) & 7; dialSet(); break; }
        case A_TINY: s.cellar = true; sndU(S_OPEN, 0.3f, 1.9f); sndU(S_THUNK, 0.5f, 0.6f); say("Far off, in your own house, something big does the same.", 6); save(); break;
        case A_BED: ending = 2; endT = 0; sndU(S_OPEN, 0.6f, 0.7f); break;
        case A_ENDDOOR: ending = 1; endT = 0; sndU(S_CLOSE, 1); break; }
    }
    void dialSet() { sndU(S_DIAL, 0.5f); for (int i = 0; i < 5; i++) if (DIAL[s.dial[i]] != CODE[i]) return; s.codeOk = true; sndU(S_CHIME, 0.5f); say("Something unlocks a long way down."); save(); }

    // ================================================================ it
    bool sees(vec3 p) const { vec3 d = p - eye(); float D = len(d); if (D > 34) return false; return dot(d, dirFrom(yaw, pitch)) > 0.77f * D && w.los(eye(), p, true); }
    void shades(float dt) {
        float near_ = 0; if (takenT >= 0) return; if (sh[0].on && sh[0].room != room) { sh[0].on = false; draft = 0.4f; }
        for (int i = 0; i < 7; i++) { Shade& q = sh[i]; if (!q.on || q.room != room) continue; vec3 to = pos - q.p; float D = sqrtf(to.x * to.x + to.z * to.z); q.yaw = atan2f(to.x, -to.z); bool v = sees(q.p + V(0, 2.4f, 0)) || sees(q.p + V(0, 1.7f, 0));
            if (v) { if (q.unseen > 2.5f && D < 22) { sndU(S_STING, clampf(0.55f - D * 0.015f, 0.1f, 0.5f), rnd(0.9f, 1.05f)); } q.seen += dt; q.unseen = 0; float sp = q.mode == 2 ? 2.0f : q.mode == 1 ? 3.1f : room == R_CELLAR ? 2.0f : room == R_LOOP ? 1.2f : 3.4f; if (q.seen > 0.35f && D > 0.01f) { vec3 n = q.p + V(to.x / D, 0, to.z / D) * (sp * dt); if (room == R_UNDER) n.y = groundY(n); if (!opaque(w.get(ifloor(n.x), ifloor(n.y + 1.2f), ifloor(n.z)))) { q.p = n; q.moved += sp * dt; } if (q.moved > 1.1f) { q.moved = 0; snd(S_WOOD, q.p, 0.5f, 0.5f); } } near_ = tmax(near_, clampf(1.25f - D / 13, 0.12f, 1)); }
            else { q.seen = tmax(0.0f, q.seen - dt * 2); q.unseen += dt; if (q.mode == 0 && q.unseen > 2.5f) q.p = q.home; if (q.mode == 1 && (q.unseen > 9 || (q.unseen > 2 && ajarN < 1))) { q.on = false; draft = 0; } if (D < 6) near_ = tmax(near_, 0.25f); }
            if (D < 1.05f && fabsf(to.y) < 2.5f && q.unseen < 0.12f && !god) { takenT = 0; caughtBy = i; sndU(S_TAKEN, 0.9f); return; } }
        fear = approach(fear, near_, dt * (near_ > fear ? 1.6f : 0.5f));
    }
    int caughtBy = 0;
    void aimAway() { vec3 d = pos - sh[0].p; yaw = atan2f(d.x, -d.z); pitch = 0; }
    void drafts(float dt) {
        ajarN = 0; for (int i = 0; i < D_N; i++) { const Door& d = w.doors[i]; if (d.exists && d.own == i && !d.arch && d.want && d.link >= 0 && d.room != R_UNDER && d.room != R_L1 && d.room != R_L2) ajarN++; }
        bool here = room == R_BED || room == R_HH || room == R_KIT || room == R_LAND || room == R_DOLL; bool live = s.land && here; if (!live) { if (room != R_LOOP) draft = approach(draft, 0, dt * 0.05f); return; }
        if (ajarN >= 2) draft += dt * (ajarN - 1) / 34; else draft -= dt / 8; draft = clampf(draft, 0, 1.2f); if (draft > 0.35f && !draftSaid) { draftSaid = true; say("There's a draft. You've left doors open.", 5); sndU(S_GUST, 0.5f); }
        if (draft >= 1 && !sh[0].on) { int best = -1; float bd = 3.2f; for (int i = 0; i < D_N; i++) { const Door& d = w.doors[i]; if (!d.exists || d.room != room || d.arch || !w.doors[d.own].want || d.link < 0) continue; float D = len(d.c - pos); if (D > bd) { bd = D; best = i; } } if (best >= 0) { const Door& d = w.doors[best]; Shade& q = sh[0]; q = Shade(); q.on = true; q.mode = 1; q.room = room; q.p = q.home = d.c + dirN(d.dir) * 0.7f; q.unseen = 3; snd(S_KNOCK, d.c, 0.9f); } }
        // once you've been far enough in, doors in the house stop staying shut on their own
        if (s.knob[K_BONE] != -2) { selfT -= dt; if (selfT < 0) { selfT = rnd(60, 130); for (int k = 0; k < 20; k++) { int i = rndi(D_N); const Door& d = w.doors[i]; if (!d.exists || d.room != room || d.arch || d.hidden || d.noLeaf || w.doors[d.own].want || locked(i) || len(d.c - pos) < 2.5f) continue; setDoor(i, true); break; } } }
    }

    // ================================================================ one step of the world
    void update(float dt) {
        time += dt; msgT -= dt; nameT -= dt; thoughtT -= dt; landT = approach(landT, 0, dt * 3.5f); stepLift *= expf(-dt * 14); lampF = approach(lampF, lantern ? 1.0f : 0.0f, dt * 7);
        for (int i = 0; i < D_N; i++) { Door& d = w.doors[i]; if (!d.exists || d.arch || d.own != i) continue; if (room == R_UNDER && i == D_U0 + ajarU && !d.want) { d.open = approach(d.open, 0.16f + 0.03f * sinf(time * 0.9f), dt * 1.8f); continue; } d.open = approach(d.open, d.want ? 1.0f : 0.0f, dt * (d.want ? 1.7f : 3.2f)); }
        if (ending) { if (!(s.endings >> (ending - 1) & 1)) { s.endings |= 1 << (ending - 1); entry = w.at(R_LAND, 28.5f, 31.01f, 27.5f); entryYaw = 0; int r = room; room = R_LAND; save(); room = r; } endT += dt; fade = approach(fade, 1, dt * 0.8f); fear = approach(fear, 0, dt); return; }
        if (takenT >= 0) { takenT += dt; vec3 d = sh[caughtBy].p + V(0, 1.35f, 0) - eye(); float ty = atan2f(d.x, -d.z), tp = atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)); yaw = wrapAngle(yaw + wrapAngle(ty - yaw) * tmin(1.0f, dt * 9)); pitch += (tp - pitch) * tmin(1.0f, dt * 9); fear = 1; if (takenT > 1.7f) fade = approach(fade, 1, dt * 3); if (takenT > 2.4f) { takenT = -1; if (room == R_L2) { pos = entry; yaw = entryYaw; pitch = 0; tele++; roomShades(); } else goUnder(); fear = 0.3f; } return; }
        if (fallT >= 0) { fallT += dt; fade = approach(fade, 1, dt * 3); if (fallT > 0.45f) { fallT = -1; pos = entry; yaw = entryYaw; pitch = 0; vel = V(0, 0, 0); tele++; if (room == R_G2) lantern = true; } return; }
        fade = approach(fade, 0, dt * 1.3f); if (noteOpen >= 0) { if (in.hit['E'] || in.lhit || in.hit[VK_ESCAPE] || in.hit[VK_SPACE]) { noteOpen = -1; sndU(S_PAPER, 0.25f, 1.2f); } fear = approach(fear, 0, dt); return; }
        yaw = wrapAngle(yaw + in.mdx * 0.0022f * sens); pitch = clampf(pitch - in.mdy * 0.0022f * sens, -1.55f, 1.55f);
        if (in.hit['F']) { if (room == R_G2) { say("The air in here decides about the flame."); sndU(S_LOFF, 0.2f); } else { lantern = !lantern; sndU(lantern ? S_LON : S_LOFF, 0.5f); } }
        if (in.hit['Q'] || in.wheel) for (int k = 0; k < 3; k++) { sel = (sel + 1) % 3; if (s.knob[sel] == -1) break; } if (in.hit[VK_TAB]) thoughtT = 8;
        pickAct(); if ((in.hit['E'] || in.lhit) && act.kind) doAct(act); if (in.rhit && act.kind == A_DIAL) { s.dial[act.id] = (s.dial[act.id] + 7) & 7; dialSet(); } if (in.hit['R'] && act.kind == A_DOOR) takeKnob(act.id); if (ending || noteOpen >= 0) return;
        float fx = (in.key['D'] ? 1.0f : 0) - (in.key['A'] ? 1.0f : 0), fz = (in.key['W'] ? 1.0f : 0) - (in.key['S'] ? 1.0f : 0); vec3 wish = dirFrom(yaw, 0) * fz + dirFrom(yaw + PI / 2, 0) * fx; float wl = len(wish); if (wl > 1e-3f) wish = wish * (1 / wl); float sp = in.key[VK_SHIFT] ? 5.4f : 3.7f; float acc = ground ? 14.0f : 5.0f; float k = 1 - expf(-acc * dt); if (ground || wl > 0) { vel.x += (wish.x * sp - vel.x) * k; vel.z += (wish.z * sp - vel.z) * k; }
        if (in.key[VK_SPACE] && ground) { vel.y = 7.4f; ground = false; } vel.y = tmax(vel.y - 21 * dt, -24.0f); vec3 b4 = pos; int t0 = tele; bool wasG = ground; move(vel * dt); if (wasG && ground == false && vel.y < 0 && vel.y > -1) {}
        if (tele == t0 && ground) { float m = sqrtf((pos.x - b4.x) * (pos.x - b4.x) + (pos.z - b4.z) * (pos.z - b4.z)); bob += m * 3.6f; stepD += m; if (stepD > 1.75f) { stepD = 0; int st = w.rooms[room].step; sndU(st == 0 ? S_WOOD : st == 1 ? S_STONE : st == 2 ? S_ASH : S_GRASS, 0.16f, rnd(0.88f, 1.12f)); if (room == R_LOOP && s.count > 1 && rnd() < 0.12f) snd(S_WOOD, pos - dirFrom(yaw, 0) * 4, 0.2f, 0.7f); } }
        rooms(dt); if (takenT < 0 && fallT < 0) { drafts(dt); shades(dt); }
        letters(); sounds(dt);
    }
    void rooms(float dt) {
        const Room& q = w.rooms[room];
        if (room == R_LAND) { if (pos.y < q.y0 + 3) { pos = w.at(R_LAND, 28.5f, 58, 26.5f); vel.x = vel.z = 0; tele++; sndU(S_GUST, 0.5f); fade = tmax(fade, 0.5f); } }
        else if (pos.y < q.killY || pos.y < 0) { fallT = 0; sndU(S_GUST, 0.6f, 0.7f); }
        if (room == R_G2 && ground) { u8 b = w.get(ifloor(pos.x), ifloor(pos.y - 0.2f), ifloor(pos.z)); if (b == CANDLET && !lantern) { lantern = true; sndU(S_LON, 0.6f); } if (b == GRATE && lantern) { lantern = false; sndU(S_LOFF, 0.6f); sndU(S_GUST, 0.5f, 1.4f); } }
        if (room == R_UNDER) { float x = pos.x - q.x0, z = pos.z - q.z0, ox = x, oz = z; if (x < 5) x = 90; else if (x > 91) x = 6; if (z < 5) z = 90; else if (z > 91) z = 6; if (x != ox || z != oz) { pos.x = q.x0 + x; pos.z = q.z0 + z; pos.y = groundY(pos) + 0.01f; tele++; } }
        if (room == R_FIRST && len(pos - w.doors[D_FIRST].c) > 17) { ending = 3; endT = 0; sndU(S_CHIME, 0.5f, 0.75f); }
        if (room == R_FIRST) { pos.x = clampf(pos.x, q.x0 + 1.0f, q.x0 + 58.0f); pos.z = clampf(pos.z, q.z0 + 1.0f, q.z0 + 42.0f); }
        if (room == R_DOLL || room == R_EYE) { dollTick -= dt; if (dollTick < 0) { static const float N[8] = { 1, 1.189f, 1.498f, 1.782f, 1.498f, 1.189f, 0.943f, 0.749f }; static int i = 0; sndU(S_BOX, 0.07f, N[i & 7] * (0.985f + rnd() * 0.03f)); i++; dollTick = i % 8 == 0 ? 2.4f : 0.46f; } }
    }
    void letters() { int k = -1; vec3 p = V(0, 0, 0); if (room == R_BED && !lantern) { k = 0; p = w.at(R_BED, 1.1f, 2.6f, 2.6f); } if (room == R_LOOP && backs >= 3) { k = 1; p = w.at(R_LOOP, 14, 3.2f, 4.1f); } if (room == R_G2) { k = 2; p = w.at(R_G2, w.g2letter[0] + 0.5f, 2, w.g2letter[1] + 0.5f); } if (room == R_EYE) { k = 3; p = w.at(R_EYE, 3, 3, 1.1f); } if (room == R_BEHIND) { k = 4; p = w.at(R_BEHIND, 4.2f, 2.6f, 1.1f); }
        if (k < 0 || (s.letters >> k & 1) || len(p - eye()) > (k == 2 ? 1.4f : 6.0f) || (k != 2 && !sees(p))) return; s.letters |= 1 << k; sndU(S_WHISPER, 0.5f); char b[64]; static const char* RN[5] = { "I", "II", "III", "IV", "V" }; snprintf(b, sizeof b, "Letter %s of five. %c.", RN[k], CODE[k]); say(b, 5); save(); }
    void sounds(float dt) {
        if (!au) return; static const float RT[R_N] = { 41, 41, 43, 34, 38, 36, 32, 30.5f, 32, 46, 44, 29, 27, 34, 36, 34, 41, 49, 26, 55 }; au->root = RT[room]; au->draft = clampf(draft + (room == R_LAND || room == R_UNDER ? 0.35f : 0) + (room == R_LAND && vel.y < -8 ? 0.6f : 0), 0, 1); au->fear = fear; au->air = room == R_FIRST ? 1.0f : 0.5f;
        heartT -= dt * (1 + fear * 1.4f); if (fear > 0.2f && heartT < 0) { heartT = 1.05f; sndU(S_HEART, 0.25f + fear * 0.5f); } groanT -= dt; if (groanT < 0) { groanT = rnd(24, 60); int k = rndi(4); if (room != R_FIRST) snd(k == 0 ? S_GROAN : k == 1 ? S_KNOCK : k == 2 ? S_WHISPER : S_GUST, pos + dirFrom(rnd(0, 6.28f), 0) * rnd(5, 9), 0.4f, rnd(0.7f, 1)); }
    }
    const char* thought() const {
        if (room == R_UNDER) return s.cellar && !s.hinge[2] ? "There's a house out here with a red lamp. Its cellar will be open too." : "One of these doors isn't quite shut."; if (room == R_LOOP && !s.hall) return "Same as the first time: go on. Anything different: turn back."; if (room == R_NARROW) return "It's only there when I look. So I'll look at the floor.";
        if (s.knob[0] == -2) return "There's a black door in the hall with no knob, and something shiny in the kitchen."; if (s.knob[0] == -1 && !s.land) return "The black door in the hall. That's where the knob goes."; if (!s.hinge[0]) return "The white door on the Landing. A hinge is past the hall that repeats.";
        if (!s.hinge[1]) return s.knob[1] == -1 ? "The bone knob needs a door. There's a blank one on the Landing." : "The Gallery. Pale things stand in the dark, red things in the light."; if (!s.cellar) return s.knob[2] == -1 ? "I can take the bone knob off the Landing door and fit the glass one." : "The dollhouse. Pull the strings, watch the little gates, find the tiny cellar.";
        if (!s.hinge[2]) return "The cellar at home is open now. It's down there. I have to let it take me."; if (!(s.placed[0] && s.placed[1] && s.placed[2])) return "Three hinges. The last door is on the Landing."; return "Through the last door.";
    }

    // ================================================================ building this frame's geometry
    FrameIn fi; struct Range { u32 a, n; }; Range rr[R_N]; bool rd[R_N]; Range leafR[D_N]; bool leafD[D_N];
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, u32 col, u32 li, u32 type) { VV v[4]; vec3 p[4] = { a, b, c, d }; for (int i = 0; i < 4; i++) { v[i].p = p[i]; v[i].n = packN(n); v[i].col = col; v[i].light = li; v[i].type = type; } static const int T[6] = { 0, 1, 2, 0, 2, 3 }; for (int t : T) fi.dyn.push_back(v[t]); }
    // a box: corner o, edge vectors a, b, c
    void obox(vec3 o, vec3 a, vec3 b, vec3 c, u32 col, u32 li, u32 type = FLAT) { vec3 n1 = norm(cross(a, b)), n2 = norm(cross(b, c)), n3 = norm(cross(c, a)); if (dot(n1, c) < 0) n1 = -n1; if (dot(n2, a) < 0) n2 = -n2; if (dot(n3, b) < 0) n3 = -n3;
        quad(o, o + a, o + a + b, o + b, -n1, col, li, type); quad(o + c, o + a + c, o + a + b + c, o + b + c, n1, col, li, type); quad(o, o + b, o + b + c, o + c, -n2, col, li, type); quad(o + a, o + a + b, o + a + b + c, o + a + c, n2, col, li, type); quad(o, o + c, o + c + a, o + a, -n3, col, li, type); quad(o + b, o + b + c, o + b + c + a, o + b + a, n3, col, li, type); }
    int cr = 0;   // room that bx() draws into, in that room's own coordinates
    void bx(float x0, float y0, float z0, float x1, float y1, float z1, u32 col, u32 type = FLAT) { vec3 o = w.at(cr, x0, y0, z0), m = w.at(cr, (x0 + x1) * 0.5f, y1 + 0.02f, (z0 + z1) * 0.5f); obox(o, V(x1 - x0, 0, 0), V(0, y1 - y0, 0), V(0, 0, z1 - z0), col, World::li(w.lightAt(m), 1), type); }
    void text3(vec3 tl, vec3 r, vec3 u, vec3 n, float px, const char* t, u32 col, u32 type) { u32 li = World::li(w.lightAt(tl + n * 0.1f), 1); jambRuns(t, 9999, [&](int x, int y, int ww) { vec3 a = tl + r * (x * px) - u * (y * px), b = r * (ww * px), c = u * -px; quad(a, a + b, a + b + c, a + c, n, col, li, type); }); }
    void leaf(int d) {
        const Door& D = w.doors[d]; const Door& O = w.doors[D.own]; int first = (int)fi.dyn.size(); leafD[d] = true; leafR[d].a = first; leafR[d].n = 0; if (D.arch || D.hidden || D.noLeaf || !D.exists) return; int st = O.style;
        vec3 R = dirN(O.dir + 1), N = dirN(O.dir); float a = O.open * 1.5f; vec3 o = O.c - R * (O.w * 0.5f), U = R * cosf(a) + N * sinf(a), W = N * cosf(a) - R * sinf(a); bool nails = (D.own == D_HH_C || D.own == D_U_H) && !s.cellar;
        if (D.own != d) { o = w.through(D.own, d, o); U = w.through(D.own, d, U, true); W = w.through(D.own, d, W, true); }
        static const vec3 C[8] = { { 0.30f, 0.28f, 0.235f }, { 0.028f, 0.027f, 0.032f }, { 0.36f, 0.32f, 0.24f }, { 0.10f, 0.155f, 0.215f }, { 0.085f, 0.085f, 0.095f }, { 0.15f, 0.095f, 0.06f }, { 0.055f, 0.105f, 0.075f }, { 0.42f, 0.40f, 0.36f } };
        vec3 c = C[st]; u32 li = World::li(w.lightAt(D.c + dirN(D.dir) * 0.8f + V(0, 1.2f, 0)), 0.9f); auto col = [&](float k) { return rgba(c.x * k, c.y * k, c.z * k); }; float ww = O.w - 0.03f, hh = O.h - 0.02f, th = 0.09f; vec3 y = V(0, 1, 0);
        auto B = [&](float x0, float y0, float z0, float x1, float y1, float z1, u32 k, u32 type = FLAT) { obox(o + U * x0 + y * y0 + W * z0, U * (x1 - x0), y * (y1 - y0), W * (z1 - z0), k, li, type); };
        B(0.015f, 0.01f, -th / 2, ww, hh, th / 2, col(1)); int nx = O.w > 1.5f ? 4 : 2, ny = O.h > 2.5f ? 3 : 2; for (int sd = -1; sd <= 1; sd += 2) { float z0 = sd > 0 ? th / 2 : -th / 2 - 0.018f, z1 = z0 + 0.018f;
            for (int i = 0; i < nx; i++) for (int j = 0; j < ny; j++) { float px = 0.10f + i * (ww - 0.12f) / nx, py = 0.14f + j * (hh - 0.16f) / ny, pw = (ww - 0.12f) / nx - 0.08f, ph = (hh - 0.16f) / ny - 0.12f; B(px, py, z0, px + pw, py + ph, z1, col(st == 5 && ((i + j) & 1) ? 0.55f : 1.35f)); B(px + 0.05f, py + 0.05f, z0 - (sd < 0 ? 0.006f : -0.018f), px + pw - 0.05f, py + ph - 0.05f, z1 + (sd < 0 ? -0.018f : 0.006f), col(0.72f)); }
            if (st == 4) for (int j = 0; j < 3; j++) { float py = 0.35f + j * 1.1f; if (s.placed[j]) B(0.0f, py, z0 - 0.02f, 0.5f, py + 0.16f, z1 + 0.02f, rgba(0.30f, 0.22f, 0.10f)); else B(0.02f, py, z0 - 0.004f, 0.42f, py + 0.16f, z1 + 0.004f, rgba(0.012f, 0.012f, 0.014f)); }
            int so = sockOf(D.own), kn = so < 0 ? -1 : knobIn(so); float kz = sd > 0 ? th / 2 : -th / 2 - 0.09f, kx = ww - 0.13f; if (so >= 0 && kn < 0) B(kx, 0.96f, sd > 0 ? th / 2 : -th / 2 - 0.02f, kx + 0.07f, 1.03f, sd > 0 ? th / 2 + 0.02f : -th / 2, rgba(0.0f, 0.0f, 0.0f)); else { u32 kc = kn >= 0 ? KNOBC[kn] : st == 4 ? rgba(0.2f, 0.18f, 0.15f) : rgba(0.17f, 0.13f, 0.07f); B(kx + 0.02f, 0.98f, kz, kx + 0.05f, 1.01f, kz + 0.09f, kc); B(kx, 0.96f, sd > 0 ? kz + 0.045f : kz, kx + 0.07f, 1.03f, sd > 0 ? kz + 0.09f : kz + 0.045f, kc); } }
        if (nails) for (int i = 0; i < 3; i++) { vec3 n = dirN(D.dir), r = dirN(D.dir + 1); float yy = 0.45f + i * 0.6f, t = (i - 1) * 0.12f; obox(D.c + n * 0.51f - r * 0.68f + V(0, yy - t, 0), r * 1.36f + V(0, 2 * t, 0), V(0, 0.17f, 0), n * 0.05f, rgba(0.17f, 0.115f, 0.065f), li); }
        leafR[d].n = (u32)fi.dyn.size() - first;
    }
    void trim(int d) { // the frame around the opening
        const Door& D = w.doors[d]; if (D.hidden || D.arch) return; vec3 n = dirN(D.dir), r = dirN(D.dir + 1); u32 li = World::li(w.lightAt(D.c + n * 0.8f + V(0, 1, 0)), 0.9f), c = D.style == 1 || D.style == 4 ? rgba(0.05f, 0.05f, 0.055f) : D.style == 2 || D.style == 7 ? rgba(0.28f, 0.25f, 0.19f) : rgba(0.12f, 0.07f, 0.042f); float hw = D.w * 0.5f;
        obox(D.c + n * 0.5f - r * (hw + 0.13f), r * 0.13f, V(0, D.h + 0.13f, 0), n * 0.05f, c, li); obox(D.c + n * 0.5f + r * hw, r * 0.13f, V(0, D.h + 0.13f, 0), n * 0.05f, c, li); obox(D.c + n * 0.5f - r * hw + V(0, D.h, 0), r * D.w, V(0, 0.13f, 0), n * 0.05f, c, li);
        if (D.noLeaf) return; vec3 b = D.c + n * 0.06f; obox(b - r * hw, r * 0.012f, V(0, D.h, 0), n * 0.44f, c, li); obox(b + r * (hw - 0.012f), r * 0.012f, V(0, D.h, 0), n * 0.44f, c, li); obox(b - r * hw + V(0, D.h - 0.012f, 0), r * D.w, V(0, 0.012f, 0), n * 0.44f, c, li); }
    // a tall thin thing with a door in its chest, and the door is ajar
    void shade(const Shade& q) {
        float hs = w.rooms[q.room].sy > 5 ? 1.0f : 0.92f, tm = floorf(time * 9) / 9; bool mv = q.seen > 0.35f && q.unseen < 0.1f; vec3 f = dirFrom(q.yaw, 0), r = dirFrom(q.yaw + PI / 2, 0), u = V(0, 1, 0); float D = len(pos - q.p), close = smooth(9, 2, D); if (takenT >= 0) close = 1; float tw = (hashf((int)(time * 11), 3, 1, 7) - 0.5f) * (mv ? 0.10f : 0.03f); r = norm(r + u * tw);
        auto B = [&](float x0, float y0, float z0, float x1, float y1, float z1, u32 type = LODGER, u32 c = 0xff000000) { obox(q.p + r * x0 + u * (y0 * hs) + f * z0, r * (x1 - x0), u * ((y1 - y0) * hs), f * (z1 - z0), c, 0xffffffff, type); };
        float st = mv ? sinf(tm * 13) * 0.22f : 0; B(-0.24f, 0, -0.07f + st, -0.13f, 1.25f, 0.06f + st * 0.3f); B(0.13f, 0, -0.07f - st, 0.24f, 1.25f, 0.06f - st * 0.3f);
        B(-0.36f, 1.2f, -0.12f, 0.36f, 1.27f, 0.12f); B(-0.36f, 1.2f, -0.12f, -0.27f, 2.32f, 0.12f); B(0.27f, 1.2f, -0.12f, 0.36f, 2.32f, 0.12f); B(-0.40f, 2.25f, -0.13f, 0.40f, 2.36f, 0.13f); B(-0.36f, 1.2f, -0.14f, 0.36f, 2.3f, -0.10f);
        B(-0.27f, 1.27f, -0.09f, 0.27f, 2.25f, -0.08f, EMIS, rgba(0.22f, 0.004f, 0.004f, 0.4f + 0.4f * close)); // what's inside
        { float ex = -0.02f + 0.03f * sinf(time * 1.7f); B(ex + 0.02f, 1.78f, -0.05f, ex + 0.20f, 1.90f, -0.03f, EMIS, rgba(0.75f, 0.70f, 0.60f, 0.35f)); B(ex + 0.085f, 1.79f, -0.03f, ex + 0.135f, 1.89f, -0.02f, EMIS, rgba(0, 0, 0, 0)); }
        float a = 0.35f + 1.3f * close; vec3 U = r * cosf(a) + f * sinf(a), WW = f * cosf(a) - r * sinf(a), o = q.p + r * -0.27f + u * (1.27f * hs) + f * 0.09f; obox(o, U * 0.53f, u * (0.98f * hs), WW * 0.04f, 0xff000000, 0xffffffff, LODGER); obox(o + U * 0.44f + u * (0.45f * hs) + WW * 0.04f, U * 0.05f, u * 0.05f, WW * 0.05f, rgba(0.5f, 0.32f, 0.1f, 0.12f), 0xffffffff, EMIS);
        float hd = 0.03f * sinf(tm * 5) + tw; B(-0.05f, 2.34f, -0.04f, 0.05f, 2.46f, 0.04f); B(-0.10f + hd, 2.43f, -0.11f, 0.10f + hd, 2.74f, 0.10f);
        float up = close * 0.9f; for (int k = -1; k <= 1; k += 2) { vec3 sho = q.p + r * (k * 0.42f) + u * (2.24f * hs), el = sho + r * (k * 0.12f) - u * (0.85f - up * 0.35f) + f * (0.05f + up * 0.45f), ha = el - u * (0.80f - up * 0.9f) + f * (0.10f + up * 0.6f); auto limb = [&](vec3 p0, vec3 p1, float t) { vec3 ax = p1 - p0, s1 = norm(cross(ax, f + r * 0.1f)) * t, s2 = norm(cross(ax, s1)) * t; obox(p0 - s1 * 0.5f - s2 * 0.5f, ax, s1, s2, 0xff000000, 0xffffffff, LODGER); }; limb(sho, el, 0.09f); limb(el, ha, 0.075f); for (int j = 0; j < 4; j++) limb(ha, ha + (ha - el) * 0.32f + r * ((j - 1.5f) * 0.06f) + f * 0.03f, 0.02f); }
    }
    void knobAt(vec3 p, int k, float sc) { u32 li = World::li(w.lightAt(p), 1); vec3 c = p; for (int i = 0; i < 3; i++) { float h = (i == 1 ? 0.075f : 0.05f) * sc, v = (i == 1 ? 0.05f : 0.075f) * sc, d = (i == 2 ? 0.075f : 0.055f) * sc; if (i == 2) h = v = 0.05f * sc; obox(c - V(h, v, d), V(h * 2, 0, 0), V(0, v * 2, 0), V(0, 0, d * 2), KNOBC[k], li); } obox(c - V(0.02f, 0.13f, 0.02f) * sc, V(0.04f * sc, 0, 0), V(0, 0.08f * sc, 0), V(0, 0, 0.04f * sc), KNOBC[k], li); }
    void pedestal(vec3 p) { u32 li = World::li(w.lightAt(p), 0.9f), c = rgba(0.16f, 0.15f, 0.14f); vec3 b = V(p.x, floorf(p.y - 0.9f), p.z); obox(b - V(0.22f, 0, 0.22f), V(0.44f, 0, 0), V(0, 0.12f, 0), V(0, 0, 0.44f), c, li); obox(b + V(-0.12f, 0.12f, -0.12f), V(0.24f, 0, 0), V(0, 0.62f, 0), V(0, 0, 0.24f), c, li); obox(b + V(-0.2f, 0.74f, -0.2f), V(0.4f, 0, 0), V(0, 0.08f, 0), V(0, 0, 0.4f), c, li); }
    void hingeAt(vec3 p) { u32 li = World::li(w.lightAt(p), 1), c = rgba(0.34f, 0.24f, 0.10f), k = rgba(0.02f, 0.02f, 0.02f); float a = time * 0.6f; vec3 r = dirFrom(a, 0), n = dirFrom(a + PI / 2, 0), u = V(0, 1, 0); obox(p - u * 0.16f - n * 0.03f - r * 0.03f, r * 0.06f, u * 0.32f, n * 0.06f, c, li); obox(p - u * 0.14f + r * 0.03f - n * 0.012f, r * 0.17f, u * 0.28f, n * 0.024f, c, li); obox(p - u * 0.14f - r * 0.03f - n * 0.012f, r * -0.17f, u * 0.28f, n * 0.024f, c, li); for (int s1 = -1; s1 <= 1; s1 += 2) for (int j = -1; j <= 1; j += 2) obox(p + r * (s1 * 0.12f - 0.015f) + u * (j * 0.08f - 0.015f) - n * 0.016f, r * 0.03f, u * 0.03f, n * 0.032f, k, li); }
    void portrait(float x, bool south, int id, bool eyes, bool flip) { // a framed somebody with their eyes shut
        float zf = south ? 6.98f : 4.02f, dz = south ? -1.0f : 1.0f; auto P = [&](float x0, float y0, float x1, float y1, float d, u32 c, u32 t = FLAT) { if (flip) { float a = 1.02f - y1; y1 = 1.02f - y0; y0 = a; } float z0 = zf + dz * d, z1 = zf; if (z0 > z1) std::swap(z0, z1); bx(x + x0, 2.05f + y0, z0, x + x1, 2.05f + y1, z1, c, t); };
        P(-0.40f, 0, 0.40f, 1.02f, 0.05f, rgba(0.20f, 0.135f, 0.05f)); P(-0.33f, 0.07f, 0.33f, 0.95f, 0.06f, rgba(0.035f, 0.04f, 0.035f)); vec3 cl = V(0.05f + 0.10f * hashf(id, 1, 0, 2), 0.05f + 0.07f * hashf(id, 2, 0, 2), 0.05f + 0.09f * hashf(id, 3, 0, 2)); P(-0.25f, 0.07f, 0.25f, 0.33f, 0.07f, rgba(cl.x, cl.y, cl.z)); P(-0.05f, 0.33f, 0.05f, 0.42f, 0.07f, rgba(0.26f, 0.20f, 0.155f)); float hw = 0.11f + 0.03f * hashf(id, 4, 0, 2); P(-hw, 0.40f, hw, 0.76f, 0.075f, rgba(0.30f, 0.235f, 0.18f)); P(-hw - 0.02f, 0.68f, hw + 0.02f, 0.82f, 0.08f, rgba(0.06f, 0.04f, 0.03f));
        for (int k = -1; k <= 1; k += 2) { if (eyes) { P(k * 0.055f - 0.03f, 0.575f, k * 0.055f + 0.03f, 0.625f, 0.082f, rgba(0.7f, 0.68f, 0.6f, 0.2f), EMIS); P(k * 0.055f - 0.01f, 0.58f, k * 0.055f + 0.01f, 0.62f, 0.085f, rgba(0, 0, 0)); } else P(k * 0.055f - 0.03f, 0.59f, k * 0.055f + 0.03f, 0.602f, 0.082f, rgba(0.07f, 0.045f, 0.035f)); } P(-0.04f, 0.475f, 0.04f, 0.487f, 0.082f, rgba(0.10f, 0.04f, 0.035f));
    }
    void chair(float x, float z, float y, int up) { u32 c = rgba(0.16f, 0.09f, 0.05f); float s1 = up ? -1.0f : 1.0f; auto Y = [&](float x0, float y0, float z0, float x1, float y1, float z1) { float a = y + s1 * y0, b = y + s1 * y1; if (a > b) std::swap(a, b); bx(x + x0, a, z + z0, x + x1, b, z + z1, c); }; for (int i = 0; i < 4; i++) { float lx = i & 1 ? 0.18f : -0.22f, lz = i & 2 ? 0.18f : -0.22f; Y(lx, 0, lz, lx + 0.04f, 0.45f, lz + 0.04f); } Y(-0.24f, 0.45f, -0.24f, 0.24f, 0.5f, 0.24f); Y(-0.24f, 0.5f, -0.24f, -0.19f, 1.05f, -0.2f); Y(0.19f, 0.5f, -0.24f, 0.24f, 1.05f, -0.2f); for (int i = 0; i < 3; i++) Y(-0.19f, 0.62f + i * 0.15f, -0.235f, 0.19f, 0.69f + i * 0.15f, -0.21f); }
    void loopThings() {
        static const float NX_[3] = { 6.5f, 12.5f, 19.5f }, SX[3] = { 7.5f, 14.5f, 20.5f }; for (int i = 0; i < 3; i++) { bool flip = anom == 13; if (!(anom == 2 && i == 1)) portrait(NX_[i], false, i, anom == 1, flip && i == 2); portrait(SX[i], true, i + 3, anom == 1, false); } if (anom == 12) portrait(23.0f, false, 9, false, false);
        const u32 eyeC = rgba(0.75f, 0.7f, 0.6f, 0.25f); auto fake = [&](float x, bool south, bool ajar) { float zf = south ? 7 : 4, d = south ? -1.0f : 1.0f; auto P = [&](float x0, float y0, float x1, float y1, float dd, u32 c) { u32 t = c == eyeC ? EMIS : FLAT; float a = zf + d * dd, b = zf; if (a > b) std::swap(a, b); bx(x + x0, y0, a, x + x1, y1, b, c, t); }; P(-0.62f, 1, 0.62f, 3.13f, 0.04f, rgba(0.11f, 0.065f, 0.04f)); P(-0.5f, 1.01f, 0.5f, 3, 0.06f, ajar ? rgba(0, 0, 0) : rgba(0.28f, 0.26f, 0.22f)); if (!ajar) { for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) P(-0.40f + i * 0.45f, 1.15f + j * 0.95f, -0.05f + i * 0.45f, 1.95f + j * 0.92f, 0.08f, rgba(0.36f, 0.335f, 0.28f)); P(0.36f, 1.96f, 0.43f, 2.03f, 0.13f, rgba(0.17f, 0.13f, 0.07f)); } else { P(0.12f, 2.32f, 0.26f, 2.41f, 0.065f, eyeC); P(0.17f, 2.325f, 0.21f, 2.405f, 0.07f, rgba(0, 0, 0)); vec3 o = w.at(cr, x - 0.5f, 1.01f, zf + d * 0.06f); obox(o, V(0.62f, 0, d * 0.76f), V(0, 1.97f, 0), V(0.04f, 0, -d * 0.03f), rgba(0.28f, 0.26f, 0.22f), World::li(w.lightAt(o + V(0.3f, 1, d * 0.6f)), 1)); } };
        fake(9.6f, false, anom == 8); fake(17.4f, true, false);
        { float x = 16.0f; bx(x - 0.24f, 2.4f, 4, x + 0.24f, 2.95f, 4.06f, rgba(0.14f, 0.08f, 0.045f)); bx(x - 0.18f, 2.46f, 4, x + 0.18f, 2.89f, 4.07f, rgba(0.40f, 0.38f, 0.30f)); float hr = anom == 9 ? 0.0f : 1.84f, mn = anom == 9 ? 0.0f : 3.45f; vec3 c = w.at(cr, x, 2.675f, 4.075f); u32 li = World::li(w.lightAt(c), 1); auto hand = [&](float a, float l, float t) { vec3 u = V(sinf(a), cosf(a), 0), r = V(cosf(a), -sinf(a), 0); obox(c - r * (t / 2), r * t, u * l, V(0, 0, 0.01f), rgba(0.01f, 0.01f, 0.01f), li); }; hand(hr, 0.10f, 0.025f); hand(mn, 0.15f, 0.016f); }
        if (anom == 6) chair(22, 4.5f, 5, 1); else chair(22, 4.5f, 1, 0); if (anom == 15) chair(22.9f, 4.5f, 1, 0);
        if (anom != 7) { bx(11.3f, 1, 6.45f, 11.7f, 1.4f, 6.85f, rgba(0.20f, 0.09f, 0.05f)); for (int i = 0; i < 9; i++) { float a = i * 2.4f, h = 0.35f + 0.5f * hashf(i, 0, 0, 4); vec3 o = w.at(cr, 11.5f, 1.4f, 6.65f), t = V(cosf(a) * 0.22f, h, sinf(a) * 0.16f); obox(o, t, V(0.05f, 0, 0.0f), V(0, 0.0f, 0.03f), rgba(0.05f, 0.10f, 0.035f), World::li(w.lightAt(o + V(0, 0.4f, 0)), 1)); } }
        if (anom == 14) text3(w.at(cr, 10.6f, 1.9f + 1.6f, 4.02f), V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), 0.035f, "HE SAW", rgba(0.3f, 0.02f, 0.02f), INK);
        for (int i = 0; i < s.count && !s.hall; i++) bx(1.0f, 2.3f, 2.0f + i * 0.14f, 1.015f, 2.75f, 2.035f + i * 0.14f, rgba(0.45f, 0.44f, 0.4f), INK);
    }
    void model() { // the dollhouse on its table: the real maze, seen from above, as it is right now
        const float S = 0.28f, X = 4.18f, Y = 1.5f, Z = 4.18f; bx(X - 0.08f, Y, Z - 0.08f, X + 13 * S + 0.08f, Y + 0.03f, Z + 13 * S + 0.08f, rgba(0.13f, 0.08f, 0.05f)); auto C = [&](float x0, float y0, float z0, float x1, float y1, float z1, u32 c, u32 t = FLAT) { bx(X + x0 * S, Y + 0.03f + y0 * S, Z + z0 * S, X + x1 * S, Y + 0.03f + y1 * S, Z + z1 * S, c, t); };
        u32 wl = rgba(0.24f, 0.19f, 0.15f); for (int i = 0; i <= 3; i++) { float k = i * 4.0f; if (i == 0) { C(0, 0, 0, 1, 1.3f, 6, wl); C(0, 0, 7, 1, 1.3f, 13, wl); } else if (i == 3) { float g = w.dollGoal / 3 * 4 + 2.0f; C(12, 0, 0, 13, 1.3f, g, wl); C(12, 0, g + 1, 13, 1.3f, 13, wl); } if (i == 0 || i == 3) C(0, 0, k, 13, 1.3f, k + 1, wl); }
        for (int i = 1; i < 3; i++) for (int j = 0; j < 3; j++) { float k = i * 4.0f, a = j * 4.0f; C(k, 0, a, k + 1, 1.3f, a + 2, wl); C(k, 0, a + 3, k + 1, 1.3f, a + 4, wl); C(a, 0, k, a + 2, 1.3f, k + 1, wl); C(a + 3, 0, k, a + 4, 1.3f, k + 1, wl); }
        for (int e = 0; e < 12; e++) { int c[2]; w.gateCells(e, c); if (w.edge[e].kind == 0) C(c[0], 0, c[1], c[0] + 1, 1.3f, c[1] + 1, wl); else if (!w.gateOpen(e, s.bits)) C(c[0] + 0.02f, 0, c[1] + 0.02f, c[0] + 0.98f, 1.15f, c[1] + 0.98f, rgba(0.13f, 0.26f, 0.40f)); }
        static const u32 SC[5] = { rgba(0.5f, 0.06f, 0.04f), rgba(0.45f, 0.36f, 0.05f), rgba(0.42f, 0.42f, 0.40f), rgba(0.08f, 0.36f, 0.12f), rgba(0.30f, 0.08f, 0.38f) }; for (int k = 0; k < 2; k++) { int n = w.dollStr[k]; C(n % 3 * 4 + 3, 0, n / 3 * 4 + 3, n % 3 * 4 + 3.6f, 1.5f, n / 3 * 4 + 3.6f, SC[3 + k]); }
        { int g = w.dollGoal; C(g % 3 * 4 + 2, 0, g / 3 * 4 + 1, g % 3 * 4 + 3, 1.2f, g / 3 * 4 + 1.8f, rgba(0.6f, 0.5f, 0.3f, 0.2f), EMIS); C(4 + 2.3f, 0, 4 + 2.3f, 4 + 2.7f, 2.3f, 4 + 2.7f, rgba(0, 0, 0)); }
    }
    void strings() { static const u32 SC[5] = { rgba(0.5f, 0.06f, 0.04f), rgba(0.45f, 0.36f, 0.05f), rgba(0.42f, 0.42f, 0.40f), rgba(0.08f, 0.36f, 0.12f), rgba(0.30f, 0.08f, 0.38f) }; for (int i = 0; i < 5; i++) { if (cr != (i < 3 ? R_DOLL : R_MAZE)) continue; vec3 p = stringPos(i); float dn = (s.bits >> i & 1) ? 0.16f : 0; p.y -= dn; float top = w.rooms[cr].y0 + (cr == R_DOLL ? 5.0f : 4.0f); u32 li = World::li(w.lightAt(p), 1); obox(p - V(0.008f, 0, 0.008f), V(0.016f, 0, 0), V(0, top - p.y, 0), V(0, 0, 0.016f), rgba(0.3f, 0.28f, 0.22f), li); obox(p - V(0.05f, 0.06f, 0.05f), V(0.1f, 0, 0), V(0, 0.12f, 0), V(0, 0, 0.1f), SC[i], li); } }
    void bed(int r, bool sleeper) { u32 wd = rgba(0.14f, 0.08f, 0.045f), sheet = rgba(0.33f, 0.32f, 0.29f), bl = rgba(0.09f, 0.10f, 0.16f); bx(1.02f, 1, 1.02f, 2.9f, 1.3f, 3.9f, wd); bx(1.02f, 1.3f, 1.02f, 2.9f, 2.0f, 1.1f, wd); bx(1.06f, 1.3f, 1.1f, 2.86f, 1.52f, 3.86f, sheet); bx(1.04f, 1.34f, 1.95f, 2.88f, 1.57f, 3.88f, bl); bx(1.25f, 1.52f, 1.15f, 1.85f, 1.64f, 1.6f, sheet); bx(2.05f, 1.52f, 1.15f, 2.65f, 1.64f, 1.6f, sheet);
        if (sleeper) { float b = 0.02f * sinf(time * 1.1f); bx(1.35f, 1.55f, 1.9f, 1.95f, 1.80f + b, 3.6f, bl); bx(1.43f, 1.62f, 1.25f, 1.72f, 1.86f, 1.55f, rgba(0.30f, 0.23f, 0.18f)); bx(1.41f, 1.62f, 1.18f, 1.74f, 1.89f, 1.36f, rgba(0.05f, 0.035f, 0.025f)); }
        bx(3.1f, 1, 1.05f, 3.9f, 1.68f, 1.75f, wd); if (r == R_BED) { bx(3.45f, 1.68f, 1.1f, 3.85f, 1.86f, 1.28f, rgba(0.03f, 0.03f, 0.03f)); text3(w.at(r, 3.50f, 1.83f, 1.285f), V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), 0.013f, "3:33", rgba(0.9f, 0.06f, 0.04f, 0.5f), EMIS); } }
    void buildRoom(int r) {
        if (rd[r]) return; rd[r] = true; cr = r; rr[r].a = (u32)fi.dyn.size(); const u32 wd = rgba(0.14f, 0.08f, 0.045f);
        for (int i = 0; i < D_N; i++) if (w.doors[i].exists && w.doors[i].room == r && i != D_U_BACK) trim(i);
        for (auto& n : notes) if (n.room == r) { u32 li = World::li(w.lightAt(n.p + (n.dir == 4 ? V(0, 0.2f, 0) : dirN(n.dir) * 0.2f)), 1); u32 pc = rgba(0.50f, 0.47f, 0.36f), ic = rgba(0.10f, 0.08f, 0.07f); vec3 N = n.dir == 4 ? V(0, 1, 0) : dirN(n.dir), R = n.dir == 4 ? V(1, 0, 0) : dirN(n.dir + 1), U = n.dir == 4 ? V(0, 0, -1) : V(0, 1, 0); vec3 o = n.p + N * 0.006f; quad(o - R * 0.13f - U * 0.17f, o + R * 0.13f - U * 0.17f, o + R * 0.13f + U * 0.17f, o - R * 0.13f + U * 0.17f, N, pc, li, FLAT); for (int i = 0; i < 7; i++) { vec3 a = o + N * 0.003f + U * (0.12f - i * 0.036f) - R * 0.10f; float l = 0.12f + 0.08f * hashf(i, (int)n.p.x, 0, 3); quad(a, a + R * l, a + R * l + U * 0.012f, a + U * 0.012f, N, ic, li, FLAT); } }
        for (auto& c : chalks) if (c.room == r) { if (r == R_LOOP && backs < 3) continue; if (c.room == R_HH && c.dir == 3 && s.cellar) continue; vec3 N = dirN(c.dir); text3(c.p, dirN(c.dir + 3), V(0, 1, 0), N, c.px, c.text, c.col, c.type); }
        for (int k = 0; k < 3; k++) { if (knobRoom(k) == r && k) pedestal(knobPos(k)); if (hingeRoom(k) == r) pedestal(hingePos(k)); if (s.knob[k] == -2 && knobRoom(k) == r) knobAt(knobPos(k), k, 1); if (!s.hinge[k] && hingeRoom(k) == r) hingeAt(hingePos(k)); }
        if (r == R_BED) { bed(r, false); bx(6.6f, 1, 5.55f, 8.6f, 1.05f, 5.9f, wd); bx(7.0f, 1, 1.05f, 8.8f, 1.95f, 1.6f, wd); for (int i = 0; i < 3; i++) { bx(7.05f, 1.08f + i * 0.29f, 1.6f, 8.75f, 1.32f + i * 0.29f, 1.63f, rgba(0.18f, 0.105f, 0.06f)); bx(7.85f, 1.18f + i * 0.29f, 1.63f, 7.95f, 1.22f + i * 0.29f, 1.66f, rgba(0.3f, 0.22f, 0.1f)); } bx(7.3f, 2.1f, 1.02f, 8.5f, 3.3f, 1.06f, wd); bx(7.38f, 2.18f, 1.02f, 8.42f, 3.22f, 1.07f, rgba(0.03f, 0.04f, 0.045f)); }
        if (r == R_FBED) bed(r, true);
        if (r == R_KIT) { u32 st = rgba(0.22f, 0.22f, 0.21f); bx(5, 1, 1, 8.98f, 1.88f, 1.95f, wd); bx(4.95f, 1.88f, 1, 9, 1.95f, 2, rgba(0.28f, 0.27f, 0.25f)); bx(6.2f, 1.955f, 1.2f, 7.1f, 1.96f, 1.8f, rgba(0.05f, 0.05f, 0.055f)); bx(6.6f, 1.95f, 1.05f, 6.68f, 2.25f, 1.13f, st); bx(6.6f, 2.2f, 1.05f, 6.68f, 2.26f, 1.4f, st); for (int i = 0; i < 4; i++) bx(5.05f + i, 1.08f, 1.95f, 5.95f + i, 1.8f, 1.98f, rgba(0.19f, 0.115f, 0.065f)); bx(1.02f, 1, 1.02f, 1.95f, 2.9f, 1.9f, rgba(0.30f, 0.30f, 0.28f)); bx(1.04f, 2.2f, 1.9f, 1.93f, 2.22f, 1.93f, rgba(0.05f, 0.05f, 0.05f)); bx(1.8f, 1.7f, 1.9f, 1.86f, 2.6f, 1.96f, st);
            bx(4.0f, 1.74f, 4.02f, 6, 1.82f, 4.98f, wd); for (int i = 0; i < 4; i++) bx(4.05f + (i & 1) * 1.8f, 1, 4.07f + (i >> 1) * 0.78f, 4.15f + (i & 1) * 1.8f, 1.74f, 4.17f + (i >> 1) * 0.78f, wd); chair(6.6f, 4.5f, 1, 0); }
        if (r == R_HH) { bx(3.9f, 1.9f, 2.2f, 4, 2.7f, 2.8f, wd); bx(3.89f, 1.97f, 2.27f, 4, 2.63f, 2.73f, rgba(0.06f, 0.06f, 0.05f)); bx(1.0f, 2.5f, 4.1f, 1.06f, 2.6f, 5.7f, wd); for (int i = 0; i < 4; i++) bx(1.06f, 2.45f, 4.25f + i * 0.4f, 1.16f, 2.5f, 4.29f + i * 0.4f, rgba(0.2f, 0.15f, 0.08f)); bx(1.04f, 1.6f, 4.95f, 1.22f, 2.5f, 5.35f, rgba(0.035f, 0.04f, 0.05f)); }
        if (r == R_UNHOUSE) { chair(1.6f, 4.6f, 4, 1); bx(3.9f, 1.9f, 2.2f, 4, 2.7f, 2.8f, wd); bx(3.885f, 2.27f, 2.42f, 4, 2.33f, 2.58f, rgba(0.6f, 0.58f, 0.5f, 0.2f), EMIS); bx(1.04f, 1.3f, 5.95f, 1.22f, 2.2f, 6.35f, rgba(0.035f, 0.04f, 0.05f)); }
        if (r == R_LOOP) loopThings(); if (r == R_DOLL) { model(); chair(2.2f, 10.2f, 1, 0); bx(9.0f, 1, 11.2f, 11.9f, 1.9f, 11.95f, wd); for (int i = 0; i < 5; i++) { float x = 9.3f + i * 0.55f; bx(x - 0.12f, 1.9f, 11.4f, x + 0.12f, 2.25f, 11.6f, rgba(0.1f + 0.05f * i, 0.09f, 0.22f - 0.04f * i)); bx(x - 0.1f, 2.25f, 11.4f, x + 0.1f, 2.47f, 11.6f, rgba(0.40f, 0.33f, 0.27f)); bx(x - 0.055f, 2.35f, 11.39f, x - 0.025f, 2.38f, 11.4f, 0xff000000); bx(x + 0.025f, 2.35f, 11.39f, x + 0.055f, 2.38f, 11.4f, 0xff000000); } } if (r == R_DOLL || r == R_MAZE) strings();
        if (r == R_MAZE) { vec3 p = tinyPos() - w.at(r, 0, 0, 0); bx(p.x - 0.35f, 1, p.z - 0.25f, p.x + 0.35f, 1.55f, p.z + 0.25f, wd); bx(p.x - 0.3f, 1.55f, p.z - 0.2f, p.x + 0.3f, 1.95f, p.z + 0.15f, rgba(0.155f, 0.19f, 0.115f)); bx(p.x - 0.35f, 1.95f, p.z - 0.25f, p.x + 0.35f, 2.05f, p.z + 0.2f, wd); bx(p.x - 0.22f, 2.05f, p.z - 0.15f, p.x + 0.22f, 2.15f, p.z + 0.1f, wd); bx(p.x - 0.07f, 1.56f, p.z + 0.15f, p.x + 0.07f, 1.82f, p.z + 0.165f, s.cellar ? 0xff000000 : rgba(0.15f, 0.095f, 0.06f)); if (!s.cellar) { bx(p.x - 0.1f, 1.62f, p.z + 0.165f, p.x + 0.1f, 1.645f, p.z + 0.175f, rgba(0.3f, 0.2f, 0.1f)); bx(p.x - 0.1f, 1.73f, p.z + 0.165f, p.x + 0.1f, 1.755f, p.z + 0.175f, rgba(0.3f, 0.2f, 0.1f)); } for (int k = -1; k <= 1; k += 2) bx(p.x + k * 0.19f - 0.05f, 1.7f, p.z + 0.15f, p.x + k * 0.19f + 0.05f, 1.82f, p.z + 0.16f, rgba(0.7f, 0.42f, 0.15f, 0.3f), EMIS); }
        if (r == R_CELLAR) for (int i = 0; i < 9; i++) { float z = i & 1 ? 9.9f : 2.1f, x = 16 + i * 0.85f; if (x > 21 && !(i & 1)) continue; float k = 0.4f + 0.7f * hashf(i, 5, 0, 1); vec3 o = w.at(r, x, 1, z + (i & 1 ? -0.6f : 0.6f)); vec3 u = V(0.05f * (i % 3 - 1), 2.0f, (i & 1) ? 0.55f : -0.55f); obox(o, V(0.86f, 0, 0), u, V(0, 0, 0.07f), i % 3 == 0 ? rgba(0.28f * k, 0.26f * k, 0.22f * k) : i % 3 == 1 ? rgba(0.15f * k, 0.09f * k, 0.06f * k) : rgba(0.1f * k, 0.155f * k, 0.21f * k), World::li(w.lightAt(o + V(0.4f, 1, 0)), 0.9f)); }
        if (r == R_EYE) { vec3 c = w.at(r, 13, 3.0f, 3.5f), d = norm(eye() - c); if (room != r) d = V(-1, 0, 0); for (int i = -14; i < 14; i++) for (int j = -8; j < 8; j++) { float a = (i + 0.5f) / 14, b = (j + 0.5f) / 8, lid = 0.92f * sqrtf(tmax(0.0f, 1 - a * a * 0.9f)); float bl = fmodf(time, 7.0f) < 0.22f ? 0.08f : 1; if (fabsf(b) > lid * bl) continue; float px = a * 5.0f - d.z * 3.2f, py = b * 2.9f - d.y * 5.0f, R = sqrtf(px * px + py * py); u32 k = R < 0.75f ? rgba(0, 0, 0, 0) : R < 1.75f ? rgba(0.10f + 0.12f * hashf(i, j, 0, 2), 0.20f, 0.16f, 0.35f) : rgba(0.46f, 0.42f - 0.1f * fabsf(a), 0.36f - 0.16f * fabsf(a), 0.32f); vec3 o = c + V(0, b * 2.9f, a * 5.0f); quad(o, o + V(0, 0, 0.36f), o + V(0, 0.37f, 0.36f), o + V(0, 0.37f, 0), V(-1, 0, 0), k, 0xffffffff, EMIS); } for (int i = 0; i < 3; i++) bx(7.45f, 2, 1 + i * 2.45f, 7.55f, 5, 1.1f + i * 2.45f, wd); bx(7.45f, 3.45f, 1, 7.55f, 3.55f, 6, wd); }
        if (r == R_LAND) { vec3 n = dirN(w.doors[D_LA_CO].dir), rt = dirN(w.doors[D_LA_CO].dir + 3); for (int i = 0; i < 5; i++) { vec3 p = dialPos(i); char t[2] = { DIAL[s.dial[i]], 0 }; u32 li = World::li(w.lightAt(p + n * 0.3f), 1); obox(p - rt * 0.17f - V(0, 0.2f, 0) - n * 0.02f, rt * 0.34f, V(0, 0.4f, 0), n * 0.04f, rgba(0.05f, 0.045f, 0.04f), li); text3(p - rt * 0.08f + V(0, 0.135f, 0) + n * 0.026f, rt, V(0, 1, 0), n, 0.03f, t, s.codeOk ? rgba(0.4f, 0.75f, 0.5f, 0.3f) : rgba(0.75f, 0.65f, 0.45f, 0.2f), EMIS); } }
        for (auto& q : sh) if (q.on && q.room == r) shade(q); rr[r].n = (u32)fi.dyn.size() - rr[r].a;
    }

    // ================================================================ looking through doors
    static void setv(float* o, vec3 v, float w4) { o[0] = v.x; o[1] = v.y; o[2] = v.z; o[3] = w4; }
    int VW = 1280, VH = 720;
    void cmd(int pipe, int st, int view, int buf, u32 first, u32 count, Rect sc, bool nd = false) { Cmd c = { pipe, st, view, buf, first, count, sc, nd }; fi.cmds.push_back(c); }
    void look(const Cam& c, vec3 lamp, int r, int ex, int from, int lvl, Rect sc) {
        int vi = (int)fi.views.size(); ViewU U; memset(&U, 0, sizeof U); const Room& q = w.rooms[r];
        { float ix = 1 / c.tx, iy = -1 / c.ty, A = c.zf / (c.zf - c.zn), B = -c.zn * c.zf / (c.zf - c.zn); const float *R = &c.r.x, *Up = &c.u.x, *F = &c.f.x; for (int k = 0; k < 3; k++) { U.vp[k * 4] = R[k] * ix; U.vp[k * 4 + 1] = Up[k] * iy; U.vp[k * 4 + 2] = F[k] * A; U.vp[k * 4 + 3] = F[k]; } U.vp[12] = -dot(c.r, c.pos) * ix; U.vp[13] = -dot(c.u, c.pos) * iy; U.vp[14] = -dot(c.f, c.pos) * A + B; U.vp[15] = -dot(c.f, c.pos); }
        float fl = 0.93f + 0.07f * sinf(time * 9.1f) * sinf(time * 5.3f), jit = hashf((int)(time * 16), 1, 1, 3); if (fear > 0.3f || draft > 0.5f) fl *= 1 - 0.45f * tmax(fear, draft * 0.6f) * jit; float lp = lampF * fl * (r == R_FIRST ? 0.0f : 1.0f);
        setv(U.cam, c.pos, time); setv(U.fog, q.fog, q.dens); setv(U.lamp, lamp, lp * 1.25f); float bk = 1; if (fear > 0.25f && r != R_UNDER && r != R_FIRST) bk = 1 - 0.55f * fear * hashf((int)(time * 11), 2, 5, 3); if (r != R_UNDER && r != R_FIRST && time > 5 && hashf((int)(time / 1.3f), r, 7, 5) < 0.06f) bk *= 0.35f + 0.5f * hashf((int)(time * 14), r, 8, 5); setv(U.lampCol, V(1.0f, 0.66f, 0.36f), bk); setv(U.right, c.r, c.tx); setv(U.up, c.u, c.ty); setv(U.fwd, c.f, 0); U.misc[0] = lantern ? 1.0f : 0.0f; U.misc[1] = fear; U.misc[2] = (float)q.sky; U.misc[3] = -1;
        if (ex >= 0) { const Door& e = w.doors[ex]; vec3 n = dirN(e.dir); setv(U.clip, n, -dot(n, e.c) + 0.001f); setv(U.pc, e.c, e.w * 0.5f); setv(U.pr, dirN(e.dir + 1), e.h); U.misc[3] = e.arch ? 1.0f : w.doors[w.doors[from].own].open; } else U.clip[3] = 1;
        fi.views.push_back(U); buildRoom(r); cmd(P_SKY, lvl, vi, -1, 0, 3, sc); cmd(P_WORLD, lvl, vi, r * 2, 0, 0, sc); cmd(P_WORLD, lvl, vi, r * 2 + 1, 0, 0, sc); cmd(P_WORLD, lvl, vi, -1, rr[r].a, rr[r].n, sc);
        for (int i = 0; i < D_N; i++) { const Door& d = w.doors[i]; if (!d.exists || d.room != r || (i == ex && w.doors[ex].link != from)) continue; if (i == D_BED_W && i == ex) continue; if (!leafD[i]) leaf(i); if (leafR[i].n) cmd(P_WORLD, lvl, vi, -1, leafR[i].a, leafR[i].n, sc); }
        for (int i = 0; i < D_N; i++) {
            const Door& d = w.doors[i]; if (!d.exists || d.room != r || d.hidden || d.link < 0 || i == ex) continue; float op = d.arch ? 1.0f : w.doors[d.own].open; if (op < 0.02f) continue; vec3 n = dirN(d.dir), rt = dirN(d.dir + 1); float dist = dot(c.pos - d.c, n); if (dist <= 0.0f) continue;
            // where it is on screen
            float x0 = 9e9f, y0 = 9e9f, x1 = -9e9f, y1 = -9e9f; int behind = 0; for (int k = 0; k < 4; k++) { vec3 p = d.c + rt * ((k & 1 ? 0.5f : -0.5f) * d.w) + V(0, k & 2 ? d.h : 0, 0) - c.pos; float z = dot(p, c.f); if (z < 0.05f) { behind++; continue; } float X = (dot(p, c.r) / (z * c.tx) * 0.5f + 0.5f) * VW, Y = (0.5f - dot(p, c.u) / (z * c.ty) * 0.5f) * VH; x0 = tmin(x0, X); x1 = tmax(x1, X); y0 = tmin(y0, Y); y1 = tmax(y1, Y); }
            if (behind == 4 && dist > 0.6f) continue; Rect sr = sc; if (!behind) { int a = tmax(sc.x, (int)floorf(clampf(x0, -1, VW + 1.0f)) - 1), b = tmax(sc.y, (int)floorf(clampf(y0, -1, VH + 1.0f)) - 1), e = tmin(sc.x + sc.w, (int)ceilf(clampf(x1, -1, VW + 1.0f)) + 1), f = tmin(sc.y + sc.h, (int)ceilf(clampf(y1, -1, VH + 1.0f)) + 1); if (e <= a || f <= b) continue; sr.x = a; sr.y = b; sr.w = e - a; sr.h = f - b; }
            u32 first = (u32)fi.dyn.size(); float hw = d.w * 0.5f; vec3 up = V(0, d.h, 0), a = d.c - rt * hw, b = d.c + rt * hw; if (dist > 0.7f) quad(a, b, b + up, a + up, n, 0xff000000, 0, FLAT);            // right up against it the opening becomes a shallow box, so the near plane can't cut a hole in it
            else { vec3 bk = n * -0.3f, y = up; quad(a + bk, b + bk, b + bk + y, a + bk + y, n, 0xff000000, 0, FLAT); quad(a, a + bk, a + bk + y, a + y, n, 0xff000000, 0, FLAT); quad(b, b + bk, b + bk + y, b + y, n, 0xff000000, 0, FLAT); quad(a, b, b + bk, a + bk, n, 0xff000000, 0, FLAT); quad(a + y, b + y, b + bk + y, a + bk + y, n, 0xff000000, 0, FLAT); }
            u32 cnt = (u32)fi.dyn.size() - first;
            if (lvl >= 5 || fi.views.size() >= 40 || sr.w * sr.h < 12) { cmd(P_WORLD, lvl, vi, -1, first, cnt, sr); continue; }
            cmd(P_MARK, lvl, vi, -1, first, cnt, sr); cmd(P_FAR, lvl + 1, vi, -1, first, cnt, sr);
            Cam k = c; int t = d.link; k.pos = w.through(i, t, c.pos); k.r = w.through(i, t, c.r, true); k.u = w.through(i, t, c.u, true); k.f = w.through(i, t, c.f, true); look(k, w.through(i, t, lamp), w.doors[t].room, t, i, lvl + 1, sr);
            cmd(P_BACK, lvl + 1, vi, -1, first, cnt, sr);
        }
        if (!q.mesh[1].empty()) cmd(P_BLEND, lvl, vi, r * 2 + 1, 0, 0, sc);
    }
    Cam camera(int W, int H) const { Cam c; c.pos = eye() - V(0, stepLift, 0); c.f = dirFrom(yaw, pitch); c.r = dirFrom(yaw + PI / 2, 0); c.u = cross(c.r, c.f); float roll = sinf(bob * 0.5f) * 0.006f + (takenT >= 0 ? sinf(takenT * 9) * 0.05f : 0); vec3 r = c.r * cosf(roll) + c.u * sinf(roll); c.u = c.u * cosf(roll) - c.r * sinf(roll); c.r = r; float fov = 74 - (takenT >= 0 ? 26 * smooth(0, 1.8f, takenT) : 0); c.ty = tanf(fov * PI / 360); c.tx = c.ty * W / H; c.zn = 0.03f; c.zf = 260; return c; }
    void draw(int W, int H, bool hand = true) {
        VW = W; VH = H; fi.w = W; fi.h = H; fi.views.clear(); fi.cmds.clear(); fi.dyn.clear(); fi.ui.clear(); memset(rd, 0, sizeof rd); memset(leafD, 0, sizeof leafD); Cam c = camera(W, H); Rect full = { 0, 0, W, H };
        vec3 hp = c.pos + c.r * 0.27f - c.u * (0.25f - 0.012f * sinf(bob)) + c.f * 0.46f; vec3 lamp = c.pos + c.r * 0.22f - c.u * 0.12f + c.f * 0.12f; if (!w.los(c.pos, lamp)) lamp = c.pos; look(c, lamp, room, -1, -1, 0, full);
        if (hand && room != R_FIRST) { u32 a = (u32)fi.dyn.size(); u32 li = lantern ? World::li(V(0.9f, 0.62f, 0.36f), 1) : World::li(w.lightAt(c.pos) * 1.2f, 1); vec3 r = c.r * 0.9f + c.f * 0.35f; r = norm(r); vec3 u = c.u, f = norm(cross(u, r)); auto B = [&](float x0, float y0, float z0, float x1, float y1, float z1, u32 col, u32 t = FLAT) { obox(hp + r * x0 + u * y0 + f * z0, r * (x1 - x0), u * (y1 - y0), f * (z1 - z0), col, li, t); }; u32 ir = rgba(0.10f, 0.085f, 0.06f); float g = 0.045f; B(-0.055f, -0.09f, -0.055f, 0.055f, -0.07f, 0.055f, ir); B(-0.055f, 0.055f, -0.055f, 0.055f, 0.075f, 0.055f, ir); B(-0.03f, 0.075f, -0.03f, 0.03f, 0.095f, 0.03f, ir); for (int i = 0; i < 4; i++) { float x = i & 1 ? g : -g - 0.01f, z = i & 2 ? g : -g - 0.01f; B(x, -0.07f, z, x + 0.01f, 0.055f, z + 0.01f, ir); } B(-0.013f, -0.07f, -0.013f, 0.013f, -0.035f, 0.013f, rgba(0.4f, 0.36f, 0.28f)); if (lampF > 0.05f) { float fl = 0.03f + 0.012f * sinf(time * 13); B(-0.011f, -0.035f, -0.011f, 0.011f, fl * lampF, 0.011f, rgba(1, 0.62f, 0.2f, 0.85f), EMIS); }
            B(-0.035f, 0.12f, -0.02f, 0.05f, 0.155f, 0.03f, rgba(0.27f, 0.19f, 0.14f)); B(0.03f, 0.03f, -0.03f, 0.09f, 0.14f, 0.03f, rgba(0.27f, 0.19f, 0.14f)); B(-0.05f, 0.095f, -0.004f, -0.042f, 0.13f, 0.004f, ir); B(0.042f, 0.095f, -0.004f, 0.05f, 0.13f, 0.004f, ir); B(-0.05f, 0.125f, -0.004f, 0.05f, 0.133f, 0.004f, ir); B(0.05f, -0.22f, -0.04f, 0.12f, 0.07f, 0.03f, rgba(0.06f, 0.065f, 0.085f));
            cmd(P_WORLD, 0, 0, -1, a, (u32)fi.dyn.size() - a, full, true); }
        fi.fade = fade; fi.fear = clampf(fear, 0, 1); fi.time = time; fi.taken = takenT >= 0 ? smooth(0.6f, 2.2f, takenT) * 0.8f : 0;
    }

    // ================================================================ flat things
    void rect(float x, float y, float ww, float h, u32 c) { UiV v[6] = { { x, y, c }, { x + ww, y, c }, { x + ww, y + h, c }, { x, y, c }, { x + ww, y + h, c }, { x, y + h, c } }; fi.ui.insert(fi.ui.end(), v, v + 6); }
    void text(float x, float y, float sc, const char* t, u32 c, int n = 9999, bool shadow = true) { x = floorf(x); y = floorf(y); if (shadow) { u32 sh2 = (c >> 24) * 3 / 4 << 24; jambRuns(t, n, [&](int a, int b, int ww) { rect(x + (a + 1) * sc, y + (b + 1) * sc, ww * sc, sc, sh2); }); } jambRuns(t, n, [&](int a, int b, int ww) { rect(x + a * sc, y + b * sc, ww * sc, sc, c); }); }
    void textC(float cx, float y, float sc, const char* t, u32 c) { text(cx - jambWidth(t) * sc * 0.5f, y, sc, t, c); }
    float wrap(float x, float y, float sc, float maxW, const char* t, u32 c, bool draw_, bool center = false, bool shadow = true) {
        const char* p = t; while (*p) { int n = 0, last = 0; while (p[n] && p[n] != '\n') { if (p[n] == ' ') last = n; if (jambWidth(p, n + 1) * sc > maxW && last) { n = last; break; } n++; } if (draw_ && n) text(center ? x + (maxW - jambWidth(p, n) * sc) * 0.5f : x, y, sc, p, c, n, shadow); y += 13 * sc; p += n; if (*p == ' ' || *p == '\n') p++; } return y; }
    void hud() {
        float W = (float)VW, H = (float)VH; int S = tmax(1, (int)(H / 360 + 0.35f)); auto al = [](float a) { return (u32)(clampf(a, 0, 1) * 255) << 24; }; const u32 ink = 0x00d2dce4;
        if (ending) { static const char* T[4] = { "", "You closed it from the outside.\n\nIn the bed, somebody who looks like you turns over and goes on sleeping. The house has five doors. You count them. You are counting them from the wrong side.", "You get in. The covers are still warm.\n\nBehind you the door stands a little way open. You left it like that. Something had to let you out.", "There is no house behind you. There never was a sixth door.\n\nYou leave the frame standing in the grass with nothing in it, and you don't look back, and so nothing follows." }; static const char* N[4] = { "", "ENDING ONE - SHUT", "ENDING TWO - AJAR", "ENDING THREE - OUTSIDE" };
            if (endT > 1.6f) wrap(W * 0.5f - 230 * S, H * 0.28f, (float)S, 460.0f * S, T[ending], ink | al((endT - 1.6f) * 0.7f), true, true); if (endT > 5) textC(W * 0.5f, H * 0.70f, S * 2.0f, N[ending], 0x004878d0 | al((endT - 5) * 0.7f)); if (endT > 7) { char b[80]; int n = (s.endings & 1) + (s.endings >> 1 & 1) + (s.endings >> 2 & 1); snprintf(b, sizeof b, "%d of 3 endings     press E", n); textC(W * 0.5f, H * 0.70f + 34 * S, (float)S, b, ink | al(0.55f)); } return; }
        if (noteOpen >= 0) { const char* t = notes[noteOpen].text; float pw = 330.0f * S, pad = 26.0f * S, ts = (float)S * 1.0f; float h = wrap(0, 0, ts, pw - pad * 2, t, 0, false) + pad * 2; float x = floorf(W / 2 - pw / 2), y = floorf(H / 2 - h / 2); rect(0, 0, W, H, 0x90000000); rect(x + 5 * S, y + 6 * S, pw, h, 0x90000000); rect(x, y, pw, h, rgba(0.80f, 0.76f, 0.64f)); rect(x, y, pw, (float)S, rgba(0.92f, 0.88f, 0.76f)); rect(x, y + h - S, pw, (float)S, rgba(0.55f, 0.50f, 0.40f)); for (int i = 0; i < 26; i++) rect(floorf(x + hashf(i, noteOpen, 1, 4) * (pw - 8 * S)), floorf(y + hashf(i, noteOpen, 2, 4) * (h - 6 * S)), (float)S * (1 + i % 4), (float)S, rgba(0.55f, 0.46f, 0.33f, 0.35f)); wrap(x + pad, y + pad, ts, pw - pad * 2, t, rgba(0.13f, 0.10f, 0.10f), true, false, false); return; }
        if (takenT < 0) { rect(floorf(W / 2) - 1, floorf(H / 2) - 1, 2, 2, act.kind ? 0xe0d8e4ec : 0x60b0b8c0); if (act.kind) textC(W * 0.5f, H * 0.5f + 26 * S, (float)S, act.prompt, ink | al(0.92f)); }
        if (msgT > 0) wrap(W * 0.5f - 220 * S, H * 0.74f, (float)S, 440.0f * S, msg.c_str(), ink | al(msgT), true, true); if (thoughtT > 0) wrap(W * 0.5f - 220 * S, H * 0.13f, (float)S, 440.0f * S, thought(), 0x0098c0d8 | al(thoughtT), true, true);
        if (nameT > 0) { float a = tmin(nameT, 4 - nameT + 0.6f); textC(W * 0.5f, H * 0.32f, S * 2.0f, nameS, ink | al(a * 0.8f)); }
        float x = 14.0f * S, y = H - 24.0f * S; for (int k = 0; k < 3; k++) if (s.knob[k] == -1) { u32 c = KNOBC[k]; u32 br = 0xff000000 | tmin(255u, (c & 255) * 2) | tmin(255u, (c >> 8 & 255) * 2) << 8 | tmin(255u, (c >> 16 & 255) * 2) << 16; rect(x + 2 * S, y, 6.0f * S, 10.0f * S, br); rect(x, y + 2 * S, 10.0f * S, 6.0f * S, br); text(x + 15 * S, y, (float)S, KNOBN[k], ink | al(k == sel ? 0.9f : 0.4f)); x += (24 + jambWidth(KNOBN[k])) * S; }
        int nh = 0; for (int i = 0; i < 3; i++) nh += s.hinge[i]; if (nh && !(s.placed[0] && s.placed[1] && s.placed[2])) { for (int i = 0; i < 3; i++) { float hx = W - (62 - i * 17) * S; u32 c = s.hinge[i] ? s.placed[i] ? 0x70306890u : 0xff4a86b8u : 0x40808080u; rect(hx, y, 5.0f * S, 11.0f * S, c); rect(hx + 8 * S, y, 5.0f * S, 11.0f * S, c); rect(hx + 5 * S, y - S, 3.0f * S, 13.0f * S, c); } }
    }
};
