// bios.h - what the computer does before DoorWays: it counts its memory, and with F1 it opens its setup program.
// The setup is a text screen of 80 x 30 letters. A page is a list of rows, see Setup::rows(): add a row there and it can be changed.
// Nothing counts before "Save and exit"; then the computer starts again.
#pragma once
#include "boot.h"

static const double BIOS_MS = 3000, BIOS_QUICK_MS = 1300, BOOT_MS = 4000;   // how long the BIOS counts (also with the quick test), and how long the DoorWays picture always stays
static const char* const BIOS_CPU[] = { "133 MHz", "166 MHz", "200 MHz", "233 MHz", "300 MHz", "900 MHz" };
static const int BIOS_NCPU = 6;
static double biosMs() { return GS.bios.quick ? BIOS_QUICK_MS : BIOS_MS; }

// ------------------------------------------------------------------ the setup program
struct Setup {
    // everything that can be changed, as a copy
    struct Draft { State::Bios b; int res, vol, speed, binny, shift; };
    struct Row {
        const char* name; const char* help;
        int* v = nullptr; std::vector<str> opts;           // one of these, or
        int step = 0;                                      // the clock: so many seconds for each key, or
        str fixed;                                         // something that can only be read
    };
    enum Page { MAIN, STANDARD, FEATURES, HEAT, HEALTH, DISKS };
    enum Ask { NOTHING, SAVE, QUIT, DEFAULTS, PASSWORD, REMARK };
    static const u32 BLUE = 0x0000A8, GRAY = 0xA8A8A8, WHITE = 0xFCFCFC, YELLOW = 0xFCFC54, RED = 0xA80000, CYAN = 0x54FCFC;

    bool on = false; Page page = MAIN; Ask ask = NOTHING; Draft d = {}; int item = 0, row = 0; double since = 0; str typed, remark;

    static Draft now() { return { GS.bios, clampv(GS.res, 0, NMODE - 1), GS.vol, GS.speed, GS.binny != 0, 0 }; }
    void open() { *this = Setup(); on = true; d = now(); since = g_now; screen(0); beep(); }
    static void beep() { sfx(980, 980, .09f, .09f, WV_SQR); }
    static void screen(int mode) { if (MODES[mode].w == SW) return; setMode(mode); g_modeAt = g_now; sfx(170, 60, .06f, .22f, WV_NOISE); }   // the relay in the monitor
    void close(bool save) {
        if (save) { GS.bios = d.b; GS.res = d.res; GS.vol = d.vol; GS.speed = d.speed; GS.binny = d.binny; g_clockShift = dayWrap(g_clockShift + d.shift); saveState(); }
        on = false; screen(clampv(GS.res, 0, NMODE - 1));
    }
    void to(Page p) { page = p; row = 0; since = g_now; const auto R = rows(); while (row < (int)R.size() && !free_(R[row])) row++; }
    static bool free_(const Row& r) { return r.v || r.step; }

    // ---- the pages
    int clock() const { return dayWrap(osSeconds() + d.shift); }
    static std::vector<str> onOff() { return { "Disabled", "Enabled" }; }
    int degrees() const { static const int C[BIOS_NCPU] = { 38, 44, 52, 63, 88, 412 }; return C[clampv(d.b.cpu, 0, BIOS_NCPU - 1)]; }
    std::vector<Row> rows() {
        std::vector<Row> v; const int t = clock(); char q[32];
        auto pick = [&](const char* n, int* p, std::vector<str> o, const char* h) { Row r; r.name = n; r.help = h; r.v = p; r.opts = std::move(o); v.push_back(r); };
        auto read = [&](const char* n, const str& s) { Row r; r.name = n; r.help = ""; r.fixed = s; v.push_back(r); };
        auto time = [&](const char* n, int step, int value) { Row r; r.name = n; r.help = "The time in DoorWays. Outside the window it gets dark accordingly."; r.step = step; snprintf(q, sizeof q, "%02d", value); r.fixed = q; v.push_back(r); };
        if (page == STANDARD) {
            time("Clock, hours", 3600, t / 3600); time("Clock, minutes", 60, t / 60 % 60);
            read("Year", "1997. There is no other one in the list");
            pick("Picture", &d.res, { "640 x 480", "800 x 600", "1024 x 768" }, "The size of the DoorWays desktop. This program has only one size.");
            pick("Loudspeakers", &d.vol, { "Off", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10" }, "At 10 the neighbors know which page you are on.");
            pick("Modem", &d.speed, { SPEED_NAMES[0], SPEED_NAMES[1], SPEED_NAMES[2] }, "You pay by the minute, not by the picture.");
            read("Memory", "32768K. It remembers you");
        } else if (page == FEATURES) {
            pick("Quick self test", &d.b.quick, onOff(), "Counts the memory by looking at it.");
            pick("Boot sequence", &d.b.order, { "Door", "Window, Door", "Wall, Window, Door" }, "Where the computer looks for a system first. It is behind the door.");
            pick("Look for friends", &d.b.friends, onOff(), "Disabled saves time. Enabled looks twice, to be sure.");
            pick("Onboard toaster", &d.b.toaster, onOff(), "Slot 4. Do not use this slot for cards.");
            pick("Trash can with opinions", &d.binny, onOff(), "He sits at the bottom right. Disabled, he is only quiet, not gone.");
            read("Virus warning", "Too late");
            read("If there is no keyboard", "Press F1");
        } else if (page == HEAT) {
            pick("Speed of the CPU", &d.b.cpu, std::vector<str>(BIOS_CPU, BIOS_CPU + BIOS_NCPU), d.b.cpu > 4 ? "This is not a speed, this is a wish. The warranty has read it, too." : d.b.cpu > 2 ? "It is allowed. It is not encouraged." : "What it says on the box.");
            read("It will be about", num(degrees()) + " C" + (d.b.cpu > 4 ? ", for a short time" : ""));
            read("Heat sink", d.b.cpu > 4 ? "Has asked to be moved" : d.b.cpu > 2 ? "Sweating" : "Present");
            read("Fire extinguisher", "Not detected");
        } else if (page == HEALTH) {
            const float s = (float)(g_now / 1000), wob = sinf(s * .9f) + .5f * sinf(s * 2.3f);
            auto volts = [&](float x, float k) { snprintf(q, sizeof q, "%.2f V", x + k * wob); return str(q); };
            read("CPU", num(degrees() + (int)lroundf(wob)) + " C");
            read("Fan 1", num(4350 + (int)(40 * wob)) + " turns a minute");
            read("Fan 2", "There is no fan 2, but it is very fast");
            read("+5 V", volts(4.97f, .02f)); read("+12 V", volts(11.8f, .07f));
            read("Coffee beside the case", num(std::max(21, 63 - (int)((g_now - since) / 4000))) + " C, falling");
            read("Dust", "14 mm"); read("Mood", wob > .3f ? "Good" : wob > -.6f ? "Holding on" : "Humming");
        } else if (page == DISKS) {
            static const char* const D[4][2] = { { "First cable, first plug", "BARN 2100 MB. 1900 of it are one game" }, { "First cable, second plug", "Nothing. There is a sandwich in this bay" }, { "Second cable, first plug", "CD-ROM, 8 times the speed, once the disc" }, { "Second cable, second plug", "Something is knocking" } };
            for (int i = 0; i < 4; i++) { const double at = g_now - since - i * 900; read(D[i][0], at < 0 ? "" : at < 850 ? str("Looking") + str((size_t)(at / 220) + 1, '.') : D[i][1]); }
        }
        return v;
    }
    struct Item { const char *name, *help; };
    static const Item* items() {
        static const Item I[] = {
            { "Standard setup", "Clock, picture, sound, modem" }, { "Features", "How the computer starts, and what is in it" }, { "CPU and heat", "One of them you can choose" }, { "Health", "How it feels in there" }, { "Look for disks", "It takes a moment. They hide" },
            { "Load the defaults", "How it was before you came" }, { "Password", "So that nobody else can read this page" }, { "Save and exit", "F10 does the same from everywhere" }, { "Exit without saving", "Nothing has happened" } };
        return I;
    }
    enum { LEFT = 5, ITEMS = 9 };

    // ---- keys
    void question(Ask a) { ask = a; typed.clear(); beep(); }
    void answer(bool yes) {
        const Ask a = ask; ask = NOTHING; if (!yes) return;
        if (a == SAVE) close(true);
        if (a == QUIT) close(false);
        if (a == DEFAULTS) { const int shift = d.shift; d = now(); d.shift = shift; d.b = State::Bios(); d.vol = 6; d.speed = 1; d.binny = 1; }
    }
    void choose() {
        if (item < 5) to((Page)(item + 1)); else question(item == 5 ? DEFAULTS : item == 6 ? PASSWORD : item == 7 ? SAVE : QUIT);
    }
    void change(int by) {
        auto R = rows(); if (row >= (int)R.size()) return; Row& r = R[row];
        if (r.step) d.shift += by * r.step;
        if (r.v) { const int n = (int)r.opts.size(); *r.v = (*r.v + by + n) % n; }
    }
    void key(int k) {
        const bool enter = k == VK_RETURN, esc = k == VK_ESCAPE;
        if (ask == REMARK) { if (enter || esc) ask = NOTHING; return; }
        if (ask == PASSWORD) {
            if (esc) ask = NOTHING;
            if (enter) { remark = typed.empty() ? "No password. Brave." : lower(typed) == "password" ? "That one is taken, by everybody." : "Accepted. It is on a note under the keyboard."; ask = REMARK; }
            return;
        }
        if (ask) { if (enter || k == 'Y') answer(true); else if (esc || k == 'N') answer(false); return; }
        if (k == VK_F10) { question(SAVE); return; }
        if (page == MAIN) {
            const bool right = item >= LEFT; const int at = right ? item - LEFT : item, n = right ? ITEMS - LEFT : (int)LEFT;
            if (k == VK_UP) item += at ? -1 : n - 1;
            if (k == VK_DOWN) item += at < n - 1 ? 1 : 1 - n;
            if (k == VK_LEFT && right) item = at;
            if (k == VK_RIGHT && !right) item = LEFT + std::min(at, ITEMS - LEFT - 1);
            if (enter) choose();
            if (esc) question(QUIT);
            return;
        }
        if (esc) { page = MAIN; return; }
        const auto R = rows(); const int n = (int)R.size();
        if (k == VK_UP || k == VK_DOWN) for (int i = 0, r = row; i < n; i++) { r = (r + (k == VK_UP ? n - 1 : 1)) % n; if (free_(R[r])) { row = r; break; } }
        if (k == VK_RIGHT || k == VK_NEXT || k == VK_ADD || k == VK_OEM_PLUS || k == VK_SPACE || enter) change(1);
        if (k == VK_LEFT || k == VK_PRIOR || k == VK_SUBTRACT || k == VK_OEM_MINUS) change(-1);
    }

    // ---- the screen, in letters
    static void put(int x, int y, const str& s, u32 c, int back = -1) { if (back >= 0) fillB(x * 8, y * 16, (int)s.size() * 8, 16, (u32)back); text(face(TF_DOS, 16), x * 8, y * 16, s, c); }
    static void mid(int y, const str& s, u32 c) { put(40 - (int)s.size() / 2, y, s, c); }
    static void frame(int x, int y, int w, int h, u32 c) { for (int i : { 2, 5 }) lineB(x * 8 + i, y * 16 + 6 + i - 2, w * 8 - i * 2, h * 16 - 12 - (i - 2) * 2, c); }
    static void rule(int y, u32 c) { fillB(1 * 8 + 5, y * 16 + 7, 78 * 8 - 10, 1, c); }
    void draw() {
        fillB(0, 0, SW, SH, BLUE); mid(1, "BARN BIOS SETUP", WHITE); mid(2, "Two Brothers, One Barn, 1984-97", GRAY); frame(1, 3, 78, 25, GRAY); rule(23, GRAY);
        str help, keys;
        if (page == MAIN) {
            for (int i = 0; i < ITEMS; i++) { const str s = str(" ") + items()[i].name + " "; put(i < LEFT ? 8 : 44, 6 + (i < LEFT ? i : i - LEFT) * 3, s, i == item ? WHITE : YELLOW, i == item ? (int)RED : -1); }
            help = items()[item].help; keys = "Arrows: choose   Enter: open   F10: save and exit   Esc: exit";
        } else {
            mid(4, upper(items()[page - 1].name), WHITE); const auto R = rows(); int y = 7;
            for (int i = 0; i < (int)R.size(); i++, y += 2) {
                const Row& r = R[i]; const bool can = free_(r), here = can && i == row; const str val = r.v ? r.opts[clampv(*r.v, 0, (int)r.opts.size() - 1)] : r.fixed;
                put(5, y, r.name, can ? YELLOW : GRAY); put(32, y, ":", GRAY); if (can) put(34, y, " " + val + " ", here ? WHITE : CYAN, here ? (int)RED : -1); else put(35, y, val, GRAY);
                if (here) help = r.help;
            }
            keys = help.empty() ? "Esc: back   F10: save and exit" : "Up, down: choose   Left, right: change   Esc: back   F10: save";
        }
        mid(24, help, WHITE); mid(26, keys, GRAY);
        if (!ask) return;
        const bool blink = fmod(g_now, 700) < 400; const str cur = blink ? "_" : " ";
        const str s = ask == SAVE ? "Save and start again (Y/N)? Y" + cur : ask == QUIT ? "Exit without saving (Y/N)? Y" + cur : ask == DEFAULTS ? "Forget all of this (Y/N)? Y" + cur : ask == PASSWORD ? "New password: " + str(typed.size(), '*') + cur : remark + "  Enter" ;
        const int w = std::max(34, (int)s.size() + 6), x = 40 - w / 2; fillB(x * 8, 12 * 16, w * 8, 5 * 16, RED); frame(x, 12, w, 5, WHITE); put(x + 3, 14, s, WHITE);
    }
    void run() {
        SV.idle = g_now;                                   // no screen saver in here
        const auto keys = IN_.keys;
        if (ask == PASSWORD) for (char c : IN_.ch) { if (c == 8) { if (!typed.empty()) typed.pop_back(); } else if (typed.size() < 12) typed += c; }
        for (int k : keys) { key(k); if (!on) return; }
        draw();
    }
};
static Setup SETUP;

// ------------------------------------------------------------------ the self test, and the picture of the door
static std::vector<str> biosLines(double t) {              // t: ms since the switch
    static const char* const ORDER[] = { "Starting DoorWays 97...", "Window: closed. Starting DoorWays 97...", "Wall: solid. Window: closed. DoorWays 97..." };
    const auto& b = GS.bios; const bool smoke = b.cpu == BIOS_NCPU - 1; const double count = GS.bios.quick ? 480 : 1700;
    return { "BARN BIOS v4.51, An Energy Spending Computer", "Copyright (C) 1984-97, Two Brothers", "",
        smoke ? "PENTIUM-ISH CPU at 900 MHz ... at 166 MHz" : str("PENTIUM-ISH CPU at ") + BIOS_CPU[clampv(b.cpu, 0, BIOS_NCPU - 1)],
        t < count ? "Memory Test:  " + num((int)clampv((t - count + 590) * 40, 0., 32768.)) + "K" : str("Memory Test:  32768K OK"),
        smoke ? "Smoke Test:   passed, there is some" : "", "Detecting mouse ... 1 (wired)", "Detecting modem ... yes, and it is ready",
        b.friends ? "Detecting friends ... 0. Again ... 0" : "Detecting friends ... skipped", b.toaster ? "Detecting toaster ... yes, no bread" : "", ORDER[clampv(b.order, 0, 2)] };
}
static double g_boot = 0;
static bool booting() {
    static double last = 0; static bool rang = false;
    // Only time that was really on the screen counts: if the computer hangs for a moment, the boot goes on where it was
    const double step = g_now - std::max(last, g_boot);
    last = g_now;
    if (SETUP.on) {
        SETUP.run(); g_boot = g_now; rang = false; IN_ = Inp();
        if (SETUP.on) return true;                         // when it was closed, the computer starts again
    }
    if (step > 100 && g_boot < g_now) g_boot += step - 100;
    double t = g_now - g_boot; const double bios = biosMs();
    if (t > bios + BOOT_MS) return false;
    if (keyHit(VK_F1)) { SETUP.open(); SETUP.draw(); return true; }
    // a click or a key skips the BIOS, but never the picture
    if (t < bios && (IN_.press || !IN_.keys.empty())) t = bios;
    // a slow computer: the BIOS stays until the picture is painted
    if (t >= bios && !g_bootOk) t = bios - 1;
    g_boot = g_now - t;
    if (t < bios) {
        fillB(0, 0, SW, SH, 0); const auto L = biosLines(t); const double each = GS.bios.quick ? 95 : 240; Face& F = face(TF_UI, 24);
        for (int i = 0; i < (int)L.size(); i++) if (t > 150 + i * each) text(F, 40, 40 + i * 30, L[i], 0xB8B8B8);
        text(F, 40, SH - 56, "Press F1 to enter SETUP", 0xFFFFFF);
    } else { bootShow(); if (!rang) { rang = true; sBoot(); } }
    return true;
}
