    // halls.inc - part of struct Game: the big halls behind every wing with their cases, the finds that come in families, the big skeleton.
    int inCase[MAXK] = {}; u32 parts = 0;      // which finds stand in their wing's cases (one of each kind), and which parts of the skeleton are there. Both get saved
    std::vector<int> pool[PLACES][WAYS]; int caseW = 0, caseN = 0, caseSel = 0; float caseIn = 0;      // the case one looks at up close: wing, number, chosen slot
    void initHalls() { for (int w = 0; w < WINGS; w++) { static const char* N[WINGS] = { "bugs", "sea", "animals", "plants", "fossils", "rocks", "artifacts", "history", "art", "science", "oddities" }; const std::string n = std::string("_") + N[w]; mCase[w] = HAB[w][0] == HB_ROW ? P->model(("c" + n).c_str()) : -1; mBetween[w] = P->model(("gp" + n).c_str()); mAlong[w] = P->model(("gs" + n).c_str()); mSeat[w] = P->model(("gb" + n).c_str()); mCorner[w] = P->model(("gc" + n).c_str()); } initHabitats(); initDecor(); for (int i = ITEMS; i < KN; i++) for (int p = 0; p < PLACES; p++) for (int y = 0; y < WAYS; y++) if (kind(i).ways[p] >> y & 1) pool[p][y].push_back(i); }
    void clearHalls() { memset(inCase, 0, sizeof inCase); parts = 0; for (auto& l : layers) l = { -1, 0, false }; }

    // ------------------------------------------------------------------ finding them
    // One of the finds of this place and this way of finding that is around right now, -1 if there is none. Seldom ones are seldom, and the ones nobody has yet come first
    int speciesFor(int pl, int way, int rare = 1) const {
        static const float W_[6] = { 0, 10, 7, 4, 2, 1 }; const auto& v = pool[pl][way]; float s = 0; auto weight = [&](int i) { return kind(i).rarity < rare || !on(i, pl != P_TOWN) ? 0.0f : W_[kind(i).rarity] * (found[i] ? 1.0f : 4.0f); }; for (int i : v) s += weight(i); if (s <= 0) return -1; float r = rnd() * s; int last = -1; for (int i : v) { const float w = weight(i); if (w <= 0) continue; last = i; if ((r -= w) <= 0) return i; } return last;
    }
    static int groundOf(int way) { return way == Y_PINES ? 3 : way == Y_BEACH || way == Y_STORM ? 1 : way == Y_POND ? 2 : way == Y_QUARRY ? 5 : 0; }      // see spot()
    int patchItem(const Patch& a) const { return a.way < 0 ? a.item : speciesFor(a.isle, a.way); }
    static float againWay(int way) { return way == Y_OPEN ? rnd(90, 170) : rnd(140, 280); }
    void speciesPatches() {
        static const struct { int pl, way, want; } M[] = { { P_TOWN, Y_OPEN, 5 }, { P_TOWN, Y_PINES, 2 }, { P_TOWN, Y_BEACH, 3 }, { P_TOWN, Y_POND, 2 }, { P_TOWN, Y_QUARRY, 1 }, { P_ISLE, Y_OPEN, 3 }, { P_ISLE, Y_BEACH, 3 }, { P_DESERT, Y_OPEN, 6 }, { P_JUNGLE, Y_OPEN, 7 }, { P_JUNGLE, Y_BEACH, 2 }, { P_SNOW, Y_OPEN, 6 }, { P_SNOW, Y_BEACH, 2 }, { P_VOLCANO, Y_OPEN, 6 }, { P_VOLCANO, Y_BEACH, 2 }, { P_REEF, Y_OPEN, 7 }, { P_SWAMP, Y_OPEN, 16 }, { P_SWAMP, Y_BEACH, 3 }, { P_CAVE, Y_OPEN, 9 } };      // few and far apart: one looks around for them, one does not wade through them
        for (auto& m : M) { Patch a = { -1, m.pl, m.want, 0, false }; a.way = m.way; patches.push_back(a); grow(patches.back(), 0); }
    }
    void stormFinds() { for (int pl = P_TOWN; pl <= P_ISLE; pl++) for (int k = (int)std::count_if(items.begin(), items.end(), [&](const Pickup& q) { return q.way == Y_STORM && q.isle == pl; }); k < (pl ? 3 : 5); k++) { vec3 p; const int it = speciesFor(pl, Y_STORM); if (it >= 0 && spot(1, pl, p, 6)) { addItem(it, p, 0, true, pl, p.y); items.back().way = Y_STORM; } } }
    // a part of the big skeleton: every place outside has two of them. It is far too heavy for the bag and goes straight to the museum
    int partIn(int pl) const { if (pl == P_CAVE) pl = underVolcano(pos) ? P_VOLCANO : P_TOWN; if (pl > P_VOLCANO) return -1; for (int k : { pl, pl + 6 }) if (!(parts >> k & 1)) return k; return -1; }
    static constexpr float PART_CHANCE = 0.11f;      // for every hole and every broken rock, as long as the place still has one
    int partCount() const { int n = 0; for (int k = 0; k < PARTS; k++) n += parts >> k & 1; return n; }
    bool findPart(int pl, float chance) { const int k = partIn(pl); if (k < 0 || rnd() >= chance) return false; addPart(k); return true; }
    void addPart(int k) { parts |= 1u << k; char b[120]; const int n = partCount(); if (n == PARTS) snprintf(b, sizeof b, "The %s! The big skeleton in the hall is complete", PART_NAME[k]); else snprintf(b, sizeof b, "Part of something huge: the %s. It is in the hall now (%d of %d)", PART_NAME[k], n, PARTS); toast(b, IC_MUSEUM); play(S_NEW, 0.8f); play(S_CRACK, 0.7f); saveWait = tmin(saveWait, 1.0f); }

    // ------------------------------------------------------------------ on display
    int shownIn(int w) const { int n = 0; for (int i : HALL[w]) n += onShow(i); return n; }
    int displayed() const { int n = 0; for (int w = 0; w < WINGS; w++) n += shownIn(w); return n; }
    int newFor(int w) const { int n = 0; for (size_t k = 0; k < bag.size(); k++) n += bag[k] != CRUST && wingOf(bag[k]) == w && !onShow(bag[k]) && std::find(bag.begin(), bag.begin() + k, bag[k]) == bag.begin() + k; return n; }      // things in the bag this wing does not have yet
    int putIn(int w) {      // all of them at once. The first piece of an empty wing gets the pedestal
        if (w < 0 || w >= WINGS || !isOpen[w]) return 0; int n = 0; for (size_t k = 0; k < bag.size();) { const int it = bag[k]; if (wingOf(it) != w || onShow(it) || it == CRUST) { k++; continue; } bag.erase(bag.begin() + k); if (piece[w] < 0) piece[w] = it; else inCase[it] = 1; n++; } if (!n) return 0; play(S_PLACE); if (n > 1) play(S_FOUND, 0.5f); char b[90]; const int all = shownIn(w); snprintf(b, sizeof b, n == 1 ? "On display. %s: %d of %d" : "All on display. %s: %d of %d", WING[w].name, all, (int)HALL[w].size()); toast(b, IC_MUSEUM);
        if (shownCount() == WINGS && !done) { done = true; menu = M_DONE; play(S_NEW); } rate(); save(); return n;
    }
    bool takeOut(int it) { if (!inCase[it]) return false; if (full()) { toast("Your bag is full. Sell or display something"); play(S_NO); return false; } inCase[it] = 0; bag.push_back(it); play(S_PICK); return true; }
    bool makeBest(int it) { const int w = wingOf(it), old = piece[w]; if (!inCase[it]) return false; inCase[it] = 0; if (old >= 0) inCase[old] = 1; piece[w] = it; play(S_PLACE); toast((std::string(ITEM[it].name) + " stands on the pedestal now").c_str(), it); rate(); return true; }

    // ------------------------------------------------------------------ walking around in there. x, z: measured from the middle of the wing. North of HALL_N is the small room with the pedestal
    void hallPush(float wx, float wz, float& x, float& z, float rad) const {
        const float a = 3.75f - rad; if (z < HALL_N + rad) { if (fabsf(wx) <= a + 0.001f || wz < HALL_N) { x = clampf(x, -a, a); z = tmax(z, -2.95f + rad); } else z = HALL_N + rad; } x = clampf(x, -HALL_X + 0.32f + rad, HALL_X - 0.32f - rad); z = tmin(z, HALL_S - 0.05f); if (z < HALL_N) return; decorPush(x, z, rad);
        auto box = [&](float cx, float cz, float hx, float hz) { const float dx = x - cx, dz = z - cz, ex = hx + rad - fabsf(dx), ez = hz + rad - fabsf(dz); if (ex <= 0 || ez <= 0) return; if (ex < ez) x += dx < 0 ? -ex : ex; else z += dz < 0 ? -ez : ez; };
        auto round = [&](float cx, float cz) { const float dx = x - cx, dz = z - cz, d = hypotf(dx, dz), R = 0.40f + rad; if (d < R) { x = cx + dx / tmax(d, 0.001f) * R; z = cz + dz / tmax(d, 0.001f) * R; } };
        for (int g = 0; g < GALS; g++) {      // room by room: its cases or the bench, the plant, the walls around it
            const float n = galN(g), s = g & 1 ? 1.0f : -1.0f; if (z < n - 1.5f || z > n + GAL_D + 1.5f || x * s < 0) continue; for (int c = g * GAL_CASES; c < (g + 1) * GAL_CASES; c++) { const vec3 q = caseAt(c); if (usedCase(room - 1, c)) box(q.x, q.z, CASE_L / 2 + 0.05f, CASE_D / 2 + 0.06f); else if (c % GAL_CASES == 2) box(q.x, q.z, 1.0f, 0.28f); }
            if (pots()) round(17.6f * s, n + 7.75f); if (g < GALS - 2) { if (pots()) round(4.05f * s, n); box(galX(g), n, HALL_X - GAL_X, WALL_T); } box(GAL_W * s, n + GAL_D, 0.33f, 0.33f); box(GAL_W * s, n + DOOR_A / 2, WALL_T + 0.05f, DOOR_A / 2); box(GAL_W * s, (n + DOOR_B + n + GAL_D) / 2, WALL_T + 0.05f, (GAL_D - DOOR_B) / 2);
        }
    }
    bool noWall(vec3 a, vec3 b) const { const int n = 1 + (int)(dist2(a, b) / 0.4f); for (int k = 0; k <= n; k++) { const vec3 p = mix(a, b, (float)k / n); if (dist2(p, pushIn(p, p, 0.3f)) > 0.02f) return false; } return true; }
    // The walls never move. What stands between the camera and the curator gets the peephole (src\peep.inc): walls, columns, what hangs on them, and everything that is south of the room one is in
    int galNow = -1; float galT = 9, camLo = 0, camHi = 0;      // the room one is in, and since when; how far to the west and the east the camera may go
    int galHere() const { return inWing() ? galAt(pos.x - roomX(room), pos.z) : -1; }
    void updateGallery(float dt) { const int g = galHere(); if (g != galNow) { galNow = g; galT = 0; } galT += dt; updateDecor(dt); }
    // the camera stays on the same side of the long walls as the curator, and in the room with them as long as that leaves it far enough away. x, z: from the middle of the wing
    float roomDist(float dist, float z, float ang, float pit) const { const int g = galHere(); return g < 2 ? dist : tmin(dist, tmax(5.4f, (galN(g) + GAL_D - 0.65f - z) / (cosf(ang) * cosf(pit)))); }
    void sideWalls(float dt) { const int g = inHall() ? galHere() : -1; float lo = -HALL_X + 0.6f, hi = HALL_X - 0.6f; if (g >= 0) { if (g & 1) lo = GAL_W + 0.5f; else hi = -GAL_W - 0.5f; } else if (inHall()) { hi = GAL_W - 0.6f; lo = -hi; } const bool now = roomT < 0.2f; camLo = now ? lo : damp(camLo, lo, 5, dt); camHi = now ? hi : damp(camHi, hi, 5, dt); camP.x = clampf(camP.x, roomX(room) + camLo, roomX(room) + camHi); }
    bool south(vec3 q) const { const int g = galHere(); return g >= 2 && q.z > galN(g) + GAL_D - 0.2f; }      // in front of the room one is in, so it may get a hole
    // looking into a case that stands free, the camera is behind the next wall already: that one, what hangs on it and the cases along it are left out
    bool inFront(vec3 q) const { if (menu != M_CASE) return false; const int g = caseN / GAL_CASES; const float z = q.z - galN(g) - GAL_D; return g >= 2 && z > -0.2f && z < 2.6f && q.x * galX(g) > 0 && fabsf(q.x) > GAL_W + 0.2f; }
    void drawWing(std::vector<DrawCmd>& d) const {
        const int w = room - 1; const vec3 o = V(roomX(room), 0, 0);
        for (int k = 0; k < WALLS; k++) { const Mat M = mT(o + wallAt(k)); d.push_back({ k < 6 ? mBetween[w] : mAlong[w], k >= 6 && k & 1 ? M * mY(PI) : M, 0, 0, 0, 1 }); d.back().unseen = k < 6 && inFront(wallAt(k)); }
        for (int g = 0; g < GALS; g++) d.push_back({ mCorner[w], mT(o + V(g & 1 ? GAL_W : -GAL_W, 0, galN(g) + GAL_D)), 0, 0, 0, 1 });
        for (int c = 0; c < CASES; c++) { if (inFront(caseAt(c))) continue; const float cut = south(caseAt(c)) ? 1.0f : 0.0f; if (exhibit[w][c].body >= 0) drawHabitat(d, w, c); else if (usedCase(w, c)) d.push_back({ mCase[w], mT(o + caseAt(c)), 0, 0, 0, cut }); else if (c % GAL_CASES == 2) d.push_back({ mSeat[w], mT(o + caseAt(c)), 0, 0, 0, cut }); }
        for (int g = 0; g < GALS; g++) { const int it = GALLERY[w][g][0]; const vec3 q = V(galX(g), 2.33f, galN(g) + 0.55f); d.push_back({ rModel[it], mT(o + q) * standing(it, 1.12f, 1.12f), 0, 0, 0, 1, 0.2f }); d.back().unseen = inFront(q); }      // the big one on the shelf
        drawDecor(d);
    }
    int mCase[WINGS] = {}, mBetween[WINGS] = {}, mAlong[WINGS] = {}, mSeat[WINGS] = {}, mCorner[WINGS] = {};
#include "decor.inc"
#include "habitat.inc"
    int shownInGal(int w, int g) const { int n = 0; for (int i : GALLERY[w][g]) n += onShow(i); return n; }
    bool inHall() const { return inWing() && pos.z > HALL_N; }
    int nearCase(vec3 p, float reach_) const { int best = -1; float bd = reach_; for (int c = 0; c < CASES; c++) { if (!usedCase(room - 1, c)) continue; const vec3 q = caseAt(c); const float x = p.x - roomX(room) - q.x, z = p.z - q.z, d = hypotf(tmax(0.0f, fabsf(x) - CASE_L / 2), tmax(0.0f, fabsf(z) - CASE_D / 2)); if (d < bd) { bd = d; best = c; } } return best; }
    int slotItem(int w, int c, int s) const { return AT[w][c * PER_CASE + s]; }
    int firstSlot(int w, int c) const { for (int s = 0; s < PER_CASE; s++) if (slotItem(w, c, s) >= 0) return s; return 0; }
    void openCase(int w, int c) { caseW = w; caseN = c; caseSel = firstSlot(w, c); for (int s = PER_CASE - 1; s >= 0; s--) { const int i = slotItem(w, c, s); if (i >= 0 && inCase[i]) caseSel = s; } caseIn = 0; menu = M_CASE; play(S_YES); }
    void stepCase(int d) { for (int k = 0; k < CASES; k++) { caseN = (caseN + d + CASES) % CASES; if (usedCase(caseW, caseN)) break; } if (slotItem(caseW, caseN, caseSel) < 0) caseSel = firstSlot(caseW, caseN); caseIn = tmin(caseIn, 0.05f); play(S_MOVE); const vec3 q = caseAt(caseN); pos = pushIn(pos, V(roomX(1 + caseW) + q.x, 0, q.z + CASE_D / 2 + 0.55f), 0.28f); yaw = PI; }
    void caseCam() { const vec3 q = caseAt(caseN) + V(roomX(1 + caseW) - 1.05f, 0, 0), at_ = q + V(0, 1.12f, 0.05f), e = q + V(0, 2.55f, 4.7f); camP = camP + (e - camP) * (caseIn < 0.02f ? 1.0f : 0.25f); lens = 0.40f; focusNow = len(at_ - camP); aimAt(at_); }

    // ------------------------------------------------------------------ photos of them: the first 92 finds have a layer each on the graphics card, all others share the rest and are read from the disk when somebody looks
    struct Layer { int item; float used; bool ready; }; Layer layers[Renderer::PHOTOS - ITEMS];
    int photoLayer(int i, bool fresh = false) { if (!species(i)) return i; const int n = Renderer::PHOTOS - ITEMS; int at_ = 0; for (int k = 0; k < n; k++) { if (layers[k].item == i) { layers[k].used = time; layers[k].ready |= fresh; return ITEMS + k; } if (layers[k].used < layers[at_].used) at_ = k; } layers[at_] = { i, time, fresh }; return ITEMS + at_; }

    static vec3 stretch(int i) { return species(i) ? V(kind(i).st[0], kind(i).st[1], kind(i).st[2]) : V(1, 1, 1); }      // the renderer does this by itself, but not for whoever looks at the model's box
    static Mat stretched(Mat M, int i) { const vec3 s = stretch(i); M.x = M.x * s.x; M.y = M.y * s.y; M.z = M.z * s.z; return M; }
    // how a find is turned on its little picture
    static Mat poseOf(int i) { return mX(0.40f) * mY(-0.35f) * mX(ITEM[i].tilt * PI / 180) * mY(ITEM[i].turn * PI / 180); }
