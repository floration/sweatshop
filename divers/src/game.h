// game.h - DIVERS: the jump. Step off a cliff, track away from the wall, fly down one of the paths cut through the forest
// and take its rings (close to the ground scores more), get clear of the trees, pull, fly the canopy through the gates and
// flare onto the target.
#pragma once
#include "world.h"
#include "route.h"
#include "ui.h"
#include "audio.h"
#include "body.h"
#include "drone.h"
#include "splat.h"
#include "tumble.h"

enum Phase { P_TITLE, P_LEDGE, P_FREE, P_CANOPY, P_LANDED, P_RESULTS, P_TUMBLE };      // TUMBLE: bouncing down the mountain, between FREE and LANDED
enum MenuId { MN_NONE, MN_MAIN, MN_SETTINGS, MN_PAUSE, MN_OPT, MN_TEXT, MN_CAREER };

struct Input {
    float steer, pitch, roll; bool actHeld, track; float mx, my;     // mx, my: how far the mouse went since the last step, right and up, in radians
    bool tuck, flyBack; int dodge, wear;      // wear: 1 the slick, 2 the tracking suit, an edge.
    // tuck: held. flyBack: over onto his back or his belly again, an edge. dodge: 1 right, -1 left, an edge
    bool act, click, back, up, down, left, right, confirm, retry, pause;   // edges. click: the left mouse button. track (held) is for the bot and the tests, a player clicks
};
struct Settings { int volume = 8, mouse = 5; bool flipY = false, guide = true, wobble = true, dither = true, fullscreen = false; int viewH = SPR_AROUND, viewV = SPR_ROWS; bool low = false, drone = true, suit = false, hints = false, night = false; int paths = 3; Type type; };      // low: the aggressive guide. paths: how many ways the guide shows

struct Ring { vec3 p, n; float r; bool gold, gate; int state; float flash; int stage, line; float a; };      // state 0 ahead, 1 hit, 2 missed
struct Pop { char s[48]; float t; Col c; int sc; };
struct Puff { vec3 p; float t, life, sz, spin; };
#include "career.h"
struct Tally { char label[40]; int pts; };

static const float OPEN_LIMIT = 62.0f;          // m/s: faster than this and the canopy slams open
static const float CLOSE = 32.0f;               // m over the ground: under this, points for nerve

struct Game {
    Audio* A; Renderer* R; Settings set;
    // the next zone is made on a thread of its own while the menu goes on. Nothing of it is touched from here until it is done
    struct Loader { enum { IDLE, WORK, DONE, COPY }; std::thread th; std::atomic<int> state{ 0 }; std::atomic<bool> stop{ false }; int lv = -1; World world; Routes routes; std::vector<float> ringY[LINES]; Renderer::Load gpu = {}; } ld; bool syncLoad = false, goWhen = false;      // syncLoad: the tests want it at once. goWhen: he has picked it, jump as soon as it is there
    World world; int lv, builtLv; float rebuildT; int wantLv;
    Phase ph; float phT, jumpT, now;
    // the diver
    Splat splat; const char* splatText = 0; Phys phys; Body body; bool physShow;             // freefall lives in body; pos, vel and yaw are copies of it for everything else
    vec3 pos, vel, prevPos; float yaw; bool tracking; float bank, brakes, front, open, twist, flareT, flareEff, steerS; bool flareDone, crashed, splashed, neverPulled;
    // aerials: what he is in the middle of, counted by how far the body really turned
    struct Trick { bool on, wasBack, exit; float flip, roll, low, yaw0, openT, calm, worst; int air; } tk; bool backOn; int exFlip, exAir; bool exTuck; int trickMost[6]; int stuntDone; int exSide; int tricks, trickPts, nearCount, nearPts, stale[6]; float bestTrick, nearCool, kick, swoopLow, backT; int nearLv, kickSide; bool swooping;
    float lastQ; const char* lastTrick;               // the last one, for the tests: 2 clean, 1 fine, 0 sloppy, -1 tumbled
    float closeF, closeT, closeNow; int closePts;              // time spent low over the ground, and how low he is right now, 0..1
    std::vector<Ring> rings; int nFree;      // rings: the canopy's gates. The ones to find are in world.finds, nFree of them
    int foundMask[NLEVELS]; bool got[16]; float gotT[16]; std::vector<vec3> flakes; int botFind = -1, aimSteps = 30, trySalt = -1; std::string gotNames;      // foundMask: which ones he has ever flown through, got: which ones in this jump
    // the exit: a click starts the jump, and the two lines run while he does it: one across while he crouches and pushes, one up and down while he
    // leaps out into the box. Each passes once, in half of the animation, and a click stops it. Where they cross against the target is how good it was
    int exS; bool exSet; float exT, exLine, exX, exY, tgX, tgY, tgBX, tgBY, tgT, tgWild, exPose, exMiss, exHold; int exitPts;      // exS: 0 he waits, 1 the line across, 2 the other one, 3 done. exSet: the first is stopped. All in radii of the circle, right and up. exX, exY: how far from the target each line was when it was stopped
    static constexpr float EX_HALF = 0.56f, EX_PERFECT = 0.18f, EX_CLEAN = 0.42f, EX_OFF = 0.75f, EX_REACH = 1.12f;
    // the target never sits still, so each line is judged by where it is at that click. If the first one was off it shakes harder for the second
    void moveTarget(float dt) {
        if (exS > 2) return; tgT += dt; tgWild = damp(tgWild, exS == 2 ? smooth(EX_PERFECT * 0.7f, 0.9f, fabsf(exX)) : 0, 14, dt); float t = tgT, a = 0.13f + 0.06f * tgWild, b = 0.11f * tgWild;
        tgX = tgBX + a * (0.65f * sinf(t * 5.1f) + 0.35f * sinf(t * 8.3f + 1)) + b * sinf(t * 21 + 2); tgY = tgBY + a * (0.65f * sinf(t * 4.3f + 2) + 0.35f * sinf(t * 9.1f)) + b * sinf(t * 24);
        float r = sqrtf(tgX * tgX + tgY * tgY); if (r > 0.62f) { tgX *= 0.62f / r; tgY *= 0.62f / r; } }
    float exAt(float t) const { float x = (tmin(t / EX_HALF, 1.0f) * 2 - 1) * EX_REACH; return exS == 2 ? -x : x; }
    // score
    int score, streak, bestStreak, ringsHit, gatesHit, ringPts, gatePts, pullPts, openPts, landPts, accPts, timePts; float pullAlt, openSpeed, landSink, landDist;
    int beeps; float beepT;
    std::vector<Pop> pops; std::vector<Puff> puffs; std::vector<vec3> streaks; float puffT;
    // results
    std::vector<Tally> tally; float resT; int shown, medal, total; bool newBest, medalPlayed;
    // camera
    vec3 camOff, lookOff, camPos, cR, cU, cF; float tx, ty, shake;
    vec3 rideF, rideU, camUp; float rideDown; vec3 shLight, shSpot; float shFar; Drone drone; float pipUp; bool spyOn = false, spyMan = false; float edYaw = 0, edPitch = 0, edYawS = 0, edPitchS = 0, edDist = 4, swYaw = 0, swPitch = 0, swTime = 1, swIn = 1, swPull = 1, swPullV = 0; bool swNew = false; vec3 swAt; vec3 spyC, spyAt;      // spy: a fixed camera for the test pictures
                        // the frame the freefall camera is mounted on: his own, a moment late. rideDown: how far below his nose it looks
    // menus
    MenuId menu; int sel, setSel, pauseSel, mainSel = 0, resSel = 0; float menuT;      // sel: the zone in the career, NLEVELS is the way back. resSel: 0 again, 1 the next zone, 2 the career
    int goalMask[NLEVELS] = {}, goalNew = 0, opened = -1, opened2 = -1;      // goalMask: which goals are done. goalNew: the ones from this jump, opened: the zone it opened
    int best[2][NLEVELS], bestMedal[2][NLEVELS];      // the slick's and the suit's
    bool quitReq, settingsDirty, botOn; int W, H; int botLine;
    int guideLine; float bestYaw, bestPitch, guideWait, showYaw, showPitch, guideOn, softYaw, softPitch, guideKeep = 0.45f; Routes routes; std::vector<float> ringY[LINES]; Route mainR; bool freeOn = false, guideRun = false; int dbgN = 0, dbgNo = 0, dbgGap = 0; float dbgLack = 0; float strayT = 0, sideWait = 0; int sideNext = 0;
    struct Side { Route r; bool on = false; float yaw = 0, pitch = 0, softYaw = 0, softPitch = 0, show = 0, held = 0, wait = 0; int kind = -9; bool sure = false; } sides[2]; MenuId optFrom = MN_NONE, textFrom = MN_MAIN; int optSel = 0, textSel = 0;
         // the angles that fly the nearest path, the same eased (soft), and how far the mouse still has to go to ask for them (show, radians, right and up)
    char dataDir[512];

    // ------------------------------------------------------------------ sprite viewer (dev): the clay diver over the drop zone, a camera to swing around him
    struct ViewIn { float dx, dy, wheel; bool spin, reset, map, prev, next, back, play; int preset; float steer, pitch; int dh, dv, dp; float mx, my; bool click, held; };   // mouse drag in window pixels, mx/my in game pixels, keys as edges
    bool viewOn, vSpin, vMap; float vAz, vEl, vZoom, vAzT, vElT; bool vGlide; int vIdx;
    bool vUse[SPR_N]; int vCount, vGrab; float vWorst;   // which views are in use, and which slider the mouse holds (0 none, 1 H, 2 V, 3 pose)
    float vPose, vPoseT;                                 // 0 the box, 1 the track, and where it is playing to
    void thin(int h, int v) { set.viewH = (int)clampf((float)h, 1, (float)SPR_AROUND); set.viewV = (int)clampf((float)v, 1, (float)SPR_ROWS); vCount = sprThin(set.viewH, set.viewV, vUse); vWorst = sprWorst(vUse); }
    static constexpr float SLX = 12, SLW = 110, SLY[3] = { 85, 108, 131 };
    void sliders(const ViewIn& in) {
        const int LF = SPR_FRAMES - 1; if (in.dp) vPose = vPoseT = clampf((float)(vSlot() + in.dp), 0, (float)LF) / LF; if (in.play) vPoseT = vPoseT > 0.5f ? 0.0f : 1.0f;
        if (vGrab == 3 && in.held && !in.click) vPose = vPoseT = floorf(clampf((in.mx - SLX) / SLW, 0, 1) * LF + 0.5f) / LF;
        if (in.click) { vGrab = 0; for (int i = 0; i < 3; i++) if (in.mx >= SLX - 6 && in.mx <= SLX + SLW + 6 && in.my >= SLY[i] - 13 && in.my <= SLY[i] + 9) vGrab = i + 1; }
        if (vGrab == 1 || vGrab == 2) { float t = clampf((in.mx - SLX) / SLW, 0, 1); int h = set.viewH, v = set.viewV; if (vGrab == 1) h = 1 + (int)(t * (SPR_AROUND - 1) + 0.5f); else v = 1 + (int)(t * (SPR_ROWS - 1) + 0.5f); if (h != set.viewH || v != set.viewV) thin(h, v); }
        if (in.dh || in.dv) thin(set.viewH + in.dh, set.viewV + in.dv);
    }
    int vSlot() const { return (int)(clampf(vPose, 0, 1) * (SPR_FRAMES - 1) + 0.5f); }      // the pose on show, in the order they happen: standing, the exit, the box, the track
    void openViewer() { viewOn = true; vGrab = 0; thin(set.viewH, set.viewV); vSpin = false; vMap = true; vGlide = false; vAz = 0.6f; vEl = 0.35f; vZoom = 1; vIdx = 0; vPose = vPoseT = SPR_EXIT / (float)(SPR_FRAMES - 1); A->play(S_UI2, 0.4f); }
    void viewerTick(float dt, ViewIn in) {
        now += dt; updatePuffs(dt); if (in.back) { viewOn = false; writeCfg(); A->play(S_UI, 0.3f); return; }
        sliders(in); vPose = approach(vPose, vPoseT, dt * 10 / (SPR_FRAMES - 1)); if (vGrab) in.dx = in.dy = 0; if (!in.held) vGrab = 0;
        bool moved = in.dx || in.dy || in.steer || in.pitch; if (moved) vGlide = false;
        vAz -= in.dx * 0.008f + in.steer * 1.8f * dt; vEl += in.dy * 0.008f + in.pitch * 1.4f * dt; if (vSpin && !moved && !vGlide) vAz += 0.7f * dt;
        if (in.spin) vSpin = !vSpin; if (in.map) vMap = !vMap; if (in.wheel) vZoom = clampf(vZoom * powf(1.25f, in.wheel), 0.2f, 3.0f); if (fabsf(vZoom - 1) < 0.06f) vZoom = 1;
        auto go = [&](float az, float el) { vAzT = az; vElT = el; vGlide = true; vSpin = false; };
        static const float PRE[6][2] = { { 0, 0 }, { 90, 0 }, { 180, 0 }, { 270, 0 }, { 180, 90 }, { 0, -90 } }; if (in.preset >= 1 && in.preset <= 6) go(PRE[in.preset - 1][0] * PI / 180, PRE[in.preset - 1][1] * PI / 180);
        if (in.prev || in.next) { do vIdx = (vIdx + (in.next ? 1 : SPR_N - 1)) % SPR_N; while (!vUse[vIdx]); vAz = SPR_VIEW[vIdx][1] * PI / 180; vEl = SPR_VIEW[vIdx][0] * PI / 180; vGlide = vSpin = false; }
        if (in.reset) { vZoom = 1; go(0.6f, 0.35f); }
        if (vGlide) { float k = 1 - expf(-10 * dt), da = wrapAngle(vAzT - vAz); vAz += da * k; vEl += (vElT - vEl) * k; if (fabsf(da) < 0.002f && fabsf(vElT - vEl) < 0.002f) { vAz = vAzT; vEl = vElT; vGlide = false; } }
        vAz = wrapAngle(vAz); vEl = clampf(vEl, -PI / 2, PI / 2);
    }
    vec3 viewerSpot() const { return V(0, ty0() + 900, 0); }
    void viewerCamera() {   // at zoom 1 one sprite pixel is exactly one game pixel
        ty = 0.5f; tx = ty * W / (float)H; float dist = H / (2 * ty) / (SPR_PX / SPR_SIZE * vZoom); vec3 d = V(cosf(vEl) * sinf(vAz), sinf(vEl), cosf(vEl) * cosf(vAz));
        camPos = viewerSpot() + d * dist; cF = -d; cU = V(-sinf(vEl) * sinf(vAz), cosf(vEl), -sinf(vEl) * cosf(vAz)); cR = cross(cF, cU);
    }
    void viewerHud(Ui& ui) {
        Col orange = C4(1, 0.65f, 0.15f), white = C4(0.95f, 0.95f, 0.9f), dim = C4(0.75f, 0.78f, 0.85f); auto deg = [](float a) { int d = (int)floorf(a * 180 / PI + 0.5f); return d < 0 ? d + 360 : d % 360; };
        vec3 d = -cF; float off = acosf(clampf(dot(d, sprDir(vIdx)), -1, 1)) * 180 / PI;
        ui.text(12, 11, "SPRITE VIEWER", 1, orange); ui.textf(12, 23, 1, white, 0, "SPRITE %d/%d", vIdx + 1, SPR_N); ui.textf(12, 34, 1, dim, 0, "AROUND %d  UP %d", deg(vAz), (int)floorf(vEl * 180 / PI + 0.5f)); ui.textf(12, 45, 1, dim, 0, "OFF %.1f  ZOOM %.1f", off, vZoom);
       
        { int fr = vSlot(); float y = SLY[2], kx = SLX + floorf(SLW * fr / (SPR_FRAMES - 1)); ui.textf(SLX, y - 12, 1, white, 0, "POSE %d/%d", fr + 1, SPR_FRAMES); if (set.hints) ui.text(SLX + SLW, y - 12, "B/N", 1, dim, 2);
          ui.rect(SLX, y, SLW, 3, C4(0.02f, 0.03f, 0.07f, 0.9f)); ui.rect(SLX, y, kx - SLX, 3, orange); ui.rect(kx - 2, y - 2, 5, 7, vGrab == 3 ? C4(1, 0.95f, 0.6f) : white); }
        for (int i = 0; i < 2; i++) { int val = i ? set.viewV : set.viewH, top = i ? SPR_ROWS : SPR_AROUND; float y = SLY[i], kx = SLX + floorf(SLW * (val - 1) / (top - 1)); bool hot = vGrab == i + 1;
            ui.textf(SLX, y - 12, 1, white, 0, "%s ANGLES %d", i ? "V" : "H", val); if (set.hints) ui.text(SLX + SLW, y - 12, i ? "C/V" : "Z/X", 1, dim, 2);
            ui.rect(SLX, y, SLW, 3, C4(0.02f, 0.03f, 0.07f, 0.9f)); ui.rect(SLX, y, kx - SLX, 3, orange); ui.rect(kx - 2, y - 2, 5, 7, hot ? C4(1, 0.95f, 0.6f) : white); }
        ui.textf(SLX, 141, 1, orange, 0, "%d SPRITES", vCount); ui.textf(SLX, 152, 1, dim, 0, "WORST OFF %.1f", vWorst);
        if (vMap) {   // every view in use as a dot on a ball, seen from the camera; the one in use is lit
            float R0 = 34, cx = W - R0 - 12, cy = R0 + 12; ui.disc(cx, cy, R0 + 4, C4(0.02f, 0.05f, 0.1f, 0.55f), 28); ui.ringO(cx, cy, R0 + 4, 1, C4(0.95f, 0.62f, 0.15f, 0.9f));
            for (int i = 0; i < SPR_N; i++) { vec3 p = sprDir(i); if (!vUse[i] || dot(p, d) < 0 || i == vIdx) continue; ui.rect(floorf(cx + dot(p, cR) * R0), floorf(cy - dot(p, cU) * R0), 1, 1, C4(0.6f, 0.8f, 0.95f, 0.85f)); }
            vec3 p = sprDir(vIdx); ui.rect(floorf(cx + dot(p, cR) * R0) - 1, floorf(cy - dot(p, cU) * R0) - 1, 3, 3, C4(1, 0.8f, 0.2f)); ui.rect(floorf(cx), floorf(cy), 1, 1, C4(1, 1, 1));
        }
        if (set.hints) ui.text(W * 0.5f, H - 25, "DRAG OR ARROWS TURN   WHEEL ZOOM   SPACE SPIN   1-6 SIDES", 1, dim, 1), ui.text(W * 0.5f, H - 14, "T STAND/TRACK   Q/E STEP SPRITES   M MAP   R RESET   ESC BACK", 1, dim, 1);
    }

    // ------------------------------------------------------------------ persistence
    void loadSave() {
        for (int i = 0; i < NLEVELS; i++) { foundMask[i] = goalMask[i] = 0; for (int s = 0; s < 2; s++) best[s][i] = bestMedal[s][i] = 0; }
        { char p[600]; snprintf(p, sizeof p, "%sdivers_rings.sav", dataDir); FILE* f = fopen(p, "r"); if (f) { int i, m; while (fscanf(f, "%d %d", &i, &m) == 2) if (i >= 0 && i < NLEVELS) foundMask[i] = m & 255; fclose(f); } }
        { char p[600]; snprintf(p, sizeof p, "%sdivers_career.sav", dataDir); FILE* f = fopen(p, "r"); if (f) { int i, m; while (fscanf(f, "%d %d", &i, &m) == 2) if (i >= 0 && i < NLEVELS) goalMask[i] = m & 15; fclose(f); } }
        char p[600]; snprintf(p, sizeof p, "%sdivers_cliff.sav", dataDir); FILE* f = fopen(p, "r"); if (f) { int i, b, m; while (fscanf(f, "%d %d %d", &i, &b, &m) == 3) { int s = i >= 100; i -= s * 100; if (i >= 0 && i < NLEVELS) { best[s][i] = b; bestMedal[s][i] = m; } } fclose(f); }      // 100 and up: in the suit
        snprintf(p, sizeof p, "%sdivers.cfg", dataDir); f = fopen(p, "r"); if (f) { char k[32]; int v; while (fscanf(f, "%31s %d", k, &v) == 2) {
            if (!strcmp(k, "volume")) set.volume = v; else if (!strcmp(k, "wobble")) set.wobble = v != 0; else if (!strcmp(k, "dither")) set.dither = v != 0; else if (!strcmp(k, "fullscreen")) set.fullscreen = v != 0; else if (!strcmp(k, "mouse")) set.mouse = (int)clampf((float)v, 1, 10); else if (!strcmp(k, "mouse_flip")) set.flipY = v != 0; else if (!strcmp(k, "guide")) set.guide = v != 0; else if (!strcmp(k, "guide_low")) set.low = v != 0; else if (!strcmp(k, "suit")) set.suit = v != 0; else if (!strcmp(k, "night")) set.night = v != 0; else if (!strcmp(k, "key_hints")) set.hints = v != 0; else if (!strcmp(k, "guide_paths")) set.paths = (int)clampf((float)v, 1, 3); else if (!strcmp(k, "drone")) set.drone = v != 0; else if (!strcmp(k, "font")) set.type.font = v; else if (!strcmp(k, "font_fill")) set.type.fill = v; else if (!strcmp(k, "font_stroke")) set.type.stroke = v; else if (!strcmp(k, "font_shadow")) set.type.shade = v; else if (!strcmp(k, "font_shadow_x")) set.type.sx = v; else if (!strcmp(k, "font_shadow_y")) set.type.sy = v; else if (!strcmp(k, "font_shadow_size")) set.type.grow = v;
            else if (!strcmp(k, "view_around")) set.viewH = v; else if (!strcmp(k, "view_rows")) set.viewV = v; } fclose(f); }
        set.volume = (int)clampf((float)set.volume, 0, 10); set.type.fix();
    }
    void writeSave() {
        if (botOn) return; char p[600]; snprintf(p, sizeof p, "%sdivers_cliff.sav", dataDir); FILE* f = fopen(p, "w"); if (f) { for (int s = 0; s < 2; s++) for (int i = 0; i < NLEVELS; i++) if (!s || best[s][i]) fprintf(f, "%d %d %d\n", i + s * 100, best[s][i], bestMedal[s][i]); fclose(f); }
    }
    void writeCfg() {
        if (botOn) return; char p[600]; snprintf(p, sizeof p, "%sdivers.cfg", dataDir); FILE* f = fopen(p, "w"); if (f) { fprintf(f, "volume %d\nwobble %d\ndither %d\nfullscreen %d\nmouse %d\nmouse_flip %d\nguide %d\nguide_low %d\nguide_paths %d\ndrone %d\nsuit %d\nnight %d\nkey_hints %d\nview_around %d\nview_rows %d\n", set.volume, set.wobble, set.dither, set.fullscreen, set.mouse, set.flipY, set.guide, set.low, set.paths, set.drone, set.suit, set.night, set.hints, set.viewH, set.viewV);
            const Type& t = set.type; fprintf(f, "font %d\nfont_fill %d\nfont_stroke %d\nfont_shadow %d\nfont_shadow_x %d\nfont_shadow_y %d\nfont_shadow_size %d\n", t.font, t.fill, t.stroke, t.shade, t.sx, t.sy, t.grow); fclose(f); }
    }
    void applyAudio() { A->volume = set.volume / 10.0f; }

    // ------------------------------------------------------------------ setup
    void init(Audio* a, Renderer* r) {
        A = a; R = r; builtLv = -1; lv = 0; wantLv = 0; rebuildT = 0; now = 0; menu = MN_MAIN; sel = 0; setSel = 0; pauseSel = 0; menuT = 0; quitReq = false; settingsDirty = false; botOn = false; viewOn = false; physShow = false; phys = Phys(); body.reset(V(0, 0, 0), V(0, 0, 0), 0); botLine = guideLine = 0; bestYaw = bestPitch = guideWait = showYaw = showPitch = guideOn = softYaw = softPitch = 0; neverPulled = false; closeNow = closeT = closeF = 0; memset(&tk, 0, sizeof tk); backOn = swooping = exTuck = false; exAir = exFlip = nearLv = 0; kick = 0; kickSide = 1; lastTrick = "";
        camOff = V(0, 6, 10); lookOff = V(0, -10, 0); shake = 0; ph = P_TITLE; phT = 0; pops.clear(); puffs.clear(); puffT = 0;
        loadSave(); applyAudio(); buildLevel(0); goTitle();
    }
    void buildLevel(int i) {
        stopLoad(); goWhen = false; lv = i; const Level& L = g_levels[lv]; world.salt = trySalt; world.init(&L); std::vector<Vtx> v; world.build(v); R->setWorld(v); builtLv = lv; makeCourse(); puffs.clear(); makeRoutes();
    }
    void makeRoutes() {
        routesFor(world, set.suit, routes, ringY); freeOn = false;
    }
    static void routesFor(const World& w, bool suit, Routes& r, std::vector<float>* ringY) {
        std::vector<Routes::Pin> pins[LINES]; for (int k = 0; k < LINES; k++) { ringY[k].clear(); if (w.tall) continue; for (float a = 0; a < w.aLow + 200; a += ROUTE_ST) ringY[k].push_back(lineOn(w, k, a).y); }
        r.suit = suit; r.make(w, pins); }
    // ---- another zone in the background
    void startLoad(int z) {
        ld.lv = z; ld.stop = false; ld.state = Loader::WORK; const bool suit = set.suit; Renderer* r = R;
        ld.th = std::thread([this, z, suit, r] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); World& w = ld.world; w.stop = &ld.stop; w.salt = -1; w.init(&g_levels[z]); std::vector<Vtx> v; if (!ld.stop) w.build(v); if (!ld.stop) routesFor(w, suit, ld.routes, ld.ringY); if (!ld.stop) r->stage(v, ld.gpu); ld.state = Loader::DONE; }); }
    void stopLoad() { if (ld.state == Loader::COPY) { ld.state = Loader::IDLE; return; } if (!ld.th.joinable()) return; ld.stop = true; ld.th.join(); R->drop(ld.gpu); ld.state = Loader::IDLE; }      // a copy that is under way is thrown out by setWorld
    void loadTick(float dt) {
        const int st = ld.state; if (st == Loader::WORK) { if (ld.lv != wantLv) ld.stop = true; }
        else if (st == Loader::DONE) { ld.th.join(); if (ld.stop) { R->drop(ld.gpu); ld.state = Loader::IDLE; } else { R->begin(ld.gpu); ld.state = Loader::COPY; } }
        else if (st == Loader::COPY) { if (!R->nextReady()) return; R->takeNext(); std::swap(world, ld.world); std::swap(routes, ld.routes); for (int k = 0; k < LINES; k++) ringY[k].swap(ld.ringY[k]); world.stop = 0; routes.w = &world; lv = builtLv = ld.lv; makeCourse(); puffs.clear(); freeOn = false; ld.state = Loader::IDLE; }
        else if (wantLv != builtLv) { rebuildT += dt; if (rebuildT > 0.18f || goWhen) { rebuildT = 0; if (syncLoad) buildLevel(wantLv); else startLoad(wantLv); } } else rebuildT = 0;
        if (goWhen && builtLv == wantLv && ld.state == Loader::IDLE) { goWhen = false; lv = wantLv; startJump(); } }
    void jumpInto(int z) { wantLv = sel = z; if (builtLv == z && ld.state == Loader::IDLE) { lv = z; startJump(); } else if (syncLoad) { buildLevel(z); startJump(); } else { if (ph != P_TITLE) goCareer(z); goWhen = true; } }
    const Level& L() const { if (!set.night) return g_levels[lv]; static Level dark[NLEVELS]; static bool made = false; if (!made) { for (int i = 0; i < NLEVELS; i++) dark[i] = nightOf(g_levels[i]); made = true; } return dark[lv]; }
    float ty0() const { return world.targetY; }

    // how high over the ground the rings hang: high at first, he is still coming down to the slope, then low between the trees, then up again to get clear for the pull
    static float ringHeight(const World& world, float a) { float d = world.drop(a), end = world.D_LOW - 20; return lerpf(31, 25, world.L->diff) - 3 + 38 * (1 - smooth(430, 700, d)) + 52 * smooth(end - 252, end, d); }
    bool onCourse() const { if (world.sheer) return alt() > 950 && (outBy() < 2600 || agl() > 750); return outBy() < world.outAt(world.D_LOW - 20); }      // still some of the path left to fly down
    static vec3 lineOn(const World& w, int k, float a) { vec3 p = w.at(a, w.pathB(k, a)); if (w.tall) p.y = w.flyAt(k, a); else p.y += ringHeight(w, a); return p; }
    vec3 lineAt(int k, float a) const { return lineOn(world, k, a); }
    void makeCourse() {
        const Level& lvl = L(); rings.clear(); nFree = (int)world.finds.size();
        // canopy gates: down the open slope to the target
        int ng = lvl.gates; float a0 = world.outAt(world.D_LOW + 130) + 60, b0 = (hashf(3, 4, lvl.seed) - 0.5f) * 60; vec3 from = world.at(a0, b0) + V(0, 62, 0), prev = from; const float gl = 1.72f * clampf(1 + dot(lvl.wind, world.out) / 14, 0.75f, 1.05f), aEnd = lerpf(a0, world.edgeA, 0.88f);      // what the canopy glides in this wind
        for (int i = 0; i < ng; i++) {
            float t = lerpf(0.42f, 0.88f, i / (float)(ng - 1)), a = lerpf(a0, world.edgeA, t), b = b0 * (1 - t) + 34 * sinf(i * 2.1f + hashf(7, 7, lvl.seed) * 6) * (1 - t); vec3 p = world.at(a, b); p.y = tmax(tmax(p.y + 34, lerpf(from.y, ty0() + 26, t)), ty0() + 62 + (aEnd - a) / gl);
            Ring r; memset(&r, 0, sizeof r); r.p = p; r.n = norm(flat(p - prev)); r.r = 18; r.gate = true; r.stage = i; rings.push_back(r); prev = p;
        }
    }
    #include "pull.inc"
    // ---- the career
    bool failed() const { return crashed || neverPulled; }
    int goalsDone(int z) const { int n = 0; for (int i = 0; i < goalCount(z); i++) n += goalMask[z] >> i & 1; return n; }
    bool isOpen(int z) const { return z == 0 || (z < NLEVELS && goalsDone(openedBy(z)) >= GOALS_TO_OPEN); }
    bool canNext() const { return lv + 1 < NLEVELS && isOpen(lv + 1); }
    bool gotKind(int kind) const { for (int i = 0; i < nFree; i++) if (got[i] && world.finds[i].kind == kind) return true; return false; }
    bool stuntMet(const Goal& g) const { return trickMost[g.trick] >= g.n && (g.ring < 0 || gotKind(g.ring)); }
    void stuntNews() {      // while he still falls: that he has it, or what is still missing
        for (int i = 0; i < goalCount(lv); i++) { const Goal& g = g_goals[lv][i]; if (g.kind != G_STUNT || (goalMask[lv] >> i & 1)) continue; const int now1 = stuntMet(g) ? 2 : trickMost[g.trick] >= g.n ? 1 : 0; if (now1 <= stuntDone) continue; stuntDone = now1; char s[48];
            if (now1 == 2) snprintf(s, sizeof s, "TRICK GOAL DONE! LAND IT TO KEEP IT"); else snprintf(s, sizeof s, "NOW GET %s", findName(lv, g.ring)); pop(s, C4(0.80f, 0.62f, 1), 1); A->play(S_GOLD, 0.6f, 1.2f); } }
    bool goalMet(const Goal& g) const {
        switch (g.kind) { case G_NONE: return false; case G_STUNT: return stuntMet(g); case G_LAND: return !splashed; case G_RINGS: return foundCount(lv) >= g.n; case G_GATES: return gatesHit >= L().gates; case G_CLOSE: return closeT >= g.n; case G_SPOT: return !splashed && landDist < g.n;
        case G_TRICKS: return tricks >= g.n; case G_EXIT: return exitPts >= 200; case G_FEATHER: return !splashed && landSink < 2.2f && landPts == 300; default: return medal >= g.n; } }
    void keepIt() {      // he walked away from it: the rings are his now, and the goals of the zone
        goalNew = 0; opened = opened2 = -1; if (failed()) return; int was = 0; for (int i = 0; i < NLEVELS; i++) was |= isOpen(i) << i; int m = foundMask[lv]; for (int i = 0; i < nFree; i++) if (got[i]) m |= 1 << i; if (m != foundMask[lv]) { foundMask[lv] = m; saveFound(); }
        for (int i = 0; i < goalCount(lv); i++) if (!(goalMask[lv] >> i & 1) && goalMet(g_goals[lv][i])) goalNew |= 1 << i; goalMask[lv] |= goalNew; for (int i = NLEVELS - 1; i >= 0; i--) if (isOpen(i) && !(was >> i & 1)) { opened2 = opened; opened = i; } if (goalNew) saveCareer(); }
    void saveCareer() { if (botOn) return; char p[600]; snprintf(p, sizeof p, "%sdivers_career.sav", dataDir); FILE* f = fopen(p, "w"); if (f) { for (int i = 0; i < NLEVELS; i++) fprintf(f, "%d %d\n", i, goalMask[i]); fclose(f); } }
    void openCareer(int z) { sel = z; wantLv = z; menu = MN_CAREER; }
    void goCareer(int z) { goTitle(); openCareer(z); }
    void goTitle() { goWhen = false; splat.on = false; ph = P_TITLE; phT = 0; menu = MN_MAIN; A->engineK = 0; A->windK = 0; A->flutterK = 0; }

    void physFile() { if (botOn) { phys = Phys(); if (set.suit) wearSuit(phys); return; } char p[600]; snprintf(p, sizeof p, "%sphysics.cfg", dataDir); savePhys(p); loadPhys(phys, p, set.suit); }
    void wear(bool suit) {      // on the edge, before the click
        if (suit == set.suit) return; set.suit = suit; physFile(); makeRoutes(); bestPitch = phys.track_pitch; softPitch = bestPitch * PI / 180; writeCfg(); A->play(S_UI2, 0.5f, suit ? 0.85f : 1.15f); }
    void startJump() {
        physFile();
        if (builtLv != lv) buildLevel(lv); else if (routes.suit != set.suit) makeRoutes();
        for (Ring& r : rings) { r.state = 0; r.flash = 0; } memset(got, 0, sizeof got); memset(gotT, 0, sizeof gotT); gotNames = "";
        splat.on = false; splatText = 0; ph = P_LEDGE; phT = 0; jumpT = 0; menu = MN_NONE; vec3 d = world.out;
        score = streak = bestStreak = ringsHit = gatesHit = ringPts = gatePts = pullPts = openPts = landPts = accPts = timePts = 0; pullAlt = openSpeed = landSink = landDist = 0;
        bank = 0; brakes = front = 0; open = 0; twist = 0; flareT = 0; flareEff = 1; steerS = 0; flareDone = crashed = splashed = neverPulled = false; beeps = 0; beepT = 0; closeT = closeNow = closeF = 0; closePts = 0; freeOn = false; pu = Pull(); pullFails = 0; pullTime = 0; memset(trickMost, 0, sizeof trickMost); stuntDone = exSide = 0; memset(&tk, 0, sizeof tk); backOn = swooping = exTuck = false; fpv = Fpv(); exAir = exFlip = tricks = trickPts = nearCount = nearPts = nearLv = 0; memset(stale, 0, sizeof stale); bestTrick = nearCool = kick = swoopLow = backT = 0; kickSide = 1; lastQ = -2; lastTrick = ""; strayT = sideWait = 0; for (Side& d : sides) { d.on = false; d.show = d.held = d.wait = 0; d.kind = -9; } guideWait = 0; guideOn = 0; showYaw = showPitch = 0; bestYaw = softYaw = world.faceYaw; bestPitch = set.suit ? phys.track_pitch : -17; softPitch = bestPitch * PI / 180;
        yaw = world.faceYaw; vel = V(0, 0, 0); pos = world.exitSpot(); prevPos = pos; pops.clear(); streaks.clear(); tally.clear();
        tracking = false; exS = 0; exSet = false; exT = exX = exY = exPose = exMiss = exHold = 0; exLine = -EX_REACH; exitPts = 0; { float a = rnd(0, 2 * PI), r = rnd(0.10f, 0.34f); tgBX = cosf(a) * r; tgBY = sinf(a) * r; tgT = rnd(0, 60); tgWild = 0; moveTarget(0); }
        edYaw = edYawS = yaw; edPitch = edPitchS = world.tall ? -1.0f : -0.85f; edDist = ED_FAR; shLight = sunShadow(); camOff = V(0, 0, 0); lookOff = V(0, 0, 0); rideF = d; rideU = camUp = V(0, 1, 0); rideDown = 0.55f; drone.reset(pos, world.faceYaw); pipUp = 1;
    }

    void pop(const char* s, Col c, int sc = 1) { Pop p; snprintf(p.s, sizeof p.s, "%s", s); p.t = 0; p.c = c; p.sc = sc; pops.push_back(p); if (pops.size() > 5) pops.erase(pops.begin()); }
    int nextRing(bool gates) const { for (int i = 0; i < (int)rings.size(); i++) if (rings[i].gate == gates && rings[i].state == 0) {
            if (gates) return i; int b = i; for (int k = i; k < (int)rings.size() && !rings[k].gate && rings[k].stage == rings[i].stage; k++) if (len(rings[k].p - pos) < len(rings[b].p - pos)) b = k; return b; }      // the closest of the three
        return -1; }
    float alt() const { return pos.y - ty0(); }
    float agl() const { return pos.y - world.ground(pos.x, pos.z); }
    float outBy() const { float a, b; world.toAB(pos.x, pos.z, a, b); return a; }

    // ------------------------------------------------------------------ simulation
    void update(float dt, const Input& in) {
        now += dt; menuT += dt;
        for (size_t i = 0; i < pops.size();) { pops[i].t += dt; if (pops[i].t > 2.0f) pops.erase(pops.begin() + i); else i++; }
        for (Ring& r : rings) r.flash = tmax(0.0f, r.flash - dt);
        updatePuffs(dt);
        if (menu != MN_NONE) { updateMenu(in); if (ph == P_TITLE) titleTick(dt); return; }
        if (in.pause && ph != P_TITLE && ph != P_RESULTS) { menu = MN_PAUSE; pauseSel = 0; A->play(S_UI, 0.4f); return; }
        phT += dt; if (splat.on) { splat.tick(world, dt); pos = splat.spot; if (splatText && splat.t > 1.0f && ph == P_LANDED) { pop(splatText, C4(1, 0.3f, 0.3f), 2); splatText = 0; } }      // the words wait until he has been seen
        switch (ph) {
        case P_LEDGE: ledgeTick(dt, in); break;
        case P_FREE: freeTick(dt, in); break;
        case P_CANOPY: canopyTick(dt, in); break;
        case P_LANDED: landedTick(dt, in); break;
        case P_TUMBLE: tumbleTick(dt, in); break;
        case P_RESULTS: resultsTick(dt, in); break;
        default: break;
        }
        // sound beds
        float spd = len(vel);
        if (ph == P_LEDGE) { A->engineK = 0; A->windK = 0.14f; A->windHi = 0.25f; A->flutterK = 0; }
        else if (ph == P_FREE) { A->engineK = 0; A->windK = clampf(spd / 60.0f, 0.1f, 1.6f) + 0.35f * closeNow; A->windHi = clampf((spd - 20) / 70.0f + 0.3f * closeNow, 0, 1); A->flutterK = 0; }
        else if (ph == P_TUMBLE) { A->engineK = 0; A->windK = clampf(spd / 60.0f, 0.08f, 1); A->windHi = 0.2f; A->flutterK = 0; }
        else if (ph == P_CANOPY) { A->engineK = 0; A->windK = 0.12f + 0.25f * front; A->windHi = 0.2f; A->flutterK = tmax(0.0f, 1 - open) * 2.5f + 0.25f + 0.4f * front; }
        else { A->engineK = 0; A->windK = 0.06f; A->windHi = 0.1f; A->flutterK = 0; }
    }
    void titleTick(float dt) {
        loadTick(dt);
    }
    vec3 toes() const { return world.exitSpot() + world.out * 0.88f + V(0, 0.02f, 0); }      // where the balls of his feet are: the end of the plank, or the lip of the tall cliff
    // the camera on the edge: a sphere around him, looked along yaw and pitch, from anywhere the rock and the plank leave open
    static constexpr float ED_FAR = 4.2f;
    vec3 edgeMid() const { return toes() + V(0, 0.92f, 0) - world.out * 0.1f; }
    vec3 edgeEye(float y, float p, float d) const { return edgeMid() - dirFrom(y, p) * d; }
    bool edgeRock(vec3 q) const { return q.y < world.ground(q.x, q.z) + 0.3f || world.hitTree(q, 0.3f); }
    bool edgeBlocked(vec3 q) const { if (edgeRock(q)) return true; if (world.tall) return false; vec3 r = q - world.exitSpot(); float a = dot(r, world.out); return a < 1.2f && a > -5.6f && fabsf(dot(r, world.side)) < 0.95f && r.y < 0.3f && r.y > -0.5f; }
    void edgeCamera(float dt) {
        float k = 1 - expf(-22 * dt); edYawS += (edYaw - edYawS) * k; edPitchS += (edPitch - edPitchS) * k; float d = 0.7f; while (d < ED_FAR && !edgeRock(edgeEye(edYawS, edPitchS, d + 0.1f))) d += 0.1f;
        edDist = d < edDist ? d : damp(edDist, d, 6, dt); camPos = edgeEye(edYawS, edPitchS, edDist); setBasis(dirFrom(edYawS, edPitchS)); ty = 0.8f; tx = ty * W / (float)H; camOff = camPos - pos; lookOff = camOff + cF * 20; }
    void ledgeTick(float dt, const Input& in) {   // toes over the edge: look along the paths, click, and stop the first line while he goes
        pos = world.exitSpot(); vel = V(0, 0, 0); float o = clampf(wrapAngle(yaw - world.faceYaw) + (in.tuck ? 0 : in.steer) * 0.9f * dt, -0.8f, 0.8f); yaw = wrapAngle(world.faceYaw + o);
        edYaw += in.mx; edPitch = clampf(edPitch + in.my, -1.5f, 1.5f); for (int i = 0; i < 160 && edPitch > -1.45f && edgeBlocked(edgeEye(edYaw, edPitch, ED_FAR)); i++) edPitch -= 0.02f;      // the mouse only moves the camera. Rock pushes it up
        moveTarget(dt); if (exS == 0) { if (in.wear) wear(in.wear == 2); if ((in.click || in.act) && phT > 0.3f) { exS = 1; exT = 0; exSet = false; exLine = -EX_REACH; A->play(S_UI2, 0.5f); } return; }
        exT += dt; exLine = exAt(exT);      // down into the crouch, then up and out
        if (!exSet && (in.click || in.act) && exT > 0.08f) { exX = exLine - tgX; exSet = true; A->play(S_UI2, 0.5f, 1.12f); }
        exPose = exT < 0.28f ? exT / 0.28f * 2 : exT < 0.36f ? 2 : tmin(2 + (exT - 0.36f) / 0.16f * 2, 4.0f);
        if (exT >= EX_HALF) { if (!exSet) exX = EX_REACH - tgX; const int way = in.pitch > 0.5f ? 1 : in.pitch < -0.5f ? -1 : 0; const int to = in.tuck && !way ? in.steer > 0.5f ? 1 : in.steer < -0.5f ? -1 : 0 : 0; leap(exX, in.tuck ? 0 : way, in.tuck ? way < 0 ? 1 : way || to ? 2 : 0 : 0, to); }
    }
    // off the edge. mx: how far right of the target the first line stopped. He turns and rolls that way, and the worse it is the weaker the push
    // flip: he goes over forward (1) or backward (-1) right off the edge, for as long as the key is held
    // air: 1 the gainer, laid out and over backward while he flies forward, 2 the standing twist. One turn, or more for as long as the keys are held
    // to: which way around the twist goes, -1 left, 1 right. 0: the way he pushed off
    void leap(float mx, int flip = 0, int air = 0, int to = 0) {
        vec3 h = dirFrom(yaw, 0), F, U, p = sprStand(4, toes(), h, F, U); float q = smooth(EX_PERFECT * 0.7f, 1.0f, fabsf(mx)), x = mx > 0 ? q : -q;
        { vec3 r = edgeEye(edYawS, edPitchS, edDist) - p, f = dirFrom(edYawS, edPitchS), x = dirFrom(edYawS + PI * 0.5f, 0); swAt = V(dot(r, x), dot(r, cross(x, f)), dot(r, f)); swNew = true; swIn = 0; }      // from here the camera swings around behind him, see swing()
        camOff = camOff - (p - pos); lookOff = lookOff - (p - pos); ph = P_FREE; phT = 0; jumpT = 0; exS = 2; exT = 0; exLine = EX_REACH; pos = p; vel = dirFrom(yaw + x * 0.45f, 0) * lerpf(3.6f, 2.0f, q) + V(0, lerpf(1.3f, 0.6f, q), 0); prevPos = pos;
        body.reset(pos, vel, yaw); body.F = F; body.U = U; body.R = cross(F, U); body.angles(); body.course = yaw; body.daze = 1.7f * sqrtf(q); body.botched(x, 0);
        body.w = body.R * -0.9f + V(0, -2.3f * x, 0) + F * (1.5f * x);
        exFlip = flip; if (flip) { body.walk.set(K_PUSH); body.w = body.R * (-flip * lerpf(2.2f, 1.6f, q)) + V(0, -1.3f * x, 0) + F * (0.8f * x); vel = vel + V(0, 0.9f, 0); tk.on = tk.exit = true; tk.flip = tk.roll = tk.openT = tk.calm = 0; tk.low = 1e9f; tk.yaw0 = yaw; tk.wasBack = false; }
        exAir = air; exSide = air == 2 ? to : 0; exTuck = air != 0; if (air) { body.walk.set(K_PUSH); const float d = to ? (float)-to : x > 0 ? -1.0f : 1.0f; body.begin(air, d); body.w = (air == 1 ? body.R * lerpf(2.4f, 1.7f, q) : F * (d * 3.2f)) + V(0, -1.0f * x, 0) + F * (air == 1 ? 0.8f * x : 0); vel = vel + V(0, 1.1f, 0) + h * 0.4f; memset(&tk, 0, sizeof tk); tk.on = tk.exit = true; tk.air = air; tk.low = 1e9f; tk.yaw0 = yaw; }
        float off = 1e9f; for (int k = 0; k < LINES; k++) { float o = fabsf(wrapAngle(yawOf(flat(lineAt(k, 110) - pos)) - yaw)); if (o < off) { off = o; guideLine = k; } } rideF = h; rideU = camUp = V(0, 1, 0); A->play(S_JUMP, 0.7f);
    }
    // the second line, already in the air. my: above the target he tips over backwards, below it he goes over his head. Both together make the verdict
    void settle(float mx, float my) {
        float m = exMiss = sqrtf(mx * mx + my * my), q = smooth(EX_PERFECT, 1.0f, m), y = m > 0 ? my / m * q : 0; exS = 3; body.daze = tmax(body.daze, 1.7f * sqrtf(q)); body.w += body.R * (y > 0 ? 3.5f * y : 3.3f * y); body.botched(body.missX, y);
        if (m < EX_PERFECT) { exitPts = 200; pop("PERFECT EXIT!", C4(0.4f, 1, 0.5f), 2); A->play(S_GOLD, 0.5f); } else if (m < EX_CLEAN) { exitPts = 100; pop("CLEAN EXIT +100", C4(0.6f, 1, 0.6f), 1); A->play(S_RING, 0.45f); }
        else { exitPts = m < EX_OFF ? 0 : -100; Col c = m < EX_OFF ? C4(1, 0.8f, 0.3f) : C4(1, 0.4f, 0.3f); if (exitPts) pop("UGLY EXIT -100", c, 2); if (fabsf(mx) > fabsf(my) * 0.5f) pop(mx > 0 ? "OFF HEADING TO THE RIGHT" : "OFF HEADING TO THE LEFT", c); if (fabsf(my) > fabsf(mx) * 0.5f) pop(my > 0 ? "LEANING BACK" : "HEAD LOW", c); A->play(S_MISS, 0.4f); shake = 0.6f * q; }
        score += exitPts;
    }
    void launch(float mx, float my, int flip = 0, int air = 0, int to = 0) { leap(mx, flip, air, to); settle(mx, my); }      // the tests, both at once
    const char* exitName() const { return exMiss < EX_PERFECT ? "PERFECT" : exMiss < EX_CLEAN ? "CLEAN" : exMiss < EX_OFF ? "OFF" : "UGLY"; }
    void freeTick(float dt, const Input& in) {
        jumpT += dt; prevPos = pos; const Level& lvl = L(); bool click = in.click;
        if (exS == 2) {   // the second line, until he is in the box. A click a moment too late is not one for the track
            moveTarget(dt); exT += dt; exLine = exAt(exT); bool hit = (in.click || in.act) && exT > 0.08f; click = false;
            if (hit || exT >= EX_HALF) { exY = (hit ? exLine : -EX_REACH) - tgY; exHold = hit ? 0 : jumpT + 0.3f; settle(exX, exY); } }
        if (exFlip && (in.pitch * exFlip < 0.3f)) exFlip = 0; if (exAir && (!in.tuck || (exAir == 1 ? -in.pitch : exSide ? in.steer * exSide : in.pitch) < 0.3f)) exAir = 0; if (pu.on) click = false; if (!in.tuck) exTuck = false; const bool ready = jumpT > 0.56f && exS == 3;
        if (in.flyBack && ready && !body.stunt) { backOn = !backOn; A->play(S_UI, 0.3f, backOn ? 0.8f : 1.1f); }
        if (click && jumpT > exHold && backOn) { backOn = false; tracking = true; click = false; A->play(S_UI, 0.3f, 1.3f); }
        if (click && jumpT > exHold) { tracking = !tracking; A->play(S_UI, 0.3f, tracking ? 1.3f : 0.9f); } const bool track = (tracking || in.track) && jumpT > 0.5f;      // not before his feet are off the edge
        Fly fly; fly.spin = in.steer; fly.roll = in.roll; fly.dive = tmax(in.pitch, 0.0f); fly.brake = tmax(-in.pitch, 0.0f); fly.track = track; fly.mx = in.mx; fly.my = in.my; fly.back = backOn; fly.dodge = ready ? in.dodge : 0; fly.pull = false; fly.flip = 0;
        fly.air = exAir; fly.tuck = exFlip || (in.tuck && ready && !exTuck && !body.stunt);      // the shift of a gainer doesn't roll him up afterwards, not before he lets go of it once
        if (fly.tuck) { fly.flip = exFlip ? (float)exFlip : in.pitch; fly.roll = clampf(in.roll + (exFlip ? 0 : in.steer), -1, 1); fly.dive = fly.brake = fly.spin = 0; if (fabsf(fly.flip) < 0.3f) fly.flip = 0; if (fabsf(fly.roll) < 0.3f) fly.roll = 0; }
        if (pu.on) { fly.pull = pu.wait <= 0; fly.tuck = false; fly.dodge = 0; fly.flip = 0; }      // one hand on its way back to the handle
        if (fly.dodge && body.dodgeCool <= 0 && !fly.tuck) { A->play(S_JUMP, 0.5f, 2.0f); kickSide = fly.dodge; kick = tmax(kick, 0.5f); }
        body.pos = pos; body.vel = vel; body.step(phys, fly, lvl.wind * phys.wind_scale + V(phys.wind_x, phys.wind_y, phys.wind_z), dt); pos = body.pos; vel = body.vel; yaw = body.yaw;
        trickTick(dt, fly); nearTick(dt); swoopTick(dt); backT += backOn ? dt : 0;
        checkFinds(); float a1, b1; world.toAB(pos.x, pos.z, a1, b1);
        // the ground, the trees, and points for staying close to them
        float g = agl(); if (g <= 0.4f) { impact(0); return; } if (const Tree* tr = world.treeAt(pos, 0.3f)) { impact(tr); return; }
        pickLine(a1, b1); if ((!botOn || guideRun) && !backOn && !tk.on) { stray(a1, b1, dt); plan(dt); planSides(a1, b1, track, dt); } easeGuide(dt, track);
        closeNow = damp(closeNow, jumpT > 5 && a1 > 60 ? 1 - smooth(CLOSE * 0.6f, CLOSE, g) : 0, 6, dt); if (jumpT > 5 && a1 > 60 && g < CLOSE) { closeT += dt; closeF += dt * (backOn && body.onBack() > 0.5f ? 130 : 60); int was = closePts; closePts = (int)closeF; score += closePts - was; }
        // audible altimeter
        float al = alt(); const float BL[3] = { 1300, 900, 550 };
        if (beeps < 3 && al < BL[beeps]) { for (int k2 = 0; k2 <= beeps; k2++) A->play(S_BEEP, 0.35f, 1, k2 * 0.16f); beeps++; }
        if (al < 450) { beepT += dt; if (beepT > 0.5f) { beepT = 0; A->play(S_BEEP, 0.25f, 1.3f); } }
        if (pu.on) pullTick(dt, in.act || in.click); else if (in.act && jumpT > 1.0f) pullOpen();
        updateStreaks(); for (float& g : gotT) g = tmax(0.0f, g - dt);
    }
    // ------------------------------------------------------------------ the guide: which way to point to fly the path. The bot flies by it, the HUD shows it
    void pickLine(float a, float b) {   // the path he is over. It takes some to change its mind, and the first meters go by where he faced when he jumped
        if (a < 130 || world.sheer) return; int k = guideLine; float d = fabsf(b - world.pathB(k, a)); for (int i = 0; i < LINES; i++) if (fabsf(b - world.pathB(i, a)) < d - 14) { k = i; d = fabsf(b - world.pathB(i, a)); } if (k != guideLine) { guideLine = k; guideWait = 0; }
    }
    // a line is one of the paths, or one of his own found from where he was. Aggressive, the paths are the low ones
    float routeB(const Route& r, float a) const { return r.line < 0 ? Routes::pick(r.b, a, r.a0) : set.low ? Routes::pick(routes.lowB[r.line], a, 0) : world.pathB(r.line, a); }
    vec3 routeAt(const Route& r, float a) const { if (r.line >= 0 && !set.low) return lineAt(r.line, a); vec3 p = world.at(a, routeB(r, a)); p.y = r.line < 0 ? Routes::pick(r.y, a, r.a0) : Routes::pick(routes.lowY[r.line], a, 0); return p; }
    void stray(float a, float b, float dt) {   // when the line he follows is no longer the one next to him
        if (freeOn && a > 130) for (int k = 0; k < LINES; k++) { Route p; p.line = k; float d = fabsf(b - routeB(p, a)); bool same = fabsf(routeB(p, a) - routeB(mainR, a)) < 5 && fabsf(routeB(p, a + 80) - routeB(mainR, a + 80)) < 5; if (same || (d < 12 && d < fabsf(b - routeB(mainR, a)) - 14 && pos.y > routeAt(p, a).y - 5)) { freeOn = false; guideLine = k; guideWait = 0; return; } }
        strayT = tmax(0.0f, strayT - dt); if (!world.tall || world.sheer || a < 200 || a > world.aLow - 250 || strayT > 0) return; Route cur; cur.line = guideLine; const Route& M = freeOn ? mainR : cur; float by = fabsf(b - routeB(M, a)), under = routeAt(M, a).y - pos.y; if (by < 22 && (!freeOn || under < 6)) return; strayT = 0.4f;
        const float O[7] = { 0, -30, 30, -60, 60, -100, 100 }; Route r, got; float most = -1e9f; for (float o : O) { float lack; if (!routes.from(r, pos, vel, a, b, -1, o, set.low, 0, &lack)) continue; float v = -tmax(lack, -20.0f) - fabsf(o) * 0.15f; if (v > most) { most = v; got = r; } }
        if (most > -1e8f) { mainR = got; freeOn = true; guideWait = 0; }
    }
    void plan(float dt) { if (freeOn) plan(mainR, dt); else plan(guideLine, dt); }
    void plan(int line, float dt) { Route r; r.line = line; plan(r, dt); }
    void plan(const Route& r, float dt) {
        if (world.sheer) { float a, b; world.toAB(pos.x, pos.z, a, b); if (!world.inGorge(a, b, pos.y)) return; const float b2 = b + 330; vec3 p = world.out * (world.gorgeA(b2, pos.y - 250) - world.edgeA) + world.side * b2 - pos; bestYaw = yawOf(flat(p)); bestPitch = phys.track_pitch; return; }      // in the gorge: the middle of it a few seconds on
        guideWait -= dt; if (!onCourse()) { bestPitch = phys.track_pitch; bestYaw = world.faceYaw; return; } if (guideWait > 0) return; guideWait = 0.1f; aimFor(r, bestYaw, bestPitch, false);
    }
    // the ways to the left and to the right of the one he is on: another path, or a line of its own through what is there. Only what he can still reach from this height
    void planSides(float a, float b, bool track, float dt) {
        bool can = !world.sheer && set.guide && set.paths > 1 && track && onCourse() && a > (world.tall ? 440 : 90) && (!world.tall || bestPitch > -46) && jumpT > 3 && body.wild < 0.35f && a < world.aLow - 260; sideWait -= dt; Route cur; cur.line = guideLine; const Route& M = freeOn ? mainR : cur;
        if (can && sideWait <= 0) { sideWait = 0.25f; int s = sideNext; sideNext ^= 1; Side& d = sides[s]; bool sure = false; float sg = s ? 1.0f : -1.0f, top1 = -1e9f, y0 = routeB(M, a + 150); Route got; int kind = -9;
            auto tryOne = [&](int to, float off, int id) { Route r; bool ok = true; dbgN++; float lack = 0; struct Note { float& l, &s; ~Note() { s += l > 1e8f ? 0 : l; } } note{ lack, dbgLack }; if (!routes.from(r, pos, vel, a, b, to, off, set.low, world.tall || to < 0 ? 0 : set.low ? &routes.lowY[to] : &ringY[to], &lack, d.on && d.sure ? 9.0f : set.low ? 18.0f : 13.0f)) { dbgNo++; if (!world.tall || lack > 1e8f || r.soon > pos.y - 3) return; ok = false; } if ((routeB(r, a + 150) - y0) * sg < 22) { dbgGap++; return; }
                float v = routes.score(r, pos, set.low) + (id == d.kind && d.on ? 10.0f : 0.0f) + (to >= 0 ? 6.0f : 0.0f) + (ok ? 1000.0f : -lack); if (v > top1) { top1 = v; got = r; kind = id; sure = ok; } };      // one that is sure to make it always goes first
            int side = -1; float near1 = 1e9f; for (int k = 0; k < LINES; k++) { Route p; p.line = k; if (!freeOn && k == guideLine) continue; float g = (routeB(p, a + 200) - routeB(M, a + 200)) * sg; if (g > 20 && g < near1) { near1 = g; side = k; } }
            if (side >= 0) tryOne(side, 0, side); if (world.tall) { tryOne(-1, sg * 32, 10); tryOne(-1, sg * 60, 11); tryOne(-1, sg * 95, 12); tryOne(-1, sg * 140, 13); }
            bool was = d.on; d.on = kind != -9; d.kind = kind; d.sure = sure; if (d.on) { d.r = got; if (!was) d.pitch = bestPitch; aimFor(d.r, d.yaw, d.pitch, true); if (!was || d.show < 0.05f) { d.softYaw = d.yaw; d.softPitch = d.pitch * PI / 180; } } }
        int most = -1; if (set.paths == 2 && sides[0].on && sides[1].on) most = routes.score(sides[0].r, pos, set.low) + (sides[1].wait > 0 ? 6 : -6) + 200 * (sides[0].sure - sides[1].sure) > routes.score(sides[1].r, pos, set.low) ? 0 : 1;      // room for one only: the better one, without flickering
        float asked = body.yaw + body.aimYaw, off = fabsf(wrapAngle(bestYaw - asked));
        for (int s = 0; s < 2; s++) { Side& d = sides[s]; bool on = can && d.on && (most < 0 || most == s); d.wait = most >= 0 && most != s ? 1.0f : 0.0f; d.show = damp(d.show, on ? 1.0f : 0.0f, 7, dt); d.softYaw = wrapAngle(d.softYaw + damp(0, wrapAngle(d.yaw - d.softYaw), 5, dt)); d.softPitch = damp(d.softPitch, d.pitch * PI / 180, 5, dt);
            bool toIt = on && d.show > 0.5f && fabsf(wrapAngle(d.softYaw - asked)) < off - 0.05f; d.held = toIt ? d.held + dt : 0; if (d.held < 0.2f) continue;      // he has turned toward it: now it is the main one
            if (d.kind < LINES && fabsf(b - world.pathB(d.kind, a)) < 14) { freeOn = false; guideLine = d.kind; } else { mainR = d.r; freeOn = true; } bestYaw = d.yaw; bestPitch = d.pitch; guideWait = 0; sideWait = 0.2f; for (Side& e : sides) { e.on = false; e.show = e.held = 0; } break; }
    }
    void aimFor(const Route& line, float& bestYaw, float& bestPitch, bool rough) const {   // fly a handful of headings and pitches three seconds ahead, and take the angle between the two that end on either side of the line
        const bool tight = set.low || L().flat || line.line < 0;      // close to the ground it is not enough to be on the line in three seconds, he must not be under it on the way
        const float D = PI / 180; float a, b; world.toAB(pos.x, pos.z, a, b); vec3 w = L().wind * phys.wind_scale;
        // come back to the line gently: some of the error may still be there at the end. The first part of a second goes on as it is, because nobody moves the mouse at once
        float keep = a < 60 ? 0.0f : line.line < 0 ? 0.2f : guideKeep, side0 = clampf((b - routeB(line, a)) * keep, -20, 20), high0 = clampf((pos.y - routeAt(line, tmax(a, 20.0f)).y) * keep, tight ? -2.0f : -6.0f, 25);
        auto ends = [&](float yw, float pt, float& side, float& high) { Body c = body; c.pos = pos; c.vel = vel; Fly f; memset(&f, 0, sizeof f); f.track = true; float ca = a, cb = b, under = 1e9f;
            for (int i = 0; i < aimSteps; i++) { if (tight && i > 8 && i % 3 == 0) { world.toAB(c.pos.x, c.pos.z, ca, cb); under = tmin(under, c.pos.y - routeAt(line, tmax(ca, 20.0f)).y + 1 - tmin(high0, 0.0f)); }
                f.mx = f.my = 0; if (i == 3) { f.mx = wrapAngle(yw - c.yaw) - c.aimYaw; f.my = pt * D - (phys.track_pitch * D + c.aimPitch); } c.step(phys, f, w, 0.1f); }
            world.toAB(c.pos.x, c.pos.z, ca, cb); side = cb - routeB(line, ca) - side0; high = tmin(c.pos.y - routeAt(line, tmax(ca, 20.0f)).y - high0, under); };
        // the best angle between the ones tried: metres off the line cost, and so does being far from the calm angle, so a small error never asks for a big swing
        auto solve = [&](const float* at, int n, bool heading, float calm, float metres, float range) { float e[12], best = 1e18f, take = calm; for (int i = 0; i < n; i++) { float s, h; if (heading) ends(at[i], bestPitch, s, h); else ends(bestYaw, at[i], s, h); e[i] = heading ? s : h; }
            for (int i = 0; i + 1 < n; i++) for (int k = 0; k <= 8; k++) { float x = lerpf(at[i], at[i + 1], k / 8.0f), m = lerpf(e[i], e[i + 1], k / 8.0f) / metres, r = (x - calm) / range, cost = m * m + r * r; if (cost < best) { best = cost; take = x; } } return take; };
        static const float DY[11] = { -0.6f, -0.42f, -0.28f, -0.16f, -0.07f, 0, 0.07f, 0.16f, 0.28f, 0.42f, 0.6f }, PT1[10] = { -72, -64, -56, -48, -41, -34, -28, -22, -17, -11 }, PT2[10] = { -72, -62, -53, -45, -37, -30, -24, -18, -13, -7 }; const float* PT = set.suit ? PT2 : PT1; float along = yawOf(flat(routeAt(line, a + 70) - routeAt(line, a + 40))), ys[11]; for (int i = 0; i < 11; i++) ys[i] = along + DY[i];
        if (rough) { static const float RY[5] = { -0.6f, -0.3f, 0, 0.3f, 0.6f }, RP1[5] = { -60, -44, -30, -20, -11 }, RP2[5] = { -60, -42, -27, -16, -7 }; const float* RP = set.suit ? RP2 : RP1; for (int i = 0; i < 5; i++) ys[i] = along + RY[i]; bestYaw = solve(ys, 5, true, along, 5, 0.25f); bestPitch = solve(RP, 5, false, bestPitch, 5, 16); }
        else { bestYaw = solve(ys, 11, true, along, 5, 0.25f); bestPitch = solve(PT, 10, false, bestPitch, 5, 16); }
        if (tight || world.tall) bestPitch = clampf(bestPitch, jumpT > 18 ? -56.0f : -72.0f, lerpf(phys.track_pitch, set.suit ? -7 : -11, smooth(60, 68, len(vel))));      // nose up buys height for three seconds and loses it after that: only with speed to spare
    }
    void easeGuide(float dt, bool track) {
        softYaw = wrapAngle(softYaw + damp(0, wrapAngle(bestYaw - softYaw), 9, dt)); softPitch = damp(softPitch, bestPitch * PI / 180, 9, dt);
        showYaw = wrapAngle(softYaw - body.yaw - body.aimYaw); showPitch = softPitch - phys.track_pitch * PI / 180 - body.aimPitch;     // against what the mouse has asked for, not where the body has got to, or everybody oversteers
        bool lost = false; if (world.sheer) { float a, b; world.toAB(pos.x, pos.z, a, b); lost = !world.inGorge(a, b, pos.y) || fabsf(wrapAngle(bestYaw - body.yaw)) > 1.2f; }      // no paths there
        guideOn = damp(guideOn, !lost && track && !backOn && body.small1() < 0.2f && body.wild < 0.35f && jumpT > 1.5f ? 1.0f : 0.0f, 8, dt);
    }
    // ------------------------------------------------------------------ aerials
    float streakMult() const { return 1 + 0.5f * tmin(tmax(streak, 1) - 1, 4); }
    void trickTick(float dt, const Fly& fly) {   // counts what the body did, from the moment he starts to turn until he lies still again
        const Body& b = body; const bool busy = fly.tuck || b.catching || b.turning || b.stunt || fly.roll != 0;
        if (!tk.on) { if (!busy) return; tk.on = true; tk.exit = false; tk.air = 0; tk.wasBack = b.U.y < 0; tk.flip = tk.roll = tk.openT = tk.calm = 0; tk.low = 1e9f; tk.yaw0 = b.course; }
        tk.flip -= dot(b.w, b.R) * dt; tk.roll += dot(b.w, b.F) * dt; tk.low = tmin(tk.low, agl()); tk.openT = busy ? 0 : tk.openT + dt; const float down = backOn ? -b.U.y : b.U.y; tk.worst = busy ? 1.0f : tmin(tk.worst, down);
        tk.calm = !busy && down > (b.pitch < -0.9f ? 0.25f : 0.72f) && len(b.w) < 1.1f ? tk.calm + dt : 0; if (tk.calm > 0.12f) trickDone(true); else if (tk.openT > (tk.exit ? 3.4f : 2.4f) || (tk.openT > (tk.exit ? 2.4f : 1.4f) && b.wild > 0.6f)) trickDone(false);
    }
    void trickDone(bool stood) {
        const float full = 2 * PI; tk.on = false; int nf = (int)((fabsf(tk.flip) + 0.75f) / full), nr = (int)((fabsf(tk.roll) + 0.75f) / full); bool over = backOn != tk.wasBack, half = !nf && !nr && over && fabsf(tk.roll) > 2.2f; if (tk.air == 1) { nf = tmax((int)((fabsf(tk.flip) + 1.9f) / full), 1); nr = 0; } if (tk.air == 2) { nr = tmax(nr, 1); nf = 0; } if (tk.exit && !tk.air && nf) nr = 0; if (!nf && !nr && !half) return;
        int kind = tk.air ? 3 + tk.air : nf ? (tk.flip > 0 ? 0 : 1) : nr ? 2 : 3, n = tmax(nf + nr, 1); const char* name = tk.exit && kind == 1 ? "BACKFLIP EXIT" : tk.exit && kind == 0 ? "FRONT FLIP EXIT" : TRICK_NAME[kind]; lastTrick = name; Col bad = C4(1, 0.4f, 0.3f);
        if (!stood) { lastQ = -1; pop("TUMBLED! NOTHING FOR THAT", bad, 1); if (streak > 1) pop("STREAK LOST", bad); streak = 0; A->play(S_MISS, 0.35f); return; }
        // how he stopped: soon after opening, and still going where he was going
        float off = fabsf(wrapAngle(yaw - tk.yaw0)), late = tk.openT - 0.12f; const float slow = tk.air ? 2.3f : tk.exit || kind == 3 ? 1.7f : 1.0f; int q = off < 0.35f && late < 0.62f * slow && (slow > 1 || tk.worst > 0.55f) ? 2 : off < 0.9f && late < 0.9f * slow && (slow > 1 || tk.worst > -0.2f) ? 1 : 0; if (tk.exit) q = tmin(q, exMiss < EX_CLEAN ? 2 : exMiss < EX_OFF ? 1 : 0); lastQ = (float)q; static const float BASE_[6] = { 100, 110, 80, 45, 150, 120 }, HOW[3] = { 0.25f, 1, 1.5f };
        if (kind == 3 && !backOn) n = 1; float risk = tmin(1 + 4 * (1 - smooth(12, 220, tk.low)), tk.exit ? 2.0f : 9.0f), again = powf(0.65f, (float)tmin(stale[kind], 6)); if (q > 0) { streak++; bestStreak = tmax(bestStreak, streak); } if (tk.exit) again *= exMiss < EX_PERFECT ? 2.0f : exMiss < EX_CLEAN ? 1.5f : exMiss < EX_OFF ? 1.0f : 0.5f;
        for (int& s : stale) s = tmax(s - 1, 0); stale[kind] += 2; float mult = q ? streakMult() : 1.0f; int pts = (int)(BASE_[kind] * (n + 0.3f * (n - 1) * n) * (kind == 3 && !backOn ? 0.5f : 1.0f) * risk * HOW[q] * mult * again); tricks++; trickPts += pts; score += pts; bestTrick = tmax(bestTrick, (float)pts);
        char s[48], x[20]; timesName(x, sizeof x, n); if (q) trickMost[kind] = tmax(trickMost[kind], n); snprintf(s, sizeof s, "%s%s +%d", x, name, pts); pop(s, q == 2 ? C4(0.4f, 1, 0.5f) : q ? C4(1, 0.85f, 0.3f) : C4(0.8f, 0.75f, 0.7f), q == 2 && risk > 2.5f ? 2 : 1);
        snprintf(s, sizeof s, "%s%s", q == 2 ? "CLEAN STOP" : q ? "OK STOP" : "SLOPPY STOP", ""); if (risk > 1.4f) snprintf(s, sizeof s, "%s   %d M UP: x%.1f", q == 2 ? "CLEAN STOP" : q ? "OK STOP" : "SLOPPY STOP", (int)tk.low, risk); pop(s, C4(0.85f, 0.9f, 0.95f)); A->play(q == 2 ? S_GOLD : q ? S_RING : S_UI, 0.5f, 1 + 0.06f * tmin(streak, 6)); stuntNews();
        if (!q) for (int i = 0; i < goalCount(lv); i++) { const Goal& g = g_goals[lv][i]; if (g.kind == G_STUNT && g.trick == kind && n >= g.n && trickMost[kind] < g.n && !(goalMask[lv] >> i & 1)) pop("TOO SLOPPY FOR THE GOAL", C4(0.80f, 0.62f, 1)); }      // the stars want it done right
    }
    void nearTick(float dt) {   // trees and rock flying by at arm's length
        kick = tmax(0.0f, kick - dt * 2.2f); nearCool -= dt; if (jumpT < 5 || len(vel) < 30) return; static const float D[3] = { 4.0f, 2.5f, 1.3f }; int lv1 = 0, sd = kickSide; vec3 r = V(cosf(yaw), 0, sinf(yaw));
        for (int i = 2; i >= 0 && !lv1; i--) { bool hit = world.hitTree(pos, D[i]); if (hit) sd = world.hitTree(pos + r * 1.5f, D[i]) ? 1 : -1; for (int s = -1; s <= 1 && !hit; s += 2) { vec3 q = pos + r * (s * (D[i] + 0.4f)); if (world.ground(q.x, q.z) > pos.y + 0.6f) { hit = true; sd = s; } } if (hit) lv1 = i + 1; }
        if (lv1 > nearLv && (nearLv > 0 || nearCool <= 0)) { nearLv = lv1; kickSide = sd; kick = tmax(kick, 0.45f + 0.25f * lv1); shake = tmax(shake, 0.10f * lv1); A->play(S_CRACK, 0.35f + 0.15f * lv1, rnd(0.92f, 1.1f)); }
        else if (!lv1 && nearLv) { static const int P1[3] = { 40, 80, 150 }; int pts = (int)(P1[nearLv - 1] * streakMult() * (backOn ? 1.5f : 1.0f)); nearCount++; nearPts += pts; score += pts; char s[40]; snprintf(s, sizeof s, "%s +%d", nearLv == 3 ? "SHAVED IT!" : nearLv == 2 ? "NEAR MISS" : "CLOSE ONE", pts); pop(s, nearLv == 3 ? C4(1, 0.5f, 0.2f) : C4(0.4f, 0.95f, 1)); nearLv = 0; nearCool = 0.7f; }
    }
    void swoopTick(float dt) {
        if (body.swoop > 0.35f && !swooping) { swooping = true; swoopLow = 1e9f; A->play(S_JUMP, 0.7f, 1.4f); pop("SWOOP!", C4(0.4f, 0.95f, 1)); } if (!swooping) return; swoopLow = tmin(swoopLow, agl());
        if (body.swoop < 0.05f) { swooping = false; if (swoopLow < 60) { int p = (int)(lerpf(150, 40, smooth(12, 60, swoopLow)) * streakMult()); trickPts += p; score += p; char s[40]; snprintf(s, sizeof s, "SWOOP %d M UP +%d", (int)swoopLow, p); pop(s, C4(0.4f, 0.95f, 1)); } }
    }
    Tumble tumble;
    // no canopy out. Straight on and he is a splat. At an angle he is thrown off again and bounces on down the mountain until something stops him
    void impact(const Tree* tree) {
        bool wet = false; world.ground(pos.x, pos.z, &wet); vec3 n = Splat::normalAt(world, pos.x, pos.z); if (tree) { n = V(pos.x - tree->x, 0, pos.z - tree->z); n = len(n) > 0.05f ? norm(n) : -norm(flat(vel) + V(0.01f, 0, 0)); }
        landSink = len(vel); neverPulled = crashed = true; tumble.start(vel); if (wet || Tumble::direct(vel, n, tree != 0) || landSink < 8) { landHard(tree != 0, false); return; }
        LOG("  bounces off %s at %.0f m/s, %.0f degrees to it, %.0f m out", tree ? "a tree" : "the ground", landSink, asinf(clampf(-dot(vel, n) / landSink, -1, 1)) * 57.3f, outBy());
        for (Ring& r : rings) if (r.state == 0) r.state = r.gate ? 2 : 3; ph = P_TUMBLE; phT = 0; closeNow = 0; pops.clear(); streak = 0; tk.on = false; backOn = false; guideOn = 0; if (!tree) pos.y = tmax(pos.y, world.ground(pos.x, pos.z) + Tumble::BODY); tumble.bounce(world, pos, vel, n, tree != 0, body.F, body.U); thump(landSink);
    }
    void thump(float v) { A->play(S_THUD, clampf(v / 45, 0.25f, 1), rnd(0.85f, 1.2f)); if (v > 22) A->play(S_SPLAT, 0.28f, rnd(1.25f, 1.5f)); shake = tmax(shake, clampf(v / 110, 0.05f, 0.5f)); }
    void tumbleTick(float dt, const Input& in) {
        if (in.retry) { startJump(); return; } jumpT += dt; prevPos = pos; float v = len(vel); Tumble::End e = tumble.tick(world, pos, vel, body, dt); if (len2d(vel) > 2) yaw = yawOf(vel); body.pos = pos; body.vel = vel; bool wet = false; float g = world.ground(pos.x, pos.z, &wet);
        if (wet && pos.y < g + 0.8f) { landHard(false, false); return; } if (e == Tumble::SPLAT) { landHard(tumble.tree, false); return; } if (e == Tumble::STOP || (phT > 1 && in.act && pos.y < g + 3) || phT > 60) { landHard(false, true); return; } if (e == Tumble::HIT) thump(v); }
    void landHard(bool tree, bool heap) {
        for (Ring& r : rings) if (r.state == 0) r.state = r.gate ? 2 : 3;
        landDist = len2d(pos); ph = P_LANDED; phT = 0; crashed = neverPulled = true; landPts = 0; score = 0; pos.y = world.ground(pos.x, pos.z); closeNow = 0; twist = open = 0; pullAlt = 0; openSpeed = 0;
        LOG("  %s %s at %.0f m/s after %d bounces, %.0f m out, %.0f m down, t %.1f", heap ? "came to rest on" : "hit", tree ? "a tree" : "the ground", len(vel), tumble.bounces, outBy(), world.topY - pos.y, jumpT);
        crater(heap); splatText = heap && !splat.wet ? "TUMBLED TO A STOP" : tree ? world.lastRock ? "HIT THE ROCK" : "HIT A TREE" : splat.wet ? "HIT THE WATER" : "HIT THE GROUND"; pops.clear(); vel = V(0, 0, 0);
    }
    void crater(bool heap = false) {   // as clay does when it is thrown at the floor, see splat.h
        splat.start(world, pos, vel, body.F, body.U, camPos, set.suit, heap); pos = splat.spot; if (heap && !splat.wet) { A->play(S_THUD, 0.4f); return; } A->play(splat.wet ? S_SPLASH : S_SPLAT, 1.0f, rnd(0.92f, 1.06f)); A->play(S_THUD, splat.wet ? 0.6f : 0.9f); shake = 0.7f; }
    // the hidden rings: from either side, with or without a canopy. Flying past one costs nothing
    int foundNow() const { int n = foundCount(lv); for (int i = 0; i < nFree; i++) n += got[i] && !(foundMask[lv] >> i & 1); return n; }      // with the ones he still has to get home
    int foundCount(int l) const { int n = 0; for (int i = 0; i < 16; i++) n += foundMask[l] >> i & 1; return n; }
    void checkFinds() {
        for (int i = 0; i < nFree; i++) { if (got[i]) continue; const Find& f = world.finds[i]; float s0 = dot(prevPos - f.p, f.n), s1 = dot(pos - f.p, f.n); if ((s0 < 0) == (s1 < 0) || fabsf(s0) > 30) continue; vec3 cp = prevPos + (pos - prevPos) * (s0 / (s0 - s1)); if (len(cp - f.p) > f.r) continue;
            got[i] = true; gotT[i] = 1; ringsHit++; streak++; bestStreak = tmax(bestStreak, streak); bool fresh = !(foundMask[lv] >> i & 1); int pts = (int)((f.worth + (int)(tmax(0.0f, len(vel) * 3.6f - 190) * 1.2f)) * streakMult()); ringPts += pts; score += pts; if (!gotNames.empty()) gotNames += ", "; gotNames += findName(lv, f.kind);
            char s[48]; snprintf(s, sizeof s, "%s +%d", findName(lv, f.kind), pts); pop(s, C4(1, 0.85f, 0.2f), 2); stuntNews(); if (fresh) { snprintf(s, sizeof s, foundNow() == nFree ? "THE LAST ONE! LAND IT TO KEEP IT" : "NEW RING, %d OF %d. LAND TO KEEP IT", foundNow(), nFree); pop(s, C4(0.5f, 1, 0.6f)); }
            A->play(fresh ? S_GOLD : S_RING, 0.6f, 1); if (botOn) LOG("    ring %s, going %.0f down %.0f across, %.0f m over the ground", findName(lv, f.kind), -vel.y, len2d(vel), agl()); } }
    void saveFound() { if (botOn) return; char p[600]; snprintf(p, sizeof p, "%sdivers_rings.sav", dataDir); FILE* f = fopen(p, "w"); if (f) { for (int i = 0; i < NLEVELS; i++) fprintf(f, "%d %d\n", i, foundMask[i]); fclose(f); } }
    void deploy() {
        for (Ring& r : rings) if (!r.gate && r.state == 0) r.state = 3;   // the rest of the line is gone
        pullAlt = agl(); closeNow = 0; openSpeed = -vel.y; pu.on = false; ph = P_CANOPY; phT = 0; open = 0; flareT = 0; flareDone = false; brakes = front = 0;
        A->play(S_DEPLOY, 0.7f);
        if (pullAlt > 260) { pullPts = 0; pop("HIGH PULL", C4(0.8f, 0.8f, 0.8f)); }
        else if (pullAlt > 140) { pullPts = 100; pop("PULL +100", C4(0.6f, 1, 0.6f)); }
        else if (pullAlt > 55) { pullPts = 250; pop("GOOD PULL +250", C4(0.4f, 1, 0.5f)); }
        else { pullPts = -100; pop("LOW PULL -100", C4(1, 0.5f, 0.3f)); }
        bool messy = body.wild > 0.45f || body.U.y < 0.3f;
        if (messy) { twist = 3.2f; openPts = -200; pop("PULLED WHILE TUMBLING! LINE TWISTS", C4(1, 0.3f, 0.25f), 1); A->play(S_HARD, 0.8f, 1, 0.9f); shake = 1.5f; }
        else if (openSpeed > OPEN_LIMIT) { twist = 3.2f; openPts = -200; pop("HARD OPENING! LINE TWISTS", C4(1, 0.3f, 0.25f), 1); A->play(S_HARD, 0.8f, 1, 0.9f); shake = 1.5f; }
        else if (openSpeed < 47) { openPts = 100; pop("SOFT OPENING +100", C4(0.5f, 0.9f, 1)); }
        score += pullPts + openPts;
    }
    static constexpr float HANG = 1.25f;
    bool onSprite() const { return ph == P_FREE || ph == P_TUMBLE || (ph == P_CANOPY && phT < HANG); }
    void hangTick(float dt) { if (phT >= HANG) return; body.walk.go(K_PULL, dt, phys.track_time); if (phT < 0.3f) return; vec3 h = dirFrom(yaw, 0), up = V(0, 1, 0); vec3 e = cross(body.F, up) + cross(body.U, -h) * 0.7f; float l = len(e); if (l > 1e-4f) body.spinBy(e * (tmin(l * 5.5f, 5.0f) * dt / l)); }
    void canopyTick(float dt, const Input& in) {
        jumpT += dt; prevPos = pos; const Level& lvl = L(); hangTick(dt); for (float& g : gotT) g = tmax(0.0f, g - dt);
        open = tmin(1.0f, open + dt / 2.2f);
        float st = clampf(in.steer, -1, 1), pin = clampf(in.pitch, -1, 1);
        if (twist > 0) { twist -= dt; st = 0; pin = 0; yaw = wrapAngle(yaw + 5.5f * dt * (twist > 1.6f ? 1 : -1)); if (twist <= 0) pop("KICKED OUT OF THE TWISTS", C4(0.6f, 1, 0.6f)); }
        brakes = approach(brakes, pin < 0 ? -pin : 0, 3 * dt); front = approach(front, pin > 0 ? pin : 0, 2 * dt);
        steerS = approach(steerS, st, 9 * dt);
        float fwd = 16 - 8 * brakes + 5 * front, sink = 11 - 7.5f * brakes + 9 * front + fabsf(steerS) * (2 + 6 * front);
        // flare: hold action near the ground; it converts speed to lift for about a second, then the wing stalls
        if (open >= 1 && twist <= 0) {
            if (flareT <= 0) { if (in.actHeld) { flareT = dt; flareDone = true; flareEff = clampf(len2d(vel) / 13.0f, 0.35f, 1.0f); } }
            else { flareT += dt; if (!in.actHeld && flareT < 1.3f) flareT = 1.3f; if (flareT > 2.6f && !in.actHeld) flareT = 0; }
        }
        // the flare's strength is set by how much speed you carried into it
        float lift = 0; if (flareT > 0) lift = flareT < 1.3f ? smooth(0, 0.3f, flareT) : tmax(0.0f, 1 - (flareT - 1.3f) / 0.6f);
        sink = lerpf(sink, 1.0f, clampf(lift * flareEff, 0, 1)); fwd *= 1 - 0.65f * lift;
        if (flareT > 1.9f && (in.actHeld || flareT < 2.6f)) sink = tmax(sink, 9.0f);   // held too long: the wing stalls
        float turn = (0.85f + 0.7f * front - 0.25f * brakes) * (1 - 0.5f * lift);
        yaw = wrapAngle(yaw + steerS * turn * dt); bank = damp(bank, steerS * (0.5f + 0.4f * front), 6, dt);
        float ko = open < 1 ? 2.2f : 1.4f;
        vec3 tg = dirFrom(yaw, 0) * fwd + lvl.wind; float k = 1 - expf(-ko * dt); vel.x += (tg.x - vel.x) * k; vel.z += (tg.z - vel.z) * k;
        vel.y += (-sink - vel.y) * (1 - expf(-(open < 1 ? 2.4f : 1.6f + 2.6f * lift) * dt));
        pos = pos + vel * dt;
        checkFinds();
        // gates
        for (Ring& g : rings) { if (!g.gate || g.state) continue;
            float s0 = dot(prevPos - g.p, g.n), s1 = dot(pos - g.p, g.n);
            if ((s0 < 0) != (s1 < 0)) { float t = s0 / (s0 - s1); vec3 cp = prevPos + (pos - prevPos) * t; if (len(cp - g.p) <= g.r) { g.state = 1; g.flash = 1; gatesHit++; gatePts += 150; score += 150; pop("GATE +150", C4(1, 0.6f, 0.9f)); A->play(S_GATE, 0.55f); } }
            if (pos.y < g.p.y - g.r - 30 && g.state == 0) { g.state = 2; g.flash = 1; pop("GATE MISSED", C4(1, 0.4f, 0.4f)); A->play(S_MISS, 0.3f); }
        }
        if (world.hitTree(pos, 0.6f)) { pos.y = tmax(pos.y, world.ground(pos.x, pos.z)); land(false, false, true); return; }
        // touchdown
        bool water = false, roof = false; float gnd = world.ground(pos.x, pos.z, &water, &roof);
        float prevGnd = world.ground(prevPos.x, prevPos.z);
        if (pos.y <= gnd) {
            bool sideHit = roof && prevPos.y < gnd - 2.5f && prevGnd < gnd - 2.5f;
            pos.y = gnd; land(water, sideHit);
        }
    }
    void land(bool water, bool sideHit, bool tree = false) {
        landSink = -vel.y; landDist = len2d(pos - world.padFor(pos)); ph = P_LANDED; phT = 0; float hs = len2d(vel);
        LOG("  touchdown: sink %.2f, ground speed %.1f, flareT %.2f, brakes %.2f, front %.2f", landSink, hs, flareT, brakes, front);
        if (water) { splashed = true; landPts = -150; pop("SPLASH DOWN -150", C4(0.4f, 0.7f, 1), 1); A->play(S_SPLASH, 0.8f); }
        else if (tree) { crashed = true; landPts = 0; pop("LANDED IN A TREE", C4(1, 0.5f, 0.3f), 1); A->play(S_THUD, 0.7f); shake = 0.8f; }
        else if (sideHit) { crashed = true; landPts = 0; pop("HIT A BUILDING", C4(1, 0.3f, 0.3f), 1); A->play(S_THUD, 0.9f); shake = 1.2f; }
        else if (landSink < 2.2f && hs < 9) { landPts = 300; pop("FEATHER LANDING +300", C4(0.5f, 1, 0.6f), 1); A->play(S_LAND, 0.5f); }
        else if (landSink < 4.5f) { landPts = 150; pop("STAND UP LANDING +150", C4(0.6f, 1, 0.6f), 1); A->play(S_LAND, 0.6f); }
        else if (landSink < 7.5f) { landPts = 0; pop("SLIDE IN", C4(0.9f, 0.9f, 0.7f), 1); A->play(S_LAND, 0.8f); }
        else { crashed = true; landPts = 0; pop("CRASH LANDING", C4(1, 0.3f, 0.3f), 1); if (landSink > 16) crater(); else { A->play(S_THUD, 0.9f); shake = 1.2f; } }      // the canopy came too late to slow him down
        if (crashed) { score = 0; vel = V(0, 0, 0); return; }      // nothing of this one counts
        if (!water) {
            if (landDist < 5) { accPts = 1000; pop("BULLSEYE! +1000", C4(1, 0.9f, 0.2f), 2); A->play(S_CHEER, 0.6f); }
            else if (landDist < 15) { accPts = 600; pop("ON TARGET +600", C4(1, 0.8f, 0.4f), 1); A->play(S_CHEER, 0.4f); }
            else if (landDist < 34) { accPts = 300; pop("ON THE GRAVEL +300", C4(0.9f, 0.8f, 0.6f), 1); }
            else if (landDist < 100) { accPts = 100; pop("CLOSE +100", C4(0.8f, 0.8f, 0.8f)); }
            else pop("OFF TARGET", C4(0.8f, 0.6f, 0.6f));
        }
        timePts = (int)(tmax(0.0f, L().par - jumpT) * 12);
        score += landPts + accPts + timePts; vel = V(0, 0, 0);
    }
    void landedTick(float dt, const Input& in) { if (in.retry || (failed() && phT > 0.8f && (in.act || in.confirm))) { startJump(); return; } if (phT > 3.2f || (phT > 0.8f && (in.act || in.confirm))) toResults(); }
    int refScore() const { const Level& l = L(); return 1100 + l.gates * 150 + 250 + 100 + 300 + 1000 + 700; }
    void toResults() {
        ph = P_RESULTS; phT = 0; resT = 0; shown = 0; resSel = 0; medalPlayed = false; tally.clear();
        auto add = [&](const char* l, int p) { Tally t; snprintf(t.label, sizeof t.label, "%s", l); t.pts = p; tally.push_back(t); };
        char b[40];
        snprintf(b, sizeof b, "%s EXIT", exitName()); add(b, exitPts);
        if (ringsHit) snprintf(b, sizeof b, ringsHit == 1 ? "RING %s" : "%s", gotNames.c_str()); else snprintf(b, sizeof b, "NO RING"); if (ringsHit > 1 && gotNames.size() > 38) snprintf(b, sizeof b, "%d RINGS", ringsHit); add(b, ringPts);
        snprintf(b, sizeof b, "%.1f S CLOSE TO THE GROUND", closeT); add(b, closePts);
        if (tricks || trickPts) { snprintf(b, sizeof b, "%d TRICKS  BEST %d", tricks, (int)bestTrick); add(b, trickPts); } if (nearCount) { snprintf(b, sizeof b, "%d NEAR MISSES", nearCount); add(b, nearPts); }
        if (neverPulled) { if (tumble.bounces) snprintf(b, sizeof b, "HIT AT %d KM/H, BOUNCED %d TIME%s", (int)(landSink * 3.6f), tumble.bounces, tumble.bounces == 1 ? "" : "S"); else snprintf(b, sizeof b, "HIT AT %d KM/H, NEVER PULLED", (int)(landSink * 3.6f)); add(b, landPts); } else {
        snprintf(b, sizeof b, "GATES %d/%d", gatesHit, L().gates); if (L().gates) add(b, gatePts);
        snprintf(b, sizeof b, "PULLED %d M OVER THE GROUND", (int)pullAlt); add(b, pullPts);
        snprintf(b, sizeof b, "OPENED AT %d KM/H", (int)(openSpeed * 3.6f)); add(b, openPts);
        snprintf(b, sizeof b, splashed ? "LANDED IN THE WATER" : crashed ? "CRASHED AT %.1f M/S" : "TOUCHED DOWN AT %.1f M/S", landSink); add(b, landPts);
        snprintf(b, sizeof b, "%d M FROM THE CENTER", (int)landDist); add(b, accPts);
        snprintf(b, sizeof b, "TIME %d:%02d  (PAR %d:%02d)", (int)jumpT / 60, (int)jumpT % 60, (int)L().par / 60, (int)L().par % 60); add(b, timePts); }
        total = 0; for (auto& t : tally) total += t.pts; total = tmax(total, 0);
        int ref = refScore(); if (failed()) total = 0; medal = total >= ref * 0.85f ? 4 : total >= ref * 0.65f ? 3 : total >= ref * 0.45f ? 2 : total >= ref * 0.25f ? 1 : 0;
        newBest = false; if (!failed()) { int& b = best[set.suit][lv]; int& m = bestMedal[set.suit][lv]; newBest = total > b; if (newBest) b = total; if (medal > m) m = medal; writeSave(); } keepIt();
        LOG("result %s: total %d (ref %d) medal %d  close %.1f s  rings %d/%d gates %d/%d pull %.0f open %.1f sink %.1f dist %.1f time %.1f",
            L().name, total, ref, medal, closeT, ringsHit, nFree, gatesHit, L().gates, pullAlt, openSpeed, landSink, landDist, jumpT);
    }
    void resultsTick(float dt, const Input& in) {
        resT += dt; int want = (int)(resT / 0.35f); if (want > shown && shown <= (int)tally.size()) { shown = tmin(want, (int)tally.size() + 1); A->play(S_TALLY, 0.4f); }
        if (shown > (int)tally.size() && !medalPlayed) { medalPlayed = true; if (medal > 0) A->play(S_MEDAL, 0.5f); }
        if (in.retry) { startJump(); return; }
        int dx = (in.right || in.down ? 1 : 0) - (in.left || in.up ? 1 : 0); if (dx) { do resSel = (resSel + dx + 3) % 3; while (resSel == 1 && !canNext()); A->play(S_UI, 0.3f); }
        if ((in.confirm || in.act) && resT > 0.25f) { A->play(S_UI2, 0.4f); if (resSel == 2) { goCareer(opened >= 0 ? opened : lv); return; } if (resSel == 1) { jumpInto(lv + 1); return; } startJump(); return; }
        if (in.back) goCareer(opened >= 0 ? opened : lv);
    }
    void updatePuffs(float dt) {
        if (builtLv < 0) return; puffT += dt; vec3 w = L().wind;
        while (puffT > 0.14f) { puffT -= 0.14f; Puff p; p.p = V(38 + rnd(-1, 1), ty0() + 0.6f, -6 + rnd(-1, 1)); p.t = 0; p.life = rnd(5, 7); p.sz = rnd(0.5f, 0.8f); p.spin = rnd(0, 6); puffs.push_back(p); }
        for (size_t i = 0; i < puffs.size();) { Puff& p = puffs[i]; p.t += dt; p.p = p.p + (w * 0.85f + V(0, 1.8f, 0)) * dt; if (p.t > p.life) { puffs[i] = puffs.back(); puffs.pop_back(); } else i++; }
    }
    void updateStreaks() {
        if (streaks.size() < 70) for (int i = 0; i < 70; i++) streaks.push_back(pos + V(rnd(-25, 25), rnd(-60, 20), rnd(-25, 25)));
        for (vec3& s : streaks) { vec3 d = s - pos; if (d.y > 25 || fabsf(d.x) > 26 || fabsf(d.z) > 26) s = pos + V(rnd(-25, 25), rnd(-70, -40), rnd(-25, 25)); }
    }

    // ------------------------------------------------------------------ menus
    void toggleOptions() {   // F1, anywhere: the jump waits, and goes on where it was
        if (menu != MN_OPT && (viewOn || ph == P_RESULTS)) return; A->play(S_UI, 0.4f); if (menu == MN_TEXT) { menu = textFrom; return; } if (menu == MN_OPT) { menu = optFrom; return; } optFrom = menu; menu = MN_OPT; optSel = 0;
    }
    void openText() { textFrom = menu; menu = MN_TEXT; textSel = 0; A->play(S_UI2, 0.35f); }
    void updateMenu(const Input& in) {
        if (menu == MN_MAIN) {
            const int n = 4;
            if (in.up) { mainSel = (mainSel + n - 1) % n; A->play(S_UI, 0.3f); } if (in.down) { mainSel = (mainSel + 1) % n; A->play(S_UI, 0.3f); }
            if (in.confirm || in.act) { A->play(S_UI2, 0.4f);
                if (mainSel == 0) { int z = 0; while (z + 1 < NLEVELS && isOpen(z + 1)) z++; openCareer(z); }
                else if (mainSel == 1) { menu = MN_SETTINGS; setSel = 0; }
                else if (mainSel == 2) openViewer();
                else quitReq = true; }
            else if (in.back) { if (mainSel == 3) quitReq = true; else mainSel = 3; }
        } else if (menu == MN_CAREER) {
            const int n = NLEVELS + 2; if (in.left || in.right || (sel == NLEVELS && (in.confirm || in.act))) { set.night = !set.night; writeCfg(); A->play(S_UI2, 0.35f, set.night ? 0.8f : 1.2f); return; }
            if (in.up) { sel = (sel + n - 1) % n; A->play(S_UI, 0.3f); } if (in.down) { sel = (sel + 1) % n; A->play(S_UI, 0.3f); } if (in.up || in.down || in.back) goWhen = false;
            if (sel < NLEVELS) wantLv = sel;
            if (in.confirm || in.act) {
                if (sel > NLEVELS) { A->play(S_UI2, 0.4f); menu = MN_MAIN; }
                else if (!isOpen(sel)) A->play(S_MISS, 0.3f);
                else { A->play(S_UI2, 0.4f); jumpInto(sel); } }
            else if (in.back) { A->play(S_UI, 0.3f); menu = MN_MAIN; }
        } else if (menu == MN_SETTINGS) {
            int n = 10;
            if (in.up) { setSel = (setSel + n - 1) % n; A->play(S_UI, 0.3f); } if (in.down) { setSel = (setSel + 1) % n; A->play(S_UI, 0.3f); }
            int dx = (in.right ? 1 : 0) - (in.left ? 1 : 0); bool hit = in.confirm || in.act;
            if (setSel == 8) { if (hit) openText(); } else if (dx || hit) {
                if (setSel == 0) set.volume = (int)clampf((float)(set.volume + (dx ? dx : 1)), 0, 10) % 11;
                if (setSel == 1) set.wobble = !set.wobble; if (setSel == 2) set.dither = !set.dither; if (setSel == 3) { set.fullscreen = !set.fullscreen; settingsDirty = true; }
                if (setSel == 4) set.mouse = (int)clampf((float)(set.mouse + (dx ? dx : 1)), 1, 10); if (setSel == 5) set.flipY = !set.flipY;
                if (setSel == 6) set.guide = !set.guide; if (setSel == 7) set.hints = !set.hints; if (setSel == 9 && hit) { menu = ph == P_TITLE ? MN_MAIN : MN_PAUSE; }
                applyAudio(); writeCfg(); A->play(S_UI, 0.35f);
            }
            if (in.back) { menu = ph == P_TITLE ? MN_MAIN : MN_PAUSE; A->play(S_UI, 0.3f); }
        } else if (menu == MN_OPT) {
            int n = 10; if (in.up) { optSel = (optSel + n - 1) % n; A->play(S_UI, 0.3f); } if (in.down) { optSel = (optSel + 1) % n; A->play(S_UI, 0.3f); }
            int dx = (in.right ? 1 : 0) - (in.left ? 1 : 0); bool hit = in.confirm || in.act;
            if (optSel == 8) { if (hit) openText(); } else if (optSel == 9) { if (hit) { toggleOptions(); return; } } else if (dx || hit) {
                if (optSel == 0) set.guide = !set.guide; if (optSel == 1) { set.low = !set.low; guideWait = strayT = 0; freeOn = false; for (Side& d : sides) { d.on = false; d.show = 0; } } if (optSel == 2) set.paths = dx ? (int)clampf((float)(set.paths + dx), 1, 3) : set.paths % 3 + 1;
                if (optSel == 3) set.drone = !set.drone; if (optSel == 7) set.hints = !set.hints; if (optSel == 4) physShow = !physShow; if (optSel == 5) set.mouse = (int)clampf((float)(set.mouse + (dx ? dx : 1)), 1, 10); if (optSel == 6) set.volume = (int)clampf((float)(set.volume + (dx ? dx : 1)), 0, 10);
                applyAudio(); writeCfg(); A->play(S_UI, 0.35f); }
            if (in.back) toggleOptions();
        } else if (menu == MN_TEXT) {
            const int n = 9; if (in.up) { textSel = (textSel + n - 1) % n; A->play(S_UI, 0.3f); } if (in.down) { textSel = (textSel + 1) % n; A->play(S_UI, 0.3f); }
            int dx = (in.right ? 1 : 0) - (in.left ? 1 : 0); bool hit = in.confirm || in.act; Type& t = set.type; if (hit && !dx) dx = 1;
            auto spin = [&](int& v, int a, int b) { v += dx; if (v > b) v = a; if (v < a) v = b; };
            if (textSel == 8) { if (hit) { menu = textFrom; A->play(S_UI2, 0.35f); } } else if (textSel == 7) { if (hit) { t = Type(); writeCfg(); A->play(S_UI2, 0.35f); } }
            else if (dx) { if (textSel == 0) spin(t.font, 0, NFONT - 1); if (textSel == 1) spin(t.fill, -1, NPAINT - 1); if (textSel == 2) spin(t.stroke, -1, NPAINT - 1); if (textSel == 3) spin(t.sx, -Type::FAR_, Type::FAR_); if (textSel == 4) spin(t.sy, -Type::FAR_, Type::FAR_); if (textSel == 5) spin(t.grow, 0, Type::FAT); if (textSel == 6) spin(t.shade, -1, NPAINT - 1);
                writeCfg(); A->play(S_UI, 0.35f); }
            if (in.back) { menu = textFrom; A->play(S_UI, 0.3f); }
        } else if (menu == MN_PAUSE) {
            int n = 4;
            if (in.up) { pauseSel = (pauseSel + n - 1) % n; A->play(S_UI, 0.3f); } if (in.down) { pauseSel = (pauseSel + 1) % n; A->play(S_UI, 0.3f); }
            if (in.back || in.pause) { menu = MN_NONE; return; }
            if (in.confirm || in.act) { A->play(S_UI2, 0.4f);
                if (pauseSel == 0) menu = MN_NONE; else if (pauseSel == 1) startJump(); else if (pauseSel == 2) { menu = MN_SETTINGS; setSel = 0; } else goCareer(lv); }
        }
    }

    // ------------------------------------------------------------------ the bot (build-time tests and the attract flyover)
    // the sheer cliff: straight down in the box and a little away from the wall, or (path 2, or to a ring) over to the right and through the gorge
    Input sheerInput() {
        Input in; memset(&in, 0, sizeof in); if (exS == 2) in.click = fabsf(exAt(exT + 1 / 60.0f) - tgY) < 0.036f; float a, b; world.toAB(pos.x, pos.z, a, b); if (jumpT < 0.7f) return in; vec3 to; float g = 9; const float D = PI / 180;
        const Find* f = botFind >= 0 ? &world.finds[botFind] : 0; if (f && (got[botFind] || pos.y < f->p.y - 30)) f = 0; const bool deep = f ? f->kind == FK_CANYON || f->kind == FK_GAP : botLine == 2;
        if (deep && b < (f ? f->b - 420 : World::GORGE1)) { const float b2 = tmax(b + 330, 480.0f); to = world.out * (world.gorgeA(b2, tmax(pos.y - 250, 300.0f)) - world.edgeA) + world.side * b2; to.y = pos.y; if (f) g = (len2d(to - pos) + 1.12f * tmax(f->b - b2, 0.0f)) / tmax(pos.y - f->p.y, 1.0f); }
        else if (f) { to = f->p; if (f->kind == FK_WOODS && b < 900) { to = world.out * (f->a + 160 - world.edgeA) + world.side * 1000.0f; to.y = f->p.y; } g = (len2d(to - pos) + (f->kind == FK_WOODS && b < 900 ? f->b - 1000 : 0)) / tmax(pos.y - f->p.y, 1.0f); }
        else if (deep) { to = world.pad2(); g = len2d(to - pos) / tmax(pos.y - 700, 1.0f); } else to = pos + world.out * 100;
        if (!f && !deep && a > world.edgeA * 0.6f) { in.act = alt() < 800; return in; } if (f && !deep && g < 0.17f) return in;
        in.track = true; vec3 way = flat(to - pos); in.mx = clampf(wrapAngle(yawOf(way) - body.yaw) - body.aimYaw, -0.7f, 0.7f); const float now1 = len2d(vel) / tmax(-vel.y, 1.0f); botNose = clampf(botNose + (g - now1) * 0.35f, -78.0f, phys.track_pitch); if (jumpT < 6) botNose = phys.track_pitch;
        in.my = botNose * D - (phys.track_pitch * D + body.aimPitch); in.act = alt() < 800; return in; }
    float botNose = -17;
    Route findRoute(int i) const { const Find& f = world.finds[i]; Route r; r.line = -1; r.a0 = 0; r.b = f.way; r.y = f.low; return r; }      // the way to a ring, for the tests
    Input botInput() {
        Input in; memset(&in, 0, sizeof in); if (world.sheer && ph == P_LEDGE) { vec3 p = botFind >= 0 ? world.finds[botFind].p - pos : lineAt(botLine, 90) - pos; if (botFind >= 0 && dot(p, world.side) > 0 && world.finds[botFind].kind != FK_PATH && world.finds[botFind].kind != FK_WOODS) p = world.side; in.steer = clampf(wrapAngle(yawOf(flat(p)) - yaw) * 4, -1, 1); in.click = exS == 0 ? phT > 1.8f : !exSet && fabsf(exAt(exT + 1 / 60.0f) - tgX) < 0.036f; return in; }
        if (botFind >= 0 && ph == P_LEDGE) { const Find& f = world.finds[botFind]; vec3 p = world.at(90, World::along(f.way, 90)) - pos; in.steer = clampf(wrapAngle(yawOf(p) - yaw) * 4, -1, 1); in.click = exS == 0 ? phT > 1.8f : !exSet && fabsf(exAt(exT + 1 / 60.0f) - tgX) < 0.036f; return in; }
        if (botFind >= 0 && ph == P_FREE && !world.sheer) { const Find& f = world.finds[botFind]; float a = outBy(); in.track = true; if (exS == 2) in.click = fabsf(exAt(exT + 1 / 60.0f) - tgY) < 0.036f; aimSteps = fabsf(a - f.a) < 170 ? 18 : 30; plan(findRoute(botFind), 1 / 60.0f); aimSteps = 30; if (a > f.a + 200) in.act = true; in.mx = clampf(wrapAngle(bestYaw - body.yaw) - body.aimYaw, -0.7f, 0.7f); in.my = bestPitch * PI / 180 - (phys.track_pitch * PI / 180 + body.aimPitch); return in; }
        if (ph == P_LEDGE) { vec3 p = lineAt(botLine, 90) - pos; in.steer = clampf(wrapAngle(yawOf(p) - yaw) * 4, -1, 1); in.click = exS == 0 ? phT > 1.8f : !exSet && fabsf(exAt(exT + 1 / 60.0f) - tgX) < 0.036f; return in; }
        if (ph == P_FREE && world.sheer) return sheerInput();
        if (ph == P_FREE) {
            in.track = true; if (exS == 2) in.click = fabsf(exAt(exT + 1 / 60.0f) - tgY) < 0.036f; const float D = PI / 180; plan(botLine, 1 / 60.0f);
            if (!onCourse() && (agl() > 70 || world.topY - pos.y > world.D_LOW + 90)) in.act = true;
            in.mx = clampf(wrapAngle(bestYaw - body.yaw) - body.aimYaw, -0.7f, 0.7f); in.my = bestPitch * D - (phys.track_pitch * D + body.aimPitch);
            return in;
        }
        if (ph == P_CANOPY) {
            int gi = nextRing(true); vec3 tgt, aim; float ag = agl(); bool spiral = false;
            if (gi >= 0) { const Ring& g = rings[gi]; float side = dot(pos - g.p, g.n); aim = g.p; tgt = side < -40 ? g.p - g.n * 30 : g.p + g.n * 10;
                if (side > 0) tgt = g.p - g.n * 30; }
            else { aim = world.padFor(pos); tgt = aim; }
            float dh = len2d(tgt - pos), dyv = pos.y - aim.y; float glide = dh / tmax(dyv, 1.0f);
            if (dyv > 25 && glide < 1.15f && ag > 60) { spiral = dh < 90; in.pitch = 1; } else in.pitch = glide > 1.6f ? -0.8f : glide > 1.4f ? -0.3f : 0;
            vec3 d = norm(flat(tgt - pos)) * 15.0f - flat(L().wind); in.steer = clampf(wrapAngle(yawOf(d) - yaw) * 2.0f, -1, 1); if (spiral) in.steer = 1;
            if (ag < 45) { in.pitch = tmin(in.pitch, 0.0f); if (gi < 0) in.pitch = -0.2f; }
            if (ag < 5.5f) { in.actHeld = true; in.pitch = 0; in.steer = 0; }
            return in;
        }
        if (ph == P_LANDED && phT > 1) in.act = true;
        return in;
    }

    // ------------------------------------------------------------------ drawing
    void drawDiver(Mesh& M, bool lying) {   // in the door, under canopy and on the ground. In freefall he is a sprite
        vec3 h = dirFrom(yaw, 0), S0 = V(cosf(yaw), 0, sinf(yaw)), up = V(0, 1, 0);
        vec3 H, S, B; vec3 c = pos;
        { H = norm(up + S0 * (bank * 0.4f) + h * (0.15f * flareT > 0 ? 0.2f : 0.0f)); S = norm(S0 - H * dot(S0, H)); B = norm(cross(H, S)); c = pos + V(0, 1.0f, 0) * (lying ? 0 : 1); }
        if (lying) { H = h; S = S0; B = V(0, -1, 0); c = pos + V(0, 0.15f, 0); }
        vec3 suit = set.suit ? V(0.16f, 0.36f, 0.66f) : V(0.85f, 0.38f, 0.16f), trim = V(0.15f, 0.21f, 0.31f), skin = V(0.9f, 0.7f, 0.55f);
        M.box(c, H * 0.32f, S * 0.2f, B * 0.12f, suit, M_FLAT);
        M.box(c - B * 0.17f + H * 0.04f, H * 0.24f, S * 0.16f, B * 0.06f, trim, M_FLAT);             // the rig on the back
        M.box(c + H * 0.52f, H * 0.13f, S * 0.12f, B * 0.13f, trim, M_FLAT);                           // helmet
        M.box(c + H * 0.52f + B * 0.11f, H * 0.05f, S * 0.09f, B * 0.03f, V(0.1f, 0.12f, 0.2f), M_FLAT); // visor
        for (int sg = -1; sg <= 1; sg += 2) {
            vec3 sh = c + H * 0.26f + S * (sg * 0.2f), hip = c - H * 0.3f + S * (sg * 0.1f); vec3 ad, ld;
            float down = clampf(brakes + (flareT > 0 ? 1.0f : 0.0f), 0, 1); ad = norm(mix(H + S * (sg * 0.3f), B * 0.5f - H * 0.4f + S * (sg * 0.35f), down)); ld = norm(-H + B * (0.15f * down) + S * (sg * 0.08f));
            if (lying) { ad = norm(H * 0.6f + S * (float)sg); ld = norm(-H + S * (sg * 0.3f)); }
            M.stick(sh, sh + ad * 0.62f, 0.06f, suit * 0.9f, M_FLAT); M.box(sh + ad * 0.66f, ad * 0.05f, S * 0.05f, B * 0.04f, skin, M_FLAT);
            M.stick(hip, hip + ld * 0.92f, 0.08f, suit * 0.8f, M_FLAT); M.box(hip + ld * 0.95f, ld * 0.07f, S * 0.06f, B * 0.1f, V(0.15f, 0.15f, 0.15f), M_FLAT);
        }
    }
    void drawCanopy(Mesh& M, bool collapsed) {
        const Level& lvl = L(); vec3 h = dirFrom(yaw, 0), S0 = V(cosf(yaw), 0, sinf(yaw));
        if (collapsed) {   // lying on the ground behind you
            for (int i = 0; i < 7; i++) { float a = (i - 3) * 0.45f; vec3 c = pos - h * (3.2f + 0.5f * cosf(a * 2)) + S0 * ((i - 3) * 0.55f) + V(0, 0.1f + 0.12f * (i & 1), 0); vec3 ax = norm(S0 * cosf(a) + h * sinf(a));
                M.box(c, ax * 0.42f, V(0, 0.1f + 0.05f * (i % 3), 0), norm(cross(V(0, 1, 0), ax)) * 0.9f, (i & 1) ? lvl.canB : lvl.canA, M_FLAT); }
            return;
        }
        float k = smooth(0, 1, open); vec3 up = norm(V(0, 1, 0) + S0 * (bank * 0.45f) - h * (0.12f * brakes));
        vec3 S = norm(S0 - up * dot(S0, up)); vec3 F = norm(cross(up, S)) * -1.0f; if (dot(F, h) < 0) F = -F;
        if (twist > 0) { float tw = sinf(now * 9) * 0.6f; S = norm(S + F * tw); F = norm(cross(S, up)); if (dot(F, h) < 0) F = -F; }
        vec3 C = pos + V(0, 1.2f, 0) + up * lerpf(2.5f, 7.0f, k);
        const float R = 10; float spanK = 0.25f + 0.75f * k, chordK = 0.4f + 0.6f * k;
        vec3 sh[2] = { pos + V(0, 1.45f, 0) - S * 0.2f, pos + V(0, 1.45f, 0) + S * 0.2f };
        for (int i = 0; i < 7; i++) {
            float a = (i - 3) * 0.14f * spanK; vec3 Si = S * cosf(a) - up * sinf(a), Ui = up * cosf(a) + S * sinf(a);
            vec3 cc = C + S * (sinf(a) * R) + up * ((cosf(a) - 1) * R) + F * (0.15f * sinf(now * 7 + i) * (1 - k));
            M.box(cc, Si * (0.66f * spanK + 0.02f), Ui * 0.3f, F * (1.7f * chordK), (i & 1) ? lvl.canB : lvl.canA, M_FLAT);
            if (i == 0 || i == 3 || i == 6) for (int fb = -1; fb <= 1; fb += 2) { vec3 lp = cc - Ui * 0.3f + F * (fb * 1.3f * chordK); M.stick(lp, sh[i < 3 ? 0 : i > 3 ? 1 : (fb < 0 ? 0 : 1)], 0.018f, V(0.85f, 0.85f, 0.8f), M_FLAT | M_UNLIT); }
        }
    }
    // the shadow of him and the canopy. On the edge the light comes from the sun. The sun stands out over the valley, so in
    // the air his shadow would be on the slope behind his back all the time: there the light swings around behind him instead, to the side so he is
    // not in front of it and a little steeper than the slope, and the shadow runs ahead beside him and comes closer the lower he flies
    vec3 sunShadow() const { vec3 s = norm(L().sun), h = flat(s); return s.y > 0.57f ? s : norm(norm(h) * 0.82f + V(0, 0.57f, 0)); }
    vec3 lightFor() const {
        if (ph == P_LEDGE || (ph == P_FREE && jumpT < 1.5f)) return sunShadow();
        float run = 40, drop = world.ground(pos.x, pos.z) - world.ground(pos.x + world.out.x * run, pos.z + world.out.z * run), e = clampf(atan2f(drop, run) + 0.32f, 0.85f, 1.3f), az = dot(L().sun, world.side) > 0 ? 0.75f : -0.75f; return V(0, sinf(e), 0) + (world.side * sinf(az) - world.out * cosf(az)) * cosf(e); }
    void castShadow(FrameDesc& fd, float dt) {
        fd.shDark = 0; fd.caOn = false; if (ph == P_TITLE || (neverPulled && ph != P_TUMBLE) || splashed || splat.on) return; const Level& lvl = L(); vec3 up = V(0, 1, 0), h = dirFrom(yaw, 0);
        shLight = norm(shLight + (lightFor() - shLight) * (1 - expf(-(ph == P_FREE ? 1.6f : 1.2f) * dt))); vec3 F = body.F, U = body.U, c = pos; int f = divePic();
        if (ph == P_LEDGE) { int n = (int)(exPose + 0.5f); c = sprStand(n, toes(), h, F, U); f = SPR_MOVE + n; }
        else if (!onSprite()) { bool down = crashed && ph != P_CANOPY; F = down ? h : up; U = down ? up : -h; c = pos + up * (down ? 0.15f : 1.1f); f = down ? 0 : ph == P_CANOPY ? SPR_MOVE + 4 : SPR_MOVE; }
        static std::vector<Vtx> v; v.clear(); drawDiverSprite(v, c, F, U, f, c + shLight * 1000, up, 1000); auto P = [&](int i) { return V(v[i].x, v[i].y, v[i].z); };
        vec3 r = P(1) - P(0), d = P(5) - P(0); fd.shO = P(0); fd.shR = r * (1 / dot(r, r)); fd.shD = d * (1 / dot(d, d)); fd.shPic = (float)(v[0].r + v[0].g * 256); fd.shL = shLight;
        // only the first ground the light reaches gets the shadow, not a slope on the other side of it
        float t = 0; vec3 q = c; while (t < 700) { t += 0.4f + t * 0.03f; q = c - shLight * t; if (q.y < world.ground(q.x, q.z)) break; } shFar = t; shSpot = q; fd.shMax = t + 12;
        // far off it would be a few pixels: up to twice as big, back to its real size as he gets close to the ground
        if (ph == P_FREE) { float big = 1 + smooth(6, 28, t); vec3 mid = P(0) + (r + d) * 0.5f; fd.shO = mid - (r + d) * (0.5f * big); fd.shR = fd.shR * (1 / big); fd.shD = fd.shD * (1 / big); }
        fd.shDark = 0.7f * (1 - 0.45f * lvl.night) * (1 - smooth(260, 600, t));
        if (ph == P_CANOPY) { float k = smooth(0, 1, open); vec3 S = V(cosf(yaw), 0, sinf(yaw)), a = norm(up + S * (bank * 0.45f) - h * (0.12f * brakes)); S = norm(S - a * dot(S, a)); vec3 G = cross(a, S);      // the same as in drawCanopy
            fd.caOn = true; fd.caC = pos + up * 1.2f + a * lerpf(2.5f, 7.0f, k); fd.caS = S * (1 / lerpf(1.2f, 4.7f, k)); fd.caF = G * (1 / (1.7f * (0.4f + 0.6f * k))); }
    }
    bool droneWild() const { return tk.on || body.held > 0 || body.wild > 0.35f || body.small1() > 0.2f; }
    int divePic() const { return ph == P_TUMBLE ? tumble.picture() : jumpT < 0.56f && body.walk.at(K_BOX) ? SPR_MOVE + 4 + (int)tmin(jumpT / 0.2f + 0.2f, 2.0f) : sprWalk(body.walk); }      // the last three exit poses end in the box
    // falling snow. Every flake hangs in the air where it is and slowly sinks, in a box around the camera that wraps around, so at 200 km/h they come at him as streaks
    vec3 snowCam = V(0, 0, 0), snowV = V(0, 0, 0);
    void drawSnow(Mesh& M, float dt) {
        const int N0 = 620, N1 = 900; if ((int)flakes.size() < N0 + N1) { flakes.clear(); u32 s = 99; for (int i = 0; i < N0 + N1; i++) flakes.push_back(V(rnd01(s), rnd01(s), rnd01(s))); }
        vec3 v = dt > 1e-5f ? (camPos - snowCam) * (1 / dt) : snowV; snowCam = camPos; if (len(v) > 140) v = vel; snowV = snowV + (v - snowV) * (1 - expf(-18 * dt)); vec3 w = L().wind; const float px = 2 * ty / H;
        auto wrap = [](float x, float l) { return x - l * floorf(x / l); };
        for (int i = 0; i < N0 + N1; i++) { const bool close1 = i < N0; const float box = close1 ? 34.0f : 120.0f; const vec3& h = flakes[i]; float sway = now * (0.7f + h.x) + h.z * 6; vec3 fall = V(w.x + 0.8f * cosf(sway), -1.5f - 0.9f * h.y, w.z + 0.8f * sinf(sway * 0.8f));
            vec3 at = V(h.x * box + w.x * now + 1.1f * sinf(sway), h.y * box - (1.5f + 0.9f * h.y) * now, h.z * box + w.z * now - 1.4f * cosf(sway * 0.8f)), q = V(wrap(at.x - camPos.x, box) - box * 0.5f, wrap(at.y - camPos.y, box) - box * 0.5f, wrap(at.z - camPos.z, box) - box * 0.5f);
            float z = dot(q, cF); if (z < 2.0f || fabsf(dot(q, cR)) > z * tx * 1.2f || fabsf(dot(q, cU)) > z * ty * 1.2f) continue; vec3 p = camPos + q, tail = (snowV - fall) * 0.020f; float th = tmax(close1 ? 0.028f + 0.02f * h.y : 0.05f, z * px * (close1 ? 0.75f : 0.6f)), l = len(tail); vec3 d = l > th * 2 ? tail * 0.5f : cU * th, e = cross(d, q); float el = len(e); if (el < 1e-5f) continue; e = e * (th / el);
            if (l > th * 2 && z + dot(d, cF) < 0.5f) continue; vec3 c = V(0.93f, 0.96f, 1.0f) * ((close1 ? 1.0f : 0.92f) * (set.night ? 0.42f : 1.0f)); M.quad(p - d - e, p - d + e, p + d + e, p + d - e, c, M_FLAT | M_UNLIT); } }
    void drawRings(Mesh& M) {
        int ng = nextRing(true); float pulse = 0.5f + 0.5f * sinf(now * 7);
        for (int i = 0; i < nFree; i++) { const Find& f = world.finds[i]; if ((got[i] && gotT[i] <= 0) || len(f.p - camPos) > 4500) continue; float R = f.r, tube = f.r * 0.085f; bool had = foundMask[lv] >> i & 1; vec3 col = had ? V(0.52f, 0.70f, 0.86f) : V(1, 0.74f, 0.10f) * (0.92f + 0.12f * pulse); int mat = M_STRIPES | (had ? 0 : M_UNLIT);      // gold until he has flown through it once
            if (got[i]) { col = V(0.4f, 1, 0.5f); mat = M_STRIPES | M_UNLIT; R *= 1 + (1 - gotT[i]) * 0.8f; tube *= gotT[i]; if (tube < 0.05f) continue; } M.torus(f.p, f.n, R + tube, tube, 24, 5, col, mat, now * 0.5f); }
        for (int i = 0; i < (int)rings.size(); i++) {
            const Ring& r = rings[i]; if (r.state && r.flash <= 0) continue;
            bool isNext = i == ng && ph == P_CANOPY;
            vec3 col; int mat = M_STRIPES; float R = r.r, tube = r.gate ? 1.4f : 1.1f;
            if (r.state == 1) { col = V(0.4f, 1, 0.5f); mat |= M_UNLIT; R *= 1 + (1 - r.flash) * 0.8f; tube *= r.flash; }
            else if (r.state == 2) { col = V(1, 0.2f, 0.15f); mat |= M_UNLIT; tube *= r.flash; }
            else if (r.gold) { col = V(1, 0.8f, 0.15f) * (isNext ? 0.8f + 0.4f * pulse : 0.9f); if (isNext) mat |= M_UNLIT; }
            else if (r.gate) { col = isNext ? V(1, 0.4f + 0.3f * pulse, 0.85f) : V(0.85f, 0.3f, 0.7f); if (isNext) mat |= M_UNLIT; }
            else { col = isNext ? V(0.3f + 0.4f * pulse, 1, 1) : V(0.2f, 0.65f, 0.85f); if (isNext) mat |= M_UNLIT; }
            if (!r.gate) tube *= 0.7f; if (tube < 0.05f) continue;
            M.torus(r.p, r.n, R, tube, 20, 4, col, mat, now * (r.gold ? 1.5f : 0.4f));
            if (isNext && r.gate) { M.stick(r.p - V(0, R, 0), r.p - V(0, R + 40, 0), 0.25f, col * 0.7f, M_FLAT | M_UNLIT); }
        }
    }
    void drawSmokeAndSock(Mesh& M) {
        for (const Puff& p : puffs) { float s = p.sz + p.t * 0.45f; float fade = 1 - smooth(p.life * 0.6f, p.life, p.t); s *= 0.3f + 0.7f * fade; if (s < 0.05f) continue;
            vec3 c = mix(V(1, 0.45f, 0.15f), V(0.95f, 0.75f, 0.55f), p.t / p.life) * (set.night ? 0.40f : 1.0f); float a = p.spin + p.t; vec3 ax = V(cosf(a), 0, sinf(a));
            M.box(p.p, ax * s, V(0, s, 0), V(-ax.z, 0, ax.x) * s, c, M_FLAT | M_UNLIT); }
        float ty = ty0(); vec3 base = V(38, ty, -6); M.box(base + V(0, 0.4f, 0), V(0.5f, 0, 0), V(0, 0.4f, 0), V(0, 0, 0.5f), V(0.3f, 0.3f, 0.3f), M_FLAT);
        vec3 pole = V(-28, ty, 18), top = pole + V(0, 7, 0); M.stick(pole, top, 0.08f, V(0.85f, 0.85f, 0.85f), M_FLAT);
        vec3 w = L().wind; float ws = len2d(w); vec3 wd = ws > 0.1f ? norm(flat(w)) : V(1, 0, 0); float droop = 1 - clampf(ws / 6, 0, 1);
        for (int i = 0; i < 4; i++) { vec3 a = top + wd * (i * 0.7f) - V(0, droop * i * 0.5f, 0); float r = 0.45f - i * 0.08f; vec3 sd = V(-wd.z, 0, wd.x);
            vec3 flap = sd * (sinf(now * 9 + i) * 0.05f * i); M.box(a + wd * 0.35f + flap, wd * 0.35f, V(0, r, 0), sd * r, (i & 1) ? V(0.95f, 0.95f, 0.95f) : V(1, 0.4f, 0.05f), M_FLAT); }
    }

    bool project(vec3 p, float& sx, float& sy) const {
        vec3 r = p - camPos; float z = dot(r, cF); if (z < 0.5f) return false;
        sx = W * 0.5f + dot(r, cR) / (z * tx) * W * 0.5f; sy = H * 0.5f - dot(r, cU) / (z * ty) * H * 0.5f; return true;
    }

    float rushing() const { return smooth(25, 78, len(vel)); }      // 0 off the edge, most of the way in a good track, 1 with the nose far down
    // where his feet are on the screen, 0 the middle, 1 the bottom edge, seen from back meters behind him and over meters above, looking down that much more than he lies
    float feetAt(float over, float back, float down, float lens) const { float d = sqrtf(over * over + back * back), a = atan2f(over, back) + down; return (over / back + (sinf(tmin(a, PI * 0.5f)) + 0.30f) / d) / lens; }
    // the top of his helmet, the same way
    float headAt(float over, float back, float down, float lens) const { float d = sqrtf(over * over + back * back), a = atan2f(over, back) + down; return (over / back - (0.9f * sinf(tmin(a, PI * 0.5f)) + 0.22f) / d) / lens; }
    // 1 once he really tracks: a little before full speed across, or fast with the nose down. Then the camera is right behind him and he hangs low in the picture, so what is coming stays in view over his head
    float trackView = 0, tvHead = 0.44f, tvTilt = 0.14f, tvSize = 1.74f, tvOn = 1, tvLift = 0;      // helmet: 0 the middle of the picture, 1 its bottom. tilt: how much more it looks down than he does, radians. size: meters behind him times the lens, so he stays as big when the lens opens up. lift keeps him on the pictures from right behind, between two heights he would flicker
    // how wide the lens is. It starts out calm when he goes into the track and opens up slowly at first, then more and more as he gets faster (the power below), and the last and
    // biggest part is only there for flying flat out right over the ground
    float tvRush = 0, tvLow = 0;      // how fast he tracks and how close the ground is, both 0..1 and eased, so a bump in the ground or a trick doesn't make the lens pump
    float lensFor(float rush, float low) const { return 0.20f * rush + 0.28f * rush * low; }
    void lensTick(float dt) {
        float p = clampf((len2d(vel) - 8) / 37, 0, 1), in = tmax(body.ease(), body.onBack()), to = in * (0.8f * powf(p, 2.4f) + 0.2f * p * smooth(54, 68, len(vel))), near1 = jumpT > 5 ? 1 - smooth(10, 55, agl()) : 0;
        tvRush = damp(tvRush, to, to > tvRush ? 2.5f : 1.5f, dt); tvLow = damp(tvLow, near1, near1 > tvLow ? 2.0f : 1.2f, dt); }
    float trackingFast() const { return tmax(body.ease(), body.onBack()) * tmax(smooth(16, 36, len2d(vel)), smooth(58, 72, len(vel))); }
    // off the edge the camera goes around him, from exactly how the player had it to its place behind his back: a turn left or right and one up or down
    // that fade out on top of wherever its place is by then. The farther it has to go the longer it takes, and it starts and stops gently
    void swing(vec3 want, vec3 look, vec3& off, vec3& see, vec3& top) {
        vec3 f = norm(look - want), r = norm(cross(f, camUp)), u = cross(r, f);
        if (swNew) { swNew = false; swYaw = wrapAngle(edYawS - yawOf(flat(f + u))); swPitch = edPitchS; swPull = 1; swPullV = 0; float d = swPitch - asinf(clampf(f.y, -1, 1)); swTime = 1.1f + 0.5f * sqrtf(swYaw * swYaw + d * d); }
        float t = clampf(jumpT / swTime, 0, 1), k = 1 - t * t * t * (t * (t * 6 - 15) + 10); vec3 at = mix(V(dot(want, r), dot(want, u), dot(want, f)), swAt, k); swIn = t < 1 ? tmin(1 - k, 0.9999f) : 1;
        const vec3 up = V(0, 1, 0); float a = -swYaw * k, c = cosf(a), s = sinf(a); f = Body::turned(f, up, c, s); r = Body::turned(r, up, c, s); a = (swPitch - asinf(clampf(f.y, -1, 1))) * k; c = cosf(a); s = sinf(a); f = Body::turned(f, r, c, s); u = cross(r, f);
        off = r * at.x + u * at.y + f * at.z; see = f; top = u; camOff = want; lookOff = look; }
    // close to the wall the camera comes nearer to him instead of going into the rock or popping up on top of it. It looks a moment ahead, so it is already
    // on its way when the rock gets there. 1: all the way out where it wants to be
    float roomFor(vec3 from, vec3 off, float m) const { 
        for (float d = 0.2f; d < 1.0001f; d += 0.04f) { vec3 q = from + off * d; if (q.y >= world.ground(q.x, q.z) + m) continue; float a = d - 0.04f, b = d; for (int i = 0; i < 5; i++) { float c = (a + b) * 0.5f; q = from + off * c; if (q.y < world.ground(q.x, q.z) + m) b = c; else a = c; } return tmax(a, 0.2f); }
        return 1; }
    vec3 offTheWall(vec3 off, float m, float dt) {
        if (ph != P_FREE || jumpT > 6) { swPull = 1; swPullV = 0; return off; } float to = 1, now1 = roomFor(pos, off, m); for (int i = 0; i < 7; i++) { float s = i * 0.09f; to = tmin(to, roomFor(pos + vel * s + V(0, -4.9f * s * s, 0), off, m)); }
        const float w = swPull > now1 ? 24.0f : to < swPull ? 12.0f : 3.5f; swPullV += (w * w * (to - swPull) - 2 * w * swPullV) * dt; swPull = clampf(swPull + swPullV * dt, 0.2f, 1); float hard = roomFor(pos, off, 0.08f); if (swPull > hard) { swPull = hard; swPullV = tmin(swPullV, 0.0f); } return off * swPull; }
    void camera(float dt) {
        vec3 h = dirFrom(yaw, 0), up = V(0, 1, 0); vec3 want, look; float spd = len(vel); float fovT = 0.75f;
        if (spyOn) { camPos = spyC; setBasis(norm(spyAt - spyC)); ty = spyMan ? 0.36f : 0.6f; tx = ty * W / (float)H; return; }
        if (ph == P_TITLE) {
            float a = sinf(now * 0.09f + 0.6f); vec3 c = world.out * (1050 - world.edgeA) + world.side * (a * 620); c.y = world.topY - 770; camPos = c; vec3 at = world.at(260, 0); vec3 f = norm(V(at.x, world.topY - 700, at.z) - c);      // drifting past the wall
            setBasis(f); tx = 0.72f * W / (float)H; ty = 0.72f; return;
        }
        if (ph == P_LEDGE) { edgeCamera(dt); return; }
        if (ph == P_FREE) {   // mounted behind his back, so it rolls and pitches with him: looking almost straight down in the box, out ahead in a track
            float fast = rushing();      // the faster he is, the wider the lens, the closer he comes and the stiffer it follows how he lies
            // in the middle of a trick it stays behind him, level and on his heading, and lets him turn in front of it. On his back it looks down at his front
            vec3 tF = body.F, tU = body.U, r0 = V(cosf(body.course), 0, sinf(body.course)); bool loose1 = tk.on || body.small1() > 0.15f; if (loose1) { tF = dirFrom(body.course, -0.34f); tU = cross(r0, tF); } else if (backOn) tU = -tU; vec3 tR = cross(tF, tU);
            vec3 rideR = cross(rideF, rideU), e = cross(rideF, tF) + cross(rideU, tU) + cross(rideR, tR); float l = len(e);
            if (l > 1e-5f) { float a = atan2f(l, dot(rideF, tF) + dot(rideU, tU) + dot(rideR, tR) - 1) * (1 - expf(-lerpf(8, 20, fast) * smooth(0, 1.0f, jumpT) * dt)), ca = cosf(a), sa = sinf(a); e = e * (1 / l);
                rideF = norm(Body::turned(rideF, e, ca, sa)); rideU = Body::turned(rideU, e, ca, sa); rideU = norm(rideU - rideF * dot(rideU, rideF)); }
            float down = clampf(atan2f(-vel.y, tmax(dot(vel, h), 0.0f)), 0.55f, 1.17f), nose = asinf(clampf(rideF.y, -1, 1));
            down = lerpf(down, lerpf(0.12f, 0, fast), loose1 ? 0.75f : tmax(body.ease(), body.onBack() * 0.8f));      // in a track it looks along his body, a little under his nose while he is slow, right along it at full speed
            tvLift = 0; trackView = damp(trackView, tk.on ? 0 : trackingFast() * tvOn, 3, dt); down += tvTilt * trackView;
            rideDown = damp(rideDown, clampf(down, 0.0f, tmax(1.53f + nose, 0.0f)), lerpf(6, 11, fast), dt);      // with his nose far down it looks along him instead of under him
            float c = cosf(rideDown), s = sinf(rideDown); vec3 f = rideF * c - rideU * s, u = rideF * s + rideU * c;
            if (jumpT < 0.1f) tvRush = tvLow = 0; lensTick(dt); fovT = tmin(lerpf(0.72f, 0.80f, fast) + lensFor(tvRush, tvLow) + 0.10f * kick + 0.12f * body.swoop, 1.36f); float back = lerpf(3.2f, 1.6f, fast), over = 0.95f, lo = 0.2f, hi = 1.6f;
            for (int i = 0; i < 12; i++) { over = (lo + hi) * 0.5f; if (feetAt(over, back, rideDown, ty) < 0.93f) lo = over; else hi = over; }      // as high over him as puts his feet just inside the bottom of the picture
            over = lerpf(0.95f, over, fast);
            if (trackView > 0.001f) {   // how high and how far off puts his helmet where it should be, at the size he should have
                float b1 = 1.6f, o1 = 1; for (int k = 0; k < 6; k++) { lo = 0.2f; hi = 4; for (int i = 0; i < 12; i++) { o1 = (lo + hi) * 0.5f; if (headAt(o1, b1, rideDown, ty) < tvHead) lo = o1; else hi = o1; } b1 = tvSize / ty; }
                tvLift = tmax(0.0f, atan2f(o1, b1) + rideDown - 0.60f) * trackView; back = lerpf(back, b1, trackView); over = lerpf(over, o1, trackView); }
            want = f * -back + u * over; look = want + f * 20; camUp = u; }
        else if (ph == P_CANOPY) { float ok = smooth(0, 1, open); want = mix(-h * 9 + up * 8, -h * 15 + up * 9, ok); look = mix(h * 3 - up * 15, h * 28 - up * 10, ok); }
        else if (ph == P_TUMBLE) {   // stays behind and above him while he goes down, and doesn't turn with him
            vec3 d = tumble.dir; if (len2d(d) < 0.35f) d = norm(d + world.out * 0.5f); want = d * -3.7f + up * 1.7f; for (float q = 1; q > 0.35f; q -= 0.08f) { vec3 e = pos + want * q; if (!world.hitTree(e, 0.4f) || q < 0.45f) { want = want * q; break; } } look = d * 2.5f; }
        else if (splat.on) { want = splat.view(); look = splat.N * 0.2f; }
        else { float a = phT * 0.25f + yaw + 2.4f; want = V(cosf(a) * 11, 4.5f, sinf(a) * 11); look = V(0, 1, 0); }
        if (ph != P_FREE) camUp = norm(camUp + (up + cR * 0.02f - camUp) * (1 - expf(-4 * dt)));      // swings upright under the canopy
        float k = 1 - expf(-9 * dt), ko = ph == P_FREE ? 1 - expf(-lerpf(9, 60, smooth(0.3f, 1.5f, jumpT)) * dt) : k; camOff = camOff + (want - camOff) * ko; lookOff = lookOff + (look - lookOff) * ko;
        vec3 sh = V(0, 0, 0); shake = tmax(0.0f, shake - dt); float sk = shake * 0.4f + (ph == P_FREE ? smooth(55, 90, -vel.y) * 0.06f : 0);
        if (sk > 0) sh = V(sinf(now * 61) * sk, sinf(now * 47 + 1) * sk, sinf(now * 53 + 2) * sk);
        // the air never lets the camera sit still, however well he flies: a small rattle that grows with his airspeed and comes in gusts
        float buf = ph == P_FREE ? smooth(12, 65, len(body.air)) * (0.7f + 0.3f * sinf(now * 1.9f) * sinf(now * 3.1f + 1)) : 0; auto rattle = [&](float f, float p) { return 0.6f * sinf(now * f + p) + 0.4f * sinf(now * f * 1.73f + p * 2); };
        vec3 jolt = cR * (rattle(43, 0) * 0.0065f * buf) + cU * (rattle(51, 2) * 0.0085f * buf); sh = sh + cR * (rattle(37, 4) * 0.022f * buf) + cU * (rattle(46, 1) * 0.03f * buf);
        if (kick > 0) sh = sh - cR * (kickSide * 0.38f * kick * kick * cosf((1 - kick) * 9)); vec3 off = camOff, see = norm(lookOff - camOff), top = camUp; float in = 1;
        if (ph == P_FREE && swIn < 1) { swing(want, look, off, see, top); in = swIn; }
        off = offTheWall(off, 0.4f, dt); camPos = pos + off + sh; float gc = world.ground(camPos.x, camPos.z) + lerpf(0.3f, 1.5f, in); if (ph == P_FREE && jumpT < 6) gc = tmin(gc, tmax(pos.y - 1, camPos.y)); if (camPos.y < gc) camPos.y = gc;
        setBasis(norm(see + jolt), top + cR * (rattle(33, 3) * 0.006f * buf)); ty = ty + (fovT - ty) * k; tx = ty * W / (float)H;
    }
    void setBasis(vec3 f, vec3 u = V(0, 1, 0)) { cF = f; vec3 r = cross(f, u); if (len(r) < 0.05f) r = cR - f * dot(cR, f); cR = norm(r); cU = cross(cR, f); }

    // the little window changes to the camera on his helmet when it gets close: right over the ground, and shortly before he goes through something tight. A burst of snow covers the change
    struct Fpv { bool on = false, show = false; float t = 9, keep = 0, tv = 0; vec3 F = { 0, 0, 0 }, U = { 0, 0, 0 }; } fpv; static constexpr float FISH = 1.22f, FISH_TX = 3.135f, FISH_TY = 2.0f;
    bool tightAhead() const {
        const float s = len(vel); if (s < 22) return false; const vec3 d = vel * (1 / s), r = V(cosf(yaw), 0, sinf(yaw)); for (const Find& f : world.finds) { if (f.kind < FK_CANYON) continue; vec3 to = f.p - pos; float z = dot(to, d); if (z > -0.4f * s && z < 2.0f * s && len(to - d * z) < 40) return true; }
        for (float t = 0.2f; t < 1.7f; t += 0.3f) { vec3 q = pos + vel * t; int shut = 0; for (int k = -1; k <= 1; k += 2) { vec3 e = q + r * (k * 15.0f); shut += world.ground(e.x, e.z) > q.y + 1 || world.hitTree(q + r * (k * 8.0f), 4.5f); } if (shut == 2) return true; } return false; }
    void fpvTick(float dt) {
        fpv.t += dt; const bool can = ph == P_FREE && jumpT > 4; bool want = false; if (can && (fpv.on || !droneWild())) { vec3 q = pos + vel * 0.8f; want = tmin(agl(), q.y - world.ground(q.x, q.z)) < (fpv.on ? 46.0f : 28.0f) || tightAhead(); } fpv.keep = want ? 1.0f : fpv.keep - dt;
        const bool go = can && (want || fpv.keep > 0); if (go != fpv.on && (!can || fpv.t > (fpv.on ? 2.2f : 1.4f))) { fpv.on = go; fpv.t = 0; } fpv.show = fpv.t > 0.10f ? fpv.on : !fpv.on; fpv.tv = 1 - smooth(0.16f, 0.36f, fpv.t);
        vec3 u = body.U, f = body.F; if (len(fpv.F) < 0.5f || !fpv.show) { fpv.F = f; fpv.U = u; } float k = 1 - expf(-16 * dt); fpv.F = norm(fpv.F + (f - fpv.F) * k); fpv.U = fpv.U + (u - fpv.U) * k; }
    // it sits on an arm that sticks out of his helmet, in front of his face and a little under it, and looks back at him: his face, the rest of him behind it and the mountain he came down
    void fpvEye(FrameDesc& fd, vec3& eye, vec3& top) const {
        vec3 F = norm(fpv.F), U = norm(fpv.U - F * dot(fpv.U, F)); eye = pos + F * HELM_OUT - U * HELM_UNDER; eye.y = tmax(eye.y, world.ground(eye.x, eye.z) + 0.35f); vec3 f = norm(pos + F * HELM_AT + U * HELM_UP - eye), up = body.onBack() > 0.5f ? -U : U, r = cross(f, up); if (len(r) < 0.05f) r = -body.R; r = norm(r - f * dot(r, f));
        top = cross(r, f); fd.pcam = eye; fd.pf = f; fd.pr = r; fd.pu = top; fd.fish = FISH; fd.ptx = FISH_TX; fd.pty = FISH_TY; }
    static constexpr float HELM_OUT = 1.05f, HELM_UNDER = 0.42f, HELM_AT = 0.20f, HELM_UP = 0.07f, HELM_NEAR = 3.5f;      // NEAR: his picture is flat, so his face is brought this much closer to the lens around the middle of the view
    SprHold holdCam, holdDrone, holdHelm;      // the view of him each of the two cameras is showing
    // the light on his picture: the sun's color and the sky's, and less color where it is cold. On the mountains with seasons it comes back as he falls out of the snow
    void lightHim(FrameDesc& fd, const Level& l) const {
        if (viewOn) { fd.him = V(1, 1, 1); fd.himSat = 1; return; } static const float SAT[5] = { 1.0f, 1.0f, 0.90f, 0.55f, 0.85f }; float sat = SAT[l.theme]; vec3 c = l.sunCol * 0.55f + l.skyHor * l.amb, t = V(1, 1, 1) + (c * (1 / 0.86f) - V(1, 1, 1)) * 0.65f;
        if (l.theme == T_FARM && world.tall) { const float d = world.topY - pos.y, snow = 1 - smooth(1000, 2000, d), wood = smooth(1300, 2000, d) * (1 - smooth(2500, 3100, d)); sat = lerpf(lerpf(1, 0.90f, wood), 0.58f, snow); t = V(t.x * lerpf(1, 0.92f, snow), t.y * lerpf(1, 0.96f, snow), t.z * lerpf(1, 1.06f, snow)); }
        if (l.snow) sat = 0.45f; if (set.night) sat *= 0.62f; fd.him = V(clampf(t.x, 0.2f, 1.15f), clampf(t.y, 0.2f, 1.15f), clampf(t.z, 0.2f, 1.15f)); fd.himSat = sat; }
    void render(FrameDesc& fd, float dt) {
        W = R->W; H = R->H; if (viewOn) viewerCamera(); else camera(dt);
        const Level& lvl = L(); fd.time = now; fd.cam = camPos; fd.r = cR; fd.u = cU; fd.f = cF; fd.tx = tx; fd.ty = ty;
        fd.fogCol = lvl.fog; fd.fogStart = lvl.fogStart; fd.fogEnd = lvl.fogEnd; fd.skyTop = lvl.skyTop; fd.skyHor = lvl.skyHor; fd.sun = lvl.sun; fd.sunCol = lvl.sunCol; fd.amb = lvl.amb; fd.night = lvl.night; fd.mist = lvl.mist; fd.mistY = world.targetY; fd.mistH = lvl.mistH > 0 ? lvl.mistH : 1;
        fd.cloudAlt = lvl.cloudAlt; fd.cloudCover = lvl.cloudCover; fd.suit = set.suit && !viewOn ? 1.0f : 0.0f; fd.dark = set.night ? 1.0f : 0.0f; lightHim(fd, lvl); fd.snap = set.wobble; fd.dither = set.dither;
        if (lvl.clouds) { float dd = fabsf(camPos.y - (lvl.cloudAlt + 14)); float in = 1 - smooth(14, 60, dd); if (in > 0) { fd.fogCol = mix(fd.fogCol, lvl.cloudCol * 0.92f, in); fd.fogStart = lerpf(fd.fogStart, 0, in); fd.fogEnd = lerpf(fd.fogEnd, 160, in); } }
        fd.dyn.clear(); fd.spr.clear(); fd.spr2.clear(); fd.pip = false; fd.fish = fd.tv = 0; fd.ui.clear(); fd.txt.clear(); Mesh M = { &fd.dyn }; fd.shDark = 0;
        if (viewOn) { drawSmokeAndSock(M); vIdx = drawDiverSprite(fd.spr, viewerSpot(), V(0, 0, 1), V(0, 1, 0), sprInOrder(vSlot()), camPos, cU, SPR_PX / SPR_SIZE * vZoom, vUse); Ui vu = { &fd.ui, W, H, &fd.txt, R->scale, set.type }; viewerHud(vu); return; }
        drawRings(M); drawSmokeAndSock(M); if (lvl.snow) drawSnow(M, dt); if (spyOn && !spyMan) return; holdCam.now = holdDrone.now = holdHelm.now = now;
        castShadow(fd, dt);
        if (ph != P_TITLE) {
            bool landed = ph == P_LANDED || ph == P_RESULTS;
            auto card = [&](std::vector<Vtx>& out, vec3 eye, vec3 u, float px, SprHold& hold) { const size_t n0 = out.size(); if (splat.on && landed) { splat.card(out, eye, u, px); return; } px /= tmax(len(eye - pos), 1.0f);
                if (onSprite()) drawDiverSprite(out, pos + V(0, ph == P_CANOPY ? 1.1f * smooth(0.3f, 1.1f, phT) : 0.0f, 0), body.F, body.U, divePic(), eye, u, px, 0, tvLift * clampf(dot(norm(eye - pos), body.U) * 3, -1, 1), &hold);      // on his back the camera looks at his front, so there it goes the other way
                else if (ph == P_LEDGE) { int n = (int)(exPose + 0.5f); vec3 F, U, c = sprStand(n, toes(), dirFrom(yaw, 0), F, U); drawDiverSprite(out, c, F, U, SPR_MOVE + n, eye, u, px, 0, 0, &hold); }      // on the edge he stands on his feet
                if (ph == P_TUMBLE) Tumble::clear(out, n0, eye, pos, agl()); };
            if (ph != P_FREE) tvLift = 0; card(fd.spr, camPos, cU, H / (2 * ty), holdCam); tvLift = 0;
            if (ph != P_RESULTS) {   // the drone and its window. On the edge and early under the canopy it sits higher, over the lines of text
                drone.tick(world, ph == P_LEDGE ? 0 : ph == P_FREE || ph == P_TUMBLE ? 1 : ph == P_CANOPY ? 2 : 3, pos, vel, ph == P_FREE && droneWild() ? body.course : yaw, body.pitch, jumpT, menu == MN_NONE ? dt : 0, ph == P_FREE && droneWild(), ph == P_TUMBLE || (ph == P_LANDED && splat.on), camPos);
                pipUp = damp(pipUp, ph == P_LEDGE || (ph == P_FREE && jumpT < 6) || (ph == P_CANOPY && phT < 6) ? 1.0f : 0.0f, 5, dt); fd.pip = set.drone; fd.pw = 116; fd.ph = 74; fd.px = 8; fd.py = (int)floorf(H - 82 - 44 * pipUp + 0.5f);
                fd.pcam = drone.eye; fd.pr = drone.R; fd.pu = drone.U; fd.pf = drone.F; fd.pty = drone.fov; fd.ptx = drone.fov * fd.pw / fd.ph; card(fd.spr2, drone.eye, drone.U, fd.ph / (2 * drone.fov), holdDrone); fpvTick(menu == MN_NONE ? dt : 0); fd.tv = fpv.tv; if (fpv.show) { vec3 eye, top; fpvEye(fd, eye, top); fd.spr2.clear(); const size_t n0 = fd.spr2.size(); card(fd.spr2, eye, top, HELM_NEAR * Renderer::LH / (2 * FISH_TY), holdHelm); const vec3 face = eye + fd.pf * dot(pos - eye, fd.pf); for (size_t i = n0; i < fd.spr2.size(); i++) { Vtx& v = fd.spr2[i]; const vec3 p = face + (V(v.x, v.y, v.z) - face) * HELM_NEAR; v.x = p.x; v.y = p.y; v.z = p.z; } } }
            if (ph == P_TUMBLE) tumble.draw(M); else if (ph != P_FREE && ph != P_LEDGE) { if (splat.on && landed) splat.draw(M, world); else if (!onSprite()) drawDiver(M, landed && crashed); if (ph == P_CANOPY) drawCanopy(M, false); else if (landed && !splashed && !neverPulled) drawCanopy(M, true); }
            fd.pipDyn = fd.dyn.size(); if (fd.pip && len(drone.eye - camPos) > 1.2f && ((ph != P_TUMBLE && ph != P_LANDED) || len(drone.eye - pos) > 2.2f)) drone.model(M, now);
            if (ph == P_FREE) { float sp = -vel.y; if (sp > 30) for (const vec3& s : streaks) { vec3 e = s + vel * 0.045f; vec3 sd = norm(cross(e - s, cF)) * 0.04f; M.quad(s - sd, s + sd, e + sd, e - sd, V(0.95f, 0.97f, 1) * (set.night ? 0.45f : 1.0f), M_FLAT | M_UNLIT); } }
        }
        Ui ui = { &fd.ui, W, H, &fd.txt, R->scale, set.type }; if (fd.pip) droneFrame(ui, fd); hud(ui);
    }

    // ------------------------------------------------------------------ HUD
    void droneFrame(Ui& ui, const FrameDesc& fd) {   // the drone's window: a viewfinder around the second picture
        float x = (float)fd.px, y = (float)fd.py, w = (float)fd.pw, h = (float)fd.ph; Col o = C4(0.95f, 0.62f, 0.15f, 0.95f), ink = C4(0.02f, 0.03f, 0.07f, 0.8f), white = C4(0.95f, 0.95f, 0.9f, 0.8f); ui.frame(x - 2, y - 2, w + 4, h + 4, o); ui.frame(x - 1, y - 1, w + 2, h + 2, ink);
        for (int sx = 0; sx < 2; sx++) for (int sy = 0; sy < 2; sy++) { float cx = sx ? x + w - 4 : x + 3, cy = sy ? y + h - 4 : y + 3; ui.rect(sx ? cx - 5 : cx, cy, 6, 1, white); ui.rect(cx, sy ? cy - 5 : cy, 1, 6, white); }
        if (fmodf(now, 1.0f) < 0.6f) ui.disc(x + 10, y + 10, 2.5f, C4(1, 0.2f, 0.15f), 10); ui.text(x + 16, y + 7, fd.fish > 0 ? "HELMET" : "DRONE", 1, white); ui.textf(x + w - 7, y + h - 14, 1, white, 2, "%d M", fd.fish > 0 ? (int)tmax(agl(), 0.0f) : (int)(drone.close + 0.5f));
    }
    bool offScreen(vec3 p) const { float x, y; return !project(p, x, y) || x < 4 || x > W - 4 || y < 4 || y > H - 4; }
    void edgeMark(Ui& ui, vec3 p, Col c, const char* label) {   // under the canopy, something he has to turn around for: an arrow at the side it is on
        bool right = dot(p - camPos, cR) > 0; float x = right ? W - 10.0f : 10.0f, y = 104, d = right ? 1.0f : -1.0f; ui.tri(x + d * 5, y, x - d * 3, y - 6, x - d * 3, y + 6, c); ui.text(x - d * 8, y - 3, label, 1, c, right ? 2 : 0); }
    void marker(Ui& ui, vec3 p, Col c, const char* label) {
        float x, y; if (!project(p, x, y)) return; if (x < -10 || x > W + 10 || y < -10 || y > H + 10) return;
        float s = 6; ui.line(x - s, y - s, x - s + 3, y - s, 1, c); ui.line(x - s, y - s, x - s, y - s + 3, 1, c); ui.line(x + s, y - s, x + s - 3, y - s, 1, c); ui.line(x + s, y - s, x + s, y - s + 3, 1, c);
        ui.line(x - s, y + s, x - s + 3, y + s, 1, c); ui.line(x - s, y + s, x - s, y + s - 3, 1, c); ui.line(x + s, y + s, x + s - 3, y + s, 1, c); ui.line(x + s, y + s, x + s, y + s - 3, 1, c);
        if (label) ui.text(x, y + s + 3, label, 1, c, 1);
    }
    void physHud(Ui& ui) {   // F3: what the air is doing to him
        const Body& b = body; Col c = C4(0.85f, 0.9f, 0.95f), o = C4(1, 0.65f, 0.15f); float y = 54; y += 5; const float D = 180 / PI;
        auto row = [&](const char* n, Col k, const char* f, auto... v) { ui.text(12, y, n, 1, k); ui.textf(128, y, 1, c, 2, f, v...); y += 10; };
        row("ACROSS", o, "%.1f M/S", len2d(vel)); row("DOWN", o, "%.1f M/S", -vel.y); row("AIRSPEED", o, "%.1f M/S", len(b.air)); row("TERMINAL", o, "%.1f M/S", b.terminal);
        row("CONTROL", o, "%d%%", (int)(b.control * 100 + 0.5f)); row("TWIST", C4(1, 0.4f, 0.35f), "%d NM", (int)len(b.torque)); row("P/R/Y", o, "%d/%d/%d", (int)(b.pitch * D), (int)(b.roll * D), (int)(b.yaw * D));
        { float hh = b.was[0] > 0 ? b.was[0] : phys.inertia_pitch; row("SPIN", o, "%.1f RAD/S", len(b.w)); row("SIZE", o, "%d%%", (int)(hh / phys.inertia_pitch * 100 + 0.5f)); }
        row("DRAG", C4(1, 0.4f, 0.35f), "%d N", (int)len(b.drag)); row("TRACK FORCE", C4(0.45f, 1, 0.5f), "%d N", (int)len(b.lift)); vec3 w = vel - b.air; row("WIND", C4(0.5f, 0.8f, 1), "%.1f %.1f %.1f", w.x, w.y, w.z);
        float x0, y0, x1, y1; if (!project(pos, x0, y0)) return; const vec3 a[3] = { b.drag * 0.002f, b.lift * 0.002f, vel * 0.03f }; const Col k[3] = { C4(1, 0.4f, 0.35f), C4(0.45f, 1, 0.5f), C4(1, 1, 1) };
        for (int i = 0; i < 3; i++) if (project(pos + a[i], x1, y1)) { ui.line(x0, y0, x1, y1, 1, k[i]); ui.rect(floorf(x1) - 1, floorf(y1) - 1, 3, 3, k[i]); }
    }
    void sideHud(Ui& ui) {   // the other ways: smaller, with an arrow to the side they go. Blue ones make it to the bottom, orange ones are clear for now but may be too flat for him further down. Turn toward one and it becomes the main one
        const float D = 180 / PI, k = 1.7f; float cx = floorf(W * 0.5f), cy = floorf(H * 0.5f), mx = clampf(showYaw * D * k, -74, 74), my = clampf(-showPitch * D * k, -44, 44);
        for (int s = 0; s < 2; s++) { const Side& d = sides[s]; if (d.show < 0.15f) continue; float dx = wrapAngle(d.softYaw - body.yaw - body.aimYaw) * D * k, dy = -(d.softPitch - phys.track_pitch * PI / 180 - body.aimPitch) * D * k, sg = s ? 1.0f : -1.0f;
            dx = clampf(dx, -96, 96); dy = clampf(dy, -44, 44); if ((dx - mx) * sg < 17) dx = mx + sg * 17;      // never on top of the main one
            float x = floorf(cx + dx), y = floorf(cy + dy), r = 4; for (int pass = 0; pass < 2; pass++) { Col c = pass ? d.sure ? C4(0.45f, 0.85f, 1, d.show) : C4(1, 0.5f, 0.15f, d.show) : C4(0.02f, 0.03f, 0.07f, 0.75f * d.show); float t = pass ? 1.0f : 3.0f, e = x + sg * 8;
                ui.line(x - r, y, x, y - r, t, c); ui.line(x, y - r, x + r, y, t, c); ui.line(x + r, y, x, y + r, t, c); ui.line(x, y + r, x - r, y, t, c); ui.line(e, y - 3, e + sg * 3, y, t, c); ui.line(e + sg * 3, y, e, y + 3, t, c); } }
    }
    void guideHud(Ui& ui) {   // the cross is where he points, the diamond where he should: bring the diamond onto the cross
        if (guideOn < 0.3f) return; sideHud(ui); const float D = 180 / PI; float cx = floorf(W * 0.5f), cy = floorf(H * 0.5f), k = 1.7f, dx = showYaw * D * k, dy = -showPitch * D * k, far1 = tmax(fabsf(dx) / 74, fabsf(dy) / 44); bool edge = far1 > 1; if (edge) { dx /= far1; dy /= far1; }
        int yw = (int)floorf(fabsf(showYaw) * D + 0.5f), pt = (int)floorf(fabsf(showPitch) * D + 0.5f); bool good = yw <= 4 && pt <= 4; Col white = C4(1, 1, 1, 0.9f), c = good ? C4(0.4f, 1, 0.5f) : edge ? C4(1, 0.4f, 0.3f) : C4(1, 0.75f, 0.2f), ink = C4(0.02f, 0.03f, 0.07f, 0.75f);
        float x = floorf(cx + dx), y = floorf(cy + dy), r = 6;
        for (int s = -1; s <= 1; s += 2) { ui.rect(s < 0 ? cx - 13 : cx + 5, cy - 1, 9, 3, ink); ui.rect(s < 0 ? cx - 12 : cx + 6, cy, 7, 1, white); } ui.rect(cx - 1, cy - 1, 3, 3, ink); ui.rect(cx, cy, 1, 1, white);
        float l = sqrtf(dx * dx + dy * dy); if (l > 12) { float ux = dx / l, uy = dy / l; ui.line(cx + ux * 5, cy + uy * 5, x - ux * 8, y - uy * 8, 3, ink); ui.line(cx + ux * 5, cy + uy * 5, x - ux * 8, y - uy * 8, 1, c); }
        for (int pass = 0; pass < 2; pass++) { float t = pass ? 1.0f : 3.0f; Col q = pass ? c : ink; ui.line(x - r, y, x, y - r, t, q); ui.line(x, y - r, x + r, y, t, q); ui.line(x + r, y, x, y + r, t, q); ui.line(x, y + r, x - r, y, t, q); }
        float tx0 = dx > 0 ? x + 11 : x - 11; int side = dx > 0 ? 0 : 2; bool both = yw > 4 && pt > 4;      // how many degrees are missing, on the outside of the diamond
        if (yw > 4) ui.textf(tx0, y - (both ? 8 : 3), 1, c, side, dx > 0 ? "RIGHT %d" : "LEFT %d", yw); if (pt > 4) ui.textf(tx0, y + (both ? 2 : -3), 1, c, side, showPitch > 0 ? "UP %d" : "DOWN %d", pt);
    }
    void exitHud(Ui& ui) {   // the circle, the target near its middle, and the two lines. It stays a moment after the jump, to see what went wrong
        float a = ph == P_LEDGE ? 1 : 1 - smooth(1.2f, 1.8f, jumpT); if (a <= 0) return; const float r = 38, cx = W - 55.0f, cy = 145; auto k = [&](float x, float y, float z, float q) { return C4(x, y, z, q * a); };
        Col ink = k(0.02f, 0.03f, 0.07f, 0.8f), white = k(0.95f, 0.95f, 0.9f, 1), orange = k(1, 0.65f, 0.15f, 1), green = k(0.35f, 1, 0.45f, 1);
        ui.rect(cx - r - 10, cy - r - 10, 2 * r + 21, 2 * r + 21, k(0.02f, 0.03f, 0.07f, 0.5f)); ui.frame(cx - r - 10, cy - r - 10, 2 * r + 21, 2 * r + 21, k(0.95f, 0.62f, 0.15f, 0.9f)); ui.disc(cx, cy, r, k(0.05f, 0.09f, 0.17f, 0.75f), 36); ui.ringO(cx, cy, r, 1, k(0.8f, 0.85f, 0.95f, 0.9f), 36);
        ui.rect(cx - r, cy, 2 * r, 1, k(0.6f, 0.7f, 0.85f, 0.25f)); ui.rect(cx, cy - r, 1, 2 * r, k(0.6f, 0.7f, 0.85f, 0.25f));
        float gx = floorf(cx + tgX * r + 0.5f), gy = floorf(cy - tgY * r + 0.5f); ui.disc(gx, gy, EX_CLEAN * r, k(1, 0.75f, 0.2f, 0.25f), 24); ui.ringO(gx, gy, EX_CLEAN * r, 1, k(1, 0.75f, 0.2f, 0.8f), 24); ui.disc(gx, gy, EX_PERFECT * r, k(0.35f, 1, 0.45f, 0.75f), 16);
        if (!exS) return;
        auto in1 = [](float v) { return clampf(v, -EX_REACH, EX_REACH); };      // a stopped line stays where it is next to the target and moves with it
        float lx = floorf(cx + (exS > 1 || exSet ? in1(tgX + exX) : exLine) * r + 0.5f), ly = floorf(cy - (exS == 2 ? exLine : in1(tgY + exY)) * r + 0.5f), e = r + 8;
        ui.rect(lx - 1, cy - e, 3, 2 * e + 1, ink); ui.rect(lx, cy - e, 1, 2 * e + 1, exS > 1 || exSet ? orange : white);
        if (exS > 1) { ui.rect(cx - e, ly - 1, 2 * e + 1, 3, ink); ui.rect(cx - e, ly, 2 * e + 1, 1, exS > 2 ? orange : white); }
        if (exS > 2) { float d = exMiss; Col c = d < EX_PERFECT ? green : d < EX_CLEAN ? orange : k(1, 0.35f, 0.3f, 1); ui.rect(lx - 3, ly - 3, 7, 7, ink); ui.rect(lx - 2, ly - 2, 5, 5, c); }
    }
    void hud(Ui& ui) {
        if (ph == P_TITLE) { titleHud(ui); return; }
        if (menu == MN_PAUSE || menu == MN_SETTINGS || menu == MN_OPT || menu == MN_TEXT) {   // a menu stands alone, the numbers would run into it
            ui.rect(0, 0, (float)W, (float)H, C4(0, 0, 0.05f, 0.45f)); if (menu == MN_SETTINGS) { settingsHud(ui); return; } if (menu == MN_OPT) { optionsHud(ui); return; } if (menu == MN_TEXT) { textHud(ui); return; }
            const char* it[4] = { "RESUME", "RESTART JUMP", "SETTINGS", "LEVEL OVERVIEW" }; menuList(ui, "PAUSED", it, 4, pauseSel); return; }
        Col orange = C4(1, 0.65f, 0.15f), white = C4(0.95f, 0.95f, 0.9f), cyan = C4(0.4f, 0.95f, 1);
        if (ph == P_LEDGE) {
            const float ey = set.hints ? 30.0f : 20.0f; ui.textf(W * 0.5f, 8, 1, orange, 1, "%s   %d M", L().name, (int)world.D_FOOT); if (exS != 0 || set.hints) ui.text(W * 0.5f, 19, exS == 0 ? "CLICK TO JUMP" : "3, 2, 1, SEE YA!", 1, (int)(now * 3) & 1 ? C4(0.4f, 1, 0.5f) : white, 1);
            if (exS == 0) { const Col off = C4(0.62f, 0.66f, 0.72f), on = C4(0.4f, 1, 0.5f); const char *a = set.hints ? "1 SLICK" : "SLICK", *b = set.hints ? "2 TRACKING SUIT" : "TRACKING SUIT"; float gap = 18, wa = (float)ui.textW(a, 1), wb = (float)ui.textW(b, 1), x = floorf(W * 0.5f - (wa + gap + wb) * 0.5f);      // what he wears. The line below it says what that means
                ui.text(x, ey, a, 1, set.suit ? off : on); ui.text(x + wa + gap, ey, b, 1, set.suit ? on : off); ui.text(W * 0.5f, ey + 11, set.suit ? "GLIDES FARTHER, FALLS SLOWER, TURNS AND DIVES SLOWER" : "FAST, STEEP AND QUICK TO TURN", 1, white, 1); }
            if (exS == 0) { int gw = 0; for (int i = 0; i < goalCount(lv); i++) { char s[48]; goalText(s, sizeof s, lv, i, foundCount(lv)); gw = tmax(gw, ui.textW(s, 1) + 12); } goalList(ui, lv, floorf((W - gw) * 0.5f), ey + 25, 10); }
            if (set.hints) { ui.text(W * 0.5f, H - 58, "W OR S AS YOU JUMP: FLIP. SHIFT AND S: GAINER. SHIFT AND A OR D: STANDING TWIST", 1, white, 1); ui.text(W * 0.5f, H - 46, "MOUSE: LOOK AROUND   A/D: TURN TO THE PATH YOU WANT", 1, white, 1); ui.text(W * 0.5f, H - 34, "AS HE JUMPS TWO LINES SHOOT PAST. CLICK EACH ONE ON THE GREEN", 1, orange, 1); ui.text(W * 0.5f, H - 22, "AFTER THAT A CLICK STARTS AND STOPS THE TRACK", 1, white, 1); } exitHud(ui);
        }
        if (ph == P_FREE || ph == P_CANOPY || ph == P_LANDED || ph == P_TUMBLE) {
            if (ph == P_FREE) { if (pu.on) pullHud(ui); else exitHud(ui); }
            // score block
            ui.textf(12, 11, 2, orange, 0, "%d", score);
            if (ph == P_FREE) ui.textf(12, 30, 1, ringsHit ? C4(1, 0.85f, 0.2f) : white, 0, "RINGS %d/%d", foundNow(), nFree), ui.textf(12, 41, 1, closeNow > 0.3f ? cyan : white, 0, "CLOSE %.1f S", closeT), streak > 1 ? ui.textf(104, 52, 1, cyan, 2, "STREAK x%.1f", streakMult()) : (void)0;
            else if (ph != P_FREE && !L().gates) ui.textf(12, 30, 1, white, 0, "TARGET %d M", (int)len2d(pos - world.padFor(pos)));
            else ui.textf(12, 30, 1, white, 0, "GATES %d/%d", gatesHit, L().gates);
            // altimeter
            float al = alt(); bool low = ph == P_FREE && !onCourse(); Col ac = low ? ((int)(now * 4) & 1 ? C4(1, 0.25f, 0.2f) : white) : white;
            if (ph == P_FREE) { float g = agl(); ui.text(W - 114, 62, "GLIDE", 1, orange); ui.textf(W - 12, 62, 1, white, 2, "%.2f", len2d(vel) / tmax(-vel.y, 1.0f)); ui.text(W - 114, 73, "GROUND", 1, orange); ui.textf(W - 12, 73, 1, g < CLOSE ? cyan : white, 2, "%d M", (int)g);
                if (closeNow > 0.3f) ui.textf(W * 0.5f, 22, 1, cyan, 1, "CLOSE +%d", closePts); ui.text(W - 114, 51, "ACROSS", 1, orange); ui.textf(W - 12, 51, 1, white, 2, "%d KM/H", (int)(len2d(vel) * 3.6f)); }
            ui.text(W - 114, 11, "ALT", 1, orange); ui.textf(W - 12, 11, 2, ac, 2, "%d", (int)tmax(0.0f, al)); ui.text(W - 12, 27, "M", 1, orange, 2);
            if (ph == P_FREE) { float kmh = -vel.y * 3.6f; bool fast = -vel.y > OPEN_LIMIT; ui.text(W - 114, 40, "FALL", 1, orange); ui.textf(W - 12, 40, 1, fast ? C4(1, 0.35f, 0.25f) : C4(0.5f, 1, 0.55f), 2, "%d KM/H", (int)kmh); }
            else { ui.text(W - 114, 40, "SINK", 1, orange); ui.textf(W - 12, 40, 1, white, 2, "%.1f M/S", tmax(0.0f, -vel.y) + 0.0f); }
            // timer
            ui.textf(W * 0.5f, 8, 1, white, 1, "%d:%02d", (int)jumpT / 60, (int)jumpT % 60);
            // on-screen markers
            int ni = nextRing(ph == P_CANOPY);
            if (ni >= 0 && ph != P_LANDED && ph != P_TUMBLE) { const Ring& r = rings[ni]; char b[24]; snprintf(b, sizeof b, "%d M", (int)len(r.p - pos)); float mx, my; if (set.guide && guideOn > 0.3f && ph == P_FREE && project(r.p, mx, my) && fabsf(mx - W * 0.5f) < 34 && fabsf(my + 12 - H * 0.5f) < 16) b[0] = 0; if (ph == P_CANOPY && offScreen(r.p)) edgeMark(ui, r.p, C4(1, 0.5f, 0.9f), b); else marker(ui, r.p, r.gold ? C4(1, 0.85f, 0.2f) : ph == P_CANOPY ? C4(1, 0.5f, 0.9f) : cyan, b); }
            if (ph == P_CANOPY && ni < 0) { char b[24]; const vec3 pad = world.padFor(pos); snprintf(b, sizeof b, "%d M", (int)len2d(pos - pad)); if (offScreen(pad)) edgeMark(ui, pad, C4(1, 0.85f, 0.2f), b); else marker(ui, pad, C4(1, 0.85f, 0.2f), b); }
            if (set.guide && ph == P_FREE) guideHud(ui);
            if (physShow && ph == P_FREE) physHud(ui);
            // hints
            if (ph == P_FREE) {
                if (body.wild > 0.35f) ui.text(W * 0.5f, H - 30, body.daze > 0 ? "BAD EXIT! HANG ON" : !set.hints ? "TUMBLING!" : tracking ? "TUMBLING! CLICK TO ARCH" : "TUMBLING! LET GO AND ARCH", 1, (int)(now * 5) & 1 ? C4(1, 0.4f, 0.3f) : white, 1);
                else if (exS == 2) ui.text(W * 0.5f + 30, H - 46, "NOW THE OTHER LINE!", 1, orange, 1);
                else if (jumpT < 6) { if (set.hints) ui.text(W * 0.5f + 30, H - 46, tracking ? "MOUSE AIMS. CLICK FOR THE BOX POSITION" : "CLICK TO TRACK AWAY FROM THE WALL", 1, orange, 1), ui.text(W * 0.5f + 30, H - 34, "A/D SPIN   Q/E ROLL   W DIVE   S SLOW DOWN", 1, white, 1), ui.text(W * 0.5f + 30, H - 22, "FOLLOW A PATH. SPACE TO PULL.", 1, white, 1); }
                else if (jumpT < 13 && onCourse()) { if (set.hints) ui.text(W * 0.5f + 30, H - 34, "HOLD RIGHT MOUSE: TUCK. W/S FLIP, A/D ROLL", 1, white, 1), ui.text(W * 0.5f + 30, H - 22, "LET GO TO STOP. F BACK, Z/C DODGE", 1, white, 1); }
                else if (pu.on) {} else if (!onCourse()) { float g = agl(); bool fast = -vel.y > OPEN_LIMIT, blink = (int)(now * 6) & 1;
                    if (fast) ui.text(W * 0.5f, H - 30, "TOO FAST TO PULL! NOSE UP", 1, blink ? C4(1, 0.4f, 0.3f) : white, 1);
                    else if (g > 60 || outBy() > world.outAt(world.D_LOW + 170)) ui.text(W * 0.5f, H * 0.66f, set.hints ? "PULL! PRESS SPACE" : "PULL!", 2, blink ? C4(0.5f, 1, 0.5f) : white, 1);
                    else ui.text(W * 0.5f, H - 30, "TRACK FLAT, GET CLEAR OF THE TREES", 1, white, 1); }
            } else if (ph == P_CANOPY) {
                float ag = outBy() > world.aFoot - 70 ? agl() : 999;
                if (phT < 6 && set.hints) ui.text(W * 0.5f, H - 34, "A/D STEER   W DIVE THE WING   S BRAKES", 1, white, 1);
                if (twist > 0) ui.text(W * 0.5f, H * 0.62f, "LINE TWISTS! WAIT...", 1, (int)(now * 6) & 1 ? C4(1, 0.4f, 0.3f) : white, 1);
                if (ag < 25 && !flareDone && flareT <= 0) ui.text(W * 0.5f, H * 0.62f, ag < 6 ? (set.hints ? "FLARE NOW! HOLD SPACE" : "FLARE NOW!") : "GET READY TO FLARE", 2, ag < 6 ? ((int)(now * 8) & 1 ? C4(1, 0.9f, 0.3f) : white) : white, 1);
                else if (phT < 6) ui.text(W * 0.5f, H - 22, L().gates ? (set.hints ? "FLY THE GATES, LAND ON THE TARGET. HOLD SPACE TO FLARE." : "FLY THE GATES, LAND ON THE TARGET") : set.hints ? "LAND ON THE TARGET. HOLD SPACE TO FLARE." : "LAND ON THE TARGET", 1, white, 1);
            }
        }
        // popups
        float py = H * 0.3f; for (int i = (int)pops.size() - 1; i >= 0; i--) { const Pop& p = pops[i]; float a = 1 - smooth(1.4f, 2.0f, p.t); float rise = pops.back().t * 6; Col c = p.c; c.a = a; ui.text(W * 0.5f, py - rise, p.s, p.sc, c, 1); py += 9 * p.sc + 3; }
        if (ph == P_RESULTS) resultsHud(ui);
    }
    void menuList(Ui& ui, const char* title, const char* const* items, int n, int s) {
        const float row = n > 9 ? 12.0f : 14.0f; float h = 30 + n * row, y = tmax(H * 0.5f - h * 0.5f, ph == P_TITLE ? n > 9 ? 58.0f : 66.0f : 0.0f); ui.text(W * 0.5f, y + 7, title, 1, C4(1, 0.65f, 0.15f), 1);
        for (int i = 0; i < n; i++) { float iy = y + 24 + i * row; ui.text(W * 0.5f, iy, items[i], 1, i == s ? C4(1, 0.8f, 0.25f) : C4(0.88f, 0.88f, 0.92f), 1); if (i == s) { float hw = floorf(ui.textW(items[i], 1) * 0.5f) + 6; ui.text(W * 0.5f - hw, iy, ">", 1, C4(1, 0.8f, 0.25f), 2); } }
    }
    void settingsHud(Ui& ui) {
        if (ph == P_TITLE) ui.rect(0, 0, (float)W, (float)H, C4(0, 0, 0.05f, 0.35f));
        char it[10][40]; snprintf(it[8], 40, "TEXT STYLE"); snprintf(it[9], 40, "BACK"); snprintf(it[7], 40, "KEY HINTS  %s", set.hints ? "ON" : "OFF"); snprintf(it[5], 40, "MOUSE UP: NOSE %s", set.flipY ? "DOWN" : "UP"); snprintf(it[6], 40, "FLIGHT PATH INDICATOR  %s", set.guide ? "ON" : "OFF"); snprintf(it[0], 40, "VOLUME  < %d >", set.volume); snprintf(it[1], 40, "VERTEX WOBBLE  %s", set.wobble ? "ON" : "OFF");
        snprintf(it[2], 40, "DITHER  %s", set.dither ? "ON" : "OFF"); snprintf(it[3], 40, "FULLSCREEN  %s", set.fullscreen ? "ON" : "OFF"); snprintf(it[4], 40, "MOUSE SPEED  < %d >", set.mouse);
        const char* p[10] = { it[0], it[1], it[2], it[3], it[4], it[5], it[6], it[7], it[8], it[9] }; menuList(ui, "SETTINGS", p, 10, setSel);
    }
    void optionsHud(Ui& ui) {
        if (ph == P_TITLE) ui.rect(0, 0, (float)W, (float)H, C4(0, 0, 0.05f, 0.35f));
        char it[10][48]; snprintf(it[0], 48, "FLIGHT PATH INDICATOR  %s", set.guide ? "ON" : "OFF"); snprintf(it[1], 48, "PATH STYLE  < %s >", set.low ? "AGGRESSIVE" : "NORMAL"); snprintf(it[2], 48, "PATHS SHOWN  < %d >", set.paths); snprintf(it[3], 48, "DRONE CAM  %s", set.drone ? "ON" : "OFF");
        snprintf(it[4], 48, "PHYSICS DISPLAY  %s", physShow ? "ON" : "OFF"); snprintf(it[5], 48, "MOUSE SPEED  < %d >", set.mouse); snprintf(it[6], 48, "VOLUME  < %d >", set.volume); snprintf(it[7], 48, "KEY HINTS  %s", set.hints ? "ON" : "OFF"); snprintf(it[8], 48, "TEXT STYLE"); snprintf(it[9], 48, "BACK");
        const char* p[10] = { it[0], it[1], it[2], it[3], it[4], it[5], it[6], it[7], it[8], it[9] }; menuList(ui, "OPTIONS", p, 10, optSel);
        const char* tip = optSel == 0 ? "THE DIAMOND THAT SHOWS WHERE TO POINT WHILE YOU TRACK" : optSel == 1 ? (set.low ? "HUGS THE GROUND, CUTS EDGES CLOSE AND GOES FOR THE CLIFFS" : "KEEPS SOME ROOM UNDER YOU") : optSel == 2 ? (set.paths == 1 ? "ONLY THE BEST ONE" : set.paths == 2 ? "THE BEST ONE AND ONE MORE WAY" : "THE BEST ONE, AND WAYS TO THE LEFT AND RIGHT") : optSel == 7 ? "SHOWS WHICH KEYS DO WHAT WHILE YOU PLAY" : 0;
        if (tip) ui.text(W * 0.5f, H - 12.0f, tip, 1, C4(1, 0.65f, 0.15f), 1);
    }
    void textHud(Ui& ui) {   // the font and what it wears. Everything on the screen is the preview
        const Type& t = set.type; char it[9][48]; snprintf(it[0], 48, "FONT  < %s >", fonts()[t.font].name); snprintf(it[1], 48, "FILL COLOR  < %s >", t.fill < 0 ? "GAME COLORS" : g_paint[t.fill].name); snprintf(it[2], 48, "STROKE COLOR  < %s >", t.stroke < 0 ? "NONE" : g_paint[t.stroke].name);
        snprintf(it[3], 48, "SHADOW X  < %d >", t.sx); snprintf(it[4], 48, "SHADOW Y  < %d >", t.sy); snprintf(it[5], 48, "SHADOW SIZE  < %d >", t.grow); snprintf(it[6], 48, "SHADOW COLOR  < %s >", t.shade < 0 ? "NONE" : g_paint[t.shade].name); snprintf(it[7], 48, "RESET"); snprintf(it[8], 48, "BACK");
        const char* p[9] = { it[0], it[1], it[2], it[3], it[4], it[5], it[6], it[7], it[8] }; menuList(ui, "TEXT STYLE", p, 9, textSel); float y = tmax(H * 0.5f - 78, ph == P_TITLE ? 66.0f : 0.0f) + 24;
        const int row[3] = { 1, 2, 6 }, col[3] = { t.fill, t.stroke, t.shade }; for (int i = 0; i < 3; i++) if (col[i] >= 0) ui.rect(floorf(W * 0.5f + ui.textW(it[row[i]], 1) * 0.5f) + 8, floorf(y + row[i] * 14.0f) - 1, 9, 9, Ui::paint(col[i], 1));
    }
    static const char* medalName(int m) { static const char* N[5] = { "NO MEDAL", "BRONZE", "SILVER", "GOLD", "ACE" }; return N[m]; }
    static Col medalCol(int m) { static const Col C[5] = { { 0.6f, 0.6f, 0.6f, 1 }, { 0.85f, 0.5f, 0.25f, 1 }, { 0.8f, 0.85f, 0.95f, 1 }, { 1, 0.82f, 0.2f, 1 }, { 0.5f, 1, 0.95f, 1 } }; return C[m]; }
    void goalList(Ui& ui, int z, float x, float y, float row, int fresh = 0) {      // a filled square is done
        for (int i = 0; i < goalCount(z); i++) { char s[48]; goalText(s, sizeof s, z, i, foundCount(z)); bool done = goalMask[z] >> i & 1, blink = (fresh >> i & 1) && (int)(now * 4) & 1, stunt = g_goals[z][i].kind == G_STUNT; Col c = blink ? C4(1, 1, 1) : done ? C4(0.45f, 1, 0.55f) : stunt ? STUNT_COL : C4(0.88f, 0.88f, 0.92f); if (stunt) star(ui, x - 1, y + i * row - 1, done, c); else mark(ui, x, y + i * row, done, c); ui.text(x + 12, y + i * row, s, 1, c); } }
    static constexpr Col STUNT_COL = { 0.80f, 0.62f, 1, 1 };      // the hard ones, the trick goals: a star instead of a box, and a color nothing else has
    void star(Ui& ui, float x, float y, bool done, Col c) { static const char* const S[9] = { "....#....", "....#....", "...#+#...", "####+####", ".#+++++#.", "..#+++#..", "..#+++#..", ".##+#+##.", ".#.....#." }; for (int j = 0; j < 9; j++) for (int i = 0; i < 9; i++) { if (S[j][i] == '.') continue; ui.rect(x + i, y + j, 1, 1, S[j][i] == '#' || done ? c : C4(0.02f, 0.02f, 0.05f, 0.85f)); } }
    void mark(Ui& ui, float x, float y, bool done, Col c) { ui.rect(x, y, 7, 7, C4(0.02f, 0.02f, 0.05f, 0.85f)); if (done) ui.rect(x + 1, y + 1, 5, 5, c); else { c.a = 0.8f; ui.frame(x + 1, y + 1, 5, 5, c); } }
    void careerHud(Ui& ui) {      // all the zones, and what there is to do in the one he looks at
        ui.rect(0, 0, (float)W, (float)H, C4(0, 0, 0.05f, 0.35f)); const Col orange = C4(1, 0.65f, 0.15f), white = C4(0.95f, 0.95f, 0.9f); int open = 0, rg = 0; for (int i = 0; i < NLEVELS; i++) { open += isOpen(i); rg += foundCount(i); }
        const float w = 340, x = floorf(W * 0.5f - w * 0.5f), row = 10; ui.text(x + 10, 9, "CAREER", 2, orange); ui.textf(x + w, 13, 1, white, 2, "%d/%d ZONES   %d/%d RINGS", open, NLEVELS, rg, NLEVELS * 8);
        for (int i = 0; i <= NLEVELS + 1; i++) { float y = 32 + i * row + (i >= NLEVELS ? 3 : 0); const bool s = i == sel, op = i >= NLEVELS || isOpen(i); const Col c = s ? C4(1, 0.8f, 0.25f) : op ? C4(0.9f, 0.92f, 0.96f) : C4(0.50f, 0.53f, 0.60f); if (s) ui.text(x + 4, y, ">", 1, c, 2);
            if (i == NLEVELS) { ui.textf(x + 10, y, 1, c, 0, "TIME OF DAY  < %s >", set.night ? "NIGHT" : "DAY"); continue; } if (i > NLEVELS) { ui.text(x + 10, y, "BACK", 1, c); continue; } ui.textf(x + 10, y, 1, c, 0, "%d  %s", i + 1, g_levels[i].name); if (!op) { ui.text(x + w, y, "LOCKED", 1, c, 2); continue; }
            for (int k = 0; k < goalCount(i); k++) { const bool d = goalMask[i] >> k & 1; if (g_goals[i][k].kind == G_STUNT) star(ui, x + 172 + k * 9, y - 1, d, d ? C4(0.45f, 1, 0.55f) : STUNT_COL); else mark(ui, x + 172 + k * 9, y, d, C4(0.45f, 1, 0.55f)); } ui.textf(x + 246, y, 1, C4(1, 0.8f, 0.25f), 2, "%d/%d", foundCount(i), g_levels[i].rings);
            int top = tmax(best[0][i], best[1][i]), won = tmax(bestMedal[0][i], bestMedal[1][i]); if (top) ui.textf(x + w - 16, y, 1, C4(0.8f, 0.82f, 0.86f), 2, "%d", top); if (won) ui.disc(x + w - 5, y + 3, 4, medalCol(won), 10); }
        if (sel >= NLEVELS) return; const Level& l = g_levels[sel]; float y = 32 + (NLEVELS + 2) * row + 8; ui.text(x + 10, y, l.blurb, 1, white); y += 12; int kts = (int)(len2d(l.wind) * 1.94f + 0.5f); ui.textf(x + 10, y, 1, C4(0.7f, 0.74f, 0.8f), 0, "CLIFF %d M   WIND %d KTS", (int)cliffHeight(l), kts); if (builtLv != sel) ui.text(x + w, y, (int)(now * 3) % 3 == 0 ? "LOADING.  " : (int)(now * 3) % 3 == 1 ? "LOADING.. " : "LOADING...", 1, goWhen ? orange : C4(0.5f, 0.53f, 0.6f), 2); y += 14;
        if (!isOpen(sel)) { ui.textf(x + 10, y, 1, C4(1, 0.5f, 0.4f), 0, "TO OPEN IT, DO %d OF THE %d GOALS IN", GOALS_TO_OPEN, goalCount(openedBy(sel))); ui.text(x + 10, y + 11, g_levels[openedBy(sel)].name, 1, C4(1, 0.5f, 0.4f)); return; }
        goalList(ui, sel, x + 10, y, 11); if (sel + 1 < NLEVELS && !isOpen(sel + 1)) ui.textf(x + 10, y + goalCount(sel) * 11 + 1, 1, orange, 0, "%d MORE TO OPEN %s", GOALS_TO_OPEN - goalsDone(sel), g_levels[sel + 1].name);
    }
    void resultsHud(Ui& ui) {
        float w = 280, h = 218, x = W * 0.5f - w * 0.5f, y = H * 0.5f - h * 0.5f;
        ui.rect(0, 0, (float)W, (float)H, C4(0, 0, 0.05f, 0.4f)); ui.text(W * 0.5f, y + 6, L().name, 2, C4(1, 0.65f, 0.15f), 1); const bool bad = failed();
        if (bad) ui.text(W * 0.5f, y + 23, neverPulled ? "HE DIED. NOTHING COUNTS" : "CRASHED. NOTHING COUNTS", 1, C4(1, 0.4f, 0.35f), 1); else if (opened >= 0) ui.textf(W * 0.5f, y + 23, 1, (int)(now * 4) & 1 ? C4(1, 1, 1) : C4(0.45f, 1, 0.55f), 1, opened2 >= 0 ? "NEW: %s AND %s" : "NEW ZONE OPEN: %s", g_levels[opened].name, opened2 >= 0 ? g_levels[opened2].name : "");
        else if (goalNew) { char s[48]; for (int i = 0; i < goalCount(lv); i++) if (goalNew >> i & 1) goalText(s, sizeof s, lv, i, foundCount(lv)); ui.textf(W * 0.5f, y + 23, 1, C4(0.45f, 1, 0.55f), 1, "GOAL DONE: %s", s); }
        int run = 0; const float row = tally.size() > 9 ? 10.0f : 13.0f;
        for (int i = 0; i < (int)tally.size() && i < shown; i++) { float iy = y + 34 + i * row; run += tally[i].pts;
            ui.text(x + 10, iy, tally[i].label, 1, C4(0.85f, 0.88f, 0.92f)); ui.textf(x + w - 10, iy, 1, bad ? C4(0.5f, 0.5f, 0.54f) : tally[i].pts < 0 ? C4(1, 0.4f, 0.35f) : tally[i].pts > 0 ? C4(0.5f, 1, 0.6f) : C4(0.6f, 0.6f, 0.6f), 2, "%+d", tally[i].pts); }
        if (shown > (int)tally.size()) {
            float iy = y + 34 + tally.size() * row + 4; ui.rect(x + 10, iy - 3, w - 20, 1, C4(1, 0.65f, 0.15f, 0.7f));
            ui.text(x + 10, iy + 2, "TOTAL", 2, C4(1, 1, 1)); ui.textf(x + w - 10, iy + 2, 2, C4(1, 0.85f, 0.3f), 2, "%d", total);
            if (!bad) { Col mc = medalCol(medal); ui.disc(x + 22, iy + 32, 8, mc, 16); ui.ringO(x + 22, iy + 32, 8, 1, C4(0, 0, 0, 0.5f)); ui.text(x + 36, iy + 28, medalName(medal), 1, mc);
            if (newBest) ui.text(x + w - 10, iy + 28, "NEW BEST!", 1, (int)(now * 4) & 1 ? C4(1, 0.9f, 0.3f) : C4(1, 1, 1), 2); else ui.textf(x + w - 10, iy + 28, 1, C4(0.7f, 0.7f, 0.75f), 2, set.suit ? "SUIT BEST %d" : "SLICK BEST %d", best[set.suit][lv]); }
        }
        const char* N[3] = { "JUMP AGAIN", "NEXT ZONE", "LEVEL OVERVIEW" }; const bool nx = canNext(); float tw = -24; for (int i = 0; i < 3; i++) if (i != 1 || nx) tw += ui.textW(N[i], 1) + 24; float px = floorf(W * 0.5f - tw * 0.5f);
        for (int i = 0; i < 3; i++) { if (i == 1 && !nx) continue; Col c = i == resSel ? C4(1, 0.8f, 0.25f) : C4(0.72f, 0.74f, 0.80f); if (i == resSel) ui.text(px - 5, H - 14.0f, ">", 1, c, 2); ui.text(px, H - 14.0f, N[i], 1, c); px += ui.textW(N[i], 1) + 24; }
    }
    void titleHud(Ui& ui) {
        if (menu == MN_CAREER) { careerHud(ui); return; }
        if (menu == MN_TEXT) ui.rect(0, 0, (float)W, (float)H, C4(0, 0, 0.05f, 0.35f));      // under the logo here, it shows what the colors look like
        // the logo: big chunky letters with a hot gradient and a long shadow
        const char* logo = "DIVERS"; int sc = 5; float lw = (float)ui.textW(logo, sc); float lx = W * 0.5f - lw * 0.5f, ly = 18;
        if (!set.type.font) for (int k = 4; k >= 1; k--) ui.text(lx + k, ly + k, logo, sc, C4(0.15f, 0.05f, 0.2f, 0.5f), 0, false);
        ui.text(lx, ly, logo, sc, C4(1, 0.55f, 0.12f), 0, true);
        if (menu == MN_SETTINGS) { settingsHud(ui); return; } if (menu == MN_OPT) { optionsHud(ui); return; } if (menu == MN_TEXT) { textHud(ui); return; }
        ui.text(W * 0.5f, ly + 40, "STEP OFF. SKIM THE TREES. LAND ON THE DOT.", 1, C4(0.95f, 0.95f, 0.9f), 1);
        const char* it[4] = { "CAREER", "SETTINGS", "SPRITE VIEWER (DEV)", "QUIT" };
        for (int i = 0; i < 4; i++) { float iy = 100 + i * 16.0f; const bool s = i == mainSel; const Col c = s ? C4(1, 0.8f, 0.25f) : C4(0.9f, 0.92f, 0.96f); ui.text(W * 0.5f, iy, it[i], 1, c, 1); if (s) ui.text(W * 0.5f - floorf(ui.textW(it[i], 1) * 0.5f) - 6, iy, ">", 1, c, 2); }
        if (set.hints) ui.text(W * 0.5f, H - 14, "UP/DOWN CHOOSE   SPACE OR ENTER JUMP   F1 OPTIONS   ESC QUIT", 1, C4(0.85f, 0.85f, 0.9f), 1);
    }
};
