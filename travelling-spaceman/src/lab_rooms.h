// lab_rooms.h - one tiny room for every pair of things in the lab. A room comes with the key presses that show what it is about;
// the lab plays them once in private to find out what happens, and that is the text you read next to the room.
#pragma once
#include "lab_sim.h"

enum Table { TB_PIECE, TB_RULE, TB_GROUND, TB_MACHINE, TB_BESIDE, TB_TOP, TB_TOOL, TB_LIGHT, TB_N };
static const char* TABLE[TB_N] = { "Pieces", "Rules", "On the grounds", "With machines", "Into each other", "On each other", "Tools", "Light on ground" };
static const char* TABLE_KEY[TB_N] = { "piece", "rule", "ground", "machine", "into", "ontop", "tool", "light" };
static const char* TABLE_SAYS[TB_N] = { "Every single piece. Say no here and all rooms with that piece are skipped.", "How things move when nothing special is about.", "What is on the left goes on to the ground at the top.", "What is on the left meets the machine at the top.", "What is on the left is pushed across bare metal and runs into what is at the top.", "What is on the left ends up standing on what is at the top.", "The tool on the left, used with what is at the top.", "The light on the left is switched on and falls on the ground at the top." };
// every piece has a number: grounds, machines, bodies, the infection, tools
static const int P_GROUND = 0, P_MACHINE = NGROUND, P_BODY = P_MACHINE + MC_N, P_ROT = P_BODY + B_N, P_TOOL = P_ROT + 1, NPIECE = P_TOOL + TL_N, NRULE = 12;
static const char* RULE[NRULE] = { "Round the edge", "Nothing holds it", "Riding along", "Scraped off", "A stack round the edge", "You ride too", "Long block over the edge", "Tied crate over the edge", "Two in a row", "On a raft", "The ground goes away", "Tied, and the ground goes away" };
static const char* PIECE_SAYS[NPIECE] = {
    "The default. Holds everything on every side, whatever it looks like.", "You walk on it as normal. Cargo gets no grip and slides straight off.", "The other way round: you slip, cargo stays put.", "Everything slides, round edges too, until something stops it.", "Stops whatever slides. Pressed flat into ice once something has been on it.", "Ice that breaks up behind whatever crosses it, and leaves water.", "Holds once. Crumbles when what stood on it leaves.", "Holds and sticks. Getting out takes one extra push.", "Deadly for you, bursts packages and balloons. Everything else rests on top.",
    "Deadly for you. Most things that fall in fill it up.", "Deadly for you. Eats what falls in and can't be filled, except with glass.", "You can't swim. Most crates float and become a bridge.", "Water with a current. What floats is carried one tile each step.", "Carries what is on it one tile each step.", "You can run across, but never wait. Burns what can burn.", "Light goes through. Stone and iron break it.", "What flies into it bounces straight back.", "Iron and magnets stick to it for good.",
    "Wants something heavy on it. Switches everything of its color.", "Harmless light in a straight line. An eye that sees it switches its color.", "Light that burns: deadly for you, melts and dries things.", "A floor that is only there while it is switched on.", "A wall that is only there while it is switched off.", "Holds everything while it is on, and nothing while it is off.", "A low fence on the line between two tiles.", "A railing that a switch opens.", "Lets things through one way only.", "Turns whatever comes to rest on it a quarter.", "Throws up what is pushed on to it.", "Blows things in front of it one tile each step.", "Two rings. In at one, out at the other.",
    "You: a push moves one thing one tile.", "Repeats what you do, three steps late. It is solid and can push.", "Takes a step towards you whenever you do something. Weighs nothing.", "The plain crate. One push, one tile.", "What a delivery is about. Easy to lose.", "Too heavy to push without strong arms. In this lab you may borrow them.", "Its sides are bare metal, so nothing cargo stays on top of it.", "Slides on any firm ground until something stops it.", "Sticks to every crate it touches, and they move as one from then on.", "Light goes through it. Heavy things smash it.", "Bounces back from whatever it runs into.", "Drinks a whole pool of water dry.", "Pulls iron from three tiles away.", "Goes off when something knocks into it, or when it gets hot.", "Pushed from the side it rolls on and on. Pushed from the end it moves one tile.", "No ground holds it. One push and it floats until something stops it.", "Turns a beam of light. Rolls over when it goes round an edge.", "Splits a beam in two.", "Spikes on top and on one side.", "Two tiles long. Hangs on as long as one half is on the ground.", "Three tiles round a corner. Otherwise like the long block.", "Always falls the same way, whatever you do. It never goes round an edge.",
    "Follows your trail, one tile each step. An infected tile is deadly.",
    "Push two in a row, and things that are too heavy otherwise.", "Walk over liquids, spikes, anything. But you can't push or go round edges.", "Stop wherever you like on ice and moss.", "Jump over two tiles from firm ground.", "Reel light things to you, and yourself to heavy things and walls.", "Turn what is in front of you a quarter.", "Climb one step, on to crates too.", "Climb up to three steps." };

static std::string pieceName(int p) { return p < P_MACHINE ? GT[p + 1] : p < P_BODY ? MT[p - P_MACHINE] : p < P_ROT ? BT[p - P_BODY] : p == P_ROT ? "Infection" : TT[p - P_TOOL]; }
static int rowsOf(int t) { switch (t) { case TB_PIECE: return NPIECE; case TB_RULE: return NRULE; case TB_GROUND: return B_N + 1; case TB_MACHINE: return B_N; case TB_BESIDE: return NCARGO; case TB_TOP: return NCARGO + 1; case TB_TOOL: return TL_N; case TB_LIGHT: return 2; } return 0; }
static int colsOf(int t) { switch (t) { case TB_PIECE: case TB_RULE: return 1; case TB_GROUND: case TB_LIGHT: return NGROUND; case TB_MACHINE: return MC_N; case TB_BESIDE: case TB_TOP: return NCARGO; case TB_TOOL: return NGROUND + NCARGO; } return 0; }
static int rowPiece(int t, int r) { switch (t) { case TB_PIECE: return r; case TB_GROUND: case TB_MACHINE: return P_BODY + r; case TB_BESIDE: return P_BODY + B_WOOD + r; case TB_TOP: return r ? P_BODY + B_WOOD + r - 1 : P_BODY; case TB_TOOL: return P_TOOL + r; case TB_LIGHT: return P_MACHINE + (r ? MC_SUN : MC_LASER); } return -1; }
static int colPiece(int t, int c) { switch (t) { case TB_GROUND: case TB_LIGHT: return P_GROUND + c; case TB_MACHINE: return P_MACHINE + c; case TB_BESIDE: case TB_TOP: return P_BODY + B_WOOD + c; case TB_TOOL: return c < NGROUND ? c : P_BODY + B_WOOD + c - NGROUND; } return -1; }

static int cargoOx(int k, bool facing) { return k == B_SPIKED && facing ? XM : -1; }
static bool deadlyGround(int g) { return g == G_SPIKE || g == G_LAVA || g == G_ACID || g == G_WATER || g == G_RIVER; }

static bool layGround(Room& r, int row, int g) {
    const int flow = XP; if (row == B_N) { if (deadlyGround(g) || g == G_COALS) return false; r.rot = true; r.box(G_ROCK, 1, 0, 2, 11, 1, 4); r.box(g, 4, 1, 2, 5, 1, 4, flow); r.put(B_HIM, 2, 2, 3); r.script = g == G_BELT ? "XXwwww" : "XXXXXXXw"; return true; }
    if (g == G_RUBBER) { // something has to fly into it
        r.box(G_ROCK, 1, 0, 2, 9, 1, 4); r.box(g, 9, 2, 2, 9, 3, 4); if (row == B_GHOST) return false; if (row == B_CLONE) { r.box(G_MOSS, 7, 1, 4, 8, 1, 4); r.put(B_HIM, 2, 2, 2); r.put(B_CLONE, 6, 2, 4); r.script = "XXXX"; return true; } r.box(row == B_HIM ? G_MOSS : G_METAL, row == B_HIM ? 5 : 6, 1, 3, 8, 1, row == B_CORNER ? 4 : 3); r.put(B_HIM, 2, 2, 3); if (row) r.put(row, 4, 2, 3); r.script = "XXXX"; return true; }
    r.box(G_ROCK, 1, 0, 2, 11, 1, 4); const bool lng = g == G_BELT || g == G_RIVER; const int x1 = lng ? 9 : 7;
    if (row == B_HIM) { r.box(g, 4, 1, 2, lng ? 8 : 6, 1, 4, flow); r.put(B_HIM, 2, 2, 3); r.script = g == G_COALS ? "XXw" : g == G_BELT ? "XXwww" : "XXXXXX"; return true; }
    if (row == B_CLONE) { r.box(g, 7, 1, 4, lng ? 9 : 8, 1, 4, flow); r.put(B_HIM, 2, 2, 2); r.put(B_CLONE, 5, 2, 4); r.script = g == G_BELT ? "XXwwwwww" : "XXXXXXXX"; return true; }
    if (row == B_GHOST) { r.box(g, 6, 1, 2, 7, 1, 4, flow); r.put(B_HIM, 2, 2, 3); r.put(B_GHOST, 10, 2, 3); r.script = "wwwww"; return true; }
    r.box(g, 6, 1, 3, x1, 1, 3, flow); if (row == B_CORNER) r.box(g, 6, 1, 4, x1, 1, 4, flow); r.put(B_HIM, 2, 2, 3); r.put(row, 4, 2, 3); r.script = lng && (row == B_LONG || row == B_CORNER) ? "XXXXwww" : row == B_LONG || row == B_CORNER || g == G_GOO || g == G_DUST || g == G_SNOW ? "XXXXXX" : lng ? "XXXwww" : "XXXXX"; return true;
}
static bool layMachine(Room& r, int row, int m) {
    r.box(G_ROCK, 1, 0, 1, 11, 1, 5); const bool him = row == B_HIM; std::string go = him ? "XXXX" : "XXX"; if ((row == B_ICE || row == B_BARREL || row == B_BALLOON) && (m == MC_PLATE || m == MC_LASER || m == MC_SUN || m == MC_FAN || m == MC_TURNER)) { r.box(G_ROCK, 7, 2, 3, 7, 2, 3); go = "XX"; } /* these three don't stop by themselves */
    if (row == B_CLONE) { r.put(B_HIM, 2, 2, m == MC_GATE ? 1 : 5); r.put(B_CLONE, 4, 2, 3); go = "XXwwww"; } else if (row == B_GHOST) { r.put(B_HIM, 2, 2, 3); r.put(B_GHOST, 9, 2, 3); go = "wwwww"; } else { r.put(B_HIM, 2, 2, 3); if (!him) r.put(row, 4, 2, 3); }
    auto stone = [&](int ch) { r.o[lat(3, 2, 5)] = O_PLATE; r.oa[lat(3, 2, 5)] = (u8)ch; r.put(B_STONE, 3, 2, 5); }; if (row == B_CLONE && (m == MC_LIGHT || m == MC_PANEL)) return false;
    switch (m) {
    case MC_PLATE: r.o[lat(6, 2, 3)] = O_PLATE; r.box(G_FIELD, 9, 2, 2, 9, 2, 4); r.script = go; break;
    case MC_LASER: r.box(G_LASER, 6, 2, 1, 6, 2, 1, ZP); r.box(G_EYE, 6, 2, 5, 6, 2, 5); r.box(G_FIELD, 9, 2, 2, 9, 2, 4); r.script = go; break;
    case MC_SUN: r.box(G_SUN, 6, 2, 1, 6, 2, 1, ZP); r.box(G_ROCK, 6, 2, 5, 6, 2, 5); r.script = go; break;
    case MC_LIGHT: r.box(0, 6, 0, 1, 7, 1, 5); r.box(G_LIGHT, 6, 1, 3, 7, 1, 3); if (row == B_CORNER) r.box(G_LIGHT, 6, 1, 4, 7, 1, 4); stone(0); r.script = him ? "XXXXXX" : go + "XX"; break;
    case MC_FIELD: r.box(G_FIELD, 6, 2, 2, 6, 2, 4); r.script = go; break;
    case MC_PANEL: r.box(G_PANEL, 5, 1, 2, 8, 1, 4); stone(0); r.script = him ? "XXXXXX" : go + "XX"; break;
    case MC_RAIL: for (int z = 1; z <= 5; z++) r.e.push_back({ (u16)lat(5, 2, z), XP, R_RAIL, 0 }); r.script = go; break;
    case MC_GATE: for (int z = 1; z <= 5; z++) r.e.push_back({ (u16)lat(5, 2, z), XP, R_GATE, 0 }); stone(0); r.script = go; break;
    case MC_FLAP: for (int z = 1; z <= 5; z++) r.e.push_back({ (u16)lat(5, 2, z), XP, R_FLAP, 0 }); r.script = him ? "XXXXxxx" : go; break;
    case MC_TURNER: r.box(G_TURNER, 6, 1, 3, 6, 1, 3); r.script = go; break;
    case MC_SPRING: r.o[lat(6, 2, 3)] = O_SPRING; r.box(G_ROCK, 5, 6, 2, 8, 6, 4); r.script = go; break;
    case MC_FAN: r.box(G_FAN, 6, 2, 1, 6, 2, 1, ZP); r.script = go + "ww"; break;
    case MC_TELE: r.o[lat(6, 2, 3)] = r.o[lat(9, 2, 4)] = O_TELE; r.tele[0] = lat(6, 2, 3); r.tele[1] = lat(9, 2, 4); r.script = go; break; }
    return true;
}
static bool layTool(Room& r, int tl, int col) {
    r.tools = 1u << tl; const bool ground = col < NGROUND; const int g = col + 1, k = B_WOOD + col - NGROUND;
    if (ground) { switch (tl) {
        case TL_STICKS: case TL_CLEATS: if (g == G_RUBBER) return false; if (tl == TL_CLEATS && deadlyGround(g)) return false; return layGround(r, B_HIM, g);
        case TL_JUMP: if (deadlyGround(g) || g == G_BELT) return false; r.box(G_ROCK, 1, 0, 2, 11, 1, 4); r.box(g, 4, 1, 2, 4, 1, 4); r.box(0, 5, 0, 2, g == G_RUBBER ? 7 : 6, 1, 4); r.put(B_HIM, 2, 2, 3); r.script = "XXU"; return true;
        case TL_HOOK: r.box(G_ROCK, 1, 0, 2, 9, 1, 4); r.box(0, 5, 0, 2, 7, 1, 4); r.box(g, 9, 2, 2, 9, 3, 4, XP); r.put(B_HIM, 2, 2, 3); r.script = "XU"; return true; } return false; }
    r.box(G_ROCK, 1, 0, 1, 11, 1, 5); r.put(B_HIM, 2, 2, 3); if (k == B_STONE) r.tools |= 1u << TL_MUSCLE;
    switch (tl) {
    case TL_STRONG: r.put(k, 4, 2, 3, cargoOx(k, false)); r.put(B_WOOD, k == B_LONG || k == B_CORNER ? 6 : 5, 2, 3); r.script = "XXX"; return true;
    case TL_STICKS: if (k != B_WOOD) return false; r.put(k, 4, 2, 3); r.script = "XX"; return true;
    case TL_HOOK: r.put(k, 8, 2, 3); r.script = "U"; return true;
    case TL_TURN: r.put(k, 4, 2, 3); r.script = "XU"; return true;
    case TL_STOOL: r.box(G_ROCK, k == B_LONG || k == B_CORNER ? 6 : 5, 2, 2, 7, 2, 4); r.put(k, 4, 2, 3); r.script = "XXX"; return true;
    case TL_LADDER: if (k != B_WOOD) return false; r.box(G_ROCK, 6, 2, 2, 9, 3, 4); r.put(k, 5, 2, 3); r.script = "XXXX"; return true; } return false;
}
static bool layRule(Room& r, int n) {
    switch (n) {
    case 0: r.box(G_ROCK, 2, 0, 2, 7, 3, 4); r.put(B_HIM, 4, 4, 3); r.put(B_WOOD, 6, 4, 3); r.script = "XXXX"; return true;
    case 1: r.box(G_ROCK, 1, 0, 2, 11, 1, 4); r.box(G_METAL, 5, 1, 2, 8, 1, 4); r.put(B_HIM, 2, 2, 3); r.put(B_WOOD, 4, 2, 3); r.script = "XX"; return true;
    case 2: case 3: r.box(G_ROCK, 1, 0, 2, 11, 1, 4); if (n == 3) r.box(G_ROCK, 6, 3, 2, 8, 3, 4); r.put(B_HIM, 2, 2, 3); r.put(B_WOOD, 4, 2, 3); r.put(B_PACKAGE, 4, 3, 3); r.script = "XXXX"; return true;
    case 4: r.box(G_ROCK, 2, 0, 2, 7, 3, 4); r.put(B_HIM, 4, 4, 3); r.put(B_WOOD, 6, 4, 3); r.put(B_PACKAGE, 6, 5, 3); r.script = "XXXX"; return true;
    case 5: r.box(G_ROCK, 1, 0, 2, 11, 1, 4); r.box(G_BELT, 4, 1, 3, 8, 1, 3, XP); r.put(B_HIM, 4, 3, 3); r.put(B_WOOD, 4, 2, 3); r.script = "wwwww"; return true;
    case 6: r.box(G_ROCK, 1, 0, 2, 7, 3, 4); r.put(B_HIM, 3, 4, 3); r.put(B_LONG, 5, 4, 3); r.script = "XXXX"; return true;
    case 7: r.box(G_ROCK, 1, 0, 2, 6, 3, 4); r.box(G_ROCK, 7, 0, 2, 10, 0, 4); r.put(B_HIM, 3, 4, 3); r.put(B_TIED, 5, 4, 3); r.script = "XXX"; return true;
    case 8: r.box(G_ROCK, 1, 0, 2, 11, 1, 4); r.put(B_HIM, 2, 2, 3); r.put(B_WOOD, 4, 2, 3); r.put(B_WOOD, 5, 2, 3); r.script = "XX"; return true;
    case 9: r.box(G_ROCK, 1, 0, 2, 11, 1, 4); r.box(G_RIVER, 4, 1, 3, 9, 1, 3, XP); r.s0.t[lat(4, 1, 3)] = G_RAFT; r.s0.ex[lat(4, 1, 3)] = B_WOOD; r.put(B_HIM, 4, 2, 3); r.script = "wwwww"; return true;
    case 10: case 11: r.box(G_ROCK, 1, 0, 2, 11, 1, 4); r.box(0, 6, 0, 2, 7, 1, 4); r.box(G_LIGHT, 6, 1, 3, 7, 1, 3); r.o[lat(3, 2, 3)] = O_PLATE; r.put(B_HIM, 3, 2, 3); r.put(n == 10 ? B_WOOD : B_TIED, 6, 2, 3); r.script = "Xw"; return true; }
    return false;
}
static bool layPiece(Room& r, int p) {
    if (p < P_MACHINE) { const int g = p + 1; return layGround(r, deadlyGround(g) || g == G_LODE ? (g == G_LODE ? B_IRON : B_WOOD) : B_HIM, g); } if (p < P_BODY) { const int m = p - P_MACHINE; return layMachine(r, m == MC_LASER ? B_MIRROR : m == MC_TURNER ? B_LONG : m == MC_RAIL || m == MC_FLAP || m == MC_FIELD || m == MC_SPRING ? B_HIM : B_WOOD, m); }
    if (p == P_ROT) return layGround(r, B_N, G_ROCK); if (p >= P_TOOL) { switch (p - P_TOOL) { case TL_STRONG: return layTool(r, TL_STRONG, NGROUND); case TL_STICKS: return layTool(r, TL_STICKS, G_LAVA - 1); case TL_CLEATS: return layTool(r, TL_CLEATS, G_ICE - 1); case TL_JUMP: return layTool(r, TL_JUMP, 0); case TL_HOOK: return layTool(r, TL_HOOK, NGROUND); case TL_TURN: return layTool(r, TL_TURN, NGROUND + B_LONG - B_WOOD); case TL_STOOL: return layTool(r, TL_STOOL, NGROUND); } return layTool(r, TL_LADDER, NGROUND); }
    const int k = p - P_BODY; if (k == B_HIM) return layRule(r, 0); if (k == B_CLONE) return layGround(r, B_CLONE, G_ROCK); if (k == B_GHOST) return layGround(r, B_GHOST, G_ROCK);
    r.box(G_ROCK, 1, 0, 1, 9, 2, 5); r.put(B_HIM, 2, 3, 3); r.put(k, 4, 3, 3); if (k == B_MAGNET) { r.put(B_IRON, 8, 3, 3); r.script = "XXX"; return true; } if (k == B_BOMB || k == B_HONEY || k == B_GLASS) { r.put(k == B_GLASS ? B_STONE : B_WOOD, k == B_BOMB ? 8 : 7, 3, 3); if (k == B_BOMB) r.box(G_METAL, 6, 2, 3, 7, 2, 3); r.script = "XXXX"; return true; }
    if (k == B_SPONGE) { r.box(G_WATER, 6, 2, 2, 8, 2, 4); r.script = "XXX"; return true; } if (k == B_MIRROR || k == B_PRISM) { r.box(G_LASER, 6, 3, 1, 6, 3, 1, ZP); r.script = "XXX"; return true; } if (k == B_RUBBER) { r.box(G_METAL, 6, 2, 3, 8, 2, 3); r.box(G_ROCK, 9, 3, 2, 9, 3, 4); r.script = "XXX"; return true; } if (k == B_BALLOON) { r.box(0, 6, 0, 1, 8, 2, 5); r.box(G_ROCK, 9, 3, 2, 9, 3, 4); r.script = "XX"; return true; }
    r.script = "XXXXXXX"; return true;
}
// Keeps the lines that are about this pair. Out go what happens to you while you show it, the runway, and what the piece does in every room anyway
static void tidy(Room& r, const std::vector<std::string>& log) {
    const int t = r.table, k = r.pa - P_BODY; const bool pair = t == TB_GROUND || t == TB_MACHINE, cargo = pair && r.pa >= P_BODY + B_WOOD, loose = pair && (k == B_ICE || k == B_BARREL || k == B_BALLOON), rubber = t == TB_GROUND && r.col + 1 == G_RUBBER, plain = t == TB_GROUND && r.col == 0; std::vector<std::string> main, soft; bool sm = false, ss = false;
    for (const std::string& q : log) { const bool sp = q[0] == '!'; const std::string l = sp ? q.substr(1) : q; auto has = [&](const char* x) { return l.find(x) != std::string::npos; }; auto starts = [&](const char* x) { return l.compare(0, strlen(x), x) == 0; };
        if (cargo && ((starts("You ") && !starts("You ride") && !starts("You are caught") && !(k == B_BOMB && starts("You sl")) && !(r.pa == P_ROT && starts("You are stuck"))) || has("gets you.") || has("get you.") || has("holds you."))) continue;
        if (t == TB_MACHINE && k != B_STONE && starts("The stone ")) continue; if (t == TB_LIGHT && starts("You hold")) continue; if (t == TB_TOOL && r.row == TL_TURN && has("without moving it")) continue;
        if ((t == TB_BESIDE || rubber) && (has("metal doesn't hold") || has("on bare metal") || has("sticks to the metal") || has("on the moss"))) continue; if (loose && !plain && has("off into space")) continue; if (t == TB_TOOL && (r.row == TL_STICKS || r.row == TL_JUMP) && has("on bare metal")) continue;
        const bool always = has("slides over any firm ground") || has("rolls on and on") || has("No ground holds") || has("three steps ago") || has("takes a step towards") || has("follows your trail") || (t == TB_TOOL && has("can't be pushed any further"));
        if (always && !plain) { soft.push_back(l); ss |= sp; } else { main.push_back(l); sm |= sp; } }
    const bool some = !main.empty(); r.special = some ? sm : ss; size_t n = 0; for (const std::string& l : some ? main : soft) if (n++ < 5) r.text += (r.text.empty() ? "" : " ") + l;
}
// Builds the room at that place in a table and plays it through. False: there is no such pair
static bool makeRoom(int t, int row, int col, Room& r) {
    r = Room(); r.table = t; r.row = row; r.col = col; r.pa = rowPiece(t, row); r.pb = colPiece(t, col); bool ok = false; int stone = 0;
    switch (t) {
    case TB_PIECE: ok = layPiece(r, row); r.title = pieceName(row); r.key = r.title; break;
    case TB_RULE: ok = layRule(r, row); r.title = r.key = RULE[row]; break;
    case TB_GROUND: ok = layGround(r, row, col + 1); break;
    case TB_MACHINE: ok = layMachine(r, row, col); break;
    case TB_BESIDE: { if (col > row) return false; const int a = B_WOOD + row, b = B_WOOD + col; r.box(G_ROCK, 1, 0, 2, 11, 1, 4); r.box(G_METAL, 5, 1, 3, 7, 1, 3); if (a == B_CORNER) r.box(G_METAL, 5, 1, 4, 7, 1, 4); r.put(B_HIM, 1, 2, 3); r.put(a, 3, 2, 3); r.put(b, 8, 2, 3, cargoOx(b, true)); r.script = "XXXXX"; ok = true; break; }
    case TB_TOP: { const int a = row ? B_WOOD + row - 1 : B_HIM, b = B_WOOD + col; r.box(G_ROCK, 1, 0, 2, 11, 1, 4); r.box(G_ROCK, 1, 2, 2, 5, 2, 4); r.put(B_HIM, row ? 2 : 3, 3, 3); if (row) r.put(a, 4, 3, 3); r.put(b, 6, 2, 3); r.script = "XXX"; ok = true; break; }
    case TB_TOOL: ok = layTool(r, row, col); break;
    case TB_LIGHT: r.box(G_ROCK, 1, 0, 2, 10, 1, 4); r.box(col + 1, 6, 1, 3, 6, 1, 3, XP); r.box(0, 6, 0, 3, 6, 0, 3); r.box(row ? G_SUN : G_LASER, 6, 6, 3, 6, 6, 3, YM); r.s0.ex[lat(6, 6, 3)] = 1; r.o[lat(4, 2, 4)] = O_PLATE; r.put(B_HIM, 2, 2, 4); r.script = "XX"; ok = true; break; }
    if (!ok) return false; for (int i = 0; i < r.s0.nb; i++) stone |= r.s0.b[i].kind == B_STONE; if (stone && r.pa != P_BODY + B_STONE) stone = r.pb == P_BODY + B_STONE; if (stone || (t == TB_PIECE && row == P_BODY + B_STONE)) r.tools |= 1u << TL_MUSCLE;
    if (r.title.empty()) { const std::string a = t == TB_GROUND && row == B_N ? "Infection" : pieceName(r.pa), b = pieceName(r.pb); r.title = t == TB_TOP ? a + " on top of " + b : t == TB_BESIDE ? a + " into " + b : a + " + " + b; r.key = a + "/" + b; } r.key = std::string(TABLE_KEY[t]) + "/" + r.key; for (char& c : r.key) c = c == ' ' ? '-' : (char)tolower(c);
    LabSim q; std::vector<std::string> log; q.begin(r); q.log = &log; for (char c : r.script) q.step(scriptKey(c)); if (t == TB_PIECE) { r.text = PIECE_SAYS[row]; r.special = true; return true; }
    const char* A = t == TB_GROUND && row == B_N ? "the infection" : r.pa >= P_BODY && r.pa < P_ROT ? BN[r.pa - P_BODY] : "it"; std::string who = A; who[0] = (char)toupper(who[0]); const bool you = r.pa == P_BODY; auto s = [&](const char* x, const char* y) { return std::string(you ? x : y); }; tidy(r, log);
    if (t == TB_TOP && r.pa == P_BODY + B_BALLOON) r.special = col == 0; /* it flies off from all of them */ if (t == TB_RULE && row == 0) r.text = "The wooden crate goes round the edge and stays on. Then you can walk out on to it."; if (t == TB_RULE && row == 10) r.text = "Nothing pulls at the wooden crate, so it floats where it was."; if (t == TB_GROUND && col + 1 == G_RUBBER && r.text.empty()) r.text = who + " never flies, so there is nothing to bounce.";
    if (t == TB_TOP && r.pb == P_BODY + B_BALLOON && r.text.find("no room round") != std::string::npos) r.text = "Nothing can stand on the balloon. It is only in the way."; if (t == TB_TOOL && row == TL_JUMP && (col + 1 == G_ICE || col + 1 == G_THIN)) { r.text = "You slide on round the edge and never get to jump."; r.special = true; }
    // the machines that do nothing out of the ordinary to it still need a word
    if (t == TB_MACHINE && (col == MC_LIGHT || col == MC_FIELD || col == MC_FLAP || col == MC_GATE || col == MC_SPRING || col == MC_TELE || col == MC_FAN)) { std::string d; if (col == MC_LIGHT) d = "While it is switched on, hard light carries " + std::string(A) + " like regular ground."; if (col == MC_FIELD) d = "While the field is on, " + std::string(A) + s(" can't get through.", " can't get through."); if (col == MC_FLAP) d = who + s(" get", " gets") + " through this way, but never back."; if (col == MC_GATE) d = "The gate is open while its plate is down, so " + std::string(A) + s(" get", " gets") + " through."; if (col == MC_LIGHT || col == MC_FIELD || col == MC_FLAP || col == MC_GATE) r.text = r.special ? d + " " + r.text : d; else if (r.text.empty()) r.text = "Nothing special happens."; }
    if (r.text.empty()) { if (t == TB_GROUND) r.text = who + s(" walk", " moves") + " over " + GN[col + 1] + " and nothing special happens."; else if (t == TB_BESIDE) r.text = "Nothing special: they stop next to each other."; else if (t == TB_TOP) r.text = "Nothing special: " + std::string(A) + s(" stand", " rests") + " on top as if it were regular ground."; else if (t == TB_LIGHT) r.text = "The beam stops here and does nothing to it."; else r.text = "Nothing special happens."; }
    if ((t == TB_GROUND || t == TB_MACHINE) && (row == B_HIM || row == B_WOOD || (t == TB_GROUND && col == 0 && row > B_GHOST))) r.special = true; if ((t == TB_TOP && row < 2) || t == TB_RULE || ((t == TB_BESIDE) && !row)) r.special = true; return true;
}
struct Lab { std::vector<Room> rooms; void build() { if (!rooms.empty()) return; Room r; for (int t = 0; t < TB_N; t++) for (int a = 0; a < rowsOf(t); a++) for (int b = 0; b < colsOf(t); b++) if (makeRoom(t, a, b, r)) rooms.push_back(r); }
    int find(int t, int a, int b) const { for (size_t i = 0; i < rooms.size(); i++) if (rooms[i].table == t && rooms[i].row == a && rooms[i].col == b) return (int)i; return -1; } };
