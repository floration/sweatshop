// quarter_play.h - the rules of After-Life: the tram, the walk, and the work. Nothing in here draws, except for the ink on the paper.
#pragma once
#include "quarter_level.h"
#include "quarter_things.h"

// ------------------------------------------------------------------ one sheet of paper
struct QlSheet {
    static const int W = 270, H = 236; const QlForm* f = nullptr; std::vector<u32> px, soft;   // soft: what he sees without the glass
    static constexpr Box STAMP = { 176, 170, 82, 46 }, SIGN = { 12, 194, 146, 30 }, YES = { 20, 174, 14, 14 }, NO = { 88, 174, 14, 14 }; static const int CORNER = 20;
    int stamp = 0, inYes = 0, inNo = 0, stamps = 0; bool stampIn = false, stapled = false; float ink0 = 999, ink1 = -999; int bodyLines = 0, howLines = 0, pins = 0, pulls = 0; bool dirty = true;   // pins: staples that hold it on the desk, pulls: how often he has pulled

    template <class F> void on(F draw) { Surf s = { px.data(), W, H, { 0, 0, W, H } }, *was = SF; SF = &s; draw(); SF = was; dirty = true; }
    void print(const QlForm& q) {
        f = &q; px.assign((size_t)W * H, 0); soft = px; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) px[(size_t)y * W + x] = mixu(0xF4EED8, 0xDCD0B0, .5f * bNoise(x * .03f, y * .03f, 540) + .12f * hashf(x, y, 541));
        on([&] {
            const u32 I = 0x202028, B = 0x28407C, G = 0x9098A0; Face& U = UI(); fillB(0, 0, W, 1, 0xFFFFFF); fillB(0, H - 1, W, 1, 0xA8A088); fillB(W - 1, 0, 1, H, 0xA8A088);
            for (int i = 0; i < 9; i++) { fillB(40 + i, 17 - i, 1, 1 + i, B); fillB(57 - i, 17 - i, 1, 1 + i, B); } fillB(47, 9, 4, 9, B); ut(64, 5, "BLUE MESA", B, true); { const str n = str("Form ") + q.no; ut(W - 10 - textW(U, n), 5, n, I); } fillB(40, 19, W - 50, 1, B);
            Face& T = face(TF_TIMES, 16, true); text(textW(T, q.title) < W - 50 ? T : face(TF_TIMES, 13, true), 40, 21, q.title, I); int y = 42; bodyLines = 0; for (auto& l : wrapText(U, q.body, W - 26)) { ut(12, y, l, I); y += 12; bodyLines++; }
            fillB(10, 130, W - 20, 36, 0xE4DCC0); lineB(10, 130, W - 20, 36, G); y = 131; howLines = 0; for (auto& l : wrapText(U, str("OFFICE USE: ") + q.how, W - 30)) { ut(14, y, l, 0x7C2018); y += 11; howLines++; }
            for (int i = 0; i < 2; i++) { const Box& b = i ? NO : YES; lineB(b.x, b.y, b.w, b.h, I); ut(b.x + 20, b.y + 1, i ? "No" : "Yes", I); }
            lineB(STAMP.x, STAMP.y, STAMP.w, STAMP.h, G); ut(STAMP.x + 26, STAMP.y + 17, "stamp", 0xB8B4A0); ut(14, 209, "x", I); fillB(24, 219, 130, 1, I); ut(26, 221, "signature", G);
            for (int i = 0; i < 5; i++) { fillB(4 + i * 5, 29 - i * 5, 3, 1, G); }
            { const str s = QL_PRINT[(int)(&q - QL_FORMS) % (int)(sizeof QL_PRINT / sizeof *QL_PRINT)]; ut(W - 8 - textW(U, s), 222, s, 0xC0B898); }   // so pale that one needs the glass
        });
    }
    void ring(int x, int y, u32 seed) { on([&] { for (int j = -33; j <= 33; j++) for (int i = -33; i <= 33; i++) if (qlRing((float)i, (float)j, seed) > .3f && Box{ 0, 0, W, H }.in(x + i, y + j)) { u32& o = px[(size_t)(y + j) * W + x + i]; o = mixu(o, 0x8C6438, .55f); } }); }   // from the mug
    void tear(int x, int y) { on([&] { for (int j = -7; j <= 7; j++) for (int i = -9; i <= 9; i++) if (hypotf(i * .8f, (float)j) + 4 * bNoise((x + i) * .5f, (y + j) * .5f, 594) < 7.5f) dot1(x + i, y + j, hypotf(i * .8f, (float)j) < 3 ? 0x4C4030 : 0xFFFCF0); }); }   // a hole where the staple was
    void blur() {                                            // three times over a small square is nearly what bad eyes do
        if (!dirty) return; dirty = false; const int R = 2; std::vector<int> a((size_t)W * H * 3), b(a.size()); for (int i = 0; i < W * H; i++) for (int k = 0; k < 3; k++) a[(size_t)i * 3 + k] = (px[i] >> (16 - 8 * k) & 255) << 6;
        for (int t = 0; t < 3; t++) for (int pass = 0; pass < 2; pass++) { const int n = pass ? H : W, m = pass ? W : H, step = pass ? W * 3 : 3, row = pass ? 3 : W * 3; for (int j = 0; j < m; j++) for (int k = 0; k < 3; k++) { const int* s = &a[(size_t)j * row + k]; int* o = &b[(size_t)j * row + k]; int sum = 0; for (int i = -R; i <= R; i++) sum += s[clampv(i, 0, n - 1) * step]; for (int i = 0; i < n; i++) { o[i * step] = sum / (2 * R + 1); sum += s[std::min(n - 1, i + R + 1) * step] - s[std::max(0, i - R) * step]; } } a.swap(b); }
        for (int i = 0; i < W * H; i++) soft[i] = (u32)(a[(size_t)i * 3] >> 6) << 16 | (u32)(a[(size_t)i * 3 + 1] >> 6) << 8 | (u32)(a[(size_t)i * 3 + 2] >> 6);
    }
    void press(int kind, int x, int y, float tilt, u32 seed) {   // a rubber stamp. The ink is not everywhere
        stamp = kind; stamps++; stampIn = Box{ STAMP.x - 14, STAMP.y - 12, STAMP.w + 28, STAMP.h + 24 }.in(x, y); const char* s = kind == QS_YES ? "APPROVED" : "DENIED"; Face& F = face(TF_IMPACT, 19); const HvWord w = rmWord(F, s); const int a = w.w / 2 + 5, b = 13; const u32 c = kind == QS_YES ? 0x107838 : 0xB81820;
        on([&] { for (int j = -b - 9; j <= b + 9; j++) for (int i = -a - 4; i <= a + 4; i++) { const float u = i * cosf(tilt) + j * sinf(tilt), v = j * cosf(tilt) - i * sinf(tilt); if (fabsf(u) > a || fabsf(v) > b) continue; const bool rim = fabsf(u) > a - 2 || fabsf(v) > b - 2, let = w.at(u + w.w / 2.f, v + w.h / 2.f) > 0; if ((rim || let) && bNoise((x + i) * .35f, (y + j) * .35f, seed & 1023) > .30f) dot1(x + i, y + j, c); } });
    }
    void staple(int x, int y) { if (hypotf((float)x - CORNER, (float)y - CORNER) < 24) stapled = true; on([&] { for (int i = -6; i <= 6; i++) { const int X = x + i, Y = y - i / 2; dot1(X + 1, Y + 2, 0x807860); dot1(X, Y + 1, 0x686C74); dot1(X, Y, 0xC8CCD4); } }); }
    void line(float x0, float y0, float x1, float y1) {
        const int n = std::max(1, (int)(2 * hypotf(x1 - x0, y1 - y0))); auto near_ = [](const Box& b, float x, float y) { return x > b.x - 3 && y > b.y - 3 && x < b.x + b.w + 3 && y < b.y + b.h + 3; };
        on([&] { for (int i = 0; i <= n; i++) { const float t = i / (float)n, x = mixf(x0, x1, t), y = mixf(y0, y1, t); fillB((int)x, (int)y, 2, 1 + (i & 1), 0x182C78); if (near_(SIGN, x, y)) { ink0 = std::min(ink0, x); ink1 = std::max(ink1, x); } inYes += near_(YES, x, y); inNo += near_(NO, x, y); } });
    }
    bool isSigned() const { return ink1 - ink0 > 46; }
    str wrong(int tray) const {                              // empty if everything is in order
        if (f->stamp && !stamp) return "No stamp."; if (!f->stamp && stamp) return "Nobody asked for a stamp."; if (f->stamp && stamp != f->stamp) return "The wrong stamp."; if (f->stamp && !stampIn) return "The stamp is next to the box.";
        if (f->sign && !isSigned()) return "No signature."; if (f->tick == 1 && (inYes < 4 || inNo > 3)) return "The box YES is not ticked."; if (f->tick == 2 && (inNo < 4 || inYes > 3)) return "The box NO is not ticked."; if (f->staple && !stapled) return "It is not stapled.";
        if (tray != f->tray) return str("This belongs to ") + QL_TRAY[f->tray] + "."; return "";
    }
};

enum { QN_LINE, QN_THINK, QN_TALK, QN_STEP, QN_DOOR, QN_ARRIVE, QN_SUIT, QN_STUCK, QN_WALL, QN_WIPE, QN_SIT, QN_SEATED, QN_STAMP, QN_STAPLE, QN_TAKE, QN_PAPER, QN_GOOD, QN_BAD, QN_PILL, QN_COFFEE, QN_CRAMP, QN_REACH, QN_PHONE, QN_MISSED, QN_RING, QN_WAKE, QN_NAP, QN_SHAKE, QN_FLASH, QN_ALARM, QN_TANNOY, QN_FIVE, QN_VOICE, QN_HEAL, QN_POWER, QN_EMPTY, QN_CANE,
    QN_THROW, QN_POOF, QN_COUGH, QN_SLAM, QN_SHOTS, QN_SCREAM, QN_LAST, QN_HEART, QN_THUD, QN_SEQUEL, QN_LAUGH, QN_FLAT,
    QN_CALL, QN_CALLPOP, QN_CALLCOUGH, QN_CALLSTEPS, QN_HANGUP, QN_KNOCK, QN_SET, QN_TEAR, QN_TUG, QN_DUD, QN_TINYPOP };   // CALL...: what one hears in the telephone, CALLSTEPS: n is 1 if they come nearer. SHOTS: n is 0 for something large, 1 for two shots, 2 for many
// somebody who runs along a way. dir: where to, as an angle. door: there is a door at the end
struct QlRunner { int who; std::vector<V2> way; float speed = 3, x = 0, y = 0, dir = 0, gone = 0; size_t at = 1; bool door = false, cord = false; };   // cord: he still has the telephone in his hand
struct QlSmoke { float x, y, t = 0; static constexpr float LIFE = 3.4f; };   // from the bomb of the man in the suit
// his trick: he throws it, it goes off, he coughs, and then he runs. Seconds since the throw
struct QlTrick { static constexpr float POOF = .55f, RUNS = 1.25f, SPEED = 3.1f; };
struct QlNews { int kind; str s; int n = 0; };

struct QlGame {
    static constexpr float DT = 1 / 120.f, BODY = .27f, SPEED = .95f, RIDE = 52, SWING = .42f, PACE = .95f; enum { TRAM, WALK, SITTING, DESK, OVER, DYING };
    QlLevel* L; int day; int phase = TRAM; std::vector<QlNews> ev; Rng g; double t = 0; float spun = 0;
    // the way there
    float x = 0, y = 0, yaw = 0, eye = 1.12f, vx = 0, vy = 0, turn = 0, bob = 0, pace = 0, knees = 100, fog = .45f, wipe = 0, tram = QlLevel::TRAM_FROM, seen = 0, sit = 0, x0 = 0, y0 = 0, yaw0 = 0, bump = 0; bool stuck = false, suit = false, hello = false; float power = 15, healLeft = 75, powerLeft = 75, onFoot = 0, boxWait = 0; int steps = 0, told = 0, wipes = 0;
    // the cane. A click puts it down in some direction (tapDir, on the map), and he takes one step after it and turns that way. swing runs from 0 to 1
    // while it is in the air and is below 0 otherwise, stepLeft is what is left of the step
    static constexpr float TIP_R = .05f, REACH = .95f; float swing = -1, stepLeft = 0, dir = 0, tapDir = 0, nextDir = 0, tipX = 0, tipY = 0, tip0r = 0, tip0f = .8f, tip0z = 0, thud = 0, still = 0; bool tapKey = false, again = false, facing = false;
    // while he is ready for the next step the cane is in the air and points at the mouse. aim: how far to the left of straight ahead that is, aimNow: how far
    // his arm has got, lift: how far up it is, high0: how far up it was when the swing began
    float aim = 0, aimNow = 0, lift = 0, high0 = 0; bool aiming = false;
    float steer = 0; bool hurry = false, use = false, wipeKey = false; struct Person { QlStand s; bool said = false, gone = false; u32 light = 0x808080; float act = -1; };   /* act: how long ago the man in the suit began his trick */ std::vector<Person> folk;
    // the work. cx, cy: where the mouse is, hx, hy: where the hand is, on a desk that is 528 wide and 262 deep
    static constexpr float DW = 528, DD = 262, PX = 129, PY = 8; float cx = 264, cy = 180, hx = 264, hy = 230, lx = 200, ly = 120, stiff = .15f, jitter = 0, sharp = 0, busy = 0, idle = 0, cramp = 0, reach = 0, ringing = 0, shake = 0, flash = 0, minute = 0, lastX = 0, lastY = 0, slide = 0, slideX = 0, slideY = 0, slideS = 1, waited = 0; bool down = false, click = false, lens = false, nap = false, alarm = false, inked = false, said_ = false;
    int tool = QH_POINT, pills = 0, cups = 0, took = 0, good = 0, bad = 0, naps = 0; float napped = 0; std::unique_ptr<QlSheet> paper, leaving; std::vector<int> queue; size_t nextEvent = 0; std::vector<QlEvent> plan; int visitor = -1;
    // what goes wrong. visitAct: the trick of the man in the suit when he is at the window, visitWord: what Pruitt says about it. blink: light of a shot
    std::vector<QlRunner> runs; std::vector<QlSmoke> smoke; float visitAct = -1, runAt = 1, shotAt = 3, blink = 0; const char* visitWord = nullptr;
    // the desk and what is on it. held: what he has taken with his bare hand and is moving, heldFor: how far. told_: which of the remarks about the desk he has made today
    // rest: his left hand lies on the paper while he thinks (0 to 1), and one can stamp it. readT: when the visitor will say something about the desk
    QlThings desk; QlTiny tiny; int held = -1; float heldFor = 0, rest = 0, readT = -1; float penX = 0, penY = 0; bool told_[9] = {}; static constexpr float REST_X = 215, REST_Y = 144, HAND_X = 160, HAND_Y = 212;   // REST: where its fingers are, HAND: the back of it
    // a call from the man in the suit. callT: since it was answered, offHook: how long the receiver of an ordinary call stays up, smoked: how much of the smoke is on his glasses
    static constexpr float CALLPOP = 5.4f, CALLRUN = 7.4f, CALLPAST = 10.2f, CALLEND = 13.5f; int caller = -1; float callT = -1, offHook = 0, smoked = 0; bool gag = false; int suitInk = 0;   // gag: his idea for today has happened. suitInk: the stamp on his suit
    std::vector<str> last;                                   // his speech on Friday
    // the end. dieT: since the last stamp. lines, lineT: what the man in the suit has said, and how long that is ago. fallT: since the heart, manX: where he is
    static constexpr float MAN_X = 5.6f, MAN_Y = 20.45f, COMES = .3f, THUD = 2.6f, SEQUEL = 4.2f, LAUGH = 8, THROW = 11.6f, FLAT = 16.5f, END = 19.5f; float dieT = -1, fallT = -1, lineT = 0, manX = MAN_X; int lines = 0, skipped = 0; bool slept = false;

    QlGame(QlLevel* l, int d, u64 seed) : L(l), day(d), g(seed) {
        L->setDay(day); L->tramAt(tram); for (auto& s : QL_STANDS) if (s.day == day) { Person p; p.s = s; p.light = L->light(s.x, s.y); folk.push_back(p); } for (auto& e : QL_EVENTS) if (e.day == day) plan.push_back(e);
        for (int i = 0; i < QL_FORM_N; i++) if (QL_FORMS[i].day == day) queue.push_back(i); while ((int)queue.size() > QL_QUOTA[day]) queue.erase(queue.begin() + g.i((int)queue.size() - 1)); alarm = day == 4; seat();
    }
    int total() const { return QL_QUOTA[day]; } int left() const { return (int)queue.size() - took + (paper != nullptr) + skipped; }
    void tell(int k, const str& s = "", int n = 0) { if (ev.size() < 60) ev.push_back({ k, s, n }); }
    void seat() { x = tram - 1.72f; y = -.15f; }
    static float off(float to, float from) { float a = to - from; while (a > PI_) a -= TAU; while (a < -PI_) a += TAU; return a; }

    // ---- the tram
    void ride() {
        const float p = std::min(1.f, (float)t / RIDE); tram = QlLevel::TRAM_FROM * (1 - (p < .8f ? p / .9f : .8f / .9f + (1 - .8f / .9f) * (1 - (5 - 5 * p) * (5 - 5 * p)))); L->tramAt(tram); seat(); look();
        while (told < 4 && t > QL_TRAM[day][told].at) tell(QN_LINE, QL_TRAM[day][told++].s); if (p >= 1) { phase = WALK; tram = 0; L->tramAt(0); x = -1.15f; y = -.1f; eye = QlLevel::EYE_UP; putTip(TIP_R, .8f); tell(QN_ARRIVE); }
    }
    void arriveNow() { if (phase == TRAM) { t = std::max(t, (double)RIDE - .01); told = 4; } }
    void look() { if (steer) facing = false; const float want = steer ? steer * .95f : facing ? clampv(off(dir, yaw) * 2.5f, -.95f, .95f) : 0; turn += (want - turn) * std::min(1.f, 7 * DT); yaw += turn * DT; }
    // ---- the cane. Its lower end stays where it was put, whatever he does. r: to the right of him, f: ahead
    void putTip(float r, float f) { tipX = x + cosf(yaw) * f + sinf(yaw) * r; tipY = y + sinf(yaw) * f - cosf(yaw) * r; }
    static V3 toward(float a, float far_, float z) { return { TIP_R * cosf(a) - far_ * sinf(a), TIP_R * sinf(a) + far_ * cosf(a), z }; }
    V3 planted() const { const float a = tipX - x, b = tipY - y; return { a * sinf(yaw) - b * cosf(yaw), a * cosf(yaw) + b * sinf(yaw), -eye }; }
    bool ready() const { return swing < 0 && stepLeft <= 0 && !stuck && wipe <= 0; }
    V3 tip() const {                                         // seen from his eyes
        if (swing >= 0) { const float e = smooth(0, 1, swing), up = sinf(swing * PI_) * (1 - .8f * high0); const V3 to = toward(off(dir, yaw), REACH + .42f * up, -eye); return { mixf(tip0r, to.x, e), mixf(tip0f, to.y, e), mixf(tip0z, to.z, e) + 1.12f * up }; }
        const V3 p = planted(); return lift > 0 ? p + (toward(aimNow, 1.30f, -eye + 1.02f) - p) * smooth(0, 1, lift) : p;
    }
    void cane() {
        aimNow += (aim - aimNow) * std::min(1.f, 11 * DT); if (swing < 0) lift = clampv(lift + (ready() && aiming ? DT : -DT) / .28f, 0.f, 1.f);
        thud = std::max(0.f, thud - DT); if (tapKey) { nextDir = tapDir; again = swing < 0 && stepLeft < .4f && !stuck && wipe <= 0; tapKey = false; }   // a bit too early counts as well
        if (again && swing < 0 && stepLeft <= 0 && !stuck && wipe <= 0) { const V3 q = tip(); tip0r = q.x; tip0f = q.y; tip0z = q.z; high0 = smooth(0, 1, lift); lift = 0; dir = nextDir; facing = true; swing = 0; again = false; }
        if (swing >= 0) { swing += DT / SWING; if (swing >= 1) { swing = 1; const V3 q = tip(); swing = -1; putTip(q.x, q.y); stepLeft = 1; thud = .16f; tell(QN_CANE); } return; }
        const V3 q = planted(); const float r = q.x - TIP_R, f = q.y - .55f, far_ = hypotf(r, f); if (far_ > .75f) putTip(TIP_R + r * .75f / far_, .55f + f * .75f / far_);   // too far away: it is dragged along
    }
    // ---- the man in the suit, and everybody else who runs
    bool passed(float& a, float what) const { return a >= what && a - DT < what; }
    void poof(float px_, float py_) { smoke.push_back({ px_, py_ }); tell(QN_POOF); }
    void trick(Person& p, bool sees) {                       // to the corner, and then to the east. If somebody still sees him there, he has a second bomb
        p.act += DT; if (passed(p.act, QlTrick::POOF)) poof(p.s.x, p.s.y); if (p.act < QlTrick::RUNS) return; if (passed(p.act, QlTrick::RUNS)) { tell(QN_COUGH); tell(QN_SUIT, QL_SUITSEEN[day]); }
        if (p.s.y < 21) { p.s.y += QlTrick::SPEED * DT; p.s.turn = 90; } else { p.s.x += QlTrick::SPEED * DT; p.s.turn = 0; } p.light = L->lightNear(p.s.x, p.s.y); if (p.s.x > 9.1f) { p.gone = true; if (sees) poof(p.s.x, p.s.y); } else if (!sees && p.act > 4) p.gone = true;
    }
    float speedOf(int who) const { return who == QC_KEVIN ? 2.4f : who == QC_MARINE ? 3.3f : 3.0f; }
    void send(int who, std::vector<V2> way, bool door) { if (runs.size() >= 9) return; QlRunner r; r.who = who; r.x = way[0].x; r.y = way[0].y; r.dir = atan2f(way[1].y - r.y, way[1].x - r.x); r.way = std::move(way); r.speed = speedOf(who) * g.r(.9f, 1.12f); r.door = door; runs.push_back(r); if (door) tell(QN_SLAM); }
    void rush(int who, int to, float behind = 0) { const float y_ = g.r(20.6f, 21.5f), a = 1.3f - behind, b = 9.7f + behind; send(who, to > 0 ? std::vector<V2>{ { a, y_ }, { 9.7f, y_ } } : std::vector<V2>{ { b, y_ }, { 1.3f, y_ } }, false); }   // past the window of his office
    void dash(int who) {                                     // out of one door and into another one, on the side where he is not
        static const V2 DOORS[] = { { -1.0f, 11.5f }, { 1.0f, 11.5f }, { -1.0f, 16.5f }, { 1.0f, 16.5f }, { 4.25f, 20.15f } }; const int a = g.i(5), b = (a + 1 + g.i(4)) % 5; if (hypotf(DOORS[a].x - x, DOORS[a].y - y) < 1.5f) return; const float lane = x > 0 ? -.40f : .40f; std::vector<V2> way = { DOORS[a] };
        if (a == 4 || b == 4) { const V2 in = { lane, DOORS[a == 4 ? b : a].y }, c[3] = { in, { lane, 21.0f }, { 4.25f, 21.0f } }; for (int i = 0; i < 3; i++) way.push_back(c[a == 4 ? 2 - i : i]); } else { way.push_back({ lane, DOORS[a].y }); if (fabsf(DOORS[a].y - DOORS[b].y) > 1) way.push_back({ lane, DOORS[b].y }); } way.push_back(DOORS[b]); send(who, way, true);
    }
    void chaos() {                                           // more of it on every day
        blink = std::max(0.f, blink - DT); for (size_t i = 0; i < smoke.size();) if ((smoke[i].t += DT) > QlSmoke::LIFE) smoke.erase(smoke.begin() + i); else i++;
        for (size_t i = 0; i < runs.size();) { QlRunner& r = runs[i]; float left_ = r.speed * DT; r.gone += left_; while (r.at < r.way.size() && left_ > 0) { const float dx = r.way[r.at].x - r.x, dy = r.way[r.at].y - r.y, d = hypotf(dx, dy); if (d > .001f) r.dir = atan2f(dy, dx); if (d <= left_) { r.x = r.way[r.at].x; r.y = r.way[r.at].y; left_ -= d; r.at++; } else { r.x += dx / d * left_; r.y += dy / d * left_; left_ = 0; } } if (r.at >= r.way.size()) { if (r.door) tell(QN_SLAM); runs.erase(runs.begin() + i); } else i++; }
        const QlChaos& c = QL_CHAOS[day]; const bool in = phase == DESK || phase == SITTING; if (c.who.empty() || !(in || phase == WALK) || (in ? minute < c.from : y < 8)) return; const float gap = in ? c.desk : c.walk;
        if (gap > 0 && (runAt -= DT) <= 0) { runAt = gap * g.r(.6f, 1.4f); const int n = day == 4 ? 1 + g.i(3) : 1, to = g.i(2) ? 1 : -1; for (int i = 0; i < n; i++) { const int who = c.who[g.i((int)c.who.size())]; if (in) rush(who, to, i * g.r(.7f, 1.1f)); else dash(who); if (who < QC_PLUMBER && day >= 2 && g.i(4) == 0) tell(QN_SCREAM, "", who); } }
        if (c.shots > 0 && (shotAt -= DT) <= 0) { shotAt = c.shots * g.r(.4f, 1.6f); const int kind = g.i(6) == 0 ? 0 : 1 + g.i(2); blink = kind ? .10f : .25f; if (!kind) { shake = std::max(shake, .5f); if (phase == DESK) shaken(.4f); } tell(QN_SHOTS, "", kind); }
    }
    // ---- the walk
    int boxNear() const { if (phase != WALK) return 0; for (int i = 0; i < 2; i++) { const float dx = 1.05f - x, dy = (i ? QlLevel::POWER_Y : QlLevel::HEAL_Y) - y; if (hypotf(dx, dy) < 1.25f && fabsf(off(atan2f(dy, dx), yaw)) < .9f) return i + 1; } return 0; }   // 1: for the knees, 2: for the suit
    void wallBox() {                                         // a quarter of what it can do, for each push of the button
        const int b = boxNear(); if (!b) return; float &has_ = b == 1 ? knees : power, &left_ = b == 1 ? healLeft : powerLeft; if (left_ <= 0 || has_ >= 99.5f) { tell(QN_EMPTY, "", left_ > 0); boxWait = .8f; return; } const float n = std::min(25.f, std::min(left_, 100 - has_)); has_ += n; left_ -= n; boxWait = .6f; tell(b == 1 ? QN_HEAL : QN_POWER);
    }
    void push() {
        for (int k = 0; k < 2; k++) for (auto& o : L->obs) { if (o.top < .3f) continue; V2 n; const float d = hvObDist(o, x, y, n); if (d < BODY) { x += n.x * (BODY - d); y += n.y * (BODY - d); } }
        for (auto& p : folk) if (!p.gone && p.act < 0) { const float dx = x - p.s.x, dy = y - p.s.y, d = std::max(.001f, hypotf(dx, dy)); if (d < BODY + .24f) { x = p.s.x + dx / d * (BODY + .24f); y = p.s.y + dy / d * (BODY + .24f); } }
    }
    void walk() {
        look(); cane(); const bool can = !stuck && wipe <= 0 && stepLeft > 0; const float sp = can ? SPEED * (.45f + .9f * fabsf(sinf(bob * PI_))) : 0, k = std::min(1.f, 6 * DT);
        vx += (cosf(dir) * sp - vx) * k; vy += (sinf(dir) * sp - vy) * k; const float ox = x, oy = y; x += vx * DT; y += vy * DT; push(); pace = hypotf(x - ox, y - oy) / DT; if (can) { bob += DT * PACE; stepLeft -= DT * PACE; if (stepLeft <= 0) { stepLeft = 0; bob = roundf(bob); steps++; tell(QN_STEP); } }
        if (can && pace < .04f) { bump += DT; if (bump > .7f) { bump = -5; tell(QN_WALL); } } else bump = std::min(bump + (bump < 0 ? DT : 0), 0.f);
        onFoot += DT; if (!hello && onFoot > 5) { hello = true; tell(QN_VOICE, QL_HELLO[day]); } boxWait = std::max(0.f, boxWait - DT); if (use && boxWait <= 0) wallBox();
        still = pace > .06f || swing >= 0 ? 0 : still + DT;   // the moment between two steps is not a rest
        if (pace > .06f) { knees = std::max(0.f, knees - pace * DT * (power > 0 ? 2.6f : 4.3f)); power = std::max(0.f, power - pace * DT * 2); } else if (stuck || still > .9f) knees = std::min(100.f, knees + DT * (stuck ? 17 : 11)); if (!stuck && knees <= 0) { stuck = true; tell(QN_STUCK); } if (stuck && knees > 42) stuck = false;
        for (auto& d : L->doors) { const float r = hypotf(d.x - x, d.y - y), how = clampv(d.how + (r < 1.9f ? .62f : r > 2.6f ? -.62f : 0.f) * DT, 0.f, 1.f); if (how != d.how) { if (d.how <= 0) tell(QN_DOOR); L->open(d, how); } }
        for (auto& p : folk) {
            if (p.gone) continue; const float dx = p.s.x - x, dy = p.s.y - y, r = hypotf(dx, dy); const bool sees = fabsf(off(atan2f(dy, dx), yaw)) < .55f && L->far_({ x, y, eye }, norm(V3{ dx, dy, 0 }), r) > r - .1f;
            if (p.s.who == QC_SUIT) { if (p.act >= 0) trick(p, sees); else { if (sees && fog < .55f && wipe <= 0 && r < 9.5f) seen += DT; if (seen > .5f || (sees && r < 3.4f) || r < 1.8f) { p.act = 0; suit = true; tell(QN_THROW); } } }
            else if (!p.said && p.s.says && r < 1.75f && ((sees || (p.s.who == QC_CRAB && r < 1.5f)) || r < 1.0f)) { p.said = true; tell(QN_TALK, p.s.says, p.s.who); }
        }
        const float r = hypotf(QlLevel::SIT_X - x, QlLevel::SIT_Y - y); if (r < .62f || (r < 1.3f && use)) { phase = SITTING; sit = 0; x0 = x; y0 = y; yaw0 = yaw; vx = vy = pace = 0; tell(QN_SIT); } use = false;
    }
    void sitDown() { sit = std::min(1.f, sit + DT / 3.2f); const float a = smooth(0, .55f, sit), b = smooth(.45f, 1, sit); x = mixf(x0, QlLevel::SIT_X, a); y = mixf(y0, QlLevel::SIT_Y, a); yaw = yaw0 + off(-PI_ / 2, yaw0) * a; eye = mixf(QlLevel::EYE_UP, QlLevel::EYE_SIT, b); if (sit >= 1) { phase = DESK; yaw = -PI_ / 2; fog = std::min(fog, .4f); tell(QN_SEATED); } }

    // ---- the work
    Box spot(int prop) const { return desk.spot(prop); }     // what the hand can touch, in the units of the desk
    V2 mid(int prop) const { const Box b = spot(prop); return { b.x + b.w / 2.f, b.y + b.h / 2.f }; }
    static int toolOf(int prop) { return prop == QP_YES ? QH_YES : prop == QP_NO ? QH_NO : prop == QP_PEN ? QH_PEN : prop == QP_STAPLER ? QH_STAPLE : -1; }
    static constexpr int SLOT[5] = { QH_POINT, QH_PEN, QH_YES, QH_NO, QH_STAPLE };   // the keys 1 to 5
    void slot(int i) { if (phase != DESK || cramp > 0 || busy > 0 || reach > 0 || lens || tool == SLOT[i]) return; tool = SLOT[i]; busy = .15f; stiff += .02f; tell(QN_TAKE); idle = 0; }
    bool overPaper() const { return paper && slide <= 0 && hx > PX && hy > PY && hx < PX + QlSheet::W && hy < PY + QlSheet::H; }
    float shaking() const { return (1.0f + 6.5f * stiff * stiff + 3.0f * jitter) * (cramp > 0 ? 1.8f : 1); }
    void take() { if (paper || leaving || took >= (int)queue.size()) return; paper = std::make_unique<QlSheet>(); paper->print(QL_FORMS[queue[took++]]); slide = 1; slideX = desk.item[QP_IN].x; slideY = desk.item[QP_IN].y - 8; tell(QN_PAPER); }
    void once(int which, const char* s) { if (told_[which]) return; told_[which] = true; tell(QN_THINK, pick(s, g)); }   // only the first time every day
    void file(int tray) {
        if (!paper || slide > 0) return; if (paper->pins) { tell(QN_TUG); tell(QN_THINK, pick(QL_HOLDS, g)); busy = .2f; return; } const str w = paper->wrong(tray); leaving = std::move(paper); slide = 1; const Box b = spot(QP_OUT0 + tray); slideX = b.x + b.w / 2.f; slideY = b.y + b.h / 2.f - 4; if (w.empty()) good++; else bad++; tell(w.empty() ? QN_GOOD : QN_BAD, w, tray); stiff += .03f;
    }
    // ---- the things on the desk, with the bare hand
    void drink() {
        QlItem& q = desk.item[QP_MUG]; busy = .5f; if (q.lies) { q.lies = 0; tell(QN_SET); return; } if (desk.coffee <= .02f) { q.lies = 2; tell(QN_SET); tell(QN_THINK, QL_NOCOFFEE); return; }
        cups++; desk.coffee = std::max(0.f, desk.coffee - .2f); sharp = 16; jitter = std::min(1.f, jitter + .55f); minute += 2; tell(QN_COFFEE); desk.put(QP_MUG, q.x + g.r(-4, 4), q.y + g.r(-4, 4)); wet();
    }
    void pill() { QlItem& q = desk.item[QP_PILLS]; if (q.lies) { q.lies = 0; busy = .3f; tell(QN_SET); return; } tell(QN_PILL, "", pills % 3); if (pills++ % 3 == 2) { stiff = .05f; minute += 4; } busy = .4f; }
    void wet() { const QlItem& q = desk.item[QP_MUG]; if (q.lies) return; if (paper && slide <= 0 && Box{ (int)PX, (int)PY, QlSheet::W, QlSheet::H }.in((int)q.x, (int)q.y)) paper->ring((int)(q.x - PX), (int)(q.y - PY), (u32)g.i(1000)); else desk.ring(g); }   // it leaves a ring wherever it stood
    void knock(int p, float dir) { const bool spilled = desk.knock(p, dir, g); tell(QN_KNOCK, "", p); if (spilled) once(5, QL_SPILLED); else once(6, QL_KNOCKED); }
    void moving(float px_, float py_) {                      // the button is down: he moves what he has taken, or wipes over the desk and pushes what is in the way
        const bool on = down && tool == QH_POINT && !lens && cramp <= 0 && reach <= 0; const float dx = hx - px_, dy = hy - py_, d = hypotf(dx, dy), speed = d / DT;
        if (held >= 0) {
            QlItem& q = desk.item[held]; if (on) { heldFor += d; if (heldFor > 14) { q.z = 14; q.vz = 0; desk.put(held, q.x + dx, q.y + dy); if (speed > 2600 && q.lies != 1) { const int p = held; held = -1; knock(p, atan2f(-dy, dx)); } } return; }
            const int p = held; held = -1; if (heldFor <= 14) { if (p == QP_MUG) drink(); else pill(); } else { tell(QN_SET); if (p == QP_MUG) wet(); } return;
        }
        if (!on || d < .05f || overPaper()) return; for (int p : { QP_MUG, QP_PILLS, QP_PEN, QP_STAPLER, QP_YES, QP_NO }) { QlItem& q = desk.item[p]; if (fabsf(q.x - hx) > q.w * .42f || fabsf(q.y - hy) > q.d * .42f || (q.x - hx) * dx + (q.y - hy) * dy <= 0) continue; desk.put(p, q.x + dx, q.y + dy); q.turn -= dx * .004f; if (QlThings::tall(p) && speed > 2600 && !q.lies) knock(p, atan2f(-dy, dx)); }
    }
    void thingsGoOn() {                                      // whatever moves by itself on the desk
        desk.step(DT); tinyGoesOn(); calling(); if (readT > 0 && (readT -= DT) <= 0) { const int m = desk.most(); if (m >= 0 && visitor >= 0 && visitAct < 0) { told_[7] = true; tell(QN_TALK, visitor == QC_KEVIN ? "Mrrrb. Nice table." : visitor == QC_HAT ? "Mmmf! Mmmf table!" : QL_DESKTALK[m], visitor); } }
        const bool thinks = idle > 5 && paper && !lens && !nap && tool != QH_PEN && reach <= 0, stamping = (tool == QH_YES || tool == QH_NO) && rest > .5f; rest = clampv(rest + (thinks || (stamping && hypotf(hx - HAND_X, hy - HAND_Y) < 90) ? DT / .9f : -DT / .5f), 0.f, 1.f);
    }
    void shaken(float how) { const int fell = desk.jump(how, g); if (fell >= 0) tell(QN_KNOCK, "", fell); }
    // ---- the small one
    void tinyGoesOn() {
        QlTiny& T = tiny; if (!T.there()) return; T.t += DT; const QlItem& mug = desk.item[QP_MUG]; auto passed_ = [&](float w) { return T.t >= w && T.t - DT < w; };
        switch (T.state) {
        case QlTiny::WAITS: T.seen = lens && hypotf(lx - T.x, ly - T.y + 20) < 36 ? T.seen + DT : 0; if (T.seen > .6f || minute > 440) { T.state = QlTiny::ACTS; T.t = 0; if (T.seen > 0) tell(QN_THINK, QL_TINYSEEN[0]); } break;
        case QlTiny::ACTS: if (passed_(QlTiny::DUD + .35f)) tell(QN_DUD); if (passed_(QlTiny::STARE + .4f) && lens) tell(QN_THINK, QL_TINYSEEN[1]); if (passed_(QlTiny::POP)) { tell(QN_TINYPOP); for (int i = 0; i < 12; i++) desk.puff({ T.x + g.r(-6, 6), T.y + g.r(-3, 5), 4 }, 7, g, 12); } if (T.t > QlTiny::GO) { T.state = QlTiny::RUNS; T.t = 0; } break;
        case QlTiny::RUNS: { const bool there_ = hypotf(mug.x - T.homeX, mug.y - T.homeY) < 16; if (!T.towards(T.again ? QlTiny::behind(mug.x, mug.y) : QlTiny::behind(T.homeX, T.homeY), DT)) break; if (!there_ && !T.again) { T.state = QlTiny::LOOKS; T.t = 0; if (lens) tell(QN_THINK, QL_TINYSEEN[3]); break; }
            T.state = QlTiny::GONE; gag = true; desk.mark({ QK_SCORCH, (int)T.x, (int)T.y, 0, 5 }); for (int i = 0; i < 5; i++) desk.puff({ T.x, T.y, 6 }, 5, g, 10); if (T.ink) tell(QN_THINK, QL_TINYSTAMPED); else if (lens) tell(QN_THINK, QL_TINYSEEN[2]); break; }
        case QlTiny::LOOKS: T.dir = sinf(T.t * 6) > 0 ? 1.f : -1.f; if (T.t > 1.5f) { T.state = QlTiny::RUNS; T.again = true; T.t = 0; } break; }
    }
    // ---- the call. The bomb goes off where he is, and comes out here
    V3 earpiece() const { const QlItem& q = desk.item[QP_PHONE]; return { q.x + 12, q.y - 26, 46 }; }
    void calling() {
        offHook = std::max(0.f, offHook - DT); if (callT < 0) return; callT += DT; const bool near_ = day == 3; if (passed(callT, .3f)) tell(QN_CALL, QL_CALL[near_]); if (passed(callT, CALLPOP)) tell(QN_CALLPOP); if (passed(callT, CALLPOP + .9f)) tell(QN_CALLCOUGH); if (passed(callT, CALLRUN)) tell(QN_CALLSTEPS, "", near_);
        if (callT > CALLPOP && callT < CALLPOP + 4.5f) { if ((int)(callT * 16) != (int)((callT - DT) * 16)) desk.puff(earpiece(), 15, g, 60); smoked = std::min(1.f, smoked + DT / 2.6f); }
        if (near_ && passed(callT, CALLPAST)) { send(QC_SUIT, { { 1.3f, MAN_Y + .1f }, { 9.7f, MAN_Y + .1f } }, false); if (!runs.empty() && runs.back().who == QC_SUIT) runs.back().cord = true; poof(3.2f, MAN_Y); } if (passed(callT, near_ ? CALLEND + 1 : CALLEND)) { tell(QN_THINK, QL_CALLOVER[near_]); gag = true; } if (callT > CALLEND + 6) hangUp();
    }
    void hangUp() { gag = true; callT = -1; tell(QN_HANGUP); }
    void answer() { ringing = 0; if (caller == QC_SUIT) callT = 0; else { offHook = 4; tell(QN_PHONE); } caller = -1; }
    // a stamp or a staple that does not hit the paper. The desk keeps it
    void onDesk() {
        const float y = std::max(hy, QlThings::BACK + 4); const int kind = tool == QH_YES ? QK_YES : tool == QH_NO ? QK_NO : QK_STAPLE; desk.mark({ kind, (int)hx, (int)y, (int)(100 * g.r(-.2f, .2f)), g.i(1000) }); busy = .32f; stiff += .05f; tell(kind == QK_STAPLE ? QN_STAPLE : QN_STAMP); once(kind - QK_YES, QL_ONTABLE[kind - QK_YES]);
    }
    bool stampThing(int p) {                                 // each of them gets one stamp of each color. After that a click does what it always does
        if (tiny.there() && hypotf(hx - tiny.x, hy - tiny.y) < 30) { tiny.ink = suitInk = tool; tiny.state = QlTiny::RUNS; tiny.t = 0; busy = .32f; tell(QN_STAMP); desk.mark({ tool == QH_YES ? QK_YES : QK_NO, (int)hx, (int)hy, 5, g.i(1000) }); return true; }
        if (rest > .5f && hypotf(hx - HAND_X, hy - HAND_Y) < 44) { desk.handInk = tool; busy = .32f; tell(QN_STAMP); once(4, QL_ONHAND); return true; }
        if ((p != QP_MUG && p != QP_PILLS && p != QP_PHONE) || (p == QP_PHONE && ringing > 0) || desk.ink[p] == tool) return false; desk.ink[p] = tool; desk.item[p].vz = 40; busy = .32f; tell(QN_STAMP); once(3, QL_ONTHING); return true;
    }
    void act() {                                             // a click, where the hand is
        const int p = desk.at(hx, hy); if (cramp > 0 || busy > 0 || reach > 0) return; if ((tool == QH_YES || tool == QH_NO) && stampThing(p)) return;
        if (p == QP_IN) { take(); return; } if (p >= QP_OUT0 && p <= QP_OUT2) { file(p - QP_OUT0); return; }
        if (toolOf(p) >= 0) { tool = tool == toolOf(p) ? QH_POINT : toolOf(p); busy = .15f; stiff += .02f; tell(QN_TAKE); return; }
        if (p == QP_PILLS || p == QP_MUG) { if (down && tool == QH_POINT) { held = p; heldFor = 0; } else if (p == QP_MUG) drink(); else pill(); return; }   // with the bare hand one can also move them, so it waits for the button to go up
        if (p == QP_PHONE) { if (callT >= 0) { if (callT > CALLEND) { hangUp(); tell(QN_THINK, QL_HANGUP); } return; } if (ringing > 0) { reach = 2.6f; tell(QN_REACH); } else tell(QN_THINK, "The telephone. Nobody is in it."); return; }
        if (!overPaper()) { if (slide <= 0 && (tool == QH_YES || tool == QH_NO || tool == QH_STAPLE)) onDesk(); return; } const int a = (int)(hx - PX), b = (int)(hy - PY);
        if (tool == QH_POINT && paper->pins) { busy = .22f; tell(QN_TUG); if (++paper->pulls >= 3) { paper->pins = paper->pulls = 0; paper->tear(a, b); tell(QN_TEAR); tell(QN_THINK, pick(QL_LOOSE, g)); } return; }
        if (tool == QH_YES || tool == QH_NO) { paper->press(tool == QH_YES ? QS_YES : QS_NO, a, b, g.r(-.16f, .16f), (u32)g.i(1000)); busy = .32f; stiff += .09f; tell(QN_STAMP); if (isLast(paper->f)) die(); }
        else if (tool == QH_STAPLE) {                        // at the corner he lifts it a bit. Anywhere else, or when everything shakes, it goes into the desk as well
            paper->staple(a, b); busy = .32f; stiff += .11f; tell(QN_STAPLE); if (shake > .2f || hypotf((float)a - QlSheet::CORNER, (float)b - QlSheet::CORNER) >= 24) { paper->pins++; paper->pulls = 0; desk.mark({ QK_STAPLE, (int)hx, (int)hy, 0, g.i(1000) }); tell(QN_THINK, pick(QL_PINNED, g)); }
        }
    }
    void events() {
        while (nextEvent < plan.size() && plan[nextEvent].minute <= minute) {
            const QlEvent& e = plan[nextEvent++]; switch (e.kind) {
            case QE_TANNOY: tell(QN_TANNOY, e.s); break; case QE_THINK: tell(QN_THINK, e.s); break; case QE_SHAKE: shake = 2.4f; tell(QN_SHAKE); shaken(1); break; case QE_TINY: tiny.begin(desk.item[QP_MUG]); break; case QE_FLASH: flash = 2.2f; tell(QN_FLASH); break; case QE_ALARM: alarm = true; tell(QN_ALARM); break; case QE_CALM: alarm = false; break;
            case QE_RUN: rush(e.who < 0 ? -e.who - 10 : e.who, e.who < 0 ? -1 : 1); break; case QE_RING: ringing = 15; caller = e.who == QC_SUIT ? QC_SUIT : -1; tell(QN_RING); break; case QE_VISIT: visitor = e.who; visitAct = -1; if (!told_[7] && e.who != QC_SUIT) readT = 3; break;
            case QE_GONE: if (visitor == QC_SUIT) { visitAct = 0; visitWord = e.s; suit = gag = true; tell(QN_THROW); } else { visitor = -1; if (e.s) tell(QN_THINK, e.s); } break; }
        }
        if (visitor == QC_SUIT && visitAct >= 0) { visitAct += DT; if (passed(visitAct, QlTrick::POOF)) poof(MAN_X, MAN_Y); if (visitAct >= QlTrick::RUNS) { visitor = -1; visitAct = -1; tell(QN_COUGH); if (visitWord) tell(QN_THINK, visitWord); send(QC_SUIT, { { MAN_X, MAN_Y }, { 9.7f, MAN_Y + .2f } }, false); } }
    }
    // ---- the end of the week. It begins with a stamp on form 65, and if he never gets there the form comes to him
    static bool isLast(const QlForm* f) { return f && f->day == QL_DAYS - 1 && !strcmp(f->no, "65"); }
    void die() {
        last.assign(QL_LAST, QL_LAST + QL_LASTS); if (const int m = desk.most(); m >= 0) last.insert(last.begin() + 2, QL_DESKSPEECH[m]); held = -1; callT = -1; offHook = rest = 0; tiny.state = QlTiny::NONE;   // he has had time to look at the desk
        phase = DYING; dieT = 0; fallT = -1; lines = 0; lineT = 0; manX = MAN_X; runs.clear(); smoke.clear(); visitor = -1; alarm = nap = lens = down = false; ringing = reach = cramp = blink = flash = 0;
    }
    void lastForm() {
        slept = !took; if (!paper || !isLast(paper->f)) { skipped = std::max(0, (int)queue.size() - took + (paper != nullptr) - 1); took = (int)queue.size(); leaving.reset(); paper = std::make_unique<QlSheet>(); for (auto& f : QL_FORMS) if (isLast(&f)) paper->print(f); }
        slide = 0; tool = QH_YES; hx = cx = (float)PX + QlSheet::STAMP.x + 41; hy = cy = (float)PY + QlSheet::STAMP.y + 23; paper->press(QS_YES, QlSheet::STAMP.x + 41, QlSheet::STAMP.y + 23, .05f, 7); busy = .32f; tell(QN_STAMP); die();
    }
    void dying() {
        dieT += DT; busy = std::max(0.f, busy - DT); desk.step(DT); smoked = std::max(0.f, smoked - DT / 2); { const float want = fallT > 14 ? 1 : fallT > 0 ? .16f : .06f; fog += (want - fog) * DT * 1.5f; }   // for once he can see everything
 if (passed(dieT, COMES)) poof(MAN_X, MAN_Y); const bool skip = click; click = false;
        if (fallT < 0) {                                     // he talks. A click makes it shorter
            if (dieT < 1.5f) return; lineT = std::max(0.f, lineT - DT); if (skip && lines && lineTime(lines - 1) - lineT > .8f) lineT = 0; if (lineT > 0) return; if (lines < (int)last.size()) { lineT = lineTime(lines); tell(QN_LAST, last[lines++]); } else { fallT = 0; tell(QN_HEART); if (paper) paper->press(QS_YES, QlSheet::STAMP.x - 30, QlSheet::STAMP.y - 34, .55f, 11); busy = .32f; } return;
        }
        fallT += DT; if (passed(fallT, THUD)) { shake = .5f; tell(QN_THUD); } if (passed(fallT, SEQUEL)) tell(QN_SEQUEL); if (passed(fallT, LAUGH)) tell(QN_LAUGH); if (passed(fallT, THROW)) tell(QN_THROW); if (passed(fallT, THROW + QlTrick::POOF)) poof(manX, MAN_Y); if (passed(fallT, THROW + QlTrick::RUNS)) tell(QN_COUGH);
        if (fallT > THROW + QlTrick::RUNS) manX += QlTrick::SPEED * DT; if (fallT > .5f && fallT < THUD + 2) { hy += DT * 46 * smooth(.5f, 2, fallT); hx += DT * 12; } if (passed(fallT, FLAT)) tell(QN_FLAT); if (fallT >= END) { phase = OVER; tell(QN_FIVE); }
    }
    float lineTime(int i) const { return i < (int)last.size() ? 1.8f + .045f * (float)last[i].size() : 0; }
    void work() {
        const bool moved = hypotf(cx - lastX, cy - lastY) > 2.5f || click || down; if (moved) { lastX = cx; lastY = cy; }
        const bool empty = !paper && !leaving && took >= (int)queue.size(); if (empty && !said_) { said_ = true; tell(QN_THINK, QL_EMPTY); } waited = empty ? waited + DT : 0;
        if (moved && !empty) { idle = 0; if (nap) { nap = false; tell(QN_WAKE); } } else idle += DT; const bool awake = callT >= 0 || (caller == QC_SUIT && ringing > 0) || (tiny.there() && tiny.state != QlTiny::WAITS);   /* nobody sleeps through that */ if (awake) idle = std::min(idle, 10.f); if (!nap && !awake && (idle > 18 || waited > 5)) { nap = true; naps++; tell(QN_NAP); }
        const float speed = nap ? (empty ? 42.f : 15.f) : 1.6f; minute += speed * DT; if (nap) napped += speed * DT; events();
        busy = std::max(0.f, busy - DT); jitter = std::max(0.f, jitter - DT / 40); sharp = std::max(0.f, sharp - DT); stiff = std::min(1.f, stiff + DT * (down && tool == QH_PEN ? .03f : .0016f));
        if (cramp > 0) { cramp -= DT; if (cramp <= 0) stiff = .62f; } else if (stiff >= 1) { cramp = 2.4f; tell(QN_CRAMP); } if (ringing > 0) { ringing -= DT; if (reach > 0) { reach -= DT; if (reach <= 0) answer(); } else if (ringing <= 0) tell(QN_MISSED); }
        if (slide > 0) { slide = std::max(0.f, slide - DT / .45f); if (slide <= 0) leaving.reset(); }
        // the hand goes where the mouse is, and never quite arrives. The other hand has the glass
        const float T = (float)t, A = shaking(), nx = (bNoise(T * 9, 1, 550) - .5f) * 2.6f * A, ny = (bNoise(T * 8.3f, 7, 551) - .5f) * 2.6f * A, k = std::min(1.f, DT / .055f); const float px_ = hx, py_ = hy; if (reach > 0) { hx += (desk.item[QP_PHONE].x - 10 - hx) * DT * 1.2f; hy += (desk.item[QP_PHONE].y + 6 - hy) * DT * 1.2f; } else if (busy <= 0 && cramp <= 0 && !lens) { hx += (cx + nx - hx) * k; hy += (std::max(cy, QlThings::BACK + 2) + ny - hy) * k; } else if (lens) { hx += (430 - hx) * DT * 5; hy += (236 - hy) * DT * 5; }
        if (lens) { lx += (cx + nx * .35f - lx) * k; ly += (cy + ny * .35f - ly) * k; } if (click) { if (lens) lens = false; else act(); } click = false;
        moving(px_, py_); if (tool == QH_PEN && down && !lens && slide <= 0 && busy <= 0 && cramp <= 0) { if (!inked) { penX = hx; penY = hy; } else if (overPaper()) { paper->line(px_ - PX, py_ - PY, hx - PX, hy - PY); penX = hx; penY = hy; } else if (hypotf(hx - penX, hy - penY) > 2.5f) { desk.mark({ QK_LINE, (int)roundf(penX), (int)roundf(penY), (int)roundf(hx), (int)roundf(hy) }); penX = hx; penY = hy; if (desk.count(QK_LINE) > 9) once(8, QL_ONTABLE[3]); } inked = true; } else inked = false;
        thingsGoOn(); if (phase == DYING) return; if (day == QL_DAYS - 1 && minute >= 470) { lastForm(); return; }
        if (minute >= 480) { phase = OVER; tell(QN_FIVE); }
    }
    void tick() {
        t += DT; fog = std::min(1.f, fog + DT * (phase == DESK ? .012f : .021f)); if (wipeKey && wipe <= 0) { wipe = 1.5f; wipes++; tell(QN_WIPE); } wipeKey = false; if (wipe > 0) { wipe -= DT; if (wipe <= 0) fog = .04f; if (wipe < .3f) smoked = 0; }
        shake = std::max(0.f, shake - DT); flash = std::max(0.f, flash - DT); chaos();
        switch (phase) { case TRAM: ride(); break; case WALK: walk(); break; case SITTING: sitDown(); break; case DESK: work(); break; case DYING: dying(); break; }
    }
    void step(float dt) { spun += dt; bool any_ = false; while (spun >= DT) { spun -= DT; tick(); any_ = true; } if (any_) click = use = wipeKey = tapKey = false; }
};

// ------------------------------------------------------------------ somebody who knows the job, for the tests
struct QlBot {
    size_t at = 0; int part = 0; float wait = 0;
    void walk(QlGame& G) {                                   // through the doors, along both corridors, around the desk of the guard and whoever stands there
        static const V2 WAY[] = { { 0, 0 }, { 0, 3.2f }, { 0, 7 }, { 0, 10.4f }, { 0, 21.0f }, { 8.65f, 21.35f }, { 8.65f, 23.4f }, { 6.9f, 24.2f }, { 5.4f, 24.0f } }; if (G.phase != QlGame::WALK) return; while (at < 8 && hypotf(WAY[at].x - G.x, WAY[at].y - G.y) < .55f) at++;
        const float a = QlGame::off(atan2f(WAY[at].y - G.y, WAY[at].x - G.x), G.yaw); G.tapDir = G.yaw + clampv(a, -.58f, .58f); G.tapKey = G.swing < 0 && G.stepLeft <= 0; G.wipeKey = G.fog > .7f;
    }
    bool go(QlGame& G, float x, float y, float near_ = 7) { G.cx = x; G.cy = y; return hypotf(G.hx - x, G.hy - y) < near_ && G.busy <= 0; }
    bool at_(QlGame& G, int prop, float near_) { const V2 m = G.mid(prop); return go(G, m.x, m.y, near_); }
    bool grab(QlGame& G, int prop) { if (G.tool == QlGame::toolOf(prop)) return true; if (at_(G, prop, 12)) G.click = true; return false; }
    bool bare(QlGame& G) { if (G.tool == QH_POINT) return true; G.slot(0); return false; }
    void stroke(QlGame& G, float x0, float y0, float x1, float y1) { const float X = QlGame::PX, Y = QlGame::PY; if (part == 0) { G.down = false; if (go(G, X + x0, Y + y0)) part = 1; } else { G.down = true; if (go(G, X + x1, Y + y1)) { part = 0; G.down = false; } } }
    void work(QlGame& G) {
        G.down = false; if (G.phase != QlGame::DESK || G.slide > 0 || G.cramp > 0) return; if (G.stiff > .8f) { if (bare(G) && at_(G, QP_PILLS, 12)) G.click = true; return; } if (G.ringing > 0 && G.caller == QC_SUIT) { if (G.reach <= 0 && bare(G) && at_(G, QP_PHONE, 14)) G.click = true; return; } if (G.smoked > .5f) G.wipeKey = true;
        if (!G.paper) { if (G.took < (int)G.queue.size() && at_(G, QP_IN, 14)) G.click = true; return; } if (G.paper->pins) { if (bare(G) && go(G, QlGame::PX + 20, QlGame::PY + 60)) G.click = true; return; } const QlSheet& p = *G.paper; const QlForm& f = *p.f; const float X = QlGame::PX, Y = QlGame::PY;
        if (f.stamp && !p.stamp) { if (grab(G, f.stamp == QS_YES ? QP_YES : QP_NO) && go(G, X + 217, Y + 193)) G.click = true; return; }
        if (f.tick && (f.tick == 1 ? p.inYes : p.inNo) < 6) { if (grab(G, QP_PEN)) { const Box& b = f.tick == 1 ? QlSheet::YES : QlSheet::NO; stroke(G, b.x + 2.f, b.y + 4.f, b.x + 12.f, b.y + 11.f); } return; }
        if (f.sign && !p.isSigned()) { if (grab(G, QP_PEN)) stroke(G, 30, 212, 130, 212); return; } part = 0;
        if (f.staple && !p.stapled) { if (grab(G, QP_STAPLER) && go(G, X + 20, Y + 20)) G.click = true; return; }
        if (at_(G, QP_OUT0 + f.tray, 16)) G.click = true;
    }
};
