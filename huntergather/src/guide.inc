// guide.inc - included inside struct Game: Atlas, the travel guide next to the museum's door. Takes one to every place there is, free, from the first minute on, whether one
// has been there or not. In a far place Atlas stands next to where one arrives and offers the same list again, so one can go on or home.
enum { GO_TUBES = PLACES /* the first ones are the places of pack.h, in their order */, GO_SLIDES, GOALS }; static const int ATLAS = 25;
struct GoDef { const char *name, *line; int icon; u32 color; };
static GoDef goDef(int i) {
    static const int ICON[GOALS] = { IC_MUSEUM, COCONUT, SCORPION, ORCHID, TUSK, OBSIDIAN, WATCH, SEAHORSE, MUSHROOM, AMETHYST, SALAMANDER, IC_STAR };
    if (i == GO_TUBES) return { "Lava tubes", "Red crystals under the volcano", ICON[i], 0xb13b37 }; if (i == GO_SLIDES) return { "The slides", "Seven of them, down the hole next to the museum", ICON[i], 0xffad5b }; return { PLACE[i].name, PLACE[i].line, ICON[i], PLACE[i].color };
}
vec3 guideP[GOALS] = {}; float guideYaw[GOALS] = {}, guideSay = 0; bool guideSet = false, guideMet = false;
int guideHere() const { const int pl = isIsle(pos); return pl == P_CAVE && underVolcano(pos) ? (int)GO_TUBES : pl; }      // which of them one is at
bool guideWith() const { return via == RIDE_GUIDE; }
bool guideIn(int i) const { return guideSet && !inside && i < GO_SLIDES && (i == P_TOWN ? !guideWith() || isIsle(pos) == P_TOWN : guideWith() && guideHere() == i); }
void guideInit() {
    for (int i = 0; i < GO_SLIDES; i++) {
        const int pl = i == GO_TUBES ? (int)P_CAVE : i; vec3 at_, want; if (i == P_TOWN) { const Pt& d = P->pt("door"); at_ = V(d.x, d.y, d.z); want = at_ + V(2.5f, 0, 1.5f); guideYaw[i] = -0.35f; }
        else { const Pt& s = pl == P_CAVE ? caveOut(i == GO_TUBES) : *P->ptOf("spawn", pl); const float a = pl == P_CAVE ? PI : s.w; at_ = V(s.x, s.y, s.z) + (pl == P_CAVE ? dirOf(a) * 3.0f : V(0, 0, 0)); const vec3 f = dirOf(a); want = at_ + f * 1.3f + V(f.z, 0, -f.x) * 1.8f; }
        float best = 1e9f; guideP[i] = want; for (const vec3& q : spots[pl]) { if (dist2(q, want) > tmin(best, 25.0f) || (pl == P_CAVE && underVolcano(q) != (i == GO_TUBES))) continue; const float d = dist2(q, want) + (dist2(q, at_) < 1.4f ? 6.0f : 0.0f) + (wetAt(q.x, q.z) > 0.01f ? 4.0f : 0.0f); if (d >= best || !freeSpot(q, 0)) continue; vec3 t = q; pushOut(t, 0.5f); if (dist2(t, q) > 0.01f) continue; best = d; guideP[i] = q; }
        if (best > 5) LOG("guide: Atlas stands %.1f m from the place planned at %s", best, goDef(i).name); if (i != P_TOWN) guideYaw[i] = angOf(at_ - guideP[i]);
    }
    guideSet = true;
}
bool nearGuide(vec3 p, int pl) const { if (!guideSet) return false; for (int i = 0; i < GO_SLIDES; i++) if ((i == GO_TUBES ? (int)P_CAVE : i) == pl && dist2(guideP[i], p) < 1.4f) return true; return false; }
void pushGuide(vec3& p, float rad, int pl) const { const int i = pl == P_CAVE && underVolcano(p) ? (int)GO_TUBES : pl; if (!guideIn(i)) return; const float dx = p.x - guideP[i].x, dz = p.z - guideP[i].z, R = 0.30f + rad, d = hypotf(dx, dz); if (d < R) { p.x = guideP[i].x + dx / tmax(d, 0.001f) * R; p.z = guideP[i].z + dz / tmax(d, 0.001f) * R; } }
template<class F> void guideOffers(F offer) const { const int i = guideHere(); if (guideIn(i)) offer(G_GUIDE, i, guideP[i], 1.7f, 2.15f, 0.25f, "Travel with Atlas"); }
void talkGuide() { turnTo(guideP[guideHere()]); guideMet = true; for (int k = 0; k < 4; k++) play(S_TALK, 0.6f, rnd(0.95f, 1.35f)); menu = M_GUIDE; ui.focus = 5800 + (isIsle(pos) == P_TOWN ? 1 : 0); }

// ------------------------------------------------------------------ on the way
void guideTrip(int i) { menu = M_NONE; biking = false; speed = 0; setAct(A_NONE); play(S_ZAP, 0.5f, 0.8f); play(S_SWING, 0.7f, 0.8f); puff(pos + V(0, 0.6f, 0), V(1.0f, 0.95f, 0.75f), 18, 1.8f, 6); fadeTo = 400 + i; }
void guideGo(int i) {      // called by go() while the picture is dark
    tripBy = RIDE_GUIDE; if (i == P_CAVE || i == GO_TUBES) { caveGo(i == GO_TUBES); via = RIDE_GUIDE; return; } arrive(i == GO_SLIDES ? (int)P_TOWN : i); if (i != P_TOWN && i != GO_SLIDES) return;
    if (i == GO_SLIDES && !holes.empty()) { slHoleAt = 0; slBack = holes[0].p + V(0, 0, 1.75f); pushOut(slBack, 0.28f); slBack.y = footing(slBack.x, slBack.z, holes[0].p.y + 0.3f); pos = look = slBack; arrivedAt = -99; slideGo(0); return; }
    pos = guideP[0] + dirOf(guideYaw[0]) * 1.3f; pushOut(pos, 0.28f); pos.y = footing(pos.x, pos.z, guideP[0].y + 0.3f); yaw = 0; cy = 0; look = pos;      // the camera stays outside of the museum
}

// ------------------------------------------------------------------ to look at
void drawGuide(std::vector<DrawCmd>& d, int pl, float pulse) const {
    if (!guideSet) return; const int i = pl == P_TOWN || (pl == P_ISLE && !guideWith()) ? (int)P_TOWN : guideHere(); if (!guideIn(i)) return; const float far_ = dist2(guideP[i], pos), to = clampf(wrapAngle(angOf(pos - guideP[i]) - guideYaw[i]), -1.5f, 1.5f), k = smooth(6.0f, 4.0f, far_), turn = to * 0.75f * k, b = 0.025f * sinf(time * 1.6f);
    Pose p; p.elR = 0.40f + b; p.elL = 0.40f - b; p.shR = p.shL = 0.10f; p.openR = true; p.nod = b; p.look = clampf(to - turn, -0.6f, 0.6f) * k; const float w = smooth(9.0f, 7.5f, far_) * smooth(2.2f, 3.2f, far_); if (w > 0) { p.shR = lerpf(p.shR, 1.70f, w); p.elR = lerpf(p.elR, 1.20f + 0.28f * sinf(time * 7), w); p.inR = -1.30f * w; /* out to the side and the forearm up, clear of the cap */ }
    const Mat M = mT(guideP[i]) * mY(guideYaw[i] + turn); people.draw(d, ATLAS, M, p, target.kind == G_GUIDE ? pulse * 0.3f : 0, i != P_REEF); if (i == P_REEF) drawGear(d, M, p);
}
void guideUi() { const int i = guideHere(); if (!guideIn(i) || menu != M_NONE || act == A_PHOTO || act == A_SHOW || act == A_SAUCER) return; const float a = smooth(9.0f, 7.0f, dist2(guideP[i], pos)); float x, y; if (a > 0.02f && project(guideP[i] + V(0, 2.15f, 0), x, y)) { ui.over("Atlas", x, y - 16, 19, 0.5f, a); ui.over("travel guide", x, y, 14, 0.5f, a); } }
void guideMenu() {
    const float w = 940, h = 632, x = scrW / 2 - w / 2, y = 360 - h / 2, cw = 290, ch = 122; ui.panel(x, y, w, h, 28); ui.icon(IC_MAP, x + 24, y + 14, 50); ui.text("Where to?", x + 84, y + 50, 28, col(INK), 0, 0.04f); ui.text("Atlas knows the way, and it costs nothing", x + 236, y + 49, 17, col(INK2)); if (closer(x + w - 58, y + 18)) return; const int here = guideHere();
    for (int i = 0; i < GOALS; i++) {
        const GoDef D = goDef(i); const float cx = x + 24 + (i % 3) * (cw + 11), cy_ = y + 82 + (i / 3) * (ch + 11); const bool at_ = i == here; if (ui.zone(5800 + i, cx, cy_, cw, ch)) { if (!at_) { guideTrip(i); return; } play(S_NO); toast("You are already here"); }
        ui.box(cx, cy_, cw, ch, 18, col(at_ ? 0xeaf1f4 : 0xffffff)); ui.box(cx, cy_, cw, ch, 18, col(SOFT), 5); ui.box(cx + 12, cy_ + 26, 70, 70, 35, col(D.color)); ui.icon(D.icon, cx + 18, cy_ + 32, 58);
        ui.text(D.name, cx + 94, cy_ + 36, 20, col(INK), 0, 0.04f); const int n = ui.para(D.line, cx + 94, cy_ + 58, cw - 106, 14.5f, col(INK2)); if (at_) ui.text("You are here", cx + 94, cy_ + 60 + n * 19, 14.5f, col(GREENB), 0, 0.04f); if (ui.on(5800 + i)) ui.frame(cx, cy_, cw, ch, 18);
    }
}
