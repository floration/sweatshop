#pragma once
// The F2 panel: the game goes on at twice its size in the top left, whole and uncovered, with the numbers around it.
// They are the ones from the editor's SETTINGS tab, so they are saved with the world and can be undone there.
struct TuneRow { float Settings::* p; const char* name; const char* tip; };
static const int TN_X = 516, TN_W = 120, TN_Y = 292, TN_CW = 166;   // the column on the right; the three below the picture
// below the picture: the big three on top, each with what goes with it
static const TuneRow TUNE_MAIN[3][4] = {
    { { &Settings::moveSpeed, "PLAYER SPEED", "Times the usual: walking, grass, stairs and swimming together" }, { &Settings::walk, "WALK", "Pixels a frame" }, { &Settings::slow, "TALL GRASS", "Pixels a frame" }, { &Settings::swim, "SWIM", "Pixels a frame" } },
    { { &Settings::jumpSpeed, "JUMP SPEED", "Times the usual: the same jump, over sooner or later" }, { &Settings::jumpDist, "JUMP LENGTH", "Pixels; a tile is 16" }, { &Settings::jumpHigh, "JUMP HEIGHT", "Pixels, for looks" }, { &Settings::jumpTime, "JUMP TIME", "Frames, before JUMP SPEED" } },
    { { &Settings::attackSpeed, "ATTACK SPEED", "Times the usual: how fast you swing or shoot" }, { &Settings::swordReach, "SWORD REACH", "Pixels" }, { &Settings::swordWide, "SWORD WIDTH", "Pixels" }, { &Settings::swordDmg, "SWORD DAMAGE", "Health a hit takes" } },
};
// a row without a number is a heading
static const TuneRow TUNE_SIDE[] = {
    { 0, "WALKING", 0 }, { &Settings::diag, "DIAGONAL", "Pixels a frame on each axis" }, { &Settings::stairs, "STAIRS", "Pixels a frame" }, { &Settings::iceSpeed, "ICE", "Pixels a frame" }, { &Settings::nudge, "NUDGE", "How far round a corner you are helped, in pixels" },
    { 0, "SWING", 0 }, { &Settings::swing1, "PICTURE 1", "Frames, before ATTACK SPEED" }, { &Settings::swing2, "PICTURE 2", "Frames, before ATTACK SPEED" }, { &Settings::swing3, "PICTURE 3", "Frames, before ATTACK SPEED" },
    { 0, "DASH", 0 }, { &Settings::dash, "SPEED", "Pixels a frame" }, { &Settings::dashCharge, "CHARGE", "Frames before you take off" }, { &Settings::bonkTime, "BONK TIME", "Frames you are thrown back for" }, { &Settings::bonkBack, "BONK PX", "Pixels you are thrown back" },
    { 0, "GETTING HURT", 0 }, { &Settings::knock, "KNOCK", "Pixels a frame you and enemies fly back" }, { &Settings::knockTime, "TIME", "Frames of flying back" }, { &Settings::iframes, "SAFE", "Frames nothing can hurt you afterwards" }, { &Settings::hearts, "HEARTS", "How many you have" },
    { 0, "THE REST", 0 }, { &Settings::raftSpeed, "RAFT", "Pixels a frame" }, { &Settings::hoverTime, "CLOUD", "Frames you float" }, { &Settings::slide, "ROOMS", "Pixels a frame the view slides to the next room" }, { &Settings::warpTime, "DOORS", "Frames of a door's fade" }, { &Settings::textSpeed, "TEXT", "Frames a letter takes" },
};
// with the ball in hand its numbers are in the sword's places
static const std::pair<float Settings::*, TuneRow> TUNE_BALL[] = {
    { &Settings::swordReach, { &Settings::shotSpeed, "BALL SPEED", "Pixels a frame" } }, { &Settings::swordWide, { &Settings::shotRange, "BALL RANGE", "Pixels, when you stand still" } }, { &Settings::swordDmg, { &Settings::shotDmg, "BALL DAMAGE", "Health a hit takes" } },
    { &Settings::swing1, { &Settings::shotWait, "WAIT", "Frames from one ball to the next, before ATTACK SPEED" } }, { &Settings::swing2, { &Settings::shotDrift, "DRIFT", "How much of your own movement a ball takes along: 0 none, 1 all" } }, { &Settings::swing3, { &Settings::shotPush, "PUSH", "Pixels a frame a hit enemy is pushed back" } },
};
static TuneRow tuneRow(const TuneRow& r) { if (g_inv.weapon == WP_BALL) { for (auto& b : TUNE_BALL) if (b.first == r.p) return b.second; if (!strcmp(r.name, "SWING")) return { 0, "BALL", 0 }; } return r; }
static bool tuneNum(int x, int y, int w, const TuneRow& r) {
    static const Settings D; for (auto& d : SETS) if (d.p == r.p) {
        float& v = P.set.*r.p; std::string tip = std::string(r.tip) + (v != D.*r.p ? sf(". Right click: back to %.4g", D.*r.p) : ". Drag sideways or roll the wheel");
        bool ch = num(x, y, w, r.name, v, d.lo, d.hi, d.step, tip.c_str()); if (over(x, y, w, 11) && U.rp && v != D.*r.p) { v = D.*r.p; ch = true; }
        if (v != D.*r.p) fill(x, y, 1, 11, K_HI);   // changed ones have a bright edge
        return ch;
    }
    return false;
}
// call after drawGame
static void tuneFrame() {
    for (int y = GH - 1; y >= 0; y--) for (int x = GW - 1; x >= 0; x--) { u32 c = FB[y * W + x]; u32* q = FB + y * 2 * W + x * 2; q[0] = q[1] = q[W] = q[W + 1] = c; }
    CX0 = CY0 = 0; CX1 = W; CY1 = H; U.id = 0; U.tip.clear(); U.eat = false; U.focus = 0; pend(T_SET, 0); bool ch = false;
    fill(GW * 2, 0, W - GW * 2, H, K_PAN); fill(0, GH * 2, GW * 2, H - GH * 2, K_PAN);
    for (int c = 0; c < 3; c++) for (int i = 0; i < 4; i++) { int x = 4 + c * (TN_CW + 4), y = TN_Y + i * 13 + (i ? 3 : 0); ch |= tuneNum(x, y, TN_CW, tuneRow(TUNE_MAIN[c][i])); if (!i) box(x - 1, y - 1, TN_CW + 2, 13, K_ON); }
    int y = 3; for (auto& r0 : TUNE_SIDE) { TuneRow r = tuneRow(r0); if (!r.p) { if (y > 3) y += 3; label(TN_X, y, r.name, K_HI); y += 11; continue; } ch |= tuneNum(TN_X, y, TN_W, r); y += 12; }
    if (btn(TN_X, H - 27, 59, "RESET", false, "Every number here back to the usual")) { static const Settings D; for (auto& c : TUNE_MAIN) for (auto& r : c) P.set.*r.p = D.*r.p; for (auto& r : TUNE_SIDE) if (r.p) P.set.*r.p = D.*r.p; for (auto& b : TUNE_BALL) P.set.*b.second.p = D.*b.second.p; ch = true; }
    if (btn(TN_X + 61, H - 27, 59, g_unsaved ? "SAVE *" : "SAVE", g_unsaved, "Keep them: writes link_world.txt next to the game")) saveWorld();
    if (btn(TN_X, H - 14, TN_W, "CLOSE")) { g_tune = false; setView(); }
    if (ch) { touch(); G.p.hp = tmin(G.p.hp, (int)P.set.hearts * 4); }
    bool m = !g_msg.empty() && g_tick - g_msgT < 180; label(4, H - 11, fitText(m ? g_msg : U.tip.empty() ? "The game goes on: change a number and feel it right away." : U.tip, GW * 2 - 8), m ? K_HI : K_DIM);
}
static void showGame() { drawGame(); if (g_tune) tuneFrame(); }
