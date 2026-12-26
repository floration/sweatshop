// subs.h - which pages a homemade site has, what they are called there, and what its front page is about. Part of site.h.
//
// STANDARD are the pages nearly everybody has. BODIES are the rest: each can be a page of any site, and most can also be what a whole
// site is about (then `title` is its name: title / first / second line of the button). Every site gets its own few, under its own names.
// To add one: a row here, its words in web\life.txt, and how it looks in bodies.h.
#pragma once

static const int CLUB_RULE_N = 5, CLUB_MIN_N = 3;

struct Standard { const char *file, *other, *icon, *labels; };   // other: further names of the same file
static const Standard STANDARD[] = {
    { "about.html", "me.html|author.html|whoami.html", "smiley", "About me|Who I am|The author|Me|Who is this|About the person|Who made this|My life, short|Meet the webmaster" },
    { "gallery.html", "photos.html|pics.html|album.html|snapshots.html|digicam.html", "camera", "Gallery|Photos|My pictures|Photo album|Snapshots|From my new camera|Pics|The family album|Things I saw|Slides (bring snacks)" },
    { "links.html", "bookmarks.html|elsewhere.html|friends.html", "globe", "Cool links|Links|Elsewhere|Other people|Good pages|The way out|My bookmarks|Friends of this page" },
    { "guestbook.html", "gb.html|sign.html", "guestbook", "Guestbook|Sign here|Leave a word|Who was here|Say hello|The book|Your turn" },
    { "files.html", "", "floppy", "Files|Downloads|Free stuff|The shelf with the disks" },
    { "diary.html", "", "pencil", "My diary|Dear diary|What happened|Day by day" },
    { "poems.html", "", "rose", "Poetry|Poems|Words that nearly rhyme|From the drawer" },
    { "notes.html", "", "flask", "My research|Lab notes|What I measured|The papers" },
};
enum { ST_ABOUT, ST_GALLERY, ST_LINKS, ST_BOOK, ST_FILES, ST_DIARY, ST_POEMS, ST_PAPERS, ST_N };   // in this order

enum BodyId { BY_FAQ, BY_FAMILY, BY_QUOTES, BY_RULES, BY_POLL, BY_WAY, BY_WISH, BY_EVENTS, BY_RANTS, BY_HALL, BY_THANKS, BY_LOST, BY_TRIP, BY_PET, BY_CAM, BY_BAND, BY_TOWN, BY_CLASS, BY_SWAP, BY_SHRINE, BY_TEAM, BY_CV, BY_LETTER, BY_NOVEL, BY_HOTLIST, BY_N };
struct Body { const char *file, *icon, *section; int n; const char *labels, *title; };
static const Body BODIES[] = {
    { "faq.html", "questionmark", "faq", 7, "FAQ|Questions|You ask, I answer|Before you write to me", "The {K} FAQ/{K}/THE FAQ" },
    { "family.html", "house", "family", 6, "The family|My people|Who lives here|The others in this house", "The {F} Family/THE/{F}S" },
    { "quotes.html", "speechbubble", "quotes", 7, "Quotes|Words to live by|Things that were said|Wisdom", "" },
    { "rules.html", "scroll", "house rules", 8, "House rules|The rules|Please read|How we do it here", "" },
    { "poll.html", "piechart", "poll", 2, "Vote!|The poll|Your opinion|Democracy corner", "" },
    { "directions.html", "compassrose", "way", 6, "How to get here|The way|Directions|Find me", "" },
    { "wishlist.html", "gift", "wishlist", 7, "Wish list|Things I need|If you have money|My birthday is soon", "" },
    { "events.html", "hourglass", "events", 6, "Events|Calendar|Come and join us|What is on", "" },
    { "rants.html", "bomb", "rants", 4, "Rants|I am angry|Things I have had enough of|Out with it", "{o} Has Had Enough/{o}/IS ANGRY" },
    { "hall.html", "trophy", "hall", 6, "Hall of fame|Records|The best of us|Champions", "The {K} Hall of Fame/{K}/HALL OF FAME" },
    { "thanks.html", "heart", "thanks", 7, "Thank you|Credits|Without these people|Greetings to", "" },
    { "lost.html", "magnifier", "lost", 6, "Lost and found|Have you seen this|Found things|Missing", "{K} Lost and Found/{K}/LOST + FOUND" },
    { "trip.html", "airplane", "", 6, "The trip|Our vacation|Where we were|Travel report", "The Great {K} Trip/{K}/THE TRIP" },
    { "pet.html", "pawprints", "pet", 7, "My pet's page|The one with the tail|He types himself|Meow or woof", "{pet}'s Own Page/{pet}/TYPES ALONE" },
    { "cam.html", "computer", "cam", 1, "Live cam|My webcam|Watch me sit|Right now", "" },
    { "band.html", "guitar", "band gigs", 6, "My band|We make music|The band|Concerts", "{band}/{K}/ON TOUR" },
    { "town.html", "windmill", "town sights", 6, "My town|Come and visit|Around here|Where I live", "Visit {town}/{town}/COME AND SEE" },
    { "class.html", "pencil", "kids", 8, "From my class|What the children say|Room 9|By the kids", "Room 9 Learns About {T}/{K}/BY ROOM 9" },
    { "swap.html", "handshake", "have", 6, "Swap list|To trade|Have and want|Please take this", "The {K} Swap Shed/{K}/SWAP SHED" },
    { "goodbye.html", "candle", "shrine", 5, "In memory|Gone, not forgotten|Goodbye|A candle", "Goodbye, {K}/GOODBYE/{K}" },
    { "team.html", "soccerball", "team", 7, "My team|We lost again|Results|Sports", "{K} United/{K}/UNITED" },
    { "resume.html", "folder", "cv", 9, "My CV|Hire me|What I can do|Work", "{o} {F}, {K} Expert/HIRE/{o}" },
    { "letter.html", "envelope", "complaint", 6, "An open letter|To my neighbor|I have written to him|Correspondence", "An Open Letter/{K}/OPEN LETTER" },
    { "novel.html", "spellbook", "story", 6, "My novel|A story|I wrote a book|Chapter one", "{K}: A Novel/{K}/A NOVEL" },
    { "hotlist.html", "flame", "hotlist", 4, "Hot list|Everything I like|The big list|300 pages", "{o}'s Hot List/{K}/AND MORE" },
};
static_assert(cnt(BODIES) == BY_N, "a page has no row in BODIES");
static const char* const PETS = "Biscuit|Colonel|Waffles|Mr. Buttons|Zsa Zsa|Tugboat|Pudding|Admiral|Gravy|Princess|Number Two|Steve|Noodle|Duchess|Ravioli|Toto (the other one)|Bandit|Olive";
static const char* const TOWNS = "Lower Dunk|Sprocket Falls|Great Nothing|Upper Lower Hill|Mildew Bay|Three Chairs|Old Newtown|Gravel Springs|Bad Pudding|Little Hesitation|Port Dennis|Ham-on-the-Water|Dry Lake|Second Best";
static const char* const BANDS = "The {K} Incident|{K} Damage|Sons of {K}|Wet {K}|{K} at Dawn|The Nervous {K}s|{K} for Hire|My Uncle's {K}|Slow {K}|Dr. {K}";

struct SubPage { str file, label, icon; int standard = -1, body = -1; };
static bool inList(const char* list, const str& w) { for (auto& q : split(list, '|')) if (q == w) return true; return false; }
static int standardAt(const str& file) { for (int i = 0; i < ST_N; i++) if (file == STANDARD[i].file || inList(STANDARD[i].other, file)) return i; return -1; }
static int bodyAt(const str& file) { for (int i = 0; i < BY_N; i++) if (file == BODIES[i].file) return i; return -1; }

static std::vector<SubPage> subsOf(const Site& s) {        // the pages of a site, in the order of its menu
    static std::map<u64, std::vector<SubPage>> all; auto it = all.find(s.seed); if (it != all.end()) return it->second;
    if (all.size() > 200) all.clear();
    auto& v = all[s.seed]; Rng g(s.seed + 700); const bool plain_ = s.web || s.root == "home.compuswerve.net/~starla97";
    auto standard = [&](int i) {
        const Standard& q = STANDARD[i]; SubPage p; p.standard = i; p.file = q.file; p.icon = q.icon; p.label = split(q.labels, '|')[0];
        const str names = pick(q.labels, g), files = pick(str(q.file) + "|" + q.other, g);
        if (!plain_) { p.label = names; if (!files.empty()) p.file = files; } v.push_back(p);
    };
    auto body = [&](int i) { const Body& q = BODIES[i]; SubPage p; p.body = i; p.file = q.file; p.icon = q.icon; p.label = pick(q.labels, g); v.push_back(p); };
    if (plain_ || g.ch(.86f)) standard(ST_ABOUT);
    if (plain_ || g.ch(.8f)) standard(ST_GALLERY);
    if (!plain_) for (int i = 0, n = 1 + g.i(4); i < n; i++) body(siteOrder(s.seed + 701, BY_N, i));
    if (!plain_) for (size_t i = v.size(); i-- > 0;) if (v[i].body >= 0 && s.kind == SK_BODY + v[i].body) v.erase(v.begin() + i);   // that is the front page already
    if (hasDiary(s)) standard(ST_DIARY); if (hasPoems(s)) standard(ST_POEMS); if (hasNotes(s)) standard(ST_PAPERS); if (hasFiles(s)) standard(ST_FILES);
    if (!plain_) for (int k = (int)v.size() - 1; k > 1; k--) std::swap(v[k], v[1 + g.i(k)]);
    if (plain_ || g.ch(.7f)) standard(ST_LINKS);
    standard(ST_BOOK); return v;
}
static bool hasSub(const Site& s, const str& file) { const int k = standardAt(file); for (auto& q : subsOf(s)) if (q.standard == k) return true; return false; }
static str subUrl(const Site& s, int standard) { for (auto& q : subsOf(s)) if (q.standard == standard) return s.root + "/" + q.file; return s.root + "/" + STANDARD[standard].file; }
static std::vector<const Body*> bodiesOf(const Site& s) {
    std::vector<const Body*> o; if (s.kind >= SK_BODY) o.push_back(&BODIES[s.kind - SK_BODY]);
    for (auto& q : subsOf(s)) if (q.body >= 0) o.push_back(&BODIES[q.body]);
    return o;
}
