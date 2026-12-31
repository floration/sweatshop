// test_shots.h - part of the self test: the Help menu of every game and the site behind it. And with the word shots in obj\autotest
// it plays each game for a moment and takes the screenshot that is on its site: assets\shots\<icon>.shot (see gamesite.h).
#pragma once

static const char* const GAMES_[] = { "apple", "bomb", "spider", "target", "baguette", "hoover", "room", "leaders", "mong", "wagon", "simp", "epen", "quarter", "jugo", "glizzy", "booby", "hateris" };

static void closeAll() { for (auto& w : WINS) w->dead = true; frames(2); bnQuiet(); IN_.mx = IN_.my = 5; memset(HELD, 0, sizeof HELD); }
static Win* openGame(const str& icon) { playGame(icon); frames(3); return WINS.empty() ? nullptr : WINS.back().get(); }

// ------------------------------------------------------------------ the Help menu
static void helpLinks() {
    GS.binny = 1; GS.hateris = 1; g_online = true; closeAll(); int good = 0;
    for (const char* n : GAMES_) {
        const WebSite* s = gameSite(n); check(s != nullptr, str("a site for ") + n); if (!s) continue;
        Win* w = openGame(n); if (!w) { check(false, str("opens: ") + n); continue; }
        // along the menu bar, until something opens that has the address in it
        bool hit = false;
        for (int x = 8; x < 200 && !hit; x += 6) {
            MENU.open = false; g_front = w; IN_.mx = w->x + x; IN_.my = w->y + 24 + 10; IN_.press = true; frames(1);
            if (MENU.open && MENU.it.back().s == s->url) { hit = true; if (!strcmp(n, "room") || !strcmp(n, "target")) { frames(1); shot((str("help_") + n).c_str()); } auto f = MENU.it.back().f, how = MENU.it.front().f; MENU.open = false; how(); frames(2); check(dynamic_cast<MsgWin*>(WINS.back().get()) != nullptr, str("how to play ") + n); WINS.back()->dead = true; frames(1); f(); frames(3); }
        }
        Nav* v = findW<Nav>(); check(hit && v && v->url() == s->url, str("the Help menu leads to the site of ") + n); good += hit && v; closeAll();
        // and the button on the site leads back to the game
        browse(s->url); frames(2); v = findW<Nav>(); const size_t had = WINS.size(); v->go("act:play:" + str(n)); frames(2); check(WINS.size() == had + 1 && WINS.back()->icon == n, str("the site starts ") + n); closeAll();
    }
    GS.hateris = 0; const size_t had = WINS.size(); playGame("hateris"); frames(2); check(WINS.size() == had + 1 && dynamic_cast<MsgWin*>(WINS.back().get()), "Hateris is not there before it was given back"); GS.hateris = 1; closeAll();
    GS.hell = GS.booby = 0; for (const char* n : { "room", "booby" }) { playGame(n); frames(2); check(WINS.size() == 1 && dynamic_cast<MsgWin*>(WINS.back().get()), str("not there before the calculator has said it: ") + n); closeAll(); } GS.hell = GS.booby = 1; g_online = false;
    LOGT("%d of %d games know their site", good, (int)(sizeof GAMES_ / sizeof *GAMES_));
}
static void gameSites() {                                    // every page of them, as a picture
    int pages = 0; for (const char* n : GAMES_) if (const WebSite* s = gameSite(n)) for (int i = 0; i < (int)s->posts.size(); i++) { pageShot((str("game_") + n + (i ? num(i) : "")).c_str(), gamePageUrl(*s, i), 2600); pages++; }
    LOGT("the games have %d pages", pages);
}

// ------------------------------------------------------------------ taking the pictures
static void takeShot(const str& name, Box from, float part, int colors, int dither) {   // part: how large it is on the page
    const int w = (int)(from.w * part + .5f), h = (int)(from.h * part + .5f); Frames f(1, std::vector<u32>((size_t)w * h));
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        const int x0 = from.x + x * from.w / w, x1 = std::max(x0 + 1, from.x + (x + 1) * from.w / w), y0 = from.y + y * from.h / h, y1 = std::max(y0 + 1, from.y + (y + 1) * from.h / h); int c[3] = {}, n = 0;
        for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) { const u32 q = g_scr[(size_t)j * SW + i]; for (int k = 0; k < 3; k++) c[k] += q >> (16 - 8 * k) & 255; n++; }
        f[0][(size_t)y * w + x] = 0xFF000000 | c[0] / n << 16 | c[1] / n << 8 | c[2] / n;
    }
    const Gif g = encodeGif(f, w, h, 10, colors, PM_ADAPT, dither); const int n = std::min(255, (int)g.pal.size());
    std::vector<u8> o = { (u8)w, (u8)(w >> 8), (u8)h, (u8)(h >> 8), (u8)n }; for (int i = 0; i < n; i++) for (int k = 0; k < 3; k++) o.push_back((u8)(g.pal[i] >> (16 - 8 * k))); o.insert(o.end(), g.fr[0].begin(), g.fr[0].end());
    CreateDirectoryA("assets", 0); CreateDirectoryA("assets\\shots", 0); const str file = "assets\\shots\\" + name + ".shot"; check(writeFile(widen(file), o), "writes " + file); LOGT("%s: %d x %d, %d colors", file.c_str(), w, h, n);
}
static void takeShots() {
    GS.binny = 0; GS.hateris = 1; GS.res = NMODE - 1; frames(3); closeAll(); auto whole = [](Win* w) { return Box{ w->x, w->y, w->w, w->h }; }; auto inside = [](Win* w, int vw, int vh) { return Box{ w->x + 4, w->y + 44, vw, vh }; };
    { auto* w = (AppleWin*)openGame("apple"); frames(12); key(VK_RETURN); frames(5); key(VK_RETURN); frames(40); int cap = 0; while (w->st == AS_PLAY && w->eaten < 6 && cap++ < 9000) frames(1); takeShot("apple", whole(w), .75f, 48, 0); closeAll(); }
    { auto* w = (MineWin*)openGame("bomb"); w->mx = 6; w->my = 2; IN_.mx = w->x + 13 + 3 * 24 + 12; IN_.my = w->y + 94 + 5 * 24 + 12; IN_.press = IN_.down = true; frames(2); IN_.down = false; frames(70); IN_.mx = IN_.my = 5; frames(1); takeShot("bomb", whole(w), 1, 32, 0); closeAll(); }
    { auto* w = (SpiderWin*)openGame("spider"); POOL.wait(); for (int i = 0; i < 9; i++) w->k.draw(); w->sp.clear(); static const float SP[][5] = { { 150, 330, .4f, 11.5f, 9 }, { 330, 390, 2.6f, 8, 0 }, { 440, 300, -1.2f, 9.8f, 0 }, { 250, 250, .9f, 11.8f, 0 } }; for (auto& q : SP) { Spi s = {}; s.x = q[0]; s.y = q[1]; s.a = q[2]; s.r = q[3]; s.kind = (int)q[1] % 3; s.walk = q[0]; s.tx = 900; s.ty = 200; s.stop = 9; s.notice = 9; s.rear = q[4]; w->sp.push_back(s); } w->next = 99; frames(1); takeShot("spider", whole(w), .62f, 48, DI_DIFFUSE); closeAll(); }
    { auto* w = (PlompWin*)openGame("target"); while (!PA.ready()) Sleep(10); frames(5); w->start(); for (int i = 0; i < 9; i++) w->spawn(i & 3, i % 3); IN_.mx = w->x + 370; IN_.my = w->y + 260; int cap = 0; while (cap++ < 300 && w->v.size() < 12) frames(1); frames(40); takeShot("target", inside(w, PVW, PVH), .5f, 64, DI_DIFFUSE); closeAll(); }
    { auto* w = (BagWin*)openGame("baguette"); while (!w->art->ok) Sleep(10); frames(4); key(VK_RETURN); frames(3); BagGame& b = w->b; b.st = BagGame::PLAY; b.x = MOUTH_AT.x - .6f; b.y = MOUTH_AT.y - 3.2f; b.vx = .5f; b.vy = 6; b.down[0] = b.down[1] = true; b.score = 418250; b.saver = 0; frames(1); takeShot("baguette", inside(w, w->w - 8, w->VH), .46f, 48, DI_DIFFUSE); closeAll(); }
    { auto* w = (HooverWin*)openGame("hoover"); while (!w->art->ok) Sleep(10); frames(4); key(VK_RETURN); frames(3); HvBot bot; HvGame& b = *w->g; while (b.permille() < 610) { bot.drive(b, 1 / 30.f); b.step(1 / 30.f); } b.ev.clear(); b.x = 4.9f; b.y = 2.9f; b.yaw = 3.3f; b.vx = b.vy = b.turn = 0; w->sayT = 0; frames(1); takeShot("hoover", inside(w, w->VW, w->VH), .47f, 48, DI_DIFFUSE); closeAll(); }
    { auto* w = (RoomWin*)openGame("room"); while (!w->art->ok) Sleep(10); frames(4); key(VK_RETURN); frames(110); RoomGame& b = *w->g; b.x = 2.9f; b.y = 2.4f; b.yaw = .52f; b.clock = 9; w->sayT = 0; frames(1); takeShot("room", inside(w, w->VW, w->VH), .47f, 48, DI_DIFFUSE); closeAll(); }
    {   // a few rounds of throws, and one pile in the air
        auto* w = (LeadersWin*)openGame("leaders"); frames(12); key(VK_SPACE); frames(12); key(VK_SPACE); frames(2); w->g = Rng(5); w->cast[0] = 0; w->cast[1] = 2; w->round();
        auto throw_ = [&](int a, int v) { IN_.ch = num(a); frames(1); key(VK_RETURN); frames(1); IN_.ch = num(v); frames(1); key(VK_RETURN); frames(1); }; auto ours = [&] { int n = 0; while (!(w->turn == 0 && w->phase == LeadersWin::ASK) && w->winner < 0 && n++ < 3000) frames(1); };
        throw_(50, 45); ours(); throw_(55, 55); ours(); if (w->winner < 0) { throw_(62, 66); frames(28); } takeShot("leaders", inside(w, WL_W, WL_H), .6f, 24, 0); closeAll();
    }
    {   // in the middle of a sentence
        auto* w = (MongWin*)openGame("mong"); w->begin(); MongGame& G = *w->g; G.st = MongGame::PLAY; G.cool = 58; G.py = 236; G.x = 262; G.y = 128; w->follow(); G.py = 236; w->his = "THE MOON IS THE BACK OF THE SUN"; w->mine = "MONTHS DO NOT DO THAT"; w->hisT = w->myT = 1; w->look(MG_ANGRY); GS.binny = 0; g_ptrY = -1; w->still_ = true; frames(1); takeShot("mong", inside(w, MongWin::VW, MongWin::VH), .6f, 8, 0); closeAll();
    }
    {   // on the road in the corn, and somebody asks
        auto* w = (WagonWin*)openGame("wagon"); w->t.start(1, { "Mom", "Kevin", "Tiffany", "Grandma" }, {}, 5); WgTrip& t = w->t; t.miles = 640; t.next = 4; t.here = -1; t.gas = 31; t.snacks = 40; t.patience = 22; t.underwear = 15; t.tires = 1; t.hour = 14; t.day = 2;
        w->to(WagonWin::ROAD); w->scroll = 5230; frames(8); w->bark = { { "Are we there yet?", 2, .01f } }; frames(1); takeShot("wagon", inside(w, WG_W * 2, WG_H * 2), .5f, 64, 0); closeAll();
    }
    {   // the middle of the city, when some of them have already done well
        const auto kept = GS.simp; GS.simp.clear(); auto* w = (SimpWin*)openGame("simp"); while (!w->art->ok) Sleep(10); frames(20); key(VK_SPACE); frames(2); key(VK_RETURN); frames(2); for (int i = 0; i < SC_GIRLS; i++) { w->t.given[i] = SC_STEP[(i + 1) % 5]; w->rebuild(i); } w->t.day = 41; w->look(12, 16); frames(20); takeShot("simp", inside(w, SC_W, SC_H), .75f, 64, DI_DIFFUSE);
        w->t.given[2] = 212; w->t.money = 88; w->openGive(2); w->give(20); frames(12); takeShot("simp2", inside(w, SC_W, SC_H), .75f, 64, DI_DIFFUSE); GS.simp = kept; closeAll();
    }
    {   // the title, and somebody in a corridor who does not know anything
        auto* w = (EpWin*)openGame("epen"); while (!w->art->ok) Sleep(10); frames(1); w->t = 1; frames(1); takeShot("epen2", inside(w, w->VW, w->VH), .47f, 64, DI_DIFFUSE); w->begin(5); frames(40); EpGame& b = *w->g; EpWho q = b.who[0]; q.kind = 4; for (auto& R : b.h.rooms) if (R.hall && R.w > 20) { b.x = R.x + 3; b.y = R.y + 1; b.yaw = 0; q.x = b.x + 1.7f; q.y = b.y - .25f; break; } q.wait = 99; b.who = { q }; b.vx = b.vy = 0; key(VK_SPACE); frames(2);
        w->say("I have walked down this corridor eleven times. I was very good every time.", 9, "TOP MODEL"); frames(1); takeShot("epen", inside(w, w->VW, w->VH), .47f, 64, DI_DIFFUSE); closeAll();
    }
    {   // the corridor through clean glasses, and the desk while Kevin is at the window
        const auto kept = GS.quarter; GS.quarter.clear(); auto* w = (QuarterWin*)openGame("quarter"); while (!w->art->ok) Sleep(10); w->begin(0); w->go(); w->g->arriveNow(); frames(30); QlGame& G = *w->g; G.x = -.25f; G.y = 11.3f; G.yaw = PI_ / 2 - .12f; G.fog = .08f; w->sayT = w->replyT = 0; w->say("One foot. Then the other one.", 9); frames(1); takeShot("quarter", inside(w, w->OW, w->OH), .47f, 64, DI_DIFFUSE);
        G.x = 5.4f; G.y = 23.8f; for (int i = 0; i < 150 && G.phase != QlGame::DESK; i++) frames(1); G.take(); frames(20); G.visitor = QC_KEVIN; G.fog = .05f; G.tool = QH_YES; { const V2 p = w->pointer(238, 157); IN_.mx = (int)p.x; IN_.my = (int)p.y; } frames(20); w->sayT = 0; frames(1); takeShot("quarter2", inside(w, w->OW, w->OH), .47f, 64, DI_DIFFUSE); GS.quarter = kept; closeAll();
    }
    {   // on the coast road, and in front of the sarma
        auto* w = (JugoWin*)openGame("jugo"); while (w->art->ok < 2) Sleep(10); frames(1); for (int k = 0; k < 2; k++) { w->begin(k * 2); w->g = JugoWin::moment(k * 2); frames(1); takeShot(k ? "jugo2" : "jugo", inside(w, w->VW, w->VH), .47f, 64, DI_DIFFUSE); } closeAll();
    }
    {   // the title, and a putt at the kebab
        auto* w = (GlizzyWin*)openGame("glizzy"); while (w->art->ok < 2) Sleep(10); frames(1); w->t = .2f; frames(1); takeShot("glizzy2", inside(w, w->VW, w->VH), .47f, 64, DI_DIFFUSE); w->begin(2); w->said.clear(); w->sayT = 0; frames(20); gzPull(w, 1.2f, .7f, false); takeShot("glizzy", inside(w, w->VW, w->VH), .47f, 64, DI_DIFFUSE); IN_.down = false; closeAll();
    }
    {   // one of them under water, with a school in front of it
        auto* w = (BoobyWin*)openGame("booby"); w->begin(5); frames(20); bbDiveShot(w, 0); takeShot("booby", inside(w, w->VW, w->VH), .47f, 64, 0); closeAll();
    }
    { auto* w = (HaterisWin*)openGame("hateris"); key(VK_RETURN); frames(2); for (int i = 0; i < 11 && w->st == HaterisWin::PLAY; i++) { hateBot(w->pit); if (w->pit.over) break; w->piece(); } frames(20); takeShot("hateris", whole(w), .7f, 48, 0); closeAll(); }
}
