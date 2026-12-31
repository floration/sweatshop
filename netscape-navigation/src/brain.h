// brain.h - everybody you can talk with, in the chat, in private messages and by mail. Part of desk.h.
//
//   eliza.h     listens: patterns, and your own words turned around
//   recall.h    knows: a library that is searched by tf-idf, and a graph of who has to do with what
//   persona.h   is somebody: one of twelve personalities, a life, and their own stories
//   here        holds it together: a small machine with states for every person you talk with, and what they remember about you
//
//   ST_NEW  hello  ->  ST_SMALL  small talk, they ask who you are  ->  ST_TOPIC  about something  <->  ST_STORY  they tell one, part by part
//   ST_JOKE they wait for your "why"    ST_KNOCK, ST_WHO  you tell one    ST_COLD  you were rude    ST_BYE
//
// A Talker answers one thing you say. It collects what could be said (a rule, a fact, a line from the library, something of their own, a
// question back), takes one of them by weight, and puts the manner of the person around it. No line comes twice while there is another one.
// All lines are in web\brain.txt, temper.txt, known.txt and stories.brain.txt; {gaps} are filled by Talker::gap().
#pragma once
#include "persona.h"
#include "eliza.h"
#include "recall.h"

enum TalkState { ST_NEW, ST_SMALL, ST_TOPIC, ST_STORY, ST_JOKE, ST_KNOCK, ST_WHO, ST_COLD, ST_BYE };
struct Chatter {                                           // a conversation that is going on
    TalkState state = ST_NEW, before = ST_SMALL; str expect;   // expect: what they have just asked you: name, home, pet...
    int turns = 0, sinceAsk = 9, tale = -1, step = 0; str punch, yours; int same = 0;
    int thing = -1, lastThing = -1;                        // what it is about, and what it was before: nodes of the graph
    std::map<u64, int> used; int tick = 0;                 // when they said which line
};
static std::map<str, Chatter> CHATTERS;
static std::deque<u64> g_heardLately;                      // what anybody has said to you: the next person says something else

static bool crisisLine(const str& s) { return has(s, "988"); }                          // the one thing nobody makes jokes about, and nobody misspells
static str inVoiceOf(const str& who, const str& s) { return crisisLine(s) || personaOf(who).corp() ? s : speakAs(who, s); }

struct Talker {
    const str who; const Persona& p; Folk& f; Chatter& c; const str topic;   // topic: what the room talks about
    Rng& g; Said s; Match m; bool leaves = false, mail = false; str thing, val;
    Talker(const str& w, const str& topic_, Rng& r, bool mail_ = false) : who(w), p(personaOf(w)), f(GS.folk[w]), c(CHATTERS[w]), topic(topic_), g(r), mail(mail_) {}

    // -------------------------------------------------------------- lines
    str you() const { auto it = f.you.find("name"); return it != f.you.end() ? it->second : GS.nick; }
    str tidy(const str& t) const { return p.corp() ? t : asChat(t); }
    bool fits(const str& t) const {                        // would this person say that
        const str l = " " + lower(t) + " ";
        if (!p.wed && (has(l, " my wife ") || has(l, " my husband "))) return false;
        if (p.age < 34 && (has(l, " my son ") || has(l, " my daughter ") || has(l, " my kids ") || has(l, " grandson ") || has(l, "for 20 years") || has(l, "for 30 years"))) return false;
        return !(p.child() && (has(l, " my boss ") || has(l, " at work ") || has(l, " beer ") || has(l, " my ex ")));
    }
    static bool heardLately(const str& t) { return std::find(g_heardLately.begin(), g_heardLately.end(), hashStr(t)) != g_heardLately.end(); }
    bool fresh(const str& t) const { return !c.used.count(hashStr(t)); }
    void spend(const str& t) { c.used[hashStr(t)] = ++c.tick; g_heardLately.push_back(hashStr(t)); if (g_heardLately.size() > 220) g_heardLately.pop_front(); }
    str takeFrom(const std::vector<str>& v) {              // one they have not said yet, or nothing
        std::vector<const str*> o; for (auto& t : v) if (fresh(t) && fits(t) && !heardLately(t)) o.push_back(&t);
        if (o.empty()) for (auto& t : v) if (fresh(t) && fits(t)) o.push_back(&t);
        if (o.empty()) return "";
        const str t = *o[g.i((int)o.size())]; spend(t); return t;
    }
    std::vector<str> aboutThe(int t) const {               // everything there is to say about a subject
        std::vector<str> v; for (auto& q : split(TOPICS[t].facts, '|')) if (!has(q, "{")) v.push_back(tidy(q));
        for (auto& k : talks(str("topic ") + TOPICS[t].name)) if (!k.v.empty() && k.v[0].kind == TK_SAY && !has(k.v[0].t, "{")) v.push_back(tidy(k.v[0].t));
        return v;
    }
    str factOf(int node) {
        if (node < 0) return "";
        const auto& n = graph().nodes[node]; std::vector<str> v;
        for (int e : n.edges) if (graph().edges[e].from == node) v.push_back(graph().edges[e].t);
        str t = takeFrom(v); if (t.empty()) { v.clear(); for (int e : n.edges) v.push_back(graph().edges[e].t); t = takeFrom(v); }
        if (t.empty() && n.topic >= 0) t = takeFrom(aboutThe(n.topic));
        return t.empty() || !fill(t) ? str() : t;
    }
    std::vector<str> memories() const {
        std::vector<str> v; const auto& y = f.you; auto add = [&](const char* k, const str& a, const str& b = "") { auto it = y.find(k); if (it != y.end() && k != c.expect) v.push_back(a + it->second + b); };
        add("name", "you are called "); add("home", "you live in "); { auto j = y.find("job"); add("job", j != y.end() && isIn(split(j->second + " ", ' ')[0], "at|in|for") ? "you work " : "your job is "); } add("pet", "you have a "); add("petname", "somebody at your place is called "); add("food", "you ate ");
        add("like", "you like "); add("hate", "you do not like "); add("color", "your color is "); add("fear", "you are afraid of "); add("told", "there was something with ");
        return v;
    }
    str nextOfTale() {                                     // a story comes in parts. The parts of one are between two ---
        std::vector<std::vector<str>> all; for (auto* l : { "tales", "tales young" }) { if (!strcmp(l, "tales young") && p.age > 21) continue; for (auto& t : talkList(l)) if (t == "---") all.push_back({}); else if (!all.empty()) all.back().push_back(t); }
        if (all.empty()) return "";
        if (c.tale < 0) { c.tale = (int)((p.seed + f.tales * 7) % all.size()); c.step = 0; f.tales++; }
        const auto& t = all[c.tale % all.size()];
        if (mail) { str o; for (size_t i = c.step; i < t.size(); i++) o += (o.empty() ? "" : ". ") + t[i]; c.tale = -1; if (c.state == ST_STORY) c.state = c.before; fill(o); return o; }   // a letter has room for all of it
        str o = t[std::min(c.step, (int)t.size() - 1)]; c.step++;
        if (c.step >= (int)t.size()) { c.tale = -1; if (c.state == ST_STORY) c.state = c.before; } else if (!mail) { if (c.state != ST_STORY) c.before = c.state; c.state = ST_STORY; }
        fill(o); return o;
    }
    str gap(const str& k) {
        if (isdigit((u8)k[0])) { const size_t i = (size_t)(k[0] - '1'); if (!m.r || i >= m.got.size() || m.got[i].empty() || m.got[i].size() > 9) return ""; return turned(m.got[i]); }
        if (k == "you") return you(); if (k == "alt") return m.alt; if (k == "val") return val; if (k == "thing") return thing.empty() ? s.word : thing;
        if (k == "word" || k == "w") return !val.empty() && k == "w" ? val : s.word;
        if (k == "it") { const str t = gap("thing"); return t.size() > 2 && t.back() == 's' && t[t.size() - 2] != 's' ? "them" : "it"; } if (k == "them") return "them";
        if (k == "parent") return m.alt; if (k == "name") return crisis_ ? you() : p.name.find('@') == str::npos ? p.name : p.first; if (k == "first") return p.first; if (k == "age") return num(p.age); if (k == "job") return p.job; if (k == "home") return p.home;
        if (k == "like") return lower(TOPICS[p.like].name); if (k == "hate") return p.hate; if (k == "pets") return p.pet; if (k == "petname") return p.petName; if (k == "pet2") return has(k, "2") && c.expect == "petname" && f.you.count("pet") ? f.you["pet"] : p.petKind;
        if (k == "food") return p.food; if (k == "color") return p.color; if (k == "fear") return p.fear; if (k == "friend") return p.friend_; if (k == "place") return asChat(pick(PLACES, g));
        if (k == "num") return num(3 + g.i(90)); if (k == "num2") return num(4 + g.i(9)); if (k == "day") return pick("monday|tuesday|wednesday|thursday|friday|saturday|sunday", g);
        if (k == "temp") return num((p.temper == "measurer" ? 33 : 19) + (int)(p.seed % 9)); if (k == "to") return val;
        if (k == "time" || k == "today") { SYSTEMTIME t; osTime(&t); static const char* const D[] = { "sunday", "monday", "tuesday", "wednesday", "thursday", "friday", "saturday" }; char b[8]; sprintf(b, "%d:%02d", t.wHour, t.wMinute); return k == "time" ? str(b) : str(D[t.wDayOfWeek % 7]); }
        if (k == "thing2") { const auto& T = TOPICS[g.i(NTOPIC)]; return pickC(T.things, g); }
        if (k == "topicfact") return takeFrom(aboutThe(p.like)); if (k == "own" || k == "ask") { str t = takeFrom(k == "own" ? p.own : p.ask); return t.empty() || !fill(t) ? str() : t; }
        if (k == "fact") return factOf(c.thing); if (k == "sum") return val; if (k == "chain") return val;
        if (k == "memory" || k == "memory1") { auto v = memories(); if (v.empty()) return ""; for (int i = (int)v.size() - 1; i > 0; i--) std::swap(v[i], v[g.i(i + 1)]); if (k == "memory1") return v[0]; v.resize(std::min<size_t>(3, v.size())); str o; for (size_t i = 0; i < v.size(); i++) o += (i ? i + 1 == v.size() ? " and " : ", " : "") + v[i]; return o; }
        if (k == "story") return nextOfTale();
        if (k == "joke") { const str t = takeFrom(talkList("joke")); const size_t b = t.find(" | "); if (b == str::npos) return ""; if (mail) return t.substr(0, b) + " " + t.substr(b + 3); c.punch = t.substr(b + 3); if (c.state != ST_JOKE) c.before = c.state; c.state = ST_JOKE; return t.substr(0, b); }
        return "";
    }
    bool crisis_ = false;
    bool fill(str& t) {                                    // false: something is missing, so this can not be said now
        for (size_t a = 0; (a = t.find('{', a)) != str::npos;) {
            const size_t e = t.find('}', a); if (e == str::npos) return true;
            const str k = t.substr(a + 1, e - a - 1);
            if (k.empty() || isupper((u8)k[0]) || k == "x" || k == "o") { a = e; continue; }   // these are for talkFill()
            const str v = gap(k); if (v.empty()) return false;
            t.replace(a, e - a + 1, v);
            if (isIn(k, "word|w|thing|val") && a > 1 && t.compare(a - 2, 2, "a ") == 0 && (a == 2 || t[a - 3] == ' ')) {   // a computers, a apple
                const bool many = v.size() > 3 && v.back() == 's' && !strchr("sui", v[v.size() - 2]);
                if (many) t.erase(a - 2, 2), a -= 2; else if (strchr("aeio", v[0])) t.insert(a - 1, "n"), a++;
            }
            a += v.size();
        }
        return true;
    }
    str one(const std::vector<str>& v) {                   // any line that can be said now, and best one nobody has said for a while
        std::vector<std::pair<double, const str*>> o;
        for (auto& t : v) {
            const u64 h = hashStr(t); double w = g.f(); if (auto it = c.used.find(h); it != c.used.end()) w += 10 + it->second;
            if (heardLately(t)) w += 5;
            o.push_back({ w, &t });
        }
        std::sort(o.begin(), o.end());
        for (auto& q : o) { str t = *q.second; if (!fill(t)) continue; spend(*q.second); return t; }
        return "";
    }
    str line(const str& list) { return one(talkList(list)); }
    bool styled = false;                                   // it is already in their manner, or not the time for manners
    str manner(const str& act) { styled = true; return line(p.temper + " " + act); }        // how this kind of person does it
    str nosy() { return g.ch(.5f) ? line("so") : manner("so"); }
    str mix(const str& act, const str& all, float own = .6f) { str t = g.ch(own) ? manner(act) : line(all); return t.empty() ? line(all) : t; }

    // -------------------------------------------------------------- what they learn about you
    str valueIn(const str& raw) const {                    // "it is a dog, a small one": dog
        const Said q = listen(raw); if (q.part.empty()) return "";
        Words w; for (auto& k : q.part) if (k.size() > w.size() || w.empty()) { w = k; break; }
        while (!w.empty() && isIn(w[0], "it|is|i|am|was|my|name|a|an|the|some|just|mostly|probably|maybe|well|oh|um|uh|hm|from|in|at|near|live|work|as|called|named|have|got|eat|ate|had|do|like|love|really|of|afraid|scared|yes|yeah|favorite|color|food|call|me|his|her|to|because|only|think|say|would|definitely|they|people")) w.erase(w.begin());
        for (size_t i = 1; i < w.size(); i++) if (isIn(w[i], "and|but|because|with|who|that|which|when|so|is|if|then|or")) { w.resize(i); break; }
        if (w.size() > 5) w.resize(5);
        while (!w.empty() && isIn(w.back(), "the|a|an|my|of|in|at|to|for")) w.pop_back();
        return turned(w);
    }
    str learn(const str& slot, const str& v) {
        if (v.empty()) return "";
        if (f.you.size() > 14 && !f.you.count(slot)) return ""; f.you[slot] = v.substr(0, 40); val = f.you[slot]; thing = val;
        c.expect.clear(); f.mood = std::min(6, f.mood + (g.ch(.5f) ? 1 : 0));
        if (slot == "like") return feeling(val, true);
        return line("got " + slot);
    }
    // -------------------------------------------------------------- what they think about something
    int nodeOf(const str& t) const { const auto v = graph().named(split(t, ' ')); return v.empty() ? -1 : v[0]; }
    int stance(const str& t) const {                       // 1 loves it, -1 hates it. Always the same answer from the same person
        const int n = nodeOf(t), top = n < 0 ? -1 : graph().nodes[n].topic;
        if (top == p.like && top >= 0) return 1; if ((top >= 0 && top == p.hated) || has(p.hate, t.c_str())) return -1;
        const int r = (int)(hashStr(p.name + (n < 0 ? t : graph().nodes[n].name)) % 10); return r < 3 ? 1 : r < 6 ? -1 : 0;
    }
    str opinion(const str& t) {
        thing = t; c.thing = nodeOf(t); const int k = stance(t);
        str o = line(k > 0 ? "opinion love" : k < 0 ? "opinion hate" : "opinion meh");
        if (g.ch(.45f)) if (const str q = factOf(c.thing); !q.empty()) o += ". " + q;
        return o;
    }
    str feeling(const str& t, bool good) {                 // you like it, or you do not
        thing = t; const int n = nodeOf(t); if (n >= 0) c.thing = n;
        const int k = stance(t) * (good ? 1 : -1); const str l = good ? "likes" : "hates"; const bool strong = n >= 0 && (graph().nodes[n].topic == p.like || graph().nodes[n].topic == p.hated);
        if (k && (strong || g.ch(.3f))) { f.mood += k; if (k > 0 && good && !strong) return line("likes"); return line(l + (k > 0 ? " same" : " fight")); }
        return line(l);
    }
    str about(const str& t) {
        thing = t; const int n = nodeOf(t);
        if (n >= 0) { c.lastThing = c.thing; c.thing = n; thing = graph().nodes[n].name; if (const str o = line("about"); !o.empty()) return o; }
        if (const str o = ofTheirOwn(split(t, ' ')); !o.empty()) return o;
        if (const str o = fromLibrary(split(t, ' '), .3f); !o.empty()) return o;
        return line("about0");
    }
    str fromLibrary(const Words& q, float least, float* score = nullptr) {
        Words w = q; if (topic.size()) for (auto& k : wordsOf(topic)) if (std::find(w.begin(), w.end(), k) != w.end()) w.push_back(k);
        int real = 0; for (auto& k : w) real += !isStop(k);
        std::vector<Library::Hit> v;                       // a line that was an answer to somebody else has to fit much better than a fact
        for (auto& h : library().find(w, p.like, .06f)) { const auto& d = library().docs[h.doc]; if (h.score < (d.answer ? std::max(.52f, least) : least) || (d.answer && real < 2) || !fresh(d.t) || heardLately(d.t) || !fits(d.t)) continue; v.push_back(h); if (v.size() > 3) break; }
        while (v.size() > 1 && v.back().score < v[0].score * .8f) v.pop_back();
        if (v.empty()) return "";
        const auto& h = v[g.i((int)v.size())]; const str t = library().docs[h.doc].t; if (score) *score = h.score; else spend(t);
        return p.corp() ? asLetter(t) : t;
    }
    str ofTheirOwn(const Words& q) {                       // something from their life or their page that has to do with it
        std::set<str> k; for (auto& w : q) if (!isStop(w)) k.insert(stemOf(w));
        std::vector<str> v; for (auto& t : p.own) for (auto& w : wordsOf(t)) if (!isStop(w) && k.count(stemOf(w))) { v.push_back(t); break; }
        str t = takeFrom(v); return t.empty() || !fill(t) ? str() : t;
    }

    // -------------------------------------------------------------- what a rule asks for
    str act(const str& a) {
        const size_t sp = a.find(' '); const str k = a.substr(0, sp), arg = sp == str::npos ? str() : a.substr(sp + 1); const Words last = m.got.empty() ? Words() : m.got.back();
        const str cap = last.size() > 7 ? str() : turned(last), noun = [&] { Words w = last; while (w.size() > 1 && isIn(w[0], "a|an|the|some|my|your")) w.erase(w.begin()); return w.size() > 5 ? str() : turned(w); }();
        if (k == "self") return self(arg);
        if (k == "how") return manner("how"); if (k == "topic") return topic.empty() ? mix("lost0", "turnto") : line("react topic");
        if (k == "insult") { f.mood -= 2; return manner("hurt"); } if (k == "praise") { f.mood = std::min(6, f.mood + 1); return manner("nice"); }
        if (k == "sorry") { f.mood = std::max(f.mood, 0); if (c.state == ST_COLD) c.state = ST_SMALL; return manner("sorry"); }
        if (k == "joke") return line("jokeask"); if (k == "story") return line("storyintro");
        if (k == "knock") { c.before = c.state == ST_NEW ? ST_SMALL : c.state; c.state = ST_KNOCK; return line("knockwho"); }
        if (k == "myname") return line("myname"); if (k == "remember") return memories().empty() ? line("remember0") : line("remember");
        if (k == "time" || k == "day" || k == "whyany" || k == "grief" || k == "sad" || k == "glad" || k == "parent" || k == "need" || k == "cannot" || k == "saw") { styled = k == "grief" || k == "sad"; return line(k); }
        if (k == "doyou") { if (const str t = ofTheirOwn(last); !t.empty()) return t; return line("doyou"); }
        if (k == "mine") { val = m.alt; return line("mine"); }
        if (k == "learn") return cap.empty() && arg != "pet" ? str() : learn(arg, arg == "pet" ? m.alt : arg == "job" && m.alt != "as" ? m.alt + " the " + valueIn(joined(last)) : valueIn(joined(last)));
        if (k == "likes" || k == "hates") { if (noun.empty() || isIn(noun, "it|that|this|them|to")) return ""; f.you[k == "likes" ? "like" : "hate"] = noun; return feeling(noun, k == "likes"); }
        if (k == "opinion") return noun.empty() ? str() : isIn(noun, "it|that|this") && c.thing >= 0 ? opinion(graph().nodes[c.thing].name) : opinion(noun);
        if (k == "about") { if (noun.empty()) return ""; if (isIn(noun, "it|that|this|them|him|her|he|she") && c.thing >= 0) return about(graph().nodes[c.thing].name); return about(noun); }
        if (k == "why") {
            for (auto& l : talkList("reasons")) { const size_t b = l.find(" | "); if (b == str::npos) continue; bool all = true; for (auto& w : split(l.substr(0, b), ' ')) all &= std::find(s.all.begin(), s.all.end(), w) != s.all.end(); if (all && fresh(l)) { spend(l); return "because " + l.substr(b + 3); } }
            const auto v = graph().named(s.all); if (!v.empty()) { c.thing = v[0]; if (const str t = line("whyfact"); !t.empty()) return t; }
            return line("whyany");
        }
        if (k == "where" || k == "maker" || k == "cost") {
            const auto v = graph().named(last); thing = v.empty() ? noun : graph().nodes[v[0]].name; if (thing.empty()) return "";
            static const char* const REL[3] = { "lives in|live at|lives at|is in|is at|is under|is over|is behind|is next to|is where|are under|is still in|is still on|are in", "made by|made|invented by|taught", "cost|costs|owes|takes" };
            if (!v.empty()) { c.thing = v[0]; for (int e : graph().nodes[v[0]].edges) { const auto& E = graph().edges[e]; if (E.from != v[0]) continue; for (auto& r : split(REL[k == "where" ? 0 : k == "maker" ? 1 : 2], '|')) if (has(" " + E.t + " ", (" " + r + " ").c_str())) { str t = E.t; if (fill(t)) return t; } } }
            if (const str t = ofTheirOwn(last); !t.empty()) return t;
            return line(k + "0");
        }
        if (k == "connect") {
            const auto v = graph().named(s.all); if (v.size() < 2) return line("connect0");
            const auto w = graph().way(v[0], v[1], p.seed % 7); if (w.empty() || w.size() > 5) return line("connect0");
            val.clear(); for (auto& t : w) val += (val.empty() ? "" : ". ") + t; if (!fill(val)) return line("connect0"); c.thing = v[1]; return line("connect");
        }
        return "";
    }
    str self(const str& k) {
        if (k == "age" || k == "home" || k == "wed") if (p.child()) return line("self " + k + "young");
        if (k == "asl" && p.child()) return line("self ageyoung"); if (k == "wed") return line(p.wed ? "self wed1" : "self wed0");
        if (k == "bot" && p.name == "starla97") return p.own[0]; if (k == "page" && who.find('@') != str::npos) return "you were on it. " + who.substr(who.find('@') + 1);
        return line("self " + k);
    }
    bool sums() {                                          // 7 x 8, 12+30
        const str& t = s.low; for (size_t i = 0; i < t.size(); i++) {
            if (!isdigit((u8)t[i]) || (i && isalnum((u8)t[i - 1]))) continue;
            char* e; const double a = strtod(t.c_str() + i, &e); while (*e == ' ') e++; const char o = *e; if (!strchr("+-*x/", o) || !o) continue;
            const char* q = e + 1; while (*q == ' ') q++; if (!isdigit((u8)*q)) continue; const double b = strtod(q, nullptr);
            double r = o == '+' ? a + b : o == '-' ? a - b : o == '/' ? b ? a / b : 0 : a * b; if (o == '/' && !b) { val = "a hole. do not go near it"; return true; }
            if (p.temper == "liar" || p.temper == "hyper") r += 1 + g.i(3);   // very sure of it
            char z[40]; sprintf(z, "%.6g", r); val = z; return true;
        }
        return false;
    }

    // -------------------------------------------------------------- one answer
    str answerTo(int& rank) {                              // rank: how sure they are that this is what you wanted
        rank = 0; m = heaviest(s);
        if (sums()) { rank = 12; return line("sum"); }
        auto useRule = [&]() -> str {
            const Rule& r = *m.r; if (r.say.empty()) return ""; if (r.say[0][0] == '=') return act(r.say[0].substr(1));
            return one(r.say);
        };
        if (m.r && m.r->rank >= 9) if (const str t = useRule(); !t.empty()) { rank = m.r->rank; return t; }
        // several things could be said now
        struct May { float w; int kind; }; std::vector<May> may; const auto things = graph().named(s.all);
        if (m.r) may.push_back({ m.r->rank * .55f, 0 });
        if (!things.empty()) may.push_back({ graph().nodes[things[0]].topic == p.like ? 6.f : 3.4f, 1 });
        float score = 0; const str lib = fromLibrary(s.all, .3f, &score); if (!lib.empty()) may.push_back({ score * 9, 2 });
        const str own = ofTheirOwn(s.all); if (!own.empty()) may.push_back({ who.find('@') != str::npos || p.ask.size() ? 9.f : 3.6f, 3 });   // people from your inbox have something to say
        if (!s.word.empty()) may.push_back({ s.asks ? 1.2f : 2.4f, 4 }); may.push_back({ s.word.empty() ? 2.6f : .7f, 5 });
        while (!may.empty()) {
            float sum = 0; for (auto& k : may) sum += k.w; float at = g.f() * sum; size_t i = 0; while (i + 1 < may.size() && (at -= may[i].w) > 0) i++;
            const int kind = may[i].kind; may.erase(may.begin() + i); str t;
            if (kind == 0) { t = useRule(); rank = m.r->rank; }
            else if (kind == 1) { const int n = things[g.i((int)things.size())]; if (c.thing >= 0 && c.thing != n && g.ch(.25f)) { const auto w = graph().way(c.thing, n, p.seed % 5); if (w.size() > 1 && w.size() < 4) { val.clear(); for (auto& q : w) val += (val.empty() ? "" : ". ") + q; if (fill(val)) t = line("connect"); } } c.lastThing = c.thing; c.thing = n; thing = graph().nodes[n].name; if (t.empty()) t = factOf(n); rank = 5; }
            else if (kind == 2) { t = lib; spend(lib); rank = 5; } else if (kind == 3) { t = own; rank = 5; }
            else if (kind == 4) { t = mix("lost", "react word", .8f); if (nodeOf(s.word) >= 0) f.you["told"] = s.word; rank = 2; } else { t = mix("lost0", "react any", .85f); rank = 1; }
            if (!t.empty()) return t;
        }
        return "hm";
    }
    str mannered(str t, int rank) {                        // the way they talk, around what they say
        if (styled || rank < 3 || p.corp() || t.size() > 150) return t;
        const float k = p.temper == "dry" || p.temper == "shy" ? .22f : .34f;
        if (g.ch(k)) { const str o = manner("open"); if (!o.empty() && !has(t, o.c_str())) t = o + (has(o, "?") || has(o, "!") || o.size() > 24 ? " " : o.size() > 4 && o.compare(o.size() - 4, 4, " but") == 0 ? " " : ", ") + t; }
        else if (g.ch(k)) { const str o = manner("close"); if (!o.empty()) t += (strchr(".!?", t.back()) ? " " : ". ") + o; }
        return t;
    }
    str askBack() {                                        // they want to know something, or change the subject
        c.expect.clear();
        static const char* const SLOTS[] = { "name", "pet", "petname", "food", "job", "home", "color", "fear", "like", "sleep" };
        std::vector<str> o; for (auto* k : SLOTS) if (!f.you.count(k) && (strcmp(k, "petname") || f.you.count("pet")) && (strcmp(k, "home") || !p.child())) o.push_back(k);
        const float r = g.f(); str t;
        if (c.state == ST_TOPIC && r < .1f && c.turns > 6) return line("storyintro");
        if (c.state == ST_TOPIC && r < .34f) return line("turnto");
        if (r < .5f && !memories().empty()) if (t = line("recall"); !t.empty() && c.turns > 3) return t;
        if (!p.ask.empty() && g.ch(.4f)) if (t = line("askown"); !t.empty()) { c.sinceAsk = 0; return t; }
        if (!o.empty() && (c.state != ST_TOPIC || r < .75f)) { const str k = o[g.i(std::min(4, (int)o.size()))]; c.expect = k; t = line("want " + k); if (!t.empty()) { c.sinceAsk = 0; return t; } c.expect.clear(); }
        c.sinceAsk = 0; return nosy();
    }
    // Is that really the answer to what they have asked? "i saw a goose" is not a name
    bool answersIt(const str& slot, const str& kind) const {
        if (s.all.empty() || s.asks || isIn(kind, "bye|link|swear|laugh|thanks|hello|yes")) return false;
        if (isIn(s.all[0], "wow|cool|nice|really|huh|hm|hmm|oh|well|and|so|but|then|whatever|interesting|true|go")) return false;
        const int rank = m.r ? m.r->rank : 0; const size_t n = s.all.size();
        if (slot == "food" && n < 9 && (s.low.find("ate ") != str::npos || s.low.find("had ") != str::npos)) return true;
        if (slot == "fear" && n < 7 && rank < 7) return true;
        if (n > 1 && isIn(s.all[0], "it|a|an|just|mostly|his|her|only")) return n < 8 && rank < 7;
        return n < 4 && rank < 7;
    }
    std::vector<str> talkFilled(std::vector<str> v) { TalkWords k; k.x = topic; k.w = s.word; for (auto& t : v) { if (has(t, "{x}") && topic.empty()) t = swapAll(t, "{x}", lower(TOPICS[p.like].name)); t = talkFill(t, g, k); } return v; }

    // Everything one person says to what you have just said: one or two lines
    std::vector<str> answer(const str& said) {
        s = listen(said); m = heaviest(s); for (auto& w : s.all) if (w.size() > 2 && !isStop(w) && !isIn(w, "love|like|hate|want|need") && nodeOf(w) >= 0) { s.word = w; break; }   // "my toaster is broken": toaster
        const Remark h = hear(said); std::vector<str> o; auto done = [&] { c.yours = s.low; return talkFilled(o); };
        c.turns++; c.sinceAsk++; f.met++; const TalkState was = c.state;
        if (m.r && m.r->say[0] == "=crisis") { crisis_ = true; c = Chatter(); o.push_back(line("crisis")); return done(); }
        if (m.r && m.r->say[0] == "=dirty") { f.mood--; c.state = ST_SMALL; o.push_back(line("dirty")); return done(); }
        if (f.mood <= -4 && !(m.r && m.r->say[0] == "=sorry")) { c.state = ST_COLD; if (!g.ch(.4f) || was != ST_COLD) o.push_back(manner("cold")); leaves = true; f.mood++; return done(); }
        // they are in the middle of something
        if (was == ST_KNOCK) { val = valueIn(said); if (val.empty()) val = s.low; c.state = ST_WHO; o.push_back(line("knockwhat")); return done(); }
        if (was == ST_WHO) { c.state = c.before; o.push_back(line("knocklaugh")); return done(); }
        if (was == ST_JOKE) { c.state = c.before == ST_NEW ? ST_SMALL : c.before; o.push_back(c.punch); if (g.ch(.35f)) o.push_back(line("jokelaugh")); return done(); }
        if (was == ST_STORY && h.kind != "bye") {
            const bool goOn = !s.all.empty() && s.all.size() < 5 && isIn(s.all[0], "and|then|go|what|really|why|who|ok|wow|continue|so|no|yes|oh|how") && !(m.r && m.r->rank >= 12);
            const bool else_ = !goOn && (s.asks || (m.r && m.r->rank >= 9) || s.all.size() > 2);   // you talk about something else: they listen
            if (!else_ || g.ch(.1f)) { str t = else_ ? line("storywait") : nextOfTale(); o.push_back(t); if (c.state != ST_STORY && g.ch(.4f)) o.push_back(line("storyend")); return done(); }
            c.state = c.before; c.tale = -1; if (g.ch(.3f)) o.push_back(line("storydrop"));
        }
        if (s.low == c.yours && s.low.size() > 3) { if (++c.same > 2) f.mood--; o.push_back(line("react same")); return done(); } c.same = 0;
        // did you answer their question
        const str asked = c.expect; const bool sure = m.r && m.r->rank >= 10; c.expect.clear();
        const bool petNamed = f.you.count("pet") && !f.you.count("petname") && s.all.size() > 3 && isIn(s.all[0], "his|her|its|their|the") && s.all[1] == "name";   // you have told them about it a moment ago
        if ((asked == "petname" || petNamed) && !s.asks && s.all.size() < 8 && (s.low.find("name is ") != str::npos || s.low.find("called ") != str::npos)) { const size_t a = s.low.find("name is "); if (const str t = learn("petname", valueIn(s.low.substr(a == str::npos ? s.low.find("called ") + 7 : a + 8))); !t.empty()) { o.push_back(t); return done(); } }   // slot is always the name of the animal here
        if (!asked.empty() && !sure && answersIt(asked, h.kind)) {
            if (isIn(h.kind, "no") || (!s.all.empty() && isIn(s.all[0], "no|none|nothing|nobody|not"))) { o.push_back(line(asked == "pet" ? "no pet" : "noanswer")); return done(); }
            const str v = valueIn(said);
            if (v.empty()) { o.push_back(line("noanswer")); return done(); }
            else if (const str t = learn(asked, v); !t.empty()) { o.push_back(mannered(t, 5)); c.state = f.you.size() > 2 ? ST_TOPIC : ST_SMALL; if (g.ch(.3f)) o.push_back(nosy()); return done(); }
        }
        styled = false;
        // what everybody says to each other
        if (h.kind == "bye") { o.push_back(manner("bye")); c.state = ST_BYE; leaves = true; return done(); }
        if (h.kind == "hello" && !sure) {
            const bool first = c.turns < 2; o.push_back(manner(f.met > 1 && first ? "again" : "hello")); if (c.state == ST_NEW || c.state == ST_BYE) c.state = ST_SMALL;
            if (f.met > 3 && first && !memories().empty() && g.ch(.6f)) o.push_back(line("recall")); else if (g.ch(.55f)) { c.sinceAsk = 0; o.push_back(askBack()); }
            return done();
        }
        if (c.state == ST_NEW || c.state == ST_BYE) c.state = ST_SMALL;
        static const std::map<str, const char*> PLAIN = { { "laugh", "laugh" }, { "thanks", "nice" }, { "yes", "yes" }, { "no", "no" } };
        int rank = 9; str t;
        if (auto it = PLAIN.find(h.kind); it != PLAIN.end() && !sure) t = manner(h.kind == "thanks" && g.ch(.5f) ? "yes" : it->second);
        else if (h.kind == "swear" && !sure) { f.mood--; t = line("react swear"); } else if (h.kind == "link") t = line("react link"); else if (h.kind == "love" && !sure) t = line(p.child() ? "dirty" : "react love"); else if (h.kind == "caps" && !sure && g.ch(.5f)) t = line("react caps");
        if (t.empty()) { t = answerTo(rank); t = mannered(t, rank); if (!graph().named(s.all).empty() || c.turns > 6) if (c.state == ST_SMALL) c.state = ST_TOPIC; }
        o.push_back(t);
        // and now they want something from you
        const bool busy = c.state == ST_STORY || c.state == ST_JOKE || c.state == ST_KNOCK || has(o.back(), "?");
        if (!busy && c.sinceAsk > 1 && g.ch(rank < 3 ? .6f : .42f)) { const str q = askBack(); if (!q.empty()) o.push_back(q); }
        return done();
    }
    // They speak to you first, or go on because you say nothing
    str begin(bool again) {
        if (c.state == ST_STORY) return talkFilled({ nextOfTale() })[0];
        if (c.state == ST_JOKE) { c.state = ST_SMALL; return c.punch; }
        str t; if (again) t = line("idle"); else if (g.ch(.35f)) t = line("turnto"); else if (c.state == ST_NEW) c.state = ST_SMALL;
        if (t.empty()) t = askBack(); return talkFilled({ t })[0];
    }
    str sayHello() { c.state = ST_SMALL; return talkFilled({ manner(f.met > 2 ? "again" : "hello") })[0]; }
};
