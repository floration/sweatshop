// persona.h - who somebody is when you talk with them. Part of brain.h.
//
// Everybody has a personality (one of TEMPERS, its lines are in web\temper.txt), an age, a job, a home, an animal, something they love and
// something they can not stand. For a handle all of that hangs on the name, so the same person is the same person tomorrow, in the chat,
// in a private message and in a letter. The owner of a site is who the site says: job, age, place and subject, and what is written there is
// what they know. Everybody who sends you mail by themselves has a "%%% persona" in web\known.txt.
#pragma once

static const char* const TEMPERS[] = { "warm", "grump", "paranoid", "expert", "dreamer", "hyper", "seller", "shy", "dry", "drama", "measurer", "liar" };   // "corp" is for companies
static const int NTEMPER = (int)(sizeof TEMPERS / sizeof *TEMPERS);
struct Persona {
    str name, first, temper = "dry", job, home, pet, petName, petKind, food, color, fear, friend_, hate;
    int age = 30, like = 0, hated = -1; bool wed = false; u64 seed = 0;
    std::vector<str> own, ask;                             // what only they can tell, and what they want to know
    bool child() const { return age < 18; }
    bool corp() const { return temper == "corp"; }
};

// The texts of the web are whole sentences. In a chat nobody uses capitals, but what is SHOUTED stays shouted
static str asChat(const str& s) {
    str o;
    for (auto& w : split(s, ' ')) {
        int up = 0, low = 0; for (char c : w) { up += isupper((u8)c) != 0; low += islower((u8)c) != 0; }
        if (!o.empty()) o += ' ';
        o += up > 1 && !low ? w : lower(w);
    }
    if (!o.empty() && o.back() == '.' && !has(o, "...")) o.pop_back();
    return o;
}
// And in a letter it is the other way round
static bool isQuestion(const str& t) {                    // the lists have no question marks, because nobody types them in a chat
    const auto w = split(lower(t), ' '); if (w.size() < 2) return false;
    static const char* const VERBS = "is|are|do|does|did|will|would|can|could|has|have|was|were|should";
    if (isIn(w[0], "are|do|does|did|can|could|is|have|has")) return isIn(w[1], "you|they|it|we|he|she|the|your|that|this|i|somebody|anybody");
    if (isIn(w[0], "who|where|when|why")) return isIn(w[1], VERBS);
    if (isIn(w[0], "what|which|how")) for (size_t i = 1; i < std::min<size_t>(5, w.size()); i++) if (isIn(w[i], VERBS)) return true;
    return isIn(w[0], "and|so") && isQuestion(t.substr(w[0].size() + 1));
}
static str asLetter(str s) {
    for (size_t a = 0; a < s.size();) {                    // question marks where they belong
        size_t e = s.find(". ", a); const bool last = e == str::npos; if (last) e = !s.empty() && s.back() == '.' ? s.size() - 1 : s.size();
        if ((last || s[e - 1] != '.') && e > a && isalnum((u8)s[e - 1]) && s.substr(a, e - a).find_first_of("?!") == str::npos && isQuestion(s.substr(a, e - a))) { if (e < s.size()) s[e] = '?'; else s += '?'; }
        a = last ? s.size() : e + 2;
    }
    if (s.compare(0, 4, "www.") == 0) return s;
    bool start = true;
    for (size_t i = 0; i < s.size(); i++) {
        const char c = s[i];
        if (start && s.compare(i, 4, "www.") == 0) start = false;
        else if (start && isalpha((u8)c)) { s[i] = (char)toupper((u8)c); start = false; }
        else if (c == 'i' && (!i || s[i - 1] == ' ') && (i + 1 == s.size() || strchr(" .,!?'", s[i + 1]))) s[i] = 'I';
        else if ((c == '.' || c == '!' || c == '?') && i + 1 < s.size() && s[i + 1] == ' ' && !(i > 1 && s[i - 1] == '.')) start = true;
        else if (isalnum((u8)c)) start = false;
    }
    if (!s.empty() && isalnum((u8)s.back())) s += '.';
    return s;
}

static int topicCalled(const str& name) { for (int i = 0; i < NTOPIC; i++) if (lower(TOPICS[i].name) == lower(name)) return i; return -1; }
static void petParts(Persona& p) {                         // "a cat called receipt": a cat, receipt
    const size_t c = p.pet.find(" called ");
    p.petName = c == str::npos ? p.pet : p.pet.substr(c + 8);
    const auto w = split(p.pet.substr(0, c), ' '); p.petKind = c == str::npos || w.empty() ? "animal" : w.back();
}
static void lifeOf(Persona& p, Rng& g) {                   // everything that nobody has decided yet
    static const char* const KINDS = "cat|dog|goldfish|hamster|parrot|turtle|snail|rabbit|lizard|goose|ferret|moth|very old cat|small dog";
    static const char* const FOODS = "cold pizza|soup|crackers|a sandwich with everything|cereal|noodles from a cup|cheese, just cheese|toast|beans|pickles|a baked potato|leftover casserole|gelatin salad|an egg|soft pretzels|fish sticks";
    static const char* const COLORS = "teal|beige|brown|green|purple|orange|gray, but a good gray|the blue of an error|yellow|dark red";
    static const char* const FEARS = "the basement|balloons|the phone, when it only rings once|geese|clowns|mirrors at night|big fish|elevators|moths|puppets|the dentist|automatic doors|quiet|the space under the stairs";
    if (p.pet.empty()) p.pet = "a " + pick(KINDS, g) + " called " + lower(pick(PETS, g));
    if (p.food.empty()) p.food = pick(FOODS, g);
    if (p.color.empty()) p.color = pick(COLORS, g);
    if (p.fear.empty()) p.fear = pick(FEARS, g);
    if (p.friend_.empty()) p.friend_ = lower(pick(FIRST, g));
    p.wed = p.age > 27 && g.ch(.5f);
    petParts(p);
}
static void sayings(Persona& p, const std::vector<Row>& rows) {   // what a bus driver says about buses
    for (auto& r : rows) if (!has(r.t, "{")) p.own.push_back(p.corp() ? r.t : asChat(r.t));
}

static const std::map<str, str>& knownNames() {            // lower case, and how the section is called
    static std::map<str, str> m;
    if (m.empty()) for (auto& s : talkSections()) if (s.head.compare(0, 8, "persona ") == 0) m[lower(s.head.substr(8))] = s.head;
    return m;
}
static Persona knownPersona(const str& name, const str& head) {
    Persona p; p.name = name; p.seed = hashStr(name); Rng g = dice(p.seed, 2100);
    for (auto& l : talkList(head)) {
        const size_t e = l.find(" = "); if (e == str::npos) continue;
        const str k = l.substr(0, e), v = trim(l.substr(e + 3));
        if (k == "temper") p.temper = v; else if (k == "first") p.first = v; else if (k == "age") p.age = atoi(v.c_str()); else if (k == "job") p.job = v; else if (k == "home") p.home = v;
        else if (k == "like") p.like = std::max(0, topicCalled(v)); else if (k == "hate") p.hate = v; else if (k == "pet") p.pet = v; else if (k == "food") p.food = v; else if (k == "friend") p.friend_ = v;
        else if (k == "own") p.own.push_back(v); else if (k == "ask") p.ask.push_back(v);
    }
    lifeOf(p, g); p.wed = false;
    return p;
}
static DocP makeDoc(const str& url);
static Persona sitePersona(const str& name, const str& root) {   // somebody@www.their-page.com
    const Site s = siteOf(root); Persona p; p.name = name; p.seed = s.seed; Rng g = dice(s.seed, 2101);
    const bool firm = company(s) || specialAt(s.root);
    p.temper = firm ? "corp" : TEMPERS[g.i(NTEMPER)]; p.first = s.owner; p.like = s.topic; p.age = ageOf(s);
    p.job = firm ? "customer service" : asChat(jobOf(s)); p.home = asChat(placeOf(s));
    if (!s.web && !s.zone && !firm) sayings(p, personOf(s).lines);
    // everything on their page that is a sentence is also something they can say
    if (DocP d = makeDoc(s.root)) {
        std::vector<std::vector<Inl>*> flows; flowsOf(d->b, flows);
        for (auto* f : flows) for (auto& n : *f) if (n.k == IN_TEXT && n.href.empty() && !n.head && !n.pre && !n.fill && p.own.size() < 60) {
            const str t = trim(n.s); if (t.size() < 34 || t.size() > 190 || t.find_first_of("{}<>|~*") != str::npos || !strchr(".!?", t.back())) continue;
            p.own.push_back(firm ? t : asChat(t));
        }
    }
    do p.hated = g.i(NTOPIC); while (p.hated == p.like);
    p.hate = lower(TOPICS[p.hated].name); lifeOf(p, g);
    return p;
}
static Persona handlePersona(const str& name) {
    static const int AGES[SN_N][2] = { { 14, 27 }, { 16, 30 }, { 18, 46 }, { 14, 30 }, { 15, 28 }, { 20, 46 }, { 28, 52 }, { 40, 76 } };   // kewl, grunge, dreamy, glitter, warez, cyber, rad, dad
    Persona p; p.name = name; p.seed = hashStr(name); Rng g = dice(p.seed, 2102);
    const Voice v = voiceOf(name); const int* a = AGES[v.on() ? v.scene : SN_CYBER]; p.age = a[0] + g.i(a[1] - a[0] + 1);
    p.temper = TEMPERS[g.i(NTEMPER)]; p.first = lower(pick(FIRST, g)); if (p.first == "gary") p.first = "greg";
    const Person* job = &people()[g.i((int)people().size())];
    for (int i = 0; i < 200 && (p.age < job->young || p.age > job->old); i++) job = &people()[g.i((int)people().size())];
    if (p.age < job->young || p.age > job->old) p.age = job->young + g.i(std::max(1, job->old - job->young));
    p.job = asChat(job->job); sayings(p, job->lines);
    p.home = asChat(pick(PLACES, g)); p.like = g.i(NTOPIC);
    do p.hated = g.i(NTOPIC); while (p.hated == p.like);
    p.hate = lower(TOPICS[p.hated].name); lifeOf(p, g);
    return p;
}
static const Persona& personaOf(const str& name) {
    static std::map<str, Persona> made;
    auto it = made.find(name); if (it != made.end()) return it->second;
    if (made.size() > 500) made.clear();
    const auto& known = knownNames(); const auto k = known.find(lower(name)); const size_t at = name.find('@');
    Persona p = k != known.end() ? knownPersona(name, k->second) : at != str::npos ? sitePersona(name, name.substr(at + 1)) : handlePersona(name);
    if (p.hated < 0) p.hated = topicCalled(p.hate);
    return made[name] = p;
}
