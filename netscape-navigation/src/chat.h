// chat.h - DoorWays Chat: rooms full of people who talk with each other, and a little with you. Part of desk.h.
// A room plays one conversation of web\chat.txt after the other, with the same person for the same letter. In between somebody
// changes the subject, posts an address, comes, or goes. What you say is heard (hear() in talk.h) and one or two people react.
#pragma once
#ifdef _MSC_VER
#pragma optimize("s", on)   // small instead of fast: people do not type that quickly
#endif

struct ChatLine { TalkKind kind; str who, t; };            // who says it, or comes, or goes
struct ChatRoom {
    std::vector<std::pair<str, str>> log;                  // who, what. "*" is the room itself
    std::vector<str> who;
    std::deque<ChatLine> plan;                             // what will be said next
    std::vector<str> cast;                                 // the people of this conversation: they stay until it is over
    std::vector<int> order; size_t at = 0;                 // every conversation comes once before one comes again
    str x, o;                                              // what they talk about, and what it was before
    double next = 0, nudge = 0, asked = -1e9;
    struct Due { double t; str who, s; };
    std::vector<Due> due;                                  // answers to you
    str said;                                              // the last thing you said
    bool here = false, been = false;
};
static ChatRoom CR[NROOM];

static str newName(const ChatRoom& q) {
    for (;;) { const str n = fitText(UI(), handle(DR), 128); if (std::find(q.who.begin(), q.who.end(), n) == q.who.end() && n != GS.nick) return n; }
}
static str somebody(const ChatRoom& q, const std::vector<str>& but) {
    std::vector<str> v;
    for (auto& w : q.who) if (std::find(but.begin(), but.end(), w) == but.end()) v.push_back(w);
    return v.empty() ? q.who[DR.i((int)q.who.size())] : v[DR.i((int)v.size())];
}
static TalkWords chatWords(const ChatRoom& q) { TalkWords k; k.x = q.x; k.o = q.o; return k; }

// Puts a conversation on the plan. Its people are picked now, so their names can be in what the others say
static void planTalk(ChatRoom& q, const Talk& talk, std::map<str, str>& cast, bool asides) {
    str u, subject; linkAndSubject(DR, u, subject);        // one address and its subject for the whole conversation
    auto person = [&](const str& role) -> str {
        auto it = cast.find(role); if (it != cast.end()) return it->second;
        std::vector<str> had = q.cast;
        const str n = somebody(q, had); q.cast.push_back(n); return cast[role] = n;
    };
    auto text = [&](str s) {
        for (char r = 'a'; r <= 'd'; r++) if (const str k = str("{") + r + "}"; has(s, k.c_str())) s = swapAll(s, k, person(str(1, r)));
        return talkFill(swapAll(swapAll(s, "{U}", u), "{T}", subject), DR, chatWords(q));
    };
    int i = 0;
    for (auto& l : talk.v) {
        const str who = l.who.empty() ? "*" : person(l.who);
        q.plan.push_back({ l.kind, who, text(l.t) });
        i++;
        if (asides && l.kind == TK_SAY && i > 1 && i < (int)talk.v.size() && DR.ch(.09f)) {   // somebody who only reads along
            const str by = somebody(q, q.cast);
            q.plan.push_back({ TK_SAY, by, swapAll(talkPick("side", DR), "{a}", who) });
        }
    }
}
static void planComing(ChatRoom& q) {
    const str n = newName(q), a = somebody(q, {}), b = somebody(q, { a });
    auto say = [&](const str& who, const char* list, const str& to) { q.plan.push_back({ TK_SAY, who, swapAll(swapAll(talkPick(list, DR), "{a}", to), "{b}", to) }); };
    q.plan.push_back({ TK_COME, n, "" });
    say(a, "greet", n);
    if (DR.ch(.4f)) say(b, "greet", n);
    say(n, "greetback", a);
}
static void planGoing(ChatRoom& q) {
    const str n = somebody(q, {}), a = somebody(q, { n }), b = somebody(q, { n, a });
    q.plan.push_back({ TK_SAY, n, talkPick("leaving", DR) });
    q.plan.push_back({ TK_SAY, a, swapAll(talkPick("farewell", DR), "{a}", n) });
    q.plan.push_back({ TK_LEAVE, n, "has left the room" });
    if (DR.ch(.35f)) q.plan.push_back({ TK_SAY, b, swapAll(talkPick("farewell", DR), "{a}", n) });
}
static void planNext(int r) {
    ChatRoom& q = CR[r];
    q.cast.clear();
    std::map<str, str> cast;
    const bool started = !q.x.empty();
    if (started && DR.ch(.3f)) {
        if (q.who.size() < 8 || (q.who.size() < 13 && DR.ch(.5f))) planComing(q); else planGoing(q);
        return;
    }
    if (started && DR.ch(.16f)) { const auto& v = talks("link"); planTalk(q, v[DR.i((int)v.size())], cast, false); return; }
    // the room's own conversations and the ones for everybody, shuffled
    const auto &own = talks(str("room ") + ROOMS[r].name), &all = talks("room *");
    const int n = (int)(own.size() + all.size());
    if (q.at >= q.order.size()) {
        q.order.resize(n); q.at = 0;
        for (int i = 0; i < n; i++) q.order[i] = i;
        for (int i = n - 1; i > 0; i--) std::swap(q.order[i], q.order[DR.i(i + 1)]);
        if (!started) for (int i = 0; i < n; i++) if (q.order[i] < (int)own.size()) { std::swap(q.order[0], q.order[i]); break; }   // a room begins with something of its own
    }
    const int k = q.order[q.at++];
    const Talk& t = k < (int)own.size() ? own[k] : all[k - own.size()];
    q.o = q.x; q.x = t.name;
    if (started && DR.ch(.6f)) {                           // the one who changes the subject also begins
        const auto& hops = talks("hop");
        planTalk(q, hops[DR.i((int)hops.size())], cast, false);
        const str a = cast["a"]; cast.clear();
        if (!t.v.empty()) cast[t.v[0].who] = a;
        q.cast = { a };
    }
    planTalk(q, t, cast, true);
}
static void chatDo(ChatRoom& q, const ChatLine& l) {
    if (l.kind == TK_SAY) { q.log.push_back({ l.who, speakAs(l.who, l.t) }); return; }
    if (l.kind == TK_LEAVE) {
        q.who.erase(std::remove(q.who.begin(), q.who.end(), l.who), q.who.end());
        q.log.push_back({ "*", l.who + " " + l.t });
    } else if (l.kind == TK_COME) { q.who.push_back(l.who); q.log.push_back({ "*", l.who + " has joined" }); }
    else q.log.push_back({ "*", l.t });
}
static double typingTime(const str& t) { return 900 + std::min(90, (int)t.size()) * 34 + DR.i(1700); }

// You come in. The others are in the middle of something
static void chatEnter(int r) {
    ChatRoom& q = CR[r];
    if (q.here) return;
    q.here = true;
    if (q.who.empty()) for (int i = 0, n = 8 + DR.i(5); i < n; i++) q.who.push_back(newName(q));
    q.due.clear();
    q.log.push_back({ "*", str(q.been ? "You are back in " : "You are now in ") + ROOMS[r].name + ". " + ROOMS[r].topic });
    if (q.x.empty()) planNext(r);
    for (int i = 0; i < 2 && !q.been && q.plan.size() > 3; i++) { chatDo(q, q.plan.front()); q.plan.pop_front(); }
    double t = g_now + 1400 + DR.i(1200); str had, before;
    for (int i = 0, n = DR.ch(.45f) ? 2 : 1; i < n; i++, t += 900 + DR.i(1500)) {
        str s; do s = talkPick(q.been ? "me again" : "me enter", DR); while (s == before); before = s;
        const str by = somebody(q, { had }); had = by;
        q.due.push_back({ t, by, talkFill(s, DR, chatWords(q)) });
    }
    q.next = std::max(q.next, t); q.nudge = g_now + 90000 + DR.i(90000); q.been = true;
}
static void chatLeave(int r) {
    ChatRoom& q = CR[r];
    if (!q.here) return;
    q.here = false; q.due.clear();
    q.log.push_back({ "*", GS.nick + " has left the room" });
    if (hear(q.said).kind != "bye") { const str by = somebody(q, {}); q.log.push_back({ by, speakAs(by, talkFill(talkPick("me left", DR), DR, chatWords(q))) }); }
}
static void chatTick(int r) {
    ChatRoom& q = CR[r];
    for (size_t i = 0; i < q.due.size();) {
        if (g_now < q.due[i].t) { i++; continue; }
        const auto d = q.due[i]; q.due.erase(q.due.begin() + i);
        q.log.push_back({ d.who, speakAs(d.who, d.s) }); sChat();
        if (d.who == "starla97" && has(d.s, "Y") && r == 0) letter(5);
    }
    if (g_now > q.next) {
        if (q.plan.empty()) planNext(r);
        else {
            const ChatLine l = q.plan.front(); q.plan.pop_front(); chatDo(q, l);
            // a new conversation needs a moment, and nobody types while the room is telling something
            q.next = g_now + (q.plan.empty() ? 2200 + DR.i(3800) : q.plan.front().kind == TK_SAY ? typingTime(q.plan.front().t) : 700);
        }
    }
    if (g_now > q.nudge && q.due.empty()) {                // somebody remembers that you are here
        q.nudge = g_now + 150000 + DR.i(150000); q.asked = g_now;
        q.due.push_back({ g_now + 300, somebody(q, {}), talkFill(talkPick("nudge", DR), DR, chatWords(q)) });
        q.next = std::max(q.next, g_now + 7000);
    }
    while (q.log.size() > 90) q.log.erase(q.log.begin());
}
static void chatSay(int r, const str& s) {
    ChatRoom& q = CR[r];
    if (q.who.empty()) chatEnter(r);
    q.log.push_back({ GS.nick, s }); helperEvent("chat", s);
    q.nudge = g_now + 150000 + DR.i(150000);
    if (r == 0 && has(lower(s), "starla")) {
        q.due.push_back({ g_now + 1500, "*", "it is suddenly very quiet in here" });
        q.due.push_back({ g_now + 3600, "starla97", GS.piece[5] ? "[away] i already gave you mine. it was the Y" : "[away] you know my name. so this is for you: Y" });
        q.next = std::max(q.next, g_now + 7000);
        return;
    }
    Remark h = hear(s);
    if (!q.said.empty() && lower(s) == lower(q.said) && h.kind != "hello" && h.kind != "bye") h.kind = "same";
    q.said = s;
    // lightly: mostly one answer, sometimes two, sometimes they are busy. Nobody forgets to say hello
    const bool polite = h.kind == "hello" || h.kind == "bye", asked = g_now - q.asked < 30000; q.asked = -1e9;
    const int n = polite ? 1 + DR.i(3) : !asked && !has(s, "?") && DR.ch(.2f) ? 0 : DR.ch(.32f) ? 2 : 1;
    std::vector<str> by, used; double t = g_now;
    // whoever you call by name answers
    for (auto& w : q.who) if (has(lower(s), lower(w).c_str())) { by.push_back(w); break; }
    TalkWords k = chatWords(q);
    for (int i = 0; i < std::max(n, (int)by.size()); i++) {
        if (i >= (int)by.size()) by.push_back(somebody(q, by));
        str a;
        if (i && !polite) { k.r = by[i - 1]; a = talkFill(talkPick("react second", DR), DR, k); }
        else a = react(h, DR, k, used);
        if (std::find(used.begin(), used.end(), a) != used.end()) continue;
        used.push_back(a);
        t += typingTime(a);
        q.due.push_back({ t, by[i], a });
    }
    q.next = std::max(q.next, t + 1600 + DR.i(1500));
}
// You are out as soon as the window is closed or the phone line is gone
static void chatWatch(int room) { for (int r = 0; r < NROOM; r++) if (r != room) chatLeave(r); }

struct ChatWin : Win {
    int room = 0, sc = 0, lastN = -1; str in;
    ChatWin() { title = "DoorWays Chat"; icon = "speechbubble"; w = 720; h = 470; sizable = true; }
    static str line(const std::pair<str, str>& l) { return l.first == "*" ? "*** " + l.second : "<" + l.first + "> " + l.second; }
    static u32 ink(const str& who) {
        static const u32 NC[] = { 0x902020, 0x206020, 0x702080, 0x805000, 0x006070, 0x404090 };
        return who == "*" ? 0x808080 : who == GS.nick ? 0x000000 : who == "starla97" ? 0xC02090 : NC[hashStr(who) % 6];
    }
    void say() { chatSay(room, trim(in)); in.clear(); sc = 1 << 28; lastN = -1; }
    void run(Box c, bool act) override {
        if (!g_online) {
            ut(c.x + 30, c.y + 40, "You are alone in here, because you are not connected.");
            if (button(c.x + 30, c.y + 66, 120, 26, "Connect")) Nav_dial("");
            return;
        }
        for (int i = 0; i < NROOM; i++) if (button(c.x + 4, c.y + 6 + i * 27, 116, 24, ROOMS[i].name, true, i == room)) { room = i; lastN = -1; }
        chatEnter(room); chatTick(room);
        ChatRoom& q = CR[room];
        ut(c.x + 126, c.y + 6, fitText(UI(), str("Topic: ") + ROOMS[room].topic, c.w - 270));
        // what was said
        const Box a = { c.x + 126, c.y + 22, c.w - 126 - 144, c.h - 22 - 34 }; bevel(a.x, a.y, a.w, a.h, true, U_PAPER);
        const int W = a.w - 34; int H = 8;
        std::vector<int> tall;
        for (auto& l : q.log) { tall.push_back(linkText(0, 0, W, line(l), 0, false, nullptr)); H += tall.back(); }
        if (lastN < 0 || sc >= lastN - a.h - 4) sc = 1 << 28;   // stay at the bottom, unless somebody reads further up
        lastN = H;
        if (hot(a)) sc -= IN_.wheel * 45;
        scrollbar({ a.x + a.w - 18, a.y + 2, 16, a.h - 4 }, H, sc, this);
        str go;
        { ClipTo k({ a.x + 2, a.y + 2, a.w - 20, a.h - 4 }); int y = a.y + 6 - sc; size_t i = 0;
          for (auto& l : q.log) { if (y > a.y - 80 && y < a.y + a.h) linkText(a.x + 8, y, W, line(l), ink(l.first), true, &go); y += tall[i++]; } }
        // who is here
        const Box b = { c.x + c.w - 140, c.y + 22, 136, a.h }; bevel(b.x, b.y, b.w, b.h, true, U_PAPER);
        { ClipTo k({ b.x + 2, b.y + 2, b.w - 4, b.h - 4 }); int y = b.y + 6; ut(b.x + 6, y, fitText(UIB(), GS.nick, 122), U_INK, true); for (auto& w_ : q.who) ut(b.x + 6, y += 15, w_); }
        if (act) { typeIn(in, 160); if (keyHit(VK_RETURN) && !trim(in).empty()) say(); }
        fieldBox(c.x + 126, c.y + c.h - 29, c.w - 126 - 144, 25, in, act, g_now);
        if (button(c.x + c.w - 140, c.y + c.h - 29, 136, 25, "Say it") && !trim(in).empty()) say();
        if (!go.empty()) browse(go);
    }
};

// Somebody writes to you alone. They say hello, want something, answer a few times, and have to go
struct ImWin : Win {
    str who, in; std::vector<std::pair<bool, str>> log; std::deque<std::pair<double, str>> due; int answers = 0; bool gone = false;
    ImWin() {
        who = handle(DR); title = "Message from " + who; icon = "speechbubble"; w = 380; h = 230;
        x = SW - w - 150 - DR.i(80); y = SH - h - 60 - DR.i(80);
        log.push_back({ false, speakAs(who, talkFill(talkPick("im hello", DR), DR, {})) });
        due.push_back({ g_now + 5000 + DR.i(4000), talkFill(talkPick("im after", DR), DR, {}) });
    }
    void say(const str& s) {
        log.push_back({ true, s });
        if (gone) return;
        const Remark h = hear(s); double t = std::max(g_now, due.empty() ? 0. : due.back().first) + 700;
        const str a = react(h, DR, {}); t += typingTime(a); due.push_back({ t, a });
        if (h.kind == "bye") gone = true;
        else if (++answers > 3 && DR.ch(.4f)) { const str e = talkFill(talkPick("im end", DR), DR, {}); due.push_back({ t + typingTime(e), e }); gone = true; }
    }
    void run(Box c, bool act) override {
        bevel(c.x + 4, c.y + 4, c.w - 8, c.h - 40, true, U_PAPER);
        str go;
        auto line = [&](const std::pair<bool, str>& l) { return (l.first ? GS.nick : who) + ": " + l.second; };
        { ClipTo k({ c.x + 6, c.y + 6, c.w - 12, c.h - 44 }); int H = 0;
          for (auto& l : log) H += linkText(0, 0, c.w - 28, line(l), 0, false, nullptr) + 3;
          int y = c.y + 10 + std::min(0, c.h - 54 - H);
          for (auto& l : log) y += linkText(c.x + 12, y, c.w - 28, line(l), l.first ? 0 : 0x902020, true, &go) + 3; }
        if (!due.empty() && g_now > due.front().first) { log.push_back({ false, speakAs(who, due.front().second) }); due.pop_front(); sChat(); }
        if (act) { typeIn(in, 120); if (keyHit(VK_RETURN) && !trim(in).empty()) { say(trim(in)); in.clear(); } }
        fieldBox(c.x + 4, c.y + c.h - 31, c.w - 8, 25, in, act, g_now);
        if (!go.empty()) browse(go);
    }
};
