// tidy.h - "-5 T": takes obj\pick.txt, a number of a room and a line as the lab prints it, and cleans each one up: everything that can go without the way changing goes, and the outer walls get as even as they can be.
// Writes src\roomlist.inc; rooms that aren't in the list stay as they are. After that "-5 o" turns them so that they are seen best
#pragma once
#include "spice.h"
struct Pick { int i; std::string map, things; uint32_t needs = 0; std::string keys, report; bool ok = false; };
static void tidy(Pick& P) {
    Yard Y; Cook C; C.cap = 900000; if (!Y.parse(P.map.c_str(), P.things.c_str())) { P.report = "can't be read"; return; } const Tasted A = C.taste(Y, 0, 0, 0); if (!A.solved || A.forced != A.deeds) { P.report = "has more than one way"; return; } Tasted T = C.taste(Y, 1, &A, -98); int took = 0;
    auto attempt = [&](const Yard& N) { if (N.t == Y.t) return false; const float least = T.fit - 1.2f; const Tasted q = C.taste(N, 1, &A, least); if (q.fit < least || !q.solved || q.sig != A.sig || q.forced != q.deeds || (A.needs & ~q.needs) || q.steps > A.steps + 2) return false; Y = N; T = q; T.fit = std::max(T.fit, least + 1.2f); took++; return true; };
    for (int round = 0; round < 2; round++) {
        const int was = took; for (int i = 0; i < Y.w * Y.h; i++) if (!Y.rim(i) && Y.t[i] != '.' && !Yard::lever(Y.t[i])) { Yard N = Y; N.t[i] = '.'; attempt(N); }
        for (char c : { 'x', 'y', 'z' }) for (int side = 0; side < 4; side++) { Yard N = Y; for (int k = 0; k < (side < 2 ? Y.w : Y.h); k++) { char& v = N.t[side == 0 ? k : side == 1 ? (Y.h - 1) * Y.w + k : side == 2 ? k * Y.w : k * Y.w + Y.w - 1]; if (!Yard::lever(v)) v = c; } if (N.jagged() < Y.jagged()) attempt(N); }
        for (int i = 0; i < Y.w * Y.h; i++) if (Y.rim(i) && Yard::solid(Y.t[i])) for (char c : { 'x', 'y', 'z', '#' }) { Yard N = Y; N.t[i] = c; if (c == Y.t[i]) continue; const float a = N.jagged(), b = Y.jagged(); if (a < b - .01f || (a <= b && (Y.t[i] == '#' || c < Y.t[i]) && c != '#')) attempt(N); }
        if (took == was) break;
    }
    const Tasted Z = C.taste(Y, 0, 0, 0); P.map = Y.map(); P.things = Y.things(); P.needs = Z.needs; P.keys = Z.keys; P.ok = Z.forced == Z.deeds && Z.sig == A.sig; std::string pic = P.map; for (char& c : pic) if (c == '|') c = '\n';
    char b[300]; snprintf(b, sizeof b, "%d changes, legroom %.1f, %d squares, %d steps, %d strokes, %d hand-overs, tail %d, %d of %d forced, %d places", took, Z.leg, Z.squares, Z.steps, Z.strokes, Z.hands, Z.tail, Z.forced, Z.deeds, (int)Z.places); P.report = std::string(b) + "\n" + P.things + "\n" + pic + "\nneeds " + trickList(Z.needs) + "  +  " + notionList(Z.notes) + "\n" + Z.says;
}
static int tidyAll() {
    FILE *in = fopen("obj/pick.txt", "r"), *out = fopen("obj/tidy.txt", "w"); if (!in || !out) return 1; std::vector<Pick> P; static char ln[3000];
    while (fgets(ln, sizeof ln, in)) { Pick p; p.i = atoi(ln); std::vector<std::string> s; for (const char* q = ln; (q = strchr(q, '"')) != 0;) { const char* e = strchr(++q, '"'); if (!e) break; s.push_back(std::string(q, e - q)); q = e + 1; } if (s.size() < 3 || p.i < 2 || p.i >= NROOM) continue; p.map = s[1]; p.things = s[2]; P.push_back(p); } fclose(in);
    std::atomic<int> next{ 0 }; std::vector<std::thread> th; for (int t = 0; t < 9; t++) th.emplace_back([&]() { for (;;) { const int k = next++; if (k >= (int)P.size()) return; tidy(P[k]); printf("%d tidy\n", P[k].i); fflush(stdout); } }); for (auto& x : th) x.join();
    FILE* inc = fopen("src/roomlist.inc", "w"); if (!inc) return 1; fprintf(inc, "    // written by gen.req \"-5 T\" and \"-5 o\"\n");
    for (int i = 2; i < NROOM; i++) { const Pick* p = 0; for (const Pick& q : P) if (q.i == i) { fprintf(out, "%s %d %s: %s\n\n", q.ok ? "ok   " : "CHECK", i, ROOMS[i].name, q.report.c_str()); if (q.ok) p = &q; } const RoomLv& R = ROOMS[i]; fprintf(inc, "    { \"%s\", \"%s\", \"%s\", 0x%xu, \"%s\" },\n", R.name, p ? p->map.c_str() : R.map, p ? p->things.c_str() : R.things, p ? p->needs : R.needs, p ? p->keys.c_str() : R.keys); }
    fclose(inc); fclose(out); return 0;
}
