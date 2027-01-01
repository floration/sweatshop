// rooms.inc - included inside struct Game: the six rooms with something to do in them. Doors, what stands in them, the greenhouse,
// the aquarium and the archive. The lab and the office are in craft.inc, the telescope is in scope.inc. The places here are the ones of tools\rooms.py.
enum { U_IDENT, U_DATE, U_CUT, U_OFFICE, U_BASIN, U_TANK, U_LETTER, U_SCOPE, U_LOG, U_COT, U_BED /* and five more */ };
static const int BEDS = 6, TANK = 12; static constexpr float GROWS = 600, WATERED = 300, FED = 1440, BREEDS = 480;      // game minutes, ten of them are ten seconds
struct Bed { int item = -1; float grow = 0, water = 0; bool dry = false; /* it was left without water once */ };
// saved
bool roomOpen[ROOMS] = {}; int scopeLvl = 0, skyStars[THINGS] = {}, skyWant = -1, dated[MAXK] = {}, office[O_TOOLS] = {}, lumps = 0 /* how many were looked at in the lab */, letterDay = -1 /* the day of the last one that was read */; bool letterDone = false; Bed beds[BEDS]; std::vector<int> tank; float fed = 0, brood = 0;
// not saved
std::vector<Pt> rdoors; int mSlit[2] = {}, mScope[2] = {}, mFrame = 0, mSprout = 0, mShrub = 0, bedAt = 0; bool cometTold = false;

int special() const { return room > WINGS ? room - WINGS - 1 : -1; }      // R_LAB and so on, -1 anywhere else
bool inWing() const { return room > 0 && room <= WINGS; }
void clearRooms() { for (bool& b : roomOpen) b = false; roomOpen[R_OBS] = true; scopeLvl = 0; memset(skyStars, 0, sizeof skyStars); skyWant = -1; memset(dated, 0, sizeof dated); memset(office, 0, sizeof office); lumps = 0; letterDay = -1; letterDone = false; for (Bed& b : beds) b = Bed(); tank.clear(); fed = brood = 0; cometTold = false; idMask = 0; idPick = -1; }
void initRooms() {
    for (u32 i = 0; i < P->nPts; i++) if (!strncmp(P->pts[i].name, "rdoor", 16)) rdoors.push_back(P->pts[i]); if (rdoors.size() != 4) fatal("The museum in the data does not fit the game"); mSlit[0] = P->model("slitday"); mSlit[1] = P->model("slitnight"); mScope[0] = P->model("scope1"); mScope[1] = P->model("scope2"); mFrame = P->model("skyframe"); mSprout = P->model("sprout"); mShrub = P->model("shrub");
}
static vec3 bedPos(int i) { static const float B[BEDS][2] = { { -3.3f, -3.2f }, { -1.1f, -3.2f }, { 1.1f, -3.2f }, { 3.3f, -3.2f }, { -4.0f, -0.7f }, { 4.0f, -0.7f } }; return V(B[i][0], 0.555f, B[i][1]); }
// how far one can walk in a room, x and z from its middle
static void roomPush(int R, float& x, float& z) {
    if (R == R_SHACK) { shackPush(x, z); return; }
    static const float BACK_[ROOMS] = { -2.1f, -2.6f, -2.3f, -2.25f, -2.6f, -9 }, SIDE[ROOMS] = { 3.47f, 3.47f, 3.15f, 3.47f, 3.2f, 9 }; x = clampf(x, -SIDE[R], SIDE[R]); z = clampf(z, BACK_[R], 3.4f); if (R == R_LAB && z < 0.75f) x = tmin(x, 3.3f); if (R == R_OFFICE && z < -0.2f) x = clampf(x, -3.3f, 3.4f);
    if (R == R_OBS) { const float d = hypotf(x, z - 0.45f); if (d > 4.1f) { x *= 4.1f / d; z = 0.45f + (z - 0.45f) * 4.1f / d; } }
}
// ------------------------------------------------------------------ getting in
bool roomReady(int R) const { return !roomOpen[R] && rating() + 0.001f >= ROOM[R].stars && (R != R_LAB || isOpen[W_SCIENCE]); }
bool openRoom(int R) {
    if (roomOpen[R]) return false; const RoomDef& q = ROOM[R]; if (!roomReady(R)) { char b[70]; snprintf(b, sizeof b, "Opens when the museum has %d stars", q.stars); toast(b, IC_STAR); play(S_NO); return false; } if (money < q.price) { toast("Not enough money"); play(S_NO); return false; } if (q.price) setMoney(-q.price); roomOpen[R] = true;
    vec3 p = V(roomX(1 + W_SCIENCE) + 4.4f, 1.2f, -0.75f); if (R >= R_OFFICE && R <= R_ARCHIVE) { const Pt& d = rdoors[R - 1]; p = V(d.x, d.y + 1.2f, d.z) + dirOf(d.w) * 0.4f; } puff(p, V(0.7f, 0.5f, 0.3f), 26, 2, 7); play(S_BUY); play(S_CRACK, 0.7f); toast((std::string("Open: ") + q.name).c_str(), IC_MUSEUM); save(); return true;
}
std::string roomPrompt(int R) const { char b[110]; const RoomDef& q = ROOM[R]; const std::string n = lower(q.name); if (!roomReady(R)) snprintf(b, sizeof b, "Opens with %d stars: %s", q.stars, n.c_str()); else if (q.price) snprintf(b, sizeof b, "Open the %s ($%d)", n.c_str(), q.price); else snprintf(b, sizeof b, "Open the %s", n.c_str()); return b; }
bool ripe(const Bed& b) const { return b.item >= 0 && b.grow >= GROWS; }
bool canLook(double t) const { const int s = skyAt(t); return darkAt(t) && (s == SK_SUN || s == SK_CLOUDS); }
template<class F> void roomOffers(F offer) const {      // called by findTarget()
    const float X = roomX(room); if (!room) { for (int i = 0; i < 4; i++) if (!roomOpen[i + 1]) offer(G_ROOM, i + 1, V(rdoors[i].x, 0, rdoors[i].z), 1.35f, 1.8f, 0, roomPrompt(i + 1)); return; }
    if (room == 1 + W_SCIENCE) { offer(G_ROOM, R_OBS, V(X + 3.35f, 0, -3.0f), 1.6f, 1.6f, 0, "Up to the observatory"); offer(G_ROOM, R_LAB, V(X + 4.0f, 0, -0.75f), 1.35f, 1.8f, 0, roomOpen[R_LAB] ? std::string("Into the science lab") : roomPrompt(R_LAB)); return; }
    auto at_ = [&](int u, float x, float z, float r, const std::string& s) { offer(G_USE, u, V(X + x, 0, z), r, 1.5f, 0, s); };
    switch (special()) {
    case R_LAB: at_(U_IDENT, -2.55f, -2.9f, 1.45f, "Find out what an unknown find is"); at_(U_DATE, 0, -2.9f, 1.35f, "Find out how old a fossil is"); at_(U_CUT, 2.95f, -2.9f, 1.45f, "Cut a stone"); break;
    case R_OFFICE: at_(U_OFFICE, 0, -0.9f, 1.9f, "Restore something"); at_(U_OFFICE, -2.75f, -3.2f, 1.5f, "Look into the tool cabinet"); break;
    case R_GREEN: { bool thirsty = false; for (const Bed& b : beds) thirsty = thirsty || (b.item >= 0 && !ripe(b) && b.water < WATERED * 0.6f); at_(U_BASIN, 0, -0.9f, 1.5f, thirsty ? "Fill the can and water everything" : "Look into the water"); for (int i = 0; i < BEDS; i++) { const vec3 p = bedPos(i); const Bed& b = beds[i]; at_(U_BED + i, p.x, p.z, 1.45f, b.item < 0 ? std::string("Plant something here") : std::string(ripe(b) ? "Harvest: " : b.water <= 0 ? "Water: " : "Growing: ") + ITEM[b.item].name); } break; }
    case R_TANK: at_(U_TANK, clampf(pos.x - X, -3.4f, 3.4f), -2.9f, 1.3f, "Look after the fish"); break;
    case R_ARCHIVE: at_(U_LETTER, 0, -0.9f, 1.9f, day() > letterDay ? "Read today's letter" : "Look at the letter again"); break;
    case R_OBS: at_(U_SCOPE, 0, -0.9f, 1.6f, scopeLvl ? "Look through the telescope" : "Set up a telescope"); at_(U_LOG, -3.0f, -1.95f, 1.5f, "Open the star log"); at_(U_COT, 2.95f, -1.75f, 1.5f, "Lie down for a while"); break;
    default: break; }
}
void useRoom(int u) {
    switch (u) {
    case U_IDENT: menu = M_IDENT; play(S_YES); break; case U_DATE: menu = M_DATE; dateItem = -1; play(S_YES); break; case U_CUT: menu = M_CUT; cutItem = -1; play(S_YES); break; case U_OFFICE: menu = M_OFFICE; play(S_YES); break; case U_TANK: menu = M_TANK; play(S_YES); break; case U_LOG: openLog(); play(S_YES); break; case U_SCOPE: openScope(); break;
    case U_LETTER: if (day() > letterDay) { letterDay = day(); letterDone = false; saveWait = tmin(saveWait, 1.0f); } menu = M_LETTER; play(S_YES); break;
    case U_COT: if (trial) { toast("No time to rest in here"); play(S_NO); } else if (restWait > 0) { toast("You just rested. Walk around a little first"); play(S_NO); } else { menu = M_REST; play(S_YES); } break;
    case U_BASIN: { int n = 0; for (Bed& b : beds) if (b.item >= 0 && !ripe(b) && b.water < WATERED) { b.water = WATERED; n++; } if (n) { toast("Everything is watered"); play(S_PLOP); play(S_LEAVES, 0.4f); } else { toast("Nothing is thirsty"); play(S_NO); } break; }
    default: useBed(u - U_BED); break; }
}
// ------------------------------------------------------------------ the greenhouse
void useBed(int i) {
    bedAt = i; Bed& b = beds[i]; if (b.item < 0) { menu = M_BEDS; play(S_YES); return; } if (ripe(b)) { harvest(i); return; } if (b.water <= WATERED * 0.6f) { b.water = WATERED; play(S_PLOP); toast("Watered"); return; }
    char t[90]; const int h = tmax(1, (int)ceilf((GROWS - b.grow) / 60)); snprintf(t, sizeof t, h > 1 ? "It needs about %d more hours, and water" : "Nearly there", h); toast(t, b.item);
}
bool plant(int i, int slot) { if (slot < 0 || slot >= (int)bag.size() || beds[i].item >= 0 || wingOf(bag[slot]) != W_PLANTS) { play(S_NO); return false; } const int it = bag[slot]; bag.erase(bag.begin() + slot); if (!have(it)) qual[it] = 0; beds[i] = Bed(); beds[i].item = it; beds[i].water = WATERED; play(S_DIG, 0.7f); play(S_PLOP, 0.6f); saveWait = tmin(saveWait, 1.0f); return true; }
void harvest(int i) { Bed& b = beds[i]; const int want_ = b.dry ? 2 : 3, n = tmin(want_, BAG - (int)bag.size()); if (n < want_) { toast("Make some room in your bag first"); play(S_NO); return; } for (int k = 0; k < n; k++) bag.push_back(b.item); found[b.item] += n; char t[80]; snprintf(t, sizeof t, "%d times %s", n, ITEM[b.item].name); toast(t, b.item); const vec3 p = bedPos(i); puff(V(roomX(room) + p.x, 0.9f, p.z), V(0.45f, 0.75f, 0.3f), 14, 1.2f, 5); b = Bed(); play(S_LEAVES); play(S_FOUND, 0.7f); saveWait = tmin(saveWait, 1.0f); }
// ------------------------------------------------------------------ the aquarium
bool intoTank(int slot) { if (slot < 0 || slot >= (int)bag.size()) return false; if (wingOf(bag[slot]) != W_SEA) { toast("That would only make the water dirty"); play(S_NO); return false; } if ((int)tank.size() >= TANK) { toast("The tank is full"); play(S_NO); return false; } const int it = bag[slot]; bag.erase(bag.begin() + slot); if (!have(it)) qual[it] = 0; if (tank.empty()) fed = tmax(fed, 300.0f); tank.push_back(it); play(S_PLOP); saveWait = tmin(saveWait, 1.0f); return true; }
bool outOfTank(int k) { if (k < 0 || k >= (int)tank.size()) return false; if (full()) { toast("Your bag is full. Sell or display something"); play(S_NO); return false; } bag.push_back(tank[k]); tank.erase(tank.begin() + k); play(S_PLOP, 0.7f, 1.2f); saveWait = tmin(saveWait, 1.0f); return true; }
int pairOf() const { for (size_t i = 0; i < tank.size(); i++) for (size_t k = 0; k < i; k++) if (tank[i] == tank[k]) return tank[i]; return -1; }
// ------------------------------------------------------------------ what goes on while time passes
void roomsAdvance(float minutes) {
    alienAdvance(minutes);
    for (Bed& b : beds) if (b.item >= 0 && !ripe(b)) { const float w = tmin(b.water, minutes); b.grow += w; b.water -= minutes; if (b.water <= 0) { if (!ripe(b) && b.water < -30) b.dry = true; b.water = tmin(0.0f, tmax(b.water, -9999.0f)); } if (ripe(b)) { b.grow = GROWS; toast("Something is ripe in the greenhouse", b.item); } }
    if (pairOf() >= 0 && (int)tank.size() < TANK && fed > 0) { brood += tmin(fed, minutes); while (brood >= BREEDS && (int)tank.size() < TANK) { brood -= BREEDS; std::vector<int> v; for (size_t i = 0; i < tank.size(); i++) for (size_t k = 0; k < i; k++) if (tank[i] == tank[k]) v.push_back(tank[i]); const int it = v[rndi((int)v.size())]; tank.push_back(it); found[it]++; toast((std::string("Young ones in the aquarium: ") + ITEM[it].name).c_str(), it); } } fed = tmax(0.0f, fed - minutes);
    if (scopeLvl && !cometTold && started && !trial && greatNight(clock) && canLook(clock)) { cometTold = true; toast("The great comet is up tonight. Look through the telescope", IC_SCOPE); } if (!darkAt(clock)) cometTold = false;
}
// ------------------------------------------------------------------ the archive: one letter a day, and what somebody buried
struct Clue { vec3 at; int land, dir, steps, item; bool ok; };
struct Land { const char *name, *text; vec3 p; };
std::vector<Land> lands() const { auto at_ = [&](const char* n, int k = 0) { const Pt& q = P->pt(n, k); return V(q.x, 0, q.z); }; return { { "Stall", "the striped stall", at_("stall") }, { "Museum", "the museum's door", at_("door") }, { "Pond", "the middle of the pond", at_("pond") }, { "Pier", "the start of the long pier", at_("dock1") }, { "Stump", "the tree stump in the south", at_("stump", at_("stump", 0).z > at_("stump", 1).z ? 0 : 1) }, { "Stump", "the tree stump on the hill", at_("stump", at_("stump", 0).x < at_("stump", 1).x ? 0 : 1) }, { "Lighthouse", "the lighthouse door", at_("lighthouse") } }; }
static const char* compass(int d) { static const char* N[8] = { "north", "north east", "east", "south east", "south", "south west", "west", "north west" }; return N[d & 7]; }
static vec3 heading(int d) { return V(sinf(d * PI / 4), 0, -cosf(d * PI / 4)); }
Clue clueOf(int d) const {      // the same one every time it is asked for
    Clue c = {}; const auto L = lands(); static const int GOOD[8] = { WATCH, COIN, GOLD, TOOTH, PAINTING, MASK, EMERALD, BOTTLE }; for (int n = 0; n < 400; n++) {
        const u32 r = dice(70000 + d * 401 + n); c.land = r % (int)L.size(); c.dir = r >> 4 & 7; c.steps = 6 + (int)((r >> 8) % 12); c.item = GOOD[r >> 14 & 7]; c.at = L[c.land].p + heading(c.dir) * (float)c.steps; bool ok = false; for (const vec3& s : spots[0]) if (fabsf(s.x - c.at.x) < 0.4f && fabsf(s.z - c.at.z) < 0.4f) { c.at.y = s.y; ok = true; break; } if (!ok) continue;
        for (u32 k = 0; k < P->nRect && ok; k++) ok = !inRect(P->rect[k], c.at.x, c.at.z, 0.6f); for (u32 i = 0; i < P->nInst && ok; i++) { const InstDef& q = P->inst[i]; if (!indoors(q.x, q.z) && q.rad > 0) ok = hypotf(q.x - c.at.x, q.z - c.at.z) > q.rad + 0.8f; } if (ok) for (const vec3& q : specPos) ok = ok && dist2(q, c.at) > 1.5f; if (ok) { c.ok = true; return c; } }
    return c;
}
std::string clueText(const Clue& c) const { char b[120]; snprintf(b, sizeof b, "%d steps %s of %s", c.steps, compass(c.dir), lands()[c.land].text); return b; }
bool letterOn() const { return letterDay >= 0 && !letterDone; }
int clueDay = -2; u32 clueSeed = 0; Clue clueNow = {}; const Clue& clue() { if (clueDay != letterDay || clueSeed != seed) { clueDay = letterDay; clueSeed = seed; clueNow = clueOf(letterDay); } return clueNow; }
// The shovel went into the ground at p, away from any cross. True when that was the place
bool digLetter(vec3 p) {
    if (!letterOn() || isIsle(p)) return false; const Clue& c = clue(); const float d = dist2(p, c.at); if (d > 1.7f) { if (d < 4.5f) toast("Close. The ground sounds different here", IC_LETTER); return false; } if (full()) { toast("Something is down here. Make some room in your bag first"); play(S_NO); return true; }
    letterDone = true; const int it = c.item; qual[it] = tmax(1, qual[it]); puff(p, V(0.36f, 0.22f, 0.11f), 26, 2.2f, 7); play(S_CRACK, 0.7f); toast("The letter was right", IC_LETTER); give(it, true); save(); return true;
}
// ------------------------------------------------------------------ what to do next, for the line at the top. Empty when the rooms have nothing to say
std::string roomGoal(bool rich, vec3* where, int* icon) const {
    auto door = [&]() { if (!inside) { const Pt& d = P->pt("door"); *where = V(d.x, d.y + 2.6f, d.z); *icon = IC_MUSEUM; } }; for (int R : { R_GREEN, R_TANK, R_ARCHIVE }) if (roomReady(R)) { door(); return std::string("New in the museum's hall: the ") + lower(ROOM[R].name); } if (!rich) return "";
    char b[120]; if (roomReady(R_OFFICE) && money >= ROOM[R_OFFICE].price) { door(); snprintf(b, sizeof b, "Open the restoration office in the hall, $%d", ROOM[R_OFFICE].price); return b; } if (!scopeLvl && isOpen[W_SCIENCE] && money >= SCOPE_PRICE[0]) { door(); snprintf(b, sizeof b, "Set up a telescope above the Science wing, $%d", SCOPE_PRICE[0]); return b; } if (roomReady(R_LAB) && money >= ROOM[R_LAB].price) { door(); snprintf(b, sizeof b, "Open the lab next to the Science wing, $%d", ROOM[R_LAB].price); return b; } return "";
}

// ------------------------------------------------------------------ what stands in them
static bool wholePlant(int i) { if (species(i)) { for (const char* f : { "roundfruit", "pear", "berries", "strawberry", "gourd", "nut", "root", "cone" }) if (isIt(i, f)) return false; return true; } return i == MUSHROOM || i == SUNFLOWER || i == TULIP || i == HOLLY; }      // the others grow on a bush
static float sandY(float x) { return 0.60f + 0.11f + 0.05f * sinf(x * 1.3f) + 0.02f * sinf(x * 3.1f); }
void roomScene(std::vector<DrawCmd>& d) {
    const float X = roomX(room); if (!room) { for (int i = 0; i < 4; i++) if (!roomOpen[i + 1]) { const Pt& q = rdoors[i]; d.push_back({ mDoors, mT(q.x, q.y, q.z) * mY(q.w), target.kind == G_ROOM && target.i == i + 1 ? 0.06f : 0, 0, 0, 0 }); } return; }
    if (room == 1 + W_SCIENCE && !roomOpen[R_LAB]) d.push_back({ mDoors, mT(X + 4.46f, 0, -0.75f) * mY(-PI / 2) * mS(0.86f), target.kind == G_ROOM && target.i == R_LAB ? 0.06f : 0, 0, 0, 0 }); const int R = special();
    if (R == R_GREEN) for (int i = 0; i < BEDS; i++) { const Bed& b = beds[i]; if (b.item < 0) continue; const vec3 p = bedPos(i) + V(X, -0.01f, 0); const bool side = i > 3; const float k = clampf(b.grow / GROWS, 0, 1); const u32 h = dice(500 + i); auto spotAt = [&](float along, float front) { return side ? p + V(i == 4 ? front : -front, 0, along) : p + V(along, 0, front); };
        for (int e = -1; e <= 1; e++) { const vec3 q = spotAt(e * 0.60f, 0.06f * (e & 1 ? 1 : -1)); const float turn = (h >> (e + 1) * 6 & 63) * 0.1f; if (k < 0.35f) d.push_back({ mSprout, mT(q) * mY(turn) * mS(0.55f + 1.3f * k), 0, 0, 0, 0 }); else if (wholePlant(b.item)) d.push_back({ rModel[b.item], mT(q) * mY(turn) * lying(b.item, ITEM[b.item].size * (0.25f + 0.85f * smooth(0.3f, 1, k))), 0.02f, 0, 0, 0 }); else if (e) { d.push_back({ mShrub, mT(spotAt(e * 0.48f, -0.10f)) * mY(turn) * mS(0.35f + 0.65f * smooth(0.3f, 1, k)), 0, 0, 0, 0 }); } if (k >= 1 && !wholePlant(b.item)) d.push_back({ rModel[b.item], mT(spotAt(e * 0.58f, 0.24f)) * mY(turn) * dropped(b.item, tmin(0.40f, ITEM[b.item].size)), 0.03f, 0, 0, 0 }); } }
    if (R == R_TANK) for (int i = 0; i < (int)tank.size(); i++) { const int it = tank[i]; const float s = tmin(0.50f, ITEM[it].size * 0.95f); const u32 h = dice(900 + i * 7); const float a = (h & 1023) / 1023.0f, c = (h >> 10 & 1023) / 1023.0f;
        if (!fishy(it)) { static const float SLOT_[12] = { -3.45f, 2.55f, -1.15f, 1.45f, -2.75f, 3.45f, -0.70f, 1.95f, -3.95f, 0.70f, -1.70f, 3.95f }; const float x = SLOT_[i % 12]; d.push_back({ rModel[it], mT(X + x, sandY(x) - 0.01f, -2.92f) * mY(a * 6.28f) * dropped(it, tmin(0.34f, ITEM[it].size)), 0.02f, 0, 0, 0 }); continue; }
        const float w = 0.16f + 0.10f * a, t = time * w + c * 6.28f, wide = 2.9f + 0.7f * c; const float x = wide * sinf(t), z = -3.04f + 0.10f * cosf(t), y = 1.42f + (i * 0.618f - floorf(i * 0.618f)) * 1.25f + 0.05f * sinf(time * 0.8f + i); const vec3 v = V(wide * cosf(t), 0, -0.10f * 6 * sinf(t)); d.push_back({ rModel[it], mT(X + x, y, z) * mY(angOf(v) + PI / 2 + 0.10f * sinf(time * 5 + i)) * lying(it, s), 0.02f, 0, 0, 0 }); }
    if (R == R_OBS) {
        d.push_back({ mSlit[darkAt(clock) && !raining() ? 1 : 0], mT(X, 0, 0), 0, 0, 0, 0 }); if (scopeLvl) d.push_back({ mScope[scopeLvl - 1], mT(X, 0.92f, -0.9f), target.kind == G_USE && target.i == U_SCOPE ? 0.05f : 0, 0, 0, 0 });
        for (int i = 0; i < THINGS; i++) if (skyStars[i]) { static const float A[4] = { 34, 50, 66, 82 }; const float a = A[i % 8 / 2] * (i & 1 ? 1 : -1) * PI / 180, r = 4.50f; const Mat M = mT(X + r * sinf(a), i < 8 ? 1.70f : 1.18f, 0.45f - r * cosf(a)) * mY(-a) * mS(0.60f); d.push_back({ mFrame, M, 0, 0, 0, 0 }); d.push_back({ mSheet, M * mT(0, 0, 0.035f), (3 - skyStars[i]) * 0.10f, 0.60f, 0, -101.0f - i }); }
        if (ufoStars) { const float a = 0.33f, r = 4.50f; const Mat M = mT(X + r * sinf(a), 1.44f, 0.45f - r * cosf(a)) * mY(-a) * mS(0.60f); d.push_back({ mFrame, M, 0, 0, 0, 0 }); d.push_back({ mSheet, M * mT(0, 0, 0.035f), (3 - ufoStars) * 0.10f, 0.60f, 0, -101.0f - Q_UFO }); }      // the visitor hangs there, too
    }
}
// where visitors go in them, and what they look at
vec3 roomSpot() const { return V(roomX(room) + rnd(-3, 3), 0, rnd(-2.2f, 2.2f)); }
vec3 roomEye(vec3 p) const { const float X = roomX(room); return special() == R_TANK ? V(p.x + 0.01f, 0, -3) : special() == R_GREEN && fabsf(p.x - X) > 1.6f ? V(X + (p.x > X ? 3.6f : -3.6f), 0, -2.6f) : V(X, 0, -0.9f); }
bool hasGuests() const { const int R = special(); return R == R_TANK ? !tank.empty() : R == R_GREEN ? true : R == R_ARCHIVE || (R == R_OBS && scopeLvl > 0); }

// ------------------------------------------------------------------ their menus
bool tap(float x, float y, float w, float h) { if (!ui.click || ui.mx < x || ui.mx >= x + w || ui.my < y || ui.my >= y + h) return false; ui.click = false; return true; }      // a click that the arrow keys do not reach
bool closeTap(float x, float y) { ui.box(x, y, 40, 40, 20, col(0xc3d3dc), 4); ui.text("x", x + 20, y + 26, 22, col(0xffffff), 0.5f, 0.06f); if (!tap(x, y, 40, 40)) return false; close(); return true; }      // where the keys are needed for something else
// the finds one has that fit, as a grid. Returns the one that was picked
template<class F, class G> int finds(int id, float x, float y, float s, int cols, F fits_, G bright, int* over) { int k = 0, hit_ = -1; id = id * 10 + 100000; for (int i : mine()) { if (!fits_(i)) continue; const float cx = x + (k % cols) * (s + 8), cy_ = y + (k / cols) * (s + 8); k++; if (ui.zone(id + i, cx, cy_, s, s)) hit_ = i; if (ui.on(id + i)) *over = i; cell(id + i, i, cx, cy_, s, false, bright(i) ? 1.0f : 0.35f); if (onShow(i)) ui.icon(IC_MUSEUM, cx + 3, cy_ + s - 24, 21); if (qual[i]) ui.icon(qual[i] > 1 ? IC_STAR : IC_BRUSH, cx + s - 24, cy_ + s - 24, 21); } if (!k) *over = -2; return hit_; }
void bedMenu() {
    const float w = 700, h = 400, x = scrW / 2 - w / 2, y = 360 - h / 2; ui.panel(x, y, w, h, 28); ui.text("Plant something", x + 32, y + 50, 28, col(INK), 0, 0.04f); if (closer(x + w - 58, y + 18)) return; ui.text("One goes in, three come out if it never runs dry. Any plant, any season.", x + 32, y + 82, 17, col(INK2)); int f = -1, n = 0;
    for (int i = 0; i < (int)bag.size(); i++) if (wingOf(bag[i]) == W_PLANTS) { const float s = 84, cx = x + 32 + (n % 7) * (s + 8), cy_ = y + 106 + (n / 7) * (s + 8); n++; if (n > 14) break; const bool pick = ui.zone(100 + i, cx, cy_, s, s); if (ui.on(100 + i)) f = i; cell(100 + i, bag[i], cx, cy_, s, onShow(bag[i])); if (pick) { if (plant(bedAt, i)) menu = M_NONE; return; } }
    if (!n) ui.para("No plants in your bag. Fruit, flowers, mushrooms and pinecones all work.", x + 32, y + 140, w - 70, 19, col(INK2)); else if (f >= 0) { ui.text(ITEM[bag[f]].name, x + 32, y + h - 56, 21, col(INK), 0, 0.04f); ui.text("Ripe after ten hours with water. The can holds enough for five.", x + 32, y + h - 28, 17, col(INK2)); }
}
void tankMenu() {
    const float w = 960, h = 500, x = scrW / 2 - w / 2, y = 360 - h / 2, s = 76; ui.panel(x, y, w, h, 28); char b[90]; ui.text("Aquarium", x + 32, y + 50, 28, col(INK), 0, 0.04f); if (closer(x + w - 58, y + 18)) return; int f = -1; ui.text("In your bag", x + 32, y + 92, 18, col(INK2), 0, 0.03f); int n = 0;
    for (int i = 0; i < (int)bag.size(); i++) if (wingOf(bag[i]) == W_SEA) { const float cx = x + 32 + (n % 4) * (s + 8), cy_ = y + 106 + (n / 4) * (s + 8); n++; const bool pick = ui.zone(100 + i, cx, cy_, s, s); if (ui.on(100 + i)) f = bag[i]; cell(100 + i, bag[i], cx, cy_, s, onShow(bag[i])); if (pick) { intoTank(i); return; } } if (!n) ui.para("Nothing from the sea or the pond in there.", x + 32, y + 136, 300, 17, col(INK2));
    snprintf(b, sizeof b, "In the tank, %d of %d", (int)tank.size(), TANK); ui.text(b, x + 420, y + 92, 18, col(INK2), 0, 0.03f); for (int i = 0; i < TANK; i++) { const float cx = x + 420 + (i % 6) * (s + 8), cy_ = y + 106 + (i / 6) * (s + 8); const bool in_ = i < (int)tank.size(), pick = in_ && ui.zone(140 + i, cx, cy_, s, s); if (in_ && ui.on(140 + i)) f = tank[i]; cell(in_ ? 140 + i : -1, in_ ? tank[i] : -1, cx, cy_, s, false); if (pick) { outOfTank(i); return; } }
    const float fy = y + 300; ui.text("Food", x + 420, fy + 14, 17, col(INK2)); ui.box(x + 490, fy, 220, 16, 8, col(SOFT)); if (fed > 0) ui.box(x + 490, fy, tmax(16.0f, 220 * fed / FED), 16, 8, col(fed > 300 ? GREENB : GOLDB)); if (ui.button(160, "Feed them", x + 740, fy - 16, 170, 48, GREENB, !tank.empty() && fed < FED * 0.9f)) { if (tank.empty()) { play(S_NO); } else { fed = FED; play(S_PLOP, 0.6f, 1.4f); saveWait = tmin(saveWait, 1.0f); } }
    const int p = pairOf(); std::string t = tank.empty() ? "Put something in. Two of a kind may turn into three." : fed <= 0 ? "They are hungry. Nobody has young ones on an empty stomach." : (int)tank.size() >= TANK ? "Full. Take some out, and there is room for young ones again." : p < 0 ? "Two of a kind may turn into three." : "Next young one in about " + std::to_string(tmax(1, (int)ceilf((BREEDS - brood) / 60))) + " hours."; ui.para(t.c_str(), x + 420, y + 356, 490, 18, col(INK)); if (f >= 0) { ui.text(ITEM[f].name, x + 32, y + h - 28, 20, col(INK), 0, 0.04f); std::string m = cash(ITEM[f].value); ui.text(m.c_str(), x + 32 + 4 * (s + 8) - 8, y + h - 28, 19, col(GOLDB), 1, 0.05f); }
}
void letterMenu() {
    const float w = 1040, h = 560, x = scrW / 2 - w / 2, y = 360 - h / 2; const Clue& c = clue(); ui.shade(x, y, w, h, 10, 0.4f); ui.box(x, y, w, h, 10, col(0xf6ecd4)); ui.box(x + 10, y + 10, w - 20, h - 20, 6, col(0xe0cfa6), 5); if (closer(x + w - 58, y + 18)) return; const u32 BROWN = 0x54402c, B2 = 0x8a7355;
    static const char* OPEN[8] = { "To whoever looks after the museum now:", "Dear curator,", "Found this in my aunt's sewing box:", "Do not tell my brother about this.", "I am moving away, so somebody else may have it.", "My grandfather wrote this on the back of a receipt:", "To the museum, from the attic:", "I was seven when I helped him bury it." }, *END_[8] = { "Nobody ever went to look.", "It was too heavy to carry home.", "He said it would be worth something one day. That may be today.", "Bring a shovel. I am too old for shovels.", "She counted in long steps, one meter each.", "It has been bothering me for forty years.", "I hope the ground is still where it was.", "If it is a sandwich, I am sorry." }; const u32 r = dice(4000 + letterDay);
    ui.text("A letter", x + 40, y + 62, 30, col(BROWN), 0, 0.04f); int n = ui.para(OPEN[r & 7], x + 40, y + 112, 390, 20, col(BROWN)); const std::string t = c.ok ? "It is buried " + clueText(c) + "." : "I forgot what I wanted to write."; n += ui.para(t.c_str(), x + 40, y + 124 + n * 26.4f, 390, 24, col(BROWN)) + 1; ui.para(END_[r >> 5 & 7], x + 40, y + 140 + n * 28.0f, 390, 20, col(BROWN));
    ui.para(letterDone ? "Found it. The next letter comes tomorrow." : "North is up on the map. The compass shows it outside, and a step is one meter.", x + 40, y + h - 84, 390, 17, col(letterDone ? 0x3f8a50 : B2));
    // the town, drawn on paper from the real ground
    const float mx = x + 460, my = y + 60, k = 5.05f, x0 = -54, z0 = -42; const int NX = 104, NZ = 88; ui.box(mx - 6, my - 6, NX * k + 12, NZ * k + 12, 6, col(0xeadbb6)); for (int j = 0; j < NZ; j += 2) { int from = 0, was = -1; for (int i = 0; i <= NX; i += 2) { const float wx = x0 + i, wz = z0 + j; int q = -1; if (i < NX) { const float g = P->ground(wx, wz); q = g < -0.35f ? 0 : P->field(wx, wz, 0) > 0 ? 2 : P->field(wx, wz, 1) > 0.1f ? 3 : 1; } if (q != was) { if (was == 0 || was == 2 || was == 3) ui.box(mx + from * k, my + j * k, (i - from) * k + 0.6f, 2 * k + 0.6f, 0, col(was == 0 ? 0xc3d3cb : was == 2 ? 0xd9bd8b : 0xf4ead0)); from = i; was = q; } } }
    auto put = [&](vec3 p, float& a, float& b_) { a = mx + (p.x - x0) * k; b_ = my + (p.z - z0) * k; }; for (u32 i = 0; i < P->nInst; i++) { const InstDef& q = P->inst[i]; if (q.x > x0 + 1 && q.x < x0 + NX - 1 && q.z > z0 + 1 && q.z < z0 + NZ - 1 && q.kind >= K_APPLE && q.kind <= K_PINE && q.kind != K_ORE && q.kind != K_DARK) { float a, b_; put(V(q.x, 0, q.z), a, b_); ui.box(a - 4, b_ - 4, 8, 8, 4, col(0xa9b98a)); } }
    const auto L = lands(); for (size_t i = 0; i < L.size(); i++) { float a, b_; put(L[i].p, a, b_); const bool me = (int)i == c.land && c.ok; ui.box(a - 7, b_ - 7, 14, 14, 3, col(me ? 0xb8402f : BROWN)); ui.text(L[i].name, a, b_ - 13, me ? 18.0f : 15.0f, col(me ? 0xb8402f : BROWN), 0.5f, 0.05f); } { const float a = mx + NX * k - 34, b_ = my + 46; ui.line(a, b_ + 18, a, b_ - 14, 3, col(BROWN)); ui.tri(a - 8, b_ - 10, a + 8, b_ - 10, a, b_ - 26, col(BROWN)); ui.text("N", a, b_ + 38, 17, col(BROWN), 0.5f, 0.05f); } ui.line(mx + 14, my + NZ * k - 14, mx + 14 + 10 * k, my + NZ * k - 14, 3, col(BROWN)); ui.text("10 steps", mx + 16, my + NZ * k - 22, 14, col(BROWN));
}
// the clue and a compass, under the line at the top
void cluePill() {
    if (!letterOn() || inside || isIsle(pos) || !clue().ok) return; const std::string t = clueText(clue()); const float w = ui.f->width(t.c_str(), 16) + 92, x = scrW - 24 - w, y = 72; ui.pill(x, y, w, 44); ui.icon(IC_LETTER, x + 8, y + 4, 36); ui.text(t.c_str(), x + 48, y + 27.5f, 16, col(INK)); const float cx = x - 42, cy_ = y + 24, r = 32; ui.shade(cx - r, cy_ - r, 2 * r, 2 * r, r, 0.3f); ui.box(cx - r, cy_ - r, 2 * r, 2 * r, r, col(PANEL)); ui.box(cx - r, cy_ - r, 2 * r, 2 * r, r, col(GOLDB), 5); const float s = sinf(cy), c = -cosf(cy); ui.tri(cx + s * 21, cy_ + c * 21, cx - c * 6, cy_ + s * 6, cx + c * 6, cy_ - s * 6, col(REDB)); ui.tri(cx - s * 21, cy_ - c * 21, cx - c * 6, cy_ + s * 6, cx + c * 6, cy_ - s * 6, col(0x9fb6c2)); ui.text("N", cx + s * 26, cy_ + c * 26 + 4.5f, 12, col(INK), 0.5f, 0.06f);
}
