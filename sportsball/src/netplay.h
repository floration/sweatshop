// netplay.h - online matches. The host plays the home side and runs the rules; the guest plays the away side.
// Hurls are sent as a formula, not as positions: the guest flies the ball on their own clock from the moment the hurl
// arrives, and answers with "I swung this many milliseconds after release, aiming here". Lag never changes your timing.
#pragma once
#include "net.h"
#include "sport.h"

enum NetEv { N_EVENT = 1, N_PATH, N_HURL, N_SWING, N_RUN };
struct NetPlay {
    int role; Socket so; Link k; double now; bool connected, started, lost; float sendT, helloT; int team; sockaddr_in hostAddr; Match* m; Team* lg; char status[96];
    u8 hurlId, localId; bool localOn, answered; std::vector<MEv> in; double endT;
    vec3 pa[8], pb[8], ba, bb; float yb[8]; float snapT; bool haveSnap; int turnsWanted; int teamsA, teamsH; u32 lastSeq, seq;
    NetPlay() { role = 0; m = 0; now = 0; reset(); }
    void reset() { connected = started = lost = false; sendT = helloT = 0; hurlId = localId = 0; localOn = answered = false; in.clear(); snapT = 0; haveSnap = false; status[0] = 0; k.reset(); lastSeq = seq = 0; teamsA = teamsH = -1; endT = 0; memset(pa, 0, sizeof pa); memset(pb, 0, sizeof pb); memset(yb, 0, sizeof yb); ba = bb = V(0, 1, 16); }
    bool host(Match* mm, Team* league, int myTeam, int turns, int port = NET_PORT) { leave(); reset(); m = mm; lg = league; team = myTeam; turnsWanted = turns; if (!so.start(port)) { snprintf(status, sizeof status, "COULD NOT OPEN UDP PORT %d", port); return false; } role = 1; snprintf(status, sizeof status, "WAITING FOR AN OPPONENT ON PORT %d", port); return true; }
    bool join(Match* mm, Team* league, int myTeam, const char* addr) { leave(); reset(); m = mm; lg = league; team = myTeam; if (!resolveHost(addr, hostAddr)) { snprintf(status, sizeof status, "CANNOT FIND THAT ADDRESS"); return false; } if (!so.start(0)) { snprintf(status, sizeof status, "COULD NOT OPEN A SOCKET"); return false; } role = 2; snprintf(status, sizeof status, "CALLING THE HOST..."); return true; }
    void leave() { if (role && so.open) { Msg b; b.w32(NET_MAGIC); b.w8(P_BYE); if (role == 1 && k.used) for (int i = 0; i < 3; i++) so.send(k.addr, b); if (role == 2) for (int i = 0; i < 3; i++) so.send(hostAddr, b); } so.close(); role = 0; connected = started = false; }
    void drop(const char* why) { snprintf(status, sizeof status, "%s", why); lost = true; so.close(); role = 0; connected = false; }

    // ---- guest's commands
    void sendHurl(const HurlCmd& c) { Msg e; e.w8(N_HURL); e.w8(c.type); e.wf(c.tx); e.wf(c.ty); e.wf(c.power); e.wf(c.acc); k.push(e); m->hurlReady = true; }
    void sendSwing(const Swing& s) { if (answered) return; answered = true; Msg e; e.w8(N_SWING); e.w8(localId); e.w8(s.has); e.w8(s.kind); e.wf(s.tp); e.wf(s.rx); e.wf(s.ry); k.push(e); if (s.has) { m->sw = s; m->act[7].anim = A_SWING; m->act[7].at = 0; m->act[7].pose2 = s.kind; } }
    void sendRun(int c) { Msg e; e.w8(N_RUN); e.w8(c); k.push(e); }

    // ---- host side
    void forward(const MEv& v) {
        if (role != 1 || !connected) return;
        if (v.type == E_HURLSTART) { hurlId++; const HurlPath& h = m->hp; Msg e; e.w8(N_PATH); e.w8(hurlId); e.w8(h.type); e.w8(h.legal); e.wv(h.S); e.wv(h.v0); e.wv(h.v2); e.wf(h.t1); e.wf(h.ax); e.wf(h.kmh); k.push(e); }
        Msg e; e.w8(N_EVENT); e.w8(v.type); e.w8(v.a); e.w8(v.b); e.w8(v.c); e.wf(v.f); e.wf(v.g); e.wv(v.p); k.push(e);
    }
    void writeSnap(Msg& o) {
        const Match& g = *m; o.w32(++seq); o.w8(teamsA); o.w8(teamsH); o.w8(g.turns); o.w8(g.phase); o.wf(g.phaseT); o.w8(g.turn); o.w8(g.half); o.w8(g.outs); o.w8(g.deads); o.w8(g.locks); for (int s = 0; s < 2; s++) { o.w16(g.score[s]); o.w8(g.batter[s] % 7); o.w16(g.hurlCount[s]); for (int i = 0; i < 16; i++) o.w8(tmin(255, g.perTurn[s][i])); }
        o.w8(hurlId); o.w8(g.bst); o.w8(g.holder + 1); o.wv(g.bp); o.w8(g.runSt); o.w8(g.lamp); o.w8(g.chaser + 1); o.wv(g.chaseP); o.w8(g.chaseFly); o.w8(g.winner + 1); o.w8(g.lastRes); o.w8(g.hurlReady);
        for (int i = 0; i < 8; i++) { const Actor& a = g.act[i]; o.wf(a.p.x); o.wf(a.p.z); o.wf(a.yaw); o.w8(a.anim); o.wf(a.at); }
    }
    void hostEvent(Msg& e) {
        int t = e.r8(); if (!m || !started) return;
        if (t == N_HURL) { HurlCmd c; c.type = e.r8m(H_COUNT); c.tx = e.rf(); c.ty = e.rf(); c.power = e.rf(); c.acc = e.rf(); if (e.bad || m->def() != 0) return; const Player& h = m->hurler(); bool has = false; for (int i = 0; i < h.nh; i++) has |= h.hurl[i] == c.type; if (has) m->hurlCommand(c); }
        if (t == N_SWING) { int id = e.r8(); Swing s; s.has = e.r8() != 0; s.kind = e.r8m(3); s.tp = e.rf(); s.rx = e.rf(); s.ry = e.rf(); if (!e.bad && id == hurlId && m->off() == 0) m->swingCommand(s); }
        if (t == N_RUN) { int c = e.r8(); if (m->off() == 0) m->runCommand(c); }
    }
    // ---- guest side
    void readSnap(Msg& o) {
        u32 sq = o.r32(); int ta = o.r8m(NTEAM), th = o.r8m(NTEAM), tn = o.r8(), ph = o.r8m(PH_OVER + 1); float pt_ = o.rf(); int turn = o.r8(), half = o.r8m(2), outs = o.r8(), deads = o.r8(), locks = o.r8(); int sc[2], ba_[2], hc[2]; u8 per[2][16];
        for (int s = 0; s < 2; s++) { sc[s] = o.r16(); ba_[s] = o.r8m(7); hc[s] = o.r16(); for (int i = 0; i < 16; i++) per[s][i] = (u8)o.r8(); }
        int hid = o.r8(), bst = o.r8m(B_GONE + 1), hold = o.r8m(9) - 1; vec3 bp = o.rv(); int rs = o.r8m(RU_DONE + 1), lp = o.r8m(4), ch = o.r8m(8) - 1; vec3 cp = o.rv(); int cf = o.r8(), wn = o.r8m(3) - 1, lr = o.r8m(8), hr = o.r8();
        vec3 ap[8]; float ay[8], at[8]; int an[8]; for (int i = 0; i < 8; i++) { ap[i] = V(0, 0, 0); ap[i].x = o.rf(); ap[i].z = o.rf(); ay[i] = o.rf(); an[i] = o.r8m(A_HOLD + 1); at[i] = o.rf(); }
        if (o.bad || turn < 1 || sq <= lastSeq) return; lastSeq = sq; Match& g = *m;
        if (!started) { teamsA = ta; teamsH = th; g.start(&lg[ta], &lg[th], C_HUMAN, C_REMOTE, tn, 1, 1, false); g.ev.clear(); started = true; }
        bool re = !haveSnap || half != g.half || ba_[0] != g.batter[0] || ba_[1] != g.batter[1]; g.half = half; for (int s = 0; s < 2; s++) { g.score[s] = sc[s]; g.batter[s] = ba_[s]; g.hurlCount[s] = hc[s]; for (int i = 0; i < 16; i++) g.perTurn[s][i] = per[s][i]; }
        if (re) g.placeAll(); g.turn = turn; g.outs = outs; g.deads = deads; g.locks = locks; g.runSt = rs; g.lamp = lp; g.chaser = ch; g.chaseP = cp; g.chaseFly = cf != 0; g.winner = wn; g.lastRes = lr; g.playT = pt_;
        if (localOn && (hid != localId || ph != PH_HURL)) { bool behind = (int8_t)(u8)(hid - localId) < 0 || (hid == localId && ph == PH_PREHURL && g.ht < 0); if (!behind) localOn = false; }
        if (!localOn) { if (ph == PH_HURL && g.phase != PH_HURL) ph = PH_PREHURL; g.phase = ph; g.phaseT = pt_; if (ph != PH_HURL) { g.bst = bst; g.holder = hold; } if (ph == PH_PREHURL) g.hurlReady = hr != 0 || (g.hurlReady && pt_ > .3f); }
        for (int i = 0; i < 8; i++) { bool jump = re || len(ap[i] - g.act[i].p) > 6; pa[i] = jump ? ap[i] : g.act[i].p; pb[i] = ap[i]; yb[i] = ay[i]; if (localOn && (i == 7 || i == 0)) continue; if (g.act[i].anim != an[i] || fabsf(g.act[i].at - at[i]) > .4f) g.act[i].at = at[i]; g.act[i].anim = an[i]; }
        ba = len(bp - g.bp) > 25 || !haveSnap ? bp : g.bp; bb = bp; snapT = 0; haveSnap = true;
    }
    void guestEvent(Msg& e) {
        int t = e.r8();
        if (t == N_PATH) { HurlPath h; memset(&h, 0, sizeof h); int id = e.r8(); h.type = e.r8m(H_COUNT); h.legal = e.r8() != 0; h.S = e.rv(); h.v0 = e.rv(); h.v2 = e.rv(); h.t1 = e.rf(); h.ax = e.rf(); h.kmh = e.rf(); if (e.bad || h.v2.z > -1 || h.t1 < .05f || h.t1 > 5) return; h.finish();
            Match& g = *m; g.hp = h; g.phase = PH_HURL; g.phaseT = 0; g.ht = -WINDUP; g.bst = B_HAND; g.holder = 0; g.sw.has = false; g.skipped = g.passed = false; g.swingDone = false; g.act[0].anim = A_HURL; g.act[0].at = 0; g.act[7].anim = A_STANCE; localOn = true; localId = (u8)id; answered = false; g.hurlReady = false; }
        if (t == N_EVENT) { MEv v; v.type = (u8)e.r8(); v.a = (u8)e.r8(); v.b = (u8)e.r8(); v.c = (u8)e.r8(); v.f = e.rf(); v.g = e.rf(); v.p = e.rv(); if (e.bad) return; bool sideSlot = v.type == E_STRIKER || v.type == E_CONTACT || v.type == E_TALLY || v.type == E_DIAL || v.type == E_BOUNDER || v.type == E_GIFT || v.type == E_SNARED || v.type == E_LATCHED || v.type == E_CATCH || v.type == E_DROP;
            if (sideSlot && (v.a > 1 || v.b > 6)) return; if (v.type == E_DIAL && (v.c < 1 || v.c > 12)) return; if (v.type == E_SKIP || v.type == E_RELEASE || v.type == E_POP || v.type == E_SWING) return;
            Match& g = *m; if (v.type == E_STRIKER) g.st[v.a][v.b].stands++; if (v.type == E_CONTACT) g.st[v.a][v.b].contacts++; if (v.type == E_TALLY || v.type == E_BOUNDER || v.type == E_GIFT) g.st[v.a][v.b].tallies++; if (v.type == E_DIAL) { g.st[v.a][v.b].dials++; g.st[v.a][v.b].tallies += (u16)v.f; } if (v.type == E_SNARED) g.st[v.a][v.b].snares++;
            if (v.type == E_WHIFF || v.type == E_LOCK) g.st[g.def()][0].locks++;
            in.push_back(v); }
    }
    void guestAdvance(float dt) {   // everything that moves between snapshots
        Match& g = *m; snapT += dt; float u = clampf(snapT / .040f, 0, 1.6f); g.phaseT += dt;
        for (int i = 0; i < g.nAct; i++) g.act[i].at += dt; for (int i = 0; i < 8; i++) { g.act[i].p = mix(pa[i], pb[i], u); g.act[i].yaw += wrapAngle(yb[i] - g.act[i].yaw) * tmin(1.0f, dt * 14); }
        if (localOn) { float o = g.ht; g.ht += dt; if (g.ht >= 0) { if (o < 0) { MEv v = {}; v.type = E_RELEASE; v.f = g.hp.kmh; in.push_back(v); g.bst = B_HURL; } g.bp = g.hp.at(tmin(g.ht, g.hp.tEnd)); if (o < g.hp.t1 && g.ht >= g.hp.t1) { MEv v = {}; v.type = E_SKIP; v.a = g.hp.legal; v.p = g.hp.S; in.push_back(v); } if (!g.passed && g.ht >= g.hp.tEnd) { g.passed = true; g.bst = B_HELD; g.holder = 1; MEv v = {}; v.type = E_POP; v.p = g.bp; in.push_back(v); } }
            if (g.off() == 0 && !answered && g.ht > g.hp.tc + .3f) { Swing s; memset(&s, 0, sizeof s); sendSwing(s); } if (g.ht > 8) localOn = false; }
        else if (haveSnap) g.bp = mix(ba, bb, u);
    }
    void update(float dt) {
        if (!role) return; now += dt; sockaddr_in from; Msg p; int guard = 0;
        while (role && guard++ < 300 && so.recv(from, p)) {
            if (p.r32() != NET_MAGIC || p.bad) continue; int t = p.r8();
            if (role == 1) {
                if (t == P_HELLO) { int ver = p.r8(), tm = p.r8m(NTEAM); if (p.bad) continue; if (k.used ? !sameAddr(from, k.addr) : ver != NET_VERSION) { Msg r; r.w32(NET_MAGIC); r.w8(P_REFUSE); r.w8(k.used ? 1 : 2); so.send(from, r); continue; }
                    if (!k.used) { k.reset(); k.used = true; k.addr = from; connected = true; teamsA = tm; teamsH = team; m->start(&lg[tm], &lg[team], C_REMOTE, C_HUMAN, turnsWanted, 1, (u32)GetTickCount() ^ 0x5bd1e995u, false); started = true; } k.lastRecv = now; }
                else if (k.used && sameAddr(from, k.addr)) { if (t == P_BYE) { drop("YOUR OPPONENT LEFT THE MATCH"); return; } if (t == P_DATA) { k.lastRecv = now; k.ack(p.r32()); k.readEvents(p, [&](Msg& e) { hostEvent(e); }); } }
            } else {
                if (!sameAddr(from, hostAddr)) continue; if (t == P_BYE) { drop("THE HOST LEFT THE MATCH"); return; } if (t == P_REFUSE) { drop(p.r8() == 1 ? "THAT HOST IS ALREADY PLAYING" : "THAT HOST RUNS ANOTHER VERSION"); return; }
                if (t == P_DATA) { connected = true; k.lastRecv = now; k.ack(p.r32()); int mark = p.r16(); Msg snap = p; snap.rd = tmin(mark, p.n); if (!started) readSnap(snap); if (started) { k.readEvents(p, [&](Msg& e) { guestEvent(e); }); snap.rd = tmin(mark, p.n); snap.bad = false; readSnap(snap); } }
            }
        }
        if (connected && now - k.lastRecv > 8) { drop("CONNECTION LOST"); return; }
        if (role == 2 && !connected) { helloT -= dt; if (helloT <= 0) { helloT = .3f; Msg h; h.w32(NET_MAGIC); h.w8(P_HELLO); h.w8(NET_VERSION); h.w8(team); so.send(hostAddr, h); } if (now - endT > 12 && endT > 0) { drop("NO ANSWER FROM THAT ADDRESS"); return; } if (endT == 0) endT = now; }
        sendT -= dt; if (connected && sendT <= 0) { sendT = 1 / 30.0f; Msg o; o.w32(NET_MAGIC); o.w8(P_DATA); o.w32(k.lastIn);
            if (role == 1) { int at = o.n; o.w16(0); k.writeEvents(o, 980); u16 mk = (u16)o.n; memcpy(o.d + at, &mk, 2); writeSnap(o); so.send(k.addr, o); } else { k.writeEvents(o, 1200); so.send(hostAddr, o); } }
    }
};
