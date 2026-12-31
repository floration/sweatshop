// mailer.h - DoorWays Mail: the inbox, what you have written, and the people who answer. Part of desk.h.
// You can write to everybody who has written to you, to everybody you have met in a chat, and to the owner of any page: name@address.
// They are the same people as in the chat (brain.h), with the same personality, and they remember what you have told them there.
// An answer takes half a minute to a minute and a half. If you do not write back, some of them wait for a while and then ask what is wrong.
#pragma once
#ifdef _MSC_VER
#pragma optimize("s", on)   // small instead of fast: these windows only have buttons and text
#endif

static str noTags(str s) { for (char& c : s) if (c == '<' || c == '{') c = '('; else if (c == '>' || c == '}') c = ')'; return s; }
static str ownerOf(const Site& s) { str o; for (char c : lower(s.owner)) if (isalnum((u8)c)) o += c; else if (c == ' ' && !o.empty() && o.back() != '.') o += '.'; return (company(s) || specialAt(s.root) || o.empty() ? str("webmaster") : o) + "@" + s.root; }
// Who that is, or nothing
static str addressee(const str& typed) {
    const str t = trim(typed), low = lower(t); if (t.empty()) return "";
    for (auto& k : knownNames()) if (k.first == low) return k.second.substr(8);
    for (auto* l : { &GS.mail, &GS.sent }) for (auto& m : *l) if (lower(m.from) == low && m.from != "MAILER-DAEMON") return m.from;
    for (auto& q : GS.folk) if (lower(q.first) == low) return q.first;
    if (low == "starla") return "starla97"; if (low == "mother" || low == "mum") return "Mom"; if (low == "dave") return "webmaster@yeehaw.com";
    const size_t at = low.find('@'); if (at != str::npos && at > 0 && has(low.substr(at), ".")) return low.substr(0, at + 1) + cleanUrl(low.substr(at + 1));
    str bare = low; while (!bare.empty() && isdigit((u8)bare.back())) bare.pop_back();
    if (bare.size() > 4 && bare != "gary" && bare != "starla" && isHandle(bare)) return t;   // somebody from a chat room
    return "";
}

// ------------------------------------------------------------------ what comes back
struct Reply { str subj, body; };
static Reply bounce(const Letter& l, Rng& g) { return { "Returned mail: " + l.subj, swapAll(talkPick("mail bounce", g), "{to}", noTags(l.to)) + "<br><br><i>" + swapAll(noTags(l.body), "\n", "<br>") + "</i>" }; }
static std::vector<str> sentencesOf(const str& body) {
    std::vector<str> v(1); for (size_t i = 0; i < body.size(); i++) { const char c = body[i]; if (c == '\n') { v.push_back(""); continue; } v.back() += c; if (!strchr(".!?", c) || (i + 1 < body.size() && body[i + 1] != ' ')) continue;
        const str w = lower(split(" " + v.back(), ' ').back()); if (c != '.' || (w.size() > 2 && !isIn(w, "mr.|mrs.|ms.|dr.|st.|no."))) v.push_back(""); }
    std::vector<str> o; for (auto& t : v) if (trim(t).size() > 1) { str q = trim(t); if (o.empty() && lower(q).compare(0, 5, "dear ") == 0) { const size_t k = q.find(','); if (k == str::npos) continue; q = trim(q.substr(k + 1)); if (q.empty()) continue; } o.push_back(q); }
    return o;
}
static Reply replyTo(const Letter& l, Rng& g) {
    Talker t(l.to, "", g, true); const Persona& p = t.p; const Voice v = p.corp() ? Voice() : voiceOf(l.to);
    str out; auto par = [&](str s, bool quoted = false) {   // a paragraph, the way they type
        if (s.empty()) return; if (!quoted) { s = asLetter(s); if (!crisisLine(s)) s = speak(v, s); }
        out += (out.empty() ? "" : "<br><br>") + s;
    };
    auto say = [&](const str& list) { str s = t.line(list); return s.empty() ? s : t.talkFilled({ s })[0]; };
    const bool first = !t.f.met; str hi = say(first && g.ch(.4f) ? "mail hello" : !first && g.ch(.5f) ? "mail hello again" : "mail " + p.temper + " hello"); out = hi.empty() ? t.you() + "," : hi;
    if (l.nudge) { par(say("mail nudge")); t.c.sinceAsk = 0; }
    else {
        // what they answer to: questions first, then whatever tells them something
        struct Part { str t; int at; float w; }; std::vector<Part> v2; const auto all = sentencesOf(l.body);
        for (int i = 0; i < (int)all.size(); i++) { const Said s = listen(all[i]); const Match m = heaviest(s); const str k = hear(all[i]).kind; if (all.size() > 1 && (k == "hello" || k == "bye")) continue; v2.push_back({ all[i], i, (m.r ? m.r->rank : 0) + (s.asks ? 6.f : 0) + std::min<float>(4, s.all.size() * .5f) }); }
        std::stable_sort(v2.begin(), v2.end(), [](const Part& a, const Part& b) { return a.w > b.w; }); if (v2.size() > 4) v2.resize(4); std::sort(v2.begin(), v2.end(), [](const Part& a, const Part& b) { return a.at < b.at; });
        if (g.ch(.5f)) par(say("mail thanks"));
        for (auto& q : v2) {
            auto a = t.answer(q.t); if (a.empty()) continue;
            if (crisisLine(a[0])) { out.clear(); par(a[0]); return { "Re: " + l.subj, out }; }
            if (v2.size() > 1 || g.ch(.6f)) par("<i>> " + noTags(q.t.size() > 110 ? q.t.substr(0, 107) + "..." : q.t) + "</i>", true);
            str s = a[0]; for (size_t i = 1; i < a.size(); i++) s += (strchr(".!?", s.back()) ? " " : ". ") + a[i];
            if (t.c.state == ST_JOKE) { s += (strchr(".!?", s.back()) ? " " : ". ") + t.c.punch; t.c.state = ST_TOPIC; }
            out += out.size() > 3 && out.compare(out.size() - 4, 4, "</i>") == 0 ? "<br>" + (p.corp() ? asLetter(s) : speak(v, asLetter(s))) : "<br><br>" + (p.corp() ? asLetter(s) : speak(v, asLetter(s)));
        }
        if (t.c.state == ST_COLD) return { "Re: " + l.subj, out + "<br><br>" + p.first };
        if (v2.size() < 3 || g.ch(.4f)) par(g.ch(.6f) ? say("mail news") : t.takeFrom(t.aboutThe(p.like)));
        if (!has(out.substr(out.size() - std::min<size_t>(60, out.size())), "?")) par(t.talkFilled({ t.askBack() })[0]);
    }
    const str end = say("mail " + p.temper + " bye"); par(end, true); out += "<br>" + p.first; const str re = l.subj.compare(0, 4, "Re: ") == 0 || l.subj.compare(0, 4, "RE: ") == 0 ? l.subj : "Re: " + l.subj;
    return { l.nudge && !l.subj.empty() ? pick("still me|hello?|did you get my mail|one more thing", g) : re, out };
}
static void postLetter(const str& to, const str& subj, const str& body) {
    const str who = addressee(to); GS.sent.insert(GS.sent.begin(), { who.empty() ? to : who, subj, swapAll(noTags(body), "\n", "<br>"), true }); if (GS.sent.size() > 60) GS.sent.pop_back();
    for (size_t i = 0; i < GS.letters.size();) if (GS.letters[i].nudge && GS.letters[i].to == who) GS.letters.erase(GS.letters.begin() + i); else i++;
    GS.letters.push_back({ who.empty() ? to : who, subj.empty() ? "(no subject)" : subj, body, false, g_now + 25000 + DR.i(60000) }); saveState();
}
static void mailTick() {                                   // somebody has finished writing
    if (!g_online) return;
    for (size_t i = 0; i < GS.letters.size(); i++) {
        Letter& q = GS.letters[i]; if (q.t <= 0) q.t = g_now + 15000 + DR.i(40000);   // from the last time the computer was on
        if (g_now < q.t) continue;
        const Letter l = q; GS.letters.erase(GS.letters.begin() + i); const bool there = !addressee(l.to).empty();
        const Reply r = there ? replyTo(l, DR) : bounce(l, DR); deliver(there ? l.to : "MAILER-DAEMON", r.subj, r.body);
        if (there && !l.nudge && !personaOf(l.to).corp() && DR.ch(.5f)) GS.letters.push_back({ l.to, l.subj, "", true, g_now + 60000. * (6 + DR.i(8)) });
        saveState(); return;
    }
}

// ------------------------------------------------------------------ writing one
struct WriteWin : Win {
    str to, subj, body; int focus = 0, sc = 0;
    WriteWin(const str& t, const str& s) : to(t), subj(s) { title = "New letter"; icon = "pencil"; w = 560; h = 400; sizable = true; focus = t.empty() ? 0 : s.empty() ? 1 : 2; }
    void run(Box c, bool act) override {
        str* F[] = { &to, &subj }; static const char* const L[] = { "To", "Subject" };
        if (act && keyHit(VK_TAB)) focus = (focus + 1) % 3;
        for (int i = 0; i < 2; i++) { const Box b = { c.x + 66, c.y + 6 + i * 29, c.w - 72, 25 }; ut(c.x + 10, b.y + 7, L[i]); if (hot(b)) { g_cursor = 2; if (IN_.press) focus = i; } if (act && focus == i) { typeIn(*F[i], i ? 60 : 90); if (keyHit(VK_RETURN)) focus = i + 1; } fieldBox(b.x, b.y, b.w, b.h, *F[i], act && focus == i, g_now); }
        // the letter itself. You write at its end, like on paper
        const Box a = { c.x + 6, c.y + 68, c.w - 12, c.h - 104 }; Face& f = face(TF_COURIER, 14); bevel(a.x, a.y, a.w, a.h, true, U_PAPER);
        if (hot(a)) { g_cursor = 2; sc -= IN_.wheel * 48; if (IN_.press && IN_.mx < a.x + a.w - 20) focus = 2; }
        if (act && focus == 2) { const size_t was = body.size(); typeIn(body, 1500); if (keyHit(VK_RETURN) && body.size() < 1500) body += '\n'; if (body.size() != was) sc = 1 << 28; }
        std::vector<str> ln; for (auto& q : cells(body, '\n')) { if (q.empty()) { ln.push_back(""); continue; } auto w_ = wrapText(f, q, a.w - 40); ln.insert(ln.end(), w_.begin(), w_.end()); if (q.back() == ' ' && !ln.empty()) ln.back() += " "; }
        scrollbar({ a.x + a.w - 18, a.y + 2, 16, a.h - 4 }, (int)ln.size() * 16 + 12, sc, this);
        { ClipTo k({ a.x + 2, a.y + 2, a.w - 20, a.h - 4 }); int y = a.y + 6 - sc; for (auto& l : ln) { text(f, a.x + 8, y, l, 0x101010); y += 16; } if (act && focus == 2 && fmod(g_now, 1000) < 500) fillB(a.x + 9 + textW(f, ln.empty() ? str() : ln.back()), std::max(a.y + 6 - sc, y - 16), 1, 14, U_INK); }
        const bool ready = !trim(to).empty() && !trim(body).empty();
        if (button(c.x + 6, c.y + c.h - 29, 110, 24, "Send", ready)) { postLetter(trim(to), trim(subj), trim(body)); toast("Your letter is on its way to " + trim(to)); sDing(); dead = true; }
        ut(c.x + 128, c.y + c.h - 23, g_online ? "Somebody will read it. Probably today." : "It goes out as soon as you are connected.", U_LO);
    }
};
static void writeTo(const str& to, const str& subj) { openW(new WriteWin(to, subj)); }

// ------------------------------------------------------------------ the inbox
struct MailWin : Win {
    int sel = -1, sc = 0; View v; size_t n = 0; bool sent = false;
    MailWin() { title = "DoorWays Mail"; icon = "envelope"; w = 700; h = 500; sizable = true; }
    std::vector<Mail>& box() { return sent ? GS.sent : GS.mail; }
    void show(int i) {
        sel = i; Mail& m = box()[i]; m.read = true; auto d = std::make_shared<Doc>(); d->bg = 0xFFFFFF; d->fam = TF_ARIAL; d->px = 14; Pg p(d);
        p.t("<b>From:</b> " + (sent ? GS.nick : m.from) + "<br><b>To:</b> " + (sent ? m.from : GS.nick) + "<br><b>Subject:</b> " + m.subj); p.hr(); p.t(m.body); v.set(d);
    }
    void folder(bool s) { if (sent == s) return; sent = s; sel = -1; sc = 0; n = box().size(); }
    void run(Box c, bool act) override {
        if (button(c.x + 4, c.y + 4, 110, 22, "Inbox", true, !sent)) folder(false);
        if (button(c.x + 118, c.y + 4, 110, 22, "Sent", true, sent)) folder(true);
        if (button(c.x + c.w - 134, c.y + 4, 130, 22, "Write a letter")) writeTo("", "");
        auto& l = box(); if (l.size() != n) { if (sel >= 0) sel += (int)(l.size() - n); n = l.size(); if (sel >= (int)n) sel = -1; }
        const Box a = { c.x + 4, c.y + 30, c.w - 8, std::min(145, c.h / 3) }; bevel(a.x, a.y, a.w, a.h, true, U_PAPER);
        if (hot(a)) sc -= IN_.wheel * 40;
        scrollbar({ a.x + a.w - 18, a.y + 2, 16, a.h - 4 }, (int)n * 19 + 4, sc, this);
        { ClipTo k({ a.x + 2, a.y + 2, a.w - 20, a.h - 4 });
          for (int i = 0; i < (int)n; i++) {
              const int y = a.y + 4 + i * 19 - sc; if (y > a.y + a.h || y < a.y - 19) continue;
              const Mail& m = l[i]; if (i == sel) fillB(a.x + 2, y - 1, a.w - 20, 19, U_SEL);
              const u32 co = i == sel ? 0xFFFFFF : U_INK; if (!m.read) fillB(a.x + 7, y + 6, 6, 6, 0xD03020);
              ut(a.x + 20, y + 3, fitText(UIB(), m.from, 190), co, !m.read); ut(a.x + 220, y + 3, fitText(UIB(), m.subj, a.w - 250), co, !m.read);
              if (IN_.press && hot({ a.x + 2, y, a.w - 20, 19 })) { show(i); sClick(); }
          } }
        const Box b = { c.x + 6, a.y + a.h + 6, c.w - 12, c.y + c.h - 36 - a.y - a.h - 6 }; bevel(b.x - 2, b.y - 2, b.w + 4, b.h + 4, true, U_PAPER);
        if (sel >= 0) { const str g = v.run(b, act, g_now, true); if (!g.empty()) browse(g); }
        else ut(b.x + 14, b.y + 14, sent ? n ? "Click a letter to read it again." : "You have not written to anybody yet." : n ? "Click a letter to read it." : "No mail. Not even from Mom.");
        const int y = c.y + c.h - 28; const bool on = sel >= 0;
        if (button(c.x + 6, y, 110, 24, sent ? "Write again" : "Reply", on && l[sel].from != "MAILER-DAEMON")) { const Mail& m = l[sel]; writeTo(m.from, sent ? "" : m.subj.compare(0, 4, "Re: ") == 0 ? m.subj : "Re: " + m.subj); }
        if (button(c.x + 122, y, 110, 24, "Throw away", on)) { helperEvent("trash", l[sel].subj); l.erase(l.begin() + sel); sel = -1; n = l.size(); saveState(); }
    }
};
