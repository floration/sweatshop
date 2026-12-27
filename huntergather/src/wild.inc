// wild.inc - included inside struct Game: what is new outside. Where things lie in the far places, the metal detector, following animals and
// putting them to sleep to measure them, the flea market in the city, and what breaks in the museum.
struct Print { vec3 p; float yaw; bool bite; };
struct Beast { int st = 0 /* ST_ */; vec3 p; float yaw = 0, t = 0, phase = 0, speed = 0, wait = 0, alert = 0, turn = 0, told = 0; vec3 last; int step = 0; std::vector<Print> prints; }; enum { ST_AWAY, ST_CALM, ST_RUN, ST_SLEEP, ST_LEAVE };
struct Buried { vec3 p; int pl; }; struct Broken { int kind, room; vec3 p; float yaw; };
Beast beasts[BEASTS]; std::vector<Buried> buried; std::vector<Broken> broken; float buriedWait = 0, beepT = 0, near_ = 99 /* how far the next buried thing is, for the detector */, dartT = 9; vec3 dartFrom, dartTo; bool breaks = true /* off in tests */; std::vector<int> fleaStock; /* what lies on the tables on fleaDay */ int fleaDay = -1, fleaGone = 0 /* a bit for every thing bought today */, wantedDay = -1 /* the day the collector got what he wanted */, fleaAt = 0;
int mBeast[BEASTS][4] = {}, mBreak[BREAKS] = {}, mTrack = 0, mBitten = 0;
void wildInit() { for (int i = 0; i < BEASTS; i++) for (int k = 0; k < 4; k++) mBeast[i][k] = P->model((std::string("a_") + BEAST[i].model + (k == 0 ? "_b" : k == 1 ? "_f" : k == 2 ? "_h" : "_l")).c_str()); for (int i = 0; i < BREAKS; i++) mBreak[i] = P->model(BREAK[i].model); mTrack = P->model("track"); mBitten = P->model("bitten"); mDart = P->model("dart"); }
void clearWild() { broken.clear(); fleaDay = wantedDay = -1; fleaGone = 0; fleaStock.clear(); }

// ------------------------------------------------------------------ the far places. how: see spot()
bool farSpot(int how, int pl, vec3& out, float awayFrom) const {
    const auto& S = spots[pl]; if (S.empty()) return false; const Pt pd = pondOf(pl); for (int n = 0; n < 900; n++) {
        vec3 p = S[rndi((int)S.size())]; if (awayFrom > 0 && dist2(p, pos) < awayFrom) continue; const float path = P->field(p.x, p.z, 0), sand = P->field(p.x, p.z, 1), soil = P->field(p.x, p.z, 2), pond = hypotf(p.x - pd.x, p.z - pd.z); bool ok = soil < 0 && (path < 0 || pl == P_CITY);
        if (how == 1) ok = sand > 0.15f && p.y < 0.22f && p.y > -0.2f; if (how == 2) ok = pond < pd.w + 2.6f; if (how == 6) { const Pt* w = P->ptOf("wreck", pl); const float d = w ? hypotf(p.x - w->x, p.z - w->z) : 0; ok = w && d > w->w - 2 && d < w->w + 5; } if (how == 7) ok = sand > 0.15f && path < 0 && p.y > -0.15f && (pl > P_ISLE || (p.y < 0.45f && pond > pd.w + 4));
        if (how == 3 && pl == P_SNOW) { bool by = false; for (int i = P->instOf[pl][0]; i < P->instOf[pl][1] && !by; i++) if (P->inst[i].kind == K_PINE) { const float d = hypotf(P->inst[i].x - p.x, P->inst[i].z - p.z); by = d > 0.9f && d < 2.6f; } ok = ok && by; }
        if (ok && freeSpot(p, 1.0f)) { out = p; return true; }
    } return false;
}
int farBug(int pl) const {
    switch (pl) { case P_DESERT: return chooseNow({ { SCORPION, 3 }, { SCARAB, 1.6f } }, true); case P_JUNGLE: return chooseNow({ { HERCULES, 2.6f }, { DARTFROG, 2.4f }, { MORPHO, 1.4f } }, true); case P_SNOW: return chooseNow({ { WINTERMOTH, 1 } }, true); case P_VOLCANO: return chooseNow({ { SALAMANDER, 3 }, { BRIMSTONE, 0.8f } }, true); case P_CITY: return chooseNow({ { LADYBUG, 1 }, { BRIMSTONE, 1 } }, false); case P_REEF: return SEAHORSE; case P_SWAMP: return chooseNow({ { DARTFROG, 1.0f }, { DRAGONFLY, 2.6f }, { FIREFLY, 2.4f } }, true); case P_CAVE: return underVolcano(pos) ? (int)SALAMANDER : -1; default: return -1; }
}
static constexpr float KINDLY = 0.68f;      // so many of the things one digs, breaks out or beeps at come from the big families
int digItem(int pl) const {
    if (rnd() < (roomOpen[R_LAB] ? 0.10f : 0.04f)) return LUMP; if (rnd() < KINDLY) { const int k = speciesFor(pl, Y_DIG); if (k >= 0) return k; } const float l = roomOpen[R_LAB] ? 1.6f : 0.4f; switch (pl) { case P_DESERT: return choose({ { OILLAMP, 3 }, { RAPTORCLAW, 2.2f }, { COIN, 1.6f }, { POT, 1.2f }, { LUMP, l } }); case P_JUNGLE: return choose({ { JADE, 2.4f }, { MASK, 1.2f }, { POT, 1.6f }, { COIN, 1.6f }, { LUMP, l } }); case P_SNOW: return choose({ { TUSK, 2.2f }, { TOOTH, 1.6f }, { AMMONITE, 1.8f }, { LUMP, l } });
    case P_SWAMP: return choose({ { TOOTH, 1.6f }, { COIN, 1.4f }, { POT, 1.6f }, { WATCH, 0.8f }, { POTATO, 1.2f }, { LUMP, l } });
    case P_CAVE: return choose({ { TOOTH, 2.0f }, { AMMONITE, 2.0f }, { TRILOBITE, 1.6f }, { POT, 1.2f }, { OILLAMP, 1.0f }, { COIN, 0.8f }, { LUMP, l } });
    case P_ISLE: return choose({ { MASK, 3 }, { COIN, 2.4f }, { TOOTH, 2.4f }, { TRILOBITE, 1.4f }, { LUMP, roomOpen[R_LAB] ? 1.8f : 0.5f } }); default: return choose({ { AMMONITE, 3.4f }, { POT, 2.6f }, { TRILOBITE, 2 }, { TOOTH, 0.9f }, { COIN, 0.9f }, { WATCH, 0.8f }, { POTATO, 0.9f }, { LUMP, roomOpen[R_LAB] ? 2.8f : 0.7f } }); }
}
// In the cave there is what the rocks of the town hold, and in the lava tubes what the volcano has. The few rocks on the surface of town are pieces of the same
int oreItem(bool dark, int pl) const { if (pl == P_CAVE && underVolcano(pos)) pl = P_VOLCANO; if (pl == P_TOWN) pl = P_CAVE; if (!dark && rnd() < (roomOpen[R_LAB] ? 0.08f : 0.03f)) return LUMP; if (rnd() < KINDLY) { const int k = speciesFor(pl, Y_ROCK, dark ? 3 : 1); if (k >= 0) return k; }const float l = roomOpen[R_LAB] ? 1.2f : 0.4f; if (pl == P_VOLCANO) return dark ? choose({ { OBSIDIAN, 3 }, { EMERALD, 1 } }) : choose({ { SULFUR, 3 }, { OBSIDIAN, 1.4f }, { IRON, 1.6f }, { COPPER, 1 }, { LUMP, l } }); return dark ? EMERALD : choose({ { IRON, 4 }, { COPPER, 3 }, { AMETHYST, 1.8f }, { GOLD, 1.1f }, { LUMP, l } }); }

// ------------------------------------------------------------------ the metal detector
static constexpr float HEARS = 9.0f, DIGS = 1.0f; static int buriedWant(int pl) { return pl == P_TOWN ? 3 : pl == P_ISLE ? 2 : pl == P_DESERT ? 4 : 0; }
void addBuried(int pl, float away) { for (int n = 0; n < 12; n++) { vec3 p; if (!spot(7, pl, p, away)) return; bool ok = true; for (auto& b : buried) ok = ok && dist2(b.p, p) > 7; if (ok) { buried.push_back({ p, pl }); return; } } }
int nearBuried(float r) const { int b = -1; for (int i = 0; i < (int)buried.size(); i++) { const float d = dist2(buried[i].p, pos); if (d < r) { r = d; b = i; } } return b; }
bool detecting() const { return tool == T_DET && lvl[T_DET] && !inside && !diving() && !biking && (act == A_NONE || act == A_GRAB); }
void updateDetector(float dt) {
    if ((buriedWait -= dt) < 0) { buriedWait = 20; for (int pl = 0; pl <= P_DESERT; pl++) { int n = 0; for (auto& b : buried) n += b.pl == pl; if (n < buriedWant(pl)) addBuried(pl, 8); } } const int i = detecting() ? nearBuried(HEARS) : -1; near_ = i < 0 ? 99 : dist2(buried[i].p, pos); if (i < 0) { beepT = tmax(beepT, 0.0f); beepT = tmin(beepT, 0.3f); return; }
    if ((beepT -= dt) < 0) { const float k = clampf((near_ - 0.7f) / (HEARS - 0.7f), 0, 1); beepT = lerpf(0.10f, 1.15f, k); play(S_BEEP, 0.55f, near_ < DIGS ? 1.5f : 1.0f); }
}
void digBuried(int i) { const vec3 c = buried[i].p; const int pl = buried[i].pl, sp = rnd() < KINDLY ? speciesFor(pl, Y_DETECT) : -1, it = sp >= 0 ? sp : pl == P_DESERT ? choose({ { MEDAL, 2.4f }, { OLDKEY, 2 }, { RING, 1 }, { COIN, 1.4f } }) : choose({ { OLDKEY, 2.4f }, { TOYSOLDIER, 2.2f }, { RING, 1.5f }, { MEDAL, 0.8f }, { COIN, 0.8f } }); vec3 q = c + norm(V(pos.x - c.x + 0.01f, 0, pos.z - c.z)) * 0.5f; q.y = footing(q.x, q.z, c.y + 0.3f); addItem(it, q, 3.2f, false, pl, c.y + 0.1f); cracks.push_back({ c, pl, false, 0, 14 }); buried.erase(buried.begin() + i); buriedWait = rnd(100, 200); play(S_FOUND, 0.7f); }

// ------------------------------------------------------------------ animals. They leave prints, hear people who run, and sleep for a minute after a dart
void layPrint(Beast& b, const BeastDef& D, bool bite = false) { const vec3 side = V(cosf(b.yaw), 0, -sinf(b.yaw)) * ((b.step++ & 1 ? 1 : -1) * D.chest * D.scale * 0.8f); vec3 p = b.p + (bite ? V(0, 0, 0) : side); p.y = P->ground(p.x, p.z); b.prints.push_back({ p, b.yaw, bite }); if (b.prints.size() > 46) b.prints.erase(b.prints.begin()); b.last = b.p; }
void startBeast(int i, float away) {      // finds it a place and walks a trail that leads there
    Beast& b = beasts[i]; const BeastDef& D = BEAST[i]; b.prints.clear(); b.st = ST_AWAY; b.wait = 5; vec3 q; if (!spot(3, D.place, q, away) && !spot(0, D.place, q, away)) return; std::vector<vec3> way(1, q); float a = rnd(0, 6.28f); for (int n = 0; n < 60 && way.size() < 15; n++) { vec3 r = q; for (int k = 0; k < 8; k++) step(r, dirOf(a) * 0.15f, false); if (dist2(r, q) < 0.8f || !roomy(r)) { a += rnd(0.8f, 2.4f); continue; } q = r; way.push_back(q); a += rnd(-0.45f, 0.45f); }
    b.step = 0; for (int k = (int)way.size() - 1; k > 0; k--) { b.p = way[k]; b.yaw = angOf(way[k - 1] - way[k]); if (k == (int)way.size() - 1) layPrint(b, D, true); layPrint(b, D); } b.p = way[0]; b.st = ST_CALM; b.t = b.alert = b.speed = b.told = 0; b.turn = b.yaw; b.wait = rnd(2, 6);
}
bool roomy(vec3 p) const { return P->ground(p.x, p.z) > -0.05f && p.y < P->ground(p.x, p.z) + 0.05f; }      // on dry ground, not on a pier
void wildStart() { buried.clear(); for (int pl = 0; pl <= P_DESERT; pl++) for (int k = 0; k < buriedWant(pl); k++) addBuried(pl, 0); for (int i = 0; i < BEASTS; i++) startBeast(i, 0); }
void wildArrive(int pl) { for (int i = 0; i < BEASTS; i++) if (BEAST[i].place == pl && (beasts[i].st == ST_AWAY || dist2(beasts[i].p, pos) < 16)) startBeast(i, 18); }
int beastNear(float r, float cone) const { int b = -1; for (int i = 0; i < BEASTS; i++) { const Beast& q = beasts[i]; if ((q.st != ST_CALM && q.st != ST_RUN) || BEAST[i].place != isIsle(pos)) continue; const float d = dist2(q.p, pos); if (d < r && fabsf(wrapAngle(angOf(q.p - pos) - yaw)) < cone) { r = d; b = i; } } return b; }
bool freeWay(vec3 a, vec3 b) const { const int pl = placeOf(a); for (int k = 1; k < 20; k++) { const vec3 p = mix(a, b, k / 20.0f); if (P->ground(p.x, p.z) > p.y) return false; for (int i = P->instOf[pl][0]; i < P->instOf[pl][1]; i++) { const InstDef& q = P->inst[i]; if (q.rad > 0.2f && fabsf(q.x - p.x) < q.rad && hypotf(q.x - p.x, q.z - p.z) < q.rad * 0.8f && p.y < q.y + P->models[q.model].hi[1] * q.s) return false; } } return true; }
static constexpr float DART = 11.0f, NAP = 60.0f;
void shootDart() {      // called in the middle of A_DART
    const vec3 from = pos + V(0, 0.95f, 0) + dirOf(yaw) * 0.9f; dartFrom = from; dartTo = from + dirOf(yaw) * 14; dartT = 0; play(S_DART, 0.8f); if (actI < 0) return; Beast& b = beasts[actI]; const BeastDef& D = BEAST[actI]; const vec3 c = b.p + V(0, D.hip * D.scale, 0); if (dist2(b.p, pos) > DART) { toast("Too far away for the dart. Get closer"); return; } if (!freeWay(from, c)) { toast("Something is in the way"); return; }
    dartTo = c; if (b.st == ST_RUN && rnd() < 0.4f) { dartTo += V(0, 0.7f, 0); toast("Missed. It is too fast now"); return; } b.st = ST_SLEEP; b.t = 0; b.speed = 0; play(S_CATCH, 0.7f); toast((std::string("Sleep well, ") + lower(ITEM[D.item].name)).c_str(), D.item);
}
void updateBeasts(float dt) {
    dartT += dt; const int here = inside ? -1 : isIsle(pos); for (int i = 0; i < BEASTS; i++) {
        Beast& b = beasts[i]; const BeastDef& D = BEAST[i]; b.t += dt; if (b.st == ST_AWAY) { if ((b.wait -= dt) < 0) startBeast(i, 16); continue; } const float d = here == D.place ? dist2(b.p, pos) : 999; if (here != D.place && b.st == ST_CALM) continue;
        if (b.told == 0 && d < 60) for (auto& q : b.prints) if (dist2(q.p, pos) < 2.4f) { b.told = 1; toast(found[D.item] ? "Tracks again" : "Fresh tracks. Follow them, and do not run", IC_PAW); play(S_YES); break; }
        float want = 0; if (b.st == ST_CALM) {
            const float hears = speed > 2.3f ? D.hears * (1 - 0.3f * rainK) : speed > 0.4f ? 2.6f : 1.7f; b.alert = d < hears ? b.alert + dt : tmax(0.0f, b.alert - dt * 0.6f); if (b.alert > 0.45f) { b.st = ST_RUN; b.t = 0; b.turn = angOf(b.p - pos) + rnd(-0.4f, 0.4f); b.told = 1; playAt(S_LEAVES, b.p, 0.9f); toast("It heard you", IC_PAW); continue; }
            if (d < hears + 2 && b.alert > 0.05f) b.turn = angOf(pos - b.p); /* looks up */ else if ((b.wait -= dt) < 0) { b.wait = rnd(3, 8); b.turn = b.yaw + rnd(-1.4f, 1.4f); b.phase = 0; } want = b.alert < 0.05f && b.wait > 2.2f && b.wait < 3.6f ? 0.6f * D.scale : 0;
        } else if (b.st == ST_RUN || b.st == ST_LEAVE) { want = b.st == ST_RUN ? 6.4f : 3.2f; if (b.t > (b.st == ST_RUN ? 2.4f : 4.0f) && d > 13) { b.st = b.st == ST_RUN ? ST_CALM : ST_AWAY; b.alert = 0; b.wait = b.st == ST_AWAY ? rnd(170, 280) : rnd(2, 5); if (b.st == ST_AWAY) b.prints.clear(); continue; } if (b.t > 9) { b.st = b.st == ST_RUN ? ST_CALM : ST_AWAY; b.alert = 0; b.wait = b.st == ST_AWAY ? rnd(170, 280) : 3; if (b.st == ST_AWAY) b.prints.clear(); } }
        else if (b.st == ST_SLEEP) { if (b.t > NAP && act != A_MEASURE) { b.st = ST_LEAVE; b.t = 0; b.turn = angOf(b.p - pos); } continue; }
        b.speed = damp(b.speed, want, 6, dt); b.yaw = dampAngle(b.yaw, b.turn, b.st == ST_CALM ? 2.5f : 8, dt); if (b.speed > 0.05f) { const vec3 was = b.p; vec3 q = was; const int n = 1 + (int)(b.speed * dt / 0.12f); for (int k = 0; k < n; k++) step(q, dirOf(b.yaw) * (b.speed * dt / n), false); if (dist2(q, was) < b.speed * dt * 0.45f || !roomy(q)) b.turn = b.yaw + (sinf(i + floorf(time)) > 0 ? 1.1f : -1.1f); if (roomy(q)) b.p = q; b.phase += b.speed * dt * PI / (0.34f * D.scale + 0.10f * b.speed); if (b.st == ST_RUN && dist2(b.p, b.last) > 1.15f) layPrint(b, D); }
    }
}
// It falls on its side, away from where its feet stood. One kneels down behind its back to measure it, or in front of it if there is no room
vec3 lying(int i) const { return beasts[i].p - dirOf(beasts[i].yaw + PI / 2) * (BEAST[i].hip * BEAST[i].scale); }
vec3 kneelFrom = {}, kneelTo = {}; void kneel(int i) {
    const BeastDef& D = BEAST[i]; const vec3 c = lying(i), x = dirOf(beasts[i].yaw + PI / 2); kneelFrom = pos; float best = 1e9f; for (int s = -1; s < 2; s += 2) { const vec3 to = c + x * (s * ((s < 0 ? D.chest * 1.3f : D.hip) * D.scale + 0.42f)); vec3 r = pos; for (int k = 0; k < 40 && dist2(r, to) > 0.05f; k++) { const vec3 v = V(to.x - r.x, 0, to.z - r.z); step(r, norm(v) * tmin(0.12f, dist2(r, to)), false); } const float e = dist2(r, to) * 3 + dist2(to, pos) * 0.2f + (s > 0 ? 0.4f : 0); if (e < best) { best = e; kneelTo = r; } } turnTo(c); actI = i; setAct(A_MEASURE);
}
void kneeling() { const float f = smooth(0, 0.45f, at); pos = V(lerpf(kneelFrom.x, kneelTo.x, f), pos.y, lerpf(kneelFrom.z, kneelTo.z, f)); pos.y = footing(pos.x, pos.z, pos.y + 0.6f); const vec3 c = lying(actI); yaw = dampAngle(yaw, angOf(V(c.x - pos.x, 0, c.z - pos.z)), 14, 1 / 60.0f); }
template<class F> void beastOffers(F offer) const { for (int i = 0; i < BEASTS; i++) if (beasts[i].st == ST_SLEEP && beasts[i].t > 0.8f && BEAST[i].place == isIsle(pos)) offer(G_ANIMAL, i, lying(i), 1.3f + 0.5f * BEAST[i].scale, 1.2f, 0.6f, std::string("Measure the ") + lower(ITEM[BEAST[i].item].name)); }
void measured() { Beast& b = beasts[actI]; if (b.st == ST_SLEEP) { b.t = tmax(b.t, NAP - 5); b.told = 2; } if (give(BEAST[actI].item, true)) toast("The taxidermist makes one from your measurements", IC_PAW); }
void drawBeasts(std::vector<DrawCmd>& d) const {
    const int here = isIsle(pos); for (int i = 0; i < BEASTS; i++) {
        const Beast& b = beasts[i]; const BeastDef& D = BEAST[i]; if (D.place != here || b.st == ST_AWAY) continue; const float seen_ = here == P_DESERT || here == P_SNOW ? 0.0f : 0.05f; for (auto& q : b.prints) if (dist2(q.p, pos) < 34) { const Mat M = mT(q.p + V(0, 0.012f, 0)) * mY(q.yaw); if (q.bite) d.push_back({ mBitten, M, 0, 0, 0, 0 }); else d.push_back({ mTrack, M * mS(tmax(1.25f, 1.45f * D.scale)), seen_, 0, 0, 0 }); }
        const bool nap = b.st == ST_SLEEP; const float fall = nap ? smooth(0.15f, 0.9f, b.t) : 0, k = clampf(b.speed / 5, 0, 1), sw = (0.35f + 0.45f * k) * smooth(0.05f, 0.7f, b.speed), breath = 1 + 0.012f * sinf(time * (nap ? 1.5f : 2.4f) + i), glow = target.kind == G_ANIMAL && target.i == i ? 0.05f + 0.04f * sinf(time * 6) : 0; const float hop = b.speed > 3 ? 0.07f * fabsf(sinf(b.phase)) : 0;
        const Mat B = mT(b.p) * mY(b.yaw) * mS(D.scale) * mT(0, D.chest * 0.96f * fall + hop, 0) * mZ(fall * 1.50f) * mT(0, D.hip * -0.03f * fall, 0); Mat t = B * mT(0, D.hip, 0) * mX(b.speed > 3 ? 0.10f * cosf(b.phase) : 0) * mT(0, -D.hip, 0); t.x = t.x * breath; t.y = t.y * breath; d.push_back({ mBeast[i][0], t, glow, 0, 0, 0 });
        if (nap && b.t > 0.35f) d.push_back({ mBeast[i][3], t, glow, 0, 0, 0 });      // its eyes fall shut
        for (int l = 0; l < 4; l++) { const bool fr_ = l < 2; const float side = l & 1 ? 1.0f : -1.0f; float a = sw * sinf(b.phase + (b.speed > 3 ? (fr_ ? 0 : 2.6f) + (l & 1) * 0.5f : ((l == 0 || l == 3) ? 0 : PI))); a = lerpf(a, fr_ ? 0.55f + 0.12f * side : -0.45f + 0.10f * side, fall); d.push_back({ mBeast[i][fr_ ? 1 : 2], B * mT(side * (fr_ ? D.front : D.rear), D.hip, fr_ ? LEG_F : LEG_R) * mX(-a), glow, 0, 0, 0 }); }
        if (nap && b.t < NAP) d.push_back({ mDart, B * mT(D.chest * 0.98f, D.hip + 0.05f, -0.10f) * mZ(-PI / 2) * mX(PI / 2) * mS(0.55f / D.scale), 0, 0, 0, 0 });
    }
    if (dartT < 0.22f) { const vec3 v = norm(dartTo - dartFrom), x = norm(cross(V(0, 1, 0), v)); const Mat M = { x, cross(v, x), v, mix(dartFrom, dartTo, dartT / 0.22f) }; d.push_back({ mDart, M, 0.2f, 0, 0, 0 }); }
}
int mDart = 0;

// ------------------------------------------------------------------ the flea market: four things a table, others every day
static const int FLEA_ROW = 4, FLEA = 3 * FLEA_ROW; int fleaItem(int k) const { return k < (int)fleaStock.size() ? fleaStock[k] : WATCH; }
void fleaRoll() {      // sets up the tables for the day
    bool ok = fleaDay == day() && fleaStock.size() == FLEA; for (int i : fleaStock) ok = ok && i >= 0; if (ok) return; fleaDay = day(); fleaGone = 0; fleaStock.clear();
    for (int k = 0; k < FLEA; k++) { int it = -1; for (int n = 0; n < 20; n++) { it = k % FLEA_ROW ? speciesFor(P_CITY, Y_FLEA) : -1; if (it < 0) it = fleaOld(k / 2); if (std::find(fleaStock.begin(), fleaStock.end(), it) == fleaStock.end()) break; } fleaStock.push_back(it); }
}
int fleaOld(int k) const {
    const u32 r = dice(day() * 37 + k * 11 + 900) >> 8; if (k % 2 == 0 && r % 4) { static const int S[3] = { TYPEWRITER, GRAMOPHONE, BUST }; return S[(day() + k / 2) % 3]; } static const int L[] = { WATCH, POT, COIN, MICROSCOPE, PAINTING, OILLAMP, OLDKEY, TOYSOLDIER, MEDAL, BOTTLE, SKATE, RING, SEXTANT, AMMONITE, POTATO, ANTLER }; return L[r / 7 % (sizeof L / sizeof L[0])];
}
int fleaPrice(int k) const { static const float F[5] = { 0.6f, 0.8f, 1.1f, 1.3f, 1.5f }; return tmax(5, (int)(ITEM[fleaItem(k)].value * F[(dice(day() * 53 + k * 7 + 77) >> 8) % 5] / 5) * 5); }
bool fleaLeft(int k) const { return !(fleaDay == day() && (fleaGone >> k & 1)); }
bool fleaBuy(int k) { if (!fleaLeft(k)) return false; if (money < fleaPrice(k)) { play(S_NO); toast("Not enough money"); return false; } if (full()) { play(S_NO); toast("Your bag is full. Sell or display something"); return false; } setMoney(-fleaPrice(k)); fleaGone |= 1 << k; play(S_BUY); menu = M_NONE; give(fleaItem(k), true); save(); return true; }
int wantedItem() const { static const int L[] = { AMMONITE, POT, WATCH, GOLD, MASK, EMERALD, OILLAMP, JADE, OBSIDIAN, KOI, SCARAB, CORAL, MEDAL, TOOTH, COIN, ANTLER }; return L[(dice(day() * 91 + 400) >> 8) % (sizeof L / sizeof L[0])]; }
int wantedPays() const { return ITEM[wantedItem()].value * 2; }
bool giveWanted() { const int it = wantedItem(); if (wantedDay == day()) return false; for (int i = (int)bag.size() - 1; i >= 0; i--) if (bag[i] == it) { setMoney(wantedPays()); bag.erase(bag.begin() + i); if (!have(it)) qual[it] = 0; wantedDay = day(); sold = true; play(S_BUY); play(S_COIN); toast((std::string("Sold: ") + ITEM[it].name).c_str(), it); save(); return true; } return false; }
template<class F> void fleaOffers(F offer) const { if (isIsle(pos) != P_CITY) return; for (int s = 0; s < (favorDone(3) ? 3 : 2); s++) { const Pt& q = P->pt("flea", s); offer(G_FLEA, s, V(q.x, q.y, q.z), 2.5f, 1.9f, 0.2f, "Look at the table"); } const Pt& c = P->pt("collector"); offer(G_COLLECTOR, 0, V(c.x, c.y, c.z), 1.7f, 2.1f, 0.1f, "Talk to the collector"); }
void drawFlea(std::vector<DrawCmd>& d) const {
    if (isIsle(pos) != P_CITY) return; static const int WHO[3] = { 2, 3, 1 }; for (int s = 0; s < (favorDone(3) ? 3 : 2); s++) {      // the third one is at home until his clock runs again
        const Pt &q = P->pt("flea", s), &m = P->pt("fleaman", s); for (int k = 0; k < FLEA_ROW; k++) if (fleaLeft(s * FLEA_ROW + k)) { const int it = fleaItem(s * FLEA_ROW + k); d.push_back({ rModel[it], mT(q.x, q.y + 0.865f, q.z) * mY(q.w) * mT((k - 1.5f) * 0.46f, 0, k & 1 ? 0.10f : -0.04f) * standing(it, 0.42f, 0.46f), target.kind == G_FLEA && target.i == s ? 0.05f + 0.04f * sinf(time * 6) : 0.0f, 0, 0, 0 }); }
        Pose p; p.elR = p.elL = 0.9f; p.shR = p.shL = 0.25f; p.inR = p.inL = 0.45f; p.nod = 0.02f * sinf(time * 1.6f + s); if (dist2(V(m.x, 0, m.z), pos) < 8) p.look = clampf(wrapAngle(angOf(pos - V(m.x, 0, m.z)) - m.w), -1, 1); people.draw(d, WHO[s], mT(m.x, m.y, m.z) * mY(m.w), p); }
    const Pt& c = P->pt("collector"); Pose p; p.elR = p.elL = 0.5f; p.shR = p.shL = 0.12f; p.openR = true; const float to = angOf(pos - V(c.x, 0, c.z)), k = smooth(6, 4, dist2(V(c.x, 0, c.z), pos)); people.draw(d, 6, mT(c.x, c.y, c.z) * mY(c.w + wrapAngle(to - c.w) * k), p, target.kind == G_COLLECTOR ? 0.06f : 0);
}
void fleaMenu() {
    char b[96]; const float w = fleaAt < 0 ? 720.0f : 1064.0f, h = 430, x = scrW / 2 - w / 2, y = 360 - h / 2; ui.panel(x, y, w, h, 28); if (closer(x + w - 58, y + 18)) return; std::string m = cash((int)(shownMoney + 0.5f)); const float mw = ui.f->width(m.c_str(), 22); ui.icon(IC_COIN, x + w - 124 - mw, y + 18, 40); ui.text(m.c_str(), x + w - 78, y + 47, 22, col(INK), 1, 0.03f);
    if (fleaAt < 0) {
        const int it = wantedItem(); const bool did = wantedDay == day(), got = have(it) - onShow(it) > 0; ui.text("The collector", x + 32, y + 50, 28, col(INK), 0, 0.04f); ui.icon(it, x + 40, y + 90, 190, did ? 0.4f : 1.0f); snprintf(b, sizeof b, "%s", ITEM[it].name); ui.text(b, x + 262, y + 128, 24, col(INK), 0, 0.04f);
        ui.para(did ? "I have what I wanted. Come back tomorrow, I will want something else." : "This one is missing in my collection, and it keeps me up at night. I pay double.", x + 262, y + 162, 420, 18, col(INK2)); if (!did) { snprintf(b, sizeof b, got ? "Sell it for $%d" : "You do not have one with you ($%d)", wantedPays()); if (ui.button(1420, b, x + 262, y + 330, 420, 54, GOLDB, got, 19) && got) { giveWanted(); menu = M_NONE; } } return;
    }
    ui.text("Flea market", x + 32, y + 50, 28, col(INK), 0, 0.04f); for (int k = 0; k < FLEA_ROW; k++) {
        const int s = fleaAt * FLEA_ROW + k, it = fleaItem(s), pr = fleaPrice(s); const float cx = x + 30 + k * 254; const bool left = fleaLeft(s); ui.box(cx, y + 76, 242, 318, 20, col(0xffffff)); ui.box(cx, y + 76, 242, 318, 20, col(SOFT), 5); if (left) ui.icon(it, cx + 51, y + 86, 140); const char* nm = left ? ITEM[it].name : "Sold to you"; const float ts = tmin(19.0f, 19 * 222 / ui.f->width(nm, 19)); ui.text(nm, cx + 121, y + 252, ts, col(left ? INK : INK2), 0.5f, 0.04f); if (!left) continue; if (!found[it]) { ui.box(cx + 14, y + 90, 60, 26, 13, col(GREENB)); ui.text("New", cx + 44, y + 108, 14, col(0xffffff), 0.5f, 0.04f); }
        snprintf(b, sizeof b, "The stall at home pays $%d", worth(it, 1)); ui.text(b, cx + 121, y + 280, 14, col(INK2), 0.5f); snprintf(b, sizeof b, "Buy for $%d", pr); if (ui.button(1400 + s, b, cx + 18, y + 322, 206, 52, money >= pr ? GREENB : REDB, true, 19)) { fleaBuy(s); return; } }
}

// ------------------------------------------------------------------ what breaks in the museum
bool breakSomething(int kind = -1) {
    if ((int)broken.size() >= BROKEN_MAX) return false; Broken b; b.kind = kind >= 0 ? kind : (int)(rnd() * BREAKS) % BREAKS; b.yaw = rnd(0, 6.28f); std::vector<int> r(1, 0); for (int w = 0; w < WINGS; w++) if (isOpen[w]) r.push_back(1 + w); b.room = r[rndi((int)r.size())]; if (inside && b.room == room) return false; const int now = room; const bool in_ = inside; bool ok = false;
    for (int n = 0; n < 60 && !ok; n++) { vec3 p = b.room ? V(roomX(b.room) + rnd(-17, 17), 0, rnd(4.8f, 38)) : V(hallX + rnd(-13, 13), 0, rnd(-2, 6)); room = b.room; inside = true; const vec3 q = pushIn(p, p, 0.8f); room = now; inside = in_; ok = dist2(p, q) < 0.02f; for (auto& o : broken) ok = ok && !(o.room == b.room && dist2(o.p, p) < 2); b.p = V(p.x, 0, p.z); }
    if (!ok) return false; broken.push_back(b); toast(BREAK[b.kind].news, IC_WRENCH); if (inside) play(S_CRACK, 0.5f); return true;
}
void newDay() { if (!breaks || trial || openCount() < 3) return; if (rnd() < 0.5f) breakSomething(); }      // called by advance() at six in the morning
template<class F> void brokenOffers(F offer) const { for (int i = 0; i < (int)broken.size(); i++) if (broken[i].room == room) offer(G_BROKEN, i, broken[i].p, 1.5f, 1.0f, 0.4f, BREAK[broken[i].kind].fix); }
void fixIt() { if (actI < 0 || actI >= (int)broken.size()) return; const Broken b = broken[actI]; broken.erase(broken.begin() + actI); toast(BREAK[b.kind].done, IC_WRENCH); play(S_FOUND, 0.7f); puff(b.p + V(0, 0.2f, 0), V(0.95f, 0.95f, 0.8f), 14, 1.1f, 5); rate(); save(); }
void drawBroken(std::vector<DrawCmd>& d) const { for (int i = 0; i < (int)broken.size(); i++) { const Broken& b = broken[i]; if (b.room != room) continue; const bool on_ = target.kind == G_BROKEN && target.i == i; const float k = act == A_FIX && actI == i ? smooth(2.2f, 0.4f, at) : 1; Mat M = mT(b.p + V(0, 0.004f, 0)) * mY(b.yaw); if (b.kind == 2) M = M * mT(0, -0.10f * (1 - k), 0); else M = M * mS(0.15f + 0.85f * k); d.push_back({ mBreak[b.kind], M, on_ ? 0.06f + 0.04f * sinf(time * 6) : 0, 0, 0, 0 }); } }

// ------------------------------------------------------------------ on the screen
void wildHud(float py) {      // the detector's lamps above the tools, or what the dart rifle sees
    if (detecting()) { const int n = near_ > HEARS ? 0 : 1 + (int)(9 * clampf(1 - (near_ - 0.8f) / (HEARS - 0.8f), 0, 1)); const float w = 10 * 20 + 20, x = scrW / 2 - w / 2, y = py - 44; ui.pill(x, y, w, 32); for (int i = 0; i < 10; i++) ui.box(x + 14 + i * 20, y + 10, 12, 12, 6, col(i < n ? (i > 7 ? REDB : i > 4 ? GOLDB : GREENB) : SOFT)); }
}
const char* wildTip() const { if (biking) return 0; if (tool == T_DET && near_ < DIGS) return "Dig here"; if (tool == T_DART) { const int i = beastNear(DART, 0.7f); if (i >= 0) return "Shoot the dart"; } return 0; }
