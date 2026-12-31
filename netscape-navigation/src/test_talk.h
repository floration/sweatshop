// test_talk.h - does the forum stay on its subject, and do the chat rooms make sense. Part of test.h.
// What they said is written to test_results\talk_forum.txt and test_results\talk_chat.txt, to be read by a person.
#pragma once

static void talkTexts() {                                  // web\threads.txt, forum.txt, chat.txt: everything is there and spelled right
    static const char* const LISTS[] = { "side", "greet", "greetback", "leaving", "farewell", "me enter", "me again", "me left", "nudge", "im hello", "im after", "im end", "forum hello", "forum question", "forum word", "forum any", "forum second", "forum mod" };
    static const char* const KINDS[] = { "hello", "bye", "thanks", "laugh", "question", "topic", "wordq", "why", "who", "when", "where", "howareyou", "likes", "hates", "word", "any", "talk", "short", "yes", "no", "bot", "swear", "caps", "same", "gary", "love", "link", "game", "second" };
    for (auto* l : LISTS) check(talkList(l).size() >= 2, str("a list called ") + l);
    for (auto* k : KINDS) check(talkList(str("react ") + k).size() >= 2, str("answers to ") + k);
    std::map<str, int> heads;
    for (auto& s : talkSections()) check(!heads[s.head]++, "twice: %%% " + s.head);
    auto people = [](const Talk& t, const str& where, const char* roles) {
        std::vector<str> spoke; std::map<str, str> all;
        for (auto& l : t.v) {
            if (l.kind != TK_SAY) continue;
            check(l.part.empty() || has(all[l.to], l.part.c_str()), where + ": " + l.to + " never said: " + l.part); all[l.who] += l.t + "\n";
            check(isIn(l.who, roles), where + ": who is " + l.who + " in: " + l.t);
            check(!l.t.empty(), where + ": nothing said");
            if (!l.to.empty()) check(l.to != l.who && std::find(spoke.begin(), spoke.end(), l.to) != spoke.end(), where + ": answers " + l.to + ", who has said nothing: " + l.t);
            spoke.push_back(l.who);
        }
    };
    const char* const FORUM = "op|mod|a|b|c|d|e|f|g|h", *CHAT = "a|b|c|d";
    for (auto& w : wholeThreads()) {
        check(w.board >= 0, "a board for " + w.title); check(w.talk.v.size() >= 9 && w.talk.v[0].who == "op", "a real discussion: " + w.title);
        people(w.talk, w.title, FORUM);
    }
    for (auto& s : talkSections()) if (s.head.compare(0, 6, "story ") == 0) {
        bool there = false; const str k = s.head.substr(6); for (auto& o : talkSections()) there |= o.head.compare(0, 9 + k.size(), "thread " + k + " |", 0, 9 + k.size()) == 0 || o.head.compare(0, 8 + k.size(), "title " + k + " |") == 0;
        check(there, "a story for a thread that is not there: " + k); check(talkLine(s.lines[0]).who == "op", "the first line of a story: " + k);
    }
    for (int b = BD_UPSTAIRS; b < NBOARD; b++) { const int n = threadsOn(b); check(n >= 4, str("enough threads for ") + BOARDS[b].name + ", not " + num(n)); for (int i : writtenFor(b)) check(wholeThreads()[i].talk.v[0].t.size() > 250, "upstairs people write more: " + wholeThreads()[i].title); }
    for (int b = 0; b < BD_UPSTAIRS; b++) {
        check(ideasFor(b).size() >= (b == BD_SELLING ? 12u : 16u), str("enough ideas for ") + BOARDS[b].name + ", not " + num((int)ideasFor(b).size()));
        for (int t : subjectsOf(b)) check(t >= 0, str("the subjects of ") + BOARDS[b].name);
        for (auto& i : ideasFor(b)) {
            check(has(i.title, "{t}") && i.parts.size() == 2 && i.parts[0].v[0].who == "op", "the idea " + i.title);
            Talk whole = i.parts[0]; whole.v.insert(whole.v.end(), i.side.v.begin(), i.side.v.end()); for (auto& p : i.parts) if (&p != &i.parts[0]) whole.v.insert(whole.v.end(), p.v.begin(), p.v.end());
            people(whole, i.title, FORUM);
        }
    }
    for (auto& t : TOPICS) { const auto& v = talks(str("topic ") + t.name); check(v.size() >= 2, str("arguments about ") + t.name); for (auto& k : v) people(k, t.name, "p|q|r"); }
    for (auto& e : talks("endings")) for (auto& l : e.v) if (l.kind == TK_SAY) check(isIn(l.who, FORUM), "an ending by " + l.who);
    for (auto* s : { "hop", "link" }) for (auto& t : talks(s)) people(t, s, CHAT);
    for (int r = -1; r < NROOM; r++) { const str n = str("room ") + (r < 0 ? "*" : ROOMS[r].name); const auto& v = talks(n); check(v.size() >= 6, n + " has only " + num((int)v.size())); for (auto& t : v) { check(!t.name.empty(), n + ": a talk without a name"); people(t, n + ", " + t.name, CHAT); } }
}
static void forumTest() {
    FILE* f = fopen("test_results\\talk_forum.txt", "wb"); int threads = 0, posts = 0, quotes = 0, locked = 0, mods = 0, notes = 0;
    std::vector<str> ids; for (int i = 0; i < threadCount(); i++) ids.push_back(num(i));
    int longOnes = 0, parts = 0;
    for (int b = 0; b < BD_UPSTAIRS; b++) for (int i = 0; i < 120; i++) ids.push_back(num(b * 100000 + 100 + i));
    for (auto& id : ids) {
        const Thread t = threadOf(id); threads++; locked += t.locked; bool about = atoi(id.c_str()) < threadCount();
        check(t.v.size() >= 9 && t.v[0].u == t.op, "thread " + id + " is a discussion");
        std::map<str, int> said; std::map<int, int> who; longOnes += t.v[0].t.size() > 250;
        for (auto& p : t.v) if (p.re >= 0) { parts += !p.part.empty(); check(p.part.empty() || has(postSays(t.v[p.re]), quoteOf(t, p).c_str()), "a quote in " + id + " is not what was written: " + quoteOf(t, p)); }
        for (size_t i = 0; i < t.v.size(); i++) {
            const Post& p = t.v[i]; posts++; quotes += p.re >= 0; mods += isModerator(p.u); notes += (int)p.notes.size(); who[p.u]++;
            check(p.re < (int)i, "a quote from the future in " + id); check(p.re < 0 || t.v[p.re].u != p.u, "somebody quotes himself in " + id + ": " + p.t);
            check(!has(p.t, "{") && !has(p.t, "}"), "a gap in " + id + ": " + p.t);
            for (auto& n : p.notes) check(!has(n, "{"), "a gap in " + id + ": " + n);
            for (auto& n : p.bars) check(!has(n, "{"), "a gap in " + id + ": " + n);
            if (p.t.size() > 30) check(!said[p.t]++, "said twice in " + id + ": " + p.t);
            about |= has(lower(p.t), lower(t.thing).c_str());
        }
        check(about, "nobody in " + id + " talks about " + t.thing); check(who.size() * 2 <= t.v.size() + 2, "nobody stays in thread " + id);
        if (f && (threads <= threadCount() || threads % 40 == 0)) {
            fprintf(f, "\n=== %s [%s] %s\n", id.c_str(), BOARDS[t.board].name, t.title.c_str());
            for (auto& p : t.v) { if (p.re >= 0) fprintf(f, "      > %s wrote: %s\n", nameOf(t.v[p.re].u).c_str(), (p.part.empty() ? t.v[p.re].t : p.part).c_str()); fprintf(f, "  %s%s: %s\n", nameOf(p.u).c_str(), isModerator(p.u) ? " (MOD)" : "", p.t.c_str()); for (auto& n : p.notes) fprintf(f, "      ^ %s\n", n.c_str()); for (auto& n : p.bars) fprintf(f, "  *** %s\n", n.c_str()); }
        }
    }
    int same = 0;
    for (int b = 0; b < NBOARD; b++) for (int p = 1; p < 6; p++) { std::map<str, int> had; for (auto& id : threadsOnPage(b, p)) same += had[threadOf(id).title]++ > 0; }
    check(!same, num(same) + " threads have the title of another one on their page");
    if (f) {   // what they answer to you
        Rng g(77);
        for (const char* s : { "hello everybody", "i have the same problem with a goose", "why is it always the toaster?", "lol", "my grandmother had one of these and she never talked about it", "does anybody have a photo of that" }) {
            fprintf(f, "\n--- you write: %s\n", s);
            for (int k : { 4, 300112 }) for (auto& l : forumAnswers(FORUM_T + num(k), s, k == 4, g)) { auto q = tabs(l); check(q.size() >= 2 && !has(q[1], "{") && !q[1].empty(), "an answer to " + str(s)); fprintf(f, "  %s: %s%s\n", nameOf(atoi(q[0].c_str())).c_str(), q[1].c_str(), q.size() > 2 ? "   [quotes you]" : ""); }
        }
        fclose(f);
    }
    check(locked * 20 > threads && locked * 2 < threads, "some threads are locked: " + num(locked));
    LOGT("%d threads (%d by hand), %d posts, %d quotes, %d posts by moderators, %d notes, %d locked", threads, threadCount(), posts, quotes, mods, notes, locked);
    LOGT("   %d threads begin with a long post, %d quotes are a part of a post", longOnes, parts); check(longOnes * 2 > threads, "people explain what they want: " + num(longOnes));
}
static void hearTest() {
    static const struct { const char *say, *kind, *w; } T[] = {
        { "hi", "hello", nullptr }, { "hello everybody", "hello", nullptr }, { "ok bye guys", "bye", nullptr }, { "gtg", "bye", nullptr }, { "lol", "laugh", nullptr }, { "thanks!", "thanks", nullptr },
        { "how are you?", "howareyou", nullptr }, { "why is that?", "why", nullptr }, { "i like old trains", "likes", "trains" }, { "i hate mondays", "hates", "mondays" }, { "there is a goose in my garden", "word", "goose" },
        { "do you know my dentist?", "wordq", "dentist" }, { "ARE YOU ALL ASLEEP", "caps", nullptr }, { "yes", "yes", nullptr }, { "look at www.toast.com", "link", nullptr }, { "this is what it is", "any", nullptr }, { "are you a bot", "bot", nullptr },
    };
    for (auto& t : T) { const Remark h = hear(t.say); check(h.kind == t.kind && (!t.w || h.w == t.w), str("\"") + t.say + "\" is heard as " + h.kind + " (" + h.w + ")"); }
}
static void chatTest() {                                   // twenty minutes in every room, with somebody who says something now and then
    const double was = g_now; const bool on = g_online; const str nick = GS.nick; GS.nick = "usb_wizard"; g_online = true;
    FILE* f = fopen("test_results\\talk_chat.txt", "wb"); int lines = 0, answers = 0, mine = 0;
    static const char* const SAY[] = { "hi", "i saw a goose in the parking lot today", "what are you talking about?", "lol", "i like cheese", "my modem is making a strange noise", "my modem is making a strange noise", "why?", "ok i have to go, bye" };
    for (int r = 0; r < NROOM; r++) {
        ChatRoom& q = CR[r]; q = ChatRoom(); chatEnter(r); size_t n = 0; int k = 0; std::vector<str> here = q.who; double say = g_now + 20000;
        std::map<str, int> subjects;
        auto read = [&] {
            for (; n < q.log.size(); n++) {
                auto& l = q.log[n]; lines++; if (f) fprintf(f, l.first == "*" ? "*** %s%s\n" : "<%s> %s\n", l.first == "*" ? "" : l.first.c_str(), l.second.c_str());
                check(!has(l.second, "{") && !l.second.empty(), str(ROOMS[r].name) + ": a gap in: " + l.second);
                answers += l.first != GS.nick && has(l.second, GS.nick.c_str());
                if (l.first != "*" && l.first != GS.nick && l.first != "starla97") check(std::find(here.begin(), here.end(), l.first) != here.end() || std::find(q.who.begin(), q.who.end(), l.first) != q.who.end(), l.first + " talks in " + ROOMS[r].name + " without being there");
            }
            here = q.who;
        };
        if (f) fprintf(f, "\n=== %s\n", ROOMS[r].name); read();
        for (int i = 0; i < 20 * 60 * 4; i++) {
            g_now += 250; const size_t before = q.log.size(); chatTick(r); subjects[q.x]++;
            if (q.log.size() < before) n -= std::min(n, before - q.log.size());
            if (q.log.size() >= 88) { read(); q.log.erase(q.log.begin(), q.log.begin() + 60); n -= 60; }
            read();
            if (g_now > say && k < (int)(sizeof SAY / sizeof *SAY)) { chatSay(r, SAY[k++]); mine++; say = g_now + 45000 + DR.i(20000); }
        }
        chatLeave(r); read(); g_now += 60000; chatEnter(r); for (int i = 0; i < 60; i++) { g_now += 250; chatTick(r); } read();
        check(subjects.size() > 12, str(ROOMS[r].name) + " only talks about " + num((int)subjects.size()) + " things"); check((int)q.who.size() >= 5 && (int)q.who.size() <= 16, str(ROOMS[r].name) + " has " + num((int)q.who.size()) + " people");
        q = ChatRoom();
    }
    if (f) fclose(f);
    g_now = was; g_online = on; GS.nick = nick;
    check(answers > mine / 3, "people talk to you by name");
    LOGT("chat: %d lines in %d rooms; you said %d things and were called by name %d times", lines, NROOM, mine, answers);
}
#include "test_brain.h"
static void talkTest() { talkTexts(); forumTest(); hearTest(); brainTest(); chatTest(); }
static void brainShots() {                                 // talking in a room, alone with somebody, and by mail
    const auto shut = [] { for (auto& w : WINS) w->dead = true; frames(2); }; g_online = true; GS.folk.clear(); CHATTERS.clear();
    ChatWin* c = showW<ChatWin>(); frames(60, .2f); for (auto* s : { "hi everybody", "do you like cheese?", "what has gary to do with the bakery?", "my toaster is broken" }) { chatSay(0, s); frames(60, .2f); } shot("brain_chat");
    const str who = CR[0].who[0]; whisper(who); frames(2); auto* i = findW<ImWin>(); check(i && i->who == who, "a private message to " + who); for (auto* s : { "hi", "i have a dog", "his name is biscuit", "tell me a story", "and then?", "do you remember me?" }) { i->say(s); frames(70, .2f); } i->x = 300; i->y = 160; i->w = 420; i->h = 380; frames(2); shot("brain_im"); c->dead = true; shut();
    GS.mail.clear(); GS.sent.clear(); GS.letters.clear(); for (int k : { 10, 5, 18 }) GS.mail.push_back({ MAILS[k].from, MAILS[k].subj, fillIn(MAILS[k].body, DR), true });
    writeTo("Mom", "Re: Is this the e mail"); frames(1); if (auto* w = findW<WriteWin>()) { w->body = "Hi Mom! The phone line is busy because of the internet. What kind of soup is it?\n\nI also have a cat now."; frames(2); shot("brain_write"); postLetter(w->to, w->subj, w->body); w->dead = true; }
    writeTo("nobody at all", "hello"); postLetter("nobody at all", "hello", "is there anybody"); check(GS.sent.size() == 2 && GS.letters.size() == 2, "two letters are on their way"); shut();
    const auto from = [](const char* w) { for (auto& l : GS.mail) if (l.from == w && has(l.subj, "Re:")) return true; return false; };
    for (int k = 0; k < 900 && !(from("Mom") && from("nobody at all")); k++) frames(1, .2f); check(from("Mom") && from("nobody at all"), "both came back"); shut(); MailWin* m = showW<MailWin>(); frames(2); for (int k = 0; k < (int)GS.mail.size(); k++) if (GS.mail[k].from == "Mom" && has(GS.mail[k].subj, "Re:")) { m->show(k); break; } frames(3); shot("brain_mail"); shut();
    browse(lowUrl(5, 0)); frames(3); if (Nav* n = findW<Nav>()) n->act_("mail"); frames(2); auto* w = findW<WriteWin>(); check(w && !addressee(w->to).empty(), "one can write to the owner of a page"); shut();
}
static void talkShots() {                                 // a page of the forum where you wrote something, and the chat with you in it
    const auto had = GS.posts; const str u = FORUM_T + str("300112"), said = "i had one of these in my garden once"; Rng g(5);
    GS.posts[u] = { "ME\t" + said }; for (auto& a : forumAnswers(u, said, true, g)) GS.posts[u].push_back(a);
    pageShot("thread_you", pageUrl(u, threadPages(u)), 3000); GS.posts = had;
    pageShot("thread_mods", str(FORUM_T) + "0?p=2", 3200);
    pageShot("forum_boards", "www.forumz.net", 1800); pageShot("forum_upstairs", "www.forumz.net/board/" + num(BD_UPSTAIRS + 1), 900); pageShot("forum_long", FORUM_T + num(writtenFor(BD_UPSTAIRS + 1)[1]), 3600);
    g_online = true; ChatWin* c = showW<ChatWin>(); frames(150, .2f); chatSay(0, "hi all"); frames(40, .2f); chatSay(0, "there is a goose in my garden"); frames(50, .2f); shot("chat"); c->dead = true; frames(2);
}
