// draw.h - paints the playfield, the Windows 3.1 status panel, the Freedom Store dialog and the overlays.
#pragma once
#include "game.h"

static const u32 C_GRAY = 0xffaaaaaau, C_DGRAY = 0xff555555u, C_TITLE = 0xff0000bbu, C_MONEY = 0xff33ff22u;
static int g_ox = 0, g_oy = 0;
static int g_mouseX = 0, g_mouseY = 0;

static void fmtMoney(char* b, size_t n, long long v) {   // 1234567 -> $1,234,567
    char t[32]; snprintf(t, sizeof t, "%lld", v < 0 ? -v : v); int L = (int)strlen(t); char o[48]; int k = 0; if (v < 0) o[k++] = '-'; o[k++] = '$';
    for (int i = 0; i < L; i++) { o[k++] = t[i]; int r = L - 1 - i; if (r > 0 && r % 3 == 0) o[k++] = ','; } o[k] = 0; snprintf(b, n, "%s", o);
}
static void starPoly(Img& c, float x, float y, float r, float r2, u32 col, float rot = 0) {
    float st[20]; for (int i = 0; i < 10; i++) { float a = rot - PI / 2 + i * PI / 5, rr = (i & 1) ? r2 : r; st[i * 2] = x + cosf(a) * rr; st[i * 2 + 1] = y + sinf(a) * rr; } c.poly(st, 10, col);
}
static void spr(Img& c, const Img& s, float x, float y, bool flip = false, u32 flash = 0) { c.blit(s, (int)floorf(x - s.w * 0.5f) + g_ox, (int)floorf(y - s.h * 0.5f) + g_oy, flip, flash); }
static void bigText(Img& c, int cx, int y, const char* s, u32 col, int sc, u32 sh = 0xff1830b0u) {
    int x = cx - textW(s, sc) / 2; text(c, x + sc, y + sc, s, sh, sc, true);
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) if (dx || dy) text(c, x + dx * (sc > 1 ? sc / 2 + 1 : 1), y + dy * (sc > 1 ? sc / 2 + 1 : 1), s, BLACK, sc, true);
    text(c, x, y, s, col, sc, true);
}

// ---------------------------------------------------------------- Win 3.1 widgets
static void dialogBox(Img& c, int x, int y, int w, int h, const char* title) {
    c.rect(x, y, w, h, C_GRAY); c.frame(x, y, w, h, BLACK); c.frame(x + 1, y + 1, w - 2, h - 2, BLACK);
    c.rect(x + 2, y + 2, w - 4, 18, C_TITLE); c.hline(x + 2, x + w - 3, y + 20, BLACK); textC(c, x + w / 2, y + 6, title, WHITE, 1, true);
    c.bevel(x + 2, y + 21, w - 4, h - 23, true);
}
static void button(Img& c, int x, int y, int w, int h, const char* label, bool enabled = true, bool hot = false, bool def = false) {
    c.rect(x, y, w, h, C_GRAY); c.frame(x, y, w, h, BLACK); if (def) c.frame(x - 1, y - 1, w + 2, h + 2, BLACK);
    c.bevel(x + 1, y + 1, w - 2, h - 2, true); c.bevel(x + 2, y + 2, w - 4, h - 4, true, WHITE, C_GRAY);
    if (hot && enabled) c.frame(x + 4, y + 4, w - 8, h - 8, 0xff404040u);
    int tx = x + w / 2 - textW(label) / 2, ty = y + h / 2 - 4;
    if (enabled) text(c, tx, ty, label, BLACK); else { text(c, tx + 1, ty + 1, label, WHITE); text(c, tx, ty, label, C_DGRAY); }
}

// the quick-reload bar: blue fill, a yellow marker at 50% (grey once you've used your try), a white needle
static void reloadBar(Img& c, int x, int y, int w, int h) {
    float span = g.reloadBase / g.reloadMax, p = clampf(1 - g.reloadT / g.reloadMax, 0, 1);
    c.rect(x - 1, y - 1, w + 2, h + 2, BLACK); c.rect(x, y, w, h, 0xff404048u);
    c.rect(x, y, (int)(w * p), h, g.reloadMissed ? 0xffc02020u : 0xff2050c0u);
    int m0 = x + (int)(w * Game::QR_LO * span), m1 = x + (int)(w * Game::QR_HI * span);
    c.rect(m0, y, tmax(2, m1 - m0), h, g.reloadTried ? 0xff808080u : 0xffffd020u);
    int nx = x + (int)(w * p); c.rect(nx - 1, y - 2, 3, h + 4, BLACK); c.vline(nx, y - 1, y + h, WHITE);
}

// ---------------------------------------------------------------- the status panel (Score / Level / ammo row)
static void drawPanel(Img& c, int y0, int y1) {
    c.rect(0, y0, CW, y1 - y0, C_GRAY);
    int bx = 8, by = y0 + 3, bw = CW - 16, bh = y1 - y0 - 6;
    c.bevel(bx, by, bw, bh, false); c.frame(bx + 1, by + 1, bw - 2, bh - 2, BLACK);
    char b[64], m[48];
    bool title = g.state == Game::ST_TITLE;
    fmtMoney(m, sizeof m, g.score); snprintf(b, sizeof b, "Score: %s", m); text(c, 14, by + 5, b, BLACK);
    fmtMoney(m, sizeof m, g.hiscore); snprintf(b, sizeof b, "High Score: %s", m); text(c, 14, by + 18, b, BLACK);
    fmtMoney(m, sizeof m, g.cash); snprintf(b, sizeof b, "Cash: %s", m); textSh(c, 14, by + 31, b, C_MONEY);
    if (title) { textC(c, CW / 2, by + 5, "CASH & FREEDOM", BLACK, 1, true); textC(c, CW / 2, by + 18, "Starring Captain Murica", BLACK); }
    else {
        snprintf(b, sizeof b, "Wave %d", g.wave); textC(c, CW / 2 - 40, by + 5, b, BLACK, 1, true);
        const char* nm = g.wave >= 1 && g.wave <= 22 ? WAVE_NAMES[g.wave - 1] : "Freedom Forever"; textC(c, CW / 2 - 40, by + 18, nm, BLACK);
        if (g.streak >= 6) { snprintf(b, sizeof b, "Combo x%.1f", g.comboMul()); textC(c, CW / 2 - 40, by + 31, b, 0xffa00000u, 1, true); }
        // level + XP bar, its own track next to the wave
        int lx = 160, lw = 110; snprintf(b, sizeof b, "Level %d", g.level + 1); text(c, lx, by + 5, b, BLACK, 1, true);
        float f = clampf((float)g.xp / (float)g.xpNeed(), 0, 1); c.rect(lx - 1, by + 19, lw + 2, 9, BLACK); c.rect(lx, by + 20, lw, 7, 0xff404048u); c.rect(lx, by + 20, (int)(lw * f), 7, C_GOLD);
        snprintf(b, sizeof b, "XP %lld/%lld", g.xp, g.xpNeed()); text(c, lx, by + 31, b, C_DGRAY);
    }
    // ammo row, right-aligned, like the arrows in the old one
    int rx = CW - 16;
    if (g.pw[PW_MINIGUN] > 0) { const char* s = "MINIGUN!"; text(c, rx - textW(s) - 2, by + 5, s, 0xffa00000u, 1, true); }
    else if (g.reloadT > 0) { const char* s = g.reloadTried ? (g.reloadMissed ? "Jammed!" : "Reloading") : "Reloading - M2 on the mark"; int w = 90; text(c, rx - w - textW(s) - 8, by + 5, s, g.reloadMissed ? 0xffa00000u : BLACK); reloadBar(c, rx - w, by + 5, w, 8); }
    else { int mag = g.magSize(), n = g.ammo; if (mag <= 30) { for (int i = 0; i < mag; i++) { int x = rx - (mag - i) * 6; bool full = i < n; c.rect(x, by + 4, 4, 11, full ? BLACK : C_DGRAY); if (full) { c.rect(x + 1, by + 8, 2, 6, 0xffe0b030u); c.rect(x + 1, by + 5, 2, 3, 0xffc06020u); } } }
        else { snprintf(b, sizeof b, "Ammo %d/%d", n, mag); text(c, rx - textW(b), by + 5, b, BLACK); } }
    // feathers
    int mf = g.maxFeathers(); for (int i = 0; i < mf; i++) { int x = rx - (mf - i) * 11; bool have = i < g.feathers; const Img& f = g_spr[SP_FEATHER].f[0];
        for (int yy = 0; yy < 15; yy++) for (int xx = 0; xx < 8; xx++) { u32 v = f.at(xx * 2, yy * 2); if (v >> 24 < 128) continue; c.pset(x + xx, by + 19 + yy, have ? v : (v == BLACK ? C_DGRAY : 0xffa8a8a8u)); } }
    // timed power-ups as text along the bottom row, right side
    int px = rx; for (int i = PW_COUNT - 1; i >= 0; i--) if (g.pw[i] > 0) { snprintf(b, sizeof b, "%s %d", PW_LET[i], (int)ceilf(g.pw[i])); int w = textW(b) + 8; px -= w; c.rect(px, by + 34, w - 3, 11, 0xff1830b0u); text(c, px + 2, by + 35, b, WHITE); }
}

// ---------------------------------------------------------------- the playfield
static void drawPickup(Img& c, const Pickup& p) {
    float bob = 0;
    switch (p.kind) {
        case PK_COIN: { const Anim& a = g_spr[SP_COIN]; spr(c, a.f[((int)(p.t * 14)) & 3], p.x, p.y); break; }
        case PK_BILL: spr(c, g_spr[SP_BILL].f[0], p.x, p.y + bob); break;
        case PK_BAG: spr(c, g_spr[SP_BAG].f[0], p.x, p.y); break;
        case PK_FEATHER: spr(c, g_spr[SP_FEATHER].f[0], p.x, p.y); break;
        case PK_AMMO: spr(c, g_spr[SP_AMMO].f[0], p.x, p.y); break;
        case PK_POWER: {
            float pulse = 0.5f + 0.5f * sinf(p.t * 8); c.ring(p.x + g_ox, p.y + g_oy, 17 + pulse * 3, 2, C_GOLD, 0.8f);
            spr(c, g_spr[SP_BADGE].f[0], p.x, p.y); const char* L = PW_LET[p.sub]; text(c, (int)p.x + g_ox - textW(L) / 2, (int)p.y + g_oy - 4, L, C_RED, 1, true);
            const char* nm = PW_NAME[p.sub]; int w = textW(nm); textOut(c, (int)p.x + g_ox - w / 2, (int)p.y + g_oy + 18, nm, WHITE); break; }
    }
}
static void drawEnemy(Img& c, const Enemy& e) {
    const Anim& a = g_spr[e.spr]; int f = ((int)(e.t * (e.type == E_BEE ? 20 : 8))) % a.n;
    if (e.type == E_KING) f = e.state == 1 ? 1 : 0;
    if (e.type == E_GOLDEAGLE) f = 2 + (((int)(e.t * 10)) & 1);
    if (e.type == E_TLIGHT) f = e.state;
    if (e.type == E_TRASH) f = e.state == 1 ? 1 : 0;
    if (e.type == E_CLOWN || e.type == E_FRENCH || e.type == E_COUCH || e.type == E_MIL) f = e.shootT < 0.35f ? 1 : 0;
    if (e.type == E_SQUARE) f = e.shootT < 0.5f ? 1 : 0;
    if (e.type == E_FRIED || e.type == E_DONKEY || e.type == E_WASH || e.type == E_LINCOLN || e.type == E_SNOWMAN) f = e.shootT < 0.35f ? 1 : 0;
    if (e.type == E_SAM) f = e.state == 1 ? 1 : 0;
    if (e.type == E_PITCHER || e.type == E_APIE) f = e.shootT < 0.35f ? 1 : 0;
    if (e.type == E_HOLLY || e.type == E_FLAG) f = ((int)(e.t * 3)) & 1;
    if (e.type == E_B2) f = e.state;   // frame 1 is the stealth ghost
    if (e.type == E_F35) f = e.state == 1 ? 1 : 0;
    if (e.type == E_SMORE) f = e.state == 1 ? 1 : 0;
    if (e.type == E_PYRAMID) f = ((int)(e.t * 2)) & 1;
    if (e.type == E_BASS) f = ((int)(e.t * 8)) & 1;
    if (e.type == E_RANCH) f = e.state == 1 && e.shootT < 0.2f ? 1 : 0;
    if (e.type == E_GRILL || e.type == E_R66 || e.type == E_PBJ || e.type == E_DOGCART) f = ((int)(e.t * 5)) & 1;
    if (e.type == E_CHINOOK || e.type == E_CART || e.type == E_CHICKSAND || e.type == E_F22 || e.type == E_SR71) f = ((int)(e.t * 10)) & 1;
    if (e.type == E_TEDDY) f = e.state >= 1 ? 1 : 0;
    if (e.type == E_BELL) f = e.shootT < 0.4f ? (((int)(e.t * 12)) & 1) : (((int)(e.t * 2)) & 1);
    if (e.type == E_ELEPHANT) f = e.shootT < 0.5f ? 1 : 0;
    if (e.type == E_STOCK) f = e.state;
    if (e.type == E_SODA) f = e.state;
    if (e.type == E_LONGHORN) f = e.state ? (((int)(e.t * (e.state == 2 ? 14 : 4))) & 1) : (((int)(e.t * 6)) & 1);
    if (e.type == E_BEAR) f = fabsf(e.x - g.px - 80) < 120 ? 1 : (((int)(e.t * 4)) & 1);
    if (e.type == E_JELLO) f = (e.state ? 2 : 0) + (((int)(e.t * 6)) & 1);
    if (e.type == E_CAMPOLE) f = ((int)(e.t * 3)) & 1;
    u32 fl = e.flash > 0 ? WHITE : 0;
    if (e.type == E_DRONE && e.state == 2 && ((int)(e.t * 20) & 1)) fl = 0xffff3030u;
    if (e.type == E_UFO && e.shootT < 0.4f && e.state == 1 && ((int)(e.t * 20) & 1)) fl = 0xff80ff80u;
    // balloon sprites hang a string below the balloon: shift them so the balloon itself sits on the hitbox
    bool bal = e.type == E_BALLOON || e.type == E_CARRIER; float dy = bal ? 9.0f : 0;
    if (e.type == E_CARRIER) spr(c, g_spr[SP_BADGE].f[0], e.x, e.y + 44);
    float dx = (e.type == E_DRONE && e.state == 2) || (e.type == E_SODA && e.state == 0) || (e.type == E_LONGHORN && e.state == 1) ? g_rng.r(-2, 2) : 0;
    spr(c, a.f[f], e.x + dx, e.y + dy, e.type == E_GOLDEAGLE, fl);
    if (e.maxhp >= 8 && e.hp < e.maxhp && e.type != E_MOTHER && e.type != E_KING) {
        int w = (int)(e.hw * 1.4f), x = (int)(e.x - w / 2) + g_ox, y = (int)(e.y - e.hh - 8) + g_oy; c.rect(x - 1, y - 1, w + 2, 5, BLACK); c.rect(x, y, (int)(w * tmax(0.0f, e.hp / e.maxhp)), 3, 0xffff3030u); }
}
static void drawPlayer(Img& c) {
    int f = CF_IDLE;
    if (g.state == Game::ST_DEAD || g.state == Game::ST_OVER) { int k = (int)(g.dieT / 0.14f); f = CF_DIE0 + tmin(k, 3); }
    else if (g.reloadT > 0) { float p = 1 - g.reloadT / g.reloadMax; f = p < 0.2f ? CF_RELOAD0 : p < 0.8f ? CF_RELOAD1 : CF_RELOAD0; }
    else if (g.shootAnim > 0.07f) f = CF_SHOOT0; else if (g.shootAnim > 0) f = CF_SHOOT1;
    bool blink = g.invul > 0 && g.state == Game::ST_PLAY && fmod(g.t, 0.14) < 0.07;
    u32 fl = (g.state == Game::ST_DEAD && g.dieT < 0.2f) ? 0xffff4040u : blink ? WHITE : 0;
    int X = (int)g.px - g_cap.ox + g_ox, Y = (int)g.py - g_cap.oy + g_oy;
    c.blit(g_cap.fr[f], X, Y, false, fl);
    if (f == CF_SHOOT0) { float mx = g.px + g_cap.mx[f] + g_ox + 4, my = g.py + g_cap.my[f] + g_oy; bool mini = g.pw[PW_MINIGUN] > 0;
        starPoly(c, mx + 4, my, mini ? 8.0f : 11.0f, 4, 0xffffa020u, (float)g.t * 30); starPoly(c, mx + 3, my, mini ? 5.0f : 6.0f, 2.5f, 0xffffffa0u, (float)g.t * 30 + 0.3f); }
    if (g.shieldHits > 0 && g.state == Game::ST_PLAY) { float cx = g.px + g_cap.w * 0.45f + g_ox, cy = g.py + g_cap.h * 0.5f + g_oy; c.ring(cx, cy, g_cap.h * 0.62f, 2, 0xff80d0ffu, 0.6f + 0.3f * sinf((float)g.t * 10));
        for (int i = 0; i < g.shieldHits; i++) { float a = (float)g.t * 3 + i * 2.094f; starPoly(c, cx + cosf(a) * g_cap.h * 0.62f, cy + sinf(a) * g_cap.h * 0.62f, 7, 3, WHITE); } }
    if (g.reloadT > 0 && g.state == Game::ST_PLAY) { int bx = X + g_cap.ox + 6, by = clampi(Y + g_cap.oy - 12, PF_Y + 4, (int)PF_B - 12); reloadBar(c, bx, by, 100, 7); }
}
static void drawParts(Img& c) {
    for (auto& p : g.pt) {
        float k = clampf(p.life / p.max, 0, 1); int x = (int)p.x + g_ox, y = (int)p.y + g_oy;
        switch (p.kind) {
            case P_DOT: c.rect(x, y, 2, 2, p.col); break;
            case P_SPARK: c.rectA(x, y, 2, 2, p.col, tmin(1.0f, k * 2)); break;
            case P_PUFF: c.ellipseA(p.x + g_ox, p.y + g_oy, p.size, p.size, p.col, 0.4f * k); break;
            case P_CONF: { bool flat = cosf(p.rot) > 0; c.rect(x, y, flat ? 4 : 1, flat ? 2 : 4, p.col); break; }
            case P_TEXT: { int w = textW(p.txt); textOut(c, x - w / 2, y, p.txt, p.col); break; }
            case P_SHELL: c.blitRot(g_spr[SP_SHELL].f[0], p.x + g_ox, p.y + g_oy, p.rot); break;
            case P_RING: c.ring(p.x + g_ox, p.y + g_oy, p.size * (1.2f - k * 0.8f), 2, p.col, k); break;
            case P_FEATH: { float a = p.rot; c.line(p.x + g_ox, p.y + g_oy, p.x + g_ox + cosf(a) * 6, p.y + g_oy + sinf(a) * 6, p.col, 2.5f); c.pset((int)(p.x + g_ox + cosf(a) * 6), (int)(p.y + g_oy + sinf(a) * 6), 0xff3c2a20u); break; }
        }
    }
}
static void drawShop(Img& c);
static void drawWorld(Img& c) {
    c.clip(PF_X, PF_Y, PF_W, PF_H); c.rect(PF_X, PF_Y, PF_W, PF_H, C_FIELD);
    g_ox = g.shake > 0.5f ? (int)g_rng.r(-g.shake, g.shake) : 0; g_oy = g.shake > 0.5f ? (int)g_rng.r(-g.shake, g.shake) : 0;
    for (auto& p : g.pk) if (p.kind != PK_COIN) drawPickup(c, p);
    for (auto& e : g.en) if (e.type == E_BLIMP || e.type == E_MOTHER || e.type == E_KING) drawEnemy(c, e);
    for (auto& e : g.en) if (!(e.type == E_BLIMP || e.type == E_MOTHER || e.type == E_KING)) drawEnemy(c, e);
    // the audit beam
    const Enemy* king = 0; for (auto& e : g.en) if (e.type == E_KING) king = &e;
    if (g.beamWarn > 0 && ((int)(g.t * 12) & 1)) { int y = (int)g.beamY + g_oy; for (int x = PF_X; x < PF_R; x += 16) { c.rect(x, y - 15, 9, 2, 0xffff2020u); c.rect(x, y + 14, 9, 2, 0xffff2020u); } textOut(c, PF_X + 300, y - 5, "!! AUDIT !!", 0xffff4040u); }
    if (g.beamT > 0) { int x1 = king ? (int)(king->x - 60) : (int)PF_R; int y = (int)g.beamY + g_oy; c.rectA(PF_X, y - 16, x1 - PF_X, 32, 0xffff3030u, 0.5f); c.rect(PF_X, y - 10, x1 - PF_X, 20, 0xffff6060u); c.rect(PF_X, y - 4, x1 - PF_X, 8, WHITE); }
    for (auto& s : g.es) {
        float x = s.x + g_ox, y = s.y + g_oy;
        switch (s.kind) {
            case 0: c.disc(x, y, 3.5f, BLACK); c.disc(x, y, 2.5f, 0xff505050u); c.pset((int)x - 1, (int)y - 1, WHITE); break;
            case 1: c.line(x, y, x - s.vx * 0.04f, y - s.vy * 0.04f, 0xff30ff30u, 3); c.line(x, y, x - s.vx * 0.04f, y - s.vy * 0.04f, 0xffd0ffd0u); break;
            case 2: c.blitRot(g_spr[SP_FORM].f[0], x, y, s.rot); break;
            case 3: c.disc(x, y, 7, BLACK); c.disc(x, y, 6, 0xff303030u); c.disc(x - 2, y - 2, 1.6f, 0xffa0a0a0u); break;
            case 4: c.oEllipse(x, y + 1, 7, 4, 0xffaa5500u); c.ellipse(x, y - 1, 6, 3, 0xffffee99u); c.rect((int)x - 1, (int)y - 3, 2, 2, 0xffff2222u); break;   // cream pie
            case 6: { float a = s.rot, cx2 = cosf(a) * 9, sy2 = sinf(a) * 9; c.line(x - cx2, y - sy2, x + cx2, y + sy2, BLACK, 5); c.line(x - cx2, y - sy2, x + cx2, y + sy2, 0xffaa5500u, 3);
                      for (int i = -1; i <= 1; i++) c.pset((int)(x + cosf(a) * i * 5), (int)(y + sinf(a) * i * 5) - 1, 0xffffee99u); break; }   // spinning baguette
            case 7: { float a = s.rot, cx2 = cosf(a) * 5, sy2 = sinf(a) * 5; c.line(x - cx2, y - sy2, x + cx2, y + sy2, BLACK, 5); c.line(x - cx2 * 0.6f, y - sy2 * 0.6f, x + cx2 * 0.6f, y + sy2 * 0.6f, 0xff555555u, 2);
                      c.pset((int)(x + cx2 * 0.6f), (int)(y + sy2 * 0.6f), 0xffaa0000u); break; }   // tumbling tv remote
            case 8: { float a = s.rot, cx2 = cosf(a) * 8, sy2 = sinf(a) * 8; c.line(x - cx2, y - sy2, x + cx2, y + sy2, BLACK, 6); c.line(x - cx2 * 0.7f, y - sy2 * 0.7f, x + cx2 * 0.7f, y + sy2 * 0.7f, 0xffffee99u, 4);
                      c.disc(x - cx2, y - sy2, 2, 0xffaa5500u); c.disc(x + cx2, y + sy2, 2, 0xffaa5500u); break; }   // rolling pin, end over end
            case 9: { float a = s.rot, cx2 = cosf(a) * 6, sy2 = sinf(a) * 6; c.line(x, y, x + cx2, y + sy2, BLACK, 3); c.line(x, y, x + cx2, y + sy2, 0xffffee99u, 1.5f); c.disc(x - cx2 * 0.3f, y - sy2 * 0.3f, 4.5f, BLACK); c.disc(x - cx2 * 0.3f, y - sy2 * 0.3f, 3.5f, 0xffaa5500u); break; }   // drumstick
            case 10: c.rect((int)x - 3, (int)y - 3, 7, 7, BLACK); c.rect((int)x - 2, (int)y - 2, 5, 5, 0xff33ffffu); c.pset((int)x - 1, (int)y - 1, WHITE); break;   // ice cube / water
            case 17: c.line(x, y, x - s.vx * 0.03f, y - s.vy * 0.03f, 0xffaaaaaau, 2); c.disc(x, y, 4, BLACK); c.disc(x, y, 3, WHITE); c.pset((int)x, (int)y - 1, 0xffaa0000u); break;   // fastball
            case 18: c.disc(x, y, 5, BLACK); c.disc(x, y, 4, 0xffaa0000u); c.line(x, y - 4, x + 1, y - 7, 0xff550000u); c.pset((int)x - 1, (int)y - 2, WHITE); break;   // hot apple
            case 19: { c.disc(x, y, 7, BLACK); c.disc(x, y, 4, 0xff555555u); c.disc(x, y, 2, 0xffaaaaaau); float a = s.rot; c.pset((int)(x + cosf(a) * 6), (int)(y + sinf(a) * 6), 0xff555555u); break; }   // spare tire
            case 30: c.disc(x, y, 6, 0xffaa0000u); c.disc(x, y, 4, 0xffff7722u); c.disc(x, y, 2, 0xffffff44u); c.line(x, y, x - s.vx * 0.04f, y - s.vy * 0.04f, 0xffff7722u, 3); break;   // fireball
            case 31: c.disc(x, y, 3, BLACK); c.disc(x, y, 2.5f, WHITE); c.pset((int)x + 1, (int)y, 0xffffff44u); break;   // popcorn
            case 32: c.disc(x - 2, y + 3, 3, BLACK); c.line(x + 1, y + 3, x + 1, y - 6, BLACK, 2); c.line(x + 1, y - 6, x + 5, y - 3, BLACK, 2); break;   // musical note
            case 33: c.rect((int)x - 6, (int)y - 4, 13, 9, BLACK); c.rect((int)x - 5, (int)y - 3, 11, 7, WHITE); c.line(x - 5, y - 3, x, y + 1, 0xff555555u); c.line(x + 5, y - 3, x, y + 1, 0xff555555u); break;   // junk mail
            case 34: c.disc(x, y, 6, BLACK); c.disc(x, y, 5, 0xffffbb22u); c.disc(x, y - 1, 4, 0xffff7722u); c.disc(x, y, 1.5f, C_FIELD); break;   // donut
            case 35: { c.rect((int)x - 5, (int)y - 5, 11, 11, BLACK); c.rect((int)x - 4, (int)y - 4, 9, 9, 0xffaa5500u); c.rect((int)x - 3, (int)y - 3, 7, 7, 0xffffbb22u); break; }   // toast
            case 36: c.disc(x, y, 7, BLACK); c.disc(x, y, 6, 0xff555555u); c.pset((int)x - 2, (int)y - 2, 0xffaaaaaau); c.pset((int)x + 2, (int)y + 1, 0xffaaaaaau); break;   // boulder
            case 37: c.disc(x, y, 4, BLACK); c.disc(x, y, 3, 0xffaa0000u); break;   // ketchup
            case 38: { for (int i = 0; i < 3; i++) c.line(x - 3 + i * 3, y + 2, x - 2 + i * 3, y - 3, 0xff33ff22u); break; }   // grass clippings
            case 39: { float a = atan2f(s.vy, s.vx); c.line(x - cosf(a) * 5, y - sinf(a) * 5, x + cosf(a) * 5, y + sinf(a) * 5, WHITE, 1); c.pset((int)(x + cosf(a) * 5), (int)(y + sinf(a) * 5), BLACK); break; }   // needle
            case 40: c.disc(x, y, 4, BLACK); c.disc(x, y, 3, 0xff33ff22u); c.pset((int)x - 1, (int)y - 1, WHITE); break;   // venom
            case 41: c.disc(x, y, 7, 0xff005500u); c.disc(x - 2, y - 2, 4, 0xff33ff22u); c.disc(x + 3, y + 1, 3, 0xff33ff22u); break;   // stink cloud
            case 42: c.rect((int)x - 7, (int)y - 5, 15, 11, BLACK); c.rect((int)x - 6, (int)y - 4, 13, 9, 0xffffbb22u); c.line(x - 6, y, x + 6, y, 0xffaa0000u); break;   // hay bale
            case 45: { float a = s.rot, cx2 = cosf(a) * 7, sy2 = sinf(a) * 7; c.line(x - cx2, y - sy2, x + cx2, y + sy2, BLACK, 3); c.line(x - cx2, y - sy2, x + cx2, y + sy2, 0xffaa5500u, 1); c.disc(x + cx2, y + sy2, 4, BLACK); c.disc(x + cx2, y + sy2, 3, 0xffaa0000u); break; }   // plunger
            case 46: c.disc(x, y, 6, BLACK); c.disc(x, y, 5, 0xffff7722u); c.line(x - 5, y, x + 5, y, BLACK); c.line(x, y - 5, x, y + 5, BLACK); break;   // basketball
            case 47: c.disc(x, y, 4, BLACK); c.disc(x, y - 0.5f, 3, WHITE); break;   // egg
            case 43: c.disc(x, y, 3, BLACK); c.pset((int)x, (int)y - 1, WHITE); break;   // seed
            case 44: c.disc(x, y, 5, BLACK); c.disc(x, y, 4, 0xffffbb22u); c.pset((int)x - 1, (int)y - 2, 0xffffff44u); break;   // grease glob
            case 29: { float a = atan2f(s.vy, s.vx); c.line(x, y, x - cosf(a) * 9, y - sinf(a) * 9, 0xffaaaaaau); c.oEllipse(x, y, 4, 3, 0xffffbb22u); c.pset((int)x - 2, (int)y - 1, BLACK); c.pset((int)x + 3, (int)y + 2, 0xffaa0000u); break; }   // fishing lure, line trailing
            case 25: { float a = s.rot, cx2 = cosf(a) * 7, sy2 = sinf(a) * 3; c.line(x - cx2, y - sy2, x + cx2, y + sy2, BLACK, 6); c.line(x - cx2, y - sy2, x + cx2, y + sy2, 0xff550000u, 4); c.pset((int)(x + cx2), (int)(y + sy2), WHITE); break; }   // rack of ribs
            case 26: c.disc(x, y, 5, 0xffff7722u); c.disc(x, y, 3, 0xffffff44u); c.line(x, y, x - s.vx * 0.03f, y - s.vy * 0.03f, 0xffff7722u, 2); break;   // flaming marshmallow
            case 27: c.disc(x, y, 5, BLACK); c.disc(x, y, 4, 0xff550000u); c.pset((int)x - 1, (int)y - 2, 0xffaa0000u); break;   // grape jelly glob
            case 28: c.disc(x, y, 3, WHITE); c.pset((int)x + 1, (int)y + 1, 0xffaaaaaau); break;   // ranch
            case 20: c.rect((int)x - 6, (int)y - 6, 13, 13, BLACK); c.rect((int)x - 5, (int)y - 5, 11, 11, 0xffaa5500u); c.line(x - 5, y - 5, x + 5, y + 5, 0xff550000u); c.line(x - 5, y + 5, x + 5, y - 5, 0xff550000u); break;   // supply crate
            case 21: c.oEllipse(x, y, 3, 6, 0xff555555u); c.rect((int)x - 3, (int)y - 8, 7, 2, BLACK); break;   // falling bomb
            case 22: { float a = atan2f(s.vy, s.vx), cx2 = cosf(a) * 7, sy2 = sinf(a) * 7; c.line(x - cx2, y - sy2, x + cx2, y + sy2, BLACK, 4); c.line(x - cx2, y - sy2, x + cx2, y + sy2, WHITE, 2); c.disc(x - cx2, y - sy2, 2, 0xffff7722u); break; }   // heat-seeker
            case 23: { c.disc(x, y, 6, BLACK); c.disc(x, y, 5, WHITE); c.disc(x, y, 2, 0xffaaaaaau); float a = s.rot; c.line(x + cosf(a) * 5, y + sinf(a) * 5, x + cosf(a) * 10, y + sinf(a) * 10, WHITE, 2); break; }   // bulk toilet paper, unrolling
            case 24: c.rect((int)x - 4, (int)y - 4, 9, 9, BLACK); c.rect((int)x - 3, (int)y - 3, 7, 7, 0xffffbb22u); c.pset((int)x - 1, (int)y - 1, 0xffaa5500u); c.pset((int)x + 1, (int)y + 1, 0xffaa5500u); c.pset((int)x + 1, (int)y - 1, 0xffaa5500u); c.pset((int)x - 1, (int)y + 1, 0xffaa5500u); break;   // waffle fry
            case 12: c.disc(x, y, 5, BLACK); c.disc(x, y, 4, WHITE); c.pset((int)x + 1, (int)y + 1, 0xffaaaaaau); break;   // snowball
            case 13: c.disc(x, y, 3.5f, BLACK); c.disc(x, y, 2.5f, 0xffaa5500u); c.pset((int)x - 1, (int)y - 1, 0xffffbb22u); break;   // penny
            case 14: { float a = s.rot, cx2 = cosf(a) * 7, sy2 = sinf(a) * 7; c.line(x - cx2, y - sy2, x + cx2, y + sy2, BLACK, 4); c.line(x - cx2, y - sy2, x + cx2, y + sy2, 0xffaa5500u, 2);
                       c.disc(x + cx2, y + sy2, 4, BLACK); c.disc(x + cx2, y + sy2, 3, 0xffaaaaaau); break; }   // hatchet, end over end
            case 15: starPoly(c, x, y, 7, 3, BLACK, s.rot); starPoly(c, x, y, 5, 2, WHITE, s.rot); break;   // star
            case 16: { static const u32 OC[4] = { 0xffaa0000u, 0xff5555ffu, 0xffffbb22u, 0xff33ff22u }; c.disc(x, y, 5, BLACK); c.disc(x, y, 4, OC[((int)(s.x * 0.1f) + (int)(s.vy)) & 3]); c.rect((int)x - 1, (int)y - 6, 3, 2, 0xffaaaaaau); c.pset((int)x - 1, (int)y - 1, WHITE); break; }   // ornament
            case 11: { float a = s.rot; c.ring(x, y, 5, 2, BLACK); c.ring(x, y, 4, 1, 0xffaaaaaau); c.rect((int)(x + cosf(a) * 4) - 2, (int)(y + sinf(a) * 4) - 2, 4, 4, C_FIELD); break; }   // horseshoe
            case 5: { int k = ((int)(s.rot * 2)) & 1; if (k) c.oEllipse(x, y, 5, 2, 0xff005500u); else c.oEllipse(x, y, 2, 5, 0xff005500u); c.pset((int)x, (int)y, 0xff33ff22u); break; }   // tumbling pickle
        }
    }
    for (auto& p : g.pk) if (p.kind == PK_COIN) drawPickup(c, p);
    for (size_t i = 0; i < g.eagles.size(); i++) { const Eagle& e = g.eagles[i]; spr(c, g_spr[SP_EAGLE].f[((int)(g.t * 8 + i)) & 1], e.x, e.y); }
    if (g.state != Game::ST_TITLE) drawPlayer(c);
    for (auto& b : g.bl) {
        float x = b.x + g_ox, y = b.y + g_oy, sp = sqrtf(b.vx * b.vx + b.vy * b.vy) + 0.01f, ux = b.vx / sp, uy = b.vy / sp;
        switch (b.kind) {
            case 0: c.line(x - ux * 12, y - uy * 12, x, y, 0xffffc020u, 2); c.line(x - ux * 3, y - uy * 3, x, y, WHITE, 2); break;
            case 1: { static const u32 C[4] = { 0xffff3030u, WHITE, 0xff4070ffu, 0xffffe040u }; u32 col = C[((int)(g.t * 20) + (int)b.y) & 3]; c.line(x - ux * 10, y - uy * 10, x, y, col, 3); c.disc(x, y, 2, WHITE); break; }
            case 2: c.blitRot(g_spr[SP_ROCKET].f[0], x, y, -atan2f(b.vy, b.vx)); break;
            case 3: c.line(x - ux * 7, y - uy * 7, x, y, 0xffffffffu, 2); break;
            case 4: c.rect((int)x - 1, (int)y - 1, 3, 3, 0xffffe060u); break;
            case K_SINE: c.disc(x, y, 3.5f, BLACK); c.disc(x, y, 2.5f, b.par ? 0xffff7722u : 0xff33ffffu); c.pset((int)x, (int)y, WHITE); break;
            case K_ZIG: c.line(x - ux * 8, y - uy * 8, x, y, BLACK, 4); c.line(x - ux * 7, y - uy * 7, x, y, 0xffffff44u, 2); break;
            case K_FRIS: { c.ellipse(x, y, 9, 4, BLACK); c.ellipse(x, y, 8, 3, 0xffaa0000u); c.ellipse(x, y, 4, 1.5f, WHITE); float a = b.t * 25; c.pset((int)(x + cosf(a) * 6), (int)(y + sinf(a) * 2), 0xff0000bbu); break; }
            case K_SPIRAL: starPoly(c, x, y, 6, 2.5f, BLACK, b.t * 9); starPoly(c, x, y, 4.5f, 1.8f, ((int)(b.ang * 0) + (int)(b.t * 10)) & 1 ? C_GOLD : WHITE, b.t * 9); break;
            case K_ORBIT: starPoly(c, x, y, 10, 4.5f, C_BLUE, (float)g.t * 6); starPoly(c, x, y, 7, 3, WHITE, (float)g.t * 6); break;
            case K_PIN: c.disc(x, y, 7, BLACK); c.disc(x, y, 6, 0xffaaaaaau); c.disc(x - 2, y - 2, 2, WHITE); break;
            case K_CRACK: c.line(x - 5, y, x + 3, y, BLACK, 5); c.line(x - 4, y, x + 2, y, 0xffaa0000u, 3); if (((int)(b.t * 30)) & 1) c.rect((int)x + 4, (int)y - 3, 2, 2, 0xffffff44u); break;
            case K_DOG: c.line(x - ux * 7, y - uy * 7, x + ux * 7, y + uy * 7, BLACK, 7); c.line(x - ux * 6, y - uy * 6, x + ux * 6, y + uy * 6, 0xffffbb22u, 5); c.line(x - ux * 7, y - uy * 7, x + ux * 7, y + uy * 7, 0xffaa0000u, 2); break;
            case K_SHOT: c.rect((int)x - 1, (int)y - 1, 3, 3, BLACK); c.pset((int)x, (int)y, 0xffaaaaaau); break;
            case K_LASER: c.line(x - ux * 60, y - uy * 60, x, y, 0xffaa0000u, 5); c.line(x - ux * 60, y - uy * 60, x, y, 0xffff7722u, 3); c.line(x - ux * 58, y - uy * 58, x, y, WHITE, 1); break;
            case K_CANDLE: { static const u32 CC[4] = { 0xffff2222u, 0xff33ff22u, 0xff5555ffu, 0xffffff44u }; c.disc(x, y, 5, CC[(int)b.par & 3]); c.disc(x, y, 2.5f, WHITE); break; }
            case K_RAID: c.disc(x, y, 5, BLACK); c.disc(x, y, 4, 0xff555555u); c.line(x - 3, y - 6, x + 3, y - 6, BLACK, 2); c.rect((int)x - 1, (int)y + 3, 2, 2, 0xffaa0000u); break;
        }
    }
    drawParts(c);
    g_ox = g_oy = 0;
    // boss bar
    for (auto& e : g.en) if (e.type == E_MOTHER || e.type == E_KING) {
        const char* nm = e.type == E_KING ? "THE TAXMAN KING" : "THE MOTHERSHIP"; int w = 420, x = CW / 2 - w / 2, y = PF_Y + 8;
        textOut(c, CW / 2 - textW(nm) / 2, y, nm, 0xffffe0e0u); c.rect(x - 2, y + 13, w + 4, 10, BLACK); c.rect(x, y + 15, (int)(w * tmax(0.0f, e.hp / e.maxhp)), 6, 0xffe02020u); break; }
    // combo meter
    if (g.streak >= 3 && g.state == Game::ST_PLAY) { char b[32]; snprintf(b, sizeof b, "%d KILLS", g.streak); textOut(c, (int)PF_R - 12 - textW(b), PF_Y + 8, b, WHITE);
        if (g.streak >= 6) { snprintf(b, sizeof b, "x%.1f CASH", g.comboMul()); textOut(c, (int)PF_R - 12 - textW(b), PF_Y + 22, b, C_GOLD); } c.rect((int)PF_R - 72, PF_Y + 36, (int)(60 * g.streakT / 2.2f), 2, WHITE); }
    // banners
    if (g.bannerT > 0 && g.state == Game::ST_PLAY) { float k = g.bannerT; int y = PF_Y + PF_H / 2 - 70 + (int)(k > 2.3f ? (k - 2.3f) * -200 : 0);
        bigText(c, CW / 2, y, g.banner, WHITE, 4); bigText(c, CW / 2, y + 52, g.banner2, 0xffffe060u, 2, C_RED); }
    if (g.flashT > 0) c.rectA(PF_X, PF_Y, PF_W, PF_H, g.flashCol, tmin(0.8f, g.flashT * 2.5f));
    if (g.state == Game::ST_SHOP) drawShop(c);
    c.noclip();
}

// ---------------------------------------------------------------- shop
static void drawShop(Img& c) {
    c.rectA(PF_X, PF_Y, PF_W, PF_H, BLACK, 0.35f);
    Game::R b = Game::shopBox(); dialogBox(c, b.x, b.y, b.w, b.h, "Freedom Store");
    char t[96], m[32]; fmtMoney(m, sizeof m, g.cash);
    snprintf(t, sizeof t, "Level %d! The fight is on hold. Spend your freedom bucks:", g.level + 1); text(c, b.x + 14, b.y + 30, t, BLACK);
    snprintf(t, sizeof t, "Cash: %s", m); textSh(c, b.x + b.w - 14 - textW(t, 1) - 2, b.y + 30, t, C_MONEY, BLACK, 1, true);
    for (int i = 0; i < 4; i++) {
        Game::R r = Game::shopItem(i); int u = g.shopItems[i]; bool hot = r.in(g_mouseX, g_mouseY);
        if (u == -1) continue;
        if (u == -2) { button(c, r.x, r.y, r.w, r.h, "SOLD - thank you for your patronage", false); continue; }
        int p = g.price(u); bool can = g.cash >= p;
        c.rect(r.x, r.y, r.w, r.h, hot && can ? 0xffd8d8f0u : C_GRAY); c.frame(r.x, r.y, r.w, r.h, BLACK); c.bevel(r.x + 1, r.y + 1, r.w - 2, r.h - 2, true);
        text(c, r.x + 10, r.y + 9, UPS[u].name, BLACK, 1, true); text(c, r.x + 10, r.y + 26, UPS[u].desc, 0xff303030u);
        if (u != U_HEAL) { snprintf(t, sizeof t, "Level %d / %d", g.lv[u], UPS[u].max); text(c, r.x + 10, r.y + 40, t, C_DGRAY); }
        fmtMoney(m, sizeof m, p); textSh(c, r.x + r.w - 12 - textW(m, 2), r.y + 18, m, can ? C_MONEY : 0xffaa0000u, BLACK, 2, true);
    }
    snprintf(t, sizeof t, "Feathers %d/%d   Clip %d   Damage %d   Barrels %d   Eagles %d", g.feathers, g.maxFeathers(), g.magSize(), (int)g.dmg(), 1 + g.lv[U_BARREL], g.lv[U_EAGLE]);
    text(c, b.x + 14, b.y + b.h - 62, t, 0xff303030u);
    Game::R rr = Game::shopReroll(), nx = Game::shopNext(); fmtMoney(m, sizeof m, g.rerollCost); snprintf(t, sizeof t, "Reroll (%s)", m);
    button(c, rr.x, rr.y, rr.w, rr.h, t, g.cash >= g.rerollCost, rr.in(g_mouseX, g_mouseY));
    button(c, nx.x, nx.y, nx.w, nx.h, "Back to it >>", true, nx.in(g_mouseX, g_mouseY), true);
}

// ---------------------------------------------------------------- title & game over overlays
static void drawTitle(Img& c) {
    c.clip(PF_X, PF_Y, PF_W, PF_H);
    float bob = sinf((float)g.t * 2) * 4;
    c.blit(g_cap.full, 70, (int)(PF_Y + 140 + bob));
    int cx = 500; bigText(c, cx, PF_Y + 60, "CASH", 0xff40e040u, 6, BLACK); bigText(c, cx, PF_Y + 140, "& FREEDOM", WHITE, 5, C_RED);
    textOut(c, cx - textW("Starring CAPTAIN MURICA") / 2, PF_Y + 214, "Starring CAPTAIN MURICA", C_GOLD);
    const char* L[] = { "Move the mouse up and down - the Captain follows it exactly.", "Click to shoot. Right click or R to reload.", "Pop balloons, blast the invaders, grab the cash,",
        "shoot the stars for power-ups, buy upgrades between waves.", "22 waves stand between you and freedom." };
    for (int i = 0; i < 5; i++) textOut(c, cx - textW(L[i]) / 2, PF_Y + 250 + i * 16, L[i], WHITE);
    if (fmod(g.t, 1.0) < 0.65) bigText(c, cx, PF_Y + 350, "CLICK TO START", WHITE, 2, C_BLUE);
    char m[32], b[64]; fmtMoney(m, sizeof m, g.hiscore); snprintf(b, sizeof b, "High Score: %s", m); textOut(c, cx - textW(b) / 2, PF_Y + 390, b, 0xffffe060u);
    textOut(c, cx - textW("Press B for the Bestiary") / 2, PF_Y + 412, "Press B for the Bestiary", WHITE);
    c.noclip();
}
static Game::R overButton() { return { CW / 2 - 70, PF_Y + 290, 140, 30 }; }
static void drawOver(Img& c) {
    c.clip(PF_X, PF_Y, PF_W, PF_H); c.rectA(PF_X, PF_Y, PF_W, PF_H, BLACK, tmin(0.4f, g.overT));
    int w = 380, h = 250, x = CW / 2 - w / 2, y = PF_Y + 90; dialogBox(c, x, y, w, h, "Game Over");
    // the Win 3.1 stop sign
    c.oEllipse(x + 40, y + 60, 16, 16, 0xffd00000u); text(c, x + 33, y + 55, "!!", WHITE, 1, true);
    char b[96], m[32]; text(c, x + 70, y + 36, "Captain Murica has fallen.", BLACK, 1, true); text(c, x + 70, y + 50, "He died as he lived: shooting.", BLACK);
    snprintf(b, sizeof b, "Reached wave %d", g.wave); text(c, x + 70, y + 76, b, BLACK);
    fmtMoney(m, sizeof m, g.score); snprintf(b, sizeof b, "Score: %s", m); text(c, x + 70, y + 92, b, BLACK, 1, true);
    snprintf(b, sizeof b, "Kills: %d   Best combo: %d", g.kills, g.bestStreak); text(c, x + 70, y + 108, b, BLACK);
    if (g.newHigh && fmod(g.t, 0.6) < 0.4) text(c, x + 70, y + 130, "NEW HIGH SCORE!", 0xffc00000u, 1, true);
    Game::R r = overButton(); button(c, r.x, r.y, r.w, r.h, "Try Again", g.overT > 1, r.in(g_mouseX, g_mouseY), true);
    c.noclip();
}
