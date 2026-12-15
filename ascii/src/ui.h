#pragma once
// Immediate-mode UI drawn into the framebuffer. Three columns:
//   left   character, skills, bag / gear / buffs / shop
//   middle sector node map, activity panel, log
//   right  8x8 world map, chat (global / guild / trade)

static void drawEditor(); static void edOpen();   // the world editor (editor.h)
struct Input { int mx = -100, my = -100; bool click = false, rclick = false, ldown = false; int wheel = 0; std::string chars; std::vector<int> keys; bool shift = false; };
static Input g_in;
static std::string g_tip;
// UI icons, mostly from goochie's "1bit 16px icons part-2" sheet (sprites 848+), a few from the items sheet
enum {
    UI_HEART = 920, UI_STAR = 930, UI_COIN = 904, UI_BOLT = 856, UI_BUBBLE = 911, UI_SHIELD = 894, UI_DOT = 896,
    UI_BAG = 1020, UI_GEAR = 860, UI_GLASS = 873, UI_SHOVEL = 1100, UI_AXE = 1122, UI_MAP = 1161, UI_BELL = 874,
    UI_SWORD = 656, UI_POTION = 753, UI_PERSON = 340,
};
static int g_leftTab = 4, g_bagCat = 0, g_bagScroll = 0, g_shopScroll = 0, g_chatScroll = 0, g_logScroll = 0;

static bool hov(int x, int y, int w, int h) { return g_in.mx >= x && g_in.my >= y && g_in.mx < x + w && g_in.my < y + h; }
static bool clickIn(int x, int y, int w, int h) { if (g_in.click && hov(x, y, w, h)) { g_in.click = false; return true; } return false; }
static bool rclickIn(int x, int y, int w, int h) { if (g_in.rclick && hov(x, y, w, h)) { g_in.rclick = false; return true; } return false; }
static int wheelIn(int x, int y, int w, int h) { if (g_in.wheel && hov(x, y, w, h)) { int v = g_in.wheel; g_in.wheel = 0; return v; } return 0; }

static bool btn(int x, int y, int w, int h, const std::string& label, bool en = true, u32 col = 0) {
    if (!col) col = C_TXT;
    bool hv = en && hov(x, y, w, h);
    if (hv) fill(x + 2, y + 2, w - 4, h - 4, dimc(col, .2f));
    u32 fc = !en ? shade(C_FRAME, .7f) : hv ? C_HI : C_FRAME;
    if (!frame9(FR_BUTTON, x, y, w, h, fc)) box(x, y, w, h, fc);
    textC(x + w / 2, y + h / 2 - 5, label, !en ? C_DIM : hv ? C_HI : col);
    return en && clickIn(x, y, w, h);
}
// a bare character button (+ / -): no frame, just the glyph; grey, white on hover, dim when disabled
static bool chBtn(int x, int y, int w, int h, const char* ch, bool en = true) {
    bool hv = en && hov(x, y, w, h);
    textC(x + w / 2, y + h / 2 - 5, ch, !en ? C_DIM : hv ? C_HI : C_GREY);
    return en && clickIn(x, y, w, h);
}
// frame from goochie's sheets, falling back to the plain dashed frame when the box is too small for it
static void pframe(int style, int x, int y, int w, int h, u32 col) { if (!frame9(style, x, y, w, h, col)) frame(x, y, w, h, col); }
// a label set into the top border, with the border cut away behind it
static void borderText(int x, int y, const std::string& s, u32 col) { int tw = textW(s); fill(x - 3, y, tw + 5, 10, C_BG); text(x, y, s, col); }
// the inner edges of a frame style (how thick its border bands are)
struct Inner { int l, t, r, b; };
static Inner frameInner(int style) {
    if (style < 0 || style >= FRAME_N) return { 2, 2, 2, 2 };
    const FrameDef& F = FRAMES[style];
    return { tmax(2, (int)F.bl), tmax(2, (int)F.bt), tmax(2, (int)F.br), tmax(2, (int)F.bb) };
}
// a framed panel; the title (and a right-hand note) get their own header row inside the frame,
// under the top border, with a dotted rule below. Returns the y where content starts.
static int g_panelL = 6, g_panelR = 6;   // inner text margins of the last panel drawn
static const int TITLE_PAD = 4;   // gap between every panel's title and its dotted underline
static int panel(int x, int y, int w, int h, const std::string& title, u32 tc, const std::string& right = "", u32 rc = 0, int style = FR_PANEL) {
    const int pad = TITLE_PAD;
    pframe(style, x, y, w, h, C_FRAME);
    Inner in = frameInner(style);
    g_panelL = in.l + 3; g_panelR = in.r + 3;
    if (title.empty() && right.empty()) return y + in.t + 2;
    int ty = y + in.t + 2;
    // titles are never coloured (goochie): both sides in the plain text colour
    (void)tc; (void)rc;
    if (!title.empty()) text(x + g_panelL, ty, title, C_TXT);
    if (!right.empty()) textR(x + w - g_panelR, ty, right, C_TXT);
    dashH(x + in.l + 1, x + w - in.r - 2, ty + LH + pad, shade(C_FRAME, .7f), 1, 1);
    return ty + LH + 4 + pad;
}
// a bar made of '=' glyphs like a terminal: bright part filled, the rest dim
static void eqBar(int x, int y, int w, float frac, u32 col) {
    int a = g_pf.adv['=' - 32]; if (a <= 0) a = 6;
    int n = tmax(1, w / a), f = tclamp((int)(frac * n + 0.5f), 0, n);
    int xe = text(x, y, std::string(f, '='), col); text(xe, y, std::string(n - f, '='), dimc(col, .3f));
}
static std::string timeStr(double s) {
    if (s < 0) s = 0;
    if (s < 60) return fmt("%.1fs", s);
    int t = (int)s; if (t < 3600) return fmt("%dm %02ds", t / 60, t % 60);
    return fmt("%dh %02dm", t / 3600, t / 60 % 60);
}

// 16px sprite for each item, from goochie's Guignol (0-159) and PCB (160-319) sheets
static int g_tipSpr = -1; static u32 g_tipSprCol = 0;
static int itemSprite(int id) {
    static const struct { const char* n; int s; } T[] = {
        { "rabbit pelt", 59 }, { "game meat", 106 }, { "hide", 59 }, { "antler", 19 }, { "feather", 104 }, { "goat horn", 37 },
        { "bat wing", 130 }, { "chitin", 97 }, { "rat tail", 90 }, { "fang", 134 }, { "thick pelt", 39 }, { "beast heart", 231 },
        { "herb", 100 }, { "wildflower", 103 }, { "wood", 86 }, { "hardwood", 82 }, { "fish", 118 }, { "eel", 90 }, { "reed", 80 },
        { "ore", 44 }, { "silver ore", 46 }, { "glowcap", 116 }, { "crystal", 134 }, { "amber", 105 },
        { "map scrap", 98 }, { "curio", 83 }, { "old coin", 156 }, { "star chart", 237 },
        { "scrap", 23 }, { "cloth", 139 }, { "old tool", 14 }, { "coin pouch", 137 }, { "relic", 144 }, { "gem", 136 },
        // gear and buffs mostly from the items pack's 16px sheet (656+)
        { "sling", 669 }, { "knife", 680 }, { "short bow", 665 }, { "spear", 668 }, { "longbow", 689 }, { "wyrm lance", 688 },
        { "rusty hatchet", 686 }, { "iron hatchet", 685 }, { "pickaxe", 684 }, { "fishing rod", 758 }, { "steel hatchet", 662 },
        { "steel pick", 663 }, { "reel rod", 758 }, { "mithril pick", 757 },
        { "torn sandals", 78 }, { "leather boots", 79 }, { "trail boots", 77 }, { "ranger boots", 58 },
        { "torch", 737 }, { "lantern", 736 }, { "miner lamp", 738 }, { "sack", 741 }, { "satchel", 107 }, { "delver pack", 114 },
        { "rabbit foot", 230 }, { "lucky coin", 156 }, { "star idol", 731 },
        { "hunter's musk", 753 }, { "miner's grit", 95 }, { "trail ration", 155 }, { "magpie draught", 96 }, { "oil flask", 94 },
        { "strong tea", 744 }, { "four-leaf clover", 103 }, { "focus tonic", 753 }, { "elder brew", 740 },
        { "sword", 636 }, { "blade", 637 }, { "falchion", 638 },
        // loot-table materials: most show the creature they come from
        { "tusk", 71 }, { "quill", 69 }, { "shell", 73 }, { "slime gel", 112 }, { "venom sac", 68 }, { "silk", 487 },
        { "fish scale", 530 }, { "ink sac", 532 }, { "claw", 572 }, { "bone", 109 }, { "ectoplasm", 111 }, { "grave dust", 433 },
        { "ogre tooth", 108 }, { "wool", 482 }, { "mane hair", 484 }, { "egg", 750 }, { "bark", 335 }, { "spore", 132 },
        { "wolf pelt", 491 }, { "bear claw", 91 }, { "troll hide", 404 }, { "yeti fur", 403 }, { "serpent scale", 580 },
        { "harpy talon", 323 }, { "brimstone", 732 }, { "wisp light", 435 }, { "eye jelly", 440 }, { "old bandage", 322 },
        { "unicorn horn", 483 }, { "drake scale", 329 }, { "griffin plume", 327 }, { "phoenix ash", 498 }, { "wyrm scale", 501 },
        { "mantis blade", 325 }, { "phylactery", 453 }, { "demon horn", 446 }, { "mimic tongue", 133 }, { "heartwood", 737 },
        { "mammoth tusk", 492 }, { "golem core", 409 }, { "pearl", 896 }, { "kraken beak", 535 }, { "stone eye", 711 }, { "genie lamp", 739 },
    };
    for (auto& t : T) if (IT[id].name == t.n) return t.s;
    return -1;
}
// the big framed 32x32 picture for an item (goochie's items pack), or -1
static int g_tipArt = -1;
static int itemArt(int id) {
    static const struct { const char* n; const char* a; } T[] = {
        { "knife", "dagger" }, { "short bow", "bow" }, { "longbow", "bow" }, { "spear", "spear" }, { "wyrm lance", "spear" },
        { "rusty hatchet", "hatchet" }, { "iron hatchet", "hatchet" }, { "steel hatchet", "hatchet" },
        { "pickaxe", "pickaxe" }, { "steel pick", "pickaxe" }, { "mithril pick", "pickaxe" },
        { "torn sandals", "boots_leather" }, { "leather boots", "boots_leather" }, { "trail boots", "boots_leather" }, { "ranger boots", "boots_plate" },
        { "torch", "candle" }, { "lantern", "candle" }, { "miner lamp", "candle" },
        { "sack", "bag" }, { "satchel", "bag" }, { "delver pack", "bag" },
        { "rabbit foot", "necklace" }, { "lucky coin", "ring" }, { "star idol", "orb" },
        { "hunter's musk", "potion" }, { "miner's grit", "potion" }, { "magpie draught", "potion" }, { "oil flask", "potion" },
        { "focus tonic", "antidote" }, { "strong tea", "chalice" }, { "elder brew", "chalice" }, { "trail ration", "meat" },
        { "game meat", "meat" }, { "map scrap", "map" }, { "star chart", "tome_v2" }, { "curio", "compass" }, { "relic", "crown" },
        { "gem", "orb" }, { "ore", "stone" }, { "silver ore", "stone" }, { "old tool", "shovel" }, { "old coin", "ring" },
        { "goat horn", "skull" }, { "fang", "skull" }, { "scrap", "mallet" }, { "coin pouch", "bag" },
        { "sword", "sword" }, { "blade", "sword" }, { "falchion", "sword_exotic" },
    };
    for (auto& t : T) if (IT[id].name == t.n) return art32Find(t.a);
    return -1;
}
static u32 itemCol(int id);
static std::string itemTip(int id) {
    // item tooltips are text only (no picture); the price is just the amount it sells for
    const ItemDef& d = IT[id]; std::string s = d.name;
    if (d.kind == IK_GEAR) {
        if (d.atk) s += fmt("\n%s, attack %d", SLOT_NAME[d.slot], d.atk);
        else s += fmt("\n%s, tier %d", SLOT_NAME[d.slot], d.tier);
        for (int a = 0; a < ACT_N; a++) if (d.bonus[a]) s += fmt("\n+%d %s", d.bonus[a], ACT_NAME[a]);
        if (d.tag) s += fmt("\ncounts as: %s", TAG_NAME[d.tag]);
        if (d.tag == T_AXE || d.tag == T_PICK || d.tag == T_ROD) s += "\n(gather bonus is full where this tool\n is needed, half elsewhere)";
        s += "\n" + d.desc;
        s += fmt("\n%dg", sellPrice(id));
    } else if (d.kind == IK_BUFF) {
        s += "\n" + d.desc + fmt("\n%dg", sellPrice(id));
    } else {
        s += d.rare ? "\nrare material" : "\nmaterial";
        s += fmt("\n%dg", d.value);
    }
    return s;
}
static u32 itemCol(int id) { const ItemDef& d = IT[id]; return d.kind == IK_GEAR ? C_CYN : d.kind == IK_BUFF ? C_MAG : d.rare ? C_ORG : C_TXT; }

// ---------------- chat (simulated locally for now) ----------------
struct ChatMsg { int ch; std::string who, text; };
static std::vector<ChatMsg> g_chat;
static int g_chatTab = 0, g_unread[4] = { 0, 0, 0, 0 };   // tab 3 is the log
static std::string g_chatIn; static bool g_chatFocus = false;
static double g_nextChat = 0, g_replyAt = 0; static int g_replyCh = 0;
static const char* CH_NAME[3] = { "global", "guild", "trade" };
static const char* NAMES[16] = { "Sarma", "Pierog", "Pita", "Mossbag", "Ketl", "Vrana", "Oxo", "Duna", "Brisk", "Tamsin", "Gorp", "Lune", "Wicker", "Halva", "Nib", "Orzo" };
static const char* GLOBAL_L[] = { "anyone know where {mat} drops?", "finally lv {n}", "{sec} has a den, bring a real weapon", "caves without light are pain",
    "lf guild, on most evenings", "what charm do people run for {act}?", "lol", "the outpost in {sec} sells steel picks", "is {sec} worth it at lv {n}?", "gz",
    "just got a {rare}!!", "afk farming {mat} in {sec}", "how do you find the paths out of a sector", "explore it. the paths show up as you chart it", "tea + clover is so good for long runs" };
static const char* GUILD_L[] = { "gz on the level", "need {mat} x{n} for the guild hall", "who has a spare {gear}?", "o/", "farming {mat} in {sec} if anyone wants to come",
    "guild bank tax is 5% now, blame {name}", "brb", "{name} you still on?", "the den in {sec} is no joke", "anyone done {sec} yet?" };
static const char* TRADE_L[] = { "WTS {gear} {p}g", "WTB {mat} x{n}, {q}g each", "WTS {rare}, pm me", "pc {gear}", "selling {mat} stacks, cheap", "WTB {gear}, paying well", "WTS {mat} x{n} {q}g ea" };

static std::string chatFill(std::string t) {
    int gear = -1, mat = -1;
    auto pickItem = [&](int kind, bool rare) { std::vector<int> c; for (size_t i = 0; i < IT.size(); i++) if (IT[i].kind == kind && (kind != IK_MAT || IT[i].rare == rare) && (kind != IK_GEAR || IT[i].tier > 0)) c.push_back((int)i); return c.empty() ? 0 : c[g_rng.next() % c.size()]; };
    auto rep = [&](const char* tok, const std::string& v) { size_t p; while ((p = t.find(tok)) != std::string::npos) t.replace(p, strlen(tok), v); };
    if (t.find("{gear}") != std::string::npos) { gear = pickItem(IK_GEAR, false); rep("{gear}", IT[gear].name); }
    if (t.find("{mat}") != std::string::npos) { mat = pickItem(IK_MAT, false); rep("{mat}", IT[mat].name); }
    if (t.find("{rare}") != std::string::npos) rep("{rare}", IT[pickItem(IK_MAT, true)].name);
    rep("{sec}", secCode(g_rng.range(0, 7), g_rng.range(0, 7)));
    rep("{n}", fmt("%d", g_rng.range(2, 20)));
    rep("{p}", fmt("%d", gear >= 0 ? IT[gear].value * g_rng.range(60, 90) / 100 : 50));
    rep("{q}", fmt("%d", mat >= 0 ? tmax(1, IT[mat].value * g_rng.range(80, 120) / 100) : 3));
    rep("{act}", ACT_NAME[g_rng.range(0, 3)]);
    rep("{name}", NAMES[g_rng.range(0, 5)]);
    return t;
}
static void chatPost(int ch, const std::string& who, const std::string& text) {
    g_chat.push_back({ ch, who, text }); if (g_chat.size() > 400) g_chat.erase(g_chat.begin());
    if (ch != g_chatTab) g_unread[ch]++;
}
static void chatRandom() {
    float r = g_rng.f(); int ch = r < 0.5f ? 0 : r < 0.75f ? 1 : 2;
    const char* line; const char* who;
    if (ch == 0) { line = GLOBAL_L[g_rng.next() % (sizeof GLOBAL_L / sizeof *GLOBAL_L)]; who = NAMES[g_rng.range(0, 15)]; }
    else if (ch == 1) { line = GUILD_L[g_rng.next() % (sizeof GUILD_L / sizeof *GUILD_L)]; who = NAMES[g_rng.range(0, 5)]; }
    else { line = TRADE_L[g_rng.next() % (sizeof TRADE_L / sizeof *TRADE_L)]; who = NAMES[g_rng.range(0, 15)]; }
    chatPost(ch, who, chatFill(line));
}
static void chatSim() {
    if (g_nextChat == 0) { for (int i = 0; i < 8; i++) chatRandom(); for (int& u : g_unread) u = 0; g_nextChat = g_now + 3; }
    if (g_now >= g_nextChat) { chatRandom(); g_nextChat = g_now + 3 + g_rng.f() * 9; }
    if (g_replyAt > 0 && g_now >= g_replyAt) {
        static const char* RE[] = { "o/ {you}", "hey {you}", "{you} lol", "sure", "nah", "same", "true", "ask in trade" };
        std::string t = RE[g_rng.next() % 8]; size_t p = t.find("{you}"); if (p != std::string::npos) t.replace(p, 5, st.name);
        chatPost(g_replyCh, g_replyCh == 1 ? NAMES[g_rng.range(0, 5)] : NAMES[g_rng.range(0, 15)], t); g_replyAt = 0;
    }
}
static void chatSend() {
    if (g_chatIn.empty()) { g_chatFocus = false; return; }
    if (g_chatTab == 3) g_chatTab = 0;   // typing from the log tab talks in global
    chatPost(g_chatTab, st.name, g_chatIn); g_chatIn.clear(); g_chatScroll = 0;
    if (g_rng.f() < 0.6f) { g_replyAt = g_now + 1.5 + g_rng.f() * 3; g_replyCh = g_chatTab; }
}
// ---------------- trade: the player market (simulated, like the chat) ----------------
// Other players post offers in trade chat: WTS (they sell, you buy) and WTB (they buy, you sell).
// Trades go by mail, so they work anywhere. WTB orders pay more than a shop does; WTS gear can be
// cheaper than the shop and of any tier. Offers come and go every few minutes.
struct Offer { bool wtb; int item, qty, price; std::string who; double until; };
static std::vector<Offer> g_market; static double g_nextOffer = 0; static int g_tradeScroll = 0;
static Offer makeOffer() {
    Offer o{}; o.wtb = g_rng.f() < .45f; o.who = NAMES[g_rng.range(0, 15)];
    std::vector<int> c, mine;
    for (size_t i = 0; i < IT.size(); i++) {
        const ItemDef& d = IT[i]; if (d.value <= 0) continue;
        bool ok = d.kind == IK_MAT || (d.kind == IK_GEAR && d.tier > 0) || (!o.wtb && d.kind == IK_BUFF);
        if (ok) c.push_back((int)i);
        if (o.wtb && d.kind == IK_MAT && st.inv[i] > 0) mine.push_back((int)i);
    }
    // buyers often want what you've been farming
    o.item = !mine.empty() && g_rng.f() < .6f ? mine[g_rng.next() % mine.size()] : c[g_rng.next() % c.size()];
    const ItemDef& d = IT[o.item];
    float m = d.kind == IK_MAT ? (o.wtb ? 1.3f + g_rng.f() * .9f : 1.2f + g_rng.f() * .6f)
            : d.kind == IK_GEAR ? (o.wtb ? .5f + g_rng.f() * .3f : .7f + g_rng.f() * .4f) : .8f + g_rng.f() * .4f;
    o.price = tmax(1, (int)(d.value * m + .5f));
    o.qty = d.kind == IK_GEAR ? 1 : d.kind == IK_BUFF ? g_rng.range(1, 3) : d.rare ? g_rng.range(1, 3) : g_rng.range(2, 12);
    o.until = g_now + 90 + g_rng.f() * 150;
    return o;
}
static std::string offerText(const Offer& o) {
    return fmt("%s %s%s, %dg%s", o.wtb ? "WTB" : "WTS", IT[o.item].name.c_str(), o.qty > 1 ? fmt(" x%d", o.qty).c_str() : "", o.price, o.qty > 1 ? " each" : "");
}
static void marketSim() {
    if (g_nextOffer == 0) { for (int i = 0; i < 9; i++) g_market.push_back(makeOffer()); g_nextOffer = g_now + 8; }
    for (size_t i = 0; i < g_market.size();) if (g_market[i].until < g_now) g_market.erase(g_market.begin() + i); else i++;
    while (g_market.size() < 8) g_market.push_back(makeOffer());   // the market is never empty for long
    if (g_now >= g_nextOffer) {
        if (g_market.size() < 16) { Offer o = makeOffer(); g_market.push_back(o); chatPost(2, o.who, offerText(o)); }
        g_nextOffer = g_now + 10 + g_rng.f() * 20;
    }
}
static void tradeOffer(int idx) {
    Offer& o = g_market[idx]; const std::string& nm = IT[o.item].name;
    if (!o.wtb) {
        int n = tmin(o.qty, st.gold / o.price);
        if (n <= 0) { logLine(C_RED, "not enough gold"); sfx(SFX_ERR); return; }
        st.gold -= n * o.price; st.inv[o.item] += n; o.qty -= n;
        logLine(C_MONEY, fmt("bought %d %s from %s for %dg (by mail)", n, nm.c_str(), o.who.c_str(), n * o.price));
    } else {
        int n = tmin(o.qty, st.inv[o.item]);
        if (n <= 0) { logLine(C_RED, fmt("you have no %s for %s", nm.c_str(), o.who.c_str())); sfx(SFX_ERR); return; }
        st.gold += n * o.price; st.inv[o.item] -= n; o.qty -= n;
        logLine(C_MONEY, fmt("sold %d %s to %s for %dg (by mail)", n, nm.c_str(), o.who.c_str(), n * o.price));
    }
    sfx(SFX_COIN);
    if (g_rng.f() < .5f) { static const char* TY[] = { "ty {you}!", "thx {you}", "ty, pleasure", "got it, ty", "<3" }; std::string t = TY[g_rng.next() % 5]; size_t p = t.find("{you}"); if (p != std::string::npos) t.replace(p, 5, st.name); chatPost(2, o.who, t); }
    if (o.qty <= 0) g_market.erase(g_market.begin() + idx);
}
static u32 nameCol(const std::string& n) {
    if (n == st.name) return C_HI;
    static u32 cols[6]; cols[0] = C_GRN; cols[1] = C_CYN; cols[2] = C_YEL; cols[3] = C_ORG; cols[4] = C_MAG; cols[5] = C_BLU;
    u32 h = 0; for (char c : n) h = h * 31 + (u8)c; return cols[h % 6];
}

// ---------------- actions ----------------
static void toggleRun() {
    if (st.running) { st.running = 0; st.autoEx = 0; g_run.on = false; logLine(C_DIM, "stopped. that run's finds are left behind."); sfx(SFX_CLICK); return; }
    std::string why;
    if (canStartRun(&why)) { startRun(g_now); sfx(SFX_START); }
    else { logLine(C_RED, why); sfx(SFX_ERR); }
}
static void toggleAuto() {
    st.autoEx = !st.autoEx; sfx(SFX_CLICK);
    if (!st.autoEx) { logLine(C_DIM, "auto off. the current run or walk finishes as normal."); return; }
    logLine(C_CYN, "auto on: you chart this sector node by node, fighting and gathering on the way.");
    if (!st.running && !st.traveling) autoStep(g_now);
}
static void addPoint(int a, int d) {
    if (st.running) return;
    if (KD[curNode().kind].rich[a] <= 0 && d > 0) return;
    if (d > 0 && allocSum() >= focusMax()) { sfx(SFX_ERR); return; }
    st.alloc[a] = tmax(0, st.alloc[a] + d); sfx(SFX_CLICK);
}
static void crossExit() {
    const Node& n = curNode(); if (n.kind != NK_EXIT || st.running || st.traveling) return;
    int tx = st.sx + DX[n.exitDir], ty = st.sy + DY[n.exitDir];
    if (tx < 0 || ty < 0 || tx >= WORLD || ty >= WORLD || sector(tx, ty).nn == 0) { logLine(C_DIM, "the path ends here. that land isn't built yet."); sfx(SFX_ERR); return; }
    enterSector(tx, ty, n.exitDir); sfx(SFX_STEP);
}

// a creature's loot table as tooltip lines; eff < 0 shows the base chances, otherwise the chances at that efficiency
static std::string lootText(const LootTable& lt, float eff) {
    std::string t;
    for (auto& l : lt.lines) {
        float c = eff < 0 ? l.pct / 100.f : lootChance(l, eff); int pc = (int)(c * 100 + .5f);
        t += fmt("\n  %3d%% %s%s", tmax(pc, 1), IT[l.item].name.c_str(), IT[l.item].rare ? " (rare)" : "");
    }
    return t;
}

// ---------------- left column ----------------
// a labelled stat bar: 7px tall, filled part bright, rest dim, value text on the right
static void statBar(int x, int y, int w, int icon, const char* lbl, float v, float mx, u32 col, const std::string& val) {
    iconForText(icon, x, y, col);
    text(x + 11, y, lbl, col);
    // room for the longest label, so every bar (and the mulah amount) starts at the same x
    const int LBLW = 11 + tmax(tmax(textW("HEALTH"), textW("MAGIC")), tmax(textW("EXP"), textW("ZAKALI"))) + 6;
    if (mx < 0) { text(x + LBLW, y, val, col); return; }   // no bar (gold): the value sits where the bars start
    int bx = x + LBLW, bw = w - LBLW - textW(val) - 5;
    float t = mx > 0 ? tclamp(v / mx, 0.f, 1.f) : 0;
    // a solid 7px bar, no shadow line under it
    fill(bx, y + 1, bw, 7, shade(col, .25f));
    if (t > 0) fill(bx, y + 1, tmax(1, (int)(bw * t)), 7, col);
    textR(x + w, y, val, C_TXT);
}
// main status window: level, nickname, gold, health, mana, xp
static void drawCharPanel(int x, int y, int w, int h) {
    int cy = panel(x, y, w, h, fmt("lv %d %s", st.level, st.name), C_HI, "", C_YEL, FR_CHAR);
    if (hov(x, y, w, 12)) g_tip = fmt("level %d %s\n%d / %d xp to next level\ngold %d", st.level, st.name, (int)st.xp, (int)charNeed(st.level), st.gold);
    // the character tabs: a vertical list down the left (bag, skills, equip, stats, bestiary)
    const int TW = 78, NT = 7, RS = 11;
    {
        static const char* names[9] = { "bag", "equip", "talents", "shop", "character", "trade", "bestiary", "tools", "skills" };
        static const int ORDER[NT] = { 4, 8, 2, 0, 1, 7, 6 }, TI[9] = { UI_BAG, UI_SWORD, UI_STAR, UI_COIN, UI_PERSON, UI_BELL, UI_GLASS, UI_AXE, UI_SWORD };
        for (int oi = 0; oi < NT; oi++) {
            int i = ORDER[oi], ty = cy - 2 + oi * RS, tx = x + 6;
            bool open = g_leftTab == i, hv = hov(tx - 2, ty - 1, TW - 4, RS);
            // the open tab just has white text: no background, no marker, no highlight colours
            u32 c = open ? C_HI : hv ? C_TXT : C_GREY;
            if (i == 4 && st.statPts > 0 && hv) g_tip = fmt("%d stat points to spend", st.statPts);
            iconForText(TI[i], tx, ty, c); text(tx + 11, ty, names[i], c);
            if (i == 8 && csPoints() > 0 && !open) c = hv ? C_HI : C_YEL;
            if (hv && i == 2) g_tip = "talents: hunt, gather, explore.\nthey level up as you use them";
            if (hv && i == 8) g_tip = fmt("combat skills: your %s skill trees\n%d point%s to spend", CLASS_NAME[st.cls], csPoints(), csPoints() == 1 ? "" : "s");
            if (hv && i == 6) g_tip = "bestiary: every creature you've killed";
            if (hv && i == 7) g_tip = "tools: your hatchet, pickaxe and rod.\npermanent, and upgradable later";
            if (hv && g_tip.empty()) g_tip = std::string(names[i]) + " (tab cycles)";
            if (clickIn(tx - 2, ty - 1, TW - 4, RS)) { g_leftTab = i; sfx(SFX_CLICK); }
        }
        vline(x + TW + 2, cy - 2, cy + NT * RS - 4, shade(C_FRAME, .7f));
    }
    int bx = x + TW + 10, bw = w - TW - 18, by = cy + (NT * RS - 4 * LH) / 2 - 2;
    // LIFE, MANA, FAME bars, then GOLD on the same kind of row without a bar
    statBar(bx, by + 3 * LH, bw, UI_COIN, "ZAKALI", 0, -1, C_MONEY, fmt("%d", st.gold));
    if (hov(bx, by + 3 * LH, bw, LH)) g_tip = fmt("zakali %d\nearned by selling what runs find", st.gold);
    statBar(bx, by, bw, UI_HEART, "HEALTH", st.hp, hpMax(), wounded() ? (fmod(g_now, 1.0) < .5 ? C_RED : C_ORG) : C_RED, fmt("%d/%d", (int)st.hp, (int)hpMax()));
    if (hov(bx, by, bw, LH)) g_tip = fmt("health %d / %d\nhunting wears it down (less with good gear).\nbelow 25%% you're wounded: hunt power halved.\ncomes back over time between runs (never during one),\nfully when you rest in a town.", (int)st.hp, (int)hpMax());
    statBar(bx, by + LH, bw, UI_BOLT, "MAGIC", st.mp, mpMax(), C_BLU, fmt("%d/%d", (int)st.mp, (int)mpMax()));
    if (hov(bx, by + LH, bw, LH)) g_tip = fmt("mana %d / %d\nexploring and scavenging spend 2 per point.\nat 0, explore and scavenge power is halved.\ncomes back over time, fully when you rest in a town.", (int)st.mp, (int)mpMax());
    statBar(bx, by + 2 * LH, bw, UI_STAR, "EXP", st.xp, charNeed(st.level), C_HI, fmt("%d%%", (int)(100 * st.xp / charNeed(st.level))));
    if (hov(bx, by + 2 * LH, bw, LH)) g_tip = fmt("exp %d / %d to level %d\nruns done: %d", (int)st.xp, (int)charNeed(st.level), st.level + 1, st.totalRuns);
}
// stats tab: the stat hexagon, the numbers and active buffs
static void drawStatsTab(int x, int y, int w, int h, int cy) {
    (void)h;
    // ---- stat hexagon (radar chart): str dex agi vit int luk ----
    // solid shape = your stats now, dithered outline = with the points you haven't spent yet on that stat
    const int AX = STAT_N; const char* LBL[AX] = { "STR", "DEX", "AGI", "VIT", "INT", "LUK" };
    u32 LC[AX] = { C_TXT, C_TXT, C_TXT, C_TXT, C_TXT, C_TXT };   // goochie: the stat chart is uncoloured
    float base[AX], pow_[AX];
    for (int s = 0; s < AX; s++) { base[s] = (float)sv(s); pow_[s] = tmin(99.f, base[s] + st.statPts); }
    const float top = 99;   // fixed scale: the outer ring is the max stat (99), the rings are 33 / 66 / 99
    const float cx = (float)x + w / 2, cyc = (float)cy + 80, R = 62;
    float vx[AX], vy[AX];
    for (int i = 0; i < AX; i++) { float an = (-90 + 60 * i) * 3.14159265f / 180; vx[i] = cosf(an); vy[i] = sinf(an); }
    // grid: three rings and the spokes
    // stretched scale so low stats still read: 33 sits at half the radius, 66 halfway between 33 and 99
    auto scaleOf = [&](float v) { v = tclamp(v, 0.f, top); return v <= 33 ? .5f * v / 33 : v <= 66 ? .5f + .25f * (v - 33) / 33 : .75f + .25f * (v - 66) / 33; };
    for (int ring = 1; ring <= 3; ring++) {
        float r = R * scaleOf(33.f * ring);
        for (int i = 0; i < AX; i++) { int j = (i + 1) % AX; line((int)(cx + vx[i] * r), (int)(cyc + vy[i] * r), (int)(cx + vx[j] * r), (int)(cyc + vy[j] * r), ring == 3 ? C_FRAME : shade(C_FRAME, .6f), ring == 3 ? 0 : 2); }
    }
    for (int i = 0; i < AX; i++) line((int)cx, (int)cyc, (int)(cx + vx[i] * R), (int)(cyc + vy[i] * R), shade(C_FRAME, .6f), 2);
    auto shape = [&](const float* v, float* px_, float* py_) { for (int i = 0; i < AX; i++) { float t = tmax(.02f, scaleOf(v[i])); px_[i] = cx + vx[i] * R * t; py_[i] = cyc + vy[i] * R * t; } };
    float ox[AX], oy[AX], ix[AX], iy[AX]; shape(pow_, ox, oy); shape(base, ix, iy);
    if (st.statPts) for (int i = 0; i < AX; i++) { int j = (i + 1) % AX; line((int)ox[i], (int)oy[i], (int)ox[j], (int)oy[j], C_GREY, 2); }
    fillPoly(ix, iy, AX, C_HI, true);   // 1-bit: a checker dither of plain white, no tint
    for (int i = 0; i < AX; i++) { int j = (i + 1) % AX; line((int)ix[i], (int)iy[i], (int)ix[j], (int)iy[j], C_HI, 0); }
    for (int i = 0; i < AX; i++) fill((int)ix[i] - 1, (int)iy[i] - 1, 3, 3, C_HI);
    // axis labels around the hexagon
    for (int i = 0; i < AX; i++) {
        int lx = (int)(cx + vx[i] * (R + 4)), ly = (int)(cyc + vy[i] * (R + 4));
        if (i == 0) textC(lx + 1, ly - 10, LBL[i], LC[i]);
        else if (i == 3) textC(lx + 1, ly - 1, LBL[i], LC[i]);
        else if (i < 3) text(lx, ly - 6, LBL[i], LC[i]);
        else textR(lx, ly - 6, LBL[i], LC[i]);
    }
    if (hov((int)cx - 70, (int)cyc - 70, 140, 140)) {
        std::string t = "stats (rings at 33 / 66 / 99, the max)";
        for (int s = 0; s < AX; s++) t += fmt("\n%s %d", STAT_LONG[s], sv(s));
        if (st.statPts) t += fmt("\n\n%d points to spend", st.statPts);
        g_tip = t;
    }
    // ---- the six stats with + buttons, then what they add up to ----
    int ry = cy + 162;
    text(x + 8, ry, "stat points", C_TXT); textR(x + w - 8, ry, fmt("%d to spend", st.statPts), st.statPts ? C_HI : C_GREY); ry += LH + 3;
    static const char* EFF[STAT_N] = { "melee atk", "hit, ranged atk", "flee, attack speed", "health, soft def", "matk, mana, mdef", "crit, perfect dodge" };
    for (int s = 0; s < STAT_N; s++) {
        bool hv = hov(x + 2, ry - 2, w - 4, LH + 3);
        if (hv) fill(x + 2, ry - 2, w - 4, LH + 3, C_HOV);
        text(x + 8, ry, LBL[s], LC[s]); textR(x + 52, ry, fmt("%d", sv(s)), C_HI);
        text(x + 62, ry, EFF[s], C_GREY);
        if (st.statPts > 0 && chBtn(x + w - 24, ry - 2, 16, LH + 1, "+")) { raiseStat(s); sfx(SFX_CLICK); }
        if (hv) {
            static const char* WHY[STAT_N] = {
                "melee atk +1 a point (ranged: +1 per 5)\nmelee bonus floor(str/10)^2: 25 at 50, 81 at 90\n(the bonus only grows at every 10)",
                "hit +1 a point (80 + hit - flee to land a blow)\nranged atk +1 a point (melee: +1 per 5)\nsteadier weapon damage, a little attack speed",
                "flee +1 a point (foes need 80 + hit - flee)\nattack speed (aspd) +0.4 a point",
                "max health +1%% a point, faster health regen\nsoft def: about half your vit off every hit",
                "matk: int + floor(int/7)^2 to int + floor(int/5)^2\nmax mana +1%% a point, faster mana regen\nsoft mdef +1 a point",
                "crit +1 per 3 (crits always land and ignore def)\natk +1 per 3, flee +1 per 10\nperfect dodge +1%% per 10" };
            g_tip = fmt("%s %d\n", STAT_LONG[s], sv(s)) + fmt(WHY[s]) + (st.statPts ? "\n\nclick + to raise it" : "\n\nlevel up for more points");
        }
        ry += LH + 3;
    }
    ry += 2; dashH(x + 4, x + w - 5, ry, C_FRAME); ry += 6;
    auto row = [&](const char* k, const std::string& v, u32 vc) { text(x + 8, ry, k, C_GREY); textR(x + w - 8, ry, v, vc); ry += LH + 1; };
    auto row2 = [&](const char* k, const std::string& v, const char* k2, const std::string& v2) {
        text(x + 8, ry, k, C_GREY); textR(x + w / 2 - 8, ry, v, C_TXT); text(x + w / 2 + 8, ry, k2, C_GREY); textR(x + w - 8, ry, v2, C_TXT); ry += LH + 1; };
    row("health / magic", fmt("%d/%d  %d/%d", (int)st.hp, (int)hpMax(), (int)st.mp, (int)mpMax()), C_TXT);
    // the secondary stats, classic style: hover a pair for how it's worked out
    auto tipRow = [&](const std::string& t) { if (hov(x + 2, ry - LH - 2, w - 4, LH + 1)) g_tip = t; };
    row2("atk", fmt("%d + %d", statusAtk() + strBonus(), weaponAtk()), "matk", fmt("%d~%d", matkMin(), matkMax()));
    tipRow(fmt("atk: %d status + %d str bonus + %d weapon\n%s, %s\nstatus = level/4 + %s + luk/3\nweapon = its own atk + hunt skill + power buffs\nmatk %d~%d (no spells yet)",
        statusAtk(), strBonus(), weaponAtk(), WT_NAME[weaponType()], rangedWeapon() ? "ranged: dex leads" : "melee: str leads", rangedWeapon() ? "str/5 + dex" : "str + dex/5", matkMin(), matkMax()));
    row2("hit", fmt("%d", hitStat()), "flee", fmt("%d + %d", fleeStat(), (int)lroundf(perfectDodge() * 100)));
    tipRow(fmt("hit = level + dex = %d\nflee = level + agi + luk/10 = %d\nperfect dodge %d%% (luk), on top of flee\nchance to land a blow: 80 + hit - flee, 5%% to 95%%", hitStat(), fleeStat(), (int)lroundf(perfectDodge() * 100)));
    row2("crit", fmt("%d", critStat()), "aspd", fmt("%d (%.1f/s)", aspdStat(), attacksPerSec()));
    tipRow(fmt("crit %d%% (luk/3): always lands, ignores def\naspd %d: %.2f attacks a second (50 / (200 - aspd), cap 190)", critStat(), aspdStat(), attacksPerSec()));
    row2("def", fmt("%d + %d", playerHardDef(), softDefMin()), "mdef", fmt("0 + %d", softMdef()));
    tipRow(fmt("hard def %d: %d%% off every hit (worn gear)\nsoft def %d~%d (vit): taken off after that\nmdef 0 + %d (int), for when magic hits you", playerHardDef(), playerHardDef(), softDefMin(), softDefMax(), softMdef()));
    ry += 4; dashH(x + 4, x + w - 5, ry, C_FRAME); ry += 6;
    text(x + 8, ry, fmt("active buffs (%d/4)", st.nbuff), C_TXT); ry += LH + 2;
    if (!st.nbuff) { text(x + 8, ry, "none. use consumables from the bag", C_GREY); ry += LH; }
    for (int i = 0; i < st.nbuff; i++) {
        const ItemDef& d = IT[st.buffs[i].item];
        int spr = itemSprite(st.buffs[i].item); if (spr >= 0) sprite(spr, x + 8, ry - 2, C_HI, true);
        text(x + 20, ry, d.name, C_HI); textR(x + w - 8, ry, fmt("%d run%s", st.buffs[i].runs, st.buffs[i].runs > 1 ? "s" : ""), C_TXT); ry += LH;
        text(x + 20, ry, fitText(d.desc, w - 28), C_GREY); ry += LH + 3;
    }
}
// skills tab: your class's 5 combat skill trees, diablo 2 style (points from levels, rows that open with
// level, lines from each skill to the ones it opens)
static int g_csTree = 0;
static void drawCombatSkillsTab(int x, int y, int w, int h, int cy) {
    int ry = cy, pts = csPoints();
    text(x + 8, ry, CLASS_NAME[st.cls], C_HI);
    textR(x + w - 8, ry, fmt("%d point%s to spend", pts, pts == 1 ? "" : "s"), pts ? C_YEL : C_GREY);
    if (hov(x + w - 120, ry - 1, 112, LH)) g_tip = "one skill point every character level";
    ry += LH + 6;
    // the tree tabs
    {
        int tw = (w - 16) / CS_TREES;
        for (int t = 0; t < CS_TREES; t++) {
            int tx = x + 8 + t * tw; bool open = g_csTree == t, hv = hov(tx, ry - 2, tw - 2, LH + 4);
            if (open) box(tx, ry - 2, tw - 2, LH + 4, C_FRAME);
            textC(tx + tw / 2 - 1, ry, CTREES[st.cls][t].name, open ? C_HI : hv ? C_TXT : C_GREY);
            int sp = csTreeSpent(t);
            if (hv) g_tip = fmt("%s tree\n%d point%s in it", CTREES[st.cls][t].name, sp, sp == 1 ? "" : "s");
            if (clickIn(tx, ry - 2, tw - 2, LH + 4)) { g_csTree = t; sfx(SFX_CLICK); }
        }
        ry += LH + 10;
    }
    const CTree& T = CTREES[st.cls][g_csTree];
    int gx = x + 34, gw = w - 42, colW = gw / 3, top = ry, rowH = tmin(78, (y + h - 40 - top) / CS_ROWS);
    const int BS = 30;
    auto cell = [&](const CSkill& k, int& bx, int& by) { bx = gx + k.col * colW + colW / 2 - BS / 2; by = top + k.row * rowH; };
    // the rows, labelled with the character level that opens them
    for (int r = 0; r < CS_ROWS; r++) {
        int yy = top + r * rowH + BS / 2 - 4;
        text(x + 8, yy, fmt("%d", CS_ROW_LV[r]), st.level >= CS_ROW_LV[r] ? C_GREY : C_DIM);
        if (hov(x + 4, yy - 2, 24, LH)) g_tip = fmt("this row opens at character level %d", CS_ROW_LV[r]);
    }
    // lines from each skill to the ones it opens (lit once the earlier skill has a point)
    for (int i = 0; i < T.n; i++) for (int p : T.s[i].pre) {
        if (p < 0) continue;
        int ax, ay, bx, by; cell(T.s[p], ax, ay); cell(T.s[i], bx, by);
        line(ax + BS / 2, ay + BS + LH + 3, bx + BS / 2, by - 1, st.cskill[g_csTree][p] ? C_TXT : shade(C_FRAME, .7f), 0);   // from under the name
    }
    // the skills
    for (int i = 0; i < T.n; i++) {
        const CSkill& k = T.s[i]; int bx, by; cell(k, bx, by);
        int rank = st.cskill[g_csTree][i]; std::string why = csBlock(g_csTree, i);
        bool can = why.empty(), open = st.level >= CS_ROW_LV[k.row] && (why.empty() || why == "maxed" || why == "no skill points left");
        bool hv = hov(bx, by, BS, BS + LH + 2);
        u32 c = rank ? C_HI : open ? C_TXT : C_DIM;
        fill(bx, by, BS, BS, C_BG);
        box(bx, by, BS, BS, hv ? C_HI : rank ? C_YEL : can ? C_TXT : shade(C_FRAME, .8f));
        if (!k.active) box(bx + 2, by + 2, BS - 4, BS - 4, shade(C_FRAME, .6f));   // passives get a double frame
        sprite(k.active ? UI_SWORD : UI_STAR, bx + BS / 2 - 8, by + BS / 2 - 8, c);
        if (rank) { std::string r = fmt("%d", rank); fill(bx + BS - textW(r) - 3, by + BS - 9, textW(r) + 3, 9, C_BG); textR(bx + BS - 1, by + BS - 9, r, C_YEL); }
        textC(bx + BS / 2, by + BS + 2, fitText(k.name, colW - 2), c);
        if (hv) {
            std::string t = fmt("%s\n%s skill, rank %d / %d\nopens at character level %d", k.name, k.active ? "active" : "passive", rank, CS_MAX_RANK, CS_ROW_LV[k.row]);
            std::string pre; for (int p : k.pre) if (p >= 0) pre += (pre.empty() ? "" : ", ") + std::string(T.s[p].name);
            if (!pre.empty()) t += "\nneeds: " + pre;
            t += fmt("\n\n%s\n(placeholder: no effect yet)", k.desc);
            t += can ? "\n\nclick to learn a rank" : "\n\n" + why;
            if (csCanRefund(g_csTree, i)) t += "\nright-click to take a point back";
            g_tip = t;
        }
        if (clickIn(bx, by, BS, BS + LH + 2)) { if (can) { st.cskill[g_csTree][i]++; sfx(SFX_CLICK); saveGame(); } else sfx(SFX_ERR); }
        if (rclickIn(bx, by, BS, BS + LH + 2) && csCanRefund(g_csTree, i)) { st.cskill[g_csTree][i]--; sfx(SFX_CLICK); saveGame(); }
    }
    text(x + 8, y + h - 22, "click: learn   right-click: take back", C_GREY);
}

// talents tab: one bar per activity skill (these level up on their own)
static void drawSkillsTab(int x, int y, int w, int h, int cy) {
    (void)y; (void)h;
    int ry = cy;
    text(x + 8, ry, "talents level up as you use them, up to 99.", C_GREY); ry += LH;
    text(x + 8, ry, "only their milestones pay off.", C_GREY); ry += LH + 6;
    for (int a = 0; a < ACT_N; a++) {
        if (a == SCAV) continue;   // scavenge is gone
        const Skill& s = st.skill[a];
        text(x + 8, ry, ACT_NAME[a], C_HI); textR(x + w - 8, ry, fmt("%d / %d", s.level, TALENT_MAX), C_HI);
        int bx = x + 72, bw = w - 72 - 58; float t = s.level >= TALENT_MAX ? 1.f : tclamp(s.xp / skillNeed(s.level), 0.f, 1.f);
        box(bx, ry + 3, bw, 5, C_GREY); if (t > 0) fill(bx + 1, ry + 4, tmax(1, (int)((bw - 2) * t)), 3, C_HI);
        if (hov(x + 1, ry, w - 2, LH + 2)) {   // what the talent does lives in the hover, not the list
            static const char* WHAT[ACT_N] = { "fights what lives at a place; more hunt = harder hits", "works spots for wood, ore, fish", "charts nodes, reveals paths", "digs piles for odds and ends" };
            EffInfo e = effOf(a, curNode());
            g_tip = fmt("%s talent %d\n%s\n%d / %d xp to next level\npower %d (from its milestones)\npower here: %d talent + %d gear + %d buffs", ACT_NAME[a], s.level, WHAT[a], (int)s.xp, (int)skillNeed(s.level), talentPower(a), e.skill, e.gear, e.buff);
            if (KD[curNode().kind].rich[a] > 0) g_tip += fmt("\nefficiency here: %d%%", (int)(e.eff * 100));
        }
        ry += LH + 4;
        // the road from 1 to 99: short ticks are power bumps, tall ones unlocks; lit once reached
        int tx = x + 10, tw = w - 20;
        auto px1 = [&](int l) { return tx + (l - 1) * (tw - 1) / (TALENT_MAX - 1); };
        hline(tx, tx + tw - 1, ry + 6, shade(C_FRAME, .7f));
        hline(tx, px1(s.level), ry + 6, C_TXT);
        const TalentMs* next = nullptr;
        for (const TalentMs* m = TALENT_MS[a]; m->what; m++) {
            bool got = m->lv <= s.level; if (!got && !next && !m->power) next = m;
            int mx = px1(m->lv), th = m->power ? 2 : 5;
            vline(mx, ry + 6 - th, ry + 6 + th, got ? C_YEL : m->power ? shade(C_FRAME, .8f) : C_GREY);
            if (hov(mx - 2, ry - 1, 5, 14)) g_tip = m->power ? fmt("%s %d: +%d %s power", ACT_NAME[a], m->lv, m->power, ACT_NAME[a]) : fmt("%s %d: %s\n(placeholder: not in yet)", ACT_NAME[a], m->lv, m->what);
        }
        fill(px1(s.level) - 1, ry + 3, 3, 7, C_HI);   // you are here
        ry += 16;
        // the unlocks on the way, reached ones in yellow, the next one in white
        for (const TalentMs* m = TALENT_MS[a]; m->what; m++) {
            if (m->power && m->lv != 99) continue;
            bool got = m->lv <= s.level, isNext = m == next;
            u32 c = got ? C_YEL : isNext ? C_HI : C_DIM;
            textR(x + 30, ry, fmt("%d", m->lv), c);
            text(x + 38, ry, fitText(m->what, w - 46), c);
            if (hov(x + 4, ry - 1, w - 8, LH)) g_tip = fmt("%s %d: %s\n%s\n(placeholder: not in yet)", ACT_NAME[a], m->lv, m->what, got ? "unlocked" : isNext ? "next unlock" : "locked");
            ry += LH;
        }
        text(x + 38, ry, fmt("power %d now (+1..+6 at the small ticks)", talentPower(a)), C_GREY);
        ry += LH + 10;
    }
    ry += 4;
    text(x + 8, ry, "energy", C_TXT); textR(x + w - 8, ry, fmt("%d", focusMax()), C_HI);
    if (hov(x + 1, ry, w - 2, LH)) g_tip = fmt("energy: %d\n1, +1 every second level, plus energy buffs.\nput it into activities at a node.", focusMax());
    ry += LH + 2;
    text(x + 8, ry, "runs done", C_GREY); textR(x + w - 8, ry, fmt("%d", st.totalRuns), C_TXT);
}

// bestiary tab: every creature as a grid of portraits; ones you haven't killed are dark silhouettes
static int g_bestScroll = 0;
static void drawBestiary(int x, int y, int w, int h, int cy) {
    const auto& B = beasts();
    int nb = tmin((int)B.size(), 256), seen = 0;
    for (int i = 0; i < nb; i++) if (st.kills[i]) seen++;
    text(x + 8, cy, fmt("%d / %d creatures killed", seen, nb), C_GREY);
    // small creatures first, then the big beasts (only at places of level 4+)
    std::vector<int> ids;
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < nb; i++) if (B[i].big == (pass == 1)) ids.push_back(i);
    const int CS = 26;
    int lx = x + 8, lw = w - 16, top = cy + LH + 6, listH = h - (top - y) - 18;
    int cols = tmax(1, lw / CS), rows = tmax(1, listH / CS);
    int lines = ((int)ids.size() + cols - 1) / cols, maxScroll = tmax(0, lines - rows);
    g_bestScroll = tclamp(g_bestScroll - wheelIn(lx, top, lw, listH), 0, maxScroll);
    int gx = lx + (lw - cols * CS) / 2;
    for (int r = 0; r < rows; r++) for (int c = 0; c < cols; c++) {
        int k = (r + g_bestScroll) * cols + c, cx = gx + c * CS, cyy = top + r * CS;
        if (k >= (int)ids.size()) continue;
        const Beast& b = B[ids[k]]; u32 kills = st.kills[ids[k]];
        bool hv = hov(cx, cyy, CS - 2, CS - 2);
        if (hv) fill(cx + 1, cyy + 1, CS - 4, CS - 4, C_HOV);
        box(cx, cyy, CS - 2, CS - 2, hv ? C_TXT : b.big ? shade(C_ORG, .5f) : C_FRAME);
        u32 col = kills ? (b.big ? C_ORG : C_TXT) : shade(C_FRAME, .8f);
        sprite(b.spr, cx + (CS - 2 - 16) / 2, cyy + (CS - 2 - 16) / 2, col);
        if (kills) { std::string n = kills > 999 ? std::string("999+") : fmt("%u", kills); int nx = cx + CS - 2, ny = cyy + CS - 11; textR(nx + 1, ny + 1, n, C_BG); textR(nx, ny, n, C_HI); }
        if (hv) {
            std::string where;
            for (int nk = 0; nk < NK_N; nk++) if (b.kinds >> nk & 1) where += (where.empty() ? "" : ", ") + std::string(KD[nk].name);
            if (!kills) g_tip = fmt("???\nnot killed yet\nlives in: %s%s", where.c_str(), b.big ? "\nbig beast (places of level 4+)" : "");
            else {
                std::string t = fmt("%s\nkilled %u\nlives in: %s%s", b.name, kills, where.c_str(), b.big ? "\nbig beast (places of level 4+)" : "");
                if (const LootTable* lt = lootOf(b.name)) {
                    t += "\ndrops:";
                    for (auto& l : lt->lines) t += fmt("\n  %s  %d%%", IT[l.item].name.c_str(), (int)(l.pct + .5f));
                }
                g_tip = t;
            }
        }
    }
    if (maxScroll) textR(x + w - 8, y + h - 15, fmt("scroll %d/%d", g_bestScroll + 1, maxScroll + 1), C_DIM);
    text(x + 8, y + h - 15, "hover a creature for where it lives and its drops", C_DIM);
}

static int g_charSub = 4;   // which character sub-tab was open last
static bool isCharTab(int t) { return t == 0 || t == 1 || t == 2 || t == 4 || t == 6 || t == 7 || t == 8; }
// tools tab: the character's permanent tools, one row each with its level and what it does
static void drawToolsTab(int x, int y, int w, int h, int cy) {
    (void)y; (void)h;
    static const int TICON[TOOL_N] = { UI_AXE, UI_SHOVEL, UI_BUBBLE };
    int ry = cy;
    text(x + 8, ry, "tools stay with you; they can be upgraded later", C_GREY); ry += LH + 6;
    for (int i = 0; i < TOOL_N; i++) {
        int lv = tmin((int)st.toolLv[i], TOOL_MAX_LV); bool has = lv > 0;
        bool hv = hov(x + 2, ry - 2, w - 4, 2 * LH + 4);
        u32 c = has ? C_TXT : C_DIM;
        iconForText(TICON[i], x + 8, ry, c);
        text(x + 20, ry, has ? TOOL_NAME[i][lv] : "?", c);
        textR(x + w - 8, ry, has ? fmt("lv %d / %d", lv, TOOL_MAX_LV) : "locked", has ? C_HI : C_DIM);
        ry += LH + 1;
        text(x + 20, ry, has ? fmt("+%d gather where it's needed", TOOL_BONUS[lv]) : TOOL_USE[i], C_GREY);
        if (hv) {
            std::string t = has ? fmt("%s (level %d)\n%s\n+%d gather power where a %s is needed,\nhalf that where no tool is needed", TOOL_NAME[i][lv], lv, TOOL_USE[i], TOOL_BONUS[lv], TAG_NAME[TOOL_TAG[i]])
                                : fmt("no %s yet\n%s", TAG_NAME[TOOL_TAG[i]], TOOL_USE[i]);
            if (has && lv < TOOL_MAX_LV) t += fmt("\n\nnext: %s, +%d gather\n(upgrades aren't in yet)", TOOL_NAME[i][lv + 1], TOOL_BONUS[lv + 1]);
            if (lv >= TOOL_MAX_LV) t += "\n\nfully upgraded";
            g_tip = t;
        }
        ry += LH + 8;
    }
}

static void drawBag(int x, int y, int w, int h, int cy) {
    // vertical category tabs down the left: icon + name + how many kinds you hold
    enum { BC_MATS, BC_EQUIP, BC_CARDS, BC_CONS, BC_QUEST, BC_N };
    static const char* cats[BC_N] = { "materials", "equipment", "cards", "consumables", "quest items" };
    static const int CI[BC_N] = { UI_BAG, UI_SWORD, UI_MAP, UI_POTION, UI_STAR };
    auto inCat = [](int i, int cat) {
        int k = IT[i].kind;
        return cat == BC_MATS ? k == IK_MAT : cat == BC_EQUIP ? k == IK_GEAR : cat == BC_CONS ? k == IK_BUFF : false;   // no cards or quest items exist yet
    };
    if (g_bagCat < 0 || g_bagCat >= BC_N) g_bagCat = 0;
    int cw = 108;
    vline(x + cw, cy - 3, y + h - 18, C_FRAME); dashH(x + 4, x + w - 5, y + h - 18, C_FRAME);
    for (int i = 0; i < BC_N; i++) {
        int ry = cy + i * 22, n = 0;
        for (size_t j = 0; j < IT.size(); j++) if (st.inv[j] > 0 && inCat((int)j, i)) n++;
        bool on = g_bagCat == i, hv = hov(x + 1, ry - 4, cw - 1, 22);
        // the open category just has white text: no background, no coloured counts
        u32 c = on ? C_HI : hv ? C_TXT : C_GREY;
        iconForText(CI[i], x + 8, ry, c);
        text(x + 20, ry, cats[i], c);
        dashH(x + 4, x + cw - 1, ry + 17, C_FRAME);
        if (clickIn(x + 1, ry - 4, cw - 1, 22)) { g_bagCat = i; g_bagScroll = 0; sfx(SFX_CLICK); }
    }
    bool shop = isShop(curNode());
    int lx = x + cw + 5, lw = w - cw - 10, listTop = cy, listH = h - (cy - y) - 18;
    std::vector<int> ids;
    for (size_t i = 0; i < IT.size(); i++) if (st.inv[i] > 0 && inCat((int)i, g_bagCat)) ids.push_back((int)i);
    // a grid of item icons (1x, 16px sprites) with the stack count in the corner; hover for the full tooltip
    const int CS = 24;   // cell size
    int cols = tmax(1, lw / CS), rows = tmax(1, listH / CS);
    int lines = ((int)ids.size() + cols - 1) / cols, maxScroll = tmax(0, lines - rows);
    g_bagScroll = tclamp(g_bagScroll - wheelIn(lx, listTop, lw, listH), 0, maxScroll);
    int gx = lx + (lw - cols * CS) / 2;
    for (int r = 0; r < rows; r++) for (int c = 0; c < cols; c++) {
        int k = (r + g_bagScroll) * cols + c, cx = gx + c * CS, cyy = listTop + r * CS;
        bool has = k < (int)ids.size(), hv = has && hov(cx, cyy, CS - 2, CS - 2);
        // the slot: a faint box, lit when hovered
        if (hv) fill(cx + 1, cyy + 1, CS - 4, CS - 4, C_HOV);
        box(cx, cyy, CS - 2, CS - 2, hv ? C_TXT : has ? C_FRAME : shade(C_FRAME, .5f));
        if (!has) continue;
        int id = ids[k]; const ItemDef& d = IT[id]; u32 col = itemCol(id);
        int spr = itemSprite(id);
        if (spr >= 0) sprite(spr, cx + (CS - 2 - 16) / 2, cyy + (CS - 2 - 16) / 2, col);
        else textC(cx + CS / 2, cyy + CS / 2 - 6, d.name.substr(0, 2), col);
        if (st.inv[id] > 1) { std::string n = fmt("%d", st.inv[id]); int nx = cx + CS - 2, ny = cyy + CS - 11; textR(nx + 1, ny + 1, n, C_BG); textR(nx, ny, n, C_HI); }
        if (hv) {
            g_tip = itemTip(id) + (d.kind == IK_GEAR ? "\n\nclick to equip" : d.kind == IK_BUFF ? "\n\nclick to use" : "") + (shop ? "\nright-click to sell one" : "");
            if (clickIn(cx, cyy, CS - 2, CS - 2)) { if (d.kind == IK_GEAR) equipItem(id); else if (d.kind == IK_BUFF) useBuff(id); }
            if (shop && rclickIn(cx, cyy, CS - 2, CS - 2)) sellOne(id);
        }
    }
    if (maxScroll) textR(lx + lw, y + h - 15, fmt("scroll %d/%d", g_bagScroll + 1, maxScroll + 1), C_DIM);
    text(x + 6, y + h - 15, shop ? "right-click: sell" : "click: equip / use", C_DIM);
}

static void drawGear(int x, int y, int w, int h, int cy) {
    for (int s = 0, row = 0; s < SLOT_N; s++) {
        if (s == S_TOOL) continue;   // tools live on the tools tab now
        int ry = cy + row++ * LH, e = st.equip[s];
        bool hv = hov(x + 2, ry, w - 4, LH);
        if (hv && e >= 0) fill(x + 2, ry, w - 4, LH, C_HOV);
        text(x + 6, ry, SLOT_NAME[s], C_DIM);
        if (e >= 0) {
            std::string b; for (int a = 0; a < ACT_N; a++) if (IT[e].bonus[a]) b += fmt(" %c%d", ACT_NAME[a][0], IT[e].bonus[a]);
            if (IT[e].tag) b += fmt(" %s", TAG_NAME[IT[e].tag]);
            int bx = textR(x + w - 6, ry, b, C_TXT) - textW(b);
            text(x + 58, ry, fitText(IT[e].name, bx - x - 62), C_CYN);
            if (hv) { g_tip = itemTip(e) + "\n\nclick to unequip"; if (clickIn(x + 2, ry, w - 4, LH)) unequip(s); }
        } else text(x + 58, ry, "-", C_DIM);
    }
    int ry = cy + (SLOT_N - 1) * LH + 3;
    dashH(x + 4, x + w - 5, ry, C_FRAME); ry += 4;
    const Node& n = curNode();
    text(x + 6, ry, fmt("at this %s", KD[n.kind].name), C_TXT); ry += LH;
    textR(x + 108, ry, "skl", C_DIM); textR(x + 148, ry, "gear", C_DIM); textR(x + w - 6, ry, "buff", C_DIM); ry += LH;
    for (int a = 0; a < ACT_N; a++) {
        EffInfo e = effOf(a, n);
        text(x + 6, ry, ACT_NAME[a], actCol(a));
        if (KD[n.kind].rich[a] <= 0) { textR(x + w - 6, ry, "-", C_DIM); ry += LH; continue; }
        textR(x + 108, ry, fmt("%d", e.skill), C_TXT); textR(x + 148, ry, fmt("%d", e.gear), C_TXT); textR(x + w - 6, ry, fmt("%d", e.buff), C_TXT);
        if (hov(x + 2, ry, w - 4, LH)) g_tip = fmt("%s here: %d%% efficiency\nsee the activity panel for more", ACT_NAME[a], (int)(e.eff * 100));
        ry += LH;
    }
    std::string tags; for (int t = 1; t < TAG_N; t++) if (hasTag(t)) tags += std::string(tags.empty() ? "" : ", ") + TAG_NAME[t];
    text(x + 6, ry, "tags: " + (tags.empty() ? std::string("none") : tags), C_TXT); ry += 15;
    dashH(x + 4, x + w - 5, ry, C_FRAME); ry += 4;
    text(x + 6, ry, "spare gear", C_DIM); ry += LH;
    int shown = 0;
    for (size_t i = 0; i < IT.size() && ry < y + h - 14; i++) {
        if (IT[i].kind != IK_GEAR || st.inv[i] <= 0) continue;
        bool hv = hov(x + 2, ry, w - 4, LH);
        if (hv) { fill(x + 2, ry, w - 4, LH, C_HOV); g_tip = itemTip((int)i) + "\n\nclick to equip"; }
        text(x + 6, ry, IT[i].name, C_CYN); textR(x + w - 6, ry, SLOT_NAME[IT[i].slot], C_DIM);
        if (hv && clickIn(x + 2, ry, w - 4, LH)) equipItem((int)i);
        ry += LH; shown++;
    }
    if (!shown) text(x + 6, ry, "none yet", C_DIM);
}


static void drawShop(int x, int y, int w, int h, int cy) {
    const Node& n = curNode();
    if (!isShop(n)) {
        int ry = cy;
        for (auto& l : wrapText("no shop here. shops are in towns and outposts ($ on the map). the town in D5 always has one.", w - 16)) { text(x + 8, ry, l, C_DIM); ry += LH; }
        return;
    }
    int tier = shopTier();
    text(x + 6, cy, "click an item to buy it", C_DIM);
    int sv = sellAllMatsValue();
    std::string sl = fmt("sell +%dg", sv); int bw = textW(sl) + 10;
    if (btn(x + w - 6 - bw, cy - 2, bw, 16, sl, sv > 0, C_MONEY)) sellAllMats();
    if (hov(x + w - 6 - bw, cy - 2, bw, 16)) g_tip = "sell every material in your bag\n(gear and buffs are kept)";
    int lt = cy + 19, lh = h - (lt - y) - 4;
    std::vector<int> ids;
    for (int s = 0; s < SLOT_N; s++) for (size_t i = 0; i < IT.size(); i++) if (IT[i].kind == IK_GEAR && IT[i].slot == s && IT[i].tier > 0 && IT[i].tier <= tier) ids.push_back((int)i);
    for (size_t i = 0; i < IT.size(); i++) if (IT[i].kind == IK_BUFF && IT[i].tier <= tier) ids.push_back((int)i);
    // two columns when the window is wide (it lives under the map now)
    int cols = w >= 400 ? 2 : 1, cw = (w - 8) / cols;
    int rows = lh / LH, lines = ((int)ids.size() + cols - 1) / cols, maxScroll = tmax(0, lines - rows);
    g_shopScroll = tclamp(g_shopScroll - wheelIn(x, lt, w, lh), 0, maxScroll);
    for (int r = 0; r < rows; r++) for (int c = 0; c < cols; c++) {
        int k = (r + g_shopScroll) * cols + c; if (k >= (int)ids.size()) break;
        int id = ids[k], ry = lt + r * LH, rx = x + 4 + c * cw; const ItemDef& d = IT[id];
        bool afford = st.gold >= d.value, hv = hov(rx, ry, cw - 4, LH);
        bool owned = st.inv[id] > 0 || (d.kind == IK_GEAR && st.equip[d.slot] == id);
        if (hv) { fill(rx, ry, cw - 4, LH, C_HOV); g_tip = itemTip(id) + (afford ? "\n\nclick to buy" : "\n\nnot enough gold"); }
        int spr = itemSprite(id); if (spr >= 0) sprite(spr, rx + 2, ry + 1, afford ? itemCol(id) : dimc(itemCol(id), .5f), true);
        text(rx + 14, ry, fitText(d.name + (owned ? " *" : ""), cw - 64), afford ? itemCol(id) : dimc(itemCol(id), .5f));
        textR(rx + cw - 8, ry, fmt("%dg", d.value), afford ? C_MONEY : C_DIM);
        if (hv && clickIn(rx, ry, cw - 4, LH)) buyItem(id);
    }
    if (maxScroll) textR(x + w - 8, y + h - LH - 4, fmt("scroll %d/%d", g_shopScroll + 1, maxScroll + 1), C_DIM);
}

static void drawTrade(int x, int y, int w, int h, int cy) {
    const int x0 = x;
    text(x + 6, cy, "player offers, by mail", C_DIM);
    int lt = cy + 13, lh = h - (lt - y) - 4;
    // WTB orders you can fill first, then the rest of the WTB, then WTS
    std::vector<int> idx;
    for (int pass = 0; pass < 3; pass++) for (int i = 0; i < (int)g_market.size(); i++) {
        const Offer& o = g_market[i]; bool fill_ = o.wtb && st.inv[o.item] > 0;
        if ((pass == 0 && fill_) || (pass == 1 && o.wtb && !fill_) || (pass == 2 && !o.wtb)) idx.push_back(i);
    }
    int cols = w >= 400 ? 2 : 1, cw = (w - 8) / cols;
    int rows = lh / LH, lines = ((int)idx.size() + cols - 1) / cols, maxScroll = tmax(0, lines - rows);
    g_tradeScroll = tclamp(g_tradeScroll - wheelIn(x, lt, w, lh), 0, maxScroll);
    int clicked = -1;
    for (int r = 0; r < rows; r++) for (int cc = 0; cc < cols; cc++) {
        int kk = (r + g_tradeScroll) * cols + cc; if (kk >= (int)idx.size()) break;
        int i = idx[kk], ry = lt + r * LH; const Offer& o = g_market[i]; const ItemDef& d = IT[o.item];
        int x = x0 + cc * cw, w = cw + 4;   // this cell, as if it were the whole list
        bool can = o.wtb ? st.inv[o.item] > 0 : st.gold >= o.price;
        bool hv = hov(x + 2, ry, w - 4, LH);
        if (hv) {
            fill(x + 2, ry, w - 4, LH, C_HOV);
            g_tip = itemTip(o.item) + fmt("\n\n%s %s %d for %dg each (%dm left)", o.who.c_str(), o.wtb ? "wants" : "sells", o.qty, o.price, tmax(1, (int)((o.until - g_now) / 60)));
            if (o.wtb) g_tip += fmt("\nshop pays %dg. you have %d.%s", sellPrice(o.item), st.inv[o.item], can ? "\nclick to sell them what you have" : "");
            else g_tip += fmt("\nshop price %dg.%s", d.value, can ? "\nclick to buy as many as you can afford" : "\nnot enough gold");
        }
        text(x + 6, ry, o.wtb ? "WTB" : "WTS", o.wtb ? (can ? C_GRN : dimc(C_GRN, .5f)) : (can ? C_CYN : dimc(C_CYN, .5f)));
        std::string nm = d.name + (o.qty > 1 ? fmt(" x%d", o.qty) : "");
        text(x + 30, ry, fitText(nm, w - 76), can ? itemCol(o.item) : dimc(itemCol(o.item), .5f));
        textR(x + w - 6, ry, fmt("%dg", o.price), can ? C_MONEY : C_DIM);
        if (hv && clickIn(x + 2, ry, w - 4, LH)) clicked = i;
    }
    if (idx.empty()) text(x + 6, lt, "no offers right now", C_DIM);
    if (clicked >= 0) tradeOffer(clicked);
}

// ---------------- middle column ----------------
static int g_mapX, g_mapY, g_mapW, g_mapH;
// screen layout (1280x720): left column 4..324, middle column (square map + node window), right column (world + chat)
static const int LAY_MX = 328, LAY_MW = 484, LAY_MAPH = 484, LAY_NY = 4 + LAY_MAPH + 4, LAY_RX = LAY_MX + LAY_MW + 4, LAY_RW = 1280 - 4 - LAY_RX;
static int g_mapZ = 1, g_mapAX = 0, g_mapAY = 0;   // the map is drawn at 1/z size from (AX, AY) and pixel-doubled
static int g_mapHover = -1;   // the node under the mouse on the map this frame (the node window previews it)
static bool g_mapFaceL = false;   // which way you last walked on the map (the player model faces right unmirrored)
static void nodePix(const Node& n, int& px_, int& py_) { px_ = g_mapX + (int)(n.x * g_mapW); py_ = g_mapY + (int)(n.y * g_mapH); }

// map icon for each node kind, from goochie's icon sheet
static int kindIcon(int k) {
    static const int T[NK_N] = { IC_GATE, IC_SIGN, IC_GRASS, IC_TREE, IC_RUG, IC_ROCKS, 8, IC_BONES, IC_WEB, IC_ARCH };
    return T[k];
}
// ---- biome textures from goochie's pattern sheet (numbers: test_results\pat_p*.png) ----
static const int PAT_FOG = 49;
static int biomePat(int b) {
    static const int P[BIOME_N] = { 141, 142, 115, 196, 156, 189, 37, 137 };   // woods meadow marsh crags caverns ruins coast ashland
    return P[b];
}
// ---- map scenery: goochie's isometric blocks scattered in the empty parts of the sector map ----
static int isoPiece(int biome, u32 h) {
    static const int P[BIOME_N][8] = {
        { 112, 113, 114, 115, 124, 125, 140, 141 },   // woods: stumps and boulders
        { 4, 5, 14, 65, 66, 104, 4, 141 },            // meadow: flat fields, low stones
        { 2, 3, 6, 20, 21, 2, 112, 3 },               // marsh: dark water pools
        { 84, 85, 92, 93, 96, 116, 140, 152 },        // crags: hills and rocks
        { 84, 96, 120, 124, 125, 0, 96, 152 },        // caverns: dark mounds, pillars
        { 24, 25, 132, 133, 144, 146, 88, 89 },       // ruins: stairs, broken walls, bricks
        { 2, 3, 20, 4, 5, 104, 21, 141 },             // coast: water and sand
        { 84, 96, 120, 108, 100, 101, 96, 109 },      // ashland: dark slag heaps
    };
    return P[biome][h % 8];
}
// ---- goochie's plants & rocks: which ones grow where ----
// how rocky each biome is (the rest is plants): woods meadow marsh crags caverns ruins coast ashland
static const float BIOME_ROCKY[BIOME_N] = { .2f, .1f, .15f, .7f, .8f, .5f, .4f, .85f };
// a plant or rock for this biome; tall = may pick the big ones (tall plants, boulders)
static int biomePlant(int biome, u32 h, bool tall) {
    float f = (h & 1023) / 1024.f; u32 g = hash32(h);
    if (f < BIOME_ROCKY[biome]) return plantOf(tall && g % 4 == 0 ? PK_BOULDER : PK_ROCK, g >> 3);
    int k = tall ? (g % 3 == 0 ? PK_TALL : g % 3 == 1 ? PK_PLANT : PK_SPROUT) : (g % 3 == 0 ? PK_SPROUT : g % 3 == 1 ? PK_PLANT : PK_GRASS);
    if (biome == 4 || biome == 7) k = PK_SPROUT;   // little grows underground or in ash
    return plantOf(k, g >> 3);
}
// ---- a sector's look (world editor, look tab): its own patterns, colours and fight theme, else the biome's ----
static int lookTheme(const Sector& S) { int v = S.look[LK_THEME]; return v >= 0 && v < BIOME_N ? v : S.biome; }
static int lookPat(const Sector& S, int k, int def) { int v = S.look[k]; return v >= 0 && v < PAT_N ? v : def; }
static u32 lookCol(const Sector& S, int k, u32 def) { int v = S.look[k]; return v >= 0 && v < 64 ? PALC(PAL_HEX[v]) : def; }
// the defaults each look entry falls back to (shared by the game and the editor's swatches)
static int lookDefPat(const Sector& S, int k) { (void)k; return biomePat(S.biome); }
static u32 lookDefCol(const Sector& S, int k) {
    u32 bc = BD[S.biome].col;
    switch (k) {
    case LK_WCOL: return dimc(bc, .3f);
    case LK_MCOL: return shade(bc, .10f);
    case LK_MPLANT: return shade(bc, .7f);
    case LK_MROCK: return C_DIM;
    case LK_MBLOCK: return shade(bc, .22f);
    case LK_RCOL: return shade(bc, .10f);
    case LK_RPLANT: return shade(bc, .62f);
    case LK_RLOW: return shade(bc, .45f);
    case LK_RROCK: return C_FRAME;
    case LK_RBLOCK: return shade(bc, .38f);
    }
    return bc;
}
static u32 lookC(const Sector& S, int k) { return lookCol(S, k, lookDefCol(S, k)); }
static int lookP(const Sector& S, int k) { return lookPat(S, k, lookDefPat(S, k)); }
static float segDist(float px_, float py_, float ax, float ay, float bx, float by) {
    float dx = bx - ax, dy = by - ay, L = dx * dx + dy * dy; float t = L > 0 ? tclamp(((px_ - ax) * dx + (py_ - ay) * dy) / L, 0.f, 1.f) : 0;
    float qx = ax + dx * t - px_, qy = ay + dy * t - py_; return sqrtf(qx * qx + qy * qy);
}
static void drawScenery(const Sector& S) {
    // placed deterministically per sector, away from every node and every path (even hidden ones)
    u32 h = hash32(g_seed ^ (u32)(st.sx * 131 + st.sy * 977) ^ 0x150150u);
    int placed[12][2], np = 0;
    u32 lc = lookC(S, LK_MBLOCK), dc = S.look[LK_MBLOCK] >= 0 ? dimc(lc, .55f) : shade(C_FRAME, .28f);
    for (int tries = 0; tries < 80 && np < 9; tries++) {
        h = hash32(h + tries);
        int ax = g_mapX + 4 + (int)(h % (u32)tmax(1, g_mapW - 8)), ay = g_mapY + 10 + (int)((h >> 12) % (u32)tmax(1, g_mapH - 12));
        bool ok = true;
        for (int i = 0; i < S.nn && ok; i++) { int nx, ny; nodePix(S.n[i], nx, ny); if (abs(nx - ax) < 30 && ny + 14 > ay - 28 && ny - 14 < ay + 8) ok = false; }
        for (int e = 0; e < S.ne && ok; e++) { int x0, y0, x1, y1; nodePix(S.n[S.ea[e]], x0, y0); nodePix(S.n[S.eb[e]], x1, y1); if (segDist((float)ax, (float)ay - 10, (float)x0, (float)y0, (float)x1, (float)y1) < 20) ok = false; }
        for (int i = 0; i < np && ok; i++) if (abs(placed[i][0] - ax) < 30 && abs(placed[i][1] - ay) < 20) ok = false;
        if (!ok) continue;
        placed[np][0] = ax; placed[np][1] = ay; np++;
    }
    // back to front so nearer blocks overlap farther ones
    for (int i = 0; i < np; i++) for (int j = i + 1; j < np; j++) if (placed[j][1] < placed[i][1]) { std::swap(placed[i][0], placed[j][0]); std::swap(placed[i][1], placed[j][1]); }
    for (int i = 0; i < np; i++) isoTile(isoPiece(S.biome, hash32(placed[i][0] * 7 + placed[i][1] * 13 + st.sx)), placed[i][0] - 16, placed[i][1] - 26, lc, dc);
}
// the sector map's plants & rocks: small, dim, and kept clear of every node and path so the map stays readable
static void drawMapPlants(const Sector& S) {
    u32 h = hash32(g_seed ^ (u32)(st.sx * 131 + st.sy * 977) ^ 0x9137u);
    int placed[24][2], np = 0;
    u32 col = lookC(S, LK_MPLANT), rk = lookC(S, LK_MROCK);   // a step above the ground pattern
    for (int tries = 0; tries < 160 && np < 18; tries++) {
        h = hash32(h + tries);
        int ax = g_mapX + 6 + (int)(h % (u32)tmax(1, g_mapW - 12)), ay = g_mapY + 16 + (int)((h >> 12) % (u32)tmax(1, g_mapH - 18));
        bool ok = true;
        for (int i = 0; i < S.nn && ok; i++) { int nx, ny; nodePix(S.n[i], nx, ny); if (abs(nx - ax) < 18 && abs(ny - (ay - 6)) < 18) ok = false; }
        for (int e = 0; e < S.ne && ok; e++) { int x0, y0, x1, y1; nodePix(S.n[S.ea[e]], x0, y0); nodePix(S.n[S.eb[e]], x1, y1); if (segDist((float)ax, (float)ay - 6, (float)x0, (float)y0, (float)x1, (float)y1) < 12) ok = false; }
        for (int i = 0; i < np && ok; i++) if (abs(placed[i][0] - ax) < 16 && abs(placed[i][1] - ay) < 14) ok = false;
        if (!ok) continue;
        placed[np][0] = ax; placed[np][1] = ay; np++;
    }
    for (int i = 0; i < np; i++) for (int j = i + 1; j < np; j++) if (placed[j][1] < placed[i][1]) { std::swap(placed[i][0], placed[j][0]); std::swap(placed[i][1], placed[j][1]); }
    for (int i = 0; i < np; i++) {
        u32 q = hash32(placed[i][0] * 7 + placed[i][1] * 13 + st.sy);
        int p = biomePlant(S.biome, q, false); if (p < 0) continue;
        plant(p, placed[i][0], placed[i][1], PLANTS[p].kind == PK_ROCK ? rk : col, q >> 20 & 1);
    }
}
// ---- the run scene: replaces the node map while a run is going ----
// A side-on walk along the route: fights stand in your way, spots and landmarks wait to be worked.
// (ix, iy, iw, ih) is the inner area of the map panel under its title row.
// a fresh discovery blinks yellow / blue, switching every 10 frames
static u32 flashCol() { return (g_frame / 10) & 1 ? C_BLU : C_YEL; }
static int actIcon(int a) { return a == HUNT ? UI_SWORD : a == GATHER ? UI_AXE : a == EXPLORE ? UI_MAP : UI_SHOVEL; }
// ---- the fight arena: an isometric field where you and the pack run around and bounce off each other ----
// The fight's outcome is already scripted (RunEvent::beats). This only makes it look right: everyone mills
// about on the field, and ahead of each beat the attacker lunges so it connects exactly on the beat. A hit
// knocks both apart (the target harder), a miss or dodge has the target hop aside. Bodies bump and bounce
// off each other and the field's edges the rest of the time.
struct ArenaActor { float x, y, vx, vy, lx0, ly0; double l0 = -1, l1 = -1; int tgt = -1, kind = -1; float seed = 0; };
static struct Arena { const void* key = nullptr; int ev = -1; ArenaActor a[5]; double last = -1; int nextBeat = 0; } g_ar;
static const int AR_N = 6;              // the field is AR_N x AR_N cells
static const double AR_LUNGE = 0.32;    // seconds an attacker spends closing in before its beat
static bool arenaActive(const RunScene& R, double t) {
    if (R.ev.empty() || R.phase != 1) return false;
    const RunEvent& e = R.ev[R.cur];
    if (e.nfoe <= 0 || e.beats.empty()) return false;
    return R.failed || e.bi < (int)e.beats.size() || t < e.fT0 + e.beats.back().t + 1.6;
}
static bool arenaAlive(const RunEvent& e, int i, double t) {
    if (i == 0) return true;
    const Foe& f = e.foe[i - 1]; return f.hp > 0 || (f.diedT >= 0 && t - f.diedT < .7);
}
static void arenaStep(RunEvent& e, double t, double dt) {
    ArenaActor* A = g_ar.a; int na = 1 + e.nfoe;
    // start lunges for beats that are about to land
    while (g_ar.nextBeat < (int)e.beats.size()) {
        const Beat& b = e.beats[g_ar.nextBeat]; double tb = e.fT0 + b.t;
        if (t < tb - AR_LUNGE) break;
        int at = (b.kind == B_PHIT || b.kind == B_PMISS) ? 0 : 1 + b.foe, tg = at == 0 ? 1 + b.foe : 0;
        ArenaActor& x = A[at]; x.l0 = t; x.l1 = tb; x.lx0 = x.x; x.ly0 = x.y; x.tgt = tg; x.kind = b.kind;
        g_ar.nextBeat++;
    }
    for (int i = 0; i < na; i++) {
        ArenaActor& p = A[i]; bool alive = i == 0 ? !g_run.failed : e.foe[i - 1].hp > 0;
        if (!alive) { p.vx *= 0.8f; p.vy *= 0.8f; continue; }
        if (p.l0 >= 0) {   // lunging: slide in so the bodies meet right on the beat
            ArenaActor& q = A[p.tgt];
            float dx = q.x - p.lx0, dy = q.y - p.ly0, d = sqrtf(dx * dx + dy * dy) + 1e-4f;
            float ex = q.x - dx / d * 0.42f, ey = q.y - dy / d * 0.42f;
            float k = (float)tclamp((t - p.l0) / tmax(1e-3, p.l1 - p.l0), 0.0, 1.0); k = k * k * (3 - 2 * k);
            p.x = p.lx0 + (ex - p.lx0) * k; p.y = p.ly0 + (ey - p.ly0) * k; p.vx = p.vy = 0;
            if (t >= p.l1) {   // contact
                float nx = dx / d, ny = dy / d;
                if (p.kind == B_PHIT || p.kind == B_FHIT) { p.vx = -nx * 2.6f; p.vy = -ny * 2.6f; q.vx += nx * 4.2f; q.vy += ny * 4.2f; }
                else { float s = (hash32((u32)(t * 1000)) & 1) ? 1.f : -1.f; q.vx += -ny * 3.6f * s; q.vy += nx * 3.6f * s; p.vx = nx * 1.2f; p.vy = ny * 1.2f; }
                p.l0 = -1;
            }
            continue;
        }
        // milling about: you circle the pack, the pack circles you
        float cx = 0, cy = 0; int nc = 0;
        if (i == 0) { for (int j = 1; j < na; j++) if (e.foe[j - 1].hp > 0) { cx += A[j].x; cy += A[j].y; nc++; } }
        else { cx = A[0].x; cy = A[0].y; nc = 1; }
        if (!nc) {   // the pack is down: settle back onto the path line (where the walk carries on), no circling
            float tx = AR_N * .5f, ty = AR_N * .5f;
            p.vx += ((tx - p.x) * 6.f - p.vx * 4.5f) * (float)dt; p.vy += ((ty - p.y) * 6.f - p.vy * 4.5f) * (float)dt;
            continue;
        }
        cx /= nc; cy /= nc;
        float ang = (float)t * (i == 0 ? .9f : .6f + .15f * i) + p.seed, rad = i == 0 ? 2.0f : 1.6f + .4f * (i & 1);
        float tx = cx + cosf(ang) * rad, ty = cy + sinf(ang) * rad;
        tx = tclamp(tx, .6f, AR_N - .6f); ty = tclamp(ty, .6f, AR_N - .6f);
        p.vx += (tx - p.x) * 3.0f * (float)dt; p.vy += (ty - p.y) * 3.0f * (float)dt;
    }
    // bodies bounce off each other (not while lunging: the lunge already plans the contact)
    for (int i = 0; i < na; i++) for (int j = i + 1; j < na; j++) {
        if (!(i == 0 ? !g_run.failed : e.foe[i - 1].hp > 0) || e.foe[j - 1].hp <= 0) continue;
        ArenaActor& p = A[i]; ArenaActor& q = A[j]; if (p.l0 >= 0 || q.l0 >= 0) continue;
        float dx = q.x - p.x, dy = q.y - p.y, d = sqrtf(dx * dx + dy * dy), R0 = 0.62f;
        if (d >= R0 || d < 1e-4f) continue;
        float nx = dx / d, ny = dy / d, push = (R0 - d) * .5f;
        p.x -= nx * push; p.y -= ny * push; q.x += nx * push; q.y += ny * push;
        float rel = (q.vx - p.vx) * nx + (q.vy - p.vy) * ny;
        if (rel < 0) { float j2 = -1.8f * rel * .5f; p.vx -= nx * j2; p.vy -= ny * j2; q.vx += nx * j2; q.vy += ny * j2; }
    }
    // move, with drag, bouncing off the field's edges
    for (int i = 0; i < na; i++) {
        ArenaActor& p = A[i]; if (p.l0 >= 0) continue;
        float sp = sqrtf(p.vx * p.vx + p.vy * p.vy); if (sp > 6) { p.vx *= 6 / sp; p.vy *= 6 / sp; }
        p.x += p.vx * (float)dt; p.y += p.vy * (float)dt;
        float drag = 1 - 2.2f * (float)dt; p.vx *= drag; p.vy *= drag;
        if (p.x < .35f) { p.x = .35f; p.vx = fabsf(p.vx) * .8f; } if (p.x > AR_N - .35f) { p.x = AR_N - .35f; p.vx = -fabsf(p.vx) * .8f; }
        if (p.y < .35f) { p.y = .35f; p.vy = fabsf(p.vy) * .8f; } if (p.y > AR_N - .35f) { p.y = AR_N - .35f; p.vy = -fabsf(p.vy) * .8f; }
    }
}
// ---- the run: an endless isometric strip you walk down, toward the bottom right ----
// u runs along the strip (down-right on screen), v across it (0..AR_N). The route's stops lie along it:
// work spots stand on it, packs wait on it, and a fight happens right where you meet them: the stretch of
// strip around the stop is the arena field (field coords x, y = u - fieldU0, v).
static const float STRIP_PX = 16.f;   // route distance (RunEvent::wx) per strip cell
static float stripU(float wx) { return wx / STRIP_PX; }
static float fieldU0(const RunEvent& e) { return stripU(e.wx) - AR_N * .5f; }
// where a work spot stands: the centre of a cell just ahead of your stop, one row off the centre line you walk
static float spotU(const RunEvent& e) { return floorf(stripU(e.wx) - 1.2f) + .5f; }
static const float SPOT_V = AR_N * .5f - .5f;
// where foe f of a pack waits for you, in field coords (the fight starts everyone from here)
static void foeStand(int f, float& x, float& y) { x = AR_N - 1.1f - .3f * (f & 1); y = .9f + f * 1.15f; }
static struct StripCam { double key = -1, last = -1; float cu = 0, cv = 0, pu = 0, pv = 0; } g_sc;
static void drawStrip(int ix, int iy, int iw, int ih) {
    RunScene& R = g_run; Sector& S = sector(R.sx, R.sy); const Node& n = S.n[R.node];
    double t = g_now; u32 bc = BD[S.biome].col, kc = KD[n.kind].col;
    const int HW = 16, HH = 8, SWD = AR_N;
    bool fight = arenaActive(R, t);
    RunEvent* fe = R.ev.empty() ? nullptr : &R.ev[R.cur];
    // where you are: on the centre line while walking, wherever the fight throws you while fighting
    float tpu = stripU(runPlayerX(t)), tpv = SWD * .5f;
    if (g_sc.key != R.t0 || g_sc.last < 0 || t < g_sc.last - 1) { g_sc.key = R.t0; g_sc.pu = tpu; g_sc.pv = tpv; g_sc.cu = tpu + 1.5f; g_sc.cv = tpv; g_sc.last = t; }
    float dt = (float)tclamp(t - g_sc.last, 0.0, 0.5); g_sc.last = t;
    float u0 = fe ? fieldU0(*fe) : 0; int na = fight ? 1 + fe->nfoe : 1;
    if (fight) {
        RunEvent& e = *fe;
        // (re)start the fight: you from where you walked in, the pack from where it waited
        if (g_ar.key != (const void*)&R.ev[0] || g_ar.ev != R.cur || g_ar.last < 0 || t < g_ar.last - 1) {
            g_ar.key = &R.ev[0]; g_ar.ev = R.cur; g_ar.last = t; g_ar.nextBeat = 0;
            while (g_ar.nextBeat < (int)e.beats.size() && e.fT0 + e.beats[g_ar.nextBeat].t < t) g_ar.nextBeat++;
            g_ar.a[0] = ArenaActor(); g_ar.a[0].x = tclamp(g_sc.pu - u0, .4f, AR_N - .4f); g_ar.a[0].y = tclamp(g_sc.pv, .4f, AR_N - .4f); g_ar.a[0].vx = 1.5f;
            for (int i = 1; i < na; i++) { ArenaActor& p = g_ar.a[i]; p = ArenaActor(); foeStand(i - 1, p.x, p.y); p.vx = -1.2f; p.vy = .4f * (i - 2); p.seed = i * 2.1f; }
        }
        // step the motion in small slices (screenshots and slow frames jump further)
        double adt = tclamp(t - g_ar.last, 0.0, 0.5); g_ar.last = t;
        for (int k = 0; k < 10 && adt > 1e-4; k++) { double s = tmin(adt, 1.0 / 60); arenaStep(e, t - adt + s, s); adt -= s; }
        g_sc.pu = u0 + g_ar.a[0].x; g_sc.pv = g_ar.a[0].y;
    } else {
        // walking: follow the route smoothly (frame-rate independent), so leaving a fight eases you back on the line
        float k = 1.f - expf(-dt * 5.f); g_sc.pu += (tpu - g_sc.pu) * k; g_sc.pv += (tpv - g_sc.pv) * k;
    }
    // the camera follows you a little ahead; in a fight it frames the field
    { float tcu = fight ? u0 + AR_N * .5f : g_sc.pu + 1.5f, k = 1.f - expf(-dt * 2.5f); g_sc.cu += (tcu - g_sc.cu) * k; g_sc.cv += (SWD * .5f - g_sc.cv) * k; }
    int ox = ix + iw / 2, oy = iy + 4 + ih / 2;
    auto SXY = [&](float u, float v, int& sx, int& sy) { float du = u - g_sc.cu, dv = v - g_sc.cv; sx = ox + (int)floorf((du - dv) * HW); sy = oy + (int)floorf((du + dv) * HH); };
    int k0 = (int)floorf(g_sc.cu) - 26, k1 = k0 + 53;   // enough cells to fill the panel at 1x
    u32 seed = g_seed ^ (u32)(R.sx * 131 + R.sy * 977 + R.node * 31);
    // the ground: the same biome ground as the node map, fixed to the world so it slides past as you go
    { int gx, gy; SXY(0, 0, gx, gy); fill(ix, iy, iw, ih, C_BG); patFillAt(lookP(S, LK_RPAT), ix, iy, iw, ih, lookC(S, LK_RCOL), gx, gy); }
    const int TB = lookTheme(S);   // the fight theme: whose plants, rocks and blocks grow here
    // scenery scattered over the whole field like a real patch of land: no rows, no edges marking a path.
    // Every cell rolls once, jittered inside the cell, thicker in clumps (a coarse 4x4-cell noise). Where you walk
    // and fight (v 0..SWD, plus a margin) only low tufts and pebbles grow, so nothing tall ever hides anyone;
    // iso blocks and tall plants stand further out. Low things are drawn flat now, tall ones depth-sorted below.
    struct Scen { float u, v; int p; bool block; u32 h; };
    std::vector<Scen> scen;
    {
        int v0 = (int)floorf(g_sc.cv) - 24, v1 = v0 + 49;
        for (int k = k0; k < k1; k++) for (int vv = v0; vv < v1; vv++) {
            u32 h = hash32(seed ^ (u32)(k * 7907 + vv * 104729) ^ 0x5ce7u);
            u32 clump = hash32(seed ^ (u32)((k >> 2) * 92821 + ((vv + 64) >> 2) * 68917)) % 100;
            if ((h >> 16) % 100 >= 6 + clump * 3 / 10) continue;
            float u = k + ((h & 255) + .5f) / 256.f, v = vv + (((h >> 8) & 255) + .5f) / 256.f;
            bool lane = v > -1.2f && v < SWD + 1.2f, nearLane = v > -2.5f && v < SWD + 3.5f;
            u32 q = hash32(h ^ 0x77u);
            if (!nearLane && q % 9 == 0) { scen.push_back({ u, v, isoPiece(TB, q >> 4), true, q }); continue; }
            int p = -1;
            if (!lane && q % 3) p = biomePlant(TB, q >> 5, true);
            if (p >= 0 && nearLane && PLANTS[p].h > 24) p = -1;
            if (p < 0) { p = plantOf((q >> 20) % 4 == 0 ? PK_ROCK : (q >> 20) % 4 == 1 ? PK_SPROUT : PK_GRASS, q >> 22); if (p >= 0 && PLANTS[p].h > 16) p = -1; }
            if (p >= 0) scen.push_back({ u, v, p, false, q });
        }
    }
    u32 sPc = lookC(S, LK_RPLANT), sLow = lookC(S, LK_RLOW), sBl = lookC(S, LK_RBLOCK), sRk = lookC(S, LK_RROCK);
    u32 sBd = S.look[LK_RBLOCK] >= 0 ? dimc(sBl, .55f) : shade(bc, .2f);
    auto drawScen = [&](const Scen& s) {
        int sx, sy; SXY(s.u, s.v, sx, sy);
        if (s.block) { isoTile(s.p, sx - 16, sy - 24, sBl, sBd); return; }
        int kk = PLANTS[s.p].kind; bool rock = kk == PK_ROCK || kk == PK_BOULDER;
        plant(s.p, sx, sy, rock ? sRk : PLANTS[s.p].h > 16 ? sPc : sLow, s.h >> 30 & 1);
    };
    for (auto& s : scen) if (!s.block && PLANTS[s.p].h <= 16) drawScen(s);
    // everything standing on it, back to front: work spots, waiting packs, you (or the fight), front plants
    struct Obj { float d; int type, a, b; };   // type 0 spot (a = stop), 1 waiting foe (a = stop, b = foe), 2 front plant (a = cell), 3 actor (a = index)
    std::vector<Obj> ob;
    for (int i = 0; i < (int)R.ev.size(); i++) {
        const RunEvent& e = R.ev[i]; float eu = stripU(e.wx);
        if (eu < k0 - 4 || eu > k1 + 4) continue;
        if (e.kind == EV_WORK) ob.push_back({ spotU(e) + SPOT_V, 0, i, 0 });
        if (i < R.cur || (fight && i == R.cur)) continue;
        if (e.ambush && !(i == R.cur && R.phase == 1)) continue;   // ambushers only jump out when you get there
        for (int f = 0; f < e.nfoe; f++) { if (e.foe[f].hp <= 0) continue; float x, y; foeStand(f, x, y); ob.push_back({ fieldU0(e) + x + y, 1, i, f }); }
    }
    for (int i = 0; i < (int)scen.size(); i++) if (scen[i].block || PLANTS[scen[i].p].h > 16) ob.push_back({ scen[i].u + scen[i].v, 2, i, 0 });
    // wildlife: the place's creatures roaming out past where you walk. You never reach them; they're how
    // exploring spots what lives here. Species you haven't spotted are grey shapes, spotted ones a dull red,
    // and the moment exploring spots a species every one of it out there blinks yellow / blue.
    struct Wild { float u, v; int q; float seed; bool walking, faceL; };
    std::vector<Wild> wild;
    NodePool wpool = nodePool(R.sx, R.sy, R.node);
    if (wpool.ne && wpool.total > 0) {
        for (int k = k0 - 4; k < k1 + 4; k++) {
            u32 h = hash32(seed ^ (u32)(k * 15485863u) ^ 0xa11u); if (h % 5) continue;
            int pick = (int)((h >> 8) % (u32)wpool.total), q = 0;
            for (; q < wpool.ne - 1; q++) { pick -= wpool.e[q].n; if (pick < 0) break; }
            bool back = (h >> 4) & 1; float off = 2.5f + ((h >> 20) % 100) / 100.f * 7.f;
            float sd = (h >> 12 & 1023) / 100.f;
            // roaming: walk to a spot near home, stand there a while, pick the next spot (never onto the path)
            float per = 4.f + (h >> 24 & 7) * .5f, tt = (float)t / per + sd; int seg = (int)floorf(tt); float f = tt - seg;
            auto spot = [&](int s, float& su, float& sv) {
                u32 g = hash32(h ^ (u32)(s * 2654435761u));
                su = k + .5f + ((g & 1023) / 1023.f - .5f) * 6.f;
                float dv = ((g >> 10 & 1023) / 1023.f - .5f) * 4.f;
                sv = back ? tmin(-1.8f, -off + dv) : tmax(SWD + 1.8f, SWD + off + dv);
            };
            float au, av, bu, bv; spot(seg - 1, au, av); spot(seg, bu, bv);
            float m = tclamp(f / .45f, 0.f, 1.f); m = m * m * (3 - 2 * m);   // walk the first ~half, then idle
            wild.push_back({ au + (bu - au) * m, av + (bv - av) * m, q, sd, f < .45f, bu - au - (bv - av) < 0 });
        }
    }
    for (int i = 0; i < (int)wild.size(); i++) ob.push_back({ wild[i].u + wild[i].v, 4, i, 0 });
    if (fight) for (int i = 0; i < na; i++) ob.push_back({ u0 + g_ar.a[i].x + g_ar.a[i].y, 3, i, 0 });
    else ob.push_back({ g_sc.pu + g_sc.pv, 3, 0, 0 });
    std::stable_sort(ob.begin(), ob.end(), [](const Obj& a, const Obj& b) { return a.d < b.d; });
    int scrX[5] = {}, scrY[5] = {};
    for (auto& o : ob) {
        int sx, sy;
        if (o.type == 0) {   // a work spot: a biome piece (a tall marker for landmarks), its icon bobbing over it until done
            const RunEvent& e = R.ev[o.a]; bool done = o.a < R.cur || (R.finished && !R.failed), here = o.a == R.cur && R.phase == 1;
            SXY(spotU(e), SPOT_V, sx, sy);
            u32 h = hash32((u32)o.a * 977 + R.node * 31 + g_seed);
            int piece = e.act == EXPLORE ? 146 : isoPiece(TB, h);
            int shake = here && t - R.pAtk < .15 ? ((int)(t * 60) % 2 ? 1 : -1) : 0;
            isoTile(piece, sx - 16 + shake, sy - 24,done ? shade(kc, .3f) : shade(kc, .75f), shade(kc, .38f));
            if (!done && !here) sprite(actIcon(e.act), sx - 8, sy - 48 + (int)(sinf((float)t * 3 + o.a) * 2), C_TXT);
            if (here && e.reps) for (int r = 0; r < e.reps; r++) fill(sx - e.reps * 5 / 2 + r * 5, sy + 6, 4, 2, r < e.done ? C_HI : C_DIM);
        } else if (o.type == 1) {   // a foe waiting for you, facing back up the strip
            const RunEvent& e = R.ev[o.a]; const Foe& fo = e.foe[o.b]; float x, y; foeStand(o.b, x, y);
            SXY(fieldU0(e) + x, y, sx, sy); int s = fo.big ? 2 : 1, wpx = 16 * s;
            int bob = (int)(sinf((float)t * 3.3f + o.b * 1.7f) * 1.2f);
            for (int k = -wpx / 3; k <= wpx / 3; k++) if (k & 1) px(sx + k, sy, C_BG);
            spriteBig(fo.cr->spr, sx - wpx / 2, sy - wpx + bob, s, fo.big ? C_ORG : C_RED, false);
        } else if (o.type == 2) {   // a scattered block or tall plant, in depth order with everyone else
            drawScen(scen[o.a]);
        } else if (o.type == 4) {   // a wild creature roaming beyond the path
            const Wild& wd = wild[o.a]; const PoolEntry& pe = wpool.e[wd.q];
            SXY(wd.u, wd.v, sx, sy);
            bool seen = mobSeen(R.sx, R.sy, R.node, wd.q), fl = seen && flashing(R.sx, R.sy, R.node, FL_MOB, wd.q);
            int s = pe.big ? 2 : 1, wpx = 16 * s;
            int hop = wd.walking ? (int)(fabsf(sinf((float)t * 10 + wd.seed * 5)) * 2) : 0;   // hops while walking, still while idle
            bool faceL = wd.faceL;   // the way it last walked
            u32 c = fl ? flashCol() : seen ? shade(pe.big ? C_ORG : C_RED, .55f) : C_FRAME;
            for (int k = -wpx / 3; k <= wpx / 3; k++) if (k & 1) px(sx + k, sy, C_BG);
            spriteBig(pe.cr->spr, sx - wpx / 2, sy - wpx - hop, s, c, faceL);
        } else if (!fight) {   // you, walking with a little hop, leaning into whatever you're working on
            SXY(g_sc.pu, g_sc.pv, sx, sy);
            double pa = t - R.pAtk, ph = t - R.pHit; int hop = 0, lx = 0, ly = 0;
            if (R.phase == 0 && !R.finished && t >= R.t0) hop = (int)(fabsf(sinf((float)t * 9)) * 3);
            else if (pa >= 0 && pa < .25) { float s = sinf((float)(pa / .25) * 3.14159f); lx = (int)(s * 6); ly = (int)(s * 3); }
            u32 pc = ph >= 0 && ph < .12 ? C_RED : R.failed ? C_DIM : C_HI;
            int dy = R.failed ? tmin(6, (int)((t - R.endT + 1.2) * 12)) : 0;
            for (int k = -5; k <= 5; k++) if (k & 1) px(sx + k, sy, C_BG);
            spriteBig(PLAYER_SPR, sx - 8 + lx, sy - 16 - hop + ly + dy, 1, pc, false, R.failed && (int)(t * 6) % 2 == 0);
            scrX[0] = sx; scrY[0] = sy - 16 - hop;
        } else {   // the fight: everyone mills about on this stretch of strip and bounces off each other
            RunEvent& e = *fe; int i = o.a; ArenaActor& p = g_ar.a[i]; SXY(u0 + p.x, p.y, sx, sy);
            bool big = i > 0 && e.foe[i - 1].big; int s = big ? 2 : 1, wpx = 16 * s;
            float sp = sqrtf(p.vx * p.vx + p.vy * p.vy); int hop = p.l0 >= 0 ? 3 : sp > .6f ? (int)(fabsf(sinf((float)t * 14 + i)) * 2) : 0;
            scrX[i] = sx; scrY[i] = sy - wpx - hop;
            if (!arenaAlive(e, i, t)) continue;
            for (int k = -wpx / 3; k <= wpx / 3; k++) if (k & 1) px(sx + k, sy, C_BG);
            if (i == 0) {
                double ph = t - R.pHit; u32 pc = ph >= 0 && ph < .15 ? C_RED : R.failed ? C_DIM : C_HI;
                bool faceL = e.nfoe && g_ar.a[1].x - g_ar.a[1].y < p.x - p.y;
                int dy = R.failed ? tmin(6, (int)((t - R.endT + 1.2) * 12)) : 0;
                spriteBig(PLAYER_SPR, sx - 8, sy - 16 - hop + dy, 1, pc, faceL, R.failed && (int)(t * 6) % 2 == 0);
            } else {
                const Foe& fo = e.foe[i - 1]; bool alive = fo.hp > 0; double fd = t - fo.diedT, fh = t - fo.hitT;
                u32 fcol = fh >= 0 && fh < .15 ? C_HI : fo.big ? C_ORG : C_RED;
                bool faceL = g_ar.a[0].x - g_ar.a[0].y < p.x - p.y;
                int dy = alive ? 0 : (int)(fd * 10);
                spriteBig(fo.cr->spr, sx - wpx / 2, sy - wpx - hop + dy, s, fcol, !faceL, !alive && (int)(fd * 12) % 2 == 0);
                if (!alive) fxFill(FX_ARC2, sx - wpx / 2, sy - wpx, wpx, wpx, dimc(C_YEL, (float)(1 - fd / .7) * .8f), 0, (int)(fd * 40));
                else { int bw = wpx; fill(sx - bw / 2, sy - wpx - 5 - hop, bw, 2, shade(C_RED, .25f)); fill(sx - bw / 2, sy - wpx - 5 - hop, tmax(1, bw * fo.hp / tmax(1, fo.mx)), 2, fo.big ? C_ORG : C_RED); }
            }
        }
    }
    // a spark where a blow lands
    for (int i = 0; i < na; i++) {
        double h = i == 0 ? t - R.pHit : t - fe->foe[i - 1].hitT;
        if (h >= 0 && h < .18) { int sx = scrX[i], sy = scrY[i] + 6; for (int k = 0; k < 4; k++) { float a = k * 1.5708f + (float)t * 9; line(sx + (int)(cosf(a) * 3), sy + (int)(sinf(a) * 3), sx + (int)(cosf(a) * 8), sy + (int)(sinf(a) * 8), C_HI, 0); } }
    }
    // floating numbers and finds: over whoever they belong to, or over the work spot
    for (auto& pp : R.pops) {
        double a = t - pp.t; if (a < 0 || a > .8) continue;
        int bx, by;
        if (pp.who >= 0) { if (pp.who >= na) continue; bx = scrX[pp.who]; by = scrY[pp.who] - 8 - (int)pp.wy - (int)(a * 26); }
        else { int sx, sy; SXY(stripU(pp.wx) - 1.4f, SWD * .5f, sx, sy); bx = sx; by = sy - 30 - (int)(pp.wy - 36) - (int)(a * 26); }
        textC(bx + 1, by + 1, pp.s, C_BG); textC(bx, by, pp.s, pp.col);
    }
}
// drawn at half size by drawMapPanel and pixel-doubled, so the sprites keep their chunky look at 1280x720
static void drawRunSceneRaw(int ix, int iy, int iw, int ih, int hx, int hy, int hw, int hh) {
    RunScene& R = g_run; Sector& S = sector(R.sx, R.sy); const Node& n = S.n[R.node]; u32 bc = BD[S.biome].col;
    double t = g_now;
    setClip(ix, iy, iw, ih);
    drawStrip(ix, iy, iw, ih);   // the endless iso strip: walking, work spots and fights all happen on it
    // top: your health and mana, and what's going on
    auto bar = [&](int bx, int by, int bw, float v, float mx, u32 col) {
        fill(bx, by, bw, 5, shade(col, .25f)); if (v > 0) fill(bx, by, tmax(1, (int)(bw * tclamp(v / mx, 0.f, 1.f))), 5, col);
    };
    fill(ix, iy, iw, 27, C_BG);
    text(ix + 4, iy + 2, fmt("%s %d/%d", st.name, (int)st.hp, (int)hpMax()), wounded() ? C_ORG : C_HI);
    bar(ix + 4, iy + 13, 90, st.hp, hpMax(), wounded() ? C_ORG : C_RED);
    bar(ix + 4, iy + 20, 90, st.mp, mpMax(), C_BLU);
    std::string what; u32 wc = C_TXT;
    if (R.failed) { what = "defeated"; wc = C_RED; }
    else if (R.finished) { what = "run complete"; wc = C_GRN; }
    else if (!R.ev.empty()) {
        const RunEvent& e = R.ev[R.cur];
        if (t < R.t0) { what = fmt("resting %ds", (int)(R.t0 - t) + 1); wc = C_GRN; }
        else if (R.phase == 0) what = "on the way...";
        else if (foesAlive(e)) {
            int alive = 0; for (int f = 0; f < e.nfoe; f++) if (e.foe[f].hp > 0) alive++;
            what = fmt("%s%d %s%s", e.ambush ? "ambush! " : "fighting ", alive, e.foe[0].cr->name, alive > 1 ? "s" : ""); wc = C_RED;
        } else if (e.kind == EV_WORK) { what = fmt("%s %d/%d", e.act == GATHER ? "gathering" : e.act == EXPLORE ? "charting" : e.act == SCAV ? "digging" : "trapping", e.done, e.reps); wc = actCol(e.act); }
        else { what = "looting..."; wc = C_YEL; }
    }
    textR(ix + iw - 4, iy + 2, what, wc);
    textR(ix + iw - 4, iy + 13, fmt("kills %d  finds %d", R.kills, R.finds), C_DIM);
    // bottom: the route, one icon per stop
    {
        int nE = (int)R.ev.size(), sp = nE ? tmin(18, (iw - 8) / nE) : 18, rx = ix + iw / 2 - nE * sp / 2;
        fill(ix, iy + ih - 18, iw, 18, C_BG);
        for (int i = 0; i < nE; i++) {
            const RunEvent& e = R.ev[i]; u32 ac = actCol(e.act);
            bool done = i < R.cur || (R.finished && !R.failed), cur = i == R.cur && !R.finished;
            u32 c = R.failed && i == R.cur ? C_RED : done ? shade(ac, .35f) : cur ? ac : dimc(ac, .6f);
            sprite(e.kind == EV_FIGHT || (e.ambush && foesAlive(e) && cur) ? UI_SWORD : actIcon(e.act), rx + i * sp, iy + ih - 17, c, sp < 16);
            if (cur) hline(rx + i * sp, rx + i * sp + (sp < 16 ? 7 : 15), iy + ih - 1, C_HI);
        }
    }
    // the end card
    if (R.failed && t >= R.endT - .4) {
        fill(ix, iy + ih / 2 - 16, iw, 30, C_BG); dashH(ix, ix + iw - 1, iy + ih / 2 - 16, C_RED, 2, 2); dashH(ix, ix + iw - 1, iy + ih / 2 + 13, C_RED, 2, 2);
        textC(ix + iw / 2, iy + ih / 2 - 12, "DEFEATED", C_RED);
        textC(ix + iw / 2, iy + ih / 2 + 1, fmt("the %s was too strong", R.killer.c_str()), C_TXT);
    }
    noClip();
    if (hov(hx, hy, hw, hh)) {
        std::string tp = fmt("a run at this %s\n%d stops: ", KD[n.kind].name, (int)R.ev.size());
        int c[ACT_N] = {}; for (auto& e : R.ev) c[e.act]++;
        bool first = true; for (int a = 0; a < ACT_N; a++) if (c[a]) { tp += fmt("%s%d %s", first ? "" : ", ", c[a], ACT_NAME[a]); first = false; }
        tp += "\nfoes hit back and may ambush you at spots.\nat 0 health the run fails and its finds are lost.";
        if (const Creature* cr = nodeCreature(R.sx, R.sy, R.node)) { Foe f = makeFoe(cr, false, n.level, placeElement(n.kind, sector(R.sx, R.sy).biome)); tp += "\n" + foeStatText(f); g_tipSpr = cr->spr; g_tipSprCol = C_RED; }
        g_tip = tp;
    }
}

static void drawNodeMap(int ax, int ay, int aw, int ah);
static void drawMapPanel(int x, int y, int w, int h) {
    Sector& S = curSec();
    int cy = panel(x, y, w, h, secCode(st.sx, st.sy) + " " + S.name, BD[S.biome].col, "", C_TXT, FR_FANCY);
    Inner in = frameInner(FR_FANCY);
    int ax = x + in.l, ay = cy - 2, aw = w - in.l - in.r, ah = y + h - in.b - ay;   // the area under the title row
    // the node map is drawn at 1x; the run scene at half size and pixel-doubled (chunky like the sprites),
    // with the mouse mapped into that half-size space while drawing so hover and clicks line up
    int z = 1; g_mapZ = z; g_mapAX = ax; g_mapAY = ay;   // both at 1x now (the run scene used to be pixel-doubled)
    int smx = g_in.mx, smy = g_in.my;
    if (z > 1) { g_in.mx = ax + (int)floorf((smx - ax) / (float)z); g_in.my = ay + (int)floorf((smy - ay) / (float)z); }
    if (g_run.on) drawRunSceneRaw(ax, ay, aw / z, ah / z, ax, ay, aw / z, ah / z);
    else drawNodeMap(ax, ay, aw / z, ah / z);
    g_in.mx = smx; g_in.my = smy;
    upscaleInPlace(ax, ay, aw, ah, z);
}
// one leg of a walking route on the node map, kept clear of the place icons at both ends
static void drawRouteLeg(int a, int b, u32 col) {
    Sector& S = curSec(); int ax, ay, bx, by; nodePix(S.n[a], ax, ay); nodePix(S.n[b], bx, by);
    float dx = (float)(bx - ax), dy = (float)(by - ay), L = sqrtf(dx * dx + dy * dy); if (L < 24) return;
    float ux = dx / L, uy = dy / L;
    line(ax + (int)(ux * 11), ay + (int)(uy * 11), bx - (int)(ux * 11), by - (int)(uy * 11), col, 0);
}
static void drawNodeMap(int ax, int ay, int aw, int ah) {
    Sector& S = curSec(); SectorProg& P = curProg();
    g_mapX = ax + 8; g_mapY = ay + 8; g_mapW = aw - 16; g_mapH = ah - 16;
    setClip(ax, ay, aw, ah);
    // ground: the same as the run / combat strip (the biome pattern, faint, on the plain background)
    fill(ax, ay, aw, ah, C_BG);
    patFill(lookP(S, LK_MPAT), ax, ay, aw, ah, lookC(S, LK_MCOL));
    // no decorations on the node map: just the ground, the paths and the places
    noClip();
    // edges
    for (int e = 0; e < S.ne; e++) {
        if (!edgeRevealed(P, e)) continue;
        int ax, ay, bx, by; nodePix(S.n[S.ea[e]], ax, ay); nodePix(S.n[S.eb[e]], bx, by);
        float dx = (float)(bx - ax), dy = (float)(by - ay), L = sqrtf(dx * dx + dy * dy); if (L < 24) continue;
        float ux = dx / L, uy = dy / L;
        bool both = (P.nodeVisited >> S.ea[e] & 1) && (P.nodeVisited >> S.eb[e] & 1);
        line(ax + (int)(ux * 11), ay + (int)(uy * 11), bx - (int)(ux * 11), by - (int)(uy * 11), both ? C_DIM : dimc(C_DIM, .8f), both ? 0 : 2);
    }
    // the rest of a multi-stop walk you're on
    if (st.traveling && g_routeN > 0) {
        int prev = st.travTo;
        for (int k = g_routeI; k < g_routeN; k++) { drawRouteLeg(prev, g_route[k], C_TXT); prev = g_route[k]; }
    }
    // nodes
    int hover = -1, revealAt = -1;
    for (int i = 0; i < S.nn; i++) {
        if (!nodeSeen(S, P, i)) continue;
        const Node& n = S.n[i]; int nx, ny; nodePix(n, nx, ny);
        bool vis = P.nodeVisited >> i & 1;
        bool here = i == st.node && !st.traveling;
        if (hov(nx - 10, ny - 10, 21, 21)) hover = i;
        // the place you're stopping at for the first time shows what it is (its name pops up over it, below)
        double revT = st.traveling && i == st.travTo && travelReveals() ? g_now - (st.travEnd - REVEAL_PAUSE) : -1;
        if (revT >= 0) vis = true;
        u32 c = n.kind == NK_EXIT ? C_CYN : vis ? KD[n.kind].col : C_ORG;
        if (here) c = C_HI;
        const Creature* cr = nodeCreature(st.sx, st.sy, i);
        if (vis && n.kind == NK_DEN && cr) sprite(cr->spr, nx - 8, ny - 8, here ? C_HI : c);   // dens show the beast that lives there
        else if (vis || n.kind == NK_EXIT) icon(kindIcon(n.kind), nx - 8, ny - 8, c);
        else textC(nx + 1, ny - 6, "?", c);
        if (vis && n.kind != NK_EXIT && P.charted[i] >= 100 && nodeHasActs(n)) { px(nx, ny + 10, C_CYN); px(nx - 2, ny + 10, C_CYN); px(nx + 2, ny + 10, C_CYN); }
        if (revT >= 0) revealAt = i;
    }
    // the reveal popup: the new place's name rises over it in a little box
    if (revealAt >= 0) {
        const Node& n = S.n[revealAt]; int nx, ny; nodePix(n, nx, ny);
        double rt = g_now - (st.travEnd - REVEAL_PAUSE);
        std::string nm = nodeName(st.sx, st.sy, revealAt, KD[n.kind].name);
        int tw = textW(nm) + 10, rise = (int)(tmin(1.0, rt / .2) * 6), bx = tclamp(nx - tw / 2, g_mapX - 4, g_mapX + g_mapW + 4 - tw), by = ny - 30 - rise;
        fill(bx, by, tw, 14, C_BG); box(bx, by, tw, 14, rt < .15 ? C_HI : KD[n.kind].col);
        textC(bx + tw / 2, by + 2, nm, rt < .15 ? C_HI : C_TXT);
    }
    // the player: the selection-corner icon around the node you're at, an @ while walking
    {
        int px_, py_;
        if (st.traveling) {
            int ax, ay, bx, by; nodePix(S.n[st.travFrom], ax, ay); nodePix(S.n[st.travTo], bx, by);
            // to a new place: walk to just short of it, then stand there while it reveals itself
            bool rev = travelReveals(); double walkEnd = rev ? st.travEnd - REVEAL_PAUSE : st.travEnd;
            float L = sqrtf((float)((bx - ax) * (bx - ax) + (by - ay) * (by - ay))), stopF = rev && L > 1 ? tmax(0.f, 1.f - 20.f / L) : 1.f;
            float t = (float)tclamp((g_now - st.travStart) / tmax(1e-3, walkEnd - st.travStart), 0.0, 1.0) * stopF;
            px_ = ax + (int)((bx - ax) * t); py_ = ay + (int)((by - ay) * t);
            // you, walking: an adventurer from goochie's creature sheet, bobbing along
            int bob = g_now >= walkEnd ? 0 : ((int)(g_now * 6) & 1) ? -1 : 0;   // still while it reveals
            // goochie's model faces right: mirror it when the path heads left
            bool faceL = bx < ax; g_mapFaceL = faceL;
            for (int d = 0; d < 4; d++) spriteBig(PLAYER_SPR, px_ - 8 + DX[d], py_ - 9 + bob + DY[d], 1, C_BG, faceL);   // a dark outline, not a box
            spriteBig(PLAYER_SPR, px_ - 8, py_ - 9 + bob, 1, C_HI, faceL);
        } else {
            nodePix(S.n[st.node], px_, py_);
            // while hunting, the prey hops about next to you
            const Creature* cr = nodeCreature(st.sx, st.sy, st.node);
            if (st.running && st.alloc[HUNT] > 0 && cr) {
                int hop = ((int)(g_now * 4) % 4 == 0) ? -2 : 0, side = px_ + 30 < g_mapX + g_mapW ? 14 : -30;
                for (int d = 0; d < 4; d++) sprite(cr->spr, px_ + side + DX[d], py_ - 8 + hop + DY[d], C_BG);   // outline, not a box
                sprite(cr->spr, px_ + side, py_ - 8 + hop, C_RED);
            }
            // you, always visible: standing right on the place (where the walk ended), still facing the way you walked
            {
                int sx = px_ - 8, sy = py_ - 9;
                bool faceL = g_mapFaceL;
                int idle = ((int)(g_now * 2) & 1) ? -1 : 0;
                for (int d = 0; d < 4; d++) spriteBig(PLAYER_SPR, sx + DX[d], sy + idle + DY[d], 1, C_BG, faceL);
                spriteBig(PLAYER_SPR, sx, sy + idle, 1, C_HI, faceL);
            }
            int pulse = ((int)(g_now * 3) & 1) ? 0 : 1;
            for (int q = 0; q < 4; q++) {
                int ox = q & 1 ? px_ + 3 + pulse : px_ - 11 - pulse, oy = q >> 1 ? py_ + 3 + pulse : py_ - 11 - pulse;
                for (int r = 0; r < 8; r++) for (int cc = 0; cc < 8; cc++) if (ICONS[IC_CURSOR][(q >> 1 ? 8 : 0) + r] >> ((q & 1 ? 8 : 0) + cc) & 1) px(ox + cc, oy + r, C_YEL);
            }
        }
    }
    g_mapHover = hover;
    if (hover >= 0) {
        const Node& n = S.n[hover]; int nx, ny; nodePix(n, nx, ny);
        bool vis = P.nodeVisited >> hover & 1; std::string why; bool can = hover != st.node && canTravel(hover, &why);
        if (hover != st.node) box(nx - 10, ny - 10, 21, 21, can ? C_HI : C_FRAME);
        int rt[MAXN], rn = can ? findRoute(routeFrom(), hover, rt) : 0;
        if (rn > 0) {   // the way you'd walk, lit up
            int prev = routeFrom();
            for (int k = 0; k < rn; k++) { drawRouteLeg(prev, rt[k], C_HI); prev = rt[k]; }
        }
        if (n.kind == NK_EXIT) {
            int tx = st.sx + DX[n.exitDir], ty = st.sy + DY[n.exitDir]; bool known = st.sec[tx][ty].visited;
            g_tip = fmt("path to %s", secCode(tx, ty).c_str()) + (known ? std::string(" ") + sector(tx, ty).name : std::string("\nunexplored"));
        } else if (vis) {
            g_tip = fmt("%s\n(details in the node window below)", nodeName(st.sx, st.sy, hover, KD[n.kind].name).c_str());
        } else g_tip = "unexplored\nwalk there to see what it is";
        if (hover == st.node) g_tip += "\n(you are here)";
        else if (can) g_tip += rn > 1 ? fmt("\n\nclick to walk there (%d stops)", rn) : std::string("\n\nclick to walk there");
        else g_tip += "\n\n" + why;
        if (hover != st.node && clickIn(nx - 10, ny - 10, 21, 21)) { if (can) startTravel(hover); else { logLine(C_RED, why); sfx(SFX_ERR); } }
    }
}

// the run bar along the bottom of the node window (one row, 16px): walking progress on the road, "cross" at a
// sector path, or start / progress + stop with focus, auto and repeat where there's work to do
static void drawRunBar(int x, int ry, int w) {
    Sector& S = curSec(); SectorProg& P = curProg(); const Node& n = curNode();
    if (st.traveling) {
        int dest = routeDest(), stops = routeStopsLeft();
        const Node& to = S.n[dest]; bool vis = P.nodeVisited >> dest & 1;
        std::string s = fmt("%swalking to %s", st.autoEx ? "auto: " : "", to.kind == NK_EXIT ? "the sector edge" : vis ? nodeName(st.sx, st.sy, dest, KD[to.kind].name).c_str() : "somewhere new");
        if (stops > 0) s += fmt(" (+%d)", stops);
        text(x, ry + 3, s, st.autoEx ? C_CYN : C_TXT);
        int bx = x + textW(s) + 8, bw = w - (bx - x) - (st.autoEx ? 110 : 44);
        float t = (float)tclamp((g_now - st.travStart) / (st.travEnd - st.travStart), 0.0, 1.0);
        if (bw > 20) eqBar(bx, ry + 4, bw, t, C_HI);
        textR(x + w - (st.autoEx ? 66 : 0), ry + 3, timeStr(st.travEnd - g_now), C_TXT);
        return;
    }
    if (n.kind == NK_EXIT) {
        int tx = st.sx + DX[n.exitDir], ty = st.sy + DY[n.exitDir];
        if (btn(x, ry, 60, 16, "cross", true, C_CYN)) crossExit();
        text(x + 68, ry + 3, fmt("a path leads %s to %s", n.exitDir == 0 ? "north" : n.exitDir == 1 ? "east" : n.exitDir == 2 ? "south" : "west", secCode(tx, ty).c_str()), C_TXT);
        return;
    }
    if (!nodeHasActs(n)) { text(x, ry + 3, "pick a place on the map to walk there", C_DIM); return; }
    int rx = x + w;   // the rep and auto buttons are gone; the bar runs to the right edge
    if (st.running) {
        std::string c = fmt("%d/%d", tmin(g_run.cur + 1, (int)g_run.ev.size()), (int)g_run.ev.size());
        textR(rx, ry + 3, c, C_TXT);
        eqBar(x, ry + 4, rx - textW(c) - 6 - x, runProgress(), C_HI);
        return;
    }
    std::string why; bool can = canStartRun(&why);
    // the start button sits at the right, its label in goochie's Alkhemikal font
    const PixFont& AF = g_alkOk ? g_pfAlk : g_pf;
    int capH = tmax(AF.capH, 6), bh = tmax(16, capH + 8), bw = textWAlk("start") + 18, bx = rx - bw, by = ry + 16 - bh;
    bool hv = can && hov(bx, by, bw, bh);
    u32 col = !can ? C_DIM : hv ? C_HI : C_GREY;   // the character tabs' colours: grey, white on hover
    u32 fc = !can ? shade(C_FRAME, .7f) : hv ? C_HI : C_FRAME;
    if (!frame9(FR_BUTTON, bx, by, bw, bh, fc)) box(bx, by, bw, bh, fc);
    textAlk(bx + (bw - textWAlk("start")) / 2, by + (bh - capH) / 2, "start", col);
    if (can && clickIn(bx, by, bw, bh)) toggleRun();
    if (hov(bx, by, bw, bh)) g_tip = can ? fmt("start the run (space)\n%d stop%s, one per point of energy assigned (%d/%d).\nfoes hit back. at 0 health the run fails and its finds are lost.", allocSum(), allocSum() == 1 ? "" : "s", allocSum(), focusMax()) : why;
    float ym = yieldMul() * (P.charted[st.node] >= 100 ? 1.1f : 1.f);
    if (ym != 1.f) { text(x, ry + 3, fmt("x%.2f", ym), C_GRN); if (hov(x, ry, 40, 16)) g_tip = fmt("yield x%.2f\n(charted 100%% gives +10%%, clovers +25%%)", ym); }
    else if (!can) text(x, ry + 3, fitText(why, bx - 8 - x), C_DIM);
}

// ---- the node window: a preview of the node you point at (or stand on), plus the shop and trade ----
static void drawNodePreview(int x, int y, int w, int h, int cy) {
    Sector& S = curSec(); SectorProg& P = curProg();
    int i = g_mapHover >= 0 ? g_mapHover : st.node; const Node& n = S.n[i]; const KindDef& k = KD[n.kind];
    bool vis = P.nodeVisited >> i & 1, here = i == st.node && !st.traveling;
    // (no picture box any more: the text fills the window)
    const Creature* cr = vis ? nodeCreature(st.sx, st.sy, i) : nullptr;
    (void)h;
    // the text
    int tx = x + 8, tw = x + w - 8 - tx, ry = cy;
    std::string tag = !here && g_mapHover >= 0 ? "pointing at" : "";
    if (!tag.empty() && (n.kind == NK_EXIT || !vis || !nodeHasActs(n))) textR(x + w - 8, ry, tag, C_TXT);
    if (n.kind == NK_EXIT) {
        int sx = st.sx + DX[n.exitDir], sy = st.sy + DY[n.exitDir]; bool known = st.sec[sx][sy].visited;
        text(tx, ry, fmt("path to %s", secCode(sx, sy).c_str()), C_TXT); ry += LH + 4;
        if (known) { text(tx, ry, fmt("%s, %s", sector(sx, sy).name, BD[sector(sx, sy).biome].name), C_TXT); ry += LH; }
        else { text(tx, ry, "unexplored land", C_TXT); ry += LH; }
        text(tx, ry, "walk here, then cross to enter the next sector", C_DIM);
        return;
    }
    if (!vis) {
        text(tx, ry, "unexplored", C_TXT); ry += LH + 4;
        for (auto& l : wrapText("you can see a path leads here, but not what's there. walk to it to find out.", tw)) { text(tx, ry, l, C_DIM); ry += LH; }
        return;
    }
    // the place's own name (it ends in or contains its kind; places don't say their level; titles are uncoloured)
    text(tx, ry, nodeName(st.sx, st.sy, i, k.name), C_TXT);
    // charted % on the title row (the "you are here" tag and the blurb line are gone)
    if (nodeHasActs(n)) {
        int ex = textR(x + w - 8, ry, fmt("charted %d%%", P.charted[i]), P.charted[i] >= 100 ? C_CYN : C_TXT);
        (void)ex;
        if (!tag.empty()) textR(x + w - 8 - textW(fmt("charted %d%%", P.charted[i])) - 10, ry, tag, C_TXT);
    }
    ry += LH + 2;
    ry += 4; dashH(tx, x + w - 8, ry, C_FRAME); ry += 5;
    if (!nodeHasActs(n)) {
        if (isShop(n)) { text(tx, ry, fmt("a shop (tier %d): see the shop tab", n.kind == NK_TOWN ? 2 : tmin(5, 2 + S.level / 3)), C_YEL); ry += LH; }
        text(tx, ry, "rest here to refill health and mana", C_GRN);
        return;
    }
    // a column per activity: its name and efficiency, your focus on it (- n +, at the place you're on),
    // then each find on its own line, ? until you've found it here
    int acts[ACT_N], na = 0; for (int a = 0; a < ACT_N; a++) if (k.rich[a] > 0) acts[na++] = a;
    if (!na) return;
    // the focus split as a triangle on the right, drawn like the character's stat chart:
    // one axis per activity (hunt top, gather bottom right, explore bottom left), the corner = all your focus on it
    const int TRI_W = 150;
    {
        static const int TA[3] = { HUNT, GATHER, EXPLORE };
        const float tcx = (float)(x + w - 8 - TRI_W / 2), tcy = (float)ry + 62, R = 44;
        float vx[3], vy[3];
        for (int q = 0; q < 3; q++) { float an = (-90 + 120 * q) * 3.14159265f / 180; vx[q] = cosf(an); vy[q] = sinf(an); }
        for (int ring = 1; ring <= 3; ring++) {
            float r = R * ring / 3;
            for (int q = 0; q < 3; q++) { int j = (q + 1) % 3; line((int)(tcx + vx[q] * r), (int)(tcy + vy[q] * r), (int)(tcx + vx[j] * r), (int)(tcy + vy[j] * r), ring == 3 ? C_FRAME : shade(C_FRAME, .6f), ring == 3 ? 0 : 2); }
        }
        for (int q = 0; q < 3; q++) line((int)tcx, (int)tcy, (int)(tcx + vx[q] * R), (int)(tcy + vy[q] * R), shade(C_FRAME, .6f), 2);
        int fm = tmax(1, focusMax());
        float px_[3], py_[3];
        for (int q = 0; q < 3; q++) { float t = tclamp((float)st.alloc[TA[q]] / fm, .02f, 1.f); px_[q] = tcx + vx[q] * R * t; py_[q] = tcy + vy[q] * R * t; }
        if (allocSum() > 0) {
            fillPoly(px_, py_, 3, C_HI, true);
            for (int q = 0; q < 3; q++) { int j = (q + 1) % 3; line((int)px_[q], (int)py_[q], (int)px_[j], (int)py_[j], C_HI, 0); }
            for (int q = 0; q < 3; q++) fill((int)px_[q] - 1, (int)py_[q] - 1, 3, 3, C_HI);
        }
        // labels at the corners: name and points
        for (int q = 0; q < 3; q++) {
            int lx = (int)(tcx + vx[q] * (R + 4)), ly = (int)(tcy + vy[q] * (R + 4));
            std::string s = fmt("%s %d", ACT_NAME[TA[q]], st.alloc[TA[q]]);
            u32 lc = k.rich[TA[q]] > 0 ? C_TXT : C_DIM;
            if (q == 0) textC(lx + 1, ly - 11, s, lc);
            else if (q == 1) textR(lx + 6, ly + 1, s, lc);
            else text(lx - 6, ly + 1, s, lc);
        }
        if (hov((int)tcx - 60, (int)tcy - 56, 120, 100)) {
            std::string t = fmt("energy split (%d / %d)\neach corner is all your energy on one activity", allocSum(), focusMax());
            for (int q = 0; q < 3; q++) t += fmt("\n%s %d", ACT_NAME[TA[q]], st.alloc[TA[q]]);
            g_tip = t;
        }
    }
    int colW = (x + w - 8 - tx - TRI_W) / na, top = ry;
    for (int c = 0; c < na; c++) {
        int a = acts[c], cx = tx + c * colW, yy = top; EffInfo e = effOf(a, n);
        text(cx, yy, ACT_NAME[a], actCol(a));
        textR(cx + colW - 10, yy, fmt("%d%%", (int)(e.eff * 100)), e.eff < .5f ? C_RED : e.eff < .9f ? C_YEL : C_GRN);
        if (hov(cx, yy - 2, colW - 4, LH + 2)) {
            g_tip = fmt("%s at this %s\npower %.1f = %d skill + %d gear + %d buffs\nefficiency %d%%", ACT_NAME[a], k.name, e.power, e.skill, e.gear, e.buff, (int)(e.eff * 100));
            if (!e.warn.empty()) g_tip += "\n" + e.warn + ": power is cut hard";
            if (a == EXPLORE) g_tip += "\nalso charts the node, which reveals paths";
            if (a == HUNT) { NodePool pool = nodePool(st.sx, st.sy, i); g_tip += fmt("\n\n%d creatures live here\neach hunt tick: %d%% chance to find one (%d ticks a stop)\neach work tick: %d%% chance to be jumped", pool.total, (int)lroundf(100 * tickChance(pool, TICK_HUNT_MUL)), HUNT_TICKS, (int)lroundf(100 * tickChance(pool, TICK_WORK_MUL))); }
        }
        yy += LH + 1;
        if (here) {
            if (chBtn(cx, yy, 12, 12, "-", !st.running && st.alloc[a] > 0)) addPoint(a, -1);
            textC(cx + 21, yy + 1, fmt("%d", st.alloc[a]), st.alloc[a] ? C_HI : C_DIM);
            if (chBtn(cx + 30, yy, 12, 12, "+", !st.running && allocSum() < focusMax())) addPoint(a, 1);
            if (hov(cx, yy, 42, 12)) g_tip = fmt("energy on %s: %d stop%s on the route\nkey %d adds one, shift+%d takes one off", ACT_NAME[a], st.alloc[a], st.alloc[a] == 1 ? "" : "s", a + 1, a + 1);
            yy += 14;
        }
        dashH(cx, cx + colW - 10, yy, C_FRAME); yy += 4;
        if (a == HUNT) {
            // the hunt column lists the place's creature pool, most numerous first, with each one's share of
            // the population; "?" until you've seen it here (exploring spots it, or you meet it in a fight)
            NodePool pool = nodePool(st.sx, st.sy, i);
            for (int q = 0; q < pool.ne && yy < y + h - LH - 4; q++) {
                const PoolEntry& pe = pool.e[q];
                int bi = beastIdx(pe.cr); bool got = mobSeen(st.sx, st.sy, i, q);
                int pct = (int)lroundf(100.f * pe.n / tmax(1, pool.total));
                bool fl = got && flashing(st.sx, st.sy, i, FL_MOB, q);
                text(cx, yy, got ? fitText(pe.cr->name, colW - 40) : "?", fl ? flashCol() : got ? (pe.big ? C_ORG : C_TXT) : C_DIM);
                if (got) textR(cx + colW - 10, yy, fmt("%d%%", pct), fl ? flashCol() : C_GREY);
                if (hov(cx, yy - 1, colW - 4, LH)) {
                    if (!got) g_tip = "something lives here\nexplore to spot it, or meet it on a hunt";
                    else {
                        std::string t = fmt("%s%s\n%d of the %d creatures here (%d%%)\nkilled %u (anywhere)", pe.cr->name, pe.big ? " (big beast)" : "", pe.n, pool.total, pct, bi >= 0 ? st.kills[bi] : 0);
                        if (const LootTable* lt = lootOf(pe.cr->name)) { t += "\ndrops:"; for (auto& l : lt->lines) t += fmt("\n  %s  %d%%", IT[l.item].name.c_str(), (int)(l.pct + .5f)); }
                        g_tip = t; g_tipSpr = pe.cr->spr; g_tipSprCol = pe.big ? C_ORG : C_RED;
                    }
                }
                yy += LH;
            }
            if (!e.warn.empty() && yy < y + h - LH - 4) text(cx, yy + 2, fitText(e.warn, colW - 10), C_RED);
            continue;
        }
        // the spot you work here (the pond, the forest...), red when something holds you back; the reason is in the hover
        if (a == GATHER || !e.warn.empty()) {   // gather always names its spot; the others only when held back
            const char* spot = KD[n.kind].name; bool bad = !e.warn.empty();
            text(cx, yy, fitText(spot, colW - 10), bad ? C_RED : C_TXT);
            if (hov(cx, yy - 1, colW - 4, LH)) g_tip = bad ? fmt("%s\n%s: %s power is cut hard", spot, e.warn.c_str(), ACT_NAME[a]) : fmt("%s\nnothing holding you back here", spot);
            yy += LH;
        }
        if (a == EXPLORE) {
            // what exploring turns up here: the place's lore lines (? until read) and, once found, its dungeon entrance
            if (nodeHasDungeon(st.sx, st.sy, i) && dungeonFound(st.sx, st.sy, i)) {
                text(cx, yy, "dungeon entrance", flashing(st.sx, st.sy, i, FL_DUNGEON, 0) ? flashCol() : C_ORG);
                if (hov(cx, yy - 1, colW - 4, LH)) g_tip = "a dungeon entrance\nfound by exploring here.\n(dungeons can't be entered yet)";
                yy += LH;
            }
            for (int id : nodeLore(st.sx, st.sy, i)) {
                if (yy >= y + h - LH - 4) break;
                bool got = loreRead(id);
                text(cx, yy, got ? "lore" : "?", got && flashing(st.sx, st.sy, i, FL_LORE, id) ? flashCol() : got ? C_YEL : C_DIM);
                if (hov(cx, yy - 1, colW - 4, LH)) {
                    if (got) { std::string t; for (auto& l : wrapText(LORE[id].text, 220)) t += (t.empty() ? "" : "\n") + l; g_tip = t; }
                    else g_tip = "something to learn here\nexplore to find it";
                }
                yy += LH;
            }
            // hidden paths: one "?" however many there are (found ones show on the map, so they aren't listed)
            bool hidP = pathsHidden(st.sx, st.sy, i);
            if (hidP && yy < y + h - LH - 4) {
                text(cx, yy, "?", C_DIM);
                if (hov(cx, yy - 1, colW - 4, LH)) g_tip = "a path out of here is still hidden\nexplore here to find it";
                yy += LH;
            }
            // how much is still hidden here (without saying what)
            int left = hidP ? 1 : 0; NodePool pool = nodePool(st.sx, st.sy, i);
            for (int q = 0; q < pool.ne; q++) left += !mobSeen(st.sx, st.sy, i, q);
            auto gf = nodeFinds(st.sx, st.sy, i, GATHER); for (int q = 0; q < (int)gf.size(); q++) left += !isFound(st.sx, st.sy, i, GATHER, q);
            for (int id : nodeLore(st.sx, st.sy, i)) left += !loreRead(id);
            left += nodeHasDungeon(st.sx, st.sy, i) && !dungeonFound(st.sx, st.sy, i);
            if (yy < y + h - LH - 4) {
                if (left) text(cx, yy + 2, "still hidden here", C_GREY);
                if (left && hov(cx, yy + 1, colW - 4, LH)) g_tip = fmt("each survey rolls a chance for everything\nyou haven't found here yet:\ncreatures %d%%, gather spots %d%%, lore %d%%\n(common things are found sooner)", (int)lroundf(DISC_MOB * 100), (int)lroundf(DISC_GATHER * 100), (int)lroundf(DISC_LORE * 100));
            }
            continue;
        }
        auto finds = nodeFinds(st.sx, st.sy, i, a);
        for (int q = 0; q < (int)finds.size() && yy < y + h - LH - 4; q++) {
            bool got = isFound(st.sx, st.sy, i, a, q);
            bool fl = got && flashing(st.sx, st.sy, i, a == GATHER ? FL_GATHER : 10 + a, q);
            text(cx, yy, got ? fitText(IT[finds[q]].name, colW - 10) : "?", fl ? flashCol() : got ? (IT[finds[q]].rare ? C_ORG : C_TXT) : C_DIM);
            if (got && hov(cx, yy - 1, colW - 4, LH)) g_tip = itemTip(finds[q]);
            yy += LH;
        }
    }
}
static void drawNodeWindow(int x, int y, int w, int h) {
    pframe(FR_LOG, x, y, w, h, C_FRAME);
    Inner in = frameInner(FR_LOG);
    int hy = y + in.t + 2, tx = x + in.l + 3;
    // just the node now (the shop and trade tabs are gone; drawShop / drawTrade are kept but unused)
    iconForText(UI_MAP, tx, hy, C_HI); text(tx + 10, hy, "node", C_HI);
    if (hov(tx - 3, hy - 1, textW("node") + 16, LH + 1)) g_tip = "the node you point at on the map (or the one you're on)";
    dashH(x + in.l + 1, x + w - in.r - 2, hy + LH + TITLE_PAD, shade(C_FRAME, .7f), 1, 1);
    int cy = hy + LH + 4 + TITLE_PAD;
    // every tab keeps the run bar (start / stop / walking / cross, auto, repeat) along the bottom
    int barY = y + h - in.b - 18;
    drawNodePreview(x, y, w, barY - 4 - y, cy);
    drawRunBar(x + in.l + 4, barY, w - in.l - in.r - 8);
}

// which icon a log line gets, from what it's about
static int logIcon(const std::string& s) {
    auto has = [&](const char* k) { return s.find(k) != std::string::npos; };
    auto starts = [&](const char* k) { return s.rfind(k, 0) == 0; };
    if (has("level") || has("skill is now")) return UI_STAR;
    if (has("defeated") || has("too much for you")) return UI_SHIELD;
    if (has("wounded") || has("hurt") || has("rest")) return UI_HEART;
    if (has("mana")) return UI_BOLT;
    if (starts("hunt")) return UI_SWORD;
    if (starts("gather")) return UI_AXE;
    if (starts("explore")) return UI_GLASS;
    if (starts("scavenge")) return UI_SHOVEL;
    if (has("bought") || has("sold") || has("gold") || has("not enough")) return UI_COIN;
    if (starts("used") || has("wore off") || has("extended") || has("buff")) return UI_POTION;
    if (has("equipped")) return UI_GEAR;
    if (has("found") || has("discovered") || has("entered")) return UI_MAP;
    return UI_DOT;
}
// the log, drawn as the chat window's 4th tab: rows from cy down to y+h
static void drawLogLines(int x, int y, int w, int h, int cy) {
    int rows = (y + h - cy) / LH;
    int maxS = tmax(0, (int)g_log.size() - rows);
    g_logScroll = tclamp(g_logScroll + wheelIn(x, cy, w, y + h - cy), 0, maxS);
    int start = tmax(0, (int)g_log.size() - rows - g_logScroll);
    for (int r = 0; r < rows && start + r < (int)g_log.size(); r++) {
        const LogLine& l = g_log[start + r];
        bool newest = start + r == (int)g_log.size() - 1 && !g_logScroll;
        bool hv = hov(x + 2, cy + r * LH, w - 4, LH);
        std::string s = fitText(l.s, w - 22);
        u32 c = newest || hv ? l.col : dimc(l.col, .75f);
        sprite(logIcon(l.s), x + 5, cy + r * LH + 2, c, true);
        text(x + 16, cy + r * LH, s, c);
        if (hv && s != l.s) g_tip = l.s;
    }
    if (g_logScroll) textR(x + w - 6, y + h - LH, fmt("scrolled %d", g_logScroll), C_DIM);
}

// ---------------- right column ----------------
static void drawWorld(int x, int y, int w, int h) {
    int cy = panel(x, y, w, h, "world", C_TXT, secCode(st.sx, st.sy), C_HI, FR_WORLD);
    int gy = cy + 12, cw = (w - 40) / WORLD, ch = tmin(cw, (y + h - 8 - gy) / WORLD), gx = x + 24;
    for (int i = 0; i < WORLD; i++) { char s[2] = { (char)('A' + i), 0 }; textC(gx + i * cw + cw / 2 + 1, gy - 14, s, C_DIM); textR(gx - 4, gy + i * ch + 1, fmt("%d", i + 1), C_DIM); }
    for (int i = 0; i <= WORLD; i++) { dotH(gx, gx + WORLD * cw, gy + i * ch, shade(C_FRAME, .7f)); dotV(gx + i * cw, gy, gy + WORLD * ch, shade(C_FRAME, .7f)); }   // the world grid stays dotted
    for (int sy = 0; sy < WORLD; sy++) for (int sx = 0; sx < WORLD; sx++) {
        int cx = gx + sx * cw, cyy = gy + sy * ch;
        bool vis = st.sec[sx][sy].visited, here = sx == st.sx && sy == st.sy, adj = false;
        for (int d = 0; d < 4; d++) { int nx = sx + DX[d], ny = sy + DY[d]; if (nx >= 0 && ny >= 0 && nx < WORLD && ny < WORLD && st.sec[nx][ny].visited) adj = true; }
        // visited land is textured with its biome's pattern; unknown land gets a faint fog pattern
        if (vis) {
            const Sector& WS = sector(sx, sy); int b = WS.biome; bool own = WS.look[LK_WCOL] >= 0;
            u32 wc = own ? lookC(WS, LK_WCOL) : dimc(BD[b].col, here ? .45f : .3f);
            if (here) fill(cx + 1, cyy + 1, cw - 1, ch - 1, own ? dimc(wc, .4f) : shade(BD[b].col, .18f));
            patFill(lookP(WS, LK_WPAT), cx + 1, cyy + 1, cw - 1, ch - 1, wc);
        }
        else if (adj) patFill(PAT_FOG, cx + 1, cyy + 1, cw - 1, ch - 1, shade(C_FRAME, .8f), true);
        if (here) box(cx, cyy, cw + 1, ch + 1, C_HI);
        if (vis) {
            Sector& S = sector(sx, sy);
            textC(cx + cw / 2 + 1, cyy + ch / 2 - 5, fmt("%c", BD[S.biome].letter), here ? C_HI : BD[S.biome].col);
        } else if (adj) textC(cx + cw / 2 + 1, cyy + ch / 2 - 5, "?", C_DIM);
        else px(cx + cw / 2, cyy + ch / 2, C_FRAME);
        if (hov(cx, cyy, cw, ch)) {
            if (!here) box(cx, cyy, cw + 1, ch + 1, C_TXT);
            if (vis) { Sector& S = sector(sx, sy); g_tip = fmt("%s %s\n%s", secCode(sx, sy).c_str(), S.name, BD[S.biome].name); int nv = 0; for (int i = 0; i < S.nn; i++) nv += st.sec[sx][sy].nodeVisited >> i & 1; g_tip += fmt("\n%d/%d places visited", nv, S.nn); if (here) g_tip += "\n(you are here)"; }
            else if (adj) g_tip = fmt("%s\nunexplored\nreach it through a path (X) at a sector edge", secCode(sx, sy).c_str());
            else g_tip = fmt("%s\nunknown", secCode(sx, sy).c_str());
        }
    }
    if (hov(x, y, w, 17)) g_tip = "the world: 8x8 sectors\nletter = land\nw woods  m meadow  f marsh  c crags\nh caverns  r ruins  s coast  a ashland";
}

static void drawChat(int x, int y, int w, int h) {
    pframe(FR_PANEL, x, y, w, h, C_FRAME);
    // channel tabs sit in the top border; the open one is bright, unread ones light up yellow
    // channel tabs get their own header row inside the frame (not on the border)
    Inner in = frameInner(FR_PANEL);
    int hy = y + in.t + 2, tx = x + in.l + 3;
    static const int CH_ICON[4] = { UI_BUBBLE, UI_SHIELD, UI_COIN, UI_DOT };
    static long long logSeen = 0;
    bool logNew = g_logTotal != logSeen;
    for (int c = 0; c < 4; c++) {
        std::string s = c == 3 ? "log" : CH_NAME[c];
        int tw = textW(s) + 10;
        bool hv = hov(tx - 3, hy - 1, tw + 6, LH + 1);
        bool unread = c == 3 ? logNew : g_unread[c] > 0;
        (void)unread;
        u32 col = g_chatTab == c ? C_HI : hv ? C_TXT : C_GREY;   // tabs: the open one is white, nothing else
        iconForText(CH_ICON[c], tx, hy, col); text(tx + 10, hy, s, col);
        if (hv) g_tip = c == 0 ? "global chat (simulated for now)" : c == 1 ? "guild chat: <moss & bone>" : c == 2 ? "trade chat" : "log: everything that happened to you";
        if (clickIn(tx - 3, hy - 1, tw + 6, LH + 1)) { g_chatTab = c; if (c < 3) g_unread[c] = 0; g_chatScroll = 0; g_logScroll = 0; sfx(SFX_CLICK); }
        tx += tw + 12;
    }
    dashH(x + in.l + 1, x + w - in.r - 2, hy + LH + TITLE_PAD, shade(C_FRAME, .7f), 1, 1);
    if (g_chatTab == 3) {   // the log fills the window; no input line
        logSeen = g_logTotal;
        drawLogLines(x + in.l - 2, y, w - in.l - in.r + 4, h - in.b - 2, hy + LH + 4 + TITLE_PAD);
        return;
    }
    g_unread[g_chatTab] = 0;
    int ib = y + h - in.b - 13;
    dashH(x + in.l + 1, x + w - in.r - 2, ib - 3, C_FRAME);
    // messages, newest at the bottom
    std::vector<std::pair<std::string, int>> lines;   // text, name length in chars (0 for continuation lines)
    for (auto& m : g_chat) if (m.ch == g_chatTab) {
        auto wl = wrapText(m.who + ": " + m.text, w - 22);
        for (size_t i = 0; i < wl.size(); i++) lines.push_back({ wl[i], i == 0 ? (int)m.who.size() + 1 : 0 });
    }
    int top = hy + LH + 4 + TITLE_PAD, rows = (ib - 4 - top) / LH;
    int maxS = tmax(0, (int)lines.size() - rows);
    g_chatScroll = tclamp(g_chatScroll + wheelIn(x, top, w, ib - top), 0, maxS);
    int start = tmax(0, (int)lines.size() - rows - g_chatScroll);
    for (int r = 0; r < rows && start + r < (int)lines.size(); r++) {
        auto& l = lines[start + r]; int ly = top + r * LH;
        text(x + 16, ly, l.first, C_TXT);
        if (l.second) {
            std::string nm = l.first.substr(0, l.second); u32 nc = nameCol(nm.substr(0, nm.size() - 1));
            text(x + 16, ly, nm, nc);
            sprite(CH_ICON[g_chatTab], x + 5, ly + 2, dimc(nc, .8f), true);   // a little speech icon in the speaker's colour
        }
    }
    // input line
    bool hv = hov(x + 2, ib - 2, w - 4, 16);
    if (clickIn(x + 2, ib - 2, w - 4, 16)) { g_chatFocus = true; }
    std::string shown = g_chatFocus ? "> " + g_chatIn + ((int)(g_now * 2) % 2 ? "_" : " ") : "> press enter to chat";
    while (textW(shown) > w - 12 && shown.size() > 3) shown.erase(2, 1);
    text(x + 6, ib, shown, g_chatFocus ? C_HI : hv ? C_TXT : C_DIM);
}

static void drawTooltip() {
    if (g_tip.empty()) return;
    std::vector<std::string> ls; size_t p = 0;
    while (true) { size_t q = g_tip.find('\n', p); ls.push_back(g_tip.substr(p, q == std::string::npos ? std::string::npos : q - p)); if (q == std::string::npos) break; p = q + 1; }
    int tw = 0; for (auto& l : ls) tw = tmax(tw, textW(l));
    // room for the item / creature picture in the top-right corner: the framed 32px art when there is one
    if (g_tipArt >= 0) g_tipSpr = -1;
    int sw = g_tipArt >= 0 ? 38 : g_tipSpr >= 0 ? 22 : 0;
    int bw = tw + 16 + sw, bh = tmax((int)ls.size() * LH + 10, sw ? sw + 6 : 0);
    int bx = g_in.mx + 14, by = g_in.my + 10;
    if (bx + bw > W - 2) bx = g_in.mx - bw - 8; if (by + bh > H - 2) by = H - 2 - bh;
    bx = tmax(2, bx); by = tmax(2, by);
    fill(bx + 1, by + 1, bw - 2, bh - 2, C_BG);
    if (!frame9(FR_TIP, bx, by, bw, bh, C_TXT)) box(bx, by, bw, bh, C_TXT);
    for (size_t i = 0; i < ls.size(); i++) text(bx + 8, by + 5 + (int)i * LH, ls[i], i == 0 ? C_HI : C_TXT);
    u32 ac = g_tipSprCol == C_TXT ? C_HI : g_tipSprCol;
    if (g_tipArt >= 0) art32(g_tipArt, bx + bw - 38, by + 5, ac);
    else if (sw) sprite(g_tipSpr, bx + bw - 23, by + 6, ac);
}

// ---- debug settings (F1 or `): pick the display palette and light / dark mode ----
static bool g_dbgOpen = false;
static const int DBG_W = 420, DBG_X = (W - DBG_W) / 2, DBG_Y = 110;
static int dbgH() { return 92 + 60 + PALS_N * 26; }   // palettes, light / dark, cheats, world editor
static bool g_dbgClick = false;   // the click, held back from the panels underneath while the menu is under the mouse
struct DbgSwatch { int x, y, w, h; u32 c; };
static std::vector<DbgSwatch> g_dbgSw;   // drawn after quantizeFB, so they show the palette's true colours
static void drawDebugMenu() {
    g_dbgSw.clear();
    if (!g_dbgOpen) return;
    int x = DBG_X, y = DBG_Y, w = DBG_W, h = dbgH();
    bool click = g_dbgClick; g_dbgClick = false;
    auto hit = [&](int bx, int by, int bw, int bh) { return click && hov(bx, by, bw, bh); };
    fill(x, y, w, h, C_BG);
    int cy = panel(x, y, w, h, "debug settings", C_HI, "f1 closes", C_DIM);
    int lx = x + 10;
    text(lx, cy, "palette", C_DIM); cy += LH + 2;
    for (int p = 0; p < PALS_N; p++) {
        int ry = cy + p * 26; bool sel = p == g_palSel, hv = hov(x + 6, ry - 2, w - 12, 24);
        if (hv || sel) fill(x + 6, ry - 2, w - 12, 24, C_HOV);
        text(lx, ry, (sel ? "> " : "  ") + std::string(PALS[p].name), sel ? C_HI : hv ? C_TXT : C_DIM);
        // its colours, in a strip (the browns entry shows what's on screen now)
        int n = PALS[p].n ? PALS[p].n : 64, sw = tmax(2, (w - 24) / n);
        for (int i = 0; i < n; i++) {
            u32 c = PALS[p].n ? PALC(PALS[p].hex[i]) : (g_light ? flipLightness(g_palDark[i]) : g_palDark[i]);
            g_dbgSw.push_back({ lx + i * sw, ry + LH + 1, sw, 6, c });
        }
        if (hit(x + 6, ry - 2, w - 12, 24) && !sel) { g_palSel = p; applyMode(); saveDisplay(); sfx(SFX_CLICK); }
    }
    cy += PALS_N * 26 + 6;
    text(lx, cy + 4, "mode", C_DIM);
    for (int m = 0; m < 2; m++) {
        bool on = (m == 0) == g_light; int bx = lx + 60 + m * 90;
        if (btn(bx, cy, 82, 20, m == 0 ? "light" : "dark", true, on ? C_HI : C_DIM) || hit(bx, cy, 82, 20)) {
            if (!on) { g_light = m == 0; applyMode(); saveDisplay(); sfx(SFX_CLICK); }
        }
    }
    textR(x + w - 10, cy + 4, "l also toggles", C_DIM);
    cy += 30;
    text(lx, cy + 4, "cheats", C_DIM);
    if (btn(lx + 60, cy, 172, 20, "+100 stat points", true, C_TXT) || hit(lx + 60, cy, 172, 20)) {
        st.statPts += 100; saveGame(); logLine(C_HI, "debug: +100 stat points"); sfx(SFX_COIN);
    }
    cy += 30;
    text(lx, cy + 4, "world", C_DIM);
    if (btn(lx + 60, cy, 172, 20, "world editor (f2)", true, C_TXT) || hit(lx + 60, cy, 172, 20)) { g_dbgOpen = false; edOpen(); }
    if (!hov(x, y, w, h) && click) g_dbgOpen = false;   // a click outside closes it
}
static void drawDebugSwatches() { for (auto& s : g_dbgSw) for (int yy = 0; yy < s.h; yy++) for (int xx = 0; xx < s.w - (s.w > 3); xx++) { int X = s.x + xx, Y = s.y + yy; if (X >= 0 && Y >= 0 && X < W && Y < H) FB[Y * W + X] = s.c; } }

static void handleKeys() {
    for (int k : g_in.keys) {
        if (g_chatFocus) {
            if (k == VK_RETURN) chatSend();
            else if (k == VK_ESCAPE) g_chatFocus = false;
            else if (k == VK_BACK && !g_chatIn.empty()) g_chatIn.pop_back();
            continue;
        }
        if (k == VK_RETURN) { g_chatFocus = true; if (g_chatTab == 3) g_chatTab = 0; }
        else if (k == VK_SPACE) { if (!st.running) toggleRun(); }   // runs can't be stopped once started
        // tab cycles character, bag, skills, equip, tools, bestiary
        else if (k == VK_TAB) { static const int NEXT[9] = { 1, 7, 0, 4, 8, 4, 4, 6, 2 }; g_leftTab = NEXT[g_leftTab]; g_charSub = g_leftTab; sfx(SFX_CLICK); }
        else if (k >= '1' && k <= '4') addPoint(k - '1', g_in.shift ? -1 : 1);
        else if (k == 'M') { g_mute = !g_mute; logLine(C_DIM, g_mute ? "sound off" : "sound on"); }
        else if (k == 'L') { g_light = !g_light; applyMode(); saveDisplay(); sfx(SFX_CLICK); }
        else if (k == VK_F1 || k == VK_OEM_3) { g_dbgOpen = !g_dbgOpen; sfx(SFX_CLICK); }
        else if (k == VK_F2) { g_dbgOpen = false; edOpen(); }
        else if (k == VK_ESCAPE && g_dbgOpen) g_dbgOpen = false;
    }
    if (g_chatFocus) for (char c : g_in.chars) if (c >= 32 && c < 127 && g_chatIn.size() < 120) g_chatIn += c;
    g_in.keys.clear(); g_in.chars.clear();
}

static void drawAll() {
    g_frame++;
    for (int i = 0; i < W * H; i++) FB[i] = C_BG;
    noClip(); g_tip.clear(); g_tipSpr = -1; g_tipArt = -1;
    // the world editor (F2) takes the whole screen
    if (g_editOn) { drawEditor(); drawTooltip(); quantizeFB(); g_in.click = g_in.rclick = false; g_in.wheel = 0; if (g_editOn) return; for (int i = 0; i < W * H; i++) FB[i] = C_BG; }
    // 1280x720: three columns
    const int LX = 4, LW = 320, MX = LAY_MX, MW = LAY_MW, RX = LAY_RX, RW = LAY_RW, CHY = 308;
    if (g_in.click && g_chatFocus && !hov(RX, CHY, RW, H - 4 - CHY)) g_chatFocus = false;
    handleKeys();
    chatSim(); marketSim();
    // the debug menu sits on top: while it's open, the panels underneath don't see the mouse or a click outside it
    int realMx = g_in.mx, realMy = g_in.my;
    if (g_dbgOpen) {
        g_dbgClick = g_in.click; g_in.click = g_in.rclick = false; g_in.wheel = 0;
        g_in.mx = g_in.my = -1000;
    }
    // left column
    drawCharPanel(LX, 4, LW, 116);   // with the character tabs as a vertical list on its left
    // left column: the character (bag, skills, equip, stats); shop and trade live in the node window
    if (!isCharTab(g_leftTab)) g_leftTab = 4;
    g_charSub = g_leftTab;
    {
        int y = 124, h = H - 4 - y;
        static const char* T[9] = { "bag", "equip", "talents", "", "character", "", "bestiary", "tools", "skills" };
        int cy = panel(LX, y, LW, h, T[g_leftTab], C_TXT, g_leftTab == 0 ? fmt("mats worth %dg", sellAllMatsValue()) : "", C_MONEY, FR_BAG);
        if (g_leftTab == 4) drawStatsTab(LX, y, LW, h, cy);
        else if (g_leftTab == 6) drawBestiary(LX, y, LW, h, cy);
        else if (g_leftTab == 7) drawToolsTab(LX, y, LW, h, cy);
        else if (g_leftTab == 0) drawBag(LX, y, LW, h, cy);
        else if (g_leftTab == 1) drawGear(LX, y, LW, h, cy);
        else if (g_leftTab == 8) drawCombatSkillsTab(LX, y, LW, h, cy);
        else drawSkillsTab(LX, y, LW, h, cy);
    }
    // middle column: map, actions, and the node window (preview / shop / trade) where the log used to be
    g_mapHover = -1;
    // a square map on top; the node window under it holds the preview, the run settings, the shop and trade
    drawMapPanel(MX, 4, MW, LAY_MAPH);
    drawNodeWindow(MX, LAY_NY, MW, H - 4 - LAY_NY);
    // right column
    drawWorld(RX, 4, RW, 300);
    drawChat(RX, CHY, RW, H - 4 - CHY);
    drawTooltip();
    g_in.mx = realMx; g_in.my = realMy;
    drawDebugMenu();
    quantizeFB();   // goochie's 64-colour palette, always (shown through the chosen display palette)
    drawDebugSwatches();
    g_in.click = g_in.rclick = false; g_in.wheel = 0;
}
