// life.h - what people write on their pages, and who they are. The words are in web\life.txt and web\people.txt. Part of site.h.
//
// A section of life.txt is a list. One line is one thing somebody can write, and after a ^ what a guest may say about it:
//   ~~~ faq
//   Is it dangerous? ~ Only on Sundays. ^ I read this on a Sunday.
// A ~ cuts the line into parts (here question and answer). What may stand in the text, besides the gaps fillIn() knows:
//   {o} the owner   {F} the family name   {J} the job   {L} where they live   {Y} the age   {f} {h} two other people, the same ones in the answer
#pragma once

struct Row { str t, reply; int no = 0; std::vector<str> part; };
static std::vector<str> cutParts(const str& s) {
    std::vector<str> o; size_t a = 0;
    for (size_t b; (b = s.find(" ~ ", a)) != str::npos; a = b + 3) o.push_back(trim(s.substr(a, b - a)));
    o.push_back(trim(s.substr(a))); return o;
}
static const std::vector<Row>& rowsOf(const str& section) {
    static std::map<str, std::vector<Row>> all;
    auto it = all.find(section); if (it != all.end()) return it->second;
    auto& v = all[section];
    for (auto& l : guestLines(section)) {
        const size_t cut = l.find(" ^ "); Row r;
        r.t = trim(l.substr(0, cut)); if (cut != str::npos) r.reply = trim(l.substr(cut + 3));
        r.no = (int)v.size(); v.push_back(r);
    }
    return v;
}
static int siteOrder(u64 seed, int n, int i) {             // the i-th of n things, in an order that belongs to the site
    static u64 lastSeed = 0; static int lastN = 0; static std::vector<int> order;
    if (seed != lastSeed || n != lastN) {
        lastSeed = seed; lastN = n; order.resize(n);
        for (int k = 0; k < n; k++) order[k] = k;
        Rng mix(seed); for (int k = n - 1; k > 0; k--) std::swap(order[k], order[mix.i(k + 1)]);
    }
    return order[i % n];
}

// ------------------------------------------------------------------ people
// people.txt, section "people":   * job | youngest-oldest | who is in their pictures | what they take pictures of
// and below it what such a person writes about themselves, with the answer of a guest after the ^
struct Person { str job; int young = 20, old = 60, who = 0; std::vector<str> cams; std::vector<Row> lines; };
static const std::vector<Person>& people() {
    static std::vector<Person> v;
    if (v.empty()) for (auto& l : guestLines("people")) {
        if (l.compare(0, 2, "* ") == 0) {
            auto q = cells(l.substr(2), '|'); q.resize(4); Person p;
            p.job = trim(q[0]); sscanf(q[1].c_str(), "%d-%d", &p.young, &p.old);
            for (int i = 0; i < cnt(WHO_NAMES); i++) if (trim(q[2]) == WHO_NAMES[i]) p.who = i;
            for (auto& c : split(q[3], ',')) p.cams.push_back(trim(c));
            v.push_back(p); continue;
        }
        if (v.empty()) continue;
        const size_t cut = l.find(" ^ "); Row r;
        r.t = trim(l.substr(0, cut)); if (cut != str::npos) r.reply = trim(l.substr(cut + 3));
        v.back().lines.push_back(r);
    }
    return v;
}
static const Person& personOf(const Site& s) { Rng g(s.seed + 501); return people()[g.i((int)people().size())]; }
static str jobOf(const Site& s) { return personOf(s).job; }
static int ageOf(const Site& s) { const Person& p = personOf(s); Rng g(s.seed + 502); return p.young + g.i(p.old - p.young + 1); }
static str placeOf(const Site& s) { Rng g(s.seed + 503); return pick(PLACES, g); }
static str familyOf(const Site& s) { Rng g(s.seed + 504); return pick(SURNAMES, g); }

// ------------------------------------------------------------------ the lines of one site
static Row fillRow(const Site& s, const Row& r, u64 salt) {
    Rng g(s.seed * 131 + salt);
    str a = pick(FIRST, g), b = pick(FIRST, g); for (int k = 0; k < 9 && (b == a || b == s.owner); k++) b = pick(FIRST, g);
    if (a == s.owner) a = b == "Marguerite" ? "Basil" : "Marguerite";
    str q = r.t + "\x01" + r.reply;
    q = swapAll(swapAll(swapAll(q, "{f}", a), "{h}", b), "{o}", s.owner);
    if (has(q, "{F}")) q = swapAll(q, "{F}", familyOf(s));
    if (has(q, "{J}")) q = swapAll(q, "{J}", jobOf(s));
    if (has(q, "{L}")) q = swapAll(q, "{L}", placeOf(s));
    if (has(q, "{Y}")) q = swapAll(q, "{Y}", num(ageOf(s)));
    q = fillIn(q, g, &s);
    const size_t cut = q.find('\x01'); Row o; o.no = r.no; o.t = q.substr(0, cut); o.reply = q.substr(cut + 1);
    o.part = cutParts(o.t); o.part.resize(std::max<size_t>(o.part.size(), 5)); return o;
}
// the i-th thing of a list on this site. Nothing comes twice before the list is over
static Row rowOn(const Site& s, const str& section, int i) {
    const auto& v = rowsOf(section); if (v.empty()) return fillRow(s, { "(" + section + ")", "" }, 0);
    const u64 salt = hashStr(section);
    return fillRow(s, v[siteOrder(s.seed * 31 + salt, (int)v.size(), i)], salt + (u64)i * 1009);
}
static str lineOn(const Site& s, const str& section, int i = 0) { return rowOn(s, section, i).t; }
static const int PERSON_N = 4;
static int personLines(const Site& s) { return std::min(PERSON_N, (int)personOf(s).lines.size()); }
static Row personLine(const Site& s, int i) { return fillRow(s, personOf(s).lines[i], 7700 + i); }
