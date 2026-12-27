// forum.h - www.forumz.net: who writes there, what a thread says, and its pages. Part of site.h.
// Every thread is one conversation: the same people stay in it, a quote is what the answer really answers, and moderators close it
// when it goes too far. The words are in web\threads.txt (whole threads) and web\forum.txt (threads about any subject); see talk.h.
#pragma once

static const int USERS = 400, STARLA_ID = 97;
static const char* const FORUM_T = "www.forumz.net/t/";
static bool isModerator(int id) { return id % 9 == 0; }
static str nameOf(int id) { Rng g((u64)id * 7 + 1009); return id == STARLA_ID ? "starla97" : handle(g); }

struct User { str name, rank; int posts; PicP face, sig; str url; bool link = false; };   // link: the signature is a button that leads to their page
static User userOf(int id) {
    Rng g((u64)id * 7 + 1009);
    User u;
    u.name = id == STARLA_ID ? "starla97" : handle(g);
    u.posts = id % 7 ? 1 + g.i(9000) : 1;
    u.rank = isModerator(id) ? "Moderator" : split(RANKS, '|')[std::min(9, (int)(log(u.posts + 1.) * 1.05))];
    Roll a;
    a.kind = g.ch(.6f) ? KD_FACE : KD_AVATAR; a.size = a.kind == KD_FACE ? 0 : 2; a.text = u.name.substr(0, 8);
    u.face = rollPic(g, a);
    if (g.ch(.72f) || id == STARLA_ID) {
        static const int KS[] = { KD_BAR, KD_BAR, KD_BARS, KD_SIG, KD_SIG, KD_FAN, KD_STATS };
        Roll s;
        s.kind = KS[g.i(7)];
        if (s.kind == KD_BARS) s.size = g.i(2);
        if (s.kind == KD_SIG) s.text = upper(u.name).substr(0, 12);
        if (id == STARLA_ID) { s.kind = KD_SIG; s.text = "STARLA"; s.trend = trendId("mystic"); s.motif = motifId("star"); }
        u.sig = rollPic(g, s);
    }
    u.url = id == STARLA_ID ? "home.compuswerve.net/~starla97" : randUrl(g);
    u.link = id == STARLA_ID || (u.sig && g.ch(.4f));
    if (u.link && id != STARLA_ID) u.sig = linkPic(g.ch(.7f) ? KD_BUTTON : KD_BANNER, u.url);
    return u;
}

// ------------------------------------------------------------------ the boards
// subjects: what a board is about, as names from words.h. Empty: everything
struct Board { const char *name, *line, *icon, *subjects; };
static const Board BOARDS[] = {
    { "General", "Everything, but shorter", "balloon", "" },
    { "Questions", "There are stupid ones", "question", "" },
    { "Computers & Soup", "Merged in 1996, nobody knows why", "computer", "Computers|Cooking|Baud Rates|Keyboards|Calculators|Batteries|Desk Fans|Toasters|Cheese|Cassettes|Y2K|Robots" },
    { "The Unexplained", "Lights, noises, Gary", "ufo", "UFOs|Conspiracies|Bigfoot|Vampires|Skeletons|Fairies|Wolves|Clocks|Magnets|Telephones|Ham Radio|Magic Tricks|Gardens" },
    { "Buying & Selling", "Gravel only, please", "price tag", "" },
    { "Animals", "No bees (see Bees)", "cat", "Frogs|Hamsters|Cats|Wolves|Dolphins|Fishing|Snails|Octopuses|Dogs|Horses|Birdwatching|Pigeons|Goats|Dinosaurs" },
    { "Bees", "Bees", "bee", "Bees" },
    { "Off Topic", "What was the topic", "dice", "" },
    // upstairs: a - means that every thread here is written by hand, in web\threads*.txt
    { "The Repair Bench", "Bring the part you dropped", "screwdriver", "-" },
    { "Chemistry", "Label it BEFORE you put it in the fridge", "flask", "-" },
    { "Biology", "Everything is wet inside", "frog", "-" },
    { "History", "It was always somebody's brother", "certificate", "-" },
    { "Books & Writing", "No spoilers for anything after 1850", "books", "-" },
    { "Art & Music", "Your kid could NOT do that", "palette", "-" },
    { "Physics & Space", "Bring a jacket", "atom", "-" },
    { "Cars, Tools & Houses", "Measure once, post twice", "wrench", "-" },
    { "Love & Neighbors", "Nobody here is qualified", "heart", "-" },
    { "True Stories", "Mostly", "speechbubble", "-" },
    { "Great Ideas", "Patent pending, money also pending", "bulb", "-" },
};
static const int NBOARD = (int)(sizeof BOARDS / sizeof *BOARDS);
enum { BD_UNEXPLAINED = 3, BD_SELLING = 4, BD_ANIMALS = 5, BD_UPSTAIRS = 8 };   // the first BD_UPSTAIRS ones have endless threads
static const std::vector<int>& writtenFor(int board);
static int threadsOn(int board) { return board < BD_UPSTAIRS ? 900 + board * 377 : (int)writtenFor(board).size(); }

static int topicNamed(const str& name) { for (int t = 0; t < NTOPIC; t++) if (name == TOPICS[t].name) return t; return -1; }
static const std::vector<int>& subjectsOf(int board) {
    static std::vector<int> v[NBOARD];
    if (v[board].empty()) {
        if (board >= BD_UPSTAIRS) return v[board];
        if (*BOARDS[board].subjects) { for (auto& s : split(BOARDS[board].subjects, '|')) v[board].push_back(topicNamed(s)); }
        else for (int t = 0; t < NTOPIC; t++) v[board].push_back(t);
    }
    return v[board];
}

// ------------------------------------------------------------------ the threads
// web\stories.txt: the rest of the first post, and a side discussion about it, which is returned
static Talk storyFor(const str& title, Talk& talk) {
    const auto& s = talks("story " + title); if (s.empty() || s[0].v.empty() || talk.v.empty()) return {};
    Talk side = s[0]; talk.v[0].t += "<br><br>" + side.v[0].t; side.v.erase(side.v.begin()); return side;
}
struct WholeThread { str title; int board; Talk talk; };
static const std::vector<WholeThread>& wholeThreads() {    // web\threads.txt
    static std::vector<WholeThread> v;
    if (v.empty()) for (auto& s : talkSections()) if (s.head.compare(0, 7, "thread ") == 0) {
        const size_t bar = s.head.rfind(" | ");
        WholeThread t{ trim(s.head.substr(7, bar - 7)), -1, talksIn(s.lines)[0] };
        for (int b = 0; b < NBOARD; b++) if (s.head.substr(bar + 3) == BOARDS[b].name) t.board = b;
        storyFor(t.title, t.talk);
        v.push_back(std::move(t));
    }
    return v;
}
static int threadCount() { return (int)wholeThreads().size(); }
static const std::vector<int>& writtenFor(int board) {     // their numbers, the newest first
    static std::vector<int> v[NBOARD]; static bool done = false;
    if (!done) { done = true; for (int i = threadCount() - 1; i >= 0; i--) if (wholeThreads()[i].board >= 0) v[wholeThreads()[i].board].push_back(i); }
    return v[board];
}
struct ThreadIdea { str title, boards; std::vector<Talk> parts; Talk side; };
static const std::vector<ThreadIdea>& ideasFor(int board) {   // web\forum.txt
    static std::vector<ThreadIdea> v[NBOARD];
    if (v[board].empty()) for (auto& s : talkSections()) if (s.head.compare(0, 6, "title ") == 0) {
        const size_t bar = s.head.rfind(" | ");
        const str boards = s.head.substr(bar + 3);
        if (has(boards, num(board).c_str()) || (board != BD_SELLING && has(boards, "0"))) { ThreadIdea i{ trim(s.head.substr(6, bar - 6)), boards, talksIn(s.lines), {} }; i.side = storyFor(i.title, i.parts[0]); v[board].push_back(std::move(i)); }
    }
    return v[board];
}

// re: the post it answers, part: the words from it that are quoted (all of it if empty). notes: small print of the forum. bars: across the page, under the post
struct Post { int u; str t; int re = -1; str part; std::vector<str> notes, bars, quoted; };   // quoted: what others quote from this one
struct Thread { str title; int board = 0, op = 0; bool locked = false; std::vector<Post> v; std::map<str, int> cast; str thing; int topic = -1; };

static int openerOf(int id) { int u = (int)((u64)(u32)id * 13 + 5) % USERS; return u == STARLA_ID || isModerator(u) ? u + 1 : u; }
// The person behind a letter. Everybody in a thread is somebody else
static int castAs(Thread& t, const str& role, Rng& g) {
    auto it = t.cast.find(role);
    if (it != t.cast.end()) return it->second;
    for (;;) {
        const int u = role == "mod" ? 9 * (1 + g.i(USERS / 9 - 1)) : g.i(USERS);
        bool taken = u == STARLA_ID || (role != "mod" && isModerator(u));
        for (auto& c : t.cast) taken |= c.second == u || nameOf(c.second) == nameOf(u);
        if (!taken) return t.cast[role] = u;
    }
}
static str withNames(str s, Thread& t, Rng& g) {
    static const char* const ROLES[] = { "op", "mod", "a", "b", "c", "d", "e", "f", "g", "h", "p", "q", "r" };
    for (auto* r : ROLES) if (const str k = str("{") + r + "}"; has(s, k.c_str())) s = swapAll(s, k.c_str(), nameOf(castAs(t, r, g)));
    return s;
}
static str aboutThing(str s, const Thread& t) { return t.topic < 0 ? s : swapAll(swapAll(s, "{t}", t.thing), "{T}", lower(TOPICS[t.topic].name)); }
// Nobody quotes a whole letter: its first sentences are enough
static str firstWords(const str& s) {
    if (s.size() <= 220) return "";
    size_t best = 0; for (size_t i = 20; i < 190; i++) if ((strchr(".!?", s[i]) && s[i + 1] == ' ') || s.compare(i + 1, 4, "<br>") == 0) best = i + 1;
    if (!best) best = s.rfind(' ', 180);
    return s.substr(0, best);
}
static void playInto(Thread& t, const Talk& talk, Rng& g) {
    auto text = [&](const str& s) { return fillIn(withNames(aboutThing(s, t), t, g), g); };
    std::map<str, int> last;                               // what everybody said last, for the quotes
    for (int i = 0; i < (int)t.v.size(); i++) for (auto& c : t.cast) if (c.second == t.v[i].u) last[c.first] = i;
    for (auto& l : talk.v) {
        if (l.kind == TK_NOTE || l.kind == TK_BAR) {
            if (t.v.empty()) continue;
            (l.kind == TK_NOTE ? t.v.back().notes : t.v.back().bars).push_back(text(l.t));
            if (l.t.compare(0, 6, "LOCKED") == 0) t.locked = true;
            continue;
        }
        Post p; p.u = castAs(t, l.who, g); p.t = text(l.t);
        if (!l.to.empty() && last.count(l.to)) p.re = last[l.to];
        // a quote of the post right above it is not needed every time
        if (l.part.empty()) { if (p.re == (int)t.v.size() - 1 && g.ch(.55f)) p.re = -1; }
        else { p.part = text(l.part); for (int i = (int)t.v.size() - 1; i >= 0; i--) if (t.v[i].u == t.cast[l.to] && has(t.v[i].t, p.part.c_str())) { p.re = i; break; } }
        if (p.re >= 0 && (p.part.empty() || !has(t.v[p.re].t, p.part.c_str()))) p.part = firstWords(t.v[p.re].t);
        if (!p.part.empty()) t.v[p.re].quoted.push_back(p.part);
        last[l.who] = (int)t.v.size();
        t.v.push_back(std::move(p));
    }
}
static Thread starlaThread() {
    Thread t; t.title = "has anyone seen starla97?"; t.board = BD_UNEXPLAINED; t.op = 41;
    t.cast = { { "op", 41 }, { "a", 12 }, { "b", 220 } };
    t.v = { { 41, "she used to post here every night. then in march she stopped. does anyone know anything" }, { STARLA_ID, "test. does this still work. my page is still up, look at my signature (click it)" },
        { 12, "she was looking for the end of the internet. there is no end i checked", 0 }, { 220, "sign her guestbook. she always answered the guestbook" },
        { 305, "i asked the oracle about her and it gave me a letter. ONE letter. what do i do with one letter" }, { 41, "keep it. i think there are more", 4 }, { 41, "bump" }, { 41, "bump" },
        { 88, "someone in #lobby says her name works like a password. just say it there" } };
    return t;
}
static Thread makeThread(int id) {
    Thread t; t.op = openerOf(id); t.cast["op"] = t.op;
    Rng g((u64)(u32)id * 31 + 5);
    if (id >= 0 && id < threadCount()) {
        const WholeThread& w = wholeThreads()[id];
        t.title = w.title; t.board = w.board;
        playInto(t, w.talk, g);
        return t;
    }
    t.board = clampv(id / 100000, 0, BD_UPSTAIRS - 1);
    // the titles of a board come one after the other, so that no page has the same one twice; the subject is a surprise
    const auto& ideas = ideasFor(t.board); const auto& subjects = subjectsOf(t.board);
    const u32 n = (u32)id % 100000, m = (u32)ideas.size(), step = m % 5 ? 5 : m % 7 ? 7 : 11;
    const ThreadIdea& idea = ideas[(n * step + t.board) % m];
    t.topic = subjects[g.i((int)subjects.size())];
    const auto things = split(TOPICS[t.topic].things, ',');
    t.thing = things[t.board == BD_ANIMALS ? 0 : g.i((int)things.size())];
    t.title = aboutThing(idea.title, t);
    playInto(t, idea.parts[0], g); playInto(t, idea.side, g);
    const auto& asides = talks(str("topic ") + TOPICS[t.topic].name);
    if (const int k = (int)asides.size()) {
        const int first = g.i(k), how = g.ch(.45f) ? 2 : g.ch(.85f) ? 1 : 0;
        for (int i = 0; i < std::min(k, how); i++) {
            // half of the time it is the ones who are already here that wander off, else some new people
            static const char* const FROM[] = { "a", "b", "c" }; static const char* const TO[] = { "p", "q", "r" };
            const int turn = g.i(3); const bool same = g.ch(.5f);
            for (int r = 0; r < 3; r++) { t.cast.erase(TO[r]); if (same) t.cast[TO[r]] = castAs(t, FROM[(r + turn) % 3], g); }
            playInto(t, asides[(first + i) % k], g);
        }
        for (auto* r : { "p", "q", "r" }) t.cast.erase(r);
    }
    if (idea.parts.size() > 1) playInto(t, idea.parts[1], g);
    const auto& ends = talks("endings");
    if (!t.locked && !ends.empty()) playInto(t, ends[g.i((int)ends.size())], g);
    return t;
}
static const Thread& threadOf(const str& idS) {
    static std::map<str, Thread> made;
    auto it = made.find(idS);
    if (it != made.end()) return it->second;
    if (made.size() > 400) made.clear();
    return made[idS] = idS == "starla" ? starlaThread() : makeThread(atoi(idS.c_str()));
}
static str threadTitle(int id) { return threadOf(num(id)).title; }
static int postsIn(const str& idS) { auto it = GS.posts.find(FORUM_T + idS); return (int)threadOf(idS).v.size() + (it == GS.posts.end() ? 0 : (int)it->second.size()); }
static int threadPages(const str& url) { return pagesFor(postsIn(noQuery(url).substr(strlen(FORUM_T))), 10); }

// What the people in a thread answer when you write something. A line of GS.posts: who, what, and the text it quotes
static std::vector<str> forumAnswers(const str& url, const str& said, bool newHere, Rng& g) {
    Thread t = threadOf(url.substr(strlen(FORUM_T)));
    const Remark h = hear(said);
    std::vector<int> cast;                                 // whoever has written something here
    for (auto& p : t.v) if (p.u != STARLA_ID && !isModerator(p.u) && std::find(cast.begin(), cast.end(), p.u) == cast.end()) cast.push_back(p.u);
    TalkWords k; k.title = k.x = "\"" + t.title + "\""; k.w = h.w;
    const str quote = said.size() > 160 ? said.substr(0, 157) + "..." : said;
    std::vector<str> out, used;
    auto add = [&](int u, const str& list, bool quotes) {
        str s; for (int i = 0; i < 12; i++) { s = talkPick(list, g); if (std::find(used.begin(), used.end(), s) == used.end()) break; }
        used.push_back(s);
        // nobody talks about themselves by name
        Thread here = t; if (here.cast.count("a") && here.cast["a"] == u && here.cast.count("b")) std::swap(here.cast["a"], here.cast["b"]);
        if (t.op == u) s = swapAll(s, "{op}, did you hear that? ", "");
        s = talkFill(withNames(s, here, g), g, k);
        out.push_back(num(u) + "\t" + s + (quotes ? "\t" + quote : ""));
        k.r = nameOf(u);
    };
    const int n = 1 + g.i(3), at = g.i((int)cast.size());
    const bool asks = isIn(h.kind, "wordq|question|why|who|when|where"), says = isIn(h.kind, "word|any|likes|hates|short|link");
    const str theirs = asks ? "forum question" : !says ? "react " + h.kind : h.w.empty() ? "forum any" : "forum word";
    bool word = has(theirs, "forum word");                 // one of them picks up your word, not all
    for (int i = 0; i < n; i++) {
        const int u = cast[(at + i) % cast.size()];
        if (i == 0) add(u, (newHere && !asks && g.ch(.6f)) || (h.kind == "hello" && g.ch(.5f)) ? "forum hello" : theirs, g.ch(.7f));
        else if (i == 2 && g.ch(.5f)) add(castAs(t, "mod", g), "forum mod", false);
        else if (i == 1 && g.ch(.5f)) add(u, "forum second", false);
        else if (!says && !asks) add(u, theirs, false);
        else if (word && !has(used[0], "{w}")) { add(u, "forum word", g.ch(.3f)); word = false; }
        else add(u, "forum any", g.ch(.3f));
    }
    return out;
}

// ------------------------------------------------------------------ the pages
static const SmileSet FORUM_SMILES = { BL_SPOT, 0, 0 };
static const u32 FZ_HEAD = 0x2F4A78, FZ_A = 0xF4F5F9, FZ_B = 0xDDE1EC, FZ_QUOTE = 0xC9CFDE, FZ_BAR = 0xF0DCA8, FZ_LINE = 0x8090B0;
static str headCell(const char* s) { return str("<c=FFFFFF><b>") + s + "</b></c>"; }
static str threadLink(const str& idS) { return "{" + str(FORUM_T) + idS + "|" + threadOf(idS).title + "}"; }

static void boardList(Pg& p) {
    p.left().beg(-96, 8, 1, FZ_LINE);
    p.cell(48, FZ_HEAD).t(" "); p.cell(0, FZ_HEAD).t(headCell("Board")).cell(90, FZ_HEAD, 1).t(headCell("Threads")).cell(280, FZ_HEAD).t(headCell("Last post"));
    for (int i = 0; i < NBOARD; i++) {
        const u32 c = i & 1 ? FZ_A : FZ_B; const str url = "www.forumz.net/board/" + num(i);
        if (i == BD_UPSTAIRS) p.row().cell(48, FZ_BAR).t(" ").cell(0, FZ_BAR).t("<b>Upstairs</b> <small>new! for people who write more than one line</small>").cell(90, FZ_BAR).t(" ").cell(280, FZ_BAR).t(" ");
        const int turn = (int)((u64)(nowMs() / 60000 + i * 7) % 60); const auto& own = writtenFor(i);
        const str last = num(i < BD_UPSTAIRS || own.empty() ? i * 100000 + 100 + turn : own[turn % own.size()]);
        p.row().cell(48, c, 1).pic(icon95(BOARDS[i].icon, 32, KD_I_FOLDER, i % 3 ? "closed" : "open"), url);
        p.cell(0, c).t("<b><big>{" + url + "|" + BOARDS[i].name + "}</big></b><br>" + BOARDS[i].line);
        p.cell(90, c, 1).t(num(threadsOn(i)));
        p.cell(280, c).t(threadLink(last) + "<br><small>by " + nameOf(threadOf(last).v.back().u) + "</small>");
    }
    p.end().p();
    p.center().t("Newest member: <b>" + GS.nick + "</b>. Nobody has said hello yet.");
}
static std::vector<str> threadsOnPage(int board, int page) {   // 16 of them. The first pages begin with the ones from web\threads*.txt
    const int here = std::min(16, threadsOn(board) - (page - 1) * 16), most = board < BD_UPSTAIRS ? 11 : 16;
    const auto& own = writtenFor(board); std::vector<str> ids;
    if (page == 1 && board == BD_UNEXPLAINED) ids.push_back("starla");
    for (int i = (page - 1) * most; i < std::min(page * most, (int)own.size()) && (int)ids.size() < here; i++) ids.push_back(num(own[i]));
    if (board < BD_UPSTAIRS) for (int i = 0; (int)ids.size() < here; i++) ids.push_back(num(board * 100000 + 100 + (page - 1) * 16 + i));
    return ids;
}
static void boardPage(Pg& p, const str& url, int b) {
    const int tot = pagesFor(threadsOn(b), 16), no = pageNo(url, tot);
    p.d->title = str("Forumz: ") + BOARDS[b].name;
    p.left().t(str("{www.forumz.net|Forumz} > <b>") + BOARDS[b].name + "</b>"); p.gap(4);
    p.beg(-96, 6, 1, FZ_LINE);
    p.cell(28, FZ_HEAD).t(" "); p.cell(0, FZ_HEAD).t(headCell("Thread")).cell(150, FZ_HEAD).t(headCell("Started by")).cell(70, FZ_HEAD, 1).t(headCell("Replies")).cell(70, FZ_HEAD, 1).t(headCell("Views"));
    int row = 0;
    for (auto& id : threadsOnPage(b, no)) {
        const Thread t = threadOf(id); const bool starla = id == "starla"; const int n = atoi(id.c_str());
        Rng g((u64)n * 3 + 11); const u32 c = row++ & 1 ? FZ_A : FZ_B; const bool pinned = starla || g.ch(.08f);
        p.row().cell(28, c, 1).pic(icon95(starla ? "star" : t.locked ? "lock" : titleThing(t.title, n), 16));
        p.cell(0, c).t(str(pinned ? "<b><c=C03020>STICKY:</c></b> " : "") + threadLink(id) + (t.locked ? " <small><c=707890>(locked)</c></small>" : ""));
        p.cell(150, c).t(nameOf(t.op));
        const int re = postsIn(id) - 1;
        p.cell(70, c, 1).t(num(re)); p.cell(70, c, 1).t(num(re * 3 + 20 + g.i(9000)));
    }
    p.end().p(); pager(p, no, tot, "www.forumz.net/board/" + num(b));
}

struct Shown { str name, rank; int posts = 0; PicP face, sig; str url; bool link = false, me = false; str t, quoteOf, quote; const Post* p = nullptr; };
static Shown shownAs(int id) { const User u = userOf(id); Shown s; s.name = u.name; s.rank = u.rank; s.posts = u.posts; s.face = u.face; s.sig = u.sig; s.url = u.url; s.link = u.link; return s; }
static Shown shownMe() {                                   // you wear the last avatar and the last signature you kept
    Shown s; s.name = GS.nick; s.url = MY_URL; s.me = true;
    for (auto& r : GS.gifs) if (r[R_KIND] == KD_FACE || r[R_KIND] == KD_AVATAR) s.face = POOL.get(r); else if (r[R_KIND] >= KD_SIG && r[R_KIND] <= KD_STATS) s.sig = POOL.get(r);
    if (!s.face) s.face = iconPic("questionmark", 60);
    for (auto& z : GS.posts) for (auto& y : z.second) s.posts += y.compare(0, 3, "ME\t") == 0;
    s.rank = s.posts > 9 ? "Regular" : "Newbie";
    return s;
}
static str forumSays(int id, const str& t) { return isModerator(id) || id == STARLA_ID ? t : speakAs(nameOf(id), t); }   // moderators can spell. That is why they are moderators
// A post as its writer types it. What others quote is cut out and typed on its own, so that the quote has the same typos as the post.
// from, n: only that part of it, for a quote
static str postSays(const Post& p, size_t from = 0, size_t n = str::npos) {
    n = std::min(n, p.t.size() - from); const Voice v = isModerator(p.u) || p.u == STARLA_ID ? Voice() : voiceOf(nameOf(p.u));
    if (!v.on()) return p.t.substr(from, n);
    std::set<size_t> cuts = { 0, p.t.size() };
    for (auto& q : p.quoted) if (const size_t at = p.t.find(q); at != str::npos) cuts.insert(at), cuts.insert(at + q.size());
    str o; for (auto a = cuts.begin(), b = std::next(a); b != cuts.end(); a = b++) if (*a >= from && *b <= from + n) o += speak(v, p.t.substr(*a, *b - *a), *b < p.t.size());
    return n < p.t.size() ? o : speakAs(nameOf(p.u), p.t, o);
}
static str quoteOf(const Thread& t, const Post& p) { const Post& q = t.v[p.re]; return p.part.empty() ? postSays(q) : postSays(q, q.t.find(p.part), p.part.size()); }
static str typedSig(const str& name) {                     // a signature without a picture. Not everybody has one
    const u64 h = hashStr(name) / 11; const auto& v = rowsOf("voice sig");
    return h % 100 < 45 && name != "starla97" ? swapAll(v[h / 100 % v.size()].t, "{t}", pick("frogs|bees|soup|toasters|gravel", *std::make_unique<Rng>(h))) : str();
}
static void postRow(Pg& p, const Shown& s, int no, const str& idS) {
    const u32 c = no & 1 ? FZ_A : FZ_B; const bool starla = idS == "starla";
    p.cell(136, c, 1).t("<b>{" + s.url + "|" + s.name + "}</b><br><small>" + (s.rank == "Moderator" ? "<c=C03020><b>Moderator</b></c>" : s.rank) + "</small><br>");
    p.pic(s.face).br(); p.t("<small>Posts: " + num(s.posts) + "</small>");
    if (const u64 h = hashStr(s.name); h % 5 < 2 && !starla) { Rng m(h); bool sure; p.br().t("<small>Mood: </small>"); p.pic(smiley(FORUM_SMILES, KD_M_FACE, moodOf("", m, sure))); }
    p.cell(0, c).t("<small><c=707890>#" + num(no + 1) + "</c></small><br>");
    if (!s.quote.empty()) { p.beg(-92, 6).cell(0, FZ_QUOTE).t("<small><b>" + s.quoteOf + " wrote:</b><br><i>" + s.quote + "</i></small>"); p.end(); }
    if (starla) smileText(p, s.t, FORUM_SMILES); else say98(p, s.t, hashStr(idS + "#" + num(no)), FORUM_SMILES, s.me ? 0.f : .5f, .1f);
    if (s.p) for (auto& n : s.p->notes) { p.br(2); p.t("<small><c=C03020><b>" + n + "</b></c></small>"); }
    p.br(2);
    const str typed = s.me || s.rank == "Moderator" ? str() : typedSig(s.name);
    if (s.sig || !typed.empty()) p.t("<c=9098B0>________________</c><br>");
    if (!typed.empty()) { p.t("<small><c=6A4A90>" + typed + "</c></small>"); if (s.sig) p.br(); }
    if (s.sig) p.pic(s.sig, s.link ? s.url : "");
}
static void threadPage(Pg& p, const str& url, const str& idS) {
    const Thread t = threadOf(idS); const str base = FORUM_T + idS;
    const int tot = threadPages(base), no = pageNo(url, tot), from = no * 10 - 10;
    p.d->title = t.title + " - Forumz";
    p.left().t("{www.forumz.net|Forumz} > {www.forumz.net/board/" + num(t.board) + "|" + BOARDS[t.board].name + "} > <b>" + t.title + "</b>"); p.gap(4);
    pager(p, no, tot, base); if (tot > 1) p.gap(4);
    p.left();
    static const std::vector<str> none;
    auto it = GS.posts.find(base); const std::vector<str>& added = it == GS.posts.end() ? none : it->second;   // you, and who answered you
    const int all = (int)(t.v.size() + added.size());
    for (int i = from; i < std::min(all, from + 10); i++) {
        Shown s;
        if (i < (int)t.v.size()) {
            const Post& q = t.v[i]; s = shownAs(q.u); s.t = postSays(q); s.p = &q;
            if (q.re >= 0) { s.quoteOf = nameOf(t.v[q.re].u); s.quote = quoteOf(t, q); }
        } else {
            const auto q = tabs(added[i - t.v.size()]);
            if (q.size() < 2) continue;
            s = q[0] == "ME" ? shownMe() : shownAs(atoi(q[0].c_str())); s.t = q[0] == "ME" ? q[1] : forumSays(atoi(q[0].c_str()), q[1]);
            if (q.size() > 2) { s.quoteOf = GS.nick; s.quote = q[2]; }
        }
        p.beg(-96, 8, 1, FZ_LINE); postRow(p, s, i, idS); p.end();
        if (s.p) for (auto& b : s.p->bars) { p.beg(-96, 7, 1, FZ_LINE).cell(0, FZ_BAR, 1).t("<b>" + b + "</b>"); p.end(); }
    }
    p.p(); pager(p, no, tot, base); if (tot > 1) p.p();
    p.center();
    if (t.locked) p.t("<b>This thread is locked.</b> You can still look at it.");
    else {
        smileBar(p, FORUM_SMILES); p.br(); p.field(460); p.raw(" "); p.btn("Post reply", "act:post"); p.br();
        p.t("<small>Keep an avatar or a signature gif from anywhere and you will wear it here.</small>");
    }
    p.p();
    const int id = atoi(idS.c_str());
    int next = id + 1; if (id < threadCount()) { const auto& own = writtenFor(t.board); next = own[(std::find(own.begin(), own.end(), id) - own.begin() + 1) % own.size()]; }   // the next one on the same board
    if (idS != "starla") p.t("{" + str(FORUM_T) + num(next) + "|Next thread >>}");
}
static DocP forum(const str& url) {
    auto d = plain(url, "Forumz", 0xE4E6EE, 0x101828, TF_VERDANA, 12); d->link = 0x1C3F8C; d->vlink = 0x5A3F8C;
    Pg p(d); const str path = siteOf(url).path;
    p.center().pic(word("metalheart", "FORUMZ", 4, 77), "www.forumz.net").br();
    p.t("<small>" + num(41203) + " members. " + num(3 + (int)(hashStr(url) % 60)) + " are awake. You are <b>" + GS.nick + "</b>.</small>"); p.p();
    if (path.empty()) boardList(p);
    else if (path.compare(0, 6, "board/") == 0) boardPage(p, url, clampv(atoi(path.c_str() + 6), 0, NBOARD - 1));
    else if (path.compare(0, 2, "t/") == 0) threadPage(p, url, path.substr(2) == "starla" ? "starla" : num(std::max(0, atoi(path.c_str() + 2))));
    else return notFound(url);
    return d;
}
