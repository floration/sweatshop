// test_music.h - part of the self test: every song goes through the synthesizer, unheard, and the player is used at every size
#pragma once

// plays a song as fast as possible. pcm: what comes out, left and right
struct Heard { float top = 0, rms = 0, jump = 0; int most = 0, left = 0, lost = 0; double ms = 0; };
static Heard hear(const Song& s, const GmSet& set, double from, double secs, int room = ROOM_DIRECT, std::vector<float>* pcm = nullptr) {
    std::unique_ptr<MusicBox> b(new MusicBox); b->set = &set; b->room = room; b->next = &s; b->play = true; float L[64], R[64]; b->render(L, R, 64); if (from > 0) b->seek = from;
    Heard h; double sum = 0; size_t n = 0; const double t0 = nowMs(); float was = 0;
    for (double t = 0; t < secs && !b->done.load(); t += 64 / 48000.0) { b->render(L, R, 64); for (int i = 0; i < 64; i++) { if (!(fabsf(L[i]) < 8 && fabsf(R[i]) < 8)) h.lost++; h.top = std::max({ h.top, fabsf(L[i]), fabsf(R[i]) }); sum += L[i] * L[i] + R[i] * R[i]; h.jump = std::max(h.jump, fabsf(L[i] - was)); was = L[i]; if (pcm) { pcm->push_back(L[i]); pcm->push_back(R[i]); } } n += 128; h.most = std::max(h.most, b->voices.load()); }
    h.ms = nowMs() - t0; h.rms = (float)sqrt(sum / std::max<size_t>(1, n)); h.left = b->voices; return h;
}
static void saveWav(const str& name, const std::vector<float>& pcm) {
    std::vector<u8> o; auto le = [&](u32 v, int n) { for (int i = 0; i < n; i++) o.push_back((u8)(v >> 8 * i)); }; auto word = [&](const char* s) { while (*s) o.push_back((u8)*s++); }; const u32 n = (u32)pcm.size() * 2;
    word("RIFF"); le(36 + n, 4); word("WAVEfmt "); le(16, 4); le(1, 2); le(2, 2); le(48000, 4); le(192000, 4); le(4, 2); le(16, 2); word("data"); le(n, 4); for (float x : pcm) le((u32)(int)(clampv(x, -1.f, 1.f) * 32767) & 0xFFFF, 2); writeFile(L"test_results\\" + widen(name), o);
}
// one note of every instrument: is it in tune, and does it go on or die away as it should?
static void tuneTest(const GmSet& set) {
    str off; int far_ = 0; float hold[128][3] = {};
    for (int p = 0; p < 128; p++) {
        const int key_ = p >= 32 && p < 40 ? 45 : 69; const double hz = 440 * pow(2, (key_ - 69) / 12.); std::unique_ptr<Synth> y(new Synth); y->start(&set); y->event(0xC0, p, 0); y->event(0x90, key_, 100); std::vector<float> m; float L[64], R[64];
        for (int i = 0; i < 48000 * 3 / 64; i++) { std::fill_n(L, 64, 0.f); std::fill_n(R, 64, 0.f); y->render(L, R, 64); for (int k = 0; k < 64; k++) m.push_back(L[k] + R[k]); }
        auto level = [&](double s) { double q = 0; for (int i = 0; i < 4800; i++) q += m[(size_t)(s * 48000) + i] * m[(size_t)(s * 48000) + i]; return (float)sqrt(q / 4800); }; hold[p][0] = level(.1); hold[p][1] = level(1); hold[p][2] = level(2.8);
        // the shift, near the right one, at which the wave looks most like itself
        double best = -9, at = 0; for (double c = -300; c <= 300; c += 5) { const double lag = 48000 / hz * pow(2, -c / 1200) * 4; double xy = 0, xx = 1e-12, yy = 1e-12; for (int i = 6000; i < 10000; i++) { const double z = i + lag; const int j = (int)z; const double b = m[j] + (m[j + 1] - m[j]) * (z - j), a = m[i]; xy += a * b; xx += a * a; yy += b * b; } const double q = xy / sqrt(xx * yy) - fabs(c) * 1e-5; if (q > best) { best = q; at = c; } }
        if (p < 112 && best > .8 && fabs(at) > 30) { far_++; off += " " + num(p) + ":" + num((int)at); }
    }
    LOGT("out of tune by more than 30 cents:%s", far_ ? off.c_str() : " none"); check(far_ < 8, "the instruments are out of tune");
    str s; for (int p : { 0, 11, 19, 24, 33, 40, 48, 56, 73, 80, 89 }) { char b[64]; snprintf(b, sizeof b, " %d: %.3f %.3f %.3f,", p, hold[p][0], hold[p][1], hold[p][2]); s += b; } LOGT("a note after 0.1, 1 and 2.8 s:%s", s.c_str());
    for (int p : { 0, 24, 11 }) check(hold[p][2] < hold[p][0] * .6f, "dies away: " + num(p)); for (int p : { 19, 48, 56, 73, 80 }) check(hold[p][2] > hold[p][1] * .5f && hold[p][1] > .005f, "goes on: " + num(p));
}
static void musicTest() {
    double t0 = nowMs(); JUKE.open(); const double opened = nowMs() - t0; LOGT("%d songs in %d genres, the list read in %.0f ms", (int)JUKE.lib.size(), (int)JUKE.genres.size(), opened); check(JUKE.lib.size() > 3000 && opened < 100, "the songs are in the program"); if (JUKE.lib.empty()) return;
    { str few; std::map<str, int> made, files; for (auto& t : JUKE.lib) { if (t.demo) made[t.genre]++; check(!files[t.file]++, "twice: " + t.file); } for (auto& g : JUKE.genres) if (made[g.name] < 12) few += " " + g.name; check(few.empty(), "genres with less than 12 of our songs:" + few); bool sorted = true; for (size_t i = 1; i < JUKE.list.size(); i++) sorted = sorted && JUKE.lib[JUKE.list[i - 1]].genre <= JUKE.lib[JUKE.list[i]].genre; check(sorted && JUKE.list.size() == JUKE.lib.size(), "the songs are sorted by genre"); }
    t0 = nowMs(); { const Song s = JUKE.read(0); check(s.ok, "a song is unpacked"); } LOGT("a genre unpacked in %.1f ms", nowMs() - t0);
    t0 = nowMs(); GmSet set, plain; set.load(); LOGT("gm.dls: %s, %d instruments, %d waves, read in %.0f ms", set.real ? "found" : "NOT FOUND", (int)set.inst.size(), (int)set.waves.size(), nowMs() - t0); plain.load(true); check(!plain.real && plain.find(0, true) && plain.find(77, false), "there is something to play without it");
    if (set.real) { int kits = 0, gaps = 0; for (int p = 0; p < 128; p++) { const GmInst* i = set.find(p, false); if (!i || i->prog != p) gaps++; } for (auto& i : set.inst) kits += i.drum; LOGT("%d drum kits, %d of 128 instruments missing", kits, gaps); check(!gaps && kits > 5, "all instruments are there"); }
    tuneTest(set);
    // every song, 10 seconds from the middle, and its end. 8 of them at a time, on threads that wait for everybody else
    struct Both { Heard h, e; bool ok = false; }; std::vector<Both> heard(JUKE.lib.size()); const double PART = 10; { std::atomic<int> next{ 0 }; std::mutex door; std::vector<std::thread> team; for (int k = 0; k < 8; k++) team.emplace_back([&] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); for (int i; (i = next++) < (int)heard.size();) { Song s; { std::lock_guard<std::mutex> l(door); s = JUKE.read(i); } const Track& t = JUKE.lib[i]; s.gain = (float)t.level; heard[i].ok = s.ok && fabs(s.len - t.len) < .1; if (!s.ok) continue; heard[i].h = hear(s, set, s.len * .4, PART); heard[i].e = hear(s, set, std::max(0.0, s.len - 3), 9); } }); for (auto& t : team) t.join(); }
    double all = 0, secs = 0, quietest = 9, loudest = 0; int most = 0; str lo, hi_; for (size_t i = 0; i < heard.size(); i++) {
        const Track& t = JUKE.lib[i]; const Heard &h = heard[i].h, &e = heard[i].e; check(t.level > 0, "nobody has measured " + t.file); check(heard[i].ok, "can be read: " + t.file);
        all += h.ms; secs += PART; most = std::max(most, h.most); check(!h.lost && !e.lost, "numbers go wild: " + t.file); check(h.rms > .004f, "almost silent: " + t.file + num((int)(h.rms * 1e4)));   /* a quiet break may fill all of the 10 seconds */
 check(h.top < 1.02f, "too loud: " + t.file); check(!e.left, num(e.left) + " notes hang at the end of " + t.file);
        if (h.rms < quietest) { quietest = h.rms; lo = t.file; } if (h.rms > loudest) { loudest = h.rms; hi_ = t.file; }
    }
    LOGT("all songs: %.2f%% of one core, at most %d notes at once, quietest %.3f (%s), loudest %.3f (%s)", all / secs / 10, most, quietest, lo.c_str(), loudest, hi_.c_str()); check(all / secs < 60, "slow: the synthesizer");
    { const Song s = JUKE.read(0); check(hear(s, plain, 0, 10).rms > .005f, "the spare band plays"); for (int r = 0; r < NROOMKIND; r++) { const Heard h = hear(s, set, 5, 15, r); LOGT("%-7s loudest %.2f, average %.3f, %.2f%% of a core", ROOMKIND[r].name, h.top, h.rms, h.ms / 150); check(!h.lost && h.top < 1.02f && h.rms > .008f, str("the room ") + ROOMKIND[r].name); } }
    // the player itself
    const int was = GS.res; GS.binny = 1; for (auto& w : WINS) w->dead = true; frames(2); bnQuiet(); auto open = [](const char* m) { for (auto& i : icons()) if (!strcmp(i.m, m)) i.f(); frames(3); }; float buf[960]; auto sound = [&](double s) { for (int i = 0; i < s * 100; i++) mixAudio(buf, 480); };
    for (int r = NMODE - 1; r >= 0; r--) {
        GS.res = r; IN_.mx = IN_.my = 5; frames(4); const str n = "music_" + num(MODES[r].w); open("music"); shot((n + "_folder").c_str()); MusicWin* m = findW<MusicWin>(); check(m != nullptr, "the folder opens"); if (!m) return; m->go(MusicWin::GENRES, 3); m->sel = 2; shot((n + "_genres").c_str()); m->go(MusicWin::SONGS, 3, JUKE.kinds(3)[2]); m->sel = 3; check(m->inside().size() == 12, "12 songs in a genre"); shot((n + "_files").c_str()); m->up(); frames(1); check(m->level == MusicWin::GENRES && m->sel == 2, "Up goes back to the genre"); m->dead = true; frames(2);
        open("cdplayer"); PlayerWin* w = findW<PlayerWin>(); check(w != nullptr, "the player opens"); if (!w) return; check(SW == MODES[r].w && w->x >= 0 && w->y >= 0 && w->x + w->w <= SW && w->y + w->h <= SH - BAR, "it fits on the desktop"); shot((n + "_stop").c_str());
        auto click = [&](int x, int y) { IN_.mx = w->x + 4 + x; IN_.my = w->y + 24 + y; frames(1); IN_.press = IN_.down = true; frames(1); IN_.down = false; frames(1); }; const int gx = cdi::T, gy = 34, T = cdi::T;
        click(gx + 7 * T, gy + 20); check(JUKE.on(), "Play plays"); sound(12.4); frames(1); check(JUKE.pos() > 12 && JUKE.pos() < 13, "the clock runs"); check(g_cursor == CU_CONE, "the pointer is a cone"); shot((n + "_play").c_str());
        if (r < NMODE - 1) { w->dead = true; frames(2); check(!JUKE.on(), "it stops when it is closed"); continue; }
        crop("music_zoom", w->x, w->y, w->w, w->h, 2); g_timing = true; { double sum = 0; for (int i = 0; i < 100; i++) { const double a = nowMs(); T_ += 8; desktop(T_); sum += nowMs() - a; } LOGT("painting the player %.2f ms", sum / 100); check(sum / 100 < 6, "slow: the player"); } g_timing = false;
        click(gx + 8 * T + 20, gy + 20); check(!JUKE.on(), "Pause"); sound(1); const double p = JUKE.pos(); sound(1); check(JUKE.pos() == p, "a pause stops the clock"); click(gx + 8 * T + 20, gy + 20); check(JUKE.on(), "and again"); const int c0 = JUKE.cur; click(gx + 6 * T + 2 + 3 * 33, gy + 58); check(JUKE.cur != c0 && JUKE.on(), "the next track"); click(gx + 5 * T, gy + 3 * T + 20); sound(.1); check(fabs(JUKE.pos() / JUKE.len() - .5) < .05, "the slider winds");
        click(gx + 10 * T - 18, gy + 4 * T + 66); check(w->over == PlayerWin::LIST_TRACK, "the list of tracks"); IN_.mx = w->x + 200; IN_.my = w->y + 160; shot("music_list"); click(200, 100); check(w->over == PlayerWin::NOTHING, "a track is chosen from it"); click(gx + 10 * T - 18, gy + 4 * T + 16); check(w->over == PlayerWin::LIST_DISC, "the list of folders"); shot("music_folders"); key(VK_ESCAPE); frames(1); click(gx + 10 * T - 18, gy + 4 * T + 41); check(w->over == PlayerWin::LIST_GENRE, "the list of genres"); shot("music_genres"); IN_.wheel = -20; frames(1); shot("music_genres2"); click(200, 100); check(JUKE.genre >= 0 && JUKE.list.size() >= 12 && JUKE.lib[JUKE.cur].genre == JUKE.genres[JUKE.genre].name && JUKE.on(), "a genre is chosen from it, and plays"); shot("music_genre"); click(gx + 10 * T - 18, gy + 4 * T + 66); shot("music_tracks"); key(VK_ESCAPE); frames(1); w->putIn(0);
        click(gx + 5 * T, gy + 6 * T + 20); check(JUKE.mode == Jukebox::PROGRAM && w->over == PlayerWin::PAD, "Program shows the numbers"); for (int k : { 3, 0, 12 }) click(gx + k % 10 * T + 20, gy + 3 * T + k / 10 * T + 20); check(JUKE.prog.size() == 3, "three tracks are chosen"); shot("music_program"); click(gx + 9 * T + 20, gy + 6 * T + 20); check(w->over == PlayerWin::NOTHING, "EXIT"); JUKE.stop(); frames(1); click(gx + 7 * T, gy + 20);
        // a programmed list plays in its order and then stops
        JUKE.play(JUKE.prog[0]); for (int k = 0; k < 3; k++) { check(JUKE.cur == JUKE.prog[k], "the program keeps its order"); JUKE.seek(JUKE.len() - .2); sound(2); frames(2); } check(!JUKE.on(), "the program ends"); click(gx + T, gy + 6 * T + 20); check(JUKE.mode == Jukebox::CONTINUE, "back to Continue"); w->putIn(0); w->over = PlayerWin::PAD; shot("music_all"); IN_.wheel = -1; frames(1); check(w->padPage == 1, "the wheel turns the page"); JUKE.play(JUKE.list[2025]); w->padPage = 60; shot("music_far"); w->over = PlayerWin::NOTHING; w->putIn(3); JUKE.play(JUKE.list[2]); JUKE.left = true; g_box.room = 0; sound(20); frames(1); shot("music_demo"); JUKE.left = false; g_box.room = ROOM_DIRECT;
        IN_.mx = w->x + 14; IN_.my = w->y + 34; frames(1); IN_.press = true; frames(2); shot("music_menu"); MENU.open = false; w->shape(true); frames(2); shot("music_small"); crop("music_small_zoom", w->x, w->y, w->w, w->h, 3); w->shape(false);
        { CurImg q = curImg(CU_CONE, 0, 0, false); fillB(0, 0, SW, SH, 0x808080); drawCur(q, 10, 10, 8); crop("music_cone", 0, 0, 280, 280, 1); } w->putIn(0); w->dead = true; frames(2); sound(1); check(!JUKE.on(), "it stops when it is closed");
    }
    // something to listen to: test_results\*.wav
    for (const char* q : { "Bebop - ", "Polka - ", "Jungle - ", "Soft Rock - ", "Barber Beats - ", "Gabber - ", "Baroque - " }) for (int k = 0; k < (int)JUKE.lib.size(); k++) if (has(JUKE.lib[k].file, q)) { const Track& t = JUKE.lib[k]; std::vector<float> pcm; Song s = JUKE.read(k); s.gain = (float)t.level; hear(s, set, 0, 45, ROOM_DIRECT, &pcm); saveWav(t.file.substr(0, t.file.size() - 4) + ".wav", pcm); break; }
    IN_.mx = IN_.my = 5; GS.res = was; frames(3);
}
