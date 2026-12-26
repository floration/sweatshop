// test_voice.h - does everybody type like themselves, and do companies still type like companies. Part of test.h.
// test_results\voices.txt has the same sentences in many voices, to be read by a person. Pictures: page_voice_<scene>_*.png
#pragma once

static void voiceTest() {
    for (auto* k : { "phrase", "phrase lazy", "lazy", "typo" }) check(bookOf(str("voice ") + k).size() >= 10, str("slang.txt: voice ") + k);
    for (auto* n : SCENES) {
        check(bookOf(str("voice words ") + n).size() >= 6, str("slang.txt: words of ") + n);
        for (auto* k : { "tail", "hello", "bye" }) check(rowsOf(str("voice ") + k + " " + n).size() >= 6, str("slang.txt: ") + k + " of " + n);
        check(rowsOf(str("voice face ") + n).size() == 1, str("slang.txt: one line of faces for ") + n);
    }
    for (int i = 0; i < 200; i++) { const Deco d = decoOf(i); check(std::count(d.line.begin(), d.line.end(), '|') == 2 && !d.left.empty() && !d.right.empty() && !has(d.right, ";;"), "slang.txt: a line of voice deco: " + d.line); }
    // typed lines are as wide as they should be, and not wider
    for (int i = 0; i < 40; i++) for (int w : { 90, 300, 700 }) { Face& F = face(i % 2 ? TF_TIMES : TF_COMIC, 16, false, false); const int got = textW(F, fillWidth(decoOf(i).line, F, w)); check(got <= w && got > w - 80, "a typed line is " + num(got) + " wide and not " + num(w)); }

    static const char* const SAID[] = { "Welcome to my page. I am a night guard and I do not like the light in the kitchen.", "You have to look at this picture. It is the best frog in the whole computer, and it is good.",
        "I went from 4 to 5 people because nobody wanted to talk to me about it, but tomorrow is going to be great!", "Do not write to me at www.frog-page.com/4.html before 10:30, my friend, <b>definitely</b> not.", "What is the {www.hamster2000.com|really beautiful hamster} doing in your garage?" };
    FILE* f = fopen("test_results\\voices.txt", "wb"); int changed = 0, all = 0;
    for (int n = 0; n < SN_N; n++) for (int i = 0; i < 6; i++) {
        const Voice v = voiceIn(n, 100 + i * 77); if (f) fprintf(f, "\n=== %s %d (typos %.3f, habit %.2f, lazy %.2f, slang %.2f, capitals %d, marks %d)\n", SCENES[n], i, v.typo, v.habit, v.lazy, v.slang, v.caps, v.marks);
        for (auto* s : SAID) {
            const str o = speak(v, s); all++; changed += o != s; if (f) fprintf(f, "  %s\n", o.c_str());
            check(o == speak(v, s), "the same person says it the same way"); check(!o.empty() && !has(o, "  "), "a hole in: " + o);
            for (auto* k : { "www.frog-page.com/4.html", "10:30", "<b>", "</b>", "{www.hamster2000.com|really beautiful hamster}" }) if (has(s, k)) check(has(o, k), str("lost ") + k + ": " + o);
        }
    }
    check(changed * 10 > all * 8, "voices are heard: " + num(changed) + " of " + num(all));
    if (f) { fprintf(f, "\n=== forum and chat\n"); for (int i = 0; i < 60; i++) { const str n = nameOf(i * 3 + 1); fprintf(f, "  <%s> %s\n", n.c_str(), speakAs(n, "i do not know what you are talking about, my computer is very good and it is not the toaster").c_str()); } fclose(f); }

    // companies are careful, everybody else is not
    int firms = 0, scenes[SN_N] = {}, silent = 0, people_ = 0, typed = 0;
    for (auto& w : webSites()) if (!w.blog()) check(!siteVoice(siteOf(w.url)).on() && !decorated(siteOf(w.url)), w.url + " writes like a company");
    for (int t = 0; t < NTOPIC; t++) for (int i = 0; i < RINGN; i++) {
        const Site s = siteOf(lowUrl(t, i)); const Voice v = siteVoice(s);
        if (company(s)) { firms++; check(!v.on(), "a company with slang: " + s.root); continue; }
        people_++; if (v.on()) scenes[v.scene]++; else silent++; typed += decorated(s);
        if (v.on() && v.scene == SN_CYBER) check(ageOf(s) >= 18, "cyberlove is for grown-ups: " + s.root);
    }
    check(!silent, "every person has a voice"); str l; for (int n = 0; n < SN_N; n++) { l += str(" ") + SCENES[n] + ":" + num(scenes[n]); check(scenes[n] * 40 > people_, str("enough of ") + SCENES[n]); }
    LOGT("voices:%s. %d of %d home pages have typed lines, %d companies have neither", l.c_str(), typed, people_, firms);
}
static void voiceShots() {                                 // a front page and a guestbook in each voice
    for (int n = 0; n < SN_N; n++) for (int t = n * 9, got = 0; t < n * 9 + NTOPIC * 4 && !got; t++) {
        const Site s = siteOf(lowUrl(t % NTOPIC, 2 + n + t / NTOPIC)); const Voice v = siteVoice(s);
        if (v.scene != n || s.kind != SK_HOME || !typedLines(s) || s.web) continue;
        got = 1; pageShot((str("voice_") + SCENES[n]).c_str(), homeOf(s), 2000); pageShot((str("voice_") + SCENES[n] + "_about").c_str(), s.root + "/" + subsOf(s)[0].file, 1400);
    }
}
