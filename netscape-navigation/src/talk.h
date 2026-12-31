// talk.h - how people talk with each other: the conversations from web\threads.txt, web\forum.txt and web\chat.txt, and what
// somebody answers when you say something. The forum (forum.h) and the chat (chat.h) are made of this. Part of site.h.
//
//   %%% section                  one of these, see below
//   a: text                      somebody says something. a to h, p, q, r are people, op opened the thread, mod is a moderator.
//                                The same letter is the same person until the conversation is over
//   b >a: text                   the same, as an answer to the last thing a said (the forum shows it as a quote)
//   b >a "some words": text      an answer to just these words, from anything a has said before. They have to be in there exactly like that
//   ^ text                       a small note of the forum under the post above
//   * text                       something the forum or the chat itself says. "* LOCKED by ..." closes a thread
//   - a | text                   a leaves the room       + a      a comes back
//   ---                          the next conversation, in a room with its name behind it. Under "title" it is the place where
//                                the thread wanders off: there it gets something from "topic"
//
//   thread title | board         a whole thread. The first one is number 0; new ones go to the end
//   title text | 45              a thread about any subject, for boards 4 and 5. With a 0 it is for every board but the one for selling
//   story text                   more for the thread or title with this text (web\stories.txt). The first line is the rest of what op says in the
//                                first post; the others are a side discussion, only for titles, by people who are not in there yet: e to h
//   topic Name                   what people who care about it argue about, for each subject of words.h
//   endings                      how a thread stops
//   room #name, room *           what is talked about in one room, or in all of them
//   the rest                     plain lists, one answer in each line
//
//   {a} the name of a, {t} the things it is about, {T} the subject, {title}, {x} what the room talks about, {o} what it talked about
//   before, {w} a word you just used, {R} who has just answered you, and what fillIn() knows: {ME} {U} {P} {A} {S}
#pragma once

struct TalkSection { str head; std::vector<str> lines; };
static const std::vector<TalkSection>& talkSections() {
    static std::vector<TalkSection> v;
    if (!v.empty()) return v;
    bool in = false;
    for (auto& l : split(webText(), '\n')) {
        if (l.compare(0, 4, "%%% ") == 0) { v.push_back({ trim(l.substr(4)), {} }); in = true; continue; }
        if (l.compare(0, 4, "=== ") == 0 || l.compare(0, 4, "~~~ ") == 0 || l.compare(0, 4, "@@@ ") == 0) in = false;
        if (in && !trim(l).empty()) v.back().lines.push_back(trim(l));
    }
    return v;
}
static const std::vector<str>& talkList(const str& head) {
    static const std::vector<str> none;
    static std::map<str, const std::vector<str>*> m;
    if (m.empty()) for (auto& s : talkSections()) m[s.head] = &s.lines;
    auto it = m.find(head);
    return it == m.end() ? none : *it->second;
}
static str talkPick(const str& head, Rng& g) { const auto& v = talkList(head); return v.empty() ? str() : v[g.i((int)v.size())]; }

enum TalkKind { TK_SAY, TK_NOTE, TK_BAR, TK_LEAVE, TK_COME };
struct TalkLine { TalkKind kind; str who, to, t, part; };  // to: the one who is answered, if that has to be shown. part: the words that are quoted
struct Talk { str name; std::vector<TalkLine> v; };
static TalkLine talkLine(const str& l) {
    const str rest = l.size() > 2 ? l.substr(2) : str();
    if (l.compare(0, 2, "^ ") == 0) return { TK_NOTE, "", "", rest };
    if (l.compare(0, 2, "* ") == 0) return { TK_BAR, "", "", rest };
    if (l.compare(0, 2, "+ ") == 0) return { TK_COME, trim(rest), "", "" };
    if (l.compare(0, 2, "- ") == 0) { const size_t b = rest.find(" | "); return { TK_LEAVE, trim(rest.substr(0, b)), "", b == str::npos ? str("has left the room") : trim(rest.substr(b + 3)) }; }
    const size_t from = l.find(" >"), open = from < 5 ? l.find(' ', from + 2) : str::npos;
    if (open != str::npos && l.compare(open, 2, " \"") == 0) if (const size_t end = l.find("\": ", open + 2); end != str::npos)
        return { TK_SAY, trim(l.substr(0, from)), l.substr(from + 2, open - from - 2), trim(l.substr(end + 3)), l.substr(open + 2, end - open - 2) };
    const size_t c = l.find(": "), q = l.substr(0, c).find(" >");
    if (c == str::npos) return { TK_BAR, "", "", l };
    return { TK_SAY, trim(l.substr(0, std::min(c, q))), q == str::npos ? str() : l.substr(q + 2, c - q - 2), trim(l.substr(c + 2)) };
}
static std::vector<Talk> talksIn(const std::vector<str>& lines) {
    std::vector<Talk> v;
    for (auto& l : lines) {
        if (l.compare(0, 3, "---") == 0) { v.push_back({ trim(l.substr(3)), {} }); continue; }
        if (v.empty()) v.push_back({});
        v.back().v.push_back(talkLine(l));
    }
    return v;
}
static const std::vector<Talk>& talks(const str& head) {
    static std::map<str, std::vector<Talk>> m;
    auto it = m.find(head);
    return it != m.end() ? it->second : m[head] = talksIn(talkList(head));
}

// An address, and what it really is about
static void linkAndSubject(Rng& g, str& u, str& subject) {
    for (int i = 0; i < 20; i++) { u = randUrl(g); if (!specialAt(siteOf(u).root)) break; }
    const Site s = siteOf(u);
    subject = lower(s.T().name);
    if (s.web && s.web->blog() && g.ch(.6f)) u = s.root + "/log/" + num(1 + g.i((int)s.web->posts.size()));
}
// The words that only a conversation knows, then all the others
struct TalkWords { str x, o, w, r, title; };
static str talkFill(str s, Rng& g, const TalkWords& k) {
    if (has(s, "{U}")) { str u, subject; linkAndSubject(g, u, subject); s = swapAll(swapAll(s, "{U}", u), "{T}", subject); }
    s = swapAll(swapAll(swapAll(s, "{x}", k.x), "{o}", k.o), "{title}", k.title);
    s = swapAll(swapAll(s, "{w}", k.w), "{R}", k.r);
    return fillIn(s, g);
}

// ------------------------------------------------------------------ what you say, and what they make of it
static std::vector<str> wordsOf(const str& s) { std::vector<str> v(1); for (char c : lower(s)) if (isalnum((u8)c) || c == '\'') v.back() += c; else if (!v.back().empty()) v.push_back(""); if (v.back().empty()) v.pop_back(); return v; }
static bool isIn(const str& w, const char* list) { return has(str("|") + list + "|", ("|" + w + "|").c_str()); }
static bool anyIn(const std::vector<str>& v, const char* list) { for (auto& w : v) if (isIn(w, list)) return true; return false; }
// The word somebody would pick up: a long one, best with "the" or "my" in front of it
static str wordFrom(const str& said, const char* after = nullptr) {
    static const char* const DULL = "about|after|again|also|always|and|any|anybody|anyone|are|because|been|before|being|but|can|cant|can't|could|did|didn't|does|doesn't|doing|don't|dont|even|ever|every|everybody|everyone|everything|from|gets|getting|give|going|gonna|good|great|had|hate|have|haven't|here|how|into|isn't|it's|its|just|know|least|like|liked|likes|little|look|looks|love|loves|made|make|makes|many|maybe|mean|more|most|much|must|need|never|nice|nobody|nothing|now|often|only|other|over|people|please|pretty|probably|quite|really|right|said|same|saw|says|seen|she|should|some|somebody|someone|something|sometimes|still|such|take|than|that|that's|thats|the|their|them|then|there|there's|these|they|they're|thing|things|think|this|those|though|today|tomorrow|too|very|want|wants|was|wasn't|well|went|were|what|what's|whats|when|where|which|while|who|why|will|with|without|won't|would|yeah|yes|yesterday|yet|you|you're|your|youre|i'm|i've|having|yours|mine|guys|hello|thanks|same|problem|actually|interesting|believe|feel|feels|told|tell|works|work|used|using|found|find|smell|smells|strange|weird|big|small|old|new|bad|best|worst|huge|tiny|funny|cool|awesome|stupid|crazy|lot|whole|first|last|next|making|making|once|twice|never|ever";
    const auto v = wordsOf(said);
    str best; int most = 0; bool open = !after;
    for (size_t i = 0; i < v.size(); i++) {
        if (!open) { open = isIn(v[i], after); continue; }
        if (v[i].size() < 3 || v[i].size() > 18 || isIn(v[i], DULL) || isdigit((u8)v[i][0])) continue;
        const bool named = i && isIn(v[i - 1], "the|my|your|his|her|our|this|that|some|of|with"), isNew = i && isIn(v[i - 1], "a|an");
        const int n = std::min(8, (int)v[i].size()) + (isNew ? 8 : named ? 5 : 0) - (v[i].size() > 4 && v[i].compare(v[i].size() - 3, 3, "ing") == 0 ? 3 : 0);
        if (n > most) { most = n; best = v[i]; }
    }
    return best;
}
struct Remark { str kind, w; };                            // the list "react kind" has the answers, w is the word they are about
static Remark hear(const str& said) {
    const auto v = wordsOf(said);
    const str low = lower(said), all = " " + [&] { str s; for (auto& w : v) s += w + " "; return s; }();
    const str w = wordFrom(said);
    int caps = 0, small_ = 0; for (char c : said) { caps += c >= 'A' && c <= 'Z'; small_ += c >= 'a' && c <= 'z'; }
    const bool brief = v.size() <= 4, asks = has(said, "?");
    auto phrase = [&](const char* list) { for (auto& p : split(list, '|')) if (has(all, (" " + p + " ").c_str())) return true; return false; };
    if (has(low, "www.") || has(low, "http")) return { "link", w };
    if (anyIn(v, "fuck|fucking|shit|damn|crap|asshole|bitch")) return { "swear", w };
    if (phrase("how are you|how is it going|how's it going|hows it going|what's up|whats up|how are you all|how is everybody|how do you do")) return { "howareyou", w };
    if (brief && phrase("bye|goodbye|good bye|cya|gtg|ttyl|good night|goodnight|see you|see ya|i have to go|have to go|farewell|later")) return { "bye", w };
    if (phrase("bye|goodbye|gtg|ttyl|good night|i have to go|i'm off|im off|i am leaving")) return { "bye", w };
    if (!v.empty() && isIn(v[0], "hi|hello|hey|yo|sup|hiya|howdy|hallo|greetings|servus") && v.size() <= 5 && !asks) return { "hello", w };
    if (phrase("good evening|good morning|good day") && v.size() <= 5) return { "hello", w };
    if (anyIn(v, "gary")) return { "gary", w };
    if (phrase("a bot|bots|robots|are you real|you real|an ai|chatbot|fake people|npc|npcs")) return { "bot", w };
    if (anyIn(v, "thanks|thx|ty") || phrase("thank you")) return { "thanks", w };
    if (brief && (anyIn(v, "lol|haha|hahaha|rofl|lmao|hehe|xd|omg") || has(low, ":)") || has(low, ":d"))) return { "laugh", w };
    if (anyIn(v, "marry|kiss|girlfriend|boyfriend") || phrase("i love you|love you")) return { "love", w };
    if (v.size() <= 2 && !asks && anyIn(v, "yes|yeah|yep|yup|sure|ok|okay|true|agreed|exactly")) return { "yes", w };
    if (v.size() <= 2 && !asks && anyIn(v, "no|nope|nah|never|wrong")) return { "no", w };
    if (caps > 6 && caps > small_ * 3) return { "caps", w };
    if (anyIn(v, "shareware|minefinder|solitaire|pinball|hateris|hoover|videogame") || phrase("level 1|level 2|a game|the game|computer game")) return { "game", w };
    const bool starts = !v.empty() && isIn(v[0], "why|who|when|where|what|which|how|is|are|do|does|did|can|could|should|would|will|has|have|am|was|were");
    if (phrase("talking about|what is the topic|what's the topic|whats the topic|what is going on|what's going on|whats going on")) return { "topic", w };
    if (asks || (starts && v.size() > 2)) {
        if (!v.empty() && isIn(v[0], "why|who|when|where")) return { v[0], w };
        return { w.empty() ? "question" : "wordq", w };
    }
    if (phrase("i hate|i can't stand|i cant stand|i don't like|i dont like|i do not like")) { const str h = wordFrom(said, "hate|stand|like"); return { h.empty() ? "any" : "hates", h }; }
    if (phrase("i like|i love|i really like|i really love|i enjoy|i adore")) { const str h = wordFrom(said, "like|love|enjoy|adore"); return { h.empty() ? "any" : "likes", h }; }
    if (v.size() < 2 && w.empty()) return { "short", w };
    return { w.empty() ? "any" : "word", w };
}
// One answer to that. A question may get the plain answer, and an observation may be just interesting
static str react(const Remark& h, Rng& g, TalkWords k, const std::vector<str>& not_ = {}) {
    k.w = h.w;
    str t;
    for (int i = 0; i < 12; i++) {
        str kind = h.kind;
        if (kind == "wordq" && g.ch(.4f)) kind = "question";
        else if (kind == "word" && g.ch(.3f)) kind = "any";
        if ((kind == "any" || kind == "word") && !k.x.empty() && g.ch(.15f)) kind = "talk";
        t = talkPick("react " + kind, g);
        if (std::find(not_.begin(), not_.end(), t) == not_.end()) break;
    }
    return talkFill(t, g, k);
}
