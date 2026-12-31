// guests.h - what stands on a homemade site, and what visitors write about it. Part of site.h.
//
// Whatever a guest may mention is chosen here, once for each site: the pages ask onSite() for it, and so does the guestbook. That is why
// a guest who writes about "Mystery toaster, $19.95" has really seen it there. The answers are in web\guestbooks.txt. Most sections there
// have one line for each row of the list they talk about, in the same order: a new row here needs a new line there (the self test counts).
// The sections "more ..." in web\life.txt add rows to these lists, with the answer behind a ^ in the same line. That is the easy way.
#pragma once

enum OnSite { ON_FACT = 1, ON_ABOUT, ON_DIARY, ON_POEM, ON_CAPTION, ON_PRODUCT, ON_TOP, ON_RULE, ON_FIG, ON_OPENING, ON_DAY, ON_ROOM, ON_JOB, ON_PLACE, ON_FILE, ON_GUEST };

static const char* const PRODUCTS = "Deluxe {n} (used once)|{n} Starter Kit|Left-handed {n}|{n}, slightly haunted|Box of {t}|{n} for children|Professional {n} Pro|Mystery {n}";
static const char* const TOP_THINGS = "The {n} from 1987|{n} at night|A {n} I saw from the bus|The second {n}|{n}, but wet|All {t} from {P}|The loud one|My uncle's {n}|The {n} in the dream|{n} (live version)|Whatever Gary has|{n} with a hat";
static const char* const CLUB_RULES = "No {t} on the table.|The president is always right (Walter).|Do not talk about the raffle.|New members introduce themselves.|Old members sit at the window.|Whoever breaks the {n} pays for the {n}.|Ties are optional. Pants are not.|What happens at the meeting is in the newsletter.";
static const char* const CLUB_DAYS = "Thursday|the first Monday|the 31st of June|Saturday, weather permitting|the next full moon|Tuesday at noon, it will not take long|every second Wednesday (not this one, the other one)|Friday, after the hockey|the day after the holidays|Sunday, but quietly|the 12th, unless it is a Monday|whenever the light is on";
static const char* const CLUB_ROOMS = "the back room of the bowling alley|Norbert's garage|the church parking lot|a tent|room 9 (not room 6, sorry about last time)|the waiting room of a dentist we know|the library, but whispering|a parked bus|the school gym, please bring the right shoes|the restaurant that used to be a bank|the cellar of the town hall, second door, not the first one|my sister's kitchen|the ferry (be on time)|the room behind the room|under the bridge, on the nice side|the furniture store, in the beds department";
static const char* const MUSEUM_FIGS = "A {n}, about 17{A}|{n} (copy)|{n}, artist unknown|Unknown object, possibly a {n}|{n} of the king|The last {n} of {P}|{n}, on loan from Gary";
static const char* const OPENINGS = "last Tuesday|spring 1996|when Gary comes back|soon|SOON|when I find the cable";
static const char* const DIARY = "Woke up. Thought about {t}. Went back to sleep.|Today somebody at work said \"{n}\" and I had to leave the room.|Got the new {n}. It is smaller than the picture.|Rain. The modem does not like rain.|Dear diary, 3 people came to my page. Two were me.|Went to {P} to see the {n}. It was closed. The whole of it.|Had an argument with {o}. He said {T} is \"not a personality\".|I have decided to become serious about {T}. Bought a folder.|Ate soup. Dreamed about {t}. It was the soup.|No news. This is the news.|I told my family about the website. They asked if I am eating.|The {n} is back. Nobody say anything.|37 degrees in here. I have stopped wearing the second sock. The {n} looked at me when I did it.|Counted the {t}. Counted them again with the light off. More.|{o} came over and asked what the smell was. It is WORK, {o}. It is the smell of work.|Slept from 6:10 to 6:25. Woke up with the answer. Wrote it on my arm. Washed my arm.|I explained {T} to the man at the bus stop for 50 minutes. He was not waiting for the bus. He was a sign.|Took the {n} apart. Put it together again. There are 2 screws left over and it runs BETTER. What were they holding back?";

// ------------------------------------------------------------------ what is on this site
struct Thing { int no; str t, reply; };                    // the row of the list, its text for this site, and the answer if it came with one
static const char* moreOf(OnSite what) {                   // the section of life.txt with further rows
    switch (what) {
    case ON_RULE: return "more rules"; case ON_TOP: return "more top"; case ON_PRODUCT: return "more shop"; case ON_FIG: return "more museum";
    case ON_OPENING: return "more opening"; case ON_DIARY: return "more diary"; case ON_ABOUT: return "more about"; case ON_POEM: return "more poems"; default: return nullptr;
    }
}
// The i-th thing of a list, in an order that belongs to the site. Nothing comes twice before the list is over
static Thing onSite(const Site& s, OnSite what, const char* list, int i) {
    static std::map<const char*, std::vector<str>> cut; auto& v = cut[list]; if (v.empty()) v = split(list, '|');
    static const std::vector<Row> none; const auto& more = moreOf(what) ? rowsOf(moreOf(what)) : none;
    const int no = siteOrder(s.seed * 31 + what, (int)(v.size() + more.size()), i);
    const u64 salt = what * 1009 + i;
    if (no >= (int)v.size()) { const Row r = fillRow(s, more[no - v.size()], salt); return { no, r.t, r.reply }; }
    Rng g(s.seed * 131 + salt);
    return { no, fillIn(swapAll(v[no], "{o}", pick(FIRST, g)), g, &s), "" };
}
static str factOn(const Site& s, int i) { return onSite(s, ON_FACT, s.T().facts, i).t; }
static int priceOf(const Site& s, int i) { Rng g(s.seed * 17 + i); return 1 + g.i(400); }
static str fileOn(const Site& s, int i) { Rng g(s.seed * 131 + ON_FILE * 1009 + i); return gameSlug(g, i % 3 ? topMotif(s.T(), g) : s.motif, i % 3 == 2); }

static bool hasFiles(const Site& s) { return s.web || s.seed % 5 == 0; }
static bool hasDiary(const Site& s) { return s.kind == SK_DIARY || s.seed % 9 < 2; }
static bool hasPoems(const Site& s) { return s.kind == SK_POEMS || s.seed % 11 < 2; }
static bool hasNotes(const Site& s) { return s.kind == SK_NOTES || s.web || s.seed % 13 < 2; }
static bool hasMusic(const Site& s) { Rng g(s.seed + 10); return g.ch(.45f); }
static bool hasButton(const Site& s) { return s.web || s.seed % 3; }

// Facts number 0 to factsHome - 1 are on the front page, the next ones on "About me"
static int factsHome(const Site& s) {
    if (s.web) return 0;
    switch (s.kind) {
    case SK_HOME: return 2 + (int)(s.seed / 11 % 3);
    case SK_DIARY: case SK_POEMS: return 1;
    case SK_TOP: return 4;
    case SK_TRUTH: return 3;
    case SK_SHOP: return 1;
    case SK_BUILD: case SK_FILES: case SK_CLUB: case SK_MUSEUM: case SK_NOTES: case SK_INDEX: case SK_ASCII: case SK_ONE: case SK_DEMOS: return 0;
    default: return 1;                                     // a page of bodies.h
    }
}
static int factsAbout(const Site& s) { return s.web ? 4 : 2; }
static const int ABOUT_N = 2, DIARY_N = 8, POEM_N = 4;     // so many are on their pages

static int notesOf(const Site& s) { return 9 + (int)(s.seed / 31 % 60); }
static str noteHead(const Site& s, int n) {                // neighbors never have the same
    Rng own(s.seed + 41), g(s.seed * 19 + n);
    const auto v = split(NOTE_HEADS, '|');
    return cap(fillIn(v[(own.i(1000) + n) % v.size()], g, &s));
}
#include "subs.h"

// ------------------------------------------------------------------ the guestbook
struct Guest { str t, what, re; };                         // what: the words on the site this is about, "" = about nothing, "*" = about the page itself. re: what stands above it as a quote
static str shortOf(const str& s) {                         // for a quote: whole words, not too many
    if (s.size() < 72) return s;
    return s.substr(0, s.rfind(' ', 66)) + "...";
}
static std::vector<Guest> guestsOf(const Site& s) {
    std::vector<Guest> v, out;
    Rng g(s.seed + 77);
    auto say = [&](const char* section, int no, const str& what, const str& a = "", const str& b = "") {
        const auto& lines = guestLines(section);
        if (!lines.empty()) v.push_back({ fillIn(swapAll(swapAll(lines[no % lines.size()], "{1}", a), "{2}", b), g, &s), what });
    };
    auto anyOf = [&](const char* section, const str& what, const str& a = "", const str& b = "") { say(section, g.i(1000), what, a, b); };
    // number i of a list: the answer from the list, if it has one, or else the line of guestbooks.txt
    auto about = [&](const char* section, OnSite kind, const char* list, int i, const str& a = "", const str& b = "") {
        const Thing q = onSite(s, kind, list, i); const bool own = moreOf(kind) && q.no >= (int)split(list, '|').size();
        if (own && q.reply.empty()) return;
        const str what = kind == ON_POEM ? q.t.substr(0, q.t.find(" / ")) : q.t;
        if (own) v.push_back({ swapAll(swapAll(q.reply, "{no}", a), "{p}", b), what, shortOf(what) }); else say(section, q.no, what, a.empty() ? q.t : a, b);
    };
    auto answer = [&](const Row& r, const str& what) {
        if (r.reply.empty()) return;
        const bool title = r.part[1].empty() || r.part[0].size() > 14;   // "LOST" alone says nothing
        v.push_back({ r.reply, what, shortOf(title ? r.part[0] : r.part[0] + ": " + r.part[1]) });
    };

    const auto& own = guestLines(s.root);                  // sites with visitors of their own
    for (auto& l : own) v.push_back({ l, "*" });
    if (!own.empty() && !s.web) return v;

    if (!s.web) {
        const bool me = hasSub(s, "about.html");
        for (int i = 0; i < factsHome(s) + (me ? factsAbout(s) : 0); i++) about(s.T().name, ON_FACT, s.T().facts, i);
        if (me) {
            for (int i = 0; i < ABOUT_N; i++) about("about", ON_ABOUT, ABOUT, i);
            for (int i = 0; i < personLines(s); i++) { const Row r = personLine(s, i); answer(r, r.t); }
            if (g.ch(.3f)) anyOf("job", jobOf(s), jobOf(s));
            if (g.ch(.3f)) anyOf("place", placeOf(s), placeOf(s));
        }
        if (hasDiary(s)) for (int i = 0; i < 5; i++) about("diary", ON_DIARY, DIARY, i);
        if (hasPoems(s)) for (int i = 0; i < 3; i++) about("poems", ON_POEM, POEMS, i);
        for (auto& b : bodiesOf(s)) for (int i = 0; i < b->n; i++) { const Row r = rowOn(s, b->section, i); answer(r, r.part[r.part[1].empty() ? 0 : 1]); }
        if (s.lay == LAY_BOX || s.lay == LAY_WIDE) if (g.ch(.4f)) anyOf("background", "*");
        if (hasMusic(s) && g.ch(.5f)) anyOf("music", "*");
    }
    if (hasSub(s, "gallery.html")) { int n = 0; for (auto& q : albumOf(s)) if (!q.reply.empty() && n++ < 6) v.push_back({ q.reply, q.cap, "Photo: " + shortOf(q.cap) }); }
    const bool bare = s.kind == SK_INDEX || s.kind == SK_ONE;   // these have nothing of the kind
    if (!bare && g.ch(.5f)) anyOf("counter", "*");
    if (!bare && g.ch(.5f)) anyOf("ring", "*");
    if (!bare && hasButton(s) && g.ch(.5f)) anyOf("button", "*");
    if (hasNotes(s)) { const int n = notesOf(s) - g.i(3); anyOf("research", noteHead(s, n), noteHead(s, n), num(n)); }
    if (hasFiles(s) || s.kind == SK_FILES) for (int i = 0; i < 2; i++) { const str f = gameOf(fileOn(s, i)).name; anyOf("files", f, f); }

    if (s.kind == SK_SHOP) for (int i = 0; i < 6; i++) { const Thing q = onSite(s, ON_PRODUCT, PRODUCTS, i); about("shop", ON_PRODUCT, PRODUCTS, i, cap(q.t), num(priceOf(s, i))); }
    if (s.kind == SK_TOP) for (int i = 1; i <= 10; i++) about("top", ON_TOP, TOP_THINGS, i, num(i));
    if (s.kind == SK_MUSEUM) for (int i = 0; i < 8; i++) about("museum", ON_FIG, MUSEUM_FIGS, i, num(i + 1));
    if (s.kind == SK_BUILD) { about("opening", ON_OPENING, OPENINGS, 0); for (int i = 0; i < 3; i++) say("construction", i, "*"); }
    if (s.kind == SK_CLUB) {
        for (int i = 0; i < CLUB_RULE_N; i++) about("rules", ON_RULE, CLUB_RULES, i);
        for (int i = 0; i < CLUB_MIN_N; i++) { const Row r = rowOn(s, "club minutes", i); answer(r, r.t); }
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
    while (out.size() < 9 && said < (int)any.size()) out.push_back({ fillIn(any[(hello_ + said++) % any.size()], g, &s), "" });
    return out;
}
