// menus.inc - included inside struct Game: rating, workbench, viewfinder and the people who know things.
void starsAt(float x, float y, float s, float n, int of = 5) {
    const int star = sheetIcon(IC_STAR); const float px = (star % 8) / 8.0f, py = (star / 8) / IC_ROWS;
    for (int i = 0; i < of; i++) { const float k = clampf(n - i, 0, 1), sx = x + i * s; ui.icon(IC_STAR, sx, y, s, 0.9f, 1, 0xc6d6de); if (k > 0.01f) ui.quad(sx, y, sx + s * k, y + s, px + 0.0005f, py + 0.0006f, px + 0.0005f + 0.124f * k, py + 1 / IC_ROWS - 0.0006f, col(0xffffff), 0, 0, 0, 2); }
}
// the corner of a cell: a brush for clean, a star for restored
void stateDot(int slot, float x, float y, float s) { const int it = bag[slot]; if (!qual[it] || have(it) != 1) return; const float k = s * 0.26f; ui.icon(qual[it] >= 2 ? IC_STAR : IC_BRUSH, x + 4, y + s - k - 4, k); }
static std::string lower(const char* s) { std::string t = s; t[0] = (char)(t[0] | 32); return t; }
void moneyAt(float right, float y) { std::string m = cash((int)(shownMoney + 0.5f)); const float mw = ui.f->width(m.c_str(), 22); ui.icon(IC_COIN, right - 46 - mw, y + 18, 40); ui.text(m.c_str(), right, y + 47, 22, col(INK), 1, 0.03f); }

void guestBook() {
    const float w = 900, h = 626, x = scrW / 2 - w / 2, y = 360 - h / 2; ui.panel(x, y, w, h, 28); char b[120]; ui.text("Guest book", x + 32, y + 50, 28, col(INK), 0, 0.04f); if (closer(x + w - 58, y + 18)) return;
    starsAt(x + 236, y + 16, 42, rating()); snprintf(b, sizeof b, "%.1f of 5", rating()); ui.text(b, x + 462, y + 47, 20, col(INK2), 0, 0.03f); ui.text("Pieces", x + 440, y + 88, 14, col(INK2)); ui.text("Condition", x + 540, y + 88, 14, col(INK2)); ui.text("Photo", x + 650, y + 88, 14, col(INK2)); ui.text("Points", x + w - 34, y + 88, 14, col(INK2), 1);
    for (int i = 0; i < WINGS; i++) {
        const float ry = y + 98 + i * 41.5f, ty = ry + 24.5f; const int it = piece[i], sc = (int)(wingScore(i) + 0.5f); ui.box(x + 24, ry, w - 48, 37, 12, col(i % 2 ? 0xffffff : 0xe6f1f7)); ui.box(x + 38, ry + 11, 15, 15, 7.5f, col(WING[i].color)); ui.text(WING[i].name, x + 64, ty, 17, col(INK), 0, 0.03f);
        if (it < 0) { ui.text(isOpen[i] ? "Nothing on display yet" : "Still closed", x + 212, ty, 16, col(INK2)); ui.text("0", x + w - 40, ty, 17, col(INK2), 1); continue; }
        ui.icon(it, x + 170, ry + 2, 33); ui.text(ITEM[it].name, x + 212, ty, tmin(16.0f, 16 * 218 / ui.f->width(ITEM[it].name, 16)), col(INK)); snprintf(b, sizeof b, "%d of %d", shownIn(i), (int)HALL[i].size()); ui.text(b, x + 440, ty, 16, col(INK)); ui.text(STATE[qual[it]], x + 540, ty, 16, col(qual[it] >= 2 ? GREENB : qual[it] ? SKYB : INK2), 0, 0.03f); starsAt(x + 648, ry + 6, 25, (float)photo[wild(it)], 3); sunMark(x + 728, ry + 5, 27, photo[wild(it)] && light[wild(it)]); snprintf(b, sizeof b, "%d", sc); ui.text(b, x + w - 40, ty, 17, col(sc == 100 ? GREENB : INK), 1, 0.04f);
    }
    ui.text("Up to 60 points for how much a wing shows, 100 pieces are enough. The best piece on the pedestal adds up to 20 for its", x + 32, y + h - 44, 15, col(INK2)); ui.text("condition and up to 20 for its photo.", x + 32, y + h - 22, 15, col(INK2));
}

// what one has: in the bag and on the pedestals, every kind once. The things in the cases stay where they are
std::vector<int> mine() const { std::vector<int> m(bag); for (int p : piece) if (p >= 0) m.push_back(p); std::sort(m.begin(), m.end()); m.erase(std::unique(m.begin(), m.end()), m.end()); return m; }

// a case from close by. The pieces are the real ones, the places to choose are laid over them
void caseMenu(const In& in) {
    const int w_ = caseW; char b[120]; const vec3 o = V(roomX(1 + w_), 0, 0); if (caseIn > 0.3f) for (int s = 0; s < PER_CASE; s++) {
        const int i = slotItem(w_, caseN, s); if (i < 0) continue; float x, y, z; const vec3 p = o + slotAt(caseN * PER_CASE + s); if (!project(p + V(0, 0.27f, 0), x, y, &z)) continue; const float r = 0.31f / (z * lens) * 360; ui.zone(1800 + s, x - r, y - r, 2 * r, 2 * r); if (ui.on(1800 + s)) caseSel = s; if (!inCase[i]) ui.icon(i, x - r * 0.62f, y - r * 0.62f, r * 1.24f, piece[w_] == i ? 0.25f : 0.38f, 1, 0x35505f); if (caseSel == s) ui.frame(x - r, y - r, 2 * r, 2 * r, 14);
    }
    int last = 0; for (int c = 0; c < CASES; c++) if (usedCase(w_, c)) last = c; { int n = 0, all = 0; for (int s = 0; s < PER_CASE; s++) { const int i = slotItem(w_, caseN, s); all += i >= 0; n += i >= 0 && onShow(i); } snprintf(b, sizeof b, "%s, case %d of %d: %d of %d", WING[w_].name, caseN + 1, last + 1, n, all); const float w = ui.f->width(b, 20) + 190, x = scrW / 2 - w / 2; ui.pill(x, 24, w, 52); ui.text(b, scrW / 2, 57, 20, col(INK), 0.5f, 0.03f); if (ui.button(1830, "<", x + 6, 29, 62, 42, WING[w_].color, true, 22)) { stepCase(-1); return; } if (ui.button(1831, ">", x + w - 68, 29, 62, 42, WING[w_].color, true, 22)) { stepCase(1); return; } }
    if (closer(scrW - 68, 30)) return; const int it = slotItem(w_, caseN, caseSel); if (it < 0) return; const bool told = found[it] || known[it]; const float w = 340, h = 520, x = 28, y = 110; ui.panel(x, y, w, h, 24);
    if (photo[it]) { ui.shade(x + 50, y + 24, 240, 190, 5, 0.3f); ui.box(x + 50, y + 24, 240, 190, 5, col(0xffffff)); ui.photo(photoLayer(it), x + 57, y + 31, 226); } else ui.icon(it, x + 85, y + 26, 170, found[it] ? 1.0f : 0.5f, found[it] ? 0.0f : 1.0f, 0xb4c8d3);
    const char* nm = told ? ITEM[it].name : "Not found yet"; ui.text(nm, x + 26, y + 250, tmin(23.0f, 23 * (w - 52) / ui.f->width(nm, 23)), col(INK), 0, 0.04f); std::string m = found[it] ? std::string(ITEM[it].line) : told ? tipOf(it) : "This place in the case is free. Ask the " + lower(SPEC[specOf(it)].name) + " in town about it."; int n = ui.para(m.c_str(), x + 26, y + 280, w - 52, 17, col(INK2));
    float ty = y + 290 + n * 22.5f; if (told && !found[it]) { ui.para(whenText(it).c_str(), x + 26, ty, w - 52, 16, col(INK2)); } if (inCase[it]) { starsAt(x + 24, ty - 6, 26, (float)photo[it], 3); sunMark(x + 106, ty - 6, 26, photo[it] && light[it]); ui.text(STATE[qual[it]], x + w - 26, ty + 13, 17, col(qual[it] >= 2 ? GREENB : qual[it] ? SKYB : INK2), 1, 0.03f); }
    if (piece[w_] == it) ui.para("It stands on the pedestal at the north end, as the best piece of the wing.", x + 26, ty, w - 52, 17, col(GREENB)); if (!inCase[it]) return;
    if (ui.button(1840, "Put it on the pedestal", x + 26, y + h - 122, w - 52, 46, GOLDB)) { makeBest(it); return; } if (ui.button(1841, "Take it out", x + 26, y + h - 66, w - 52, 46, SKYB)) { if (takeOut(it)) { rate(); save(); } } (void)in;
}

void bench() {
    const float w = 870, h = 560, x = scrW / 2 - w / 2, y = 360 - h / 2, s = 82; ui.panel(x, y, w, h, 28); ui.text("Workbench", x + 32, y + 50, 28, col(INK), 0, 0.04f); if (closer(x + w - 58, y + 18)) return; ui.text("Pick something to brush the dirt off. Clean pieces count for more and sell for more.", x + 32, y + 84, 17, col(INK2));
    int k = 0, f = -1; for (int i : mine()) {
        const float cx = x + 32 + (k % 9) * (s + 8), cy_ = y + 104 + (k / 9) * (s + 8); k++; const bool pick = ui.zone(5000 + i, cx, cy_, s, s); if (ui.on(5000 + i)) f = i; cell(5000 + i, i, cx, cy_, s, qual[i] > 0, qual[i] ? 0.55f : 1.0f); if (onShow(i)) ui.icon(IC_MUSEUM, cx + 3, cy_ + s - 26, 23);
        if (pick && !qual[i]) { startClean(i); return; } if (pick) { toast(qual[i] == 3 ? "Perfect. It does not get any better" : qual[i] == 2 ? "Already restored" : "Already clean. Somebody in town can restore it", i); play(S_NO); }
    }
    if (!k) ui.text("Nothing to clean. Bring something back in your bag.", x + 32, y + 150, 19, col(INK2)); if (f < 0) return;
    std::string t = std::string(STATE[qual[f]]) + ". Sells for " + cash(ITEM[f].value) + " as found, " + cash((int)(ITEM[f].value * STATE_PRICE[1] + 0.5f)) + " clean, " + cash((int)(ITEM[f].value * STATE_PRICE[2] + 0.5f)) + " restored"; ui.text(ITEM[f].name, x + 32, y + h - 56, 22, col(INK), 0, 0.04f); ui.text(t.c_str(), x + 32, y + h - 28, 17, col(INK2));
}

void clean(const In& in) {
    const float cx = scrW / 2, cy_ = 360; for (auto& q : dirt) if (q.s > 0) { const float r_ = q.r * 1.9f; ui.box(cx + q.x - r_, cy_ + q.y - r_, 2 * r_, 2 * r_, r_, col(0x5c4122, 0.62f * tmin(1.0f, q.s * 1.3f)), 3); }
    for (auto& q : dirt) if (q.s > 0.2f) for (int k = 0; k < 2; k++) { const float g = 1.6f + 0.14f * q.r * (k + 0.6f), a = q.r * 37.3f + k * 2.4f, d = q.r * (0.15f + 0.3f * k); ui.box(cx + q.x + cosf(a) * d - g, cy_ + q.y + sinf(a) * d - g, 2 * g, 1.7f * g, g, col(k ? 0x3e2a14 : 0x7a5a34, 0.8f * tmin(1.0f, q.s * 1.4f))); }      // crumbs
    if (cleanT < 0.15f && !in.pad && in.px >= 0) { brushX = in.px - cx; brushY = in.py - cy_; }      // starts where the pointer already is
    const float ox = brushX, oy = brushY; const bool keys = fabsf(in.mx) + fabsf(in.my) > 0.1f; if (keys) { brushX += in.mx * 520 * frameT; brushY -= in.my * 520 * frameT; } else if (in.px >= 0 && (in.moved || in.click)) { brushX = in.px - cx; brushY = in.py - cy_; } brushX = clampf(brushX, 20 - cx, cx - 20); brushY = clampf(brushY, -340, 340);
    const float way = hypotf(brushX - ox, brushY - oy); if (in.hold && way > 0.5f) { const int n = 1 + (int)(way / 12); for (int i = 1; i <= n && !cleaned; i++) brushOver(lerpf(ox, brushX, i / (float)n), lerpf(oy, brushY, i / (float)n), way / n); }
    const float done_ = cleaned ? 1 : clampf((1 - dirtLeft()) / 0.97f, 0, 1); ui.pill(cx - 210, 26, 420, 84); ui.text(ITEM[cleaning].name, cx, 60, 23, col(INK), 0.5f, 0.04f); ui.box(cx - 170, 78, 340, 14, 7, col(SOFT)); if (done_ > 0.02f) ui.box(cx - 170, 78, tmax(14.0f, 340 * done_), 14, 7, col(cleaned ? GREENB : SKYB));
    if (!cleaned) { const float s = 150; ui.icon(IC_BRUSH, cx + brushX - s * 0.84f, cy_ + brushY - s * 0.13f, s); ui.over(in.pad ? "Hold A and scrub with the left stick" : "Hold the left mouse button and scrub", cx, 660, 20); if (ui.zone(999, scrW - 74, 30, 44, 44)) { menu = M_BENCH; play(S_MOVE); } ui.box(scrW - 74, 30, 44, 44, 22, col(0xc3d3dc), 4); ui.text("x", scrW - 52, 59, 23, col(0xffffff), 0.5f, 0.06f); return; }
    const float k = smooth(0, 0.35f, cleanT); for (int i = 0; i < 9; i++) { const float a = i * 0.698f + 0.3f, r_ = 130 + 60 * k + 24 * (i % 3), s = 34 * sinf(clampf(cleanT * 1.3f - i * 0.05f, 0, 1) * PI); if (s > 1) ui.icon(IC_STAR, cx + cosf(a) * r_ - s / 2, cy_ + sinf(a) * r_ - s / 2, s); }
    std::string m = "Clean. Worth " + cash((int)(ITEM[cleaning].value * STATE_PRICE[qual[cleaning]] + 0.5f)) + " now, before " + cash(ITEM[cleaning].value); ui.pill(cx - 210, 560, 420, 48); ui.text(m.c_str(), cx, 591, 18, col(INK), 0.5f, 0.03f); if (ui.button(1100, "Next", cx - 90, 622, 180, 52, GREENB)) { menu = M_BENCH; play(S_YES); }
}

void bracket(float x, float y, float r, float e, float w, Col c) { for (int i = 0; i < 4; i++) { const float sx = i & 1 ? -1.0f : 1.0f, sy = i & 2 ? -1.0f : 1.0f, cx = x - sx * r, cy_ = y - sy * r; ui.line(cx, cy_, cx + e * sx, cy_, w, c); ui.line(cx, cy_, cx, cy_ + e * sy, w, c); } }
void photoHud() {
    const float W = scrW, x0 = W / 2 - 360, y0 = 90, w = 720, h = 540, x1 = x0 + w, y1 = y0 + h; const Col k = col(0x0a151c, 0.62f), c = col(0xffffff, 0.92f); ui.box(0, 0, W, y0, 0, k); ui.box(0, y1, W, 720 - y1, 0, k); ui.box(0, y0, x0, h, 0, k); ui.box(x1, y0, W - x1, h, 0, k);
    for (int i = 0; i < 4; i++) { const float cx = i & 1 ? x1 - 14 : x0 + 14, cy_ = i & 2 ? y1 - 14 : y0 + 14, sx = i & 1 ? -1.0f : 1.0f, sy = i & 2 ? -1.0f : 1.0f; ui.line(cx, cy_, cx + 46 * sx, cy_, 3.5f, c); ui.line(cx, cy_, cx, cy_ + 46 * sy, 3.5f, c); }
    aim = framed(); if (aim.item >= 0) {
        float x, y, z; if (shotT > 0.3f && project(aim.c, x, y, &z)) { const float r_ = clampf(aim.r / (z * lens) * 360, 22, 230) * 1.25f; bracket(x, y, r_ * 0.9f, r_ * 0.36f, 3, aim.stars == 3 ? col(0x8ff08a) : aim.stars == 2 ? col(0xffe28a) : col(0xffffff)); }
        const char* n = found[aim.item] ? ITEM[aim.item].name : "Something new"; const float nw = ui.f->width(n, 20) + 170; ui.pill(W / 2 - nw / 2, 28, nw, 46); ui.text(n, W / 2 - nw / 2 + 22, 58, 20, col(INK), 0, 0.03f); starsAt(W / 2 + nw / 2 - 136, 37, 28, (float)aim.stars, 3); sunMark(W / 2 + nw / 2 - 46, 36, 30, goodLight(aim.item));
    }
    ui.over(aim.item < 0 ? "Look for something that belongs in the museum" : aim.stars < 3 ? "Bigger and in the middle is better" : goodLight(aim.item) ? "Perfect" : lightHint(aim.item), W / 2, 614, 17, 0.5f, 0.95f); ui.over(isPad ? "A or X takes it, the sticks walk and look, shoulder buttons zoom, B puts it away" : "Click to take it, wheel to zoom, WASD to walk, Esc to put it away", W / 2, 680, 17);
    if (shotT < 0.22f) ui.box(x0, y0, w, h, 0, col(0xffffff, 0.9f * smooth(0.22f, 0.02f, shotT)));
    if (lastShot >= 0 && shotT > 0.12f && shotT < 3.4f) { const float a = smooth(0.12f, 0.4f, shotT) * smooth(3.4f, 3.1f, shotT), px = 26 - (1 - a) * 330, py = 400; ui.shade(px, py, 264, 246, 4, 0.4f); ui.box(px, py, 264, 246, 5, col(0xffffff)); ui.photo(photoLayer(lastShot), px + 12, py + 12, 240); ui.text(found[lastShot] ? ITEM[lastShot].name : "Something new", px + 14, py + 224, 16, col(INK), 0, 0.03f); starsAt(px + 150, py + 204, 25, (float)lastStars, 3); sunMark(px + 227, py + 203, 27, light[lastShot] > 0); }
}

void specialist() {
    const SpecDef& S = SPEC[specAt]; const float w = 1010, h = 560, x = scrW / 2 - w / 2, y = 360 - h / 2; ui.panel(x, y, w, h, 28); ui.text(S.name, x + 32, y + 50, 28, col(INK), 0, 0.04f); moneyAt(x + w - 78, y); if (closer(x + w - 58, y + 18)) return; float dx = x + 32; for (int k = 0; k < WINGS; k++) if (S.wings >> k & 1) { ui.box(dx, y + 64, 14, 14, 7, col(WING[k].color)); ui.text(WING[k].name, dx + 20, y + 77, 16, col(INK2)); dx += 40 + ui.f->width(WING[k].name, 16); }
    ui.box(x + 24, y + 94, w - 48, 92, 20, col(0xe9f4fa)); ui.para(says.c_str(), x + 46, y + 127, w - 92, 19, col(INK)); int miss = 0; for (int i = 0; i < KN; i++) miss += specOf(i) == specAt && !found[i]; char b[120]; if (miss) snprintf(b, sizeof b, "What am I missing? (%d)", miss); else snprintf(b, sizeof b, "Nothing is missing"); if (ui.button(900, b, x + 32, y + 202, 320, 50, SKYB, miss > 0)) ask(specAt); ui.text("What you hear gets written down in the collection book.", x + 370, y + 233, 16, col(INK2));
    const float gy = y + 312, s = 63; ui.text("Sell to them", x + 32, gy - 16, 20, col(INK), 0, 0.04f); ui.text("25% more than at the stall", x + 164, gy - 16, 15, col(GREENB), 0, 0.03f);
    for (int i = 0; i < BAG; i++) { const float cx = x + 32 + (i % 8) * (s + 6), cy_ = gy + (i / 8) * (s + 6); const bool in_ = i < (int)bag.size(), mine = in_ && specOf(bag[i]) == specAt; const bool pick = in_ && ui.zone(100 + i, cx, cy_, s, s); cell(in_ ? 100 + i : -1, in_ ? bag[i] : -1, cx, cy_, s, in_ && onShow(bag[i]), in_ && !mine ? 0.3f : 1.0f); if (in_) stateDot(i, cx, cy_, s); if (pick && mine) { sell(i, SPEC_PAYS); break; } if (pick) { toast("Not their field. The stall takes everything"); play(S_NO); } }
    const int it = focusItem(); if (it >= 0) { ui.text(ITEM[it].name, x + 32, gy + 172, 19, col(INK), 0, 0.03f); if (specOf(it) == specAt) { std::string m = cash((int)(worthOf(ui.focus - 100) * SPEC_PAYS + 0.5f)); ui.text(m.c_str(), x + 26 + 8 * (s + 6), gy + 172, 19, col(GOLDB), 1, 0.05f); } } else ui.text(bag.empty() ? "Your bag is empty" : "Pick something to sell it", x + 32, gy + 172, 17, col(INK2));
    const float rx = x + 622; int n = 0; ui.text("Restore", rx, gy - 16, 20, col(INK), 0, 0.04f); for (int i : mine()) if (n < 4 && specOf(i) == specAt && qual[i] == 1) { snprintf(b, sizeof b, "%s, $%d", ITEM[i].name, restorePrice(i)); if (ui.button(5000 + i, b, rx, gy + n * 56, 356, 48, money >= restorePrice(i) ? GOLDB : 0xb9c8d0, true, 17)) restore(i); n++; }
    if (!n) ui.para("Clean a find at the workbench in the museum first. Then it can be restored here, even while it stays on display.", rx, gy + 22, 350, 17, col(INK2));
}
