// chest.inc - included inside struct Game: the lighthouse with its light and its note, the gull that took a key, and the locked chest in the forest.
// The way round: the note at the lighthouse says who has the key, shaking the gull's tree brings it down, and the chest is somewhere on the hill.
static constexpr int LOOT = 3; static int loot(int k) { static const int L[LOOT] = { SEXTANT, GOLD, COIN }; return L[k]; }      // taken out from the last one to the first
bool chestKey = false, chestOpen = false, shownKey = false; int chestLeft = LOOT; float lidT = 0; int mLid = 0, mKey = 0, nestInst = -1;
void clearChest() { chestKey = chestOpen = shownKey = false; chestLeft = LOOT; lidT = 0; }
void chestInit() { mLid = P->model("chestlid"); mKey = P->model("chestkey"); const Pt& n = P->pt("nest"); float best = 9; for (int i = P->instOf[P_TOWN][0]; i < P->instOf[P_TOWN][1]; i++) { const InstDef& q = P->inst[i]; const float d = hypotf(q.x - n.x, q.z - n.z); if (q.kind == K_PINE && d < best) { best = d; nestInst = i; } } if (best > 2) fatal("The gull's tree is missing"); }
bool keyUpThere() const { return !chestKey && !chestOpen; }
vec3 chestAt() const { const Pt& c = P->pt("chest"); return V(c.x, c.y, c.z); }
template<class F> void chestOffers(F offer) const {
    const Pt& l = P->pt("lighthouse"); offer(G_NOTE, 0, V(l.x, l.y, l.z), 1.7f, 2.0f, 0.2f, "Read the note at the lighthouse");
    offer(G_CHEST, 0, chestAt(), 1.75f, 1.2f, 0.3f, chestOpen ? (chestLeft ? std::string("Take out: ") + ITEM[loot(chestLeft - 1)].name : "Look into the empty chest") : chestKey ? "Unlock the old chest" : "Look at the old chest");
}
void useChest() {
    if (!chestOpen) { if (!chestKey) { toast("Locked. A plate on it says: property of the lighthouse"); play(S_NO); return; } chestOpen = true; lidT = 0; play(S_CLINK, 0.8f); play(S_DOOR, 0.7f); play(S_FOUND, 0.7f); save(); return; }
    if (lidT < 0.8f) return; if (!chestLeft) { toast("Empty. It smells of tar and old rope"); play(S_NO); return; }
    if (give(loot(chestLeft - 1), true)) { chestLeft--; save(); }
}
void dropKey() { chestKey = true; shown = OLDKEY; shownKey = true; isNew = true; shownPerfect = false; setAct(A_SHOW); play(S_NEW); save(); }
void updateChest(float dt) { lidT = chestOpen ? tmin(1.0f, lidT + dt / 0.9f) : 0; if (nestInst >= 0 && nestInst < (int)treeOf.size() && treeOf[nestInst] >= 0 && keyUpThere()) { Tree& t = trees[treeOf[nestInst]]; if (t.wait > 0 || !t.left) { t.left = 1; t.wait = 0; } } if (act != A_SHOW) shownKey = false; }
void drawChest(FrameDesc& f, float pulse) const {
    const Pt& c = P->pt("chest"); const Mat M = mT(c.x, c.y, c.z) * mY(c.w); const float k = smooth(0, 1, lidT), glow = target.kind == G_CHEST ? pulse * 0.6f : 0; f.draws.push_back({ mLid, M * mT(0, 0.49f, -0.34f) * mX(-1.95f * k), glow, 0, 0, 0 });
    if (chestOpen && chestLeft) { const int it = loot(chestLeft - 1); f.draws.push_back({ rModel[it], M * mT(0, 0.24f, 0) * standing(it, 0.44f, 0.36f), 0.05f + glow, 0, 0, 0, 0.5f }); twinkle(f, V(c.x, c.y + 0.55f, c.z), 0.5f, 1.8f, 0.4f, 0xffe9a0); }
    if (keyUpThere()) { const Pt& n = P->pt("nest"); twinkle(f, V(n.x + 0.40f, n.y + 0.16f, n.z), 0.42f, 2.6f, 0.2f, 0xffd860); }
    // the light goes round once in nine seconds, two beams of it
    const float dark = tmax(f.air.misc[2], f.air.sunC[3]); if (dark < 0.3f) return; const Pt& l = P->pt("lantern"); const vec3 o = V(l.x, l.y, l.z); const float a = beamAngle();
    for (int b = 0; b < 2; b++) {
        const vec3 d = dirOf(a + b * PI); const float face = dot(d, norm(V(camP.x - o.x, 0, camP.z - o.z))), flash = powf(tmax(0.0f, face), 40.0f); for (int i = 0; i < 40 && f.glints.size() < 150; i++) { const float s = 1.1f + i * (0.31f + 0.0085f * i); Glint g; g.p = o + d * s + V(0, -0.012f * s, 0); g.size = 0.42f + 0.085f * s; g.turn = 0; g.r = 1.0f; g.g = 0.90f; g.b = 0.62f; g.k = 0.088f * dark * smooth(21.0f, 5.0f, s); g.frame = 4; f.glints.push_back(g); }
        if (flash > 0.02f) { Glint g; g.p = o + d * 0.9f; g.size = 0.9f + 2.2f * flash; g.turn = 0.4f; g.r = 1; g.g = 0.93f; g.b = 0.72f; g.k = flash * dark; g.frame = 4; f.glints.push_back(g); }
    }
}
float beamAngle() const { return fmodf(time * (2 * PI / 9.0f), 2 * PI); }
void noteMenu() {
    const float w = 640, h = 420, x = scrW / 2 - w / 2, y = 360 - h / 2; ui.shade(x, y, w, h, 10, 0.4f); ui.box(x, y, w, h, 10, col(0xf6ecd4)); ui.box(x + 10, y + 10, w - 20, h - 20, 6, col(0xe0cfa6), 5); if (closer(x + w - 58, y + 18)) return; const u32 BROWN = 0x54402c, B2 = 0x8a7355;
    ui.text("From the lighthouse", x + 44, y + 68, 30, col(BROWN), 0, 0.04f); float at_ = y + 118; for (const char* s : { "Gone fishing. The lamp runs by itself.", "If anybody misses the key to my old chest: a gull has it. She nests in the tall pine behind the museum, and she does not share.", "The chest is up in the forest on the hill. My knees are done with hills, so whoever opens it may keep what is inside." }) at_ += ui.para(s, x + 44, at_, w - 88, 21, col(BROWN)) * 27.7f + 16;
    ui.text(chestOpen ? "The chest is open." : chestKey ? "You have the key now." : "Trees can be shaken.", x + 44, y + h - 42, 17, col(chestKey || chestOpen ? 0x3f8a50 : B2));
}
