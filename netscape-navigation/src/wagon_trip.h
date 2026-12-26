// wagon_trip.h - The Wagon Queen, the rules: one hour after the other from the driveway to Gravyland, and the buffet.
// No window and no sound in here, so the self test can go on hundreds of vacations. The words are in wagon_words.h, the window is in wagon.h.
#pragma once
#include "wagon_words.h"

static const int WG_PACE[3] = { 45, 55, 68 };               // miles in an hour
static const char* const WG_PACENAME[3] = { "Like Grandma", "The speed limit", "Making good time" };
static const float WG_EAT[3] = { .32f, .20f, .09f };        // pounds for each of them in an hour
static const char* const WG_EATNAME[3] = { "The good bag is open", "One each", "\"There is food at home\"" };
static const int WG_FAMILY = 5;                             // number 0 is Dad. Nothing ever happens to Dad

struct WgPerson { str name; float hp = 100; int ill = WI_NONE; bool alive = true; };

// Something that has to be shown before the trip goes on
struct WgNote {
    enum Kind { SAY, ASK, STOP, STONE, DIED, TURNED, THERE, LOST } kind = SAY;   // LOST: it ends right here, at a stop
    str text; const WgEvent* ev = nullptr; int who = -1, other = -1, stop = -1; WgGrave stone;
};

struct WgTrip {
    WgPerson who[WG_FAMILY]; int job = 0, cash = 0, pace = 1, eat = 1, hour = 8, day = 1, hours = 0, next = 1, here = 0;   // next: the stop ahead; here: the stop they are at, or -1
    float miles = 0, morale = 80, gas = 0, snacks = 0, patience = 0; int underwear = 0, tires = 0; float feet = 3;
    std::deque<WgNote> notes; std::vector<u8> used; std::vector<WgGrave> stones; int barks = 0; bool over = false, won = false; Rng g{ 1 };

    void start(int j, const std::vector<str>& names, const std::vector<WgGrave>& old, u64 seed) {
        *this = WgTrip(); g = Rng(seed); job = j; cash = WG_JOBS[j].cash; used.assign(WG_NEVENT, 0); feet = g.r(1.4f, 5.4f);
        who[0].name = "Dad"; for (int i = 1; i < WG_FAMILY; i++) who[i].name = names[i - 1];
        robAt = hash2((int)seed, 1, 77) & 1 ? 1 : 9;         // one of the two gas stations
        stones = old; for (auto& o : WG_OLD) stones.push_back({ o.mile, o.name, o.cause, o.line });
    }
    int alive() const { int n = 0; for (int i = 1; i < WG_FAMILY; i++) n += who[i].alive; return n; }
    int someone(int but = -1) { int v[WG_FAMILY], n = 0; for (int i = 1; i < WG_FAMILY; i++) if (who[i].alive && i != but) v[n++] = i; return n ? v[g.i(n)] : 0; }
    int toGo() const { return std::max(0, WG_STOPS[next].mile - (int)miles); }
    bool desert() const { return miles > 1290 && miles < 1890; }

    // ---- the shop
    float& amount(int ware, float& whole) { if (ware == WS_GAS) return gas; if (ware == WS_SNACKS) return snacks; if (ware == WS_PATIENCE) return patience; whole = (float)(ware == WS_TIRES ? tires : underwear); return whole; }
    int owned(int ware) const { return (int)(ware == WS_GAS ? gas : ware == WS_SNACKS ? snacks : ware == WS_PATIENCE ? patience : ware == WS_TIRES ? tires : underwear); }
    int price(int ware) const { const float p = WG_SHOP[ware].price * WG_SHOP[ware].step * (here < 0 ? 100 : std::max(100, WG_STOPS[here].price)) / 100; return (int)ceilf(p); }   // for one step
    bool buy(int ware) {
        const WgWare& w = WG_SHOP[ware]; const int p = price(ware); if (cash < p || owned(ware) + w.step > w.most) return false;
        cash -= p; float whole; float& a = amount(ware, whole); a += w.step; if (ware == WS_TIRES) tires = (int)a; if (ware == WS_UNDERWEAR) underwear = (int)a; return true;
    }

    // ---- what a few short words do
    str say(str s, int a, int b) const { s = swapAll(s, "{N}", who[std::max(0, a)].name); s = swapAll(s, "{K}", who[std::max(0, b)].name); char f[16]; snprintf(f, sizeof f, "%.1f", feet); return swapAll(s, "{F}", f); }
    bool does(const char* words, int a) {                   // true: ask again
        bool again = false;
        for (auto& w : split(words, ' ')) {
            if (w.empty()) continue; if (w == "!") { again = true; continue; }
            const int n = atoi(w.c_str() + 1);
            switch (w[0]) {
            case 'h': pass(n); break; case 'd': move((float)n); break;
            case 'm': mood((float)n); break; case '$': cash = std::max(0, cash + n); break;
            case 's': snacks = clampv(snacks + n, 0.f, 200.f); break; case 'p': patience = clampv(patience + n, 0.f, 99.f); break;
            case 'u': underwear = clampv(underwear + n, 0, 60); break; case 't': tires = clampv(tires + n, 0, 5); break;
            case 'g': gas = clampv(gas + n, 0.f, 60.f); break; case 'w': hurt(a, (float)-n); break; case 'i': sicken(a, n, false); break;
            }
        }
        if (again && feet > 1) feet = std::max(1.f, feet - g.r(.1f, .9f)); return again;
    }
    void move(float d) {                                    // never past the next stop, and not past something that is still in the way
        if (d > 0 && here >= 0 && WG_STOPS[here].cross >= 0 && !crossed) return;
        miles = clampv(miles + d, 0.f, WG_STOPS[next].mile - 1.f); if (!crossed) here = -1;
    }
    void mood(float n) { morale = clampv(morale + n, 0.f, 100.f); }
    void say(const str& s) { WgNote n; n.text = s; notes.push_back(n); }
    void sicken(int a, int ill, bool tell = true) { if (a < 1 || !who[a].alive) return; const bool was = who[a].ill == ill; who[a].ill = ill; if (!was) { const str s = say(WG_ILLS[ill].starts, a, 0); if (tell) say(s); else said += (said.empty() ? "" : " ") + s; } }
    str said;                                               // what an answer has done to somebody's health
    void hurt(int a, float n) {
        if (a < 1 || !who[a].alive || over) return; WgPerson& p = who[a]; p.hp = std::min(100.f, p.hp - n); if (p.hp > 0) return;
        p.alive = false; p.hp = 0; WgNote d; d.kind = WgNote::DIED; d.who = a; d.stone = { (int)miles, p.name, p.ill ? WG_ILLS[p.ill].name : "the vacation", "" };
        d.text = p.name + " has died of " + d.stone.cause + "."; notes.push_back(d); mood(-14);
    }

    // ---- time goes by
    void pass(int n) {                                      // hours in which nobody drives
        for (int i = 0; i < n; i++) { hours++; hour++; if (hour >= 24) { hour -= 24; day++; } live(.5f); }
    }
    void live(float hard) {                                 // an hour for everybody in the car
        const int n = alive() + 1; const float want = WG_EAT[eat] * n * (hard < 1 ? .6f : 1);
        if (snacks >= want) { snacks -= want; if (eat == 0) mood(.5f); if (eat == 2 && g.ch(.3f)) mood(-1.5f); }
        else { snacks = 0; mood(-3); for (int i = 1; i < WG_FAMILY; i++) hurt(i, 3 * hard); }
        for (int i = 1; i < WG_FAMILY; i++) if (who[i].alive) {
            WgPerson& p = who[i]; if (!p.ill) { hurt(i, -.8f); continue; }
            if (g.ch(WG_ILLS[p.ill].heals * (hard < 1 ? 2.4f : 1))) { p.ill = WI_NONE; say(say(WG_CURES[g.i(3)], i, 0)); continue; }
            hurt(i, WG_ILLS[p.ill].drain * (eat == 2 ? 1.3f : 1) * hard); if (p.ill == WI_DYSENTERY && g.ch(.35f)) underwear = std::max(0, underwear - 1);
        }
    }
    void rest() {                                           // four hours at the side of the road
        for (int i = 1; i < WG_FAMILY; i++) if (who[i].alive) hurt(i, -14); pass(4); mood(3); evening();
    }
    bool isNight() const { return hour >= 21 || hour < 6; }
    void evening() { if (!isNight() || over) return; for (auto& n : notes) if (n.ev == &WG_NIGHT) return; ask(&WG_NIGHT); }
    void ask(const WgEvent* e) { WgNote n; n.kind = WgNote::ASK; n.ev = e; n.who = someone(); n.other = someone(n.who); n.text = say(e->text, n.who, n.other); notes.push_back(n); }
    void morning() {
        if (hour >= 21) day++;
        hour = 8; const int n = alive() + 1; if (underwear >= n) { underwear -= n; } else {
            const int bare = n - underwear; underwear = 0; mood(-3.f * bare); say(num(bare) + (bare == 1 ? " person puts" : " people put") + " on the underwear from yesterday. The windows stay open."); if (g.ch(.12f * bare)) sicken(someone(), WI_DYSENTERY);
        }
        if (day > 4) { mood(-6); say("Day " + num(day) + ". Dad's boss has called every phone booth on the way. One of them rang as you went by."); }
    }
    bool open() const { return !over && notes.empty(); }
    void drive() {                                          // one hour on the road
        if (!open()) return; here = -1; barks = 0;
        if (gas <= .01f) { ask(&WG_EMPTY); return; }
        const float before = miles, way = std::min(WG_PACE[pace] * g.r(.88f, 1.1f), gas * (pace == 2 ? 12.5f : 14.5f)); gas = std::max(0.f, gas - way / (pace == 2 ? 12.5f : 14.5f)); miles += way;
        hours++; hour++; if (hour >= 24) { hour = 0; day++; } live(1);
        for (int i = 1; i < WG_FAMILY; i++) if (who[i].alive && g.ch(pace == 2 ? .34f : .38f)) { barks++; if (patience >= 1) patience -= 1; else { patience = 0; mood(-2.2f); } }
        const float risk = .024f *(eat == 2 ? 1.7f : 1) * (underwear == 0 ? 1.5f : 1);   // and sometimes somebody just gets something
        for (int i = 1; i < WG_FAMILY; i++) if (who[i].alive && !who[i].ill && g.ch(risk)) sicken(i, desert() && g.ch(.5f) ? WI_SUNBURN : g.ch(.22f) ? WI_DYSENTERY : g.ch(.5f) ? WI_SICK : WI_BEE + g.i(3));
        for (auto& s : stones) if (s.mile > before && s.mile <= miles) { WgNote n; n.kind = WgNote::STONE; n.stone = s; notes.push_back(n); }
        const WgStop& s = WG_STOPS[next];
        if (miles >= s.mile) {
            miles = (float)s.mile; here = next;
            if (next == WG_NSTOP - 1) { if (morale > 0) { won = over = true; WgNote n; n.kind = WgNote::THERE; notes.push_back(n); } check_(); return; }
            WgNote n; n.kind = WgNote::STOP; n.stop = next; notes.push_back(n); next++; feet = g.r(1.4f, 5.4f);
        } else if (isNight()) evening();
        else if (g.ch(pace == 2 ? .40f : .33f)) happen();
        check_();
    }
    void leave() {                                          // away from a stop: first what is in the way
        if (here >= 0 && WG_STOPS[here].cross >= 0 && !crossed) { crossed = true; ask(&WG_CROSS[WG_STOPS[here].cross]); return; }
        crossed = false; here = -1; if (isNight()) evening();
    }
    bool crossed = false;
    void happen() {
        std::vector<int> v; for (int pass_ = 0; pass_ < 2 && v.empty(); pass_++) { for (int i = 0; i < WG_NEVENT; i++) { const char w = WG_EVENTS[i].when; if (!used[i] && (w == 'a' || (w == 'f' && pace == 2) || (w == 'd' && desert()))) { v.push_back(i); if (w != 'a') { v.push_back(i); v.push_back(i); } } } if (v.empty()) std::fill(used.begin(), used.end(), (u8)0); }
        const int i = v[g.i((int)v.size())]; used[i] = 1; ask(&WG_EVENTS[i]);
    }

    // ---- an answer. The question has to be the first note; what comes of it is returned
    static int cost(const char* label) { const char* d = strchr(label, '$'); return d ? atoi(d + 1) : 0; }
    bool can(const WgOpt& o) const { return cash >= cost(o.label); }
    str answer(int opt) {
        const WgNote n = notes.front(); notes.pop_front(); const WgOpt& o = n.ev->opts[opt]; said.clear(); str out; bool again = false;
        if (o.out[0].chance == 0) { out = ford(n); }
        else if (!*o.out[0].text && !*o.out[0].does) out = tire();
        else {
            int r = g.i(100), k = 0; while (k + 1 < (int)o.out.size() && r >= o.out[k].chance) r -= o.out[k++].chance;
            again = does(o.out[k].does, n.who); out = say(o.out[k].text, n.who, n.other);
        }
        if (n.ev == &WG_NIGHT && !over) morning();
        if (!said.empty()) out += (out.empty() ? "" : " ") + said;
        if (again && !over) { WgNote q = n; q.text = say(n.ev->text, n.who, n.other); notes.push_front(q); } else if (n.ev != &WG_NIGHT) { evening(); if (n.ev >= WG_CROSS && n.ev < WG_CROSS + 4) { crossed = false; here = -1; } }
        check_(); return out;
    }
    str ford(const WgNote& n) {                             // the deeper, the worse
        if (g.f() > (feet - 1.6f) / 3.4f) { does("h1 m5", 0); return WG_FORD_OK[g.i(2)]; }
        const int k = g.i(2); does(k ? "u-9 s-8 h3 m-8" : "s-26 u-3 h3 m-8", 0); hurt(n.who, 18); return say(WG_FORD_WET[k], n.who, n.other);
    }
    str tire() {
        if (tires > 0) { tires--; does("h1 m-1", 0); return "Dad changes it. He kicks the new one. He kicks it because one has to."; }
        does("h4 m-10", 0); if (cash >= 55) { cash -= 55; return "There is no spare. A man comes by who sells tires for $55. He had been waiting behind the bush."; }
        cash = 0; return "There is no spare. A man comes by who sells tires. He takes everything you have, and looks at the lamp.";
    }
    void check_() {
        if (over || (morale > 0 && alive())) return;
        over = true; WgNote n; n.kind = WgNote::TURNED; n.stone = { std::max(30, (int)miles), "The Vacation", alive() ? "are we there yet" : "nobody left to ask", "" };
        n.text = alive() ? "It is quiet in the car. Dad puts on the blinker. Then he really does turn the car around." : "Dad looks into the mirror. There is only luggage. He turns the car around.";
        for (size_t i = 0; i < notes.size();) if (notes[i].kind == WgNote::DIED) i++; else notes.erase(notes.begin() + i); notes.push_back(n);
    }
    // ---- two ends that are not the morale
    int robAt = -1;                                         // the stop where the robbers come in, -1: they have been there
    void end(const WgGrave& stone, const str& text) {
        over = true; notes.clear(); WgNote n; n.kind = WgNote::LOST; n.stop = here; n.stone = stone; n.text = text; notes.push_back(n);
    }
    void robbed() {                                         // they were seen, and they do not like that
        for (auto& p : who) { p.alive = false; p.hp = 0; }
        end({ (int)miles, "The Whole Family", "being a witness", "" }, "They have killed Dad. Then they went out to the car. Nobody asks if we are there yet.");
    }
    void fell() {
        who[0].alive = false; end({ (int)miles, "Dad", "a photo of himself", "" }, "Dad took one step back, for the frame. It is a very good photo. Nobody else can drive.");
    }
    // the last page: how many points, and for what
    struct Line { str what; int points; };
    std::vector<Line> points() const {
        std::vector<Line> v; int hp = 0; for (int i = 1; i < WG_FAMILY; i++) if (who[i].alive) hp += 200 + (int)(who[i].hp * 2);
        v.push_back({ num(alive() + 1) + " people who are there", hp + 200 }); v.push_back({ "Morale", (int)morale * 6 }); v.push_back({ "Money that is left", cash });
        v.push_back({ "Clean underwear", underwear * 5 }); v.push_back({ "Snacks and patience", (int)(snacks + patience * 2) }); v.push_back({ "Days, " + num(day), -40 * std::max(0, day - 3) }); return v;
    }
    int score() const { int n = 0; for (auto& l : points()) n += l.points; return std::max(0, n) * WG_JOBS[job].tenths / 10; }
};

// ------------------------------------------------------------------ the buffet
// Three shelves go by. The tongs grab what is under them, but not while the man behind the counter looks over his newspaper.
struct WgFood { const char* name; float lb; bool bad; };
enum { WF_HOTDOG, WF_EGG, WF_PIE, WF_JELLO, WF_CHICKEN, WF_SALAD, WF_SHRIMP, WF_OLDEGG, WF_THING, WF_COUNT };
static const WgFood WG_FOODS[WF_COUNT] = { { "hot dog", 1, false }, { "egg", .6f, false }, { "pie", 2.4f, false }, { "jello", 1.2f, false }, { "chicken", 3, false }, { "potato salad", 1.8f, false }, { "green shrimp", 1.5f, true }, { "green egg", .6f, true }, { "something", 2.6f, true } };
static const int WB_W = 280, WB_TOP = 82, WB_STEP = 32;    // the shelves: the first one, and the way to the next
struct WgBuffet {
    struct Item { float x; int row, food; }; std::vector<Item> v; Rng g; float t = 0, snap = 0, busy = 0, gap[3] = {}, look = 0, wait = 3; int n[WF_COUNT] = {}, caught = 0, held = -1; float hx = 140, hy = 100; float lb = 0;
    enum { SECONDS = 20, POCKETS = 28, PRICE = 6, FINE = 5 };
    enum { READS, RUSTLES, LOOKS } man = READS;
    explicit WgBuffet(u64 seed) : g(seed) { for (int r = 0; r < 3; r++) for (float x = 10; x < WB_W; x += g.r(38, 60)) v.push_back({ x, r, food() }); for (float& q : gap) q = g.r(30, 50); }
    int food() { const float r = g.f(); return r < .30f ? WF_SHRIMP + g.i(3) : r < .52f ? WF_HOTDOG : r < .68f ? WF_EGG : r < .78f ? WF_JELLO : r < .86f ? WF_SALAD : r < .95f ? WF_PIE : WF_CHICKEN; }
    static float speed(int row) { return row == 1 ? -52.f : row ? 74.f : 38.f; }
    static int rowY(int row) { return WB_TOP + row * WB_STEP; }
    bool done() const { return t >= SECONDS; }
    enum { NOTHING, GOT, BAD, CAUGHT, MISSED };
    int step(float dt, float mx, float my, bool grab) {
        t += dt; hx = mx; hy = my; busy = std::max(0.f, busy - dt); snap = std::max(0.f, snap - dt); if (snap <= 0) held = -1;
        wait -= dt; if (wait <= 0) { man = man == READS ? RUSTLES : man == RUSTLES ? LOOKS : READS; wait = man == READS ? g.r(2.2f, 4.8f) : man == RUSTLES ? .6f : g.r(1, 1.9f); }
        for (auto& i : v) i.x += speed(i.row) * dt;
        v.erase(std::remove_if(v.begin(), v.end(), [](const Item& i) { return i.x < -24 || i.x > WB_W + 24; }), v.end());
        for (int r = 0; r < 3; r++) { gap[r] -= fabsf(speed(r)) * dt; if (gap[r] <= 0) { gap[r] = g.r(38, 62); v.push_back({ speed(r) > 0 ? -20.f : WB_W + 20.f, r, food() }); } }
        if (!grab || busy > 0) return NOTHING;
        snap = .22f; busy = .32f;
        if (man == LOOKS) { caught++; busy = 1.6f; man = LOOKS; wait = 1.4f; return CAUGHT; }
        for (size_t i = 0; i < v.size(); i++) if (fabsf(v[i].x - mx) < 15 && fabsf(rowY(v[i].row) - 8 - my) < 16) { held = v[i].food; n[held]++; lb += WG_FOODS[held].lb; v.erase(v.begin() + i); return WG_FOODS[held].bad ? BAD : GOT; }
        return MISSED;
    }
    int bad() const { return n[WF_SHRIMP] + n[WF_OLDEGG] + n[WF_THING]; }
    // what it means for the trip
    str finish(WgTrip& p) const {
        const int keep = std::min((int)lb, (int)POCKETS), fine = std::min(p.cash, caught * FINE); p.cash -= fine; p.snacks = std::min(200.f, p.snacks + keep); p.mood(lb > 14 ? 5.f : 2.f);
        str s = "You took " + num((int)lb) + " pounds of food."; if (lb > POCKETS) s += " You could only get " + num((int)POCKETS) + " into your pockets."; if (caught) s += " The man wants $" + num(fine) + " for the look you gave him.";
        p.said.clear(); int ill = 0; for (int i = 0; i < std::min(4, bad()) && ill < 2; i++) if (p.g.ch(.34f)) { p.sicken(p.someone(), WI_DYSENTERY, false); ill++; }
        if (!p.said.empty()) s += " " + p.said; else if (bad()) s += " Some of it was green. So far, nothing."; p.pass(1); p.evening(); p.check_(); return s;
    }
};
