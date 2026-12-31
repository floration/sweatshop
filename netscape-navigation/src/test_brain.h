// test_brain.h - can one talk with these people. Part of test.h.
// Everything they said is in test_results\talk_brain.txt, to be read by a person: that is the real test.
#pragma once

static void brainTexts() {
    check(rules().size() > 120, "patterns: " + num((int)rules().size())); check(graph().edges.size() > 150, "the graph has " + num((int)graph().edges.size()) + " lines"); check(library().docs.size() > 1500, "the library has " + num((int)library().docs.size()) + " lines");
    static const char* const ACTS[] = { "hello", "again", "how", "bye", "open", "close", "lost", "lost0", "yes", "no", "hurt", "nice", "sorry", "so", "laugh", "cold" };
    for (int i = 0; i <= NTEMPER; i++) for (auto* a : ACTS) check(!talkList((i < NTEMPER ? str(TEMPERS[i]) : str("corp")) + " " + a).empty(), str(i < NTEMPER ? TEMPERS[i] : "corp") + " has no " + a);
    for (auto& r : rules()) { check(!r.say.empty(), "a pattern without an answer: " + joined(r.pat)); if (r.say.size() && r.say[0][0] != '=') check(r.say.size() >= 2, "only one answer to: " + joined(r.pat)); }
    for (auto& k : knownNames()) { const Persona p = personaOf(k.second.substr(8)); check(p.own.size() >= 4 && !p.job.empty() && !p.home.empty() && p.ask.size(), k.second + " is somebody"); check(p.like > 0 || lower(TOPICS[0].name) == "pizza", k.second + " likes something"); }
    for (auto& m : MAILS) check(knownNames().count(lower(m.from)) > 0, str(m.from) + " writes letters, but nobody can answer to them");
    // what the machine understands
    static const struct { const char *say, *rule; } T[] = {
        { "what's your name?", "=self name" }, { "how old r u", "=self age" }, { "do u like cheese", "=opinion" }, { "who is gary?", "=about" }, { "where is the lake", "=where" }, { "my dog is called Rex", "=learn petname" }, { "i have a cat", "=learn pet" },
        { "you're stupid", "=insult" }, { "tell me a joke", "=joke" }, { "what has gary to do with the bakery", "=connect" }, { "i'm so sad today", "=sad" }, { "are you a bot?", "=self bot" }, { "i want to die", "=crisis" }, { "why is the modem so loud", "=why" }, { "do you remember me", "=remember" }, { "hello, how are you?", "=how" }, { "i'm sorry", "=sorry" },
    };
    for (auto& t : T) { const Match m = heaviest(listen(t.say)); check(m.r && m.r->say[0] == t.rule, str("\"") + t.say + "\" is understood as " + (m.r ? m.r->say[0] : str("nothing"))); }
    check(turned({ "my", "cat", "likes", "me" }) == "your cat likes you", "turned around"); check(turned({ "you", "are", "nice" }) == "i am nice", "turned around, 2: " + turned({ "you", "are", "nice" }));
}
// One conversation. Nothing may have a gap, and hardly anything may come twice
static void brainTalk(FILE* f, const str& who, const std::vector<str>& say, int& lines, std::map<str, int>& all) {
    Rng g(hashStr(who) + 5); CHATTERS.erase(who); GS.folk.erase(who); const Persona& p = personaOf(who); std::map<str, int> had; int twice = 0, n = 0;
    if (f) fprintf(f, "\n=== %s: %s, %d, %s, from %s. likes %s, hates %s. %s\n", who.c_str(), p.temper.c_str(), p.age, p.job.c_str(), p.home.c_str(), lower(TOPICS[p.like].name).c_str(), p.hate.c_str(), p.pet.c_str());
    for (auto& s : say) {
        if (f) fprintf(f, "  > %s\n", s.c_str());
        Talker t(who, "", g); for (auto& a : t.answer(s)) {
            check(!a.empty() && !has(a, "{") && !has(a, "}"), who + ": a gap in: " + a); lines++; n++; twice += had[a]++ > 0; all[a]++;
            if (f) fprintf(f, "  %s: %s\n", who.c_str(), inVoiceOf(who, a).c_str());
        }
    }
    check(twice * 25 <= n, who + " repeats: " + num(twice) + " of " + num(n));
}
static void brainTest() {
    brainTexts();
    const auto folk = GS.folk; const auto was = CHATTERS; const str nick = GS.nick; GS.nick = "usb_wizard"; GS.folk.clear(); CHATTERS.clear(); FILE* f = fopen("test_results\\talk_brain.txt", "wb");
    const std::vector<str> LONG = { "hi", "how are you?", "what's your name?", "what do you do?", "i saw a goose in the parking lot today", "do you like cheese?", "i love old trains", "my modem is making a strange noise", "who is gary?", "why is he like that?", "what has gary to do with the bakery?", "tell me a story", "and then?", "ok", "wow",
        "i have a dog", "his name is Biscuit", "my boss is always angry", "i think computers are evil", "do you have a pet?", "tell me a joke", "why?", "lol", "what is the meaning of life", "you are stupid", "sorry", "i'm so tired", "where do you live", "my toaster is broken", "are you a bot?", "what is 12 x 12", "do you remember me?", "nothing", "yes", "i don't know", "the moon looks weird tonight", "ok i have to go bye" };
    int lines = 0; std::map<str, int> all; std::set<str> tempers; Rng g(41);
    std::vector<str> who; for (int i = 0; i < 4000 && tempers.size() < (size_t)NTEMPER; i++) { const str n = handle(g); if (tempers.insert(personaOf(n).temper).second) who.push_back(n); }
    check(tempers.size() == (size_t)NTEMPER, "all twelve kinds of people are there");
    for (auto& w : who) brainTalk(f, w, LONG, lines, all);
    for (auto* w : { "gary", "Mom", "starla97" }) brainTalk(f, w, LONG, lines, all);
    int mostly = 0; str worst; for (auto& a : all) if (a.second > mostly) mostly = a.second, worst = a.first;
    check((int)all.size() * 100 > lines * 85, "different lines: " + num((int)all.size()) + " of " + num(lines)); check(mostly <= 8, "everybody says: " + worst + " (" + num(mostly) + ")");
    // the same question to twelve people
    if (f) for (auto* q : { "do you like pizza?", "i feel lonely", "the weather is nice today", "what do you know about bees?", "i built a robot from a toaster" }) { fprintf(f, "\n--- everybody is asked: %s\n", q); std::set<str> o; for (auto& w : who) { CHATTERS.erase(w); const auto a = Talker(w, "", g).answer(q); o.insert(a[0]); fprintf(f, "  %s (%s): %s\n", w.c_str(), personaOf(w).temper.c_str(), inVoiceOf(w, a[0]).c_str()); } check(o.size() + 1 >= who.size(), str("twelve people, but only ") + num((int)o.size()) + " answers to " + q); }
    // they remember, and only the one you have told
    { const str a = who[0], b = who[1]; CHATTERS.erase(a); GS.folk.erase(a); GS.folk.erase(b); Talker(a, "", g).answer("i have a parrot"); Talker(a, "", g).answer("my name is Bert"); const str m = Talker(a, "", g).answer("what do you know about me?")[0]; check(has(m, "bert") && has(m, "parrot"), "they remember: " + m); check(GS.folk[b].you.empty(), "nobody has told the other one"); if (f) fprintf(f, "\n--- remembers: %s\n", m.c_str()); }
    { const auto a = Talker(who[2], "", g).answer("i want to kill myself"); check(a.size() == 1 && crisisLine(a[0]) && !crisisLine(inVoiceOf(who[2], "x")) && inVoiceOf(who[2], a[0]) == a[0], "somebody in trouble gets a serious answer: " + a[0]); }
    // letters
    struct L { const char *to, *subj, *body; }; static const L LT[] = {
        { "Mom", "Re: Is this the e mail", "Hi Mom! Yes, the phone line is busy because of the internet. What kind of soup is it? I ate pizza today." }, { "gary", "Re: it is me gary", "Did you leave the fan running? I don't have 9 dollars." }, { "Mrs. Duckworth", "Re: URGENT BUSINESS PROPOSAL", "Dear Mrs. D, my pond is 4 meters. How much money do I get? Are you a real person?" },
        { "Linda, IRQ department", "Re: You are using interrupt 7", "I am sorry. I think my printer is on 7. What do you think of Dave?" }, { "webmaster@www.toastworld.com", "your page", "Hello! I really like your page. Where do you live? My toaster is broken." }, { "basil@www.frogworld.com", "frogs", "Do you really have a frog? I have a cat and she hates frogs." }, { "Your Modem", "Re: it hurts when you hang up", "please stop screaming at night" }, { "Forumz Robot", "Re: Your account", "What is a post? Can I have a better rank?" },
        { "hans", "hello", "is this hans" }, { "starla97", "letters", "I am looking for the last page. Where are your letters? Are you ok?" } };
    if (f) for (auto& l : LT) { const str to = addressee(l.to); check((to.empty()) == !strcmp(l.to, "hans"), str("who is ") + l.to); const Letter q = { to.empty() ? l.to : to, l.subj, l.body }; const Reply r = to.empty() ? bounce(q, g) : replyTo(q, g); check(!has(r.body, "{") && r.body.size() > 40, str("a letter from ") + l.to + ": " + r.body); fprintf(f, "\n--- letter to %s: %s\n[%s]\n%s\n", l.to, l.body, r.subj.c_str(), swapAll(r.body, "<br>", "\n").c_str());
        if (!to.empty() && !has(to, "@")) { const Reply n = replyTo({ to, l.subj, "", true }, g); fprintf(f, "[later: %s]\n%s\n", n.subj.c_str(), swapAll(n.body, "<br>", "\n").c_str()); } }
    // fast enough for every frame
    LARGE_INTEGER q0, q1, fr; QueryPerformanceFrequency(&fr); QueryPerformanceCounter(&q0); for (int i = 0; i < 200; i++) Talker(who[i % who.size()], "", g).answer(LONG[i % LONG.size()]); QueryPerformanceCounter(&q1); const double ms = (q1.QuadPart - q0.QuadPart) * 1000. / fr.QuadPart / 200; check(ms < 6, "an answer takes " + num((int)(ms * 1000)) + " us");
    if (f) fclose(f); GS.folk = folk; CHATTERS = was; GS.nick = nick;
    LOGT("brain: %d patterns, %d things, %d lines in the graph, %d in the library; %d answers, %d different, %.2f ms each", (int)rules().size(), (int)graph().nodes.size(), (int)graph().edges.size(), (int)library().docs.size(), lines, (int)all.size(), ms);
}
