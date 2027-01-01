// inventory.h - the inventory on the screen: what you wear, your bag, and the body you're searching. What the clicks do to the things themselves is in game.h.
#pragma once

struct Inventory {
    static constexpr float CS = 32, PAD = 12, INW = 392, PW = INW + PAD * 2, PH = 508, LW = 320 + PAD * 2, LH = 32 + 128 + PAD;   // a cell, the panels
    Ui u; float W = 0, H = 0, mx = 0, my = 0; bool press = false, rpress = false; float bx = 0, by = 0, lx = 0, ly = 0;   // bx, by: your panel, lx, ly: the body's
    std::string tip[3]; Col tipCol[3]; int tips = 0;

    struct Box { float x, y, w, h; };
    Box place(int i) const {   // where every thing you wear has its place
        static const Box B[EQ_N] = { { 0, 0, 160, 64 }, { 232, 0, 160, 64 }, { 0, 76, 64, 32 }, { 0, 116, 64, 32 }, { 164, 0, 64, 64 }, { 236, 76, 32, 32 }, { 164, 72, 64, 96 }, { 92, 76, 64, 96 }, { 92, 184, 64, 64 }, { 236, 116, 32, 32 }, { 276, 76, 32, 32 }, { 276, 116, 32, 32 }, { 164, 176, 64, 96 }, { 52, 184, 32, 32 }, { 236, 184, 64, 64 } }; Box b = B[i]; b.x += bx + PAD; b.y += by + 26; return b; }
    bool in(float x, float y, float w, float h) const { return mx >= x && my >= y && mx < x + w && my < y + h; }
    void icon(int id, float x, float y, float bright = 1, float a = 1) { const auto& I = ICONS[id]; float w = I.w * CS, h = I.h * CS, z = 8 + a; u.quad(x, y, x + w, y, x + w, y + h, x, y + h, C(I.x, I.y, bright, z), C(I.x + w, I.y, bright, z), C(I.x + w, I.y + h, bright, z), C(I.x, I.y + h, bright, z)); }
    void line(const std::string& s, Col c) { if (tips < 3) { tip[tips] = s; tipCol[tips++] = c; } }
    void about(const Stack& s) {   // what the pointer says about a thing
        const ItemDef& d = ITEM[s.id]; tips = 0; line(s.n > 1 ? fmt("%s x%d", d.name, s.n) : std::string(d.name), WHITE); if (s.locked) line("biometrically locked to its owner", LAMP);
        if (s.gun() && s.mods && !s.locked) line(fmt("with a %s, right click to take it off", ITEM[takesOn(s.id)].name), ASH); if (s.id == I_ACIDSUIT) line(fmt("%d%% left of it", (int)ceilf(s.life * 100)), ASH); if (modOf(s.id)) line(fmt("combine it with a%s %s", s.id == I_PSUPP ? "" : "n", WPN[s.id == I_PSUPP ? W_PISTOL : s.id == I_SSUPP ? W_SMG : W_RIFLE].name), ASH);
        if (s.gun() && WPN[s.id].mag) line(fmt("%d of %d loaded, takes %s", s.mag, WPN[s.id].mag, ITEM[AMMO[s.id]].name), ASH); if (d.heal) line(fmt("heals %d", d.heal), ASH); if (d.armor) line(fmt("%d%% less damage", d.armor), ASH); }
    void panel(float x, float y, float w, float h) {   // a worn steel plate with four screws
        u.rect(x - 2, y - 2, w + 4, h + 4, C(.015f, .015f, .014f)); u.rect(x, y, w, h, C(.125f, .118f, .105f, 5)); u.rect(x, y, w, 1, C(.34f, .32f, .28f)); u.rect(x, y, 1, h, C(.27f, .25f, .22f)); u.rect(x, y + h - 1, w, 1, C(.04f, .037f, .033f)); u.rect(x + w - 1, y, 1, h, C(.05f, .046f, .04f));
        for (int i = 0; i < 4; i++) { float a = i & 1 ? x + w - 9 : x + 4, b = i & 2 ? y + h - 9 : y + 4; u.rect(a, b, 5, 5, C(.03f, .03f, .028f)); u.rect(a + 1, b + 1, 3, 3, C(.36f, .33f, .28f)); u.rect(a + 1, b + 2, 3, 1, C(.10f, .09f, .08f)); } }
    void well(float x, float y, float w, float h) { u.rect(x - 1, y - 1, w + 2, h + 2, C(.030f, .029f, .026f)); u.rect(x - 1, y + h, w + 2, 1, C(.24f, .225f, .195f)); u.rect(x + w, y - 1, 1, h + 2, C(.24f, .225f, .195f)); u.rect(x, y, w, h, C(.072f, .071f, .066f, 3)); }
    void lit(float x, float y, float w, float h, int how) { if (how) u.rect(x, y, w, h, how == 1 ? C(.36f, .35f, .31f, .30f) : how == 2 ? C(.10f, .62f, .16f, .50f) : C(.72f, .08f, .05f, .50f)); }   // 1 under the pointer, 2 can be combined, 3 can't
    void item(const Stack& s, float x, float y, int how) { lit(x, y, s.w() * CS, s.h() * CS, how); icon(s.pic(), x, y); if (s.n > 1) u.textf(x + s.w() * CS - 3, y + s.h() * CS - 11, WHITE, 1, 2, "%d", s.n); if (s.locked) { float a = x + 3, b = y + s.h() * CS - 13; u.rect(a + 2, b, 6, 1, LAMP); u.rect(a + 1, b + 1, 2, 3, LAMP); u.rect(a + 7, b + 1, 2, 3, LAMP); u.rect(a, b + 4, 10, 7, LAMP); u.rect(a + 4, b + 6, 2, 3, C(.15f, .02f, .01f)); } }

    // one of the two grids: draws it, and does what was clicked in it
    void grid(Grid& g, float x, float y, bool body) {
        well(x, y, g.w * CS, g.h * CS); for (int i = 1; i < g.w; i++) u.rect(x + i * CS, y, 1, g.h * CS, C(.022f, .021f, .019f)); for (int i = 1; i < g.h; i++) u.rect(x, y + i * CS, g.w * CS, 1, C(.022f, .021f, .019f));
        Stack& held = G.me.held; const bool over = in(x, y, g.w * CS, g.h * CS); int cx = (int)floorf((mx - x) / CS), cy = (int)floorf((my - y) / CS), hot = over ? g.at(cx, cy) : -1, px = 0, py = 0, un = -2; const bool comb = G.combining && held.id >= 0 && hot >= 0;
        if (over && held.id >= 0 && !comb) { px = (int)clampf(floorf((mx - x) / CS - held.w() * .5f + .5f), 0, (float)g.w - held.w()); py = (int)clampf(floorf((my - y) / CS - held.h() * .5f + .5f), 0, (float)g.h - held.h()); un = g.under(px, py, held.w(), held.h()); lit(x + px * CS, y + py * CS, held.w() * CS, held.h() * CS, un == -2 ? 3 : 1); }
        for (int i = 0; i < (int)g.in.size(); i++) { auto& c = g.in[i]; item(c.s, x + c.x * CS, y + c.y * CS, comb && i == hot ? (canCombine(held, c.s) ? 2 : 3) : held.id < 0 && i == hot ? 1 : 0); }
        if (hot >= 0) about(g.in[hot].s); if (!over) return;
        if (press) { press = false;
            if (held.id < 0 && hot >= 0) { Stack s = g.in[hot].s; if (g_key[VK_SHIFT]) { Grid* to = body ? &G.me.bag : G.looting >= 0 ? &G.A().foes[G.looting].loot : 0; g.in.erase(g.in.begin() + hot); if (to) to->add(s); else G.putOn(s); G.keepIn(g, s); } else { held = s; g.in.erase(g.in.begin() + hot); } G.ui(S_THROW, .2f, 1.5f); }
            else if (comb) G.combineIn(g, hot);
            else if (held.id >= 0 && un == -1) { g.in.push_back({ held, px, py }); held = Stack(); G.ui(S_MAGIN, .2f, 1.6f); }
            else if (held.id >= 0 && un >= 0) { auto& c = g.in[un]; if (c.s.id == held.id && ITEM[held.id].stack > c.s.n) { int k = tmin(held.n, ITEM[held.id].stack - c.s.n); c.s.n += k; held.n -= k; if (!held.n) held = Stack(); } else { Stack s = c.s; g.in.erase(g.in.begin() + un); g.in.push_back({ held, px, py }); held = s; } G.ui(S_MAGIN, .2f, 1.6f); } }
        else if (rpress && hot >= 0 && held.id < 0) { rpress = false; Stack s = g.in[hot].s; if (s.gun()) { G.unload(g.in[hot].s); } else if (ITEM[s.id].heal) { if (G.heal(g.in[hot].s) && g.in[hot].s.id < 0) g.in.erase(g.in.begin() + hot); } else if (ITEM[s.id].worn) { g.in.erase(g.in.begin() + hot); G.putOn(s); G.keepIn(g, s); } } }

    void frame(float) {
        You& me = G.me; const int k = tmax(1, (int)R.scExt.height / 540); F.uiK = k; u.v = &F.ui; W = floorf(R.scExt.width / (float)k); H = floorf(R.scExt.height / (float)k); u.W = (int)W; u.H = (int)H; mx = (float)g_cursor.x / k; my = (float)g_cursor.y / k; press = g_hit[VK_LBUTTON]; rpress = g_hit[VK_RBUTTON]; tips = 0; Stack& held = me.held;
        bx = floorf(W - PW - 14); by = floorf((H - PH) * .5f); lx = tmax(4.0f, floorf(tmin(bx - LW - 10, W * .22f - LW * .5f + 40))); ly = floorf((H - LH) * .5f); const bool body = G.looting >= 0; u.rect(0, 0, W, H, C(0, 0, 0, .28f));        panel(bx, by, PW, PH); { UseFont title(g_dig); u.text(bx + PAD + 4, by + 9, "INVENTORY", BONE, 1); }
        for (int i = 0; i < EQ_N; i++) {
            Box b = place(i); well(b.x, b.y, b.w, b.h); Stack& s = me.gear[i]; const bool over = in(b.x, b.y, b.w, b.h), comb = G.combining && held.id >= 0 && s.id >= 0; int how = !over ? 0 : held.id < 0 ? (s.id >= 0 ? 1 : 0) : comb ? (loads(s, held) || fitsOn(s, held) ? 2 : 3) : fitsPlace(i, held) && !held.locked ? 1 : 3; lit(b.x, b.y, b.w, b.h, how); if (i == me.hand && s.id >= 0) u.frame(b.x, b.y, b.w, b.h, C(.50f, .44f, .30f, .8f));
            if (s.id < 0) { if (i < HANDS_N) u.text(b.x + 4, b.y + 4, EQ_NAME[i], C(.34f, .33f, .30f), 1, false); else u.textf(b.x + b.w * .5f, b.y + b.h * .5f - 4, C(.27f, .26f, .235f), 1, 1, "%s", EQ_NAME[i]); }
            else { icon(s.pic(), floorf(b.x + (b.w - s.w() * CS) * .5f), floorf(b.y + (b.h - s.h() * CS) * .5f)); if (i < HANDS_N) u.text(b.x + 4, b.y + 4, EQ_NAME[i], ASH, 1); if (s.gun() && WPN[s.id].mag) u.textf(b.x + b.w - 3, b.y + b.h - 11, s.mag ? WHITE : LAMP, 1, 2, "%d", s.mag); if (over) about(s); }
            if (over && press) { press = false; if (comb) { if (loads(s, held) || fitsOn(s, held)) G.combine(held, s); else { G.say("those don't go together"); G.ui(S_DRY, .3f); } } else if (held.id < 0 && g_key[VK_SHIFT]) { if (s.id >= 0) { Stack t = s; if (me.bag.add(t)) { G.wear(i, t); } else G.say("no room in the bag"); } } else if (held.id >= 0 || s.id >= 0) { if (held.id >= 0 && !fitsPlace(i, held)) { G.say("that doesn't go there"); G.ui(S_DRY, .3f); } else G.wear(i, held); } }
            if (over && rpress) { rpress = false; if (s.gun() && WPN[s.id].mag) G.unload(s); } }
        { UseFont digits(g_dig); const float x = bx + PAD + 296, y = by + 26 + 156; u.textf(bx + PAD + INW, y - 80, ASH, 1, 2, "health"); u.textf(bx + PAD + INW, y - 67, me.hp > GP.hp * .3f ? WHITE : LAMP, 1, 2, "%d", (int)ceilf(me.hp)); u.textf(bx + PAD + INW, y - 48, ASH, 1, 2, "armor"); u.textf(bx + PAD + INW, y - 35, WHITE, 1, 2, "%d%%", (int)(G.armor() * 100 + .5f)); (void)x; }
        { const float w = 118, h = 20, x = bx + PAD + INW - w, y = by + 26 + 254; const bool on = G.combining, hot = in(x, y, w, h); u.rect(x - 1, y - 1, w + 2, h + 2, C(.02f, .02f, .018f)); u.rect(x, y, w, h, on ? C(.10f, .30f, .11f, 5) : hot ? C(.23f, .215f, .19f, 5) : C(.165f, .155f, .135f, 5)); u.rect(x, on ? y + h - 1 : y, w, 1, on ? C(.25f, .60f, .27f) : C(.40f, .37f, .32f)); u.rect(x + 7, y + 7, 6, 6, on ? PHOS : C(.05f, .05f, .045f)); u.text(x + 20, y + 6, on ? "COMBINE: ON" : "COMBINE: OFF", on ? WHITE : BONE, 1); if (hot && press) { press = false; G.combining = !on; G.ui(S_SCOPE, .25f, 1.3f); } }
        grid(me.bag, bx + PAD + 4, by + PH - PAD - me.bag.h * CS, false);
        if (body) { panel(lx, ly, LW, LH); { UseFont title(g_dig); u.text(lx + PAD + 4, ly + 9, "THE BODY", BONE, 1); } grid(G.A().foes[G.looting].loot, lx + PAD, ly + 28, true); }
        if (press && held.id >= 0 && !in(bx, by, PW, PH) && !(body && in(lx, ly, LW, LH))) { G.say("dropped: %s", ITEM[held.id].name); G.dropHere(held); G.ui(S_THUD, .3f, 1.2f); }
        if (held.id >= 0) { if (G.combining) item(held, floorf(mx + 10), floorf(my + 10), 0); else item(held, floorf(mx - held.w() * CS * .5f), floorf(my - held.h() * CS * .5f), 0);   /* while combining it hangs beside the pointer, so you see what you're pointing at */ if (!G.combining) tips = 0; }
        if (tips) { float w = 0; for (int i = 0; i < tips; i++) w = tmax(w, (float)Ui::width(tip[i].c_str())); w += 12; float h = tips * 14 + 7.0f, x = mx + 14, y = my + 16; if (held.id >= 0) { y = my - h - 12; } if (x + w > W - 4) x = W - 4 - w; if (y + h > H - 4) y = my - h - 6; y = tmax(4.0f, y); u.rect(x - 1, y - 1, w + 2, h + 2, C(.30f, .28f, .24f)); u.rect(x, y, w, h, C(.035f, .035f, .032f)); for (int i = 0; i < tips; i++) u.text(floorf(x + 6), floorf(y + 6 + i * 14), tip[i].c_str(), tipCol[i], 1, false); }
        if (G.msgT > 0) { float w = (float)Ui::width(G.msg), x = floorf(tmin(bx * .5f, W * .5f)), a = tmin(1.0f, G.msgT); u.rect(x - floorf(w * .5f) - 8, H - 50, w + 16, 20, C(0, 0, 0, .6f * a)); u.textf(x, H - 45, fade(strncmp(G.msg, "biometric", 9) ? WHITE : LAMP, a), 1, 1, "%s", G.msg); } }
};
static Inventory INV;
