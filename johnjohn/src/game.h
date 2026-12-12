// game.h - the player, items, bladders, crafting, the creatures you grow, and everything drawn each frame.
#pragma once
#include "render.h"
#include "audio.h"

struct Input {
    bool key[256], pressed[256]; bool lmb, rmb, lmbHit, rmbHit; float mdx, mdy; int wheel; float mx, my; bool captured;
    void endFrame() { memset(pressed, 0, sizeof pressed); lmbHit = rmbHit = false; mdx = mdy = 0; wheel = 0; }
};

struct Recipe { u8 out; int outN; u8 in[4]; int inN[4]; const char* note; };
static const Recipe RECIPES[] = {
    { BONEBRICK, 4, { BONE }, { 2 }, "sturdy building block" },
    { MUSCLE,    1, { FLESH }, { 3 }, "knit flesh into muscle" },
    { BLADDER,   1, { SKIN, HAIR }, { 4, 2 }, "storage: haulers and digesters use it" },
    { HEART,     1, { BLOOD, MUSCLE, MARROW }, { 3, 2, 1 }, "place on 2 body blocks to wake a creature" },
    { STOMACH,   1, { FLESH, GRISTLE, FAT }, { 4, 2, 2 }, "body block for a digester" },
    { PUS,       2, { FAT, BLOOD }, { 1, 1 }, "glowing lamp block" },
    { BRAIN,     1, { I_ICHOR, TEETH, EYE, MARROW }, { 12, 8, 4, 6 }, "THE SOVEREIGN BRAIN. place it to win" },
};
static const int NRECIPES = sizeof RECIPES / sizeof RECIPES[0];

enum CType { C_GNAWER, C_HAULER, C_BROODER, C_DIGESTER, C_COUNT };
static const char* CNAME[C_COUNT] = { "Gnawer", "Hauler", "Brooder", "Digester" };
static const char* CDESC[C_COUNT] = { "quarries the meat around it", "carries loose drops into a bladder", "lays blood, fat and marrow", "turns raw meat in a bladder into ichor" };
static bool isRaw(int t) { return t == SKIN || t == FLESH || t == FAT || t == HAIR || t == GRISTLE; }

struct Item { vec3 p, v; u8 type; int n; float age, spin, claimT; int claimed; bool alive; };
struct Bladder { int x, y, z; int c[I_COUNT]; int total() const { int s = 0; for (int i = 0; i < I_COUNT; i++) s += c[i]; return s; } };
struct Creature { int type, body, id; vec3 p, home; float yaw, timer, walk, chew, gy; int state, tx, ty, tz, itemTarget, bladder; int carry[I_COUNT]; float idleT; vec3 goal; bool hasGoal; };
struct Particle { vec3 p, v; float life, size; u8 type; };
struct Toast { char s[160]; float t; u32 col; };

struct Game {
    World w; Mesher mesher; Renderer* R; Audio* A; Input* in;
    vec3 pos, vel; float yaw = 0, pitch = 0, eyeOff = 0, bob = 0, stepT = 0; bool onGround = false, inBlood = false, headInBlood = false, fly = false;
    int inv[I_COUNT]; int selType = 0; float mineT = 0; int mineB[3] = { 0, 0, 0 }; bool mining = false; float swing = 0;
    std::vector<Item> items; std::vector<Bladder> bladders; std::vector<Creature> cr; std::vector<Particle> parts; std::vector<Toast> toasts;
    float time = 0, beatT = 0, pulse = 0; bool won = false; float wonT = 0; int nextId = 1;
    bool craftOpen = false, helpOpen = false; int craftHover = -1; float saveT = 0; float autoSave = 0;
    bool haveTarget = false; int tgt[3], tgtPrev[3]; int tgtCreature = -1;
    std::vector<VV> dyn, dynLiq; std::vector<UiV> ui; std::vector<VV> tmpOp, tmpLq; std::vector<Chunk*> drawList;
    static const int RAD = 7;
    char savePath[MAX_PATH];

    // ------------------------------------------------------------------------------------------ setup / save
    void toast(u32 col, const char* fmt, ...) { Toast t; va_list a; va_start(a, fmt); vsnprintf(t.s, sizeof t.s, fmt, a); va_end(a); t.t = 6; t.col = col; toasts.push_back(t); if (toasts.size() > 6) toasts.erase(toasts.begin()); }
    void spawnPlayer() {
        for (int r = 0; r < 400; r += 3) { int x = r * 7 % 200 - 100 + r, z = r * 13 % 200 - 100; int h = (int)terrainHeight(x, z); if (h > SEA + 2) { pos = V(x + 0.5f, (float)h + 0.2f, z + 0.5f); return; } }
        pos = V(0.5f, 60, 0.5f);
    }
    void newWorld(u32 seed) {
        for (auto& kv : w.map) { R->freeMesh(kv.second->mesh[0]); R->freeMesh(kv.second->mesh[1]); delete kv.second; }
        w.map.clear(); w.saved.clear(); items.clear(); bladders.clear(); cr.clear(); parts.clear();
        g_seed = seed; memset(inv, 0, sizeof inv); won = false; wonT = 0; time = 0; vel = V(0, 0, 0); yaw = 0.6f; pitch = -0.1f; fly = false;
        spawnPlayer(); selType = 0;
        toast(0xffd0d0ff, "You wake on the skin of the world. It is breathing.");
        toast(0xffb0e0ff, "Chew meat (LMB), craft (TAB), build a Heart on two body blocks to wake a creature.");
    }
    template<class T> static void wr(FILE* f, const T& v) { fwrite(&v, sizeof v, 1, f); }
    template<class T> static bool rd(FILE* f, T& v) { return fread(&v, sizeof v, 1, f) == 1; }
    void spawnCreature(int type, int x, int z, int body) {
        Creature c = {}; c.type = type; c.body = body; c.id = nextId++; c.p = V(x + 0.5f, groundAt(x + 0.5f, z + 0.5f, CH - 3), z + 0.5f); c.home = c.p; c.yaw = rnd(0, 6); c.itemTarget = -1; c.bladder = -1; c.gy = c.p.y; cr.push_back(c);
    }
    void save() {
        if (noSave) return;
        FILE* f = fopen(savePath, "wb"); if (!f) { toast(0xff8080ff, "Could not save to %s", savePath); return; }
        u32 magic = 0x31304A4A; wr(f, magic); wr(f, g_seed); wr(f, pos); wr(f, yaw); wr(f, pitch); wr(f, inv); wr(f, won); wr(f, time); wr(f, nextId);
        u32 n = (u32)cr.size(); wr(f, n); for (auto& c : cr) wr(f, c);
        n = (u32)bladders.size(); wr(f, n); for (auto& b : bladders) wr(f, b);
        n = 0; for (auto& kv : w.map) if (kv.second->modified) n++; for (auto& kv : w.saved) if (!w.find((int)(kv.first >> 32), (int)(u32)kv.first)) n++;
        wr(f, n);
        for (auto& kv : w.map) if (kv.second->modified) { wr(f, kv.second->cx); wr(f, kv.second->cz); fwrite(kv.second->b, sizeof kv.second->b, 1, f); }
        for (auto& kv : w.saved) { int cx = (int)(kv.first >> 32), cz = (int)(u32)kv.first; if (w.find(cx, cz)) continue; wr(f, cx); wr(f, cz); fwrite(kv.second.data(), kv.second.size(), 1, f); }
        fclose(f); saveT = 2.5f;
    }
    bool load() {
        FILE* f = fopen(savePath, "rb"); if (!f) return false; u32 magic = 0; if (!rd(f, magic) || magic != 0x31304A4A) { fclose(f); return false; }
        newWorld(0); toasts.clear();
        rd(f, g_seed); rd(f, pos); rd(f, yaw); rd(f, pitch); rd(f, inv); rd(f, won); rd(f, time); rd(f, nextId);
        u32 n = 0; rd(f, n); cr.resize(n); for (u32 i = 0; i < n; i++) rd(f, cr[i]);
        rd(f, n); bladders.resize(n); for (u32 i = 0; i < n; i++) rd(f, bladders[i]);
        rd(f, n); for (u32 i = 0; i < n; i++) { int cx, cz; rd(f, cx); rd(f, cz); std::vector<u8> b(CH * CZ * CX); if (fread(b.data(), b.size(), 1, f) != 1) break; w.saved[ckey(cx, cz)] = b; }
        fclose(f); for (auto& c : cr) { c.state = 0; c.timer = 0; c.itemTarget = -1; c.hasGoal = false; }
        toast(0xffd0d0ff, "The meat remembers you. (save loaded)"); return true;
    }
    bool noSave = false;
    void init(Renderer* r, Audio* a, Input* i, bool fresh, u32 seed = 0) {
        R = r; A = a; in = i;
        char exe[MAX_PATH]; GetModuleFileNameA(0, exe, MAX_PATH); char* s = strrchr(exe, '\\'); if (s) s[1] = 0; snprintf(savePath, sizeof savePath, "%sjohnjohn.sav", exe);
        if (seed) { noSave = true; newWorld(seed); }
        else if (fresh || !load()) newWorld(GetTickCount() | 1);
        streamChunks(true);
        if (!fresh && pos.y < 2) spawnPlayer();
        unstick();
    }
    void unstick() { for (int i = 0; i < CH && !boxFree(pos); i++) pos.y += 1; }

    // ------------------------------------------------------------------------------------------ chunks
    void streamChunks(bool all) {
        int pcx = ifloor(pos.x / CX), pcz = ifloor(pos.z / CZ); int gen = all ? 100000 : 3, mesh = all ? 100000 : 6;
        for (int r = 0; r <= RAD + 1 && gen > 0; r++) for (int dz = -r; dz <= r && gen > 0; dz++) for (int dx = -r; dx <= r && gen > 0; dx++) {
            if (abs(dx) != r && abs(dz) != r) continue; if (!w.find(pcx + dx, pcz + dz)) { w.need(pcx + dx, pcz + dz); gen--; }
        }
        for (int r = 0; r <= RAD && mesh > 0; r++) for (int dz = -r; dz <= r && mesh > 0; dz++) for (int dx = -r; dx <= r && mesh > 0; dx++) {
            if (abs(dx) != r && abs(dz) != r) continue; Chunk* c = w.find(pcx + dx, pcz + dz); if (!c || !c->dirty) continue;
            bool nb = true; for (int k = 0; k < 9; k++) if (!w.find(pcx + dx + k % 3 - 1, pcz + dz + k / 3 - 1)) nb = false; if (!nb) continue;
            mesher.build(w, c, tmpOp, tmpLq); R->uploadMesh(c->mesh[0], tmpOp); R->uploadMesh(c->mesh[1], tmpLq); c->dirty = false; c->meshed = true; mesh--;
        }
        drawList.clear();
        for (auto& kv : w.map) { Chunk* c = kv.second; int dx = c->cx - pcx, dz = c->cz - pcz;
            if (abs(dx) > RAD + 2 || abs(dz) > RAD + 2) { if (c->meshed) { R->freeMesh(c->mesh[0]); R->freeMesh(c->mesh[1]); c->meshed = false; c->dirty = true; } continue; }
            if (abs(dx) > RAD || abs(dz) > RAD || !c->meshed) continue;
            vec3 ctr = V(c->cx * CX + 8.0f, 40, c->cz * CZ + 8.0f); vec3 f = dirFrom(yaw, pitch);
            if (dot(ctr - eye(), f) < -48) continue; drawList.push_back(c);
        }
    }

    // ------------------------------------------------------------------------------------------ helpers
    vec3 eye() { return V(pos.x, pos.y + 1.62f + eyeOff, pos.z); }
    int lightAt(vec3 p) { int x = ifloor(p.x), y = ifloor(p.y), z = ifloor(p.z); int t = -1; for (int yy = CH - 1; yy >= 0; yy--) { int b = w.get(x, yy, z); if (b != AIR && b != HAIR) { t = yy; break; } } if (y > t) return 31; return tmax(3, 31 - (t - y) * 3); }
    Bladder* bladderAt(int x, int y, int z) { for (auto& b : bladders) if (b.x == x && b.y == y && b.z == z) return &b; return 0; }
    void dropItem(vec3 p, int type, int n, float kick = 2.5f) {
        if (n <= 0 || type == AIR) return; Item it; it.p = p; it.v = V(rnd(-1, 1) * kick * 0.5f, kick, rnd(-1, 1) * kick * 0.5f); it.type = (u8)type; it.n = n; it.age = 0; it.spin = rnd(0, 6); it.claimed = -1; it.claimT = 0; it.alive = true;
        items.push_back(it); if (items.size() > 700) items.erase(items.begin());
    }
    void burst(vec3 p, int type, int n, float sp = 3) { for (int i = 0; i < n; i++) { Particle q; q.p = p; q.v = V(rnd(-1, 1) * sp, rnd(0.3f, 1.4f) * sp, rnd(-1, 1) * sp); q.life = rnd(0.5f, 1.1f); q.size = rnd(0.03f, 0.08f); q.type = (u8)type; parts.push_back(q); } if (parts.size() > 1500) parts.erase(parts.begin(), parts.begin() + 300); }
    void sfx(int id, vec3 at, float g, float rate = 1) { A->at(id, at - eye(), V(cosf(yaw), 0, sinf(yaw)), g, rate); }
    void breakBlock(int x, int y, int z, bool byPlayer) {
        int b = w.get(x, y, z); if (b == AIR || b == BEDBONE || b == BLOOD) return;
        vec3 c = V(x + 0.5f, y + 0.5f, z + 0.5f);
        if (b == BLADDER) { Bladder* bl = bladderAt(x, y, z); if (bl) { for (int i = 0; i < I_COUNT; i++) if (bl->c[i]) dropItem(c, i, bl->c[i], 3); *bl = bladders.back(); bladders.pop_back(); } }
        // blood flows into the hole if it borders a pool
        int fill = AIR; for (int f = 0; f < 6; f++) if (f != 3 && w.get(x + FACE_N[f][0], y + FACE_N[f][1], z + FACE_N[f][2]) == BLOOD) fill = BLOOD;
        w.set(x, y, z, fill);
        if (w.get(x, y + 1, z) == HAIR) { w.set(x, y + 1, z, AIR); dropItem(V(x + 0.5f, y + 1.5f, z + 0.5f), HAIR, 1); if (w.get(x, y + 2, z) == HAIR) { w.set(x, y + 2, z, AIR); dropItem(V(x + 0.5f, y + 2.5f, z + 0.5f), HAIR, 1); } }
        dropItem(c, BI[b].drop, BI[b].dropN, byPlayer ? 2.5f : 3.5f);
        burst(c, b == BONE || b == TEETH || b == BONEBRICK ? b : BLOOD, 14);
        sfx(S_BREAK, c, byPlayer ? 0.7f : 0.5f, b == BONE || b == TEETH ? 1.4f : 1.0f);
    }

    // ------------------------------------------------------------------------------------------ player physics
    bool boxFree(vec3 p) {
        int x0 = ifloor(p.x - 0.3f), x1 = ifloor(p.x + 0.3f), y0 = ifloor(p.y), y1 = ifloor(p.y + 1.79f), z0 = ifloor(p.z - 0.3f), z1 = ifloor(p.z + 0.3f);
        for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) if (isSolid(w.get(x, y, z))) return false; return true;
    }
    void moveAxis(int ax, float d) {
        float* pp = &pos.x; float old = pp[ax]; pp[ax] += d; if (boxFree(pos)) return;
        if (ax != 1 && onGround && !fly) {   // step up one block like it's nothing
            vec3 up = pos; up.y = floorf(pos.y + 1.0f) + 0.001f; if (up.y - pos.y <= 1.05f && boxFree(up)) { eyeOff -= up.y - pos.y; pos = up; return; }
        }
        pp[ax] = old; float s = d > 0 ? 1.0f : -1.0f;
        for (int i = 0; i < 20; i++) { pp[ax] += s * fabsf(d) / 20.0f; if (!boxFree(pos)) { pp[ax] -= s * fabsf(d) / 20.0f; break; } }
        (&vel.x)[ax] = 0; if (ax == 1 && d < 0) onGround = true;
    }
    void updatePlayer(float dt) {
        float sens = 0.0022f; if (in->captured && !craftOpen) { yaw += in->mdx * sens; pitch -= in->mdy * sens; pitch = clampf(pitch, -1.55f, 1.55f); }
        vec3 fw = V(sinf(yaw), 0, -cosf(yaw)), rt = V(cosf(yaw), 0, sinf(yaw));
        float mx = 0, mz = 0; bool ctl = !craftOpen || true;
        if (ctl) { if (in->key['W']) mz += 1; if (in->key['S']) mz -= 1; if (in->key['D']) mx += 1; if (in->key['A']) mx -= 1; }
        vec3 wish = fw * mz + rt * mx; float wl = len(wish); if (wl > 0) wish = wish * (1 / wl);
        int fb = w.get(ifloor(pos.x), ifloor(pos.y + 0.3f), ifloor(pos.z)); inBlood = fb == BLOOD; headInBlood = w.get(ifloor(pos.x), ifloor(pos.y + 1.62f), ifloor(pos.z)) == BLOOD;
        bool sprint = in->key[VK_SHIFT] != 0; float speed = fly ? (sprint ? 22.0f : 11.0f) : (inBlood ? 2.6f : (sprint ? 7.2f : 4.6f));
        if (fly) {
            vec3 v = wish * speed; if (in->key[VK_SPACE]) v.y += speed; if (in->key[VK_CONTROL] || in->key['C']) v.y -= speed;
            vel = V(lerpf(vel.x, v.x, 1 - expf(-10 * dt)), lerpf(vel.y, v.y, 1 - expf(-10 * dt)), lerpf(vel.z, v.z, 1 - expf(-10 * dt)));
        } else {
            float acc = onGround ? 14.0f : (inBlood ? 5.0f : 3.0f);
            vel.x = lerpf(vel.x, wish.x * speed, 1 - expf(-acc * dt)); vel.z = lerpf(vel.z, wish.z * speed, 1 - expf(-acc * dt));
            if (inBlood) { vel.y -= 6.0f * dt; vel.y *= expf(-2.5f * dt); if (in->key[VK_SPACE]) vel.y = tmin(vel.y + 16.0f * dt, 3.2f); }
            else { vel.y -= 24.0f * dt; if (in->key[VK_SPACE] && onGround) { vel.y = 8.2f; onGround = false; } }
            vel.y = tmax(vel.y, -40.0f);
        }
        bool wasGround = onGround; onGround = false;
        vec3 d = vel * dt; int steps = 1 + (int)(len(d) / 0.3f);
        for (int i = 0; i < steps; i++) { moveAxis(1, d.y / steps); moveAxis(0, d.x / steps); moveAxis(2, d.z / steps); }
        if (!wasGround && onGround && !fly) sfx(S_STEP, pos, 0.5f, 0.7f);
        eyeOff = approach(eyeOff, 0, dt * 6) * expf(-dt * 10);
        float hs = sqrtf(vel.x * vel.x + vel.z * vel.z);
        if (onGround && hs > 0.5f) { stepT += hs * dt; bob += hs * dt * 2.2f; if (stepT > 2.1f) { stepT = 0; sfx(inBlood ? S_SPLASH : S_STEP, pos, inBlood ? 0.25f : 0.35f, 0.8f + rnd() * 0.4f); } }
        if (pos.y < -20) { spawnPlayer(); vel = V(0, 0, 0); }
        A->under = headInBlood ? 1.0f : 0.0f;
    }

    // ------------------------------------------------------------------------------------------ interaction
    int ownedPlaceables(int* list) { int n = 0; for (int t = 1; t < I_COUNT; t++) if (inv[t] > 0 && BI[t].placeable) list[n++] = t; return n; }
    bool rayCreature(vec3 o, vec3 d, float maxD, int& who, float& dist) {
        who = -1; dist = maxD; for (size_t i = 0; i < cr.size(); i++) { vec3 c = cr[i].p + V(0, 0.6f, 0); vec3 oc = c - o; float t = dot(oc, d); if (t < 0 || t > dist) continue; vec3 cl = o + d * t; if (len(cl - c) < 0.75f) { who = (int)i; dist = t; } } return who >= 0;
    }
    void interact(float dt) {
        vec3 e = eye(), d = dirFrom(yaw, pitch);
        haveTarget = w.raycast(e, d, 6.0f, tgt, tgtPrev);
        float bd = haveTarget ? len(V(tgt[0] + 0.5f, tgt[1] + 0.5f, tgt[2] + 0.5f) - e) : 99; int who; float cd;
        tgtCreature = rayCreature(e, d, tmin(6.0f, bd), who, cd) ? who : -1;
        if (craftOpen || !in->captured) { mining = false; return; }
        int list[I_COUNT]; int n = ownedPlaceables(list);
        if (n) { int cur = 0; for (int i = 0; i < n; i++) if (list[i] == selType) cur = i;
            if (in->wheel) { cur = ((cur - in->wheel) % n + n) % n; A->ui(S_UI, 0.2f); }
            for (int k = 0; k < 9; k++) if (in->pressed['1' + k] && k < n) { cur = k; A->ui(S_UI, 0.2f); }
            selType = list[cur]; } else selType = 0;

        if (in->lmb) {
            swing += dt * 9;
            if (tgtCreature >= 0) {
                if (!mining || mineB[0] != -1000 - tgtCreature) { mining = true; mineT = 0; mineB[0] = -1000 - tgtCreature; }
                mineT += dt / 0.8f; if (fmodf(mineT, 0.3f) < dt / 0.8f) sfx(S_SQUELCH, cr[tgtCreature].p, 0.4f);
                if (mineT >= 1) {   // dismantle the creature, getting its parts back
                    Creature& c = cr[tgtCreature]; vec3 p = c.p + V(0, 0.8f, 0);
                    dropItem(p, HEART, 1); dropItem(p, c.body, 2); for (int i = 0; i < I_COUNT; i++) if (c.carry[i]) dropItem(p, i, c.carry[i]);
                    burst(p, BLOOD, 40, 4); sfx(S_BREAK, p, 0.9f, 0.7f); toast(0xffa0a0ff, "You took the %s apart.", CNAME[c.type]);
                    cr.erase(cr.begin() + tgtCreature); mining = false; mineT = 0;
                }
            } else if (haveTarget) {
                if (!mining || mineB[0] != tgt[0] || mineB[1] != tgt[1] || mineB[2] != tgt[2]) { mining = true; mineT = 0; memcpy(mineB, tgt, sizeof mineB); }
                int b = w.get(tgt[0], tgt[1], tgt[2]); float hard = BI[b].hardness;
                float before = mineT; mineT += dt / (hard * 0.9f);
                if (floorf(before * 4) != floorf(mineT * 4)) { sfx(S_CHEW, V(tgt[0] + 0.5f, tgt[1] + 0.5f, tgt[2] + 0.5f), 0.45f, 0.8f + rnd() * 0.4f); burst(V(tgt[0] + 0.5f, tgt[1] + 0.5f, tgt[2] + 0.5f) + d * -0.5f, BLOOD, 3, 1.5f); }
                if (b == BEDBONE) mineT = 0;
                if (mineT >= 1) { breakBlock(tgt[0], tgt[1], tgt[2], true); mining = false; mineT = 0; }
            } else mining = false;
        } else { mining = false; mineT = 0; swing = 0; }

        if (in->rmbHit && haveTarget) {
            int b = w.get(tgt[0], tgt[1], tgt[2]);
            if (b == BLADDER) {
                Bladder* bl = bladderAt(tgt[0], tgt[1], tgt[2]); if (!bl) { Bladder nb = {}; nb.x = tgt[0]; nb.y = tgt[1]; nb.z = tgt[2]; bladders.push_back(nb); bl = &bladders.back(); }
                if (in->key[VK_SHIFT]) { int moved = 0; for (int t = 0; t < I_COUNT; t++) if (isRaw(t) && inv[t]) { bl->c[t] += inv[t]; moved += inv[t]; inv[t] = 0; } toast(0xffc0ffc0, moved ? "Fed %d raw meat into the bladder." : "You have no raw meat (skin, flesh, fat, hair, gristle) to feed it.", moved); A->ui(moved ? S_GURGLE : S_DENY, 0.4f); }
                else { int moved = bl->total(); for (int t = 0; t < I_COUNT; t++) { inv[t] += bl->c[t]; bl->c[t] = 0; } if (moved) { toast(0xffc0ffc0, "Squeezed %d things out of the bladder.", moved); A->ui(S_SQUELCH, 0.6f); } else { toast(0xffc0c0c0, "The bladder is empty. Shift+right click feeds it raw meat."); A->ui(S_DENY, 0.3f); } }
                return;
            }
            if (selType && inv[selType] > 0) {
                int px = tgtPrev[0], py = tgtPrev[1], pz = tgtPrev[2]; int cur = w.get(px, py, pz);
                if ((cur == AIR || cur == BLOOD || cur == HAIR) && py >= 1 && py < CH) {
                    bool blocked = false; if (BI[selType].solid) { float x0 = pos.x - 0.3f, x1 = pos.x + 0.3f, z0 = pos.z - 0.3f, z1 = pos.z + 0.3f; if (x1 > px && x0 < px + 1 && z1 > pz && z0 < pz + 1 && pos.y + 1.79f > py && pos.y < py + 1) blocked = true;
                        for (auto& c : cr) if (ifloor(c.p.x) == px && ifloor(c.p.z) == pz && fabsf(c.p.y - py) < 1.5f) blocked = true; }
                    if (!blocked) {
                        w.set(px, py, pz, selType); inv[selType]--; sfx(S_PLACE, V(px + 0.5f, py + 0.5f, pz + 0.5f), 0.6f, 0.9f + rnd() * 0.2f);
                        if (selType == BLADDER) { Bladder nb = {}; nb.x = px; nb.y = py; nb.z = pz; bladders.push_back(nb); }
                        if (selType == HEART) tryAwaken(px, py, pz);
                        if (selType == BRAIN && !won) { won = true; wonT = 0; A->ui(S_WIN, 0.9f); toast(0xff80ffff, "THE SOVEREIGN BRAIN AWAKENS. The world dreams of you now."); toast(0xffffffff, "You won. Keep building, the meat goes on forever."); }
                    }
                }
            }
        }
    }
    void tryAwaken(int x, int y, int z) {
        int b1 = w.get(x, y - 1, z), b2 = w.get(x, y - 2, z);
        auto boneish = [](int b) { return b == BONE || b == BONEBRICK; };
        int type = -1;
        if (b1 == MUSCLE && b2 == MUSCLE) type = C_GNAWER; else if (boneish(b1) && boneish(b2)) type = C_HAULER; else if (b1 == FAT && b2 == FAT) type = C_BROODER; else if (b1 == STOMACH && b2 == STOMACH) type = C_DIGESTER;
        if (type < 0) { toast(0xffa0d0ff, "The heart beats alone. Put it on 2 Muscle, 2 Bone, 2 Fat or 2 Stomach to wake a creature."); return; }
        w.set(x, y, z, AIR); w.set(x, y - 1, z, AIR); w.set(x, y - 2, z, AIR);
        Creature c = {}; c.type = type; c.body = b1 == BONEBRICK ? BONE : b1; c.id = nextId++; c.p = V(x + 0.5f, (float)(y - 2), z + 0.5f); c.home = c.p; c.yaw = yaw + PI; c.itemTarget = -1; c.bladder = -1; c.gy = c.p.y;
        cr.push_back(c); burst(c.p + V(0, 1, 0), BLOOD, 60, 5); sfx(S_BIRTH, c.p, 1.0f);
        toast(0xff90ff90, "A %s is born! It %s.", CNAME[type], CDESC[type]);
        if (type == C_HAULER && bladders.empty()) toast(0xffa0d0ff, "Haulers need a Bladder nearby to fill.");
        if (type == C_DIGESTER) toast(0xffa0d0ff, "Digesters eat raw meat out of a nearby Bladder and leave Ichor in it.");
    }
    void craft(int i, int times) {
        const Recipe& r = RECIPES[i]; int done = 0;
        for (int k = 0; k < times; k++) { bool ok = true; for (int j = 0; j < 4; j++) if (r.inN[j] && inv[r.in[j]] < r.inN[j]) ok = false; if (!ok) break; for (int j = 0; j < 4; j++) if (r.inN[j]) inv[r.in[j]] -= r.inN[j]; inv[r.out] += r.outN; done++; }
        if (done) { A->ui(S_CRAFT, 0.6f); if (BI[r.out].placeable) selType = r.out; } else A->ui(S_DENY, 0.4f);
    }

    // ------------------------------------------------------------------------------------------ creatures
    float groundAt(float fx, float fz, float fromY) {
        int x = ifloor(fx), z = ifloor(fz); int y0 = ifloor(fromY + 1.6f);
        for (int y = tmin(y0, CH - 1); y >= 0; y--) { int b = w.get(x, y, z); if (isSolid(b)) return y + 1.0f; if (b == BLOOD && w.get(x, y + 1, z) != BLOOD) return y + 0.86f; }
        return 0;
    }
    bool walkTo(Creature& c, vec3 g, float speed, float dt) {
        vec3 d = V(g.x - c.p.x, 0, g.z - c.p.z); float l = len(d);
        if (l < 0.25f) return true;
        float ty = atan2f(d.x, -d.z); c.yaw += wrapAngle(ty - c.yaw) * tmin(1.0f, dt * 6);
        float step = tmin(l, speed * dt); c.p.x += d.x / l * step; c.p.z += d.z / l * step; c.walk += step * 3.2f;
        return false;
    }
    int nearestBladder(vec3 p, float maxD, int needRaw = 0) {
        int best = -1; float bd = maxD; for (size_t i = 0; i < bladders.size(); i++) { Bladder& b = bladders[i]; if (needRaw) { int raw = 0; for (int t = 0; t < I_COUNT; t++) if (isRaw(t)) raw += b.c[t]; if (raw < needRaw) continue; }
            float d = len(V(b.x + 0.5f - p.x, 0, b.z + 0.5f - p.z)); if (d < bd) { bd = d; best = (int)i; } } return best;
    }
    void updateCreature(Creature& c, float dt) {
        c.timer -= dt; c.chew = tmax(0.0f, c.chew - dt);
        switch (c.type) {
        case C_GNAWER: {
            if (c.state == 0 && c.timer <= 0) {   // pick the highest natural block in its pit
                int best = -1000, bx = 0, bz = 0; float bdist = 1e9f; const int RQ = 4;
                for (int dz = -RQ; dz <= RQ; dz++) for (int dx = -RQ; dx <= RQ; dx++) {
                    int x = ifloor(c.home.x) + dx, z = ifloor(c.home.z) + dz; int top = -1, tb = AIR;
                    for (int y = CH - 1; y >= 2; y--) { int b = w.get(x, y, z); if (b != AIR && b != BLOOD) { top = y; tb = b; break; } if (b == BLOOD) break; }
                    if (top < 2 || !BI[tb].natural) continue; float dd = (float)(dx * dx + dz * dz);
                    if (top > best || (top == best && dd < bdist)) { best = top; bx = x; bz = z; bdist = dd; }
                }
                if (best > 0) { c.state = 1; c.tx = bx; c.ty = best; c.tz = bz; } else c.timer = 3;
                if (best <= 0) { c.goal = c.home + V(rnd(-3, 3), 0, rnd(-3, 3)); c.hasGoal = true; }
            }
            if (c.state == 0 && c.hasGoal) { if (walkTo(c, c.goal, 1.2f, dt)) c.hasGoal = false; }
            if (c.state == 1) {
                int b = w.get(c.tx, c.ty, c.tz); if (b == AIR || b == BLOOD || !BI[b].natural) { c.state = 0; break; }
                if (walkTo(c, V(c.tx + 0.5f, 0, c.tz + 0.5f), 2.4f, dt)) { c.state = 2; c.timer = BI[b].hardness * 2.0f + 0.4f; }
            } else if (c.state == 2) {
                int b = w.get(c.tx, c.ty, c.tz); if (b == AIR || b == BLOOD) { c.state = 0; break; }
                c.chew = 0.3f; if (fmodf(c.timer, 0.45f) < dt) { sfx(S_CHEW, c.p, 0.35f, 0.7f + rnd() * 0.3f); burst(V(c.tx + 0.5f, c.ty + 1.0f, c.tz + 0.5f), BLOOD, 2, 1.2f); }
                if (c.timer <= 0) { breakBlock(c.tx, c.ty, c.tz, false); c.state = 0; c.timer = 0.2f; }
            }
        } break;
        case C_HAULER: {
            int cn = 0; for (int i = 0; i < I_COUNT; i++) cn += c.carry[i];
            if (c.state == 0) {   // look for loose drops
                if (c.timer > 0) { if (c.hasGoal && walkTo(c, c.goal, 1.0f, dt)) c.hasGoal = false; break; }
                int best = -1; float bd = 14; for (size_t i = 0; i < items.size(); i++) { Item& it = items[i]; if (!it.alive || it.age < 0.6f || (it.claimed >= 0 && time - it.claimT < 10)) continue; float dh = len(V(it.p.x - c.home.x, 0, it.p.z - c.home.z)); if (dh > 14) continue; float d = len(it.p - c.p); if (d < bd) { bd = d; best = (int)i; } }
                if (best >= 0 && cn < 32) { c.itemTarget = best; items[best].claimed = c.id; items[best].claimT = time; c.state = 1; }
                else if (cn > 0) c.state = 2;
                else { c.timer = 1.5f; c.goal = c.home + V(rnd(-3, 3), 0, rnd(-3, 3)); c.hasGoal = true; }
            } else if (c.state == 1) {
                if (c.itemTarget < 0 || c.itemTarget >= (int)items.size() || !items[c.itemTarget].alive || items[c.itemTarget].claimed != c.id) { c.state = 0; c.itemTarget = -1; break; }
                Item& it = items[c.itemTarget];
                walkTo(c, it.p, 3.2f, dt);
                if (len(V(it.p.x - c.p.x, 0, it.p.z - c.p.z)) < 0.7f && fabsf(it.p.y - c.p.y) < 2.5f) { c.carry[it.type] += it.n; it.alive = false; c.state = 0; c.itemTarget = -1; sfx(S_POP, c.p, 0.25f, 0.8f); }
            } else if (c.state == 2) {
                int bi = nearestBladder(c.home, 26); if (bi < 0) { c.state = 0; c.timer = 4; if (fmodf(time, 20) < dt) toast(0xffa0d0ff, "A Hauler is carrying meat with no Bladder to put it in."); break; }
                Bladder& b = bladders[bi];
                if (walkTo(c, V(b.x + 0.5f, 0, b.z + 0.5f), 3.0f, dt) || len(V(b.x + 0.5f - c.p.x, 0, b.z + 0.5f - c.p.z)) < 1.3f) {
                    for (int i = 0; i < I_COUNT; i++) { b.c[i] += c.carry[i]; c.carry[i] = 0; } c.state = 0; sfx(S_SQUELCH, c.p, 0.4f, 1.2f);
                }
            }
        } break;
        case C_BROODER: {
            if (!c.hasGoal || walkTo(c, c.goal, 0.7f, dt)) { c.goal = c.home + V(rnd(-3, 3), 0, rnd(-3, 3)); c.hasGoal = true; }
            if (c.timer <= 0) {
                c.timer = 13 + rnd() * 4; float r = rnd(); int t = r < 0.55f ? BLOOD : (r < 0.85f ? FAT : MARROW);
                vec3 back = c.p + V(-sinf(c.yaw) * 0.7f, 0.5f, cosf(c.yaw) * 0.7f); dropItem(back, t, 1, 2); c.chew = 0.6f; sfx(S_GURGLE, c.p, 0.5f, 1.3f); burst(back, BLOOD, 6, 1.5f);
            }
        } break;
        case C_DIGESTER: {
            if (c.state == 0) {
                if (c.timer > 0) { if (c.hasGoal && walkTo(c, c.goal, 0.8f, dt)) c.hasGoal = false; break; }
                int bi = nearestBladder(c.home, 18, 6); if (bi >= 0) { c.bladder = bi; c.state = 1; }
                else { c.timer = 3; c.goal = c.home + V(rnd(-2, 2), 0, rnd(-2, 2)); c.hasGoal = true; }
            } else if (c.state == 1) {
                if (c.bladder < 0 || c.bladder >= (int)bladders.size()) { c.state = 0; break; }
                Bladder& b = bladders[c.bladder];
                if (walkTo(c, V(b.x + 0.5f, 0, b.z + 0.5f), 1.8f, dt) || len(V(b.x + 0.5f - c.p.x, 0, b.z + 0.5f - c.p.z)) < 1.3f) {
                    int need = 6; for (int t = 0; t < I_COUNT && need; t++) if (isRaw(t)) { int k = tmin(need, b.c[t]); b.c[t] -= k; need -= k; }
                    if (need == 0) { c.state = 2; c.timer = 7; sfx(S_SQUELCH, c.p, 0.5f, 0.7f); } else c.state = 0;
                }
            } else if (c.state == 2) {
                c.chew = 0.2f; if (fmodf(c.timer, 1.6f) < dt) sfx(S_GURGLE, c.p, 0.45f, 0.8f + rnd() * 0.3f);
                if (c.timer <= 0) { if (c.bladder >= 0 && c.bladder < (int)bladders.size()) { bladders[c.bladder].c[I_ICHOR]++; } else dropItem(c.p + V(0, 1, 0), I_ICHOR, 1); burst(c.p + V(0, 1, 0), I_ICHOR, 12, 2); sfx(S_POP, c.p, 0.6f, 0.6f); c.state = 0; }
            }
        } break;
        }
        float gy = groundAt(c.p.x, c.p.z, c.p.y);
        c.p.y = c.p.y < gy ? approach(c.p.y, gy, dt * 6) : approach(c.p.y, gy, dt * 9);
        if (len(V(c.p.x - c.home.x, 0, c.p.z - c.home.z)) > 30) c.p = c.home;
    }

    // ------------------------------------------------------------------------------------------ update
    void update(float dt) {
        time += dt; if (won) wonT += dt;
        // the world's heart: 66 beats a minute, lub-dub
        float period = 60.0f / 66.0f; beatT += dt; if (beatT > period) { beatT -= period; A->ui(S_BEAT, 0.55f); }
        pulse = expf(-beatT * 9.0f) + 0.6f * expf(-fmaxf(0.0f, beatT - 0.24f) * 10.0f) * (beatT > 0.24f ? 1.0f : 0.0f);
        if (in->pressed[VK_TAB]) { craftOpen = !craftOpen; A->ui(S_UI, 0.3f); }
        if (in->pressed[VK_F1]) helpOpen = !helpOpen;
        if (in->pressed['F']) { fly = !fly; toast(0xffe0e0e0, fly ? "Flying (F to land). Space up, Ctrl down." : "Walking."); }
        if (in->pressed[VK_F5]) { save(); toast(0xffc0ffc0, "Saved."); }
        if (in->key[VK_CONTROL] && in->pressed['N']) { newWorld(GetTickCount() | 1); streamChunks(true); unstick(); return; }
        updatePlayer(dt); interact(dt);
        for (auto& c : cr) updateCreature(c, dt);
        // items: fall, settle, get sucked into you
        vec3 pc = pos + V(0, 0.9f, 0);
        for (auto& it : items) {
            if (!it.alive) continue; it.age += dt; it.spin += dt * 2;
            vec3 to = pc - it.p; float d = len(to);
            if (d < 2.0f && it.age > 0.4f) { it.v = it.v * expf(-dt * 6) + to * (dt * 60 / tmax(d, 0.3f)); if (d < 0.6f) { inv[it.type] += it.n; it.alive = false; A->ui(S_POP, 0.25f, 0.9f + rnd() * 0.3f); if (!selType && BI[it.type].placeable) selType = it.type; continue; } }
            else it.v.y -= 18 * dt;
            vec3 np = it.p + it.v * dt; int b = w.get(ifloor(np.x), ifloor(np.y - 0.12f), ifloor(np.z));
            if (isSolid(b)) { if (it.v.y < 0) { np.y = floorf(np.y - 0.12f) + 1.12f; it.v.y = 0; it.v.x *= 0.5f; it.v.z *= 0.5f; } }
            else if (b == BLOOD) { it.v = it.v * expf(-dt * 4); it.v.y += 20 * dt; }
            if (isSolid(w.get(ifloor(np.x), ifloor(np.y), ifloor(np.z)))) { np.x = it.p.x; np.z = it.p.z; it.v.x = it.v.z = 0; if (isSolid(w.get(ifloor(np.x), ifloor(np.y), ifloor(np.z)))) np.y += dt * 4; }
            it.p = np;
        }
        // compact dead items only when no hauler is pointing into the list
        bool anyClaim = false; for (auto& c : cr) if (c.state == 1 && c.type == C_HAULER) anyClaim = true;
        if (!anyClaim) { size_t k = 0; for (size_t i = 0; i < items.size(); i++) if (items[i].alive) items[k++] = items[i]; items.resize(k); }
        for (auto& p : parts) { p.life -= dt; p.v.y -= 14 * dt; vec3 np = p.p + p.v * dt; if (isSolid(w.get(ifloor(np.x), ifloor(np.y), ifloor(np.z)))) { p.v = V(0, 0, 0); np = p.p; } p.p = np; }
        { size_t k = 0; for (size_t i = 0; i < parts.size(); i++) if (parts[i].life > 0) parts[k++] = parts[i]; parts.resize(k); }
        for (auto& t : toasts) t.t -= dt; while (!toasts.empty() && toasts.front().t <= 0) toasts.erase(toasts.begin());
        saveT -= dt; autoSave += dt; if (autoSave > 120) { autoSave = 0; save(); }
        streamChunks(false);
    }

    // ------------------------------------------------------------------------------------------ 3D drawing
    void obb(std::vector<VV>& out, vec3 c, vec3 ax, vec3 ay, vec3 az, int type, int L, int extra = 0) {
        vec3 a[3] = { ax, ay, az };
        for (int f = 0; f < 6; f++) {
            int k = f / 2; float s = (f & 1) ? -1.0f : 1.0f; vec3 n = a[k] * s, u = a[(k + 1) % 3], v = a[(k + 2) % 3]; vec3 fc = c + n;
            vec3 p[4] = { fc - u - v, fc + u - v, fc + u + v, fc - u + v }; u32 nn = packN(norm(n)), dd = packD(type, 3, L, 0, extra);
            int ix[6] = { 0, 1, 2, 0, 2, 3 }; for (int i = 0; i < 6; i++) { VV q = { p[ix[i]].x, p[ix[i]].y, p[ix[i]].z, dd, nn }; out.push_back(q); }
        }
    }
    void box(std::vector<VV>& out, vec3 c, vec3 h, float yw, int type, int L, int extra = 0) {
        vec3 r = V(cosf(yw), 0, sinf(yw)), f = V(sinf(yw), 0, -cosf(yw)); obb(out, c, r * h.x, V(0, h.y, 0), f * -h.z, type, L, extra);
    }
    void seg(std::vector<VV>& out, vec3 a, vec3 b, float th, int type, int L) {
        vec3 ay = (b - a) * 0.5f; vec3 dn = norm(ay); vec3 t = fabsf(dn.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0); vec3 ax = norm(cross(dn, t)) * th, az = norm(cross(ax, dn)) * th;
        obb(out, (a + b) * 0.5f, ax, ay, az, type, L);
    }
    vec3 loc(const Creature& c, float x, float y, float z) { vec3 r = V(cosf(c.yaw), 0, sinf(c.yaw)), f = V(sinf(c.yaw), 0, -cosf(c.yaw)); return c.p + r * x + V(0, y, 0) + f * z; }
    void eyes(const Creature& c, float y, float z, float sp, float s, int L) {
        for (int k = -1; k <= 1; k += 2) { box(dyn, loc(c, k * sp, y, z), V(s, s, s), c.yaw, EYE, L, 200); box(dyn, loc(c, k * sp, y, z + s * 0.8f), V(s * 0.5f, s * 0.5f, s * 0.35f), c.yaw, T_PUPIL, L); }
    }
    void drawCreature(const Creature& c) {
        int L = lightAt(c.p + V(0, 0.5f, 0)); float ph = c.walk, beat = pulse; float hs = 0.18f + beat * 0.05f;
        switch (c.type) {
        case C_GNAWER: {
            box(dyn, loc(c, 0, 0.55f, 0.05f), V(0.34f, 0.26f, 0.48f), c.yaw, MUSCLE, L);
            box(dyn, loc(c, 0, 0.92f, 0.15f), V(hs, hs, hs), c.yaw, HEART, L);
            float open = c.chew > 0 ? fabsf(sinf(time * 16)) * 0.12f : 0.02f;
            box(dyn, loc(c, 0, 0.62f + open * 0.5f, 0.6f), V(0.24f, 0.07f, 0.14f), c.yaw, TEETH, L);
            box(dyn, loc(c, 0, 0.42f - open, 0.58f), V(0.22f, 0.06f, 0.13f), c.yaw, TEETH, L);
            eyes(c, 0.78f, 0.42f, 0.17f, 0.07f, L);
            for (int i = 0; i < 6; i++) { int sd = i < 3 ? 1 : -1; float z = -0.35f + (i % 3) * 0.35f; float sw = sinf(ph + i * 2.1f + (sd > 0 ? 0 : PI)) * 0.18f;
                vec3 hip = loc(c, sd * 0.32f, 0.5f, z), knee = loc(c, sd * 0.62f, 0.62f + fmaxf(0.0f, sw) * 0.4f, z + sw), foot = loc(c, sd * 0.78f, 0.0f, z + sw * 1.2f);
                seg(dyn, hip, knee, 0.05f, BONE, L); seg(dyn, knee, foot, 0.04f, BONE, L); }
        } break;
        case C_HAULER: {
            box(dyn, loc(c, 0, 1.0f, 0), V(0.42f, 0.13f, 0.42f), c.yaw, BONE, L);
            box(dyn, loc(c, 0, 1.25f, 0.3f), V(hs, hs, hs), c.yaw, HEART, L);
            seg(dyn, loc(c, 0.15f, 1.1f, 0.38f), loc(c, 0.22f, 1.55f, 0.5f), 0.03f, GRISTLE, L); seg(dyn, loc(c, -0.15f, 1.1f, 0.38f), loc(c, -0.22f, 1.55f, 0.5f), 0.03f, GRISTLE, L);
            box(dyn, loc(c, 0.22f, 1.6f, 0.5f), V(0.07f, 0.07f, 0.07f), c.yaw, EYE, L); box(dyn, loc(c, -0.22f, 1.6f, 0.5f), V(0.07f, 0.07f, 0.07f), c.yaw, EYE, L);
            box(dyn, loc(c, 0.22f, 1.6f, 0.56f), V(0.035f, 0.035f, 0.03f), c.yaw, T_PUPIL, L); box(dyn, loc(c, -0.22f, 1.6f, 0.56f), V(0.035f, 0.035f, 0.03f), c.yaw, T_PUPIL, L);
            for (int i = 0; i < 4; i++) { float sx = (i & 1) ? 1.0f : -1.0f, sz = (i & 2) ? 1.0f : -1.0f; float sw = sinf(ph + (i == 0 || i == 3 ? 0 : PI)) * 0.22f;
                vec3 hip = loc(c, sx * 0.35f, 1.0f, sz * 0.35f), knee = loc(c, sx * 0.7f, 1.45f + fmaxf(0.0f, sw), sz * 0.7f + sw), foot = loc(c, sx * 0.85f, 0.0f, sz * 0.8f + sw * 1.4f);
                seg(dyn, hip, knee, 0.045f, BONE, L); seg(dyn, knee, foot, 0.035f, BONE, L); }
            int k = 0; for (int t = 0; t < I_COUNT && k < 12; t++) for (int j = 0; j < c.carry[t] && k < 12; j++, k++) box(dyn, loc(c, (k % 3 - 1) * 0.2f, 1.22f + (k / 9) * 0.2f, ((k / 3) % 3 - 1) * 0.2f - 0.1f), V(0.09f, 0.09f, 0.09f), c.yaw + k, t, L);
        } break;
        case C_BROODER: {
            float j = sinf(time * 5 + c.id) * 0.04f + c.chew * 0.15f;
            box(dyn, loc(c, 0, 0.62f, 0), V(0.62f + j, 0.45f - j, 0.66f + j), c.yaw, FAT, L);
            box(dyn, loc(c, 0, 1.12f, 0.1f), V(hs, hs, hs), c.yaw, HEART, L);
            box(dyn, loc(c, 0, 0.75f, 0.72f), V(0.25f, 0.2f, 0.12f), c.yaw, SKIN, L);
            eyes(c, 0.85f, 0.8f, 0.12f, 0.06f, L);
            for (int i = 0; i < 4; i++) { float sx = (i & 1) ? 1.0f : -1.0f, sz = (i & 2) ? 1.0f : -1.0f; float sw = sinf(ph + i * 1.7f) * 0.1f;
                seg(dyn, loc(c, sx * 0.4f, 0.3f, sz * 0.4f), loc(c, sx * 0.45f, 0.0f, sz * 0.45f + sw), 0.09f, MUSCLE, L); }
        } break;
        case C_DIGESTER: {
            float sq = c.state == 2 ? sinf(time * 7) * 0.07f : 0;
            box(dyn, loc(c, 0, 0.65f, 0), V(0.48f + sq, 0.42f - sq, 0.5f + sq), c.yaw, STOMACH, L);
            box(dyn, loc(c, 0, 1.15f, -0.2f), V(hs, hs, hs), c.yaw, HEART, L);
            float open = c.chew > 0 ? fabsf(sinf(time * 9)) * 0.08f : 0.0f;
            box(dyn, loc(c, 0, 0.78f + open, 0.52f), V(0.28f, 0.05f, 0.06f), c.yaw, TEETH, L); box(dyn, loc(c, 0, 0.55f - open, 0.52f), V(0.28f, 0.05f, 0.06f), c.yaw, TEETH, L);
            eyes(c, 0.98f, 0.42f, 0.2f, 0.07f, L);
            for (int i = 0; i < 4; i++) { float sx = (i & 1) ? 1.0f : -1.0f, sz = (i & 2) ? 1.0f : -1.0f; float sw = sinf(ph + (i == 0 || i == 3 ? 0 : PI)) * 0.15f;
                seg(dyn, loc(c, sx * 0.4f, 0.4f, sz * 0.35f), loc(c, sx * 0.6f, 0.0f, sz * 0.4f + sw), 0.07f, MUSCLE, L); }
            if (c.state == 2) for (int i = 0; i < 3; i++) box(dyn, loc(c, 0, 1.5f + fmodf(time * 0.8f + i * 0.33f, 1.0f) * 0.8f, 0), V(0.05f, 0.05f, 0.05f), time + i, I_ICHOR, 31);
        } break;
        }
    }
    void draw(Cam& cam) {
        dyn.clear(); dynLiq.clear(); ui.clear();
        for (auto& c : cr) if (len(c.p - pos) < RAD * 16) drawCreature(c);
        for (auto& it : items) if (it.alive) { float s = it.type == BLOOD ? 0.12f : 0.14f; box(dyn, it.p + V(0, 0.1f + sinf(it.spin * 1.3f) * 0.04f, 0), V(s, s, s), it.spin, it.type, lightAt(it.p), it.type == EYE ? 200 : 0); if (it.n > 1) box(dyn, it.p + V(0.1f, 0.26f, 0.05f), V(s * 0.8f, s * 0.8f, s * 0.8f), it.spin + 0.7f, it.type, lightAt(it.p)); }
        for (auto& p : parts) { float s = p.size * tmin(1.0f, p.life * 3); box(p.type == BLOOD ? dynLiq : dyn, p.p, V(s, s, s), p.life * 5, p.type, 31); }
        if (haveTarget && tgtCreature < 0 && !craftOpen) {
            float e = 0.008f, t = 0.012f; vec3 o = V((float)tgt[0], (float)tgt[1], (float)tgt[2]);
            for (int a = 0; a < 3; a++) for (int k = 0; k < 4; k++) {
                vec3 c = o; float* cp = &c.x; int b1 = (a + 1) % 3, b2 = (a + 2) % 3; cp[a] += 0.5f; cp[b1] += (k & 1) ? 1 + e : -e; cp[b2] += (k & 2) ? 1 + e : -e;
                vec3 h = V(t, t, t); (&h.x)[a] = 0.5f + e; obb(dyn, c, V(h.x, 0, 0), V(0, h.y, 0), V(0, 0, h.z), T_OUTLINE, 31);
            }
            if (mining && mineT > 0) obb(dynLiq, o + V(0.5f, 0.5f, 0.5f), V(0.505f, 0, 0), V(0, 0.505f, 0), V(0, 0, 0.505f), T_CRACK, 31, (int)(clampf(mineT, 0, 1) * 255));
        }
        // held block, bobbing at the bottom right
        if (selType && inv[selType] > 0) {
            vec3 f = cam.f, r = cam.r, u = cam.u; float sw = mining ? sinf(swing) * 0.12f : 0; float bb = sinf(bob) * 0.02f;
            vec3 c = cam.pos + f * (0.7f - fabsf(sw) * 0.5f) + r * (0.42f - sw * 0.3f) - u * (0.36f + bb + sw * 0.2f);
            float s = 0.075f; vec3 ax = norm(r * 0.8f + f * 0.6f) * s, ay = norm(u + f * 0.25f) * s, az = norm(cross(ax, ay)) * s;
            obb(dyn, c, ax, ay, az, selType, lightAt(pos + V(0, 1.6f, 0)), selType == EYE ? 200 : 0);
        }
    }

    // ------------------------------------------------------------------------------------------ HUD
    static u32 rgba(u32 rgb, float a = 1, float k = 1) { u32 r = (u32)tmin(255.0f, ((rgb >> 16) & 255) * k), g = (u32)tmin(255.0f, ((rgb >> 8) & 255) * k), b = (u32)tmin(255.0f, (rgb & 255) * k); return r | g << 8 | b << 16 | (u32)(a * 255) << 24; }
    void quad(float x, float y, float w_, float h, u32 c) { UiV v[6] = { {x, y, -1, -1, c}, {x + w_, y, -1, -1, c}, {x + w_, y + h, -1, -1, c}, {x, y, -1, -1, c}, {x + w_, y + h, -1, -1, c}, {x, y + h, -1, -1, c} }; ui.insert(ui.end(), v, v + 6); }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, u32 c) { UiV v[3] = { {x0, y0, -1, -1, c}, {x1, y1, -1, -1, c}, {x2, y2, -1, -1, c} }; ui.insert(ui.end(), v, v + 3); }
    float textW(const char* s, float sc) { return strlen(s) * R->fontAdv * sc; }
    void text(float x, float y, const char* s, float sc, u32 c, bool shadow = true) {
        if (shadow) text(x + 2 * sc, y + 2 * sc, s, sc, c & 0xff000000, false);
        float cw = (float)R->fontCW, ch = (float)R->fontCH;
        for (; *s; s++) { int g = (u8)*s; if (g < 32 || g > 127) g = '?'; if (g != ' ') { int i = g - 32; float u = (i % 16) * cw, v = (i / 16) * ch;
            UiV q[6] = { {x, y, u, v, c}, {x + cw * sc, y, u + cw, v, c}, {x + cw * sc, y + ch * sc, u + cw, v + ch, c}, {x, y, u, v, c}, {x + cw * sc, y + ch * sc, u + cw, v + ch, c}, {x, y + ch * sc, u, v + ch, c} }; ui.insert(ui.end(), q, q + 6); }
            x += R->fontAdv * sc; }
    }
    void textf(float x, float y, float sc, u32 c, const char* fmt, ...) { char b[256]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); text(x, y, b, sc, c); }
    void icon(float cx, float cy, float s, int t) {
        u32 rgb = BI[t].rgb; float k = 0.866f;
        tri(cx, cy - s, cx + k * s, cy - s * 0.5f, cx, cy, rgba(rgb, 1, 1.15f)); tri(cx, cy - s, cx, cy, cx - k * s, cy - s * 0.5f, rgba(rgb, 1, 1.15f));
        tri(cx - k * s, cy - s * 0.5f, cx, cy, cx, cy + s, rgba(rgb, 1, 0.8f)); tri(cx - k * s, cy - s * 0.5f, cx, cy + s, cx - k * s, cy + s * 0.5f, rgba(rgb, 1, 0.8f));
        tri(cx, cy, cx + k * s, cy - s * 0.5f, cx + k * s, cy + s * 0.5f, rgba(rgb, 1, 0.58f)); tri(cx, cy, cx + k * s, cy + s * 0.5f, cx, cy + s, rgba(rgb, 1, 0.58f));
        if (t == HEART || t == I_ICHOR || t == PUS) { float g = 0.25f + pulse * 0.3f; quad(cx - 2, cy - 2, 4, 4, rgba(0xffffff, g)); }
    }
    void hud(float W, float H) {
        float S = tmax(0.5f, H / 1080.0f), sc = S;
        if (headInBlood) quad(0, 0, W, H, rgba(0x600008, 0.55f));
        if (won && wonT < 3) quad(0, 0, W, H, rgba(0xffe0f0, (1 - wonT / 3) * 0.8f));
        // crosshair
        float cx = W * 0.5f, cy = H * 0.5f; u32 chc = rgba(0xffffff, 0.8f); quad(cx - 9 * S, cy - 1.5f * S, 18 * S, 3 * S, chc); quad(cx - 1.5f * S, cy - 9 * S, 3 * S, 18 * S, chc);
        // what you're looking at
        if (!craftOpen) {
            char b[200] = ""; u32 col = 0xffe0e0ff;
            if (tgtCreature >= 0) { Creature& c = cr[tgtCreature]; const char* st = "idle";
                if (c.type == C_GNAWER) st = c.state == 2 ? "chewing" : (c.state == 1 ? "crawling to meat" : "looking for meat");
                if (c.type == C_HAULER) { int n = 0; for (int i = 0; i < I_COUNT; i++) n += c.carry[i]; st = c.state == 2 ? "delivering" : (c.state == 1 ? "fetching" : "waiting"); snprintf(b, sizeof b, "%s - %s, carrying %d  (hold LMB to dismantle)", CNAME[c.type], st, n); }
                if (c.type == C_BROODER) st = "brooding";
                if (c.type == C_DIGESTER) st = c.state == 2 ? "digesting" : (c.state == 1 ? "going to a bladder" : "hungry (needs 6 raw meat in a bladder)");
                if (!b[0]) snprintf(b, sizeof b, "%s - %s  (hold LMB to dismantle)", CNAME[c.type], st); col = rgba(0x90ff90); }
            else if (haveTarget) { int bt = w.get(tgt[0], tgt[1], tgt[2]);
                if (bt == BLADDER) { Bladder* bl = bladderAt(tgt[0], tgt[1], tgt[2]); int n = bl ? bl->total() : 0; int o = snprintf(b, sizeof b, "Bladder: %d inside", n);
                    if (bl) for (int t = 1; t < I_COUNT && o < 180; t++) if (bl->c[t]) o += snprintf(b + o, sizeof b - o, "  %s %d", BI[t].name, bl->c[t]); }
                else snprintf(b, sizeof b, "%s", BI[bt].name); }
            if (b[0]) text(cx - textW(b, sc * 0.8f) * 0.5f, cy + 28 * S, b, sc * 0.8f, col);
            if (haveTarget && w.get(tgt[0], tgt[1], tgt[2]) == BLADDER) { const char* h = "RMB take all   SHIFT+RMB feed raw meat"; text(cx - textW(h, sc * 0.65f) * 0.5f, cy + 56 * S, h, sc * 0.65f, rgba(0xc0c0c0)); }
        }
        // hotbar
        int list[I_COUNT]; int n = ownedPlaceables(list); float slot = 64 * S, gap = 6 * S, bw = n * (slot + gap) - gap, bx = cx - bw * 0.5f, by = H - slot - 22 * S;
        for (int i = 0; i < n; i++) { float x = bx + i * (slot + gap); bool sel = list[i] == selType; quad(x, by, slot, slot, rgba(sel ? 0x902030 : 0x200608, 0.75f)); if (sel) { quad(x, by, slot, 3 * S, rgba(0xffc0c0)); quad(x, by + slot - 3 * S, slot, 3 * S, rgba(0xffc0c0)); }
            icon(x + slot * 0.5f, by + slot * 0.45f, slot * 0.3f, list[i]); char c[16]; snprintf(c, sizeof c, "%d", inv[list[i]]); text(x + slot - textW(c, sc * 0.6f) - 4 * S, by + slot - 22 * S, c, sc * 0.6f, rgba(0xffffff));
            if (i < 9) { char k[4]; snprintf(k, sizeof k, "%d", i + 1); text(x + 4 * S, by + 2 * S, k, sc * 0.5f, rgba(0xc08080)); } }
        if (selType && inv[selType] > 0) { const char* nm = BI[selType].name; text(cx - textW(nm, sc * 0.8f) * 0.5f, by - 34 * S, nm, sc * 0.8f, rgba(0xffe0e0)); }
        if (!n) { const char* h = "Chew some meat: hold LEFT MOUSE on a block"; text(cx - textW(h, sc * 0.8f) * 0.5f, H - 70 * S, h, sc * 0.8f, rgba(0xffd0d0)); }
        if (inv[I_ICHOR] || inv[BLOOD]) { float x = bx + bw + 20 * S; textf(x, by + 10 * S, sc * 0.65f, rgba(0x80ffb0), "ICHOR %d", inv[I_ICHOR]); }
        // title and status
        text(16 * S, 12 * S, "JOHNJOHN: MEATWORLD", sc * 0.9f, rgba(0xff7080));
        int counts[C_COUNT] = { 0 }; for (auto& c : cr) counts[c.type]++;
        textf(16 * S, 46 * S, sc * 0.6f, rgba(0xd0a0a0), "creatures: %d gnawer  %d hauler  %d brooder  %d digester", counts[0], counts[1], counts[2], counts[3]);
        textf(16 * S, 70 * S, sc * 0.6f, rgba(0x907070), "x %d  y %d  z %d   %s   F1 help  TAB craft", ifloor(pos.x), ifloor(pos.y), ifloor(pos.z), fly ? "FLYING" : "");
        if (saveT > 0) text(W - textW("saved", sc * 0.6f) - 16 * S, 12 * S, "saved", sc * 0.6f, rgba(0xa0ffa0, tmin(1.0f, saveT)));
        float ty = 110 * S; for (auto& t : toasts) { float a = tmin(1.0f, t.t); text(16 * S, ty, t.s, sc * 0.65f, (t.col & 0xffffff) | (u32)(a * 255) << 24); ty += 26 * S; }
        if (won) { const char* s = "THE SOVEREIGN BRAIN DREAMS"; text(cx - textW(s, sc * 1.1f) * 0.5f, 90 * S, s, sc * 1.1f, rgba(0xffb0d0, 0.6f + 0.4f * pulse)); }

        if (craftOpen) {
            float pw = 980 * S, rh = 70 * S, ph = (NRECIPES + 1) * rh + 70 * S, px = cx - pw * 0.5f, py = cy - ph * 0.5f;
            quad(px, py, pw, ph, rgba(0x1a0306, 0.92f)); quad(px, py, pw, 4 * S, rgba(0xa02030));
            text(px + 20 * S, py + 14 * S, "FLESHCRAFT   click to craft, shift+click for 5, TAB to close", sc * 0.75f, rgba(0xffc0c0));
            craftHover = -1;
            for (int i = 0; i < NRECIPES; i++) {
                const Recipe& r = RECIPES[i]; float y = py + 60 * S + i * rh; bool can = true; for (int j = 0; j < 4; j++) if (r.inN[j] && inv[r.in[j]] < r.inN[j]) can = false;
                bool hov = in->mx >= px && in->mx < px + pw && in->my >= y && in->my < y + rh - 4 * S; if (hov) craftHover = i;
                quad(px + 10 * S, y, pw - 20 * S, rh - 6 * S, rgba(hov ? 0x60202a : 0x2a0a0e, 0.9f));
                icon(px + 50 * S, y + rh * 0.45f, 22 * S, r.out);
                textf(px + 90 * S, y + 6 * S, sc * 0.75f, can ? rgba(0xffffff) : rgba(0x908080), "%d x %s", r.outN, BI[r.out].name);
                text(px + 90 * S, y + 36 * S, r.note, sc * 0.55f, rgba(0xb09090));
                float x = px + 560 * S;
                for (int j = 0; j < 4; j++) if (r.inN[j]) { int t = r.in[j]; bool ok = inv[t] >= r.inN[j]; icon(x + 12 * S, y + rh * 0.42f, 12 * S, t); char b[40]; snprintf(b, sizeof b, "%d/%d", inv[t], r.inN[j]); text(x + 28 * S, y + 8 * S, b, sc * 0.55f, ok ? rgba(0x90ff90) : rgba(0xff7070)); text(x + 28 * S, y + 34 * S, BI[t].name, sc * 0.45f, rgba(0xa08080)); x += 105 * S; }
            }
            text(px + 20 * S, py + ph - 40 * S, "Creatures: put a Heart on top of 2 Muscle (Gnawer), 2 Bone (Hauler), 2 Fat (Brooder) or 2 Stomach (Digester).", sc * 0.5f, rgba(0xd0a0a0));
            // inventory summary
            float ix = px, iy = py + ph + 10 * S; float x = ix;
            for (int t = 1; t < I_COUNT; t++) if (inv[t]) { char b[40]; snprintf(b, sizeof b, "%s %d", BI[t].name, inv[t]); float tw = textW(b, sc * 0.55f) + 40 * S; if (x + tw > px + pw) { x = ix; iy += 34 * S; } quad(x, iy, tw - 6 * S, 30 * S, rgba(0x1a0306, 0.85f)); icon(x + 15 * S, iy + 15 * S, 9 * S, t); text(x + 30 * S, iy + 2 * S, b, sc * 0.55f, rgba(0xffe0e0)); x += tw; }
            if (in->lmbHit && craftHover >= 0) craft(craftHover, in->key[VK_SHIFT] ? 5 : 1);
        }
        if (helpOpen) {
            const char* L[] = {
                "WASD move   SPACE jump/swim   SHIFT sprint   F fly toggle (CTRL down)",
                "LEFT MOUSE (hold) chew a block / dismantle a creature",
                "RIGHT MOUSE place the selected block   WHEEL or 1-9 pick block",
                "RIGHT MOUSE on a Bladder: take everything   SHIFT+RIGHT: feed raw meat in",
                "TAB fleshcraft   F5 save (also autosaves and saves on exit)   ESC release mouse",
                "",
                "CREATURES: stack 2 body blocks, put a Heart on top.",
                "  2 Muscle  -> Gnawer:   quarries a 9x9 pit around where it was born",
                "  2 Bone    -> Hauler:   picks up loose drops and fills the nearest Bladder",
                "  2 Fat     -> Brooder:  lays Blood, Fat and Marrow",
                "  2 Stomach -> Digester: eats 6 raw meat from a Bladder, leaves 1 Ichor",
                "",
                "GOAL: 12 Ichor, 8 Teeth, 4 Eyes, 6 Marrow make the Sovereign Brain.",
                "Marrow hides deep (below y 24) and in ribcage spines. Veins bleed Blood.",
            };
            int nl = sizeof L / sizeof L[0]; float pw = 1300 * S, ph = nl * 32 * S + 40 * S, px = cx - pw * 0.5f, py = cy - ph * 0.5f;
            quad(px, py, pw, ph, rgba(0x0a0203, 0.92f)); for (int i = 0; i < nl; i++) text(px + 24 * S, py + 20 * S + i * 32 * S, L[i], sc * 0.62f, rgba(i >= 6 ? 0xffd0a0 : 0xffe0e0));
        }
        if (!in->captured && !craftOpen) { const char* s = "PAUSED - click to play.   CTRL+N new world"; text(cx - textW(s, sc) * 0.5f, cy - 80 * S, s, sc, rgba(0xffffff)); }
    }
};
