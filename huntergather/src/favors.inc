// favors.inc - included inside struct Game: something is shut in every place, and only the person who lives there can open it. They all want a few finds
// for it first. Whoever got them works for some seconds, then the way is free or the thing is open, and only then do they think about moving into town.
// 0 a sea chest in the sand, 1 the rocks in front of the cave, 2 a sealed jar, 3 the third table of the flea market, 4 a stone box at the temple,
// 5 a tusk in the ice, 6 the grate in front of the lava tubes, 7 a chest under a fallen log
struct FavorDef { int want; const char *what, *ask, *done, *thing, *look, *news; int prize[3]; float solid; };
static const FavorDef& favor(int k) {
    static const FavorDef F[LOTS_N] = {
        { 3, "a river stone", "See that chest in the sand? I would dig it out, but the wind lifts my roof whenever I turn around. Three river stones would hold it down.", "There she is! I only wanted to know if I still can. What is inside is yours.", "the sea chest", "Stuck deep in the sand. The beachcomber seems to know about it", "Marlo dug out the sea chest", { COIN, RING, -1 }, 0.72f },
        { 3, "something to eat", "I can dig us through, but not on an empty stomach. Bring me three things to eat. Fruit or fish, I am not picky.", "And that is that. Mind your head, and follow the lamps. I will be down there.", "the fallen rocks", "Far too heavy. The miner next to them has a pickaxe", "Bram cleared the way into the cave", { -1, -1, -1 }, 0.80f },
        { 3, "a shell", "That jar has been shut for three thousand years, and I will not break it. With lime I can loosen the seal. Shells are lime. Three will do.", "Hear that? Three thousand years old, that air. Go on, look inside.", "the sealed jar", "Sealed all around. The potter would never forgive you", "Zara opened the old jar", { OILLAMP, POT, -1 }, 0.58f },
        { 3, "a piece of metal", "The man from that table went home. His clock stands still, so he thinks it is Sunday. I need three pieces of metal for new wheels. Iron, copper, whatever your cave has.", "Listen to it tick! He will be back at his table before you can turn around.", "the covered table", "Closed. Something ticks under the cloth, but not very well", "The third table of the flea market is open", { -1, -1, -1 }, 0 },
        { 3, "a gemstone", "Three round holes in the lid, you see? The birds in the carvings all carry a stone. Bring me three gemstones, and we will find out.", "It moves! Nobody has seen this in twelve hundred years. I have to sit down.", "the stone box", "Three empty holes in the lid. The bird watcher keeps staring at them", "Tomas opened the stone box", { JADE, MASK, -1 }, 0.80f },
        { 3, "a piece of fruit", "There is a whole tusk in that ice! Hot jam would melt it, I have tried with a spoon. But nothing grows here. Three pieces of fruit, and I cook.", "Look at it go. Raspberry would have been faster.", "the ice", "Something long and curved is frozen in there. The baker has an oven", "Inga melted the ice", { TUSK, -1, -1 }, 0.95f },
        { 2, "a desert rose", "I put that grate up, so nobody falls into the tubes. The lock melted. I could blow a glass key, but only from good sand. Two desert roses, that is the best sand there is.", "A key made of glass! It works exactly once, so I left it open. Watch the puddles, they glow for a reason.", "the grate", "The lock is one lump of melted iron. The glassblower put it there", "Rocco opened the way into the lava tubes", { -1, -1, -1 }, 0 },
        { 3, "a fish", "My old chest is under that log since the storm. It will not roll, but it will slide. Fish oil! Bring me three fish, and that log goes off like a bar of soap.", "Ha! Did you see that? My hands will smell for a month. Help yourself.", "the log", "Too heavy to roll. The herbalist looks as if she had a plan", "The log is off Willa's chest", { MEDAL, AMBER, -1 }, 0.80f },
    }; return F[k];
}
static constexpr float JOB_S = 5.0f, BEAT = 0.80f; static int prizes(int k) { int n = 0; while (n < 3 && favor(k).prize[n] >= 0) n++; return n; }
int given[LOTS_N] = {}, prizeLeft[LOTS_N] = {}, askNext = -1; float favT[LOTS_N] = {} /* below 0: not at work */, lidF[LOTS_N] = {}, askT = 0; bool bramOut = true /* he stands in front of the cave and not in it */, favorsRead = false; vec3 fvAt[LOTS_N] = {}, bramAt = {}; float fvYaw[LOTS_N] = {}; Mat mouthM[2] = {};
int mBoulder[2] = {}, mGrate = 0, mJar = 0, mJarLid = 0, mCist = 0, mCistLid = 0, mCover = 0, mIce = 0, mChest = 0;
bool worksAt(int k) const { return favT[k] >= 0; }
bool favorDone(int k) const { return (moved >> k & 1) || (given[k] >= favor(k).want && !worksAt(k)); }
float openK(int k) const { return favorDone(k) ? 1.0f : worksAt(k) ? clampf(favT[k] / JOB_S, 0, 1) : 0.0f; }
static int favorPlace(int k) { return k == 1 ? (int)P_TOWN : neighbor(k).place; }
void clearFavors() { for (int k = 0; k < LOTS_N; k++) { given[k] = 0; prizeLeft[k] = prizes(k); favT[k] = -1; lidF[k] = 0; } bramOut = true; askNext = -1; favorsRead = false; }
void allFavors() { for (int k = 0; k < LOTS_N; k++) { given[k] = favor(k).want; favT[k] = -1; lidF[k] = 1; } bramIn(); }
void oldFavors() { for (int k = 0; k < LOTS_N; k++) if ((moved >> k & 1) || (k == 1 && (seen >> P_CAVE & 1)) || (k == 6 && (seen >> P_CAVE & 1) && (seen >> P_VOLCANO & 1)) || (k == 3 && (seen >> P_CITY & 1))) given[k] = favor(k).want; }      // a save from before anything was shut
void bramIn() { bramOut = false; if (!(moved >> 1 & 1)) { nb[1].p = homeAt[1]; nb[1].speed = 0; } }

// what each of them takes
static bool likes(int k, int i) {
    if (i < 0) return false; const char* f = species(i) ? kind(i).fam : ""; auto fam = [&](std::initializer_list<const char*> l) { for (const char* s : l) if (!strcmp(f, s)) return true; return false; }; const bool fruit = i == APPLE || i == PEAR || i == STRAWBERRY || i == COCONUT || i == PUMPKIN || fam({ "roundfruit", "pear", "berries", "strawberry" }), fishy_ = i == PERCH || i == MACKEREL || i == SALMON || i == EEL || i == CHARFISH || fam({ "perch", "carp", "mackerel", "salmon", "eel", "flatfish" });
    switch (k) { case 0: return i == RIVERSTONE || fam({ "pebble" }); case 1: return fruit || fishy_; case 2: return i == SCALLOP || i == CONCH || fam({ "scallop", "conch", "spiral", "cowrie" }); case 3: return i == IRON || i == COPPER || i == GOLD || fam({ "nugget" }); case 4: return i == AMETHYST || i == EMERALD || i == CUTAMETHYST || i == CUTEMERALD || fam({ "gem", "crystals", "cubes" }); case 5: return fruit; case 6: return i == DESERTROSE || fam({ "rosetta" }); default: return fishy_; }
}
// the one that is missed least: the cheapest, and nothing the museum still waits for as long as there is another one
int giveSlot(int k) const { int b = -1, best = 1 << 30; for (int s = 0; s < (int)bag.size(); s++) if (likes(k, bag[s])) { const int v = ITEM[bag[s]].value + (have(bag[s]) == 1 ? 1000 : 0); if (v < best) { best = v; b = s; } } return b; }
bool wants(int k) const { return (met >> k & 1) && !favorDone(k) && !worksAt(k); }
void wantedBy(int item) { for (int k = 0; k < LOTS_N; k++) if (wants(k) && likes(k, item)) { int n = 0; for (int i : bag) n += likes(k, i); if (n <= favor(k).want - given[k]) toast((std::string(neighbor(k).name) + " could use this").c_str(), item); } }

// where the things are. They keep away from the paths and from everything that stands around
void favorsInit() {
    for (int m = 0; m < 2; m++) { const Pt& q = caveIn(m); float best = 1e9f; const int pl = m ? P_VOLCANO : P_TOWN; for (int i = P->instOf[pl][0]; i < P->instOf[pl][1]; i++) { const InstDef& e = P->inst[i]; const float d = hypotf(e.x - q.x, e.z - q.z); if (!strncmp(P->models[e.model].name, "cavemouth", 9) && d < best) { best = d; mouthM[m] = instMat(e); mouthM[m].t.y = tmin(mouthM[m].t.y, q.y); } } if (best > 6) fatal("There is no way into the cave"); }
    fvAt[1] = mPt(mouthM[0], V(0, 0, 2.05f)); fvYaw[1] = caveIn(0).w; fvAt[6] = mPt(mouthM[1], V(0, 0, 1.9f)); fvYaw[6] = caveIn(1).w; { const Pt& t = P->pt("flea", 2); fvAt[3] = V(t.x, t.y, t.z); fvYaw[3] = t.w; }
    { const vec3 to = mPt(mouthM[0], V(1.75f, 0, 2.75f)); float best = 1e9f; bramAt = to; for (const vec3& q : spots[P_TOWN]) if (dist2(q, to) < best) { best = dist2(q, to); bramAt = q; } if (best > 1.5f) LOG("favors: Bram stands %.1f m away from the rocks", best); }
    for (int k : { 0, 2, 4, 5, 7 }) {
        const int pl = favorPlace(k); float best = 1e9f; for (const vec3& q : spots[pl]) { const float d = dist2(q, homeAt[k]); if (d < 1.85f || d > 7 || slopeAt(q.x, q.z) > 0.30f || !freeSpot(q, 0)) continue; vec3 t = q; pushOut(t, favor(k).solid + 0.35f); if (dist2(t, q) > 0.01f) continue; const float path = P->field(q.x, q.z, 2), c = fabsf(d - 2.0f) + (path > -0.9f ? 4.0f : 0.0f) + (wetAt(q.x, q.z) > 0.01f || q.y < 0.05f ? 5.0f : 0.0f); if (c < best) { best = c; fvAt[k] = q; } }
        if (best > 1e8f) fatal("No room for what is shut"); if (best > 2.5f) LOG("favors: %s is not where it should be (%.1f)", favor(k).thing, best); fvAt[k].y = P->ground(fvAt[k].x, fvAt[k].z); fvYaw[k] = angOf(homeAt[k] - fvAt[k]) + (k & 2 ? 0.45f : -0.45f);
    }
    mBoulder[0] = P->model("rock1"); mBoulder[1] = P->model("rock2"); mGrate = P->model("grate"); mJar = P->model("bigjar"); mJarLid = P->model("jarlid"); mCist = P->model("cist"); mCistLid = P->model("cistlid"); mCover = P->model("fleacover"); mIce = P->model("iceberg"); mChest = P->model("chest"); clearFavors();
}
bool nearFavor(vec3 p, int pl) const { if (!neighborsSet) return false; for (int k = 0; k < LOTS_N; k++) if (favorPlace(k) == pl && dist2(fvAt[k], p) < favor(k).solid + 0.9f) return true; return pl == P_TOWN && dist2(bramAt, p) < 0.9f; }
float solidF(int k) const { return (k == 1 || k == 5) && favorDone(k) ? 0.0f : favor(k).solid; }

// ------------------------------------------------------------------ asking, giving, working
bool talkFavor(int k, bool first) {      // true: that was all there is to say for now
    if (favorDone(k)) return false; const FavorDef& F = favor(k); Folk& f = nb[k]; f.say = 9; askNext = -1; if (worksAt(k)) { nbSays[k] = "One step back, please."; f.say = 3; return true; } if (first) { nbSays[k] = neighbor(k).hello; f.say = 5.4f; askNext = k; askT = 5.0f; return true; }
    const int s = giveSlot(k); if (s < 0) { nbSays[k] = F.ask; if (given[k]) nbSays[k] = std::string("Thank you again for the ") + (given[k] == 1 ? "first one. " : "first two. ") + (F.want - given[k] == 1 ? "One more, and I start." : "Two more, and I start."); return true; }
    const int it = bag[s]; bag.erase(bag.begin() + s); if (!have(it)) qual[it] = 0; given[k]++; play(S_PLACE); play(S_YES); toast((std::string("Gave away: ") + ITEM[it].name).c_str(), it); const int more = F.want - given[k];
    if (more > 0) nbSays[k] = more == 1 ? "Oh, that one is good. One more." : "Just right! Two more."; else { favT[k] = 0; nbSays[k] = "That is all I need. Stand back and watch."; f.say = 3; } saveWait = tmin(saveWait, 1.0f); return true;
}
void favorReady(int k) { favT[k] = -1; given[k] = favor(k).want; nbSays[k] = favor(k).done; nb[k].say = 9; toast(favor(k).news, IC_HAND); play(S_NEW, 0.8f); saveWait = tmin(saveWait, 0.5f); }
void updateFavors(float dt) {
    if (askNext >= 0 && (askT -= dt) < 0) { if (!favorDone(askNext) && !worksAt(askNext)) { nbSays[askNext] = favor(askNext).ask; nb[askNext].say = 11; } askNext = -1; }
    for (int k = 0; k < LOTS_N; k++) {
        if (worksAt(k)) { const float hits = k == 1 ? 0.31f : k == 0 ? 0.24f : 0.40f, was = favT[k]; favT[k] += dt; if (floorf((was - hits) / BEAT) != floorf((favT[k] - hits) / BEAT) && favT[k] > hits && favT[k] < JOB_S) { static const int S_[LOTS_N] = { S_DIG, S_CLINK, S_SAND, S_CLINK, S_PLACE, S_SPLASH, S_CLINK, S_WOOD }; static const u32 C_[LOTS_N] = { 0xffd4a7, 0xb6bbf5, 0xffffff, 0xffcf70, 0x9d80ff, 0xc5e8fe, 0xffad5b, 0x7e3749 }; const Col c = col(C_[k]); const vec3 e = fvAt[k] + norm(V(nb[k].p.x - fvAt[k].x, 0, nb[k].p.z - fvAt[k].z)) * 0.55f + V(0, k == 1 || k == 6 ? 1.3f : 0.6f, 0); playAt(S_[k], fvAt[k], 0.9f, rnd(0.9f, 1.1f)); puff(e, V(c.r, c.g, c.b), 14, 1.8f, 6); if (k == 1) playAt(S_CRACK, fvAt[k], 0.6f, rnd(0.8f, 1.0f)); } if (favT[k] >= JOB_S) favorReady(k); }
        lidF[k] = favorDone(k) ? tmin(1.0f, lidF[k] + dt / 0.9f) : 0; }
    if (bramOut && favorDone(1) && (inside || isIsle(pos) != P_TOWN || dist2(pos, bramAt) > 45)) bramIn();      // back to his work as soon as nobody looks
}
template<class F> void favorOffers(F offer) const {
    const int pl = isIsle(pos); for (int k = 0; k < LOTS_N; k++) { if (favorPlace(k) != pl || worksAt(k)) continue; const float R = k == 1 || k == 6 ? 2.3f : k == 3 ? 2.5f : favor(k).solid + 1.05f, y = k == 1 || k == 6 ? 2.2f : k == 4 ? 1.3f : 1.5f; if (!favorDone(k)) offer(G_FAVOR, k, fvAt[k], R, y, -0.15f, std::string("Look at ") + favor(k).thing); else if (prizeLeft[k] > 0) offer(G_FAVOR, k, fvAt[k], R, y, 0.3f, std::string(k == 5 ? "Take: " : "Take out: ") + ITEM[favor(k).prize[prizeLeft[k] - 1]].name); }
}
void useFavor(int k) { if (!favorDone(k)) { toast(favor(k).look); play(S_NO); return; } if (lidF[k] < 0.8f || prizeLeft[k] <= 0) return; if (give(favor(k).prize[prizeLeft[k] - 1], true)) { prizeLeft[k]--; save(); } }

// ------------------------------------------------------------------ what the goal line and the map say about them
std::string wish(int k, const char* how) const { char b[120]; snprintf(b, sizeof b, how, neighbor(k).name, favor(k).what, given[k], favor(k).want); return b; }
bool favorGoal(int k, std::string& s, vec3* where, int* icon) const {
    if (worksAt(k) || (moved >> k & 1 && !prizeLeft[k])) return false; auto at_ = [&](vec3 p, float up) { *where = p + V(0, up, 0); *icon = IC_HAND; }; if (favorDone(k)) { if (!prizeLeft[k]) return false; at_(fvAt[k], 2.0f); s = std::string("Something is waiting for you: ") + ITEM[favor(k).prize[prizeLeft[k] - 1]].name; return true; }
    if (!(met >> k & 1)) { at_(nb[k].p, 2.9f); s = k == 1 ? "The cave behind the quarry is shut. Talk to the miner there" : std::string("Somebody lives here. Say hello to the ") + neighbor(k).work; return true; } if (giveSlot(k) < 0) return false; at_(nb[k].p, 2.9f); s = wish(k, "Give %s %s (has %d of %d)"); return true;
}
std::string wishFor(int k) const { return wants(k) ? wish(k, "%s needs %s (has %d of %d)") : std::string(); }

// ------------------------------------------------------------------ drawing
static Pose holding(Pose p, float shR, float deg) { p.shR = shR; p.elR = 0.95f; p.inR = -0.20f; p.out = 0.12f; p.openR = false; poleAt(p, deg); return p; }
Pose working(int k, Pose p, int& tool_) const {      // the same strokes the curator makes
    const float t = fmodf(favT[k], BEAT); if (k == 1) { tool_ = T_PICK; return strokePick(holding(p, 0.22f, 142), t); } if (k == 0) { tool_ = T_SHOVEL; Pose q = strokeShovel(holding(p, 0.22f, 100), t); q.fistL = true; reachLeft(q, V(0, 0, 0.27f)); return q; }
    const float s = sinf(favT[k] * 2 * PI / BEAT), in_ = smooth(0, 0.3f, favT[k]) * smooth(JOB_S, JOB_S - 0.3f, favT[k]); Pose h = p; h.shR = 0.95f + 0.22f * s; h.elR = 0.55f - 0.15f * s; h.shL = 0.95f - 0.22f * s; h.elL = 0.55f + 0.15f * s; h.inR = h.inL = 0.18f; h.lean = 0.16f; h.nod = 0.14f; h.hipR = -0.18f; h.hipL = 0.22f; h.kneeR = 0.08f; h.kneeL = 0.16f; Pose o = mix(p, h, in_); o.openR = true; return o;
}
void drawFavors(FrameDesc& f, int pl, float pulse) const {
    auto put = [&](int m, const Mat& M, float glow = 0) { f.draws.push_back({ m, M, glow, 0, 0, 0 }); }; auto prize = [&](int k, const Mat& M, float w, float h, float up) { if (!prizeLeft[k] || lidF[k] <= 0) return; const int it = favor(k).prize[prizeLeft[k] - 1]; f.draws.push_back({ rModel[it], M * standing(it, w, h), 0.05f + (target.kind == G_FAVOR && target.i == k ? pulse * 0.6f : 0), 0, 0, 0, 0.5f }); twinkle(f, fvAt[k] + V(0, up, 0), 0.5f, 1.8f, 0.3f * k, 0xffe9a0); };
    for (int k = 0; k < LOTS_N; k++) {
        const int at_ = favorPlace(k); if (at_ != pl && !(at_ <= P_ISLE && pl <= P_ISLE)) continue; const float K = openK(k), lid = smooth(0, 1, lidF[k]), glow = target.kind == G_FAVOR && target.i == k ? pulse * 0.4f : 0; const Mat M = mT(fvAt[k]) * mY(fvYaw[k]); const Mat flip = { V(-1, 0, 0), V(0, 1, 0), V(0, 0, 1), V(0, 0, 0) };
        switch (k) {
        case 0: { const Mat C = M * mT(0, -0.36f * (1 - K), 0) * mZ(0.16f * (1 - K)) * mX(-0.10f * (1 - K)); put(mChest, C, glow); put(mLid, C * mT(0, 0.49f, -0.34f) * mX(-1.95f * lid), glow); prize(k, C * mT(0, 0.24f, 0), 0.44f, 0.36f, 0.55f); break; }
        case 1: { static const float B[12][5] = { { 0.06f, 1.44f, -0.22f, 0.92f, 1.1f }, { -0.46f, 1.02f, -0.16f, 0.98f, 2.2f }, { 0.50f, 0.98f, -0.12f, 1.02f, 0.4f }, { -0.74f, 0.50f, -0.04f, 1.02f, 3.0f }, { 0.02f, 0.52f, 0.06f, 1.08f, 5.1f }, { 0.76f, 0.48f, -0.04f, 1.02f, 1.7f }, { -0.98f, -0.04f, 0.08f, 1.0f, 0.9f }, { -0.34f, -0.04f, 0.30f, 1.0f, 4.0f }, { 0.38f, -0.04f, 0.28f, 1.02f, 2.6f }, { 0.98f, -0.04f, 0.08f, 0.96f, 5.6f },{ -0.80f, 0, 0.72f, 0.40f, 1.9f }, { 0.92f, 0, 0.70f, 0.36f, 3.7f } };
            for (int i = 0; i < 12; i++) { const float gone = smooth(i / 12.0f, (i + 0.9f) / 12.0f, K); if (gone >= 1) continue; const float s = B[i][3] * (1 - 0.7f * gone); put(mBoulder[i % 2], M * mT(B[i][0] + (B[i][0] < 0 ? -0.5f : 0.5f) * gone, B[i][1] * (1 - gone), B[i][2] + 0.5f * gone) * mY(B[i][4]) * mS(s), glow); } break; }
        case 2: put(mJar, M, glow); put(mJarLid, M * mT(0.62f * lid, 1.06f - 1.02f * lid * lid + 0.10f * sinf(lid * PI) + (worksAt(k) ? 0.012f * sinf(favT[k] * 40) : 0), 0.10f * lid), glow); prize(k, M * mT(0, 0.98f, 0), 0.40f, 0.42f, 1.25f); break;
        case 3: if (!favorDone(3)) put(mCover, mT(fvAt[3] + V(0, 0.86f, 0)) * mY(fvYaw[3]), glow); break;
        case 4: { const float s = smooth(0.35f, 1.0f, K); put(mCist, M, glow); const Mat L = M * mT(0, 0.62f, -0.62f * s) * mX(-0.18f * s); put(mCistLid, L, glow); for (int i = 0; i < given[4]; i++) put(rModel[CUTAMETHYST], L * mT(-0.36f + 0.36f * i, 0.055f, 0) * standing(CUTAMETHYST, 0.17f, 0.15f), 0.3f + 0.3f * K); prize(k, M * mT(0, 0.30f, 0.12f), 0.46f, 0.42f, 0.75f); break; }
        case 5: { const float s = 1 - smooth(0, 1, K); if (s > 0.02f) { Mat I = M * mS(0.80f); I.y = I.y * s; I.x = I.x * (0.55f + 0.45f * s); I.z = I.z * (0.55f + 0.45f * s); put(mIce, I, glow); } if (prizeLeft[k]) { const int it = favor(k).prize[0]; const Mat T = M * mT(0.12f * s, 0.24f * s, 0.47f * s) * standing(it, 1.0f, 0.62f); f.draws.push_back({ rModel[it], T, 0.04f + glow, 0, 0, 0, 0.4f }); twinkle(f, fvAt[k] + V(0, 0.6f, 0), 0.5f, 2.2f, 0.4f, 0xffe9a0); } break; }
        case 6: { const float a = 1.75f * smooth(0.35f, 1.0f, K); put(mGrate, mouthM[1] * mT(-1.21f, 0, 1.90f) * mY(-a), glow); put(mGrate, mouthM[1] * mT(1.21f, 0, 1.90f) * mY(a) * flip, glow); break; }
        case 7: { put(mChest, M, glow); put(mLid, M * mT(0, 0.49f, -0.34f) * mX(-1.95f * lid), glow); const float s = smooth(0, 1, K); put(mLog, M * mT(0, lerpf(0.94f, 0.17f, s * s) + 0.12f * sinf(s * PI), -0.95f * s) * mY(0.16f + 0.25f * s) * mZ(0.10f * (1 - s)) * mX(-3.4f * s), glow); prize(k, M * mT(0, 0.24f, 0), 0.44f, 0.36f, 0.55f); break; }
        }
    }
}
