// guests.h - what stands on a homemade site, and what visitors write about it. Part of site.h.
//
// Whatever a guest may mention is chosen here, once for each site: the pages ask onSite() for it, and so does the guestbook. That is why
// a guest who writes about "Mystery toaster, $19.95" has really seen it there. The answers are in web\guestbooks.txt. Most sections there
// have one line for each row of the list they talk about, in the same order: a new row here needs a new line there (the self test counts).
#pragma once

enum OnSite { ON_FACT = 1, ON_ABOUT, ON_DIARY, ON_POEM, ON_CAPTION, ON_PRODUCT, ON_TOP, ON_RULE, ON_FIG, ON_OPENING, ON_DAY, ON_ROOM, ON_JOB, ON_PLACE, ON_FILE, ON_GUEST };

static const char* const PRODUCTS = "Deluxe {n} (used once)|{n} Starter Kit|Left-handed {n}|{n}, slightly haunted|Box of {t}|{n} for children|Professional {n} Pro|Mystery {n}";
static const char* const TOP_THINGS = "The {n} from 1987|{n} at night|A {n} I saw from the bus|The second {n}|{n}, but wet|All {t} from {P}|The loud one|My uncle's {n}|The {n} in the dream|{n} (live version)|Whatever Gary has|{n} with a hat";
static const char* const CLUB_RULES = "No {t} on the table.|The president is always right (Walter).|Do not talk about the raffle.|New members bring cake.|Old members bring better cake.|Whoever breaks the {n} pays for the {n}.|Ties are optional. Pants are not.|What happens at the meeting is in the newsletter.";
static const char* const CLUB_DAYS = "Thursday|the first Monday|the 31st of June|Saturday, weather permitting";
static const char* const CLUB_ROOMS = "the back room of the bowling alley|Norbert's garage|the church parking lot|a tent|room 9 (not room 6, sorry about last time)";
static const char* const MUSEUM_FIGS = "A {n}, about 17{A}|{n} (copy)|{n}, artist unknown|Unknown object, possibly a {n}|{n} of the king|The last {n} of {P}|{n}, on loan from Gary";
static const char* const OPENINGS = "last Tuesday|spring 1996|when Gary comes back|soon|SOON|when I find the cable";
static const char* const CAPTIONS = "me and my {n}|{n} 2|nice|this one is blurry|before|after|{n} (sleeping)|my favorite|do not ask|taken at {P}|the big one|{n} from the back";
static const char* const DIARY = "Woke up. Thought about {t}. Went back to sleep.|Today somebody at work said \"{n}\" and I had to leave the room.|Got the new {n}. It is smaller than the picture.|Rain. The modem does not like rain.|Dear diary, 3 people came to my page. Two were me.|Went to {P} to see the {n}. It was closed. The whole of it.|Had an argument with {o}. He said {T} is \"not a personality\".|I have decided to become serious about {T}. Bought a folder.|Ate soup. Dreamed about {t}. It was the soup.|No news. This is the news.|I told my family about the website. They asked if I am eating.|The {n} is back. Nobody say anything.|37 degrees in here. I have stopped wearing the second sock. The {n} looked at me when I did it.|Counted the {t}. Counted them again with the light off. More.|{o} came over and asked what the smell was. It is WORK, {o}. It is the smell of work.|Slept from 6:10 to 6:25. Woke up with the answer. Wrote it on my arm. Washed my arm.|I explained {T} to the man at the bus stop for 50 minutes. He was not waiting for the bus. He was a sign.|Took the {n} apart. Put it together again. There are 2 screws left over and it runs BETTER. What were they holding back?";

// ------------------------------------------------------------------ what is on this site
struct Thing { int no; str t; };                           // the row of the list, and its text for this site
// The i-th thing of a list, in an order that belongs to the site. Nothing comes twice before the list is over
static Thing onSite(const Site& s, OnSite what, const char* list, int i) {
    const auto v = split(list, '|');
    std::vector<int> order(v.size());
    for (size_t k = 0; k < v.size(); k++) order[k] = (int)k;
    Rng mix(s.seed * 31 + what);
    for (int k = (int)v.size() - 1; k > 0; k--) std::swap(order[k], order[mix.i(k + 1)]);
    const int no = order[i % v.size()];
    Rng g(s.seed * 131 + what * 1009 + i);
    return { no, fillIn(swapAll(v[no], "{o}", pick(FIRST, g)), g, &s) };
}
static str factOn(const Site& s, int i) { return onSite(s, ON_FACT, s.T().facts, i).t; }
static str jobOf(const Site& s) { return onSite(s, ON_JOB, JOBS, 0).t; }
static str placeOf(const Site& s) { return onSite(s, ON_PLACE, PLACES, 0).t; }
static int priceOf(const Site& s, int i) { Rng g(s.seed * 17 + i); return 1 + g.i(400); }
static str fileOn(const Site& s, int i) { Rng g(s.seed * 131 + ON_FILE * 1009 + i); return gameSlug(g, i % 3 ? topMotif(s.T(), g) : s.motif, i % 3 == 2); }

static bool hasFiles(const Site& s) { return s.seed % 3 == 0; }
static bool hasDiary(const Site& s) { return s.seed % 4 < 2; }
static bool hasPoems(const Site& s) { return s.seed % 5 < 2; }
static bool hasNotes(const Site& s) { return s.kind == SK_NOTES || s.web || s.seed % 7 < 2; }
static bool hasMusic(const Site& s) { Rng g(s.seed + 10); return g.ch(.45f); }
static bool hasButton(const Site& s) { return s.web || s.seed % 3; }

// Facts number 0 to factsHome - 1 are on the front page, the next ones on "About me"
static int factsHome(const Site& s) {
    if (s.web) return 0;
    switch (s.kind) {
    case SK_HOME: case SK_DIARY: case SK_POEMS: return 3 + (int)(s.seed / 11 % 2);
    case SK_TOP: return 5;
    case SK_TRUTH: return 3;
    case SK_SHOP: return 1;
    default: return 0;
    }
}
static int factsAbout(const Site& s) { return std::min(factsHome(s) ? 2 : 4, 6 - factsHome(s)); }
static const int ABOUT_N = 4, DIARY_N = 8, POEM_N = 4;      // so many are on their pages

static int notesOf(const Site& s) { return 9 + (int)(s.seed / 31 % 60); }
static str noteHead(const Site& s, int n) {                // neighbors never have the same
    Rng own(s.seed + 41), g(s.seed * 19 + n);
    const auto v = split(NOTE_HEADS, '|');
    return cap(fillIn(v[(own.i(1000) + n) % v.size()], g, &s));
}

// ------------------------------------------------------------------ the guestbook
struct Guest { str t, what; };                             // what: the words on the site this is about, "" = about nothing, "*" = about the page itself
static std::vector<Guest> guestsOf(const Site& s) {
    std::vector<Guest> v, out;
    Rng g(s.seed + 77);
    auto say = [&](const char* section, int no, const str& what, const str& a = "", const str& b = "") {
        const auto& lines = guestLines(section);
        if (!lines.empty()) v.push_back({ fillIn(swapAll(swapAll(lines[no % lines.size()], "{1}", a), "{2}", b), g, &s), what });
    };
    auto anyOf = [&](const char* section, const str& what, const str& a = "", const str& b = "") { say(section, g.i(1000), what, a, b); };
    auto about = [&](const char* section, OnSite kind, const char* list, int i) { const Thing q = onSite(s, kind, list, i); say(section, q.no, q.t, q.t); };

    const auto& own = guestLines(s.root);                  // sites with visitors of their own
    for (auto& l : own) v.push_back({ l, "*" });
    if (!own.empty() && !s.web) return v;

    if (!s.web) {
        for (int i = 0; i < factsHome(s) + factsAbout(s); i++) about(s.T().name, ON_FACT, s.T().facts, i);
        for (int i = 0; i < ABOUT_N; i++) about("about", ON_ABOUT, ABOUT, i);
        if (hasDiary(s)) for (int i = 0; i < 4; i++) about("diary", ON_DIARY, DIARY, i);
        if (hasPoems(s)) for (int i = 0; i < 2; i++) { const Thing q = onSite(s, ON_POEM, POEMS, i); say("poems", q.no, q.t.substr(0, q.t.find(" / "))); }
        anyOf("job", jobOf(s), jobOf(s));
        anyOf("place", placeOf(s), placeOf(s));
        if (s.lay != 3) anyOf("background", "*");
        if (hasMusic(s)) anyOf("music", "*");
    }
    for (int i = 0; i < 3; i++) about("gallery", ON_CAPTION, CAPTIONS, i);
    anyOf("counter", "*");
    anyOf("ring", "*");
    if (hasButton(s)) anyOf("button", "*");
    if (hasNotes(s)) { const int n = notesOf(s) - g.i(3); anyOf("research", noteHead(s, n), noteHead(s, n), num(n)); }
    if (hasFiles(s) || s.kind == SK_FILES) for (int i = 0; i < 2; i++) { const str f = gameOf(fileOn(s, i)).name; anyOf("files", f, f); }

    if (s.kind == SK_SHOP) for (int i = 0; i < 5; i++) { const Thing q = onSite(s, ON_PRODUCT, PRODUCTS, i); say("shop", q.no, q.t, cap(q.t), num(priceOf(s, i))); }
    if (s.kind == SK_TOP) for (int i : { 1, 2, 4, 7, 10 }) { const Thing q = onSite(s, ON_TOP, TOP_THINGS, i); say("top", q.no, q.t, num(i)); }
    if (s.kind == SK_MUSEUM) for (int i = 0; i < 5; i++) { const Thing q = onSite(s, ON_FIG, MUSEUM_FIGS, i); say("museum", q.no, q.t, num(i + 1)); }
    if (s.kind == SK_BUILD) { about("opening", ON_OPENING, OPENINGS, 0); for (int i = 0; i < 3; i++) say("construction", i, "*"); }
    if (s.kind == SK_CLUB) {
        for (int i = 0; i < 4; i++) about("rules", ON_RULE, CLUB_RULES, i);
        const str room = onSite(s, ON_ROOM, CLUB_ROOMS, 0).t;
        anyOf("meeting", room, onSite(s, ON_DAY, CLUB_DAYS, 0).t, room);
    }

    for (int k = (int)v.size() - 1; k > 0; k--) std::swap(v[k], v[g.i(k + 1)]);
    const auto& any = guestLines("anything");              // every sixth one has only come to say hello
    int hello_ = g.i(1000), said = 0;
    for (size_t i = 0; i < v.size(); i++) {
        out.push_back(v[i]);
        if (i % 5 == 4 && said < (int)any.size()) out.push_back({ fillIn(any[(hello_ + said++) % any.size()], g, &s), "" });
    }
    return out;
}
