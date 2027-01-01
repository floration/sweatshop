// neighbors.inc - included inside struct Game: how the village grows. Eight people live in the places far away. Whoever has talked to the curator there and sees
// the museum grow packs up and moves into the new quarter in the north of town, a house each. Also here: the way into the cave and back, and the walkers in the city.
static const int LOTS_N = 8, WALKERS = 3;
struct NeighborDef { const char *name, *from, *work; int who, place; float x, z; const char *house, *hello, *here, *lines[3]; };      // x, z: where one meets them, measured from the middle of their place, z to the north as in tools\places.py
static const NeighborDef& neighbor(int k) {
    static const NeighborDef N[LOTS_N] = {
        { "Marlo", "the island", "beachcomber", 13, P_ISLE, 119, 2, "cottage4", "A museum, over there? I walk this beach every morning. I could tell you things about shells.", "The beach here is longer than mine was. More to pick up.", { "After a storm I am up before the gulls. That is when the good things lie there.", "Conches are never empty. Somebody small always moved in.", "I still row over now and then. The palms miss me, I think." } },
        { "Bram", "the cave", "miner", 14, P_CAVE, -27, -58, "cottage2", "Stop right there! The roof came down on Monday, and my whole mine is behind it.", "Windows! I had forgotten about windows.", { "The dark rock is worth the steel. Take a good pickaxe down.", "Follow the glowing caps and you come to the lake. Things swim in it that never saw the sun.", "There are old bones in the northern hall. Nobody knows how they got down there." } },
        { "Zara", "the desert", "potter", 15, P_DESERT, -73, 217 /* near the tents */, "cottage1", "Sit down, it is too hot to stand. You collect pots? I make them. The old ones here are better.", "The clay by the pond is wonderful. I have not slept in two days.", { "Scorpions come out when the sand cools. I shake my shoes every morning, even here.", "Around the ruin the ground is full of broken things. I like broken things.", "A pot with a crack still tells you who drank from it." } },
        { "Odette", "the city", "clock maker", 16, P_CITY, 6.6f, 13.4f /* next to the closed table */, "cottage5", "A quiet town with a museum? Do you know how loud it is here at six in the morning?", "I can hear my own clocks here. All eleven of them.", { "The third table at the flea market is the one to look at first.", "The collector pays double, and he always acts as if he did you a favor.", "Old watches run better when somebody carries them around." } },
        { "Tomas", "the jungle", "bird watcher", 17, P_JUNGLE, 14.5f, 29 /* in front of the temple */, "cottage3", "Shh. No, it is gone. Well, hello! You walk softly for somebody with that much luggage.", "I counted nineteen kinds from my own bed this morning.", { "The blue butterflies sit still when a cloud comes over. That is your moment.", "If you hear nothing at all in the jungle, somebody large is listening too.", "Feathers fall for free. No need to bother the bird." } },
        { "Inga", "the snowy island", "baker", 18, P_SNOW, 6, -56, "cottage6", "You came all this way without a hat? Here, warm your hands. The oven is always on.", "Nobody here is ever cold, but they all still buy bread. I like it.", { "White bears look slow. They are not.", "Snow keeps things. Tusks, teeth, once a whole lunch.", "The secret is butter. It is always butter." } },
        { "Rocco", "the volcano", "glassblower", 19, P_VOLCANO, -18.6f, -6.8f /* next to the way down */, "cottage4", "Best furnace in the world, and it costs me nothing! Only the commute is terrible.", "My furnace here is smaller, but it has never tried to kill me.", { "The tubes under the mountain are full of red crystals. Watch the glowing puddles.", "Obsidian is glass that nobody had to blow. It makes me a little jealous.", "Black sand gets hot by noon. Look for things in the morning." } },
        { "Willa", "the swamp", "herbalist", 20, P_SWAMP, 37, -27, "cottage2", "It is not raining, it is only wet. Everything worth picking likes it wet.", "It stops raining here! I had to buy a second bucket for the garden.", { "Frogs know the weather. Ask them politely.", "The best mushrooms grow where nobody wants to stand.", "I dry herbs over the stove. The whole street smells of mint now." } },
    }; return N[k];
}
static int neighborNeeds(int nth) { static const int N[LOTS_N] = { 6, 14, 24, 36, 50, 68, 90, 115 }; return N[clampi(nth, 0, LOTS_N - 1)]; }      // so many pieces on display before the first, the second... moves
static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
u32 met = 0, moved = 0; vec3 lots[LOTS_N] = {}, homeAt[LOTS_N] = {}; float lotYaw[LOTS_N] = {}; int mHouse[LOTS_N] = {}, mLotSign = 0, lampBase = -1; bool neighborsSet = false; Folk nb[LOTS_N] = {}, walker[WALKERS] = {}; std::string nbSays[LOTS_N]; float moveWait = 0; int lotOf[LOTS_N] = {} /* which lot each of them has, -1 none */;
vec3 lotAt(int k) const { return lots[k]; }
bool specHere(int k) const { return openCount() > k; }      // the four experts come one after the other, one for every wing that opens
int movedCount() const { int n = 0; for (int k = 0; k < LOTS_N; k++) n += moved >> k & 1; return n; }
int houseOn(int lot) const { for (int k = 0; k < LOTS_N; k++) if ((moved >> k & 1) && lotOf[k] == lot) return k; return -1; }
int nextMover() const { for (int k = 0; k < LOTS_N; k++) if (((met & ~moved) >> k & 1) && favorDone(k)) return k; return -1; }
void neighborsInit() {
    for (int k = 0; k < LOTS_N; k++) {
        const NeighborDef& N = neighbor(k); const Pt& l = P->pt(("lot" + std::to_string(k)).c_str()); lots[k] = V(l.x, l.y, l.z); lotYaw[k] = l.w; mHouse[k] = P->model(N.house); const vec3 to = V(N.x, 0, (N.place > P_ISLE ? N.place * 1000.0f : 0) - N.z); float best = 1e9f; homeAt[k] = to;
        for (const vec3& q : spots[N.place]) if (dist2(q, to) < best && P->field(q.x, q.z, 2) < 0) { best = dist2(q, to); homeAt[k] = q; }
        if (best > 6) LOG("neighbors: %s stands %.1f meters from the place planned", N.name, best);
    }
    mLotSign = P->model("sign"); favorsInit(); neighborsSet = true;
}
void housesLit() { if (lampBase < 0) return; lampAt.resize(lampBase); lampK.resize(lampBase); for (int k = 0; k < LOTS_N; k++) if (moved >> k & 1) { lampAt.push_back(mPt(houseMat(k), V(0.75f, 1.1f, 1.95f))); lampK.push_back(0.6f); } if (alState == AL_HERE) { lampAt.push_back(ufoAt + V(0, 0.9f, 0)); lampK.push_back(-0.9f); lampAt.push_back(ufoAt + V(3, 1, 0)); lampK.push_back(-0.9f); } /* below zero: green */ }
Mat houseMat(int k) const { const int l = clampi(lotOf[k], 0, LOTS_N - 1); return mT(lots[l]) * mY(lotYaw[l]); }
// the ring road of the quarter, in the same twelve steps as LOOP in tools\export.py
vec3 ringAt(int i) const { const Pt& g = P->pt("green"); const float a = i * PI / 6; return V(g.x + 20 * cosf(a), 0, g.z - 15 * sinf(a)); }
void neighborsStart() {
    int l = 0; for (int k = 0; k < LOTS_N; k++) lotOf[k] = -1; for (int k = 0; k < LOTS_N; k++) if (moved >> k & 1) lotOf[k] = l++;
    for (int k = 0; k < LOTS_N; k++) { Folk f = {}; f.who = neighbor(k).who; f.dir = k & 1 ? 1 : -1; f.line = k; f.p = homeAt[k]; f.yaw = k * 0.7f; nb[k] = f; if (moved >> k & 1) settle(k); } bramOut = !favorDone(1); if (bramOut) { nb[1].p = bramAt; nb[1].yaw = angOf(fvAt[1] - bramAt); }
    static const float S[WALKERS][2] = { { 35.2f, 0 }, { -44.2f, 10 }, { 16, -16 } }; for (int i = 0; i < WALKERS; i++) { Folk f = {}; f.who = 21 + i; f.dir = i == 1 ? -1 : 1; f.p = V(S[i][0], 0, P_CITY * 1000.0f + S[i][1]); f.p.y = P->ground(f.p.x, f.p.z); f.at = i == 1 ? 2 : 0; walker[i] = f; }
    housesLit();
}
void settle(int k) { Folk& f = nb[k]; const int l = lotOf[k]; const vec3 p = lots[l] + dirOf(lotYaw[l]) * 3.4f; f.p = V(p.x, P->ground(p.x, p.z), p.z); float best = 1e9f; for (int i = 0; i < 12; i++) if (dist2(ringAt(i), f.p) < best) { best = dist2(ringAt(i), f.p); f.at = i; } f.wait = 4; f.yaw = lotYaw[l]; }
void moveIn(int k) { if (moved >> k & 1) return; lotOf[k] = movedCount(); moved |= 1u << k; met |= 1u << k; favT[k] = -1; if (k == 1) bramOut = false; settle(k); housesLit(); }
bool atHome(int k) const { return !(moved >> k & 1); }      // still where they come from
int neighborPlace(int k) const { return (moved >> k & 1) || (k == 1 && bramOut) ? (int)P_TOWN : neighbor(k).place; }
void updateNeighbors(float dt) {
    if (!neighborsSet) return; updateFavors(dt); const int pl = inside ? -1 : isIsle(pos); moveWait = tmax(0.0f, moveWait - dt); const int nx = nextMover();
    if (nx >= 0 && moveWait <= 0 && !trial && menu == M_NONE && (pl != P_TOWN || pos.z > -30) && displayed() >= neighborNeeds(movedCount())) { moveIn(nx); moveWait = 240; toast((std::string(neighbor(nx).name) + " from " + neighbor(nx).from + " moved into town").c_str(), IC_HAND); play(S_FOUND, 0.8f); saveWait = tmin(saveWait, 1.0f); }
    for (int k = 0; k < LOTS_N; k++) { Folk& f = nb[k]; f.say = tmax(0.0f, f.say - dt); if (neighborPlace(k) != pl) continue; const bool near_ = dist2(f.p, pos) < 3.6f; if (atHome(k)) { f.speed = 0; if (worksAt(k)) f.yaw = dampAngle(f.yaw, angOf(fvAt[k] - f.p), 9, dt); else if (near_) f.yaw = dampAngle(f.yaw, angOf(pos - f.p), 4, dt); continue; }
        if (f.wait > 0) { f.wait -= dt; f.speed = damp(f.speed, 0, 10, dt); if (f.say > 0) f.yaw = dampAngle(f.yaw, angOf(pos - f.p), 6, dt); continue; } const vec3 to = ringAt((f.at % 12 + 12) % 12); if (dist2(f.p, to) < 1.3f || f.stuck > 3) { f.stuck = 0; f.at = ((f.at + f.dir) % 12 + 12) % 12; if (rnd() < 0.45f) { f.wait = rnd(3, 14); if (rnd() < 0.3f) f.dir = -f.dir; } continue; } strideTo(f, to, 1.15f + 0.05f * (k % 4), false, dt); }
    if (pl == P_CITY) for (int i = 0; i < WALKERS; i++) {
        static const float R[WALKERS][2] = { { 35.2f, 34.4f }, { 44.2f, 43.2f }, { 17.0f, 17.6f } }; Folk& f = walker[i]; if (f.wait > 0) { f.wait -= dt; f.speed = damp(f.speed, 0, 10, dt); continue; } const int c = (f.at % 4 + 4) % 4; const vec3 to = V(c == 0 || c == 3 ? R[i][0] : -R[i][0], 0, P_CITY * 1000.0f + (c < 2 ? R[i][1] : -R[i][1]));
        if (dist2(f.p, to) < 0.8f || f.stuck > 3) { f.stuck = 0; f.at += f.dir; f.wait = rnd(0.5f, 4); continue; } strideTo(f, to, 1.4f, false, dt); }
}
// people and houses are solid
void pushNeighbors(vec3& p, float rad, int pl) const {
    if (!neighborsSet) return; auto round_ = [&](vec3 q, float r) { const float dx = p.x - q.x, dz = p.z - q.z, R = r + rad, d = hypotf(dx, dz); if (d < R && d > 0.001f) { p.x = q.x + dx / d * R; p.z = q.z + dz / d * R; } };
    for (int k = 0; k < LOTS_N; k++) { if (favorPlace(k) == pl && solidF(k) > 0) round_(fvAt[k], solidF(k)); if (atHome(k)) { if (neighborPlace(k) == pl) round_(nb[k].p, 0.30f); continue; } if (pl != P_TOWN) continue; const int l = lotOf[k]; const float co = cosf(lotYaw[l]), si = sinf(lotYaw[l]), dx = p.x - lots[l].x, dz = p.z - lots[l].z; float a = dx * co - dz * si, b = dx * si + dz * co; const float hx = 1.62f + rad, hz = 1.42f + rad; if (fabsf(a) >= hx || fabsf(b) >= hz) continue; if (hx - fabsf(a) < hz - fabsf(b)) a = a < 0 ? -hx : hx; else b = b < 0 ? -hz : hz; p.x = lots[l].x + a * co + b * si; p.z = lots[l].z - a * si + b * co; }
}
template<class F> void neighborOffers(F offer) const { const int pl = isIsle(pos); for (int k = 0; k < LOTS_N; k++) if (neighborPlace(k) == pl) { const int s = wants(k) ? giveSlot(k) : -1; if (s >= 0) { char b[110]; snprintf(b, sizeof b, "Give %s: %s (%d of %d)", neighbor(k).name, ITEM[bag[s]].name, given[k] + 1, favor(k).want); offer(G_NEIGHBOR, k, nb[k].p, 1.6f, 2.1f, 0.25f, b); } else offer(G_NEIGHBOR, k, nb[k].p, 1.6f, 2.1f, 0.15f, std::string("Talk to ") + (met >> k & 1 ? neighbor(k).name : (std::string("the ") + neighbor(k).work).c_str())); } }
// Now and then they tell about something from where they come from that the collection does not have yet
std::string nbHint(int k) const { std::vector<int> v; const int pl = neighbor(k).place; for (int i = ITEMS; i < KN; i++) if (!found[i] && kind(i).ways[pl] && kind(i).rarity < 5) v.push_back(i); if (v.empty()) return ""; const int i = v[rndi((int)v.size())]; return std::string("Do you have this one yet: ") + ITEM[i].name + "? " + kind(i).tip; }
void talkTo(int k) {
    Folk& f = nb[k]; const NeighborDef& N = neighbor(k); const bool first = !(met >> k & 1); met |= 1u << k; f.say = 7; f.wait = 7; f.line++; turnTo(f.p); for (int n = 0; n < 4; n++) play(S_TALK, 0.6f, rnd(0.8f, 1.3f) * (k % 2 ? 0.88f : 1.12f)); char b[200]; const int more = neighborNeeds(movedCount()) - displayed();
    if (first && !favorDone(k)) { saveWait = tmin(saveWait, 1.0f); toast((std::string("You met ") + N.name + ", the " + N.work).c_str(), IC_HAND); } if (talkFavor(k, first)) return;
    if (atHome(k)) { if (first) { nbSays[k] = N.hello; saveWait = tmin(saveWait, 1.0f); toast((std::string("You met ") + N.name + ", the " + N.work).c_str(), IC_HAND); return; } if (f.line % 2) { if (more > 0) snprintf(b, sizeof b, "Your town sounds nice. Put %d more %s on display and I will think about moving.", more, more == 1 ? "piece" : "pieces"); else snprintf(b, sizeof b, "I have made up my mind. My boxes are packed, I will see you in town!"); nbSays[k] = b; return; } nbSays[k] = N.lines[f.line / 2 % 3]; return; }
    const int t = f.line % 5; std::string h = t == 1 || t == 3 ? nbHint(k) : ""; nbSays[k] = !h.empty() ? h : t == 0 ? N.here : N.lines[f.line % 3];
}
void drawNeighbors(std::vector<DrawCmd>& d, int pl, float pulse) const {
    if (!neighborsSet) return; if (pl == P_TOWN || pl == P_ISLE) for (int l = 0; l < LOTS_N; l++) { const int k = houseOn(l); if (k >= 0) d.push_back({ mHouse[k], houseMat(k), 0, 0, 0, 1 + 2 * 1.0f }); else d.push_back({ mLotSign, mT(lots[l] + dirOf(lotYaw[l]) * 1.6f) * mY(lotYaw[l]), 0, 0, 0, 2 }); }
    for (int k = 0; k < LOTS_N; k++) { const int at_ = neighborPlace(k); if (at_ != pl && !(at_ == P_TOWN && pl == P_ISLE) && !(at_ == P_ISLE && pl == P_TOWN)) continue; const Folk& f = nb[k]; Pose p = strolling(f); if (f.speed < 0.3f) { p.nod = 0.02f * sinf(time * 1.5f + k); if (dist2(f.p, pos) < 7) p.look = clampf(wrapAngle(angOf(pos - f.p) - f.yaw), -0.7f, 0.7f); } int tl = 0; if (worksAt(k)) p = working(k, p, tl); else if (k == 1 && bramOut) { tl = T_PICK; p = holding(p, 0.22f, 142); } const People::Hands h = people.draw(d, f.who, mT(f.p) * mY(f.yaw), p, target.kind == G_NEIGHBOR && target.i == k ? pulse * 0.3f : 0); if (tl) d.push_back({ tModel[tl][0], h.r * mT(FIST) * mX(-p.wrist) * mT(0, 0, tl == T_SHOVEL ? 0.24f : 0.0f) /* held near its end, so the pole stays out of the beard */, 0, 0, 0, 0 }); }
    if (pl == P_CITY) for (const Folk& f : walker) people.draw(d, f.who, mT(f.p) * mY(f.yaw), strolling(f));
}
void bubble(vec3 at_, const char* s, float say) { float x, y; if (say <= 0 || !project(at_ + V(0, 2.05f, 0), x, y)) return; const float a = smooth(0, 0.3f, say); const int n = ui.para(s, 0, 0, 300, 17, col(INK), 0.5f, false); const float h = n * 22.5f + 24; x = clampf(x, 190, scrW - 190); y = clampf(y, h + (x < 425 ? 172 : 90) /* below the clock */, 560); ui.panel(x - 172, y - h, 344, h, 20, a); ui.para(s, x, y - h + 28, 300, 17, col(INK, a), 0.5f); }
void neighborsUi() {
    if (inside || act == A_SHOW || act == A_PHOTO) return; const int pl = isIsle(pos); for (int k = 0; k < LOTS_N; k++) if (neighborPlace(k) == pl) { if (nb[k].say > 0) { bubble(nb[k].p, nbSays[k].c_str(), nb[k].say); continue; } const float a = menu == M_NONE ? smooth(7.5f, 5.0f, dist2(nb[k].p, pos)) : 0; float x, y; if (a > 0.02f && project(nb[k].p + V(0, 2.05f, 0), x, y)) { ui.over(met >> k & 1 ? neighbor(k).name : "?", x, y - 16, 19, 0.5f, a); ui.over(neighbor(k).work, x, y, 14, 0.5f, a); } }
}

// ------------------------------------------------------------------ into the cave and out again, on foot
// 0: from the quarry in town, 1: from the foot of the volcano into the lava tubes
bool inCave() const { return !inside && isIsle(pos) == P_CAVE; }
int caveDoor() const { return inCave() ? (underVolcano(pos) ? 1 : 0) : isIsle(pos) == P_VOLCANO ? 1 : 0; }
const Pt& caveIn(int k) const { return P->pt(k ? "mouth5" : "mouth0"); }
const Pt& caveOut(int k) const { return P->pt("exit9", k); }
template<class F> void caveOffers(F offer) const { const int pl = isIsle(pos); if (pl != P_TOWN && pl != P_VOLCANO && pl != P_CAVE) return; const int k = caveDoor(); if (pl != P_CAVE && !favorDone(k ? 6 : 1)) return; const Pt& q = pl == P_CAVE ? caveOut(k) : caveIn(k); offer(G_CAVE, k, V(q.x, q.y, q.z), 2.1f, 2.2f, 0.1f, pl == P_CAVE ? "Go back outside" : k ? "Go down into the lava tubes" : "Go into the cave"); }
void enterCave(int k) { if (inCave() && via == RIDE_GUIDE && !favorDone(k ? 6 : 1)) { toast("Rocks block the way from the other side. Atlas can take you out"); play(S_NO); return; } fadeTo = (inCave() ? 310 : 300) + k; play(S_STEP, 0.8f, 0.7f); }
void caveGo(int w) {      // called by go() while the picture is dark
    const bool out = w >= 10; const int k = w % 10; const Pt& q = out ? caveIn(k) : caveOut(k); act = A_NONE; at = 0; biking = false; yaw = out ? q.w : PI; const vec3 f = dirOf(yaw); pos = V(q.x, q.y, q.z) + f * (out ? 1.2f : 3.0f); pos.y = footing(pos.x, pos.z, q.y + 0.6f); cy = wrapAngle(yaw + PI); look = pos; cdNow = cd; const int pl = isIsle(pos); if (pl == P_TOWN) via = -1; if (!out) { firstTime = !(seen >> P_CAVE & 1); seen |= 1 << P_CAVE; arrivedAt = time; }
    for (auto& b : bugs) if (!b.fixed) placeBug(b); for (auto& f_ : fish) { f_.gone = true; placeFish(f_, true); } updateAir(0, true); wildArrive(pl); saveWait = tmin(saveWait, 1.0f);
}
