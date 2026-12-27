// book.h - the Mailman's Handbook: the pages that explain the rules on Doorstep, one at a time. Which page is open and what it points at is decided in main.cpp.
#pragma once
#include "ui.h"

// the doors it leads to, in this order. Whoever goes somewhere else first just finds fewer pages left
static const int LESSON[] = { D_LAWN, D_EDGE, D_STEP, D_GAP };
enum { P_WALK, P_EDGE, P_PUSH, P_UNDO, P_STICK, P_CLIMB, P_DITCH, P_ACROSS, P_RULES, P_STUCK = P_RULES, P_LAST, P_PAGES };
enum { KEYS_NONE, KEYS_WALK, KEYS_UNDO, KEYS_STUCK, KEYS_HELP };
struct Page { const char* title; const char* text; int keys; };
static const Page PAGES[P_PAGES] = {
    { "Walk to the door", "Follow the dots and stand on the doormat. That is all it takes to hand over the mail.", KEYS_WALK },
    { "Every side is ground", "Your boots stick to rock. Follow the dots straight over the edge. You can't fall off here.", KEYS_WALK },
    { "Push the crate", "Follow the dots to the glowing crate. Stand behind it and walk into it. The arrows show where it has to go.", KEYS_WALK },
    { "Take it back", "You can only push, never pull. If a push goes wrong, take it back, as often as you like. Try it!", KEYS_UNDO },
    { "Crates stick too", "Push it all the way to the bright corners. It goes over the edge and sticks to the rock, just like you.", KEYS_WALK },
    { "Crates are ground", "You can't climb a step, but the top of a crate is ground. Follow the dots over it to the door.", KEYS_WALK },
    { "Fill the ditch", "A ditch is too wide to step over. Follow the dots to the glowing crate and push it into the bright corners.", KEYS_WALK },
    { "Walk across", "Now the ditch has a floor. Follow the dots over the crate to the door.", KEYS_WALK },
    { "It can't get there now", "The crate is in a place you can't push it out of. No harm done. What's delivered stays delivered.", KEYS_STUCK },
    { "That's the whole job", "Deliver to one more door, any one you like, and the red carpet rolls out.", KEYS_HELP },
};
static const float BOOK_X = 30, BOOK_Y = 128, BOOK_W = 322;

static void keyCap(Ui& ui, float x, float y, float w, const char* t, bool hot, bool down, float time, int arrow = -1) {
    const float h = 32, d = down ? 3.0f : 0.0f; if (hot) { const float g = 3 + 2 * sinf(time * 6); ui.box(x - g, y - g, w + 2 * g, h + 4 + 2 * g, 9 + g, fade(C_ORANGE, 0.55f)); } ui.box(x, y + 4, w, h, 7, C_INK); ui.box(x, y + d, w, h, 7, C_INK); ui.box(x + 2, y + 2 + d, w - 4, h - 5, 5, hot ? C_GOLD : C_WHITE);
    static const float A[4][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } }; if (arrow >= 0) ui.arrow(x + w / 2 - A[arrow][0] * 2, y + h / 2 + d - 0.5f - A[arrow][1] * 2, A[arrow][0], A[arrow][1], 9, C_INK); else ui.text(x + w / 2, y + 9 + d, 13, t, C_INK, 1);
}
// next: which of up, right, down, left goes the way the dots go (-1: none). down: which of them, and then of Z, R and H, is being held
static float keysHigh(int k) { return k == KEYS_WALK ? 88.0f : k == KEYS_HELP ? 174.0f : k ? 50.0f : 0.0f; }
static void bookKeys(Ui& ui, int keys, float x, float y, int next, const bool* down, float time) {
    auto row = [&](float Y, const char* k, const char* what, bool hot, bool d, float w = 34) { keyCap(ui, x, Y, w, k, hot, d, time); ui.text(x + w + 12, Y + 10, 13, what, C_INK); };
    if (keys == KEYS_WALK) { static const char* N[4] = { "W", "D", "S", "A" }; static const float P[4][2] = { { 38, 0 }, { 76, 40 }, { 38, 40 }, { 0, 40 } }; for (int k = 0; k < 4; k++) { keyCap(ui, x + P[k][0], y + P[k][1], 34, N[k], next == k, down[k], time); keyCap(ui, x + 160 + P[k][0], y + P[k][1], 34, "", next == k, down[k], time, k); } ui.text(x + 135, y + 50, 12, "or", C_TEAL, 1); }
    if (keys == KEYS_UNDO) row(y, "Z", "takes a move back", true, down[4]);
    if (keys == KEYS_STUCK) { row(y, "Z", "back", true, down[4]); x += 130; row(y, "R", "start over", false, down[5]); }
    if (keys == KEYS_HELP) { row(y, "H", "plays the next right move", false, down[6]); row(y + 42, "R", "starts over", false, down[5]); row(y + 84, "B", "opens this book again", false, false); keyCap(ui, x, y + 126, 62, "drag", false, false, time); ui.text(x + 74, y + 136, 13, "looks around", C_INK); }
}
// t: how long it has been open. out: how long it has been on its way out, done: with a stamp on it first
static void bookPage(Ui& ui, int page, const char* text, float t, float out, bool done, int next, const bool* down, float time) {
    const Page& p = PAGES[page]; const float gone = done ? smooth(0.55f, 0.75f, out) : smooth(0, 0.2f, out), x = BOOK_X - (BOOK_W + 60) * (1 - smooth(0, 0.35f, t) + gone), y = BOOK_Y, s = 13.5f, X = x + 28, W = BOOK_W - 46; const int n = ui.wrap(0, 0, s, W, text, 0, 0, false); const float h = 92 + n * s * 1.9f + keysHigh(p.keys) + 12;
    ui.box(x + 6, y + 8, BOOK_W, h, 10, fade(C_INK, 0.55f)); ui.box(x + 4, y + 4, BOOK_W, h, 10, rgba(0.86f, 0.79f, 0.66f)); ui.box(x, y, BOOK_W, h, 10, C_CREAM); ui.box(x, y, 14, h, 7, C_TEAL); for (int k = 0; k < 4; k++) ui.box(x + 4, y + h * (0.14f + 0.24f * k), 5, 12, 2.5f, C_CREAM);
    ui.text(X, y + 18, 10, "The Mailman's Handbook", C_TEAL); char b[16]; if (page < P_RULES) { snprintf(b, sizeof b, "%d/%d", page + 1, P_RULES); ui.text(x + BOOK_W - 18, y + 18, 10, b, C_ORANGE, 2); } ui.text(X, y + 44, 18, p.title, C_INK); ui.wrap(X, y + 80, s, W, text, C_INK); bookKeys(ui, p.keys, X, y + 88 + n * s * 1.9f, next, down, time);
    if (done && out > 0) { const float k = smooth(0, 0.12f, out), r = 62 * (1.6f - 0.6f * k); ui.burst(x + BOOK_W - 62, y + h - 48, r, 12, 0.66f, 0.2f, fade(C_ORANGE, k)); ui.text(x + BOOK_W - 62, y + h - 56, 15, "DONE", fade(C_CREAM, k), 1); }
}
