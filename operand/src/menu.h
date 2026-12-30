// menu.h - title, setting up a match (alone or with others), options, help, and the result.
#pragma once
#include "hud.h"

inline void App::menus(const Keys& key) {
    const float cx = W * .5f, vh = H / S;
    // moving through a menu without a mouse
    const bool menu = page != PG_PLAY || paused;
    if (!menu) {
        if (seat[0].cursor || typing) return;
        if (overAt < 0) {
            if (online && waitText) u.text(cx, H * .22f, T_HEAD, AMB, "Waiting for the others", 1);
            if (now - noteAt < 6) u.text(cx, H * .16f, T_HEAD, AMB, note, 1);
            return;
        }
    }
    if (page == PG_PLAY && overAt >= 0) {
        const Sim& s = m->s;
        const bool look = seat[0].player < 0, won = !look && s.winner == s.pl[seat[0].player].team;
        const float k = smooth(.4f, 1.6f, now - overAt);
        const char* t = s.winner < 0 ? "DRAW" : look ? "IT IS OVER" : won ? "VICTORY" : seats > 1 && s.winner == s.pl[seat[1].player].team ? "SPLIT DECISION" : "DEFEAT";
        u.text(cx, H * .30f, T_HUGE, (won || look ? AMB : BAD) * k, t, 1);
        return;
    }
    static int last = 0;
    if (key.moved) u.focus = -1;
    const Pad& p = key.pad;
    const int dy = (key.hit[VK_DOWN] || (p.hit & PB_DOWN)) - (key.hit[VK_UP] || (p.hit & PB_UP));
    u.act = !edit && u.focus >= 0 && (key.hit[VK_RETURN] || (p.hit & PB_A));
    u.nudge = (key.hit[VK_RIGHT] || (p.hit & PB_RIGHT)) - (key.hit[VK_LEFT] || (p.hit & PB_LEFT));
    if (dy && last > 0) u.focus = u.focus < 0 ? (dy > 0 ? 0 : last - 1) : (u.focus + dy + last) % last;
    const bool escape = key.hit[VK_ESCAPE] || (p.hit & PB_B);
    if (edit && (key.hit[VK_RETURN] || escape || (u.click && !u.was))) edit = 0;
    u.count = 0;
    auto field = [&](float x, float y, float w, char* buf, int n, const char* empty) {
        const bool on = edit == buf;
        const int h = u.hot(x, y, w, 40 * S);
        u.quad(x, y, w, 40 * S, h || on ? Rgba{ .20f, .18f, .11f, .95f } : SLOT);
        u.quad(x, y + 38 * S, w, 2 * S, on ? AMB : LINE);
        char b[160];
        snprintf(b, sizeof b, "%s%s", buf, on && fmodf(now, 1) < .5f ? "_" : "");
        u.text(x + 12 * S, y + 7 * S, T_BIG, buf[0] || on ? INK : DIM * .6f, buf[0] || on ? b : empty);
        if (h == 2) edit = buf, editN = n;
    };

    if (paused && page == PG_PLAY) {
        f.blur = 2.5f;
        const float w = 400 * S, x = cx - w * .5f;
        float y = H * .5f - 210 * S;
        u.panel(x - 30 * S, y - 90 * S, w + 60 * S, 480 * S);
        u.text(cx, y - 74 * S, T_TITLE, INK, online ? "MENU" : "PAUSED", 1);
        auto b = [&](const char* t, bool on = true) {
            bool r = u.button(x, y, w, 50 * S, t, false, on);
            y += 60 * S;
            return r;
        };
        const bool alive = seat[0].player >= 0 && m->s.pl[seat[0].player].alive;
        if (b("Back to the match") || escape) paused = false;
        if (b("Options")) page = PG_OPTIONS, optFrom = PG_PLAY;
        if (b("Help")) page = PG_HELP, optFrom = PG_PLAY;
        if (b("Give up", alive)) {
            for (int i = 0; i < seats; i++) out.push_back(mkCmd(seat[i].player, C_LEAVE));
            paused = false;
        }
        if (b("Leave to the title")) title();
        if (b("Quit the game")) quit = true;
        last = u.count;
        return;
    }
    if (page == PG_PLAY) return;
    if (page != PG_TITLE) f.blur = 2;

    switch (page) {
    case PG_TITLE: {
        const float x = 90 * S, w = 380 * S;
        float y = H * .5f - 130 * S;
        for (int i = 0; i < 70; i++) { // dark on the left, fading out
            const float q = 1 - smooth(20, 70, (float)i), x0 = floorf(i * 16 * S), x1 = floorf((i + 1) * 16 * S);
            u.quad(x0, 0, x1 - x0, (float)H, { .03f, .035f, .045f, .70f * q });
        }
        u.text(x - 6 * S, y - 200 * S, T_HUGE, INK, "OPERAND");
        u.text(x, y - 46 * S, T_TEXT, AMB, "Command from the air. On planets, rings and halos.");
        auto b = [&](const char* t) {
            bool r = u.button(x, y, w, 52 * S, t, y < H * .5f - 129 * S, true, T_BIG, true);
            y += 60 * S;
            return r;
        };
        if (b("Play")) {
            page = PG_SETUP;
            bool me = false;
            for (int k : lob.kind) me |= k == SL_HUMAN;
            if (!me) preset(0), recall(); // bots were watched last
        }
        if (b("Host for others")) {
            for (int i = 1; i < PLAYERS; i++)
                if (lob.kind[i] == SL_HUMAN) lob.kind[i] = SL_OPEN;
            if (lob.kind[1] == SL_BOT) lob.kind[1] = SL_OPEN;
            lob.kind[0] = SL_HUMAN;
            if (!lob.seed) lob.seed = roll();
            if (net.host(cfg.name)) net.lob = lob, snprintf(net.lob.name[0], 24, "%s", cfg.name), page = PG_SETUP;
            else tell(net.why);
        }
        if (b("Join a game")) page = PG_JOIN, net.why[0] = 0;
        if (b("Bot v bot")) page = PG_LAB, labSeed = roll();
        if (b("Options")) page = PG_OPTIONS, optFrom = PG_TITLE;
        if (b("How to play")) page = PG_HELP, optFrom = PG_TITLE;
        if (b("Quit")) quit = true;
        if (m && job.state == 0) u.textf((float)W - 20 * S, (float)H - 34 * S, T_SMALL, DIM, 2, "%s, a %s. Two bots are at it", THEMES[m->s.w.theme].name, SHAPE[m->s.w.shape]);
        else u.text((float)W - 20 * S, (float)H - 34 * S, T_SMALL, DIM, "Making a world...", 2);
        if (now - noteAt < 6) u.text(x, y + 10 * S, T_TEXT, BAD, note);
        break;
    }
    case PG_SETUP: {
        const bool guest = net.mode == NET_CLIENT, host = net.mode == NET_HOST;
        Lobby& l = guest || host ? net.lob : lob;
        if (!l.seed) l.seed = roll();
        bool ch = false;
        const float tall = host || guest ? 960.0f : 872.0f, w = 1180 * S, x = cx - w * .5f, y = H * .5f - tall * .5f * S;
        u.panel(x, y, w, tall * S);
        u.text(x + 36 * S, y + 18 * S, T_TITLE, INK, guest ? "WAITING ROOM" : host ? "HOST A MATCH" : "NEW MATCH");
        if (!guest) {
            static const char* PR[4] = { "1 v 1", "2 v 2", "Free for all", "Bots only" };
            for (int i = 0; i < (host ? 3 : 4); i++)
                if (u.button(x + w - (36 + (host ? 3 - i : 4 - i) * 152) * S, y + 34 * S, 144 * S, 42 * S, PR[i], false, true, T_TEXT)) {
                    if (host) {
                        for (int k = 0; k < PLAYERS; k++) {
                            l.team[k] = i == 1 ? k / 2 : k;
                            if (l.kind[k] != SL_HUMAN) l.kind[k] = i == 0 && k > 1 ? SL_CLOSED : SL_OPEN;
                        }
                    } else
                        preset(i);
                    ch = true;
                }
        }
        // who
        for (int i = 0; i < PLAYERS; i++) {
            const float yy = y + (104 + i * 58) * S;
            u.quad(x + 36 * S, yy, w - 72 * S, 50 * S, SLOT * .6f);
            u.quad(x + 36 * S, yy, 10 * S, 50 * S, rgba(TEAMCOL[i]));
            u.text(x + 62 * S, yy + 12 * S, T_BIG, INK * (l.kind[i] == SL_CLOSED ? .4f : 1), COLNAME[i]);
            const char* k = l.kind[i] == SL_CLOSED ? "Nobody" : l.kind[i] == SL_OPEN ? "Open" : l.kind[i] == SL_BOT ? "Bot" : host || guest ? l.name[i] : i ? "Player 2 (gamepad)" : "You";
            if (!host && !guest && l.kind[i] == SL_HUMAN) {
                int before = 0;
                for (int j = 0; j < i; j++) before += l.kind[j] == SL_HUMAN;
                k = before ? "Player 2 (gamepad)" : "You";
            }
            const bool fix = guest || (host && i == 0);
            if (u.button(x + 230 * S, yy + 5 * S, 320 * S, 40 * S, k, l.kind[i] == SL_HUMAN, !fix, T_TEXT)) {
                ch = true;
                if (host) {
                    if (l.kind[i] == SL_HUMAN) net.kick(i), l.kind[i] = SL_CLOSED;
                    else l.kind[i] = l.kind[i] == SL_OPEN ? SL_BOT : l.kind[i] == SL_BOT ? SL_CLOSED : SL_OPEN;
                } else {
                    int people = 0;
                    for (int j = 0; j < PLAYERS; j++) people += j != i && l.kind[j] == SL_HUMAN;
                    l.kind[i] = l.kind[i] == SL_HUMAN ? SL_BOT : l.kind[i] == SL_BOT ? SL_CLOSED : people < 2 ? SL_HUMAN : SL_BOT;
                }
            }
            if (l.kind[i] == SL_CLOSED) continue;
            char t[32];
            snprintf(t, sizeof t, "Team %d", l.team[i] + 1);
            if (u.button(x + 562 * S, yy + 5 * S, 150 * S, 40 * S, t, false, !guest, T_TEXT)) l.team[i] = (l.team[i] + 1) % PLAYERS, ch = true;
            if (l.kind[i] == SL_BOT) {
                if (u.button(x + 724 * S, yy + 5 * S, 190 * S, 40 * S, SKILL[l.skill[i]], false, !guest, T_TEXT)) l.skill[i] = (l.skill[i] + 1) % SKILLS, ch = true;
                static const char* HOW[SKILLS] = { "slow, forgets things", "a fair start", "keeps you busy", "never rests", "never rests, digs more" };
                u.text(x + 928 * S, yy + 15 * S, T_SMALL, DIM, HOW[l.skill[i]]);
            } else if (host && i)
                for (Peer& q : net.peers)
                    if (q.slot == i) u.textf(x + 740 * S, yy + 14 * S, T_SMALL, DIM, 0, "%d ms", q.ping);
        }
        // where
        for (int i = 0; i < NTHEME; i++) {
            const float ww = (w - 72 * S - 16 * S) / 3, xx = x + 36 * S + (i % 3) * (ww + 8 * S), yy = y + (350 + i / 3 * 124) * S, hh = 116 * S;
            const int k = guest ? 0 : u.hot(xx, yy, ww, hh);
            const bool on = l.theme == i;
            u.quad(xx, yy, ww, hh, on ? Rgba{ .24f, .20f, .10f, .95f } : k ? Rgba{ .19f, .21f, .225f, .95f } : SLOT); // only the chosen one is amber
            if (on) u.frame(xx, yy, ww, hh, 2 * S, AMB);
            else if (k) u.frame(xx, yy, ww, hh, tmax(1.0f, S), INK * .45f);
            u.world(i, xx + 58 * S, yy + hh * .5f, 48 * S);
            u.text(xx + 116 * S, yy + 8 * S, T_BIG, on ? AMB : INK, THEMES[i].name);
            u.text(xx + ww - 12 * S, yy + 13 * S, T_SMALL, DIM, SHAPE[THEMES[i].shape], 2);
            u.wrap(xx + 116 * S, yy + 40 * S, ww - 126 * S, T_SMALL, DIM, THEMES[i].about);
            if (k == 2) l.theme = i, ch = true;
        }
        const float by = y + 736 * S;
        u.textf(x + 36 * S, by + 8 * S, T_TEXT, DIM, 0, "Land number %u", l.seed);
        if (!guest && u.button(x + 230 * S, by, 170 * S, 38 * S, "Another land", false, true, T_TEXT)) l.seed = roll(), ch = true;
        if (!guest && u.button(x + 410 * S, by, 170 * S, 38 * S, "Any world", false, true, T_TEXT)) l.theme = (int)(roll() % NTHEME), l.seed = roll(), ch = true;
        if (host) {
            static char me[256];
            static float at = -99;
            if (now - at > 20 || !me[0]) at = now, Net::myAddress(me, sizeof me);
            u.textf(x + 600 * S, by - 4 * S, T_SMALL, INK, 0, "Same network: they see you by themselves, or type  %s", me);
            const int r = net.router;
            if (r == 2) u.textf(x + 600 * S, by + 18 * S, T_SMALL, GOOD, 0, "Over the internet they type  %s", net.outside[0] ? net.outside : "your public address");
            else u.textf(x + 600 * S, by + 18 * S, T_SMALL, r == 3 ? BAD : DIM, 0, r == 3 ? "The router said no: forward TCP port %d by hand" : r == 1 ? "Asking the router... (port %d)" : "Over the internet: TCP port %d has to be open", NET_PORT);
            if ((r == 0 || r == 3) && u.button(x + w - 206 * S, by + 38 * S, 170 * S, 32 * S, "Ask the router", false, true, T_SMALL)) net.openRouter();
        }
        if (host || guest) {
            float yy = y + 796 * S;
            u.quad(x + 36 * S, yy, w - 72 * S, 74 * S, SLOT * .5f);
            for (int i = tmax(0, (int)net.chat.size() - 3); i < (int)net.chat.size(); i++, yy += 23 * S) {
                char b[220];
                snprintf(b, sizeof b, "%s: %s", l.name[net.chat[i].slot], net.chat[i].text);
                u.text(x + 48 * S, yy + 3 * S, T_SMALL, INK, b);
            }
        }
        const float yb = y + (tall - 74) * S;
        if (u.button(x + 36 * S, yb, 180 * S, 52 * S, "Back") || (escape && !edit)) {
            if (net.mode) net.stop();
            page = PG_TITLE;
            if (!m) title();
            break;
        }
        if (host || guest) {
            const bool was = edit == say;
            field(x + 236 * S, yb + 6 * S, 500 * S, say, sizeof say, "Say something");
            if (was && key.hit[VK_RETURN] && say[0]) net.say(say), say[0] = 0, edit = say, editN = sizeof say;
        }
        if (guest) u.text(x + w - 36 * S, yb + 14 * S, T_BIG, AMB, "The host starts the match", 2);
        else {
            int open = 0;
            for (int i = 0; i < PLAYERS; i++) open += l.kind[i] == SL_OPEN;
            const bool ok = l.sides() > 1;
            if (!ok) u.text(x + w - 380 * S, yb + 14 * S, T_TEXT, BAD, open ? "Nobody has joined yet" : "Needs two teams", 2);
            if (u.button(x + w - 356 * S, yb, 320 * S, 52 * S, "Start", true, ok)) {
                edit = 0;
                if (host) {
                    for (int i = 0; i < PLAYERS; i++)
                        if (l.kind[i] == SL_OPEN) l.kind[i] = SL_CLOSED;
                    net.start();
                    net.mySlot = 0, online = true;
                }
                play(l);
            } else if (ch && host) net.lobbyChanged();
        }
        break;
    }
    case PG_LAB: { // bots only, every team with hands and a head of its own
        const int teams = teamsOf(cfg.form);
        const float w = 1180 * S, tall = 900, x = cx - w * .5f, y = H * .5f - tall * .5f * S;
        u.panel(x, y, w, tall * S);
        u.text(x + 36 * S, y + 18 * S, T_TITLE, INK, "BOT V BOT");
        static const char* FORM[4] = { "1 v 1", "2 v 2", "Three teams", "Four teams" };
        for (int i = 0; i < 4; i++)
            if (u.button(x + w - (36 + (4 - i) * 152) * S, y + 34 * S, 144 * S, 42 * S, FORM[i], cfg.form == i, true, T_TEXT)) cfg.form = i, save = true;
        const float rh = 112;
        for (int t = 0; t < teams; t++) {
            const float yy = y + (98 + t * rh) * S;
            u.quad(x + 36 * S, yy, w - 72 * S, (rh - 8) * S, SLOT * .6f);
            const int a = cfg.form == 1 ? t * 2 : t, b = cfg.form == 1 ? a + 1 : a;
            u.quad(x + 36 * S, yy, 10 * S, (rh - 8) * (a == b ? 1 : .5f) * S, rgba(TEAMCOL[a]));
            if (a != b) u.quad(x + 36 * S, yy + (rh - 8) * .5f * S, 10 * S, (rh - 8) * .5f * S, rgba(TEAMCOL[b]));
            u.text(x + 62 * S, yy + (a == b ? 34 : 18) * S, T_BIG, INK, COLNAME[a]);
            if (a != b) u.text(x + 62 * S, yy + 50 * S, T_BIG, INK, COLNAME[b]);
            auto dial = [&](int k, const char* n, int& v, int lo, int hi, const char* say_) {
                const float xx = x + (218 + k * 312) * S, ww = 280 * S;
                u.text(xx, yy + 9 * S, T_TEXT, INK, n);
                u.textf(xx + ww, yy + 5 * S, T_BIG, AMB, 2, "%d", v);
                float q = (v - lo) / (float)(hi - lo);
                if (u.slider(xx, yy + 36 * S, ww, 34 * S, q)) v = lo + (int)(q * (hi - lo) / 5 + .5f) * 5, save = !u.down;
                u.text(xx, yy + 74 * S, T_SMALL, DIM, say_);
            };
            const int p = cfg.apm[t], q = cfg.wit[t], r = cfg.craft[t];
            dial(0, "APM", cfg.apm[t], APM_MIN, APM_MAX, p < 30 ? "one finger" : p < 70 ? "slow hands" : p < 130 ? "steady hands" : p < 210 ? "quick, helps in the fight" : "everywhere at once");
            dial(1, "Intellect", cfg.wit[t], 0, 100, q < 15 ? "hopeless" : q < 40 ? "learns slowly" : q < 65 ? "knows what it is doing" : q < 90 ? "answers what it sees" : "brilliant");
            dial(2, "Creativity", cfg.craft[t], 0, 100, r < 8 ? "only what the book says" : r < 35 ? "a surprise now and then" : r < 70 ? "raids, side attacks, odd plans" : "never does the usual");
        }
        // quick picks
        const float yq = y + 554 * S;
        static const char* QUICK[5] = { "All the same", "Hands v brains", "Artist v textbook", "Genius v the rest", "Surprise me" };
        for (int i = 0; i < 5; i++)
            if (u.button(x + 36 * S + i * 223 * S, yq, 215 * S, 40 * S, QUICK[i], false, true, T_TEXT)) {
                for (int t = 0; t < PLAYERS; t++) {
                    int &a = cfg.apm[t], &b = cfg.wit[t], &c = cfg.craft[t];
                    const bool one = !(t & 1);
                    if (i == 0) a = cfg.apm[0], b = cfg.wit[0], c = cfg.craft[0];
                    if (i == 1) a = one ? 300 : 40, b = one ? 20 : 100, c = 20;
                    if (i == 2) a = 120, b = 75, c = one ? 100 : 0;
                    if (i == 3) a = t ? 120 : 60, b = t ? 45 : 100, c = t ? 20 : 60;
                    if (i == 4) a = 10 + (int)(roll() % 59) * 5, b = (int)(roll() % 21) * 5, c = (int)(roll() % 21) * 5;
                }
                save = true;
            }
        // where
        for (int i = 0; i < NTHEME; i++) {
            const float ww = (w - 72 * S - 16 * S) / 3, xx = x + 36 * S + (i % 3) * (ww + 8 * S), yy = y + (610 + i / 3 * 50) * S, hh = 44 * S;
            const int k = u.hot(xx, yy, ww, hh);
            const bool on = cfg.labTheme == i;
            u.quad(xx, yy, ww, hh, on ? Rgba{ .24f, .20f, .10f, .95f } : k ? Rgba{ .19f, .21f, .225f, .95f } : SLOT);
            if (on) u.frame(xx, yy, ww, hh, 2 * S, AMB);
            else if (k) u.frame(xx, yy, ww, hh, tmax(1.0f, S), INK * .45f);
            u.world(i, xx + 28 * S, yy + hh * .5f, 18 * S);
            u.text(xx + 58 * S, yy + 8 * S, T_BIG, on ? AMB : INK, THEMES[i].name);
            u.text(xx + ww - 12 * S, yy + 13 * S, T_SMALL, DIM, SHAPE[THEMES[i].shape], 2);
            if (k == 2) cfg.labTheme = i, save = true;
        }
        const float yb = y + (tall - 74) * S;
        u.textf(x + 36 * S, y + 772 * S, T_TEXT, DIM, 0, "Land number %u", labSeed);
        if (u.button(x + 230 * S, y + 764 * S, 170 * S, 38 * S, "Another land", false, true, T_TEXT)) labSeed = roll();
        if (u.button(x + 410 * S, y + 764 * S, 170 * S, 38 * S, "Any world", false, true, T_TEXT)) cfg.labTheme = (int)(roll() % NTHEME), labSeed = roll(), save = true;
        if (u.button(x + 36 * S, yb, 180 * S, 52 * S, "Back") || escape) {
            page = PG_TITLE, lab = false, save = true;
            if (!m) title();
            break;
        }
        if (u.button(x + w - 356 * S, yb, 320 * S, 52 * S, "Watch", true)) playLab();
        break;
    }
    case PG_JOIN: {
        const float w = 760 * S, x = cx - w * .5f, y = H * .5f - 330 * S;
        u.panel(x, y, w, 660 * S);
        u.text(x + 36 * S, y + 18 * S, T_TITLE, INK, "JOIN A GAME");
        if (net.mode == NET_OFF) net.look(true);
        u.text(x + 36 * S, y + 104 * S, T_TEXT, DIM, "Your name");
        field(x + 200 * S, y + 96 * S, w - 236 * S, cfg.name, sizeof cfg.name, "Commander");
        u.text(x + 36 * S, y + 168 * S, T_TEXT, AMB, "On this network");
        float yy = y + 200 * S;
        const bool busy = net.mode == NET_JOINING;
        if (net.found.empty()) u.text(x + 36 * S, yy + 6 * S, T_TEXT, DIM, "Nobody is hosting here at the moment. Still looking...");
        for (size_t i = 0; i < net.found.size() && i < 4; i++, yy += 54 * S) {
            char b[120];
            const Found& g = net.found[i];
            snprintf(b, sizeof b, "%s   %s   %d in   %s", g.name, THEMES[g.theme].name, g.players, g.ip);
            if (u.button(x + 36 * S, yy, w - 72 * S, 46 * S, b, false, !busy, T_TEXT)) {
                char ip[32];
                snprintf(ip, sizeof ip, "%s", g.ip);
                net.join(ip, cfg.name);
                break;
            }
        }
        u.text(x + 36 * S, y + 440 * S, T_TEXT, DIM, "Or an address");
        field(x + 200 * S, y + 432 * S, w - 420 * S, cfg.ip, sizeof cfg.ip, "192.168.0.10");
        if (u.button(x + w - 206 * S, y + 432 * S, 170 * S, 40 * S, "Join", true, cfg.ip[0] && !busy)) net.join(cfg.ip, cfg.name), save = true, edit = 0;
        if (busy) u.text(x + 36 * S, y + 500 * S, T_TEXT, AMB, "Knocking...");
        else if (net.why[0]) u.wrap(x + 36 * S, y + 500 * S, w - 72 * S, T_TEXT, BAD, net.why);
        if (net.mode == NET_CLIENT) page = PG_SETUP, save = true, edit = 0;
        if (u.button(x + 36 * S, y + 586 * S, 180 * S, 50 * S, "Back") || (escape && !edit)) net.stop(), page = PG_TITLE, save = true;
        break;
    }
    case PG_OPTIONS: {
        const float w = 820 * S, x = cx - w * .5f, y = H * .5f - 390 * S;
        u.panel(x, y, w, 780 * S);
        u.text(x + 36 * S, y + 18 * S, T_TITLE, INK, "OPTIONS");
        float yy = y + 100 * S;
        auto num = [&](const char* n, int& v, int lo, int hi, const char* unit) {
            u.text(x + 36 * S, yy + 6 * S, T_BIG, INK, n);
            float q = (v - lo) / (float)(hi - lo);
            if (u.slider(x + 340 * S, yy, 340 * S, 38 * S, q)) v = lo + (int)(q * (hi - lo) + .5f), cfgDirty = true;
            u.textf(x + w - 36 * S, yy + 6 * S, T_BIG, AMB, 2, "%d%s", v, unit);
            yy += 50 * S;
        };
        auto yes = [&](const char* n, int& v) {
            u.text(x + 36 * S, yy + 6 * S, T_BIG, INK, n);
            if (u.button(x + w - 176 * S, yy, 140 * S, 40 * S, v ? "On" : "Off", v != 0, true, T_TEXT)) v ^= 1, cfgDirty = true;
            yy += 50 * S;
        };
        num("Volume", cfg.volume, 0, 100, "%"), num("Music", cfg.music, 0, 100, "%");
        num("Mouse speed", cfg.sens, 10, 300, "%"), num("Gamepad speed", cfg.padSens, 20, 250, "%"), num("Field of view", cfg.fov, 45, 80, "");
        yes("Fullscreen", cfg.fullscreen), yes("Wait for the screen (vsync)", cfg.vsync), yes("Turn at the screen edge in pointer mode", cfg.edge), yes("Look up and down swapped", cfg.invert), yes("First steps in the corner", cfg.hints);
        u.text(x + 36 * S, yy + 8 * S, T_BIG, INK, "Name");
        field(x + 340 * S, yy, w - 376 * S, cfg.name, sizeof cfg.name, "Commander");
        if (u.button(x + 36 * S, y + 706 * S, 180 * S, 50 * S, "Done") || (escape && !edit)) page = optFrom, save = cfgDirty = true, edit = 0;
        break;
    }
    case PG_HELP: {
        const float w = 1180 * S, h = tmin(980.0f, vh - 20) * S, x = cx - w * .5f, y = H * .5f - h * .5f;
        u.panel(x, y, w, h);
        static const char* TAB[4] = { "Controls", "Units", "Buildings", "Tips" };
        u.text(x + 36 * S, y + 18 * S, T_TITLE, INK, "HOW TO PLAY");
        for (int i = 0; i < 4; i++)
            if (u.button(x + w - (36 + (4 - i) * 138) * S, y + 34 * S, 130 * S, 42 * S, TAB[i], helpPage == i, true, T_TEXT)) helpPage = i;
        const float y0 = y + 104 * S;
        if (helpPage == 0) {
            static const char* L1[][2] = {
                { "W A S D, wheel", "Fly, and higher or lower" },
                { "Left click", "Select. Hold and sweep: a box" },
                { "Double or Ctrl+click", "All of that kind in view. On bare ground: nothing" },
                { "Shift", "Add to it, or queue orders" },
                { "Right click", "Go, attack, dig, repair, or set the rally" },
                { "Q  E  R  T  Z", "Attack, stop, hold, patrol, deploy: at the crosshair" },
                { "Ctrl+right click", "Attack towards there" },
                { "B, then a key", "Build. The nearest hauler goes. Shift: again" },
                { "The same keys", "Train, with a building selected. Shift: five" },
                { "H", "Cancel the last one in the queue" },
                { "F1 F2 F3 F4", "Idle hauler, army, everything that trains, Halls" },
                { "Ctrl+F2", "Only the army that is in the picture" },
                { "1 to 0", "Groups. Ctrl sets, Shift adds, twice jumps there" },
                { "N, Shift+N", "Half of them, nearest to the crosshair; the other half" },
                { "Y", "One kind out of the selection, the next, all again" },
                { "Space", "To the last message" },
                { "Alt + Q E R T", "Overclock, Mend, Scan, Barrage" },
                { "Tab", "Free pointer, to click the card and the map" },
                { "M", "Big map: click to go there" },
                { "Enter", "Chat, online" },
                { "F11, F12", "Fullscreen, screenshot" },
            };
            float yy = y0;
            for (auto& l : L1) u.text(x + 36 * S, yy, T_TEXT, AMB, l[0]), u.text(x + 256 * S, yy, T_TEXT, INK, l[1]), yy += 32 * S;
            u.text(x + 800 * S, y0, T_BIG, INK, "Gamepad (player 2)");
            static const char* G[][2] = { { "Sticks", "fly, look" }, { "Triggers", "down, up" }, { "A", "select, hold to sweep" }, { "X", "go, attack, dig" }, { "Y", "attack towards" }, { "B", "cancel" }, { "RB", "build menu" }, { "Hold LB + cross, A", "the card" }, { "LB + X Y B, R3", "the four powers" }, { "Cross", "army, training, idle, Halls" }, { "R3", "all of that kind" }, { "L3", "last message" } };
            yy = y0 + 44 * S;
            for (auto& l : G) u.text(x + 800 * S, yy, T_SMALL, AMB, l[0]), u.text(x + 950 * S, yy, T_SMALL, INK, l[1]), yy += 30 * S;
        } else if (helpPage < 3) {
            const int a = helpPage == 1 ? U_HAULER : B_HALL, n = helpPage == 1 ? 10 : 8;
            const float rh = tmin(80 * S, (h - 190 * S) / n);
            for (int i = 0; i < n; i++) {
                const Def& d = DEF[a + i];
                const float yy = y0 + i * rh;
                if (i & 1) u.quad(x + 24 * S, yy, w - 48 * S, rh, SLOT * .5f);
                u.icon(a + i, i & 3, x + 36 * S, yy + 2 * S, rh - 4 * S);
                u.text(x + 126 * S, yy + 6 * S, T_BIG, AMB, d.name);
                u.text(x + 126 * S, yy + 38 * S, T_SMALL, INK, d.blurb);
                float xx = x + 640 * S;
                auto one = [&](int sym, int v, Rgba c) {
                    if (v) u.sym(sym, xx, yy + 9 * S, 20 * S, c), u.textf(xx + 24 * S, yy + 7 * S, T_TEXT, INK, 0, "%d", v);
                    xx += 86 * S;
                };
                one(IC_ORE, d.ore, C_ORE), one(IC_GRAIN, d.grain, C_GRAIN), one(IC_FLUX, d.flux, C_FLUX), one(IC_MEN, d.supply, DIM);
                u.textf(x + 640 * S, yy + 38 * S, T_SMALL, DIM, 0, d.dmg > 0 ? "%d health   %d s   damage %d   range %d" : "%d health   %d s", (int)d.hp, (int)d.time, (int)d.dmg, (int)d.range);
                if (d.needs) u.textf(x + w - 36 * S, yy + 8 * S, T_SMALL, DIM, 2, "needs %s", DEF[d.needs].name);
            }
        } else {
            static const char* T[] = {
                "You are a drone nobody can shoot. You see what your units see, nothing else.",
                "Flatten every enemy building to win. Whoever has no Hall left is shown to everybody. After 23 minutes the world comes apart and buildings crumble until one shot fells them; at 29:30 whoever has more left standing wins.",
                "Ore pays for everything. 16 haulers on a field keep it busy, and it does run out: take a second field early. The rich ones lie in the middle or on the far side.",
                "A farm feeds eight and grows grain. Green soil in the build view grows more. Cut it by hand when it is gold and you get half as much again.",
                "Refineries stand on vents. Three haulers each.",
                "Riflemen beat Lancers and Shrikes for the money. Lancers beat Anvils, Stilts and Pelicans. Whippets run down Riflemen and haulers. Anvils beat Whippets and Riflemen up close.",
                "Longbows shoot 36 m but only deployed, and not at what stands next to them. Pelicans flatten buildings but cannot shoot back at aircraft.",
                "Aircraft go straight over water, cliffs and through the hole of a ring world. The other side of a planet is closer by air.",
                "Charge fills by itself. Overclock a Hall early, keep 70 for a Barrage on troops that stand close together.",
                "A green number on the card is a price in flux: machines stop without it. Red means you cannot pay.",
            };
            float yy = y0;
            for (const char* t : T) u.quad(x + 40 * S, yy + 8 * S, 8 * S, 8 * S, AMB), yy += u.wrap(x + 64 * S, yy, w - 110 * S, T_TEXT, INK, t) + 12 * S;
        }
        if (u.button(x + 36 * S, y + h - 66 * S, 180 * S, 50 * S, "Back") || escape) page = optFrom;
        break;
    }
    case PG_LOAD: {
        const Theme& T = THEMES[lob.theme];
        u.quad(0, 0, (float)W, (float)H, { .025f, .03f, .035f, 1 });
        u.world(lob.theme, cx, H * .32f, 150 * S);
        u.text(cx, H * .54f, T_TITLE, INK, T.name, 1);
        u.text(cx, H * .54f + 74 * S, T_BIG, DIM, T.about, 1);
        static const char* P[5] = { "Raising the land", "Growing trees", "Lighting the stars", "Setting out", "Waiting for the others" };
        const int k = job.state == 0 && online ? 4 : tmin(3, (int)job.part);
        u.text(cx, H * .74f, T_TEXT, AMB, P[k], 1);
        u.quad(cx - 200 * S, H * .74f + 34 * S, 400 * S, 4 * S, SLOT), u.quad(cx - 200 * S, H * .74f + 34 * S, 400 * S * (k + 1) / 5, 4 * S, AMB);
        if (online && escape) title();
        break;
    }
    case PG_RESULT: {
        if (!m) break;
        const Sim& s = m->s;
        const float w = 1100 * S, x = cx - w * .5f, y = H * .5f - 400 * S;
        u.panel(x, y, w, 800 * S);
        const bool look = seat[0].player < 0, won = !look && s.winner == s.pl[seat[0].player].team;
        char t[80] = "Nobody won";
        if (s.winner >= 0) {
            if (look || seats > 1) {
                char who[60] = "";
                for (int i = 0; i < PLAYERS; i++)
                    if (s.pl[i].in && s.pl[i].team == s.winner) snprintf(who + strlen(who), sizeof who - strlen(who), "%s%s", who[0] ? " and " : "", nameOf(i));
                snprintf(t, sizeof t, "%s won", who);
            } else
                snprintf(t, sizeof t, "%s", won ? "Victory" : "Defeat");
        }
        const bool wide = L.width(T_TITLE, t) > 660 * S; // two names
        u.text(x + 36 * S, y + (wide ? 36 : 18) * S, wide ? T_HEAD : T_TITLE, won || look ? AMB : seats > 1 ? INK : BAD, t);
        u.textf(x + w - 36 * S, y + 40 * S, T_HEAD, DIM, 2, "%s   %d:%02d", THEMES[s.w.theme].name, (int)s.now() / 60, (int)s.now() % 60);
        if (lab) { // how often who has won with these settings
            char b[200] = "";
            for (int i = 0; i < teamsOf(cfg.form); i++) snprintf(b + strlen(b), sizeof b - strlen(b), "%s%s %d", i ? ",  " : "", cfg.form == 1 ? (i ? "Amber and Violet" : "Azure and Vermilion") : COLNAME[i], tally[i]);
            if (draws) snprintf(b + strlen(b), sizeof b - strlen(b), ",  nobody %d", draws);
            u.textf(x + w - 36 * S, y + 80 * S, T_SMALL, DIM, 2, "Matches won with these settings:  %s", b);
        }
        // how much everybody had, minute by minute
        const float gx = x + 36 * S, gy = y + 110 * S, gw = w - 72 * S, gh = 300 * S;
        u.quad(gx, gy, gw, gh, SLOT * .6f);
        int most = 1, n = 2;
        for (const Player& q : s.pl)
            for (int i = 0; i < q.ncurve; i++) most = tmax(most, q.curve[i]), n = tmax(n, q.ncurve);
        for (int i = 0; i < n; i += 5) u.quad(gx + gw * i / (n - 1), gy, 1, gh, LINE * .6f), i < n - 1 && u.textf(gx + gw * i / (n - 1) + 5 * S, gy + gh - 24 * S, T_SMALL, DIM, 0, "%d min", i);
        u.text(gx + 10 * S, gy + 6 * S, T_SMALL, DIM, "Worth of army and base");
        for (int p2 = 0; p2 < PLAYERS; p2++) {
            const Player& q = s.pl[p2];
            for (int i = 1; q.in && i < q.ncurve; i++) u.line(gx + gw * (i - 1) / (n - 1), gy + gh - (gh - 34 * S) * q.curve[i - 1] / most, gx + gw * i / (n - 1), gy + gh - (gh - 34 * S) * q.curve[i] / most, 3 * S, rgba(TEAMCOL[p2]));
        }
        static const char* C[6] = { "", "Dug", "Made", "Destroyed", "Lost", "Orders a minute" };
        const float col[6] = { 0, 400, 520, 620, 760, 890 };
        float yy = gy + gh + 24 * S;
        for (int i = 1; i < 6; i++) u.text(gx + col[i] * S, yy, T_SMALL, DIM, C[i]);
        yy += 28 * S;
        for (int i = 0; i < PLAYERS; i++) {
            const Player& q = s.pl[i];
            if (!q.in) continue;
            u.quad(gx, yy + 6 * S, 16 * S, 16 * S, rgba(TEAMCOL[i]));
            char b[60];
            snprintf(b, sizeof b, q.bot && !q.tuned ? "%s (%s bot)" : "%s", nameOf(i), SKILL[tmin(q.skill, SKILLS - 1)]);
            if (q.tuned) {
                char l[260];
                snprintf(l, sizeof l, "APM %d, intellect %d, creativity %d.  ", q.apm, q.wit, q.craft);
                const std::vector<int>& pl_ = m->bot[i].played;
                for (size_t j = 0; j < pl_.size() && j < 6; j++) snprintf(l + strlen(l), sizeof l - strlen(l), "%s%s", j ? ", " : "", j == 5 ? "..." : PLAN[pl_[j]].name);
                u.text(gx + 28 * S, yy + 31 * S, T_SMALL, DIM, l);
            }
            u.text(gx + 28 * S, yy, T_BIG, s.winner == q.team ? AMB : INK, b);
            const int v[5] = { q.mined, q.made, q.kills, q.lost, (int)(q.cmds / tmax(.2f, s.now() / 60)) };
            for (int j = 0; j < 5; j++) u.textf(gx + col[j + 1] * S, yy, T_BIG, INK, 0, "%d", v[j]);
            yy += (q.tuned ? 61 : 38) * S;
        }
        const float yb = y + 724 * S;
        if (u.button(x + 36 * S, yb, 240 * S, 52 * S, "To the title") || escape) {
            title();
            break;
        }
        if (net.mode == NET_HOST || net.mode == NET_CLIENT) {
            if (u.button(x + w - 336 * S, yb, 300 * S, 52 * S, "Waiting room", true)) {
                online = false, attract = true, page = PG_SETUP, net.chat.clear();
                for (Seat& q : seat) q.sel.clear(), q.mode = MD_NONE;
                seat[0].player = -1, seats = 1;
                if (net.mode == NET_HOST) net.over();
            }
        } else {
            if (u.button(x + 296 * S, yb, 240 * S, 52 * S, "Change things")) {
                attract = true, seats = 1, seat[0].player = -1, page = lab ? PG_LAB : PG_SETUP;
            }
            if (u.button(x + w - 336 * S, yb, 300 * S, 52 * S, "Again", true)) {
                if (lab) labSeed = roll(), playLab();
                else lob.seed = roll(), play(lob);
            }
        }
        break;
    }
    }
    last = u.count;
}
