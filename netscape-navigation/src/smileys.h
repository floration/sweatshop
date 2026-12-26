// smileys.h - faces in forums, letters and guestbooks, and little icons for pages and programs. All of them are drawn by the smiley and icon
// generators of ggeocities (src\geo). Here is only who makes which face: FEELS and SCENES are plain lists, add a row to teach them a word.
#pragma once
#include "doc.h"

// ------------------------------------------------------------------ smileys
// A forum or a site has one set of smileys, all drawn by the same hand
struct SmileSet { int ball = BL_SPOT, line = 0, size = 0; };
static SmileSet smileSet(u64 seed, int px) {               // px: the letters they stand between
    static const int LOOK[] = { BL_SPOT, BL_SPOT, BL_SOFT, BL_DARK, BL_FLAT, BL_GLOSS, BL_CEL };
    Rng g(seed * 7 + 5); SmileSet s;
    s.ball = LOOK[g.i(7)]; s.size = px < 14 ? 0 : px < 17 ? 1 + g.i(2) : 3 + g.i(2);
    return s;
}
static int moodId(const str& name) { for (int i = 0; i < NMOOD; i++) if (name == MOODS[i].name) return i; return 0; }
static PicP smiley(const SmileSet& set, int kind, int mood, int layout = -1, const str& words = "") {   // the same wishes always give the same smiley
    RollOpts o; o.mode = 4; o.extras = 1; o.look = set.ball + 1;
    std::fill(o.kinds.begin(), o.kinds.end(), (u8)0); o.kinds[kind] = 1;
    std::fill(o.moods.begin(), o.moods.end(), (u8)0); o.moods[mood] = 1;
    if (!words.empty()) o.words = { words };
    Rng g((u64)kind * 1009 + mood * 31 + layout + set.ball * 7777); Recipe r = rollRecipe(o, g);
    r[R_SIZE] = set.size; r[R_LINE] = set.line; r[R_SKIN] = 0;
    if (layout >= 0) r[R_LAYOUT] = layout;
    if (!strcmp(MOODS[mood].name, "cool")) r[R_GLASS] = 1;
    for (int k = 0; k < R_N; k++) r[k] = clampv(r[k], 0, std::max(1, fieldCount(r, k)) - 1);
    return POOL.get(r);
}
static PicP smiley(const SmileSet& set, const str& mood) { return smiley(set, KD_M_FACE, moodId(mood)); }

// What a text is about decides the face under it. The first row with a word from the text wins; a * matches any ending
static const struct { const char *words, *moods; } FEELS[] = {
    { "lol|rofl|haha*|funny|hilarious|joke*|laugh*", "laughing|on the floor|tears of joy" },
    { "sorry|apolog*|forgive|my fault", "sorry|ashamed|sheepish" },
    { "scared|afraid|help|hear them|black van|watching me|they knew|haunted|ghost*|under the bed", "terrified|nervous|screaming" },
    { "hate|hates|idiot*|liar*|lies|refund|sue|lawyer*|shut up|how dare", "angry|furious|swearing" },
    { "cry|cried|crying|tears|funeral|miss her|miss him|passed away|lonely|gone", "crying|bawling|heartbroken" },
    { "love*|marry|married|marriage|kiss*|wife|husband|beautiful", "in love|kissing|starstruck" },
    { "puke*|sick|vomit*|smell*|egg|eggs|mold|rotten|diaper", "sick|throwing up|disgusted" },
    { "asleep|sleep|slept|awake|tired|nap|bed", "asleep|tired|hypnotized" },
    { "party|birthday|saturday|beer|congratulations|hooray", "partying|raving|applauding" },
    { "money|dollars|cheap|price|sold|rich|bid|coins", "greedy|starstruck" },
    { "hot|degrees|oven|sweat*|fire|burn*", "burning up|nervous" },
    { "cold|snow|ice|freez*|winter", "freezing" },
    { "soup|pizza|cheese|cake|sandwich|mayonnaise|bread|ate|eat|delicious|hungry", "drooling|cheesy" },
    { "sing*|song*|music|choir|hum|hums|midi", "singing|whistling|not listening" },
    { "secret|do not tell|nobody knows|between us|password", "lips sealed|suspicious" },
    { "banned|moderator|rules|again|bump|still waiting", "eye rolling|bored" },
    { "wow|omg|unbelievable|amazing", "starstruck|shocked" },
    { "dead|died|killed|grave", "dead|heartbroken" },
    { "i know|obviously|told you|of course|actually", "smug|nerdy|cool" },
    { "thank|thanks|good|great|nice|agree|yes|true", "approving|happy|big grin|applauding" },
    { "no|never|wrong|bad", "disapproving|suspicious|sad" },
    { "hello|hi|bye|first time", "waving|shy" },
};
static const char* const ANYHOW = "happy|winking|tongue out|cool|smug|eye rolling|bored|suspicious|crazy|whistling|blabbing|dizzy|evil|cheesy|possessed|cat-like|drunk|at peace";
// Bigger ones that act something out. The number is the place in the generator's list of scenes; a sign says its words
static const struct { const char* words; int scene; const char* sign; } SCENES98[] = {
    { "agree|exactly|same", -1, "I AGREE" }, { "bump", -1, "BUMP" }, { "first", -1, "FIRST!" }, { "banned|ban", -1, "BANNED" }, { "search", -1, "USE SEARCH" }, { "congratulations", -1, "HOORAY" },
    { "beer|bar|drunk", 1, "" }, { "asleep|sleep|slept|awake|bed", 2, "" }, { "computer|keyboard|printer|modem|monitor", 3, "" }, { "movie|happens next|update|waiting", 7, "" }, { "news|newspaper", 8, "" },
    { "dig|digs|gravel|hole|garden", 11, "" }, { "car|truck|drive|driving|driveway", 12, "" }, { "water|wet|bath|shower", 15, "" }, { "fish|aquarium", 16, "" }, { "paint|painted", 18, "" }, { "noise|loud|loudest|drums", 19, "" },
    { "camp|camping|forest|woods", 20, "" }, { "dead|died|grave|funeral", 21, "" }, { "hide|hiding|under the", 23, "" }, { "ocean|boat|sea|ship", 24, "" }, { "egg|smell|smells|puke", 25, "" }, { "oracle|future|dream|dreamed", 26, "" },
    { "bee|bees|run|chased|wasps", 27, "" }, { "ufo|moon|lights|aliens|cow", 28, "" }, { "toilet|bathroom", 29, "" },
};
static bool saysAny(const str& low, const char* list) {    // low: the text in lower case. Whole words only, or "word*"
    auto letter = [](char c) { return isalnum((u8)c) != 0; };
    for (auto& w : split(list, '|')) {
        const bool open = w.back() == '*'; const str k = open ? w.substr(0, w.size() - 1) : w;
        for (size_t p = low.find(k); p != str::npos; p = low.find(k, p + 1)) if ((!p || !letter(low[p - 1])) && (open || p + k.size() >= low.size() || !letter(low[p + k.size()]))) return true;
    }
    return false;
}
static bool shouting(const str& t) { int up = 0, lo = 0; for (char c : t) up += isupper((u8)c) != 0, lo += islower((u8)c) != 0; return up > 5 && up > lo * 2; }
static int moodOf(const str& t, Rng& g, bool& sure) {
    const str low = lower(t); sure = true;
    for (auto& f : FEELS) if (saysAny(low, f.words)) return moodId(pick(f.moods, g));
    if (shouting(t)) return moodId(pick("screaming|shocked|exploding", g));
    if (!t.empty() && t.back() == '?') return moodId(pick("confused|thinking|suspicious", g));
    sure = false; return moodId(pick(ANYHOW, g));
}
// What somebody typed for a face: the code of any mood, or one of the ways people really write it
static int typedMood(const str& w) {
    static const struct { const char *code, *mood; } MORE[] = { { ":-)", "happy" }, { ":-(", "sad" }, { ";-)", "winking" }, { ":-D", "big grin" }, { ":-P", "tongue out" }, { ":p", "tongue out" }, { "xD", "laughing" }, { "XD", "laughing" }, { "<3", "in love" }, { ":o", "shocked" }, { ":O", "shocked" }, { "B)", "cool" }, { ":/", "confused" } };
    if (w.size() < 2 || w.size() > 14) return -1;
    for (int i = 0; i < NMOOD; i++) if (w == MOODS[i].code) return i;
    for (auto& m : MORE) if (w == m.code) return moodId(m.mood);
    return -1;
}
// The text with every typed code turned into its face
static void smileText(Pg& p, const str& t, const SmileSet& set) {
    str plain_; size_t at = 0;
    while (at < t.size()) {
        size_t e = t.find(' ', at); if (e == str::npos) e = t.size();
        const int m = typedMood(t.substr(at, e - at));
        if (m >= 0) { p.t(plain_); plain_ = " "; p.pic(smiley(set, KD_M_FACE, m)); } else plain_ += t.substr(at, e - at + 1);
        at = e + 1;
    }
    p.t(plain_);
}
// Somebody writes something and, often enough, puts a smiley behind it. often: 0 to 1; big: how many of those are acted out
static void say98(Pg& p, const str& t, u64 seed, const SmileSet& set, float often, float big) {
    smileText(p, t, set); Rng g(seed * 2654435761u + 17); bool sure; const int mood = moodOf(t, g, sure);
    if (!g.ch(sure ? often * 1.3f : often * .7f)) return;
    p.raw(" "); const str low = lower(t);
    if (g.ch(big * 3)) for (auto& s : SCENES98) if (saysAny(low, s.words)) { p.pic(s.scene < 0 ? smiley(set, KD_M_SIGN, mood, 0, s.sign) : smiley(set, KD_M_SCENE, mood, s.scene)); return; }
    if (g.ch(big)) { p.pic(smiley(set, g.ch(.6f) ? KD_M_HOLD : KD_M_WEAR, mood)); return; }
    const PicP f = smiley(set, KD_M_FACE, mood);
    for (int i = 0, n = g.ch(.07f) ? 3 : g.ch(.06f) ? 2 : 1; i < n; i++) p.pic(f);   // once was not enough
}
// The row of faces above a field: a click types the code
static void smileBar(Pg& p, const SmileSet& set) {
    static const char* const ROW = "happy|big grin|winking|tongue out|cool|laughing|in love|sad|crying|angry|shocked|confused|sick|evil|asleep|approving";
    for (auto& m : split(ROW, '|')) { p.pic(smiley(set, m), "act:smile:" + num(moodId(m))); p.raw(" "); }
}

// ------------------------------------------------------------------ icons
static int iconThing(const str& name) { const int o = icObj(name); if (o >= 0) return o; const int m = motifId(name); return m < 0 ? -1 : NICO + m; }   // the icons' own things first, then the clip art
static int iconLayout(int kind, const char* name) { if (kind < KD_ICO) return 0; const auto& v = icComps(kind); for (int i = 0; i < (int)v.size(); i++) if (!strcmp(ICOMP[v[i]].name, name)) return i; return 0; }
static Recipe iconRec(int thing, int px, int kind = KD_I_THING, const char* layout = "", u64 seed = 5) {
    Recipe r; r[R_KIND] = kind; r[R_LAYOUT] = iconLayout(kind, layout); r[R_OBJ] = std::max(0, thing); r[R_ERA] = ER_95; r[R_SEED] = (int)(seed % 100000); r[R_IMOVE] = IM_STILL;
    for (int i = 0; i < cnt(ICSIZES); i++) if (ICSIZES[i] == px) r[R_SIZE] = i;
    return r;
}
static PicP icon95(const str& thing, int px, int kind = KD_I_THING, const char* layout = "") { return POOL.get(iconRec(iconThing(thing), px, kind, layout)); }
// What a program somebody made at home looks like: its picture in a window, on a disk, in a box. The same picture always gets the same one
static Recipe programRec(int motif, int px) {
    static const struct { int kind; const char* layout; } K[] = { { KD_I_WINDOW, "window" }, { KD_I_WINDOW, "setup" }, { KD_I_WINDOW, "wizard" }, { KD_I_WINDOW, "button" }, { KD_I_WINDOW, "two windows" }, { KD_I_DISK, "floppy" }, { KD_I_DISK, "cartridge" }, { KD_I_SCREEN, "monitor" }, { KD_I_SCREEN, "handheld" }, { KD_I_SIGN, "award" } };
    const u64 h = hashStr(MOTIFS[motif].name); const auto& k = K[h / 7 % (sizeof K / sizeof *K)];
    return iconRec(NICO + motif, px, k.kind, k.layout, h);
}
static void exeIco(int motif, int x, int y, int k, bool sel) {   // the same one in a folder on the desktop
    static std::map<int, std::vector<u32>> had; auto& v = had[motif];
    if (v.empty()) {
        const auto rec = std::make_unique<Recipe>(programRec(motif, 32));   // the painter only points at it, so it has to outlive the painting
        IcPaint p(*rec, 32, 0); v = p.frame();
        for (u32& c : v) c = c >> 24 ? c & 0xFFFFFF : INO;
    }
    put98(v.data(), 32, x, y, k, sel);
}
// The icon somebody would click for a title: the first thing in it that has a picture
static str titleThing(const str& title, u64 seed) {
    static const std::map<str, str> ALSO = { { "water", "raindrop" }, { "wet", "raindrop" }, { "horse", "horseshoe" }, { "sheet", "page" }, { "neighbor", "house" }, { "vegetable", "carrot" }, { "setup", "tower" }, { "gravel", "blocks" }, { "caps", "keyboard" }, { "marry", "heart" }, { "awake", "alarm clock" }, { "computer", "computer" }, { "dad", "person in a suit" }, { "mom", "person with long hair" }, { "money", "coins" }, { "price", "price tag" }, { "sell", "price tag" }, { "selling", "price tag" }, { "sound", "speaker" }, { "music", "note" }, { "phone", "phone" }, { "ufo", "ufo" }, { "loudest", "speaker" }, { "legal", "certificate" }, { "photo", "camera" }, { "soup", "coffee" }, { "bread", "toaster" } };
    str w; auto known = [&](const str& k) { auto it = ALSO.find(k); const str q = it == ALSO.end() ? k : it->second; return k.size() > 2 && iconThing(q) >= 0 ? q : str(); };
    for (char c : lower(title) + " ") {
        if (isalpha((u8)c)) { w += c; continue; }
        str q = known(w); if (q.empty() && w.size() > 3 && w.back() == 's') q = known(w.substr(0, w.size() - 1));
        if (!q.empty()) return q;
        w.clear();
    }
    if (shouting(title) || title.compare(0, 4, "HELP") == 0) return "exclamation";
    if (has(title, "?")) return "question";
    Rng g(seed + 3); return pick("page|letter|balloon|bulb|pointing hand|notepad|info|pages|pushpin|scrap", g);
}
