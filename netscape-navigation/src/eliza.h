// eliza.h - the first part of the brain: what you typed is cut into words, matched with patterns, and turned around. Part of brain.h.
//
// The patterns are in web\brain.txt, under "%%% rules":
//   ? 8 * i think + is/are/was +       the weight, then words. * is any number of words, + is one or more, a/b is one of these,
//                                      @animal is one of "%%% words animal"
//   you THINK that {2} {alt} {3}       an answer. {1} {2} are what stood at the * and +, seen from the other side (my cat = your cat),
//                                      {alt} is the word that was picked from the last a/b
//   =opinion                           or something to do, see Talker::act() in brain.h
#pragma once

// ------------------------------------------------------------------ words
static const std::vector<str>& plainForm(const str& w) {   // what people type, in full
    static const std::map<str, std::vector<str>> m = [] {
        std::map<str, std::vector<str>> o;
        static const char* const T = "i'm=i am|im=i am|don't=do not|dont=do not|can't=can not|cant=can not|cannot=can not|won't=will not|wont=will not|isn't=is not|isnt=is not|aren't=are not|arent=are not|wasn't=was not|weren't=were not|didn't=did not|didnt=did not|"
            "doesn't=does not|doesnt=does not|haven't=have not|hasn't=has not|havent=have not|wouldn't=would not|couldn't=could not|shouldn't=should not|it's=it is|that's=that is|thats=that is|what's=what is|whats=what is|who's=who is|whos=who is|where's=where is|wheres=where is|"
            "how's=how is|hows=how is|there's=there is|here's=here is|he's=he is|she's=she is|you're=you are|youre=you are|they're=they are|we're=we are|i've=i have|ive=i have|you've=you have|we've=we have|they've=they have|i'll=i will|you'll=you will|it'll=it will|i'd=i would|you'd=you would|"
            "u=you|ya=you|r=are|ur=your|y=why|n=and|wanna=want to|gonna=going to|gotta=have to|thx=thanks|ty=thanks|luv=love|wat=what|wut=what|dunno=do not know|lemme=let me|gimme=give me|cuz=because|cos=because|bc=because|b4=before|2day=today|ppl=people|sum1=somebody|someone=somebody|anyone=anybody|"
            "wassup=what is up|sup=what is up|favourite=favorite|colour=color|pic=picture|convo=conversation|tho=though|rn=right now|idk=i do not know|imo=i think|kinda=kind of|ain't=is not|let's=let us|lets=let us";
        for (auto& r : split(T, '|')) { const size_t e = r.find('='); o[r.substr(0, e)] = split(r.substr(e + 1), ' '); }
        return o;
    }();
    static const std::vector<str> none; auto it = m.find(w); return it == m.end() ? none : it->second;
}
typedef std::vector<str> Words;
static str joined(const Words& w, size_t a = 0, size_t b = str::npos) { str o; for (size_t i = a; i < std::min(b, w.size()); i++) o += (i > a ? " " : "") + w[i]; return o; }
struct Said {                                              // one thing you said
    str raw, low; std::vector<Words> part; Words all; bool asks = false; str word;   // part: from comma to comma. word: the one somebody would pick up
};
static Said listen(const str& raw) {
    Said s; s.raw = trim(raw); s.low = lower(s.raw); str w; Words p;
    auto word = [&] { while (!w.empty() && w.back() == '\'') w.pop_back(); if (w.empty()) return; const auto& f = plainForm(w); if (f.empty()) p.push_back(w); else p.insert(p.end(), f.begin(), f.end()); w.clear(); };
    auto stop = [&] { word(); if (!p.empty()) { s.part.push_back(p); s.all.insert(s.all.end(), p.begin(), p.end()); } p.clear(); };
    for (char c : s.low) { if (isalnum((u8)c) || (c == '\'' && !w.empty()) || (c == '-' && !w.empty())) w += c; else if (strchr(".!?,;:()\n", c)) { stop(); s.asks |= c == '?'; } else word(); }
    stop();
    if (!s.part.empty() && s.all.size() > 1 && isIn(s.all[0], "who|what|where|when|why|how|which|is|are|do|does|did|can|could|would|will|should|was|were")) s.asks = true;
    s.word = wordFrom(raw); return s;
}
static str turned(const Words& w) {                        // my cat likes me = your cat likes you
    static const std::map<str, str> m = [] { std::map<str, str> o; for (auto& l : talkList("reflect")) { const size_t e = l.find(" = "); if (e != str::npos) o[l.substr(0, e)] = l.substr(e + 3); } return o; }();
    Words o;
    for (size_t i = 0; i < w.size(); i++) {
        const str before = i ? w[i - 1] : str(), after = i + 1 < w.size() ? w[i + 1] : str();
        if (w[i] == "you") { o.push_back(after.empty() || isIn(before, "to|for|with|at|of|from|about|like|love|hate|see|know|and|on|by|tell|ask") ? "me" : "i"); continue; }
        if (w[i] == "are" && before == "you") { o.push_back("am"); continue; }
        if (w[i] == "are") { o.push_back("are"); continue; }
        if (w[i] == "was" && before == "i") { o.push_back("were"); continue; }
        if (w[i] == "were" && before == "you") { o.push_back("was"); continue; }
        auto it = m.find(w[i]); o.push_back(it == m.end() ? w[i] : it->second);
    }
    return joined(o);
}

// ------------------------------------------------------------------ patterns
struct Rule { int rank = 0; Words pat; std::vector<str> say; u64 id = 0; };
struct Match { const Rule* r = nullptr; std::vector<Words> got; str alt; };   // got: what stood at each * and +
static const std::vector<Rule>& rules() {
    static std::vector<Rule> v;
    if (v.empty()) for (auto& l : talkList("rules")) {
        if (l.compare(0, 2, "? ") == 0) { Rule r; auto w = split(l.substr(2), ' '); r.rank = atoi(w[0].c_str()); r.pat.assign(w.begin() + 1, w.end()); r.id = hashStr(l); v.push_back(r); }
        else if (!v.empty()) v.back().say.push_back(l);
    }
    return v;
}
static bool oneWord(const str& p, const str& w) {
    if (p[0] == '@') { static std::map<str, str> m; str& l = m[p]; if (l.empty()) l = "|" + joined(talkList("words " + p.substr(1))) + "|"; return has(l, ("|" + w + "|").c_str()); }
    if (p.find('/') == str::npos) return p == w;
    return has("/" + p + "/", ("/" + w + "/").c_str());
}
static bool matches(const Words& p, size_t i, const Words& w, size_t j, Match& m) {
    if (i == p.size()) return j == w.size();
    if (p[i] == "*" || p[i] == "+") {
        const size_t k = m.got.size();
        for (size_t e = j + (p[i] == "+"); e <= w.size(); e++) {
            m.got.resize(k); m.got.push_back(Words(w.begin() + j, w.begin() + e));
            if (matches(p, i + 1, w, e, m)) return true;
        }
        m.got.resize(k); return false;
    }
    if (j >= w.size() || !oneWord(p[i], w[j])) return false;
    const str was = m.alt; if (p[i][0] == '@' || p[i].find('/') != str::npos) m.alt = w[j];
    if (matches(p, i + 1, w, j + 1, m)) return true;
    m.alt = was; return false;
}
// The heaviest rule for any part of it. The whole line counts too: "my cat, he died"
static Match heaviest(const Said& s) {
    Match best; int most = 0;
    std::vector<Words> parts = s.part; if (parts.size() > 1) parts.push_back(s.all);
    for (auto& r : rules()) {
        if (r.rank <= most) continue;
        for (auto& w : parts) { Match m; if (matches(r.pat, 0, w, 0, m)) { m.r = &r; best = m; most = r.rank; break; } }
    }
    return best;
}
