// voice.h - how somebody types: slang, typos, capitals, exclamation marks, and the +-+-+ and ~*~*~ around it. Part of site.h.
//
// The texts of the web are written in plain English. Everybody who puts one on a page, into the forum or the chat has a Voice, and
// speak() turns the text into theirs. The same person always makes the same mistakes. Companies have no voice: their texts stay clean.
// The words are in web\slang.txt:
//   voice phrase, voice lazy, voice typo     word = what it becomes, or this one, or this one
//   voice words NAME                         the same for one scene. A ! in front: only behind "is" or "was", at the end of a sentence
//   voice tail / face / hello / bye NAME     what they add to a sentence, their faces, the sign on top of a page, the last line
//   voice sig                                signatures in the forum
//   voice deco                               left end|what is repeated|right end ;; before a heading ;; behind it
// A new scene is a name in SCENES, its odds in sceneFor(), its habits in voiceIn(), and five lists there.
#pragma once

enum Scene { SN_KEWL, SN_GRUNGE, SN_DREAMY, SN_GLITTER, SN_WAREZ, SN_CYBER, SN_RAD, SN_DAD, SN_N };
static const char* const SCENES[SN_N] = { "kewl", "grunge", "dreamy", "glitter", "warez", "cyber", "rad", "dad" };
enum { CASE_PROPER, CASE_LOOSE, CASE_NONE, CASE_ALL };             // capitals: as in school, now and then, never, ONLY
enum { MK_PLAIN, MK_LOUD, MK_DOTS, MK_BARE };              // marks: as in school, !!!, ..., none
struct Voice {
    int scene = -1; u64 seed = 0;
    float typo = 0, habit = 0, lazy = 0, slang = 0, faces = 0, brief = 0;   // slips of the finger, words they never learned, u r 2, slang, :-), don't
    int caps = CASE_PROPER, marks = MK_PLAIN; bool noMarks = false;           // noMarks: dont, cant
    str keep;                                              // a name that is always spelled right
    bool on() const { return scene >= 0; }
};
static bool g_plainVoice = false;                          // the self test reads the texts as they were written

// ------------------------------------------------------------------ who types like what
static Rng dice(u64 seed, u64 salt) {                      // neighbors roll alike in Rng, and then no glitter page ever has a typed line. So: well shaken
    u64 z = seed + salt * 0x9E3779B97F4A7C15ull; z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; return Rng(z ^ (z >> 31));
}
static Voice voiceIn(int scene, u64 seed) {
    Voice v; v.scene = scene; v.seed = seed; Rng g = dice(seed, 1700);
    auto set = [&](float typo, float habit, float lazy, float slang, float faces) {
        v.typo = typo * g.r(.4f, 1.6f); v.habit = habit * g.r(.3f, 1.5f); v.lazy = std::min(1.f, lazy * g.r(.4f, 1.4f)); v.slang = slang * g.r(.5f, 1.4f); v.faces = faces * g.r(0, 2);
    };
    auto one = [&](std::initializer_list<int> l) { return l.begin()[g.i((int)l.size())]; };
    v.brief = .9f;
    switch (scene) {
    case SN_KEWL: set(.03f, .4f, .7f, .5f, .14f); v.caps = one({ CASE_NONE, CASE_NONE, CASE_LOOSE }); v.marks = one({ MK_LOUD, MK_LOUD, MK_BARE, MK_DOTS }); break;
    case SN_GRUNGE: set(.02f, .3f, .4f, .4f, .05f); v.caps = one({ CASE_NONE, CASE_NONE, CASE_NONE, CASE_LOOSE }); v.marks = one({ MK_DOTS, MK_BARE, MK_BARE }); break;
    case SN_DREAMY: set(.01f, .25f, .25f, .45f, .14f); v.caps = one({ CASE_NONE, CASE_LOOSE, CASE_PROPER }); v.marks = one({ MK_DOTS, MK_DOTS, MK_PLAIN }); break;
    case SN_GLITTER: set(.025f, .4f, .65f, .55f, .3f); v.caps = one({ CASE_LOOSE, CASE_NONE }); v.marks = MK_LOUD; break;
    case SN_WAREZ: set(.03f, .35f, .75f, .45f, .1f); v.caps = one({ CASE_NONE, CASE_NONE, CASE_LOOSE }); v.marks = one({ MK_BARE, MK_LOUD, MK_BARE }); break;
    case SN_CYBER: set(.012f, .25f, .15f, .45f, .16f); v.caps = one({ CASE_PROPER, CASE_PROPER, CASE_LOOSE }); v.marks = one({ MK_LOUD, MK_PLAIN }); break;
    case SN_RAD: set(.012f, .3f, .2f, .45f, .1f); v.caps = one({ CASE_PROPER, CASE_LOOSE }); v.marks = one({ MK_PLAIN, MK_DOTS, MK_LOUD }); break;
    default: set(.016f, .4f, 0, .22f, .1f); v.brief = g.ch(.5f) ? .7f : 0; v.caps = one({ CASE_PROPER, CASE_PROPER, CASE_PROPER, CASE_LOOSE }); v.marks = one({ MK_PLAIN, MK_DOTS, MK_DOTS, MK_LOUD }); break;
    }
    v.noMarks = v.lazy > .3f || g.ch(.3f); return v;
}
static Voice careful(Voice v) { v.typo *= .4f; v.habit *= .35f; v.lazy = v.slang = 0; v.faces *= .25f; v.brief = .4f; v.caps = CASE_PROPER; v.marks = MK_PLAIN; v.noMarks = false; return v; }   // knows better, but it is late
static int sceneFor(int age, Rng& g) {                     // cyberlove and dreamgirls are for grown-ups
    static const std::vector<int> TEEN = { SN_KEWL, SN_KEWL, SN_KEWL, SN_GRUNGE, SN_GRUNGE, SN_DREAMY, SN_GLITTER, SN_GLITTER, SN_WAREZ }, TWENTY = { SN_KEWL, SN_KEWL, SN_GRUNGE, SN_GRUNGE, SN_DREAMY, SN_GLITTER, SN_WAREZ, SN_WAREZ, SN_CYBER, SN_CYBER, SN_RAD },
        GROWN = { SN_KEWL, SN_GRUNGE, SN_DREAMY, SN_DREAMY, SN_GLITTER, SN_WAREZ, SN_CYBER, SN_CYBER, SN_RAD, SN_RAD, SN_DAD, SN_DAD, SN_DAD }, OLD = { SN_DAD, SN_DAD, SN_DAD, SN_DAD, SN_DAD, SN_RAD, SN_RAD, SN_CYBER, SN_DREAMY, SN_GLITTER };
    const auto& v = age < 18 ? TEEN : age < 31 ? TWENTY : age < 52 ? GROWN : OLD; return v[g.i((int)v.size())];
}
static bool company(const Site& s) { return s.web ? !s.web->blog() : s.kind == SK_SHOP; }
static Voice siteVoice(const Site& s) {
    if (company(s) || g_plainVoice) return Voice();
    if (s.web) { Voice v = careful(voiceIn(SN_DAD, s.seed)); v.keep = lower(s.owner); return v; }
    Rng g = dice(s.seed, 1701); const int age = ageOf(s); Voice v = voiceIn(sceneFor(age, g), s.seed);
    if (v.scene == SN_DAD && age > 54 && g.ch(.2f)) v.caps = CASE_ALL;   // has not found the key yet
    if (s.kind == SK_NOTES || s.kind == SK_MUSEUM || s.kind == SK_BODY + BY_CV || s.lay == LAY_PAPER) { const float slang = v.slang; v = careful(v); v.slang = slang * .4f; }
    v.keep = lower(s.owner); return v;
}
static bool anyWord(const str& s, const char* list) { for (auto& w : split(list, '|')) if (has(s, w.c_str())) return true; return false; }
static Voice voiceOf(const str& name) {                    // somebody in the forum, the chat or a guestbook. The name says a little
    if (g_plainVoice || name == "starla97" || name == "*" || name == GS.nick) return Voice();
    const u64 h = hashStr(name); const str n = lower(name); Rng g = dice(h, 1702);
    if (n != name || has(name, " ")) return g.ch(.4f) ? voiceIn(sceneFor(20 + g.i(60), g), h) : careful(voiceIn(SN_DAD, h));   // signs with a real name
    int scene = sceneFor(g.ch(.6f) ? 16 : 25, g);
    if (g.ch(.7f)) scene = anyWord(n, "angel|kitty|bunny|sugar|pink|princess|glitter|cutie") ? SN_GLITTER : anyWord(n, "velvet|mystic|cosmic|astro|lunar|moon|star") ? SN_DREAMY : anyWord(n, "toxic|dark|phantom|sad|lonely|raven|skeleton|static|fuzz|misfit|acid") ? SN_GRUNGE
        : anyWord(n, "cyber|pixel|webhead|surfer|junkie") ? SN_CYBER : anyWord(n, "disco|rad|dude|electric") ? SN_RAD : anyWord(n, "xx_|hyper|neo|ninja|blade") ? SN_WAREZ : anyWord(n, "dad|trucker|captain|sir_|baron|dr_|lady") ? SN_DAD : scene;
    Voice v = voiceIn(scene, h); if (g.ch(.25f)) v.lazy *= .3f, v.slang *= .4f;
    v.caps = scene == SN_DAD ? CASE_PROPER : CASE_NONE; return v;   // the texts there have no capitals to begin with
}

// ------------------------------------------------------------------ the words
typedef std::map<str, std::vector<str>> WordBook;
static const WordBook& bookOf(const str& section) {
    static std::map<str, WordBook> all; auto it = all.find(section); if (it != all.end()) return it->second;
    auto& b = all[section];
    for (auto& r : rowsOf(section)) { const size_t c = r.t.find(" = "); if (c == str::npos) continue; auto& v = b[lower(r.t.substr(0, c))]; for (auto& w : split(r.t.substr(c + 3), ',')) v.push_back(trim(w)); }
    return b;
}
static const str& sceneLine(const char* what, int scene, u64 n) { static const str none; const auto& v = rowsOf(str("voice ") + what + " " + SCENES[scene]); return v.empty() ? none : v[n % v.size()].t; }
static str faceOf(const Voice& v, Rng& g) { const auto f = split(sceneLine("face", v.scene, 0), ' '); return f[(v.seed + g.i(2)) % f.size()]; }   // everybody has two

// ------------------------------------------------------------------ one text
struct Tok { str pre, core, post, gap; bool word = false, start = false; };   // ("Hello), as: ( " | Hello | ) , and the spaces behind it
static bool allAre(const str& s, int (*f)(int)) { for (char c : s) if (!f((u8)c)) return false; return true; }
static bool isLoud(const str& s) { return s.size() > 1 && allAre(s, [](int c) { return (int)(isupper(c) || c == '\''); }); }
static size_t markupAt(const str& s, size_t p) {           // the length of a <tag> or a {link|label}, which nobody can misspell
    if (s[p] == '{') { const size_t e = s.find('}', p); return e == str::npos ? 0 : e - p + 1; }
    if (s[p] != '<' || p + 2 >= s.size() || !(isalpha((u8)s[p + 1]) || s[p + 1] == '/')) return 0;
    const size_t e = s.find('>', p); return e == str::npos || e - p > 12 ? 0 : e - p + 1;
}
static std::vector<Tok> tokensOf(const str& s) {
    std::vector<Tok> v; bool start = true;
    for (size_t p = 0; p < s.size();) {
        if (s[p] == ' ') { if (v.empty()) v.push_back({}); v.back().gap += ' '; p++; continue; }
        Tok t;
        if (const size_t n = markupAt(s, p)) { t.core = s.substr(p, n); p += n; v.push_back(t); continue; }
        size_t e = p; while (e < s.size() && s[e] != ' ' && !markupAt(s, e)) e++;
        const str c = s.substr(p, e - p); p = e;
        size_t a = 0, b = c.size(); while (a < b && !isalnum((u8)c[a])) a++; while (b > a && !isalnum((u8)c[b - 1])) b--;
        t.pre = c.substr(0, a); t.core = c.substr(a, b - a); t.post = c.substr(b);
        t.word = !t.core.empty() && t.pre.find_first_of(":;=\\/@") == str::npos && allAre(t.core, [](int k) { return (int)(isalpha(k) || k == '\''); });
        t.start = start; start = t.post.find_first_of(".!?:") != str::npos; v.push_back(t);
    }
    return v;
}
static bool isHandle(const str& low) {                     // turbofrog is a name, and names are never misspelled
    static const std::set<str> all = [] { std::set<str> s; for (auto& a : split(NAME_A, '|')) for (auto& b : split(NAME_B, '|')) s.insert(lower(a + b)); return s; }();
    return all.count(low) || low == lower(GS.nick) || low == "gary" || low == "starla";
}
static str slip(str w, Rng& g) {                           // what fingers do
    const int i = 1 + g.i((int)w.size() - 2);
    switch (g.i(5)) {
    case 0: case 1: std::swap(w[i], w[i + (i + 1 < (int)w.size() ? 1 : -1)]); break;
    case 2: w.erase(i, 1); break;
    case 3: w.insert(i, 1, w[i]); break;
    default: { static const char* const ROWS[] = { "qwertyuiop", "asdfghjkl", "zxcvbnm" }; for (auto* r : ROWS) if (const char* k = strchr(r, w[i])) { w[i] = k[1] ? k[1] : k[-1]; break; } }
    }
    return w;
}
static bool oneOf(const str& w, const char* list) { return has(str("|") + list + "|", ("|" + w + "|").c_str()); }

static str speak(const Voice& v, const str& said, bool goesOn_ = false) {   // goesOn_: this is only a part, more comes behind it
    if (!v.on() || said.empty()) return said;
    auto t = tokensOf(said); Rng g = dice(v.seed, hashStr(said));
    const WordBook &brief = bookOf("voice phrase"), &sloppy = bookOf("voice phrase lazy"), &lazy = bookOf("voice lazy"), &typo = bookOf("voice typo"), &own = bookOf(str("voice words ") + SCENES[v.scene]);
    auto always = [&](const str& w, float p, int salt) { Rng h = dice(v.seed + salt, hashStr(w)); return h.ch(p); };   // a habit: each time or never
    auto becomes = [&](Tok& k, str w) {
        if (isLoud(k.core)) w = upper(w); else if (isupper((u8)k.core[0]) && k.start && !w.empty()) w[0] = (char)toupper((u8)w[0]);
        k.core = w;
    };
    // two words that are one
    for (size_t i = 0; i + 1 < t.size(); i++) {
        Tok &a = t[i], &b = t[i + 1]; if (!a.word || !b.word || !a.post.empty() || !b.pre.empty() || a.gap != " ") continue;
        const str second = lower(b.core), key = lower(a.core) + " " + second; const Tok* c = i + 2 < t.size() ? &t[i + 2] : nullptr;
        const bool goesOn = b.post.empty() && c && c->word && c->pre.empty() && islower((u8)c->core[0]);
        const std::vector<str>* w = nullptr; if (second == "will" && c && lower(c->core) == "not") continue;   // "i won't", not "i'll not"
        if (auto q = own.find(key); q != own.end() && g.ch(v.slang * 1.5f)) w = &q->second;
        else if (q = brief.find(key); q != brief.end() && (goesOn || second == "not") && g.ch(v.brief)) w = &q->second;
        else if (q = sloppy.find(key); q != sloppy.end() && goesOn && always(key, v.lazy, 1) && (second != "to" || !oneOf(lower(c->core), "the|a|an|my|his|her|our|your|their|this|that|bed|work|school|it|sleep|church|and|me|you"))) w = &q->second;
        if (!w) continue;
        str k = (*w)[g.i((int)w->size())]; if (lower(a.core) == "i") k = "I" + k.substr(1);
        const bool loud = isLoud(b.core) && (isLoud(a.core) || a.core == "I"); if (loud) a.core = upper(k); else becomes(a, k);
        a.post = b.post; a.gap = b.gap; t.erase(t.begin() + i + 1);
    }
    for (size_t i = 0; i < t.size(); i++) {
        Tok& k = t[i]; if (!k.word) continue;
        const str w = lower(k.core), prev = i ? lower(t[i - 1].core) : "", next = i + 1 < t.size() ? lower(t[i + 1].core) : "";
        if (w == v.keep || isHandle(w) || (isupper((u8)k.core[0]) && !isLoud(k.core) && !k.start && w != "i")) continue;   // a name
        const bool ends = !k.post.empty() || next.empty(), adjective = oneOf(w, "good|nice|great|cool|beautiful|bad|strange|old|quiet|loud|happy|sad|best");
        bool done = false;
        auto take = [&](const std::vector<str>& list) {
            for (int n = 0; n < 6; n++) {
                str q = list[g.i((int)list.size())];
                if (q[0] == '!') { if (!ends || !oneOf(prev, "is|was|are|were|be")) continue; q = q.substr(1); }
                if (has(q, "da bomb") && !ends) continue;
                if (isdigit((u8)q[0]) && q.size() < 2 && (ends || (!prev.empty() && isdigit((u8)prev.back())) || isdigit((u8)next[0]))) return;   // not "from 4 2 5"
                if ((prev == "a" || prev == "an") && isalpha((u8)q[0])) {
                    const bool vowel = oneOf(str(1, (char)tolower((u8)q[0])), "a|e|i|o|u"); str& a = t[i - 1].core;
                    a = str(1, a[0]) + (vowel ? "n" : "");
                }
                becomes(k, q); done = true; return;
            }
        };
        const bool fixed = (w == "best" && next == "viewed") || (w == "good" && oneOf(next, "morning|night|bye|evening|afternoon|for|at|luck|enough|day|friday|as")) || (adjective && (oneOf(prev, "as|no|too|a very") || (ends && !oneOf(prev, "is|was|are|were|be|very|so|really|its|it's|that's|looks|feels|smells|tastes|sounds|pretty|quite|not"))))   /* "did us good" stays */ || (w == "great" && has(k.core + t[i].post, "-"));
        if (auto q = own.find(w); q != own.end() && !fixed && g.ch(std::min(.85f, v.slang * 1.5f))) take(q->second);
        if (auto q = lazy.find(w); !done && q != lazy.end() && !fixed && always(w, v.lazy, 2) && g.ch(.9f)) take(q->second);
        if (auto q = typo.find(w); !done && q != typo.end() && always(w, v.habit * (w.size() < 5 ? .3f : 1), 3) && g.ch(w.size() < 5 ? .3f : .85f)) take(q->second);
        if (!done && w.size() > 4 && !isLoud(k.core) && !has(w, "'") && g.ch(v.typo)) k.core = slip(k.core, g);
        if (v.lazy > .5f && !done && w.size() > 5 && w.compare(w.size() - 3, 3, "ing") == 0 && !oneOf(w, "string|spring|morning|evening|during") && always("ing", .5f, 4)) k.core.pop_back();
    }
    size_t last = 0; for (size_t i = 0; i < t.size(); i++) if (!t[i].core.empty() && t[i].core[0] != '<') last = i;
    for (size_t i = 0; i < t.size(); i++) {
        Tok& k = t[i]; if (!k.word) continue;
        if (v.noMarks) k.core = swapAll(k.core, "'", "");
        if (v.caps == CASE_ALL) k.core = upper(k.core); else if (!isLoud(k.core) && (v.caps == CASE_NONE || (v.caps == CASE_LOOSE && k.start && g.ch(.55f)) || (v.caps == CASE_LOOSE && k.core == "I" && g.ch(.6f)))) k.core[0] = (char)tolower((u8)k.core[0]);
        const size_t m = k.post.find_first_of(".!?,"); if (m == str::npos || has(k.post, "..") || has(k.post, "?!") || has(k.post, "!!") || oneOf(lower(k.core), "mr|mrs|dr|no|st|vs")) continue;
        const char c = k.post[m]; str q(1, c);
        if (v.marks == MK_LOUD) { if (c == '.' && g.ch(.45f)) q = pick("!|!!|!!!", g); else if (c == '!') q = pick("!!|!!!|!!!!|!!!1", g); else if (c == '?' && g.ch(.6f)) q = pick("??|???|?!?", g); }
        if (v.marks == MK_DOTS && c == '.' && g.ch(.55f)) q = pick("...|...|..|....", g);
        if (v.marks == MK_BARE && ((c == '.' && i == last && !goesOn_ && g.ch(.85f)) || (c == ',' && g.ch(.4f)))) q = "";
        k.post.replace(m, 1, q);
    }
    str o; for (auto& k : t) o += k.pre + k.core + k.post + k.gap; return o;
}
static str speakAs(const str& name, const str& said, const str& spoken = "") {   // somebody with a handle: also what they add at the end. spoken: if speak() was already done
    const Voice v = voiceOf(name); if (!v.on()) return said;
    str o = spoken.empty() ? speak(v, said) : spoken; Rng g = dice(v.seed + 17, hashStr(said)); if (said.size() < 8) return o;
    if (said.size() > 26 && !has(said, "?") && g.ch(v.slang * .24f)) o += (isalnum((u8)o.back()) ? pick(".. |... |. ", g) : str(" ")) + swapAll(sceneLine("tail", v.scene, g.next()), "{t}", "soup"); else if (g.ch(v.faces * .8f)) o += " " + faceOf(v, g);
    return o;
}

// ------------------------------------------------------------------ what is around it
struct Deco { str line, left, right; };
static Deco decoOf(u64 seed) { const auto& v = rowsOf("voice deco"); const str& t = v[dice(seed, 1801).i((int)v.size())].t; const size_t a = t.find(" ;; "), b = t.find(" ;; ", a + 4); return { t.substr(0, a), t.substr(a + 4, b - a - 4), t.substr(b + 4) }; }
static bool decorated(const Site& s) { return !company(s) && s.lay != LAY_PAPER && s.lay != LAY_LETTER && dice(s.seed, 1802).ch(s.web || s.kind == SK_NOTES || s.kind == SK_MUSEUM || s.kind == SK_CLUB ? .4f : .78f); }
static bool typedLines(const Site& s) { return decorated(s) && (s.lay == LAY_TERM || dice(s.seed, 1803).ch(.55f)); }   // instead of a gif of a line
static void decoLine(Pg& p, const Site& s, int percent = 92) { const u32 was = p.col; p.col = s.link; p.center().fill(decoOf(s.seed).line, percent).br(); p.col = was; }
static void byHand(Pg& p, const str& t) { const bool was = p.said; p.said = true; p.t(t); p.said = was; }   // already sounds like them
static str sceneOn(const Site& s, const char* what) { return lineOn(s, str("voice ") + what + " " + SCENES[siteVoice(s).scene]); }
// The sign everybody had:  -=[ Welcome to my homepage! ]=-  between two lines
static void welcomeSign(Pg& p, const Site& s) {
    if (!decorated(s) || !siteVoice(s).on() || s.web) return;
    const Deco d = decoOf(s.seed); decoLine(p, s); const u32 was = p.col; p.col = s.link; byHand(p, "<b>" + d.left + " " + sceneOn(s, "hello") + " " + d.right + "</b>"); p.col = was; p.br(); decoLine(p, s); p.gap(6);
}

// ------------------------------------------------------------------ a whole page, after it was written
static void flowsOf(std::vector<Blk>& v, std::vector<std::vector<Inl>*>& o) { for (auto& b : v) { if (b.k == BK_FLOW || b.k == BK_MARQ) o.push_back(&b.in); for (auto& r : b.rows) for (auto& c : r) flowsOf(c.b, o); } }
static DocP inVoice(const Site& s, DocP d) {
    const Voice v = siteVoice(s); if (!d || d->error || !v.on()) return d;
    std::vector<std::vector<Inl>*> flows; flowsOf(d->b, flows);
    std::vector<str*> ends;                                // sentences somebody could add something to
    for (auto* f : flows) for (size_t i = 0; i < f->size(); i++) {
        Inl& n = (*f)[i]; if (n.k != IN_TEXT || n.pre || n.said || n.fill || !n.href.empty()) continue;
        n.s = speak(v, n.s);
        if (!n.head && n.s.size() > 34 && trim(n.s).back() != ':' && (i + 1 == f->size() || (*f)[i + 1].k == IN_BR)) ends.push_back(&n.s);
    }
    // nobody says the same thing twice on a page
    Rng g = dice(v.seed + 13, hashStr(d->url)); for (int i = (int)ends.size() - 1; i > 0; i--) std::swap(ends[i], ends[g.i(i + 1)]);
    const auto& tails = rowsOf(str("voice tail ") + SCENES[v.scene]); const int most = std::min({ 5, (int)tails.size(), (int)(ends.size() * v.slang * .6f + g.f()) }); const u64 order = g.next();
    for (int i = 0; i < (int)ends.size(); i++) {
        str q; if (i < most) q = fillIn(tails[siteOrder(order, (int)tails.size(), i)].t, g, &s); else if (i < most + 6 && g.ch(v.faces)) q = faceOf(v, g);
        if (!q.empty()) *ends[i] += (i < most && isalnum((u8)ends[i]->back()) ? "... " : " ") +(v.caps == CASE_ALL ? upper(q) : q);
    }
    if (!decorated(s) || !dice(s.seed, 1804).ch(.6f)) return d;
    const Deco k = decoOf(s.seed);
    for (auto* f : flows) for (size_t i = 0; i < f->size(); i++) {
        if (!(*f)[i].head) continue;
        size_t e = i, len = 0; bool plain_ = true; while (e < f->size() && (*f)[e].head) { plain_ &= (*f)[e].k == IN_TEXT && !(*f)[e].blink; len += (*f)[e].s.size(); e++; }
        if (plain_ && len > 4 && len < 32) {
            Inl a = (*f)[i]; if (!a.href.empty()) a.href.clear(), a.col = d->fg; Inl b = a; a.s = k.left + " "; b.s = " " + k.right;
            f->insert(f->begin() + e, b); f->insert(f->begin() + i, a); e += 2;
        }
        i = e - 1;
    }
    return d;
}
