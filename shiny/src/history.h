// history.h - undo and redo in the lab. Nothing has to announce its changes: once the design has stood still for a frame with no mouse
// button down, and is not what it was, that is one step. Included by jewel.h.
#pragma once

struct Moment { Jewel j; CutSpec c; Mix mix; int pre, mat; };
static struct { std::deque<Moment> was, next; Moment now, seen; bool ok = false; } HIST; static const size_t HISTORY = 200;

static Moment momentNow() { Moment m; memset(&m, 0, sizeof m); memcpy(&m.j, &JW, sizeof JW); memcpy(&m.c, &LB.c, sizeof m.c); memcpy(&m.mix, &g_mix, sizeof m.mix); m.pre = LB.pre; m.mat = LB.mat; return m; }
static bool sameMoment(const Moment& a, const Moment& b) { return !memcmp(&a, &b, sizeof a); }
static void toMoment(const Moment& m) {
    const int type = JW.type, folk = JW.folk; g_partsJump = true; if (memcmp(&m.mix, &g_mix, sizeof m.mix)) { memcpy(&g_mix, &m.mix, sizeof m.mix); applyMix(); LB.dirty = true; } if (memcmp(&m.c, &LB.c, sizeof m.c) || m.mat != LB.mat) LB.dirty = true; memcpy(&LB.c, &m.c, sizeof m.c); LB.pre = m.pre; LB.mat = m.mat; LB.seek = -1; memcpy(&JW, &m.j, sizeof JW); g_shelf = shelfOf(LB.mat); g_ready = -1; g_typing = false; LIST.open = false;
    if (JW.type != type || JW.folk != folk) { if (g_style && (!JW.folk || folkStyle(JW.folk - 1) != g_style)) g_style = 0; showFront(); } HIST.now = HIST.seen = momentNow(); A.play(S_CLICK, .3f);
}
static bool canUndo() { return HIST.ok && (!HIST.was.empty() || !sameMoment(HIST.now, momentNow())); } static bool canRedo() { return HIST.ok && !HIST.next.empty(); }
static void undoStep() {
    if (!canUndo()) return; const Moment here = momentNow(); if (!sameMoment(here, HIST.now)) { HIST.next.clear(); HIST.next.push_back(here); const Moment to = HIST.now; toMoment(to); return; }   // in the middle of a change, a message being typed for one: back to before it
    const Moment to = HIST.was.back(); HIST.was.pop_back(); HIST.next.push_back(HIST.now); toMoment(to);
}
static void redoStep() { if (!canRedo()) return; const Moment to = HIST.next.back(); HIST.next.pop_back(); HIST.was.push_back(HIST.now); toMoment(to); }
static void historyKeys() { if (!g_key[VK_CONTROL]) return; if (g_hit['Z']) { g_hit['Z'] = false; if (g_key[VK_SHIFT]) redoStep(); else undoStep(); } else if (g_hit['Y']) { g_hit['Y'] = false; redoStep(); } }
static void historyWatch() {   // once a frame, after everything that may change the design
    const Moment m = momentNow(); if (!HIST.ok) { HIST.now = HIST.seen = m; HIST.ok = true; return; } const bool still = sameMoment(m, HIST.seen); HIST.seen = m; if (!still || I.l || g_typing || LB.seek >= 0 || LB.slide >= 0 || sameMoment(m, HIST.now)) return;
    HIST.was.push_back(HIST.now); if (HIST.was.size() > HISTORY) HIST.was.pop_front(); HIST.next.clear(); HIST.now = m;
}
