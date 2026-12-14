// game.h - you, the island's paper trail, the figure in the fog, and how it ends.
#pragma once
#include "world.h"
#include "audio.h"

struct NoteText { const char* title; const char* body; };
static const NoteText NOTES[] = {
    { "relief order 77-b", "RELIEF ORDER 77-B\n\nOperator to proceed to Station THALASSA on arrival and resume the 18:00 log. Previous shift has not acknowledged since the 14th.\n\nDo not use the radio on the island. Do not take anything off the island. The boat will come back for you.\n\n(stamped twice. the second stamp is dated tomorrow.)" },
    { "duty roster", "DUTY ROSTER - LAB 1\n\nNine names, each one crossed out in a different pen. The last line is in pencil, and it is your name, in your handwriting.\n\nUnder it: 'the director's card is in the desk. he won't need it. the lift in the observatory goes down to B1.'" },
    { "radio log, 03:10", "RADIO LOG\n\nThe mast hears it every night at 03:10. Not a carrier. A music box, then a voice reading numbers in groups of five.\n\nI wrote them down for a week. They are not code. They are the grid reference of wherever the person listening is standing.\n\nI moved the receiver to the hangar to test it. The numbers moved with me." },
    { "hangar inventory", "INVENTORY - HANGAR 2\n\n40 cots\n40 ration packs, sealed\n1 boat (relief)\n1 boat (relief)\n1 boat (relief)\n\nThe boat is on the manifest three times. There is one boat. It is always tied up at the pier. Nobody remembers anyone sailing it here." },
    { "maintenance tag TY-3", "MAINTENANCE - TRANSFORMER YARD\n\nB1 service access via manhole TY-3 (north-east corner, behind unit 3).\n\nKEEP IT SHUT. It is not to keep anyone out.\n\nIf you hear the ladder at night, it is only the metal cooling." },
    { "settling tank", "PUMPHOUSE - SAMPLE NOTES\n\nThe water in the settling tank reflects the sky from yesterday. I checked against the weather log. Yesterday it rained. Today the tank is full of rain that isn't falling.\n\nThe culvert on the south shore drains back into B1. Someone has bent the grate." },
    { "observatory", "OBSERVATORY - SERVICE LIFT\n\nLevel-2 card required. The radome hasn't pointed at the sky since the first winter. It points down.\n\nThe director keeps the card in his desk in LAB 1, which is the only thing about him anyone is sure of." },
    { "beacon hut", "BEACON - KEEPER'S LOG\n\nFrom the top of the tower you can see the whole island. It is the wrong shape. I checked it against the chart. There is an arm on the north side that is not on the chart.\n\nThe chart is older than the island. The island is catching up." },
    { "B1 - for whoever comes down", "If you are reading this you came down the ladder. Good. That means it let you.\n\nThe lights are off because I turned them off. The breaker is in the generator hall, east end. Lights first. Then the freight lift.\n\nIf the tall man is standing in a corridor, do not look at him for long. He only moves when you look away, so look away less." },
    { "great hall", "ASSEMBLY HALL - ORDER OF SHIFT\n\n18:00 relief arrives by boat\n18:40 relief reads the order\n19:30 relief finds the roster\n21:00 relief goes down\n23:10 relief sits down\n\nThe schedule has been followed 212 times. Nobody has been late." },
    { "dormitory", "TRANSCRIPT, TAPE 9\n\nQ: When did you arrive?\nA: This evening. On the boat.\nQ: And before that?\nA: There was no before that.\nQ: Your bunk is made. Your name is on it. Your boots are worn to your feet.\nA: I arrived this evening.\n\n(the tape keeps running for forty minutes. nobody says anything else.)" },
    { "generator hall", "GENERATOR HALL\n\nThe turbines do not need fuel. They have not needed fuel since the broadcast started. They need someone to listen.\n\nThrow the breaker and the island will notice you. It is the only way down." },
    { "control room", "CONTROL - SHIFT REPORT\n\nThe broadcast doesn't go out. It goes in.\n\nThe mast does not transmit to the world. The island transmits the world to itself, and the person on shift is the receiver. Every night it plays the same evening back through whoever is sitting in the chair.\n\nThe tall man is not a man. He is the part of the evening that hasn't happened yet." },
    { "studio 4", "STUDIO 4 - RUNNING ORDER\n\nSIGNAL HOUR, LIVE, NIGHTLY\n\nContestant arrives by boat. Contestant finds the paperwork. Contestant goes down. Contestant takes the seat.\n\nRatings: total. The audience has never left. The audience is the island." },
    { "the badge", "The jacket is yours. The boots are yours, worn the way yours are worn.\n\nThe badge says THALASSA RELIEF OPERATOR, and the name is yours, and the photo is you, a little older, a little tired, looking at whoever took it the way you are looking at it now.\n\nShift count, scratched into the plastic with a key: 212." },
    // the landing: left on the table in W-7 by the maintenance man, before
    { "W-7, his last page", "W-7 MAINTENANCE. M. TELLER, CARD W7-114\n\nThird breach this month. Not the fence this time. The inner seal at Sector 2. The times are in the terminal log; I typed them in myself, because nobody answers the radio anymore.\n\nOne of them caught my arm while I was resetting the gate. It isn't deep. It's gone grey around it and I can't feel my fingers. I'm cold all the time and the light hurts.\n\nThe gate is locked from the terminal here. My card works it. I'm going to go and stand outside and lock myself out, so I can't come back in and open it.\n\nIf you're reading this and I'm standing out by the clearing: don't talk to me. Take the card off me.\n\nAim for the head. I would." },
};
static const int NNOTES = sizeof NOTES / sizeof NOTES[0];
static const int NISLAND = 15;   // the first 15 notes are the island's
static const char* GATE_LOG = "W-7 GATE LOG / SECTOR 2 PERIMETER\n\n"
    "03.02  04:12  BREACH   outer fence, east run. 1 contact. resolved.\n"
    "03.09  23:40  BREACH   outer fence at the culvert. 2 contacts. resolved.\n"
    "03.15  02:05  BREACH   INNER SEAL, SECTOR 2. contacts: unknown. NOT RESOLVED.\n"
    "03.15  02:31  gate locked by W7-114 (TELLER).\n"
    "03.15  02:33  radio check, S2. no answer.\n"
    "03.16  19:50  W7-114: bitten during gate reset. requesting relief.\n"
    "03.17  06:15  W7-114: no relief. hands not working right. locking gate from here.\n"
    "03.18  21:02  W7-114: going outside. leaving the door shut behind me.\n"
    "03.19  --:--  heartbeat lost, W7-114.\n\n"
    "-- end of log --";
struct SaveData { u32 magic, ver; int scen; vec3 pos; float yaw, pitch; int haveGun, ammo, zstate; vec3 zpos; float zyaw; int cardDropped, haveZCard, gateOpen, hutSeen, deaths; vec3 cardPos; u8 read[32]; int spiderDead, haveKey; };
static const u32 SAVE_MAGIC = 0x4D465356, SAVE_VER = 2;
// your hands. Lengths match the baked sprite actions (frames / fps in src\sprites.inc; the test run checks they agree).
enum { VM_IDLE, VM_FIRE, VM_FIRE_LAST, VM_DRY, VM_RELOAD, VM_RAISE, VM_PUNCH_R, VM_PUNCH_L, VM_COUNT };
static const float VM_LEN[VM_COUNT] = { 0, 6 / 24.0f, 6 / 24.0f, 4 / 16.0f, 22 / 16.0f, 5 / 20.0f, 7 / 22.0f, 7 / 22.0f };

enum { END_NONE, END_SIT, END_PLUG };
enum { ZONE_SURF, ZONE_B1, ZONE_B4, ZONE_LAND };
enum { SC_ISLAND, SC_LANDING };
enum { NOISE_NONE, NOISE_SNEAK, NOISE_WALK, NOISE_RUN };
// the zombie's circles: running inside NOISE wakes it, walking inside HEAR does, anything inside SMELL does.
// NOISE is also how far a loud sound carries to it (distractions, e.g. thrown bottles, will use it).
static const int GUN_MAX = 12, GUN_FOUND = 3;   // the pistol holds 12; it's found with 3 in it
static const float Z_NOISE = 22.0f, Z_HEAR = 12.0f, Z_SMELL = 5.0f;

struct Watcher { bool on; vec3 pos; float yaw, lookT, seenT, hideT, nextT; int zone; float fade; };
struct Zombie { vec3 pos, home; float yaw, homeYaw, vy, lostT, groanT, anim, gait, stun, deadT; int state; };   // state 0 idle, 1 hunting you, 2 going back, 3 dead
struct ZPose { float sway, bob, hunch, sw, tilt; bool hunt; };

struct Game {
    World world; Audio* au = 0;
    vec3 pos, vel; float yaw, pitch, eyeH, bob, bobA, stepT; bool grounded, crouch, torch;
    bool haveCard, power, night, visitedB1, visitedB4; int ending; float endT;
    bool read[NNOTES]; int readCount; int lastRead;
    float clock;      // minutes after midnight
    float time;       // seconds since start
    float fade; int pendingSpot; float fadeDir; int fadeSound;   // teleports go through black
    float glitch, lostT, flash, hurtT; Watcher w; float dread; int lost;
    char msg[160]; float msgT; int lookAt;
    std::vector<int> journal;
    int scen = SC_ISLAND, noise = 0, fadeStyle = 0, deaths = 0; float deadT = 0, speed = 0; bool sprinting = false, hutSeen = false; Zombie zb;
    bool haveGun = false; int ammo = 0; float gunCD = 0, recoil = 0, shotT = 9; vec3 lastHit = { 0, 0, 0 }; float hitT = 9;
    // what your hands are doing (main.cpp turns it into the baked sprite frames)
    int vm = VM_RAISE; float vmT = 0; bool vmGun = false, slideBack = false, punchLeft = false; float punchCD = 0; int punches = 0, punchHits = 0;
    bool cardDropped = false, haveZCard = false, gateOpen = false, termReq = false; float gateT = 0;
    vec3 trail[2][12]; int trailN = 0; float trailT = 0;   // where its eyes have just been
    bool spiderDead = false, haveKey = false; float spiderT = 0;   // the spider in the tree over the path; shot, it falls with the key it was sitting on
    vec3 spiderPos() const { if (!spiderDead) return SPIDER_SPOT + V(sinf(time * .7f) * .05f, 0, cosf(time * .5f) * .07f); float t = tmin(spiderT, .92f); return SPIDER_SPOT - V(0, tmin(4.9f * t * t, SPIDER_SPOT.y - KEY_SPOT.y - .02f), 0); }
    bool keyLanded() const { return spiderDead && spiderT > .92f; }
    float gmanT = 0; vec3 gmanP = { 0, 0, 0 }; float gmanYaw = 0;   // the tall man, there for a few frames behind the zombie the moment it dies

    int zone() const { return pos.x > 5000 ? ZONE_LAND : pos.x < 1500 ? ZONE_SURF : pos.x < 3250 ? ZONE_B1 : ZONE_B4; }
    void build() { world.build(); }
    void start(int scenario = SC_ISLAND) {
        scen = scenario; int sp = scen == SC_LANDING ? SP_LAND_START : SP_START;
        pos = world.spot[sp].pos; yaw = world.spot[sp].yaw; pitch = -.05f; vel = V(0, 0, 0); eyeH = 1.62f; bob = bobA = stepT = 0; grounded = true; crouch = false; torch = false;
        haveCard = power = night = visitedB1 = visitedB4 = false; ending = END_NONE; endT = 0; memset(read, 0, sizeof read); readCount = 0; lastRead = -1; journal.clear();
        clock = 18 * 60; time = 0; fade = 1; fadeDir = -1; fadeStyle = 0; pendingSpot = -1; fadeSound = -1; glitch = lostT = flash = hurtT = 0; dread = 0; lost = 0; msgT = 0; msg[0] = 0; lookAt = -1;
        memset(&w, 0, sizeof w); w.nextT = 40; noise = 0; deaths = 0; deadT = 0; speed = 0; sprinting = false; hutSeen = false; resetZombie(); haveGun = false; ammo = 0; gunCD = recoil = 0; shotT = hitT = 9; vm = VM_RAISE; vmT = 0; vmGun = false; slideBack = punchLeft = false; punchCD = 0; punches = punchHits = 0;
        cardDropped = haveZCard = gateOpen = termReq = false; gateT = 0; trailN = 0; trailT = 0; gmanT = 0; spiderDead = haveKey = false; spiderT = 0; placeKey(); setGate(false); placeCard(V(LAND_X, -500, 0));
        if (scen == SC_LANDING) say("the tide has the boat. the only way is up.");
        else say("the boat is already gone. the light is going.");
    }
    // the gate (its collider is moved out of the world when open) and the card (an interactable moved onto the body)
    void setGate(bool open) { gateOpen = open; if (world.gateBox >= 0) world.boxes[world.gateBox].c.y = open ? -1000.0f : GATE_C.y + 1.5f; }
    void openGate() { if (gateOpen) return; setGate(true); if (au) { au->ui(S_THUNK, .8f, .8f); au->ui(S_LIFT, .6f, .7f); } say("somewhere in the clearing, a bolt slams back. the gate is open."); }
    void placeCard(vec3 p) { if (world.zcardInter >= 0) world.inters[world.zcardInter].pos = p; }
    void placeKey() { if (world.keyInter >= 0) world.inters[world.keyInter].pos = keyLanded() && !haveKey ? KEY_SPOT + V(0, .1f, 0) : V(LAND_X, -500, 0); }
    vec3 cardPos() const { return world.zcardInter >= 0 ? world.inters[world.zcardInter].pos : V(0, 0, 0); }
    // saving: only at a terminal, with the right card
    void saveTo(SaveData& s) const {
        memset(&s, 0, sizeof s); s.magic = SAVE_MAGIC; s.ver = SAVE_VER; s.scen = scen; s.pos = pos; s.yaw = yaw; s.pitch = pitch; s.haveGun = haveGun; s.ammo = ammo; s.zstate = zb.state == 3 ? 3 : 0; s.zpos = zb.pos; s.zyaw = zb.yaw;
        s.cardDropped = cardDropped; s.haveZCard = haveZCard; s.gateOpen = gateOpen; s.hutSeen = hutSeen; s.deaths = deaths; s.cardPos = cardPos(); for (int i = 0; i < NNOTES && i < 32; i++) s.read[i] = read[i];
        s.spiderDead = spiderDead; s.haveKey = haveKey;
    }
    bool loadFrom(const SaveData& s) {
        if (s.magic != SAVE_MAGIC || s.ver != SAVE_VER) return false;
        start(s.scen); fade = 1; fadeDir = -1; msgT = 0; pos = s.pos; yaw = s.yaw; pitch = s.pitch; haveGun = s.haveGun != 0; ammo = tmax(0, tmin(GUN_MAX, s.ammo)); hutSeen = s.hutSeen != 0; deaths = s.deaths;
        if (s.zstate == 3) { zb.state = 3; zb.pos = s.zpos; zb.yaw = s.zyaw; zb.deadT = 99; }
        cardDropped = s.cardDropped != 0; haveZCard = s.haveZCard != 0; placeCard(s.cardPos); setGate(s.gateOpen != 0); gateT = gateOpen ? 1.0f : 0.0f;
        for (int i = 0; i < NNOTES && i < 32; i++) read[i] = s.read[i] != 0;
        spiderDead = s.spiderDead != 0; haveKey = s.haveKey != 0; spiderT = spiderDead ? 9.0f : 0.0f; placeKey();
        say("you pick up where you left off."); return true;
    }
    void resetZombie() { trailN = 0; memset(&zb, 0, sizeof zb); zb.home = zb.pos = V(LAND_X, 30.3f, -108.5f); zb.homeYaw = zb.yaw = 0; zb.groanT = 4; }
    void say(const char* s) { snprintf(msg, sizeof msg, "%s", s); msgT = 5; }
    vec3 eye() const { return pos + V(0, eyeH, 0); }
    vec3 fwd() const { return dirFrom(yaw, pitch); }
    vec3 right() const { return V(cosf(yaw), 0, sinf(yaw)); }

    const char* lead() const {   // what to do next, in the voice of the paperwork
        if (ending || scen == SC_LANDING) return "";
        if (!read[0]) return "the shed at the foot of the pier";
        if (!visitedB1) { if (!haveCard && !read[1]) return "LAB 1, the concrete block on the north point"; if (haveCard) return "the observatory, south-west"; return "find a way down"; }
        if (!power) return "the generator hall, east end of B1";
        if (!visitedB4) return "the freight lift, south-east of the control room";
        return "the seat";
    }
    void goTo(int sp, int sound, int style = 0) { if (fadeDir != 0) return; pendingSpot = sp; fadeDir = 1; fadeStyle = style; fadeSound = sound; if (sound >= 0 && au) au->ui(sound, .7f); }
    void interact(int id) {
        Inter& I = world.inters[id];
        switch (I.type) {
        case I_NOTE: if (!read[I.arg]) { read[I.arg] = true; readCount++; journal.push_back(I.arg); dread = tmin(1.0f, dread + .06f); } lastRead = I.arg; if (au) au->ui(S_PAPER, .6f); break;
        case I_CARD: if (!haveCard) { haveCard = true; say("a level-2 keycard. the photo on it has been scratched off."); if (au) au->ui(S_CARD, .7f); } break;
        case I_LADDER: goTo(I.arg, S_CLANK); break;
        case I_ELEV: if (I.arg2 == REQ_CARD && !haveCard) { say("the panel wants a level-2 card."); if (au) au->ui(S_DENY, .5f); break; } if (I.arg2 == REQ_POWER && !power) { say("dead. no power down here."); if (au) au->ui(S_DENY, .5f); break; } goTo(I.arg, S_LIFT); break;
        case I_SWITCH: if (!power) { power = true; dread = tmin(1.0f, dread + .2f); say("the turbines catch. every light in B1 comes on at once."); if (au) au->ui(S_THUNK, 1.0f); flash = .6f; } else say("it won't go back."); break;
        case I_RADIO: if (au) au->ui(S_RADIO, .55f); say("a music box. then numbers. they are where you are standing."); break;
        case I_SEAT: ending = END_SIT; endT = 0; if (au) au->ui(S_LOST, .9f); break;
        case I_PLUG: ending = END_PLUG; endT = 0; if (au) { au->ui(S_THUNK, 1.0f, .5f); au->ui(S_STING, .9f, .7f); } break;
        case I_DOOR: goTo(I.arg, S_DOOR, 1); break;
        case I_TERM: if (!haveZCard) { say("ACCESS CARD REQUIRED. the reader beside it blinks red."); if (au) au->ui(S_DENY, .5f); } else { termReq = true; if (au) au->ui(S_CARD, .6f, 1.2f); } break;
        case I_ZCARD: if (!haveZCard) { haveZCard = true; say("his access card. W7-114, M. TELLER, MAINTENANCE. the photo is the face you shot."); if (au) au->ui(S_CARD, .7f); } break;
        case I_GATE: if (!gateOpen) { say(haveZCard ? "locked. the reader on the pillar is dead. it's run from the terminal in W-7." : "locked, chain and bolt. the reader on the pillar is dead."); if (au) au->ui(S_CLANK, .4f, 1.4f); } break;
        case I_BLAST: say("SECTOR 2. sealed from the inside. something on the other side is leaning on it."); if (au) au->ui(S_THUNK, .5f, .6f); break;
        case I_KEY: if (!haveKey) { haveKey = true; placeKey(); say("a small steel key, warm, on a loop of wire. the spider had been sitting on it."); if (au) au->ui(S_CARD, .7f, 1.5f); } break;
        case I_GUN: if (!haveGun) { haveGun = true; ammo = GUN_FOUND; say("a pistol. room for twelve, but only three rounds in it. left click to fire. aim for the head."); if (au) { au->ui(S_CARD, .7f, .7f); au->ui(S_DRY, .5f, .8f); } } break;
        }
    }
    bool hunted() const { return scen == SC_LANDING ? zb.state == 1 : w.on; }   // something is after you: the world goes to blood
    bool interVisible(const Inter& I) const { if (I.type == I_CARD && haveCard) return false; if (I.type == I_GUN && (haveGun || scen != SC_LANDING)) return false;
        if (I.type == I_ZCARD && (!cardDropped || haveZCard)) return false; if (I.type == I_GATE && gateOpen) return false; if (I.type == I_KEY && (!keyLanded() || haveKey)) return false; if (I.type == I_DOOR && !world.sees(eye(), I.pos)) return false; return true; }
    int findLook() const {
        vec3 e = eye(), f = fwd(); int best = -1; float bd = 1e9f;
        for (size_t i = 0; i < world.inters.size(); i++) { const Inter& I = world.inters[i]; if (!interVisible(I)) continue; vec3 d = I.pos - e; float L = len(d); if (L > I.r + .6f) continue; float c = dot(d, f) / tmax(L, 1e-3f); if (c < .80f && L > .8f) continue; float score = L * (2 - c); if (score < bd) { bd = score; best = (int)i; } }
        return best;
    }

    // ---------------------------------------------------------------- the figure
    void watcherUpdate(float dt) {
        int z = zone(); if (ending || fadeDir != 0 || scen == SC_LANDING || z == ZONE_LAND) { w.on = false; return; }
        float pace = 1.0f + dread * 1.5f + (night ? .6f : 0);
        w.fade = approach(w.fade, w.on ? 1.0f : 0.0f, dt * 2);
        if (!w.on) {
            w.nextT -= dt * pace; if (w.nextT > 0) return;
            const std::vector<vec3>& S = world.watchSpots[z]; if (S.empty()) { w.nextT = 10; return; }
            vec3 e = eye(), f = fwd(); float want = z == ZONE_SURF ? 36.0f : 20.0f;
            for (int k = 0; k < 60; k++) { vec3 p = S[(size_t)(rnd() * S.size()) % S.size()]; if (z == ZONE_SURF) { p = p + V(rnd(-6, 6), 0, rnd(-6, 6)); p.y = world.height(p.x, p.z); if (p.y < .5f) continue; }
                vec3 d = p - e; float L = len2(d); if (L < want * .6f || L > want * 1.5f) continue; vec3 dn = norm(V(d.x, 0, d.z)); float side = dot(dn, norm(V(f.x, 0, f.z))); if (side < .2f || side > .93f) continue;   // at the edge of your view, not dead ahead
                if (!world.sees(e, p + V(0, 1.6f, 0))) continue;
                w.on = true; w.pos = p; w.zone = z; w.lookT = w.seenT = w.hideT = 0; w.yaw = yawOf(e - p); break; }
            if (!w.on) w.nextT = 3; return;
        }
        if (w.zone != z) { w.on = false; w.nextT = 20; return; }
        vec3 e = eye(), d = w.pos + V(0, 1.4f, 0) - e; float L = len(d); float c = dot(d * (1 / tmax(L, 1e-3f)), fwd());
        bool looked = c > .94f && world.sees(e, w.pos + V(0, 1.5f, 0));
        bool inView = c > .55f;
        w.yaw = yawOf(e - w.pos);
        if (looked) { w.lookT += dt; w.hideT = 0; } else w.lookT = tmax(0.0f, w.lookT - dt * .5f);
        if (!inView) {   // it only moves when you are not looking
            w.hideT += dt; if (w.hideT > 1.2f) { w.hideT = 0; vec3 to = e - w.pos; to.y = 0; float step = tmin(len2(to) - 1.0f, (z == ZONE_SURF ? 9.0f : 6.0f) * pace); if (step > 0) { vec3 np = w.pos + norm(to) * step; if (z == ZONE_SURF) np.y = world.height(np.x, np.z); else np.y = w.pos.y; vec3 test = np; world.collide(test, .3f, 1.8f, .45f); w.pos = test; if (z == ZONE_SURF) w.pos.y = world.height(w.pos.x, w.pos.z); if (au) au->at(S_WHISPER, w.pos - e, right(), .25f, 6); } }
        }
        float near_ = 1 - smooth(4, 30, L);
        glitch = tmax(glitch, near_ * .5f + (looked ? tmin(1.0f, w.lookT) * .5f : 0));
        if (looked && w.lookT > 1.6f) { w.on = false; w.nextT = rnd(25, 50); if (au) au->ui(S_STING, .6f, 1.2f); glitch = 1; return; }   // stared down: it's gone
        if (L < 2.2f) loseTime();
        if (L < 14 && looked && w.seenT == 0) { w.seenT = 1; if (au) au->ui(S_STING, .8f); }
    }
    void loseTime() {
        w.on = false; w.nextT = rnd(30, 60); lost++; lostT = 3.2f; glitch = 1; if (au) au->ui(S_LOST, 1.0f);
        clock += rnd(50, 140);
    }
    void wakeSomewhere() {
        int z = zone(); vec3 p; float y;
        if (z == ZONE_SURF && !world.wake.empty()) { const Spot& s = world.wake[(size_t)(rnd() * world.wake.size()) % world.wake.size()]; p = s.pos; y = s.yaw; }
        else { int sp = z == ZONE_B1 ? (power ? SP_FRT_B1 : SP_HATCH_BOT) : SP_FRT_B4; p = world.spot[sp].pos; y = world.spot[sp].yaw; }
        pos = p; yaw = y; pitch = -.3f; vel = V(0, 0, 0);
        static const char* LINES[] = { "you are somewhere else. your watch says it has been a while.", "there is sand in your boots that wasn't there.", "your torch battery is warm, like it has been on for hours.", "you remember none of the walk here." };
        say(LINES[lost % 4]);
    }

    // ---------------------------------------------------------------- moving
    void move(float dt, float fwdIn, float sideIn, bool jump, bool sprint, bool crouchIn) {
        crouch = crouchIn; float tgt = crouch ? 1.05f : 1.62f; eyeH = approach(eyeH, tgt, dt * 5);
        float sp = crouch ? 1.2f : sprint ? 8.0f : 5.6f; bool under = zone() != ZONE_SURF; sprinting = sprint && !crouch;   // sneak, walk (the old run), run
        vec3 f = V(sinf(yaw), 0, -cosf(yaw)), r = right();
        vec3 wish = f * fwdIn + r * sideIn; float wl = len(wish); if (wl > 1) wish = wish * (1 / wl);
        float acc = grounded ? 12 : 2.5f; vel.x = damp(vel.x, wish.x * sp, acc, dt); vel.z = damp(vel.z, wish.z * sp, acc, dt);
        (void)jump;   // no jumping: your feet stay on the ground
        vel.y -= 13.0f * dt; vec3 np = pos + vel * dt;
        float ht = crouch ? 1.15f : 1.8f; world.collide(np, .32f, ht, .45f);
        float g = world.ground(np, .32f, .45f); if (!under && np.y < -3) { /* the sea: you can't swim out */ }
        if (np.y <= g) { if (!grounded && vel.y < -6 && au) au->ui(S_HARD0, .4f); np.y = g; vel.y = 0; grounded = true; } else grounded = np.y - g < .05f && vel.y <= 0;
        float cl = world.ceiling(np, .32f, np.y + ht); if (np.y + ht > cl) { np.y = tmin(np.y, cl - ht); if (vel.y > 0) vel.y = 0; }
        if (!under && np.y < .3f) { float sd = world.coastAt(np.x, np.z), so = world.coastAt(pos.x, pos.z); if (sd < -1.5f && sd < so) { np.x = pos.x; np.z = pos.z; np.y = tmax(np.y, world.height(np.x, np.z)); } }   // you can wade, not swim: the swell won't let you further out
        pos = np;
        float hs = len2(vel); speed = hs; noise = hs < .4f ? NOISE_NONE : crouch ? NOISE_SNEAK : sprinting ? NOISE_RUN : NOISE_WALK;
        if (grounded && hs > .5f) { stepT += hs * dt; bobA = approach(bobA, 1, dt * 4); float stride = crouch ? 1.0f : sprinting ? 2.6f : 2.0f; if (stepT > stride) { stepT -= stride; footstep(); } } else bobA = approach(bobA, 0, dt * 4);
        bob += dt * hs * 1.9f;
    }
    void footstep() {
        if (!au) return; int z = zone(); int s; float g = .35f;
        if (z == ZONE_LAND) { bool hard = pos.y > .5f && (pos.y < 30.0f || pos.y > 30.31f || pos.z > -19.6f);   /* stairs, landings, the hut floor */ s = hard ? S_HARD0 + (int)(rnd() * 3) % 3 : S_STEP0 + (int)(rnd() * 3) % 3; g = hard ? .3f : .35f; if (sprinting) g *= 1.3f; }
        else if (z != ZONE_SURF) { vec3 p = pos; bool wet = false; int cx = (int)floorf((p.x - 3000) / 4), cz = (int)floorf(p.z / 4); (void)cx; (void)cz; wet = (p.x < 3016 && p.z > 60); s = wet ? S_SPLASH : S_HARD0 + (int)(rnd() * 3) % 3; g = wet ? .4f : .3f; }
        else { float gh = world.height(pos.x, pos.z); s = (pos.y > gh + .1f) ? S_HARD0 + (int)(rnd() * 3) % 3 : S_STEP0 + (int)(rnd() * 3) % 3; }
        au->ui(s, g * (crouch ? .4f : 1), .9f + rnd() * .2f);
    }

    void update(float dt) {
        time += dt; if (!ending && scen == SC_ISLAND) clock += dt * (12.0f / 60.0f);   // twelve island minutes to the real one
        msgT = tmax(0.0f, msgT - dt); flash = tmax(0.0f, flash - dt); glitch = tmax(0.0f, glitch - dt * 1.5f);
        float fin = fadeStyle ? 1.25f : 1.6f, fout = fadeStyle ? 1.25f : 1.0f;
        if (fadeDir > 0) { fade += dt * fin; if (fade >= 1) { fade = 1; if (pendingSpot >= 0) { const Spot& s = world.spot[pendingSpot]; pos = s.pos; yaw = s.yaw; pitch = 0; vel = V(0, 0, 0); int was = pendingSpot; pendingSpot = -1; arrive(was); } fadeDir = -1; } }
        else if (fadeDir < 0) { fade -= dt * fout; if (fade <= 0) { fade = 0; fadeDir = 0; fadeStyle = 0; } }
        if (lostT > 0) { float was = lostT; lostT -= dt; if (was > 1.2f && lostT <= 1.2f) wakeSomewhere(); }
        gunCD = tmax(0.0f, gunCD - dt); recoil = tmax(0.0f, recoil - dt * 5); shotT += dt; hitT += dt; punchCD = tmax(0.0f, punchCD - dt);
        if (vmGun != haveGun) { vmGun = haveGun; vm = VM_RAISE; vmT = 0; slideBack = haveGun && ammo == 0; }
        { float was = vmT; vmT += dt;
            if (vm == VM_RELOAD && au) { auto at = [&](float t) { return was < t && vmT >= t; };   // mag out, mag in, slap, the slide
                if (at(.25f)) au->ui(S_CARD, .45f, .55f); if (at(.85f)) au->ui(S_CARD, .55f, .75f); if (at(1.0f)) au->ui(S_DRY, .5f, .6f); if (at(1.15f)) au->ui(S_CARD, .6f, 1.1f); }
            if (vm == VM_RELOAD && was < 1.15f && vmT >= 1.15f) slideBack = false;
            if (vm != VM_IDLE && vmT >= VM_LEN[vm]) { vm = VM_IDLE; vmT = 0; } }
        if (gmanT > 0) gmanT -= dt;
        if (spiderDead && spiderT < 9) { bool was = keyLanded(); spiderT += dt; if (!was && keyLanded()) { placeKey(); if (au) au->at(S_CARD, KEY_SPOT - eye(), right(), .5f, 6, 1.4f); say("something small hits the path with a click. a key."); } }
        if (deadT > 0) { float was = deadT; deadT -= dt; if (was > 1.0f && deadT <= 1.0f) respawn(); if (deadT < 0) deadT = 0; }
        watcherUpdate(dt); zombieUpdate(dt);
        lookAt = (fadeDir == 0 && lostT <= 0 && deadT <= 0 && !ending) ? findLook() : -1;
        if (ending) endT += dt;
    }

    // ---------------------------------------------------------------- the landing: the thing at the mouth of the clearing
    bool inHut() const { return pos.x < LAND_X - 4.2f && pos.x > LAND_X - 13 && pos.z < -88 && pos.z > -97 && pos.y > 29; }
    void zombieMove(vec3 dir, float sp, float dt) {
        Zombie& Z = zb; vec3 np = Z.pos + dir * (sp * dt); world.collide(np, .35f, 1.8f, .45f);
        float g = world.ground(np, .35f, .6f); Z.vy -= 13 * dt; np.y += Z.vy * dt; if (np.y <= g) { np.y = g; Z.vy = 0; }
        Z.gait += len2(np - Z.pos) * 2.4f; Z.pos = np;
    }
    void zombieUpdate(float dt) {
        if (scen != SC_LANDING) return; Zombie& Z = zb; Z.anim += dt;
        gateT = approach(gateT, gateOpen ? 1.0f : 0.0f, dt * .5f);
        if (Z.state != 3) { trailT += dt; if (trailT > .02f) { trailT = 0; ZPose P = zPose(); for (int e = 0; e < 2; e++) { for (int k = 11; k > 0; k--) trail[e][k] = trail[e][k - 1]; trail[e][0] = zEye(P, e); } trailN = tmin(8, trailN + 1); } }
        if (Z.state == 3) { Z.deadT += dt; if (!cardDropped && Z.deadT > .9f) { cardDropped = true; placeCard(Z.pos + World::rotY(V(.45f, .03f, -.45f), Z.yaw)); if (au) au->at(S_CARD, Z.pos - eye(), right(), .4f, 4, .7f); say("something fell out of his jacket. a plastic card."); } return; }
        if (deadT > 0 || ending) return;
        if (Z.stun > 0) { Z.stun -= dt; zombieMove(V(0, 0, 0), 0, dt); return; }
        vec3 e = eye(), to = pos - Z.pos; to.y = 0; float d = len2(to); bool hidden = inHut() || fadeDir != 0;
        auto turnTo = [&](float want, float rate) { float df = wrapAngle(want - Z.yaw); Z.yaw = wrapAngle(Z.yaw + clampf(df, -rate * dt, rate * dt)); };
        if (Z.state != 1 && !hidden && fabsf(pos.y - Z.pos.y) < 4) {
            vec3 fw = V(sinf(Z.yaw), 0, -cosf(Z.yaw)); bool seen = d < 9 && dot(to * (1 / tmax(d, 1e-3f)), fw) > .5f && world.sees(Z.pos + V(0, 1.6f, 0), e);
            bool smelt = d < Z_SMELL, heard = (d < Z_HEAR && noise >= NOISE_WALK) || (d < Z_NOISE && noise >= NOISE_RUN);
            if (smelt || heard || seen) { Z.state = 1; Z.lostT = 0; if (au) au->at(S_SNARL, Z.pos + V(0, 1.6f, 0) - e, right(), .9f, 8); flash = .25f; glitch = .4f;
                say(smelt ? "it smells you." : heard ? "it heard that." : "it sees you."); }
        }
        Z.groanT -= dt; if (Z.groanT <= 0) { Z.groanT = Z.state == 1 ? rnd(1.6f, 3.0f) : rnd(5, 11); if (au) au->at(S_GROAN, Z.pos + V(0, 1.6f, 0) - e, right(), Z.state == 1 ? .8f : .45f, 7, rnd(.85f, 1.1f)); }
        if (Z.state == 0) { turnTo(Z.homeYaw, 1.0f); Z.pos.x = Z.home.x + sinf(Z.anim * .4f) * .05f; }
        else if (Z.state == 1) {
            if (hidden || d > 35) Z.lostT += dt; else Z.lostT = 0;
            if (Z.lostT > (hidden ? 1.5f : 4.0f)) { Z.state = 2; return; }
            if (!hidden) { turnTo(yawOf(to), 6); if (d > .6f) zombieMove(norm(to), 6.2f, dt); }
            else zombieMove(V(0, 0, 0), 0, dt);
            dread = tmin(1.0f, dread + dt * .2f);
            if (!hidden && d < 1.05f && fabsf(pos.y - Z.pos.y) < 1.5f) caught();
        } else {
            vec3 h = Z.home - Z.pos; h.y = 0; float hd = len2(h);
            if (hd < .3f) { Z.state = 0; Z.pos = Z.home; } else { turnTo(yawOf(h), 3); zombieMove(norm(h), 1.6f, dt); }
            dread = tmax(0.0f, dread - dt * .1f);
        }
        if (Z.state != 1) dread = tmax(0.0f, dread - dt * .05f);
    }
    // its pose, shared by the drawing and the bullets so what you see is what you hit
    ZPose zPose() const { const Zombie& Z = zb; ZPose p; p.hunt = Z.state == 1; p.sw = Z.state == 0 ? 0 : sinf(Z.gait); p.sway = Z.state == 0 ? sinf(Z.anim * .9f) * .05f : 0; p.hunch = p.hunt ? .16f : .07f;
        p.bob = Z.state == 0 ? sinf(Z.anim * 1.8f) * .015f : fabsf(cosf(Z.gait)) * .05f; p.tilt = Z.state == 0 ? .06f + sinf(Z.anim * .5f) * .03f : 0; if (Z.stun > 0) p.tilt = .12f * sinf(Z.stun * 20); return p; }
    vec3 zPt(const ZPose& p, float x, float y, float z) const { return zb.pos + World::rotY(V(x + p.sway * (y - .9f) * .4f, y, z), zb.yaw); }
    vec3 zEye(const ZPose& p, int side) const { float hy = 1.70f + p.bob - (p.hunt ? 0 : .05f), hz = -p.hunch - (p.hunt ? .12f : .06f); return zPt(p, p.tilt + (side ? .045f : -.045f), hy + .03f, hz - .125f); }
    vec3 zHead(const ZPose& p) const { return zPt(p, p.tilt, 1.70f + p.bob - (p.hunt ? 0 : .05f), -p.hunch - (p.hunt ? .12f : .06f)); }
    // the pistol: three rounds, and only the head counts
    void shoot() {
        if (!haveGun || gunCD > 0 || deadT > 0 || fadeDir != 0 || vm == VM_RELOAD || vm == VM_RAISE) return;
        if (ammo <= 0) { gunCD = .3f; vm = VM_DRY; vmT = 0; if (au) au->ui(S_DRY, .6f); say("click. nothing left."); return; }
        vec3 e = eye(), d = fwd();   // the bullet leaves before the kick
        ammo--; gunCD = .45f; recoil = 1; shotT = 0; vm = ammo ? VM_FIRE : VM_FIRE_LAST; vmT = 0; if (!ammo) slideBack = true; if (au) au->ui(S_SHOT, 1.0f, .95f + rnd() * .1f); pitch = tmin(1.45f, pitch + .04f);
        if (scen != SC_LANDING) return;
        if (!spiderDead) {   // the spider: small, so the shot only has to come close
            vec3 c = spiderPos(), w = c - e; float t = dot(w, d), m2 = dot(w, w) - t * t;
            if (t > 0 && t < 90 && m2 < .22f * .22f && world.sees(e, c)) { spiderDead = true; spiderT = 0; lastHit = c; hitT = 0; say("the spider bursts. something drops out of the branch with it."); }
        }
        if (zb.state == 3) return;
        ZPose P = zPose(); float cs = cosf(zb.yaw), sn = sinf(zb.yaw);
        Box head = { zHead(P), V(.13f, .15f, .14f), cs, sn }, torso = { zPt(P, 0, 1.2f + P.bob, -P.hunch * .5f), V(.30f, .36f, .17f), cs, sn }, legs = { zPt(P, 0, .45f, 0), V(.22f, .45f, .13f), cs, sn };
        bool hitHead = world.segHitsBox(e, d, 90, head) && world.sees(e, head.c), hitBody = !hitHead && (world.segHitsBox(e, d, 90, torso) || world.segHitsBox(e, d, 90, legs)) && world.sees(e, torso.c);
        if (hitHead) {
            {   // behind it and off to one side, facing you; gone again before you can be sure
                vec3 aw = zb.pos - pos; aw.y = 0; float l = sqrtf(aw.x * aw.x + aw.z * aw.z); aw = l > .01f ? aw * (1 / l) : dirFrom(yaw, 0);
                vec3 sd = V(-aw.z, 0, aw.x); float side = rnd() < .5f ? -1.0f : 1.0f;
                gmanP = zb.pos + aw * 4.5f + sd * (2.6f * side); gmanP.y = zb.pos.y; gmanYaw = yawOf(pos - gmanP); gmanT = .11f; }
            zb.state = 3; zb.deadT = 0; zb.stun = 0; lastHit = head.c; hitT = 0; dread = 0; glitch = .6f; if (au) au->at(S_SNARL, head.c - e, right(), .6f, 8, 1.6f); say(ammo ? "it goes down, and it stays down." : "it goes down, and it stays down. that was the last round."); return; }
        if (hitBody) { zb.stun = .7f; lastHit = torso.c; hitT = 0; if (au) au->at(S_SNARL, torso.c - e, right(), .8f, 8, .8f); say(ammo ? "it barely notices. the head." : "it barely notices. and that was the last round."); }
        float dist = len2(zb.pos - pos); if (zb.state != 1 && (hitBody || dist < 45) && !inHut()) { zb.state = 1; zb.lostT = 0; if (!hitBody) say("the shot rolls off the cliffs. something turns around."); }
    }
    // r: drop the magazine, seat it again, rack the slide. There is no spare, so it's the same rounds going back in.
    void reload() {
        if (!haveGun || deadT > 0 || fadeDir != 0 || vm == VM_RELOAD || vm == VM_RAISE) return;
        vm = VM_RELOAD; vmT = 0; gunCD = VM_LEN[VM_RELOAD];
        say(ammo ? (ammo == 1 ? "one round. you seat the magazine again anyway." : "you check the magazine and seat it again.") : "the magazine's empty. you slap it back in out of habit.");
    }
    // no pistol: left click punches. Right, left, right. It won't kill anything, but it'll make it stagger.
    void punch() {
        if (haveGun || punchCD > 0 || deadT > 0 || fadeDir != 0 || vm == VM_RAISE) return;
        vm = punchLeft ? VM_PUNCH_L : VM_PUNCH_R; vmT = 0; punchLeft = !punchLeft; punchCD = .34f; punches++;
        if (au) au->ui(S_DRY, .35f, .35f + rnd() * .1f);
        if (scen != SC_LANDING || zb.state == 3) return;
        vec3 to = zb.pos - pos; to.y = 0; float d = len2(to); vec3 f = dirFrom(yaw, 0);
        if (d < 1.7f && fabsf(zb.pos.y - pos.y) < 1.2f && dot(to * (1 / tmax(d, 1e-3f)), f) > .55f) {
            punchHits++; zb.stun = .55f; lastHit = zHead(zPose()); hitT = 0; glitch = .25f;
            if (au) { au->ui(S_HARD0, .9f, .6f); au->at(S_SNARL, zb.pos + V(0, 1.6f, 0) - eye(), right(), .7f, 8, .9f); }
            if (zb.state != 1 && !inHut()) { zb.state = 1; zb.lostT = 0; }
            say(punchHits == 1 ? "your knuckles split on its jaw. it just leans back in." : "it rocks back. it doesn't feel it.");
        }
    }
    int addAmmo(int n) { int was = ammo; ammo = tmin(GUN_MAX, ammo + n); return ammo - was; }   // for rounds found later; returns how many fitted
    void caught() { deadT = 3.0f; deaths++; if (au) { au->ui(S_SNARL, 1.0f, .8f); au->ui(S_STING, .9f, .8f); } glitch = 1; flash = .6f; vel = V(0, 0, 0); }
    void respawn() {
        const Spot& s = world.spot[SP_LAND_TOP]; pos = s.pos; yaw = s.yaw; pitch = -.05f; vel = V(0, 0, 0); resetZombie(); dread = 0;
        static const char* L[] = { "the top of the stairs again. it's back where it was.", "again. it's standing at the clearing like nothing happened.", "the sea sounds closer than it should." };
        say(L[(deaths - 1) % 3]);
    }
    void arrive(int sp = -1) {
        if (scen == SC_LANDING) {
            if (sp == SP_HUT_IN && !hutSeen) { hutSeen = true; say("diesel and old rain. the screen is on. nobody has been in here for years."); }
            if (sp == SP_HUT_IN && zb.state == 1) zb.lostT = 1.0f;
            return;
        }
        int z = zone();
        if (z == ZONE_B1 && !visitedB1) { visitedB1 = true; say("the air down here is warm and smells of hot dust."); }
        if (z == ZONE_B4 && !visitedB4) { visitedB4 = true; dread = tmin(1.0f, dread + .2f); say("applause. a recording of applause. it stops when you step out."); }
        if (z == ZONE_SURF && visitedB1 && !night) { night = true; clock = tmax(clock, 23 * 60.0f + 40); say("it's night. you were down there for hours."); }
        w.on = false; w.nextT = 15;
    }
};
