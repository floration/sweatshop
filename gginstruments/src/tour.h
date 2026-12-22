// tour.h - gginstruments.exe --shots: works the real interface with made-up mouse and keys, checks what happened, and draws pictures
// into shots\. No window is shown and nothing is heard.
#pragma once
#include "app.h"

static bool runTour(App& a) {
    int W = 1600, H = 900, count = 0; bool ok = true; double t = 1; CreateDirectoryA("shots", 0); a.savPath = "obj\\tour.sav"; Engine& e = a.e; Ui& u = a.ui; float L[BLK], Rr[BLK];
    auto want = [&](const char* w, bool c) { LOG("%s %s", c ? "ok  " : "FAIL", w); if (!c) ok = false; };
    auto fr = [&] { t += 1 / 60.0; a.frame(t, W, H); };
    auto shot = [&](const char* n) { a.note.clear(); fr(); snprintf(a.R.shotPath, sizeof a.R.shotPath, "shots\\%02d_%s.png", ++count, n); fr(); };
    auto ir = [&] { while (e.updateIR(8, 100000)) {} e.updateIR(8, 100000); };
    auto finite = [&](float secs, float& pk) { bool f = true; pk = 0; for (int i = 0; i < secs * SR / BLK; i++) { e.block(L, Rr); for (int k = 0; k < BLK; k++) { if (!(fabsf(L[k]) < 4)) f = false; pk = tmax(pk, fabsf(L[k])); } if (i % 4 == 0) fr(); } return f; };
    auto wait = [&] { while (a.jobOn) Sleep(5); fr(); };
    auto move = [&](float x, float y) { u.dx += x - u.mx; u.dy += y - u.my; u.mx = x; u.my = y; };
    auto press = [&](float x, float y) { move(x, y); u.dx = u.dy = 0; u.pr = u.dn = true; fr(); }; auto release = [&] { u.dn = false; u.rl = true; fr(); }; auto click = [&](float x, float y) { press(x, y); release(); };
    auto away = [&] { move(PL + 6, PT + 6); u.dx = u.dy = 0; };
    auto look = [&](vec3 p, float dist, float yaw, float pit) { a.tgt = p; a.cdist = dist; a.cyaw = yaw; a.cpit = pit; };

    // every stage: loads, sounds, stays sane
    fr(); for (int s = 0; s < NSTAGE; s++) { a.loadStage(s); a.wantLevels = false; ir(); if (!e.mic.empty()) autoTrim(e, e.song, 4); e.play(true); float pk; bool f = finite(1.5f, pk); e.play(false); want(sfmt("stage \"%s\" plays, peak %.2f", STAGES[s], pk).c_str(), f && (e.mic.empty() || pk > 0.01f)); }
    for (int i = 0; i < NROOM; i++) want(sfmt("room \"%s\": %.2f s", ROOMS[i].name, roomStats(ROOMS[i].r).rt60()).c_str(), roomStats(ROOMS[i].r).rt60() >= 0);

    // the interface, by mouse and keyboard
    a.loadStage(0); a.wantLevels = false; ir(); autoTrim(e, e.song, 5); away(); fr(); const float RX = u.W - PR + 60;
    click(PL + 40, u.H - PB + 22); want("the Play button plays", e.playing); a.key(VK_SPACE, true, false); want("Space stops", !e.playing);
    click(RX, PT + 16 + 30 + 4); want("clicking the list selects the drum kit", a.sel() && a.sel()->o.kind == K_DRUMS); a.key(VK_ESCAPE, true, false); want("Escape lets go", !a.selId);
    click(RX, PT + 16 + 30 + 22 * (float)e.inst.size() + 10 + 4); want("clicking the list selects a microphone", a.selMic == 0); a.selMic = -1; away(); fr();
    { float x, y; vec3 p0 = e.mic[8].pos; a.project(p0, x, y); press(x, y); bool got = a.selMic == 8; move(x + 45, y + 10); fr(); vec3 p1 = e.mic[8].pos; release(); want("dragging a microphone moves it across the floor", got && len(p1 - p0) > 0.1f && fabsf(p1.y - p0.y) < 1e-3f);
      a.project(p1, x, y); u.shift = true; press(x, y); move(x, y - 40); fr(); release(); u.shift = false; vec3 p2 = e.mic[8].pos; want("Shift moves it up", p2.y > p1.y + 0.1f); { Engine::Lock l(e); e.mic[8].pos = p0; } a.selMic = -1; }
    { size_t nm = e.mic.size(); click(120, PT + 47); click(120, PT + 35 + 24 + 2 + 4 + 21 * 3 + 10); bool in = true; for (auto& m : e.mic) in &= m.pos.x > 0 && m.pos.x < e.room.w && m.pos.z > 0 && m.pos.z < e.room.d; want("the room list changes the room and keeps the band inside", a.preset == 3 && !memcmp(&e.room, &ROOMS[3].r, sizeof(Room)) && in && e.mic.size() == nm); }
    a.loadStage(3); a.wantLevels = false; ir(); autoTrim(e, e.song, 4); for (auto& i : e.inst) if (i->o.kind == K_ACOUSTIC) a.selId = i->id; { float pk; a.key('Z', true, false); finite(0.3f, pk); want("a key plays the selected guitar", pk > 0.005f && a.held.size() == 1); a.help = true; a.key('Z', false, false); a.help = false; want("letting go works even with a panel open", a.held.empty()); }
    { size_t n = e.inst.size(); a.key(VK_DELETE, true, false); want("Delete removes it", e.inst.size() == n - 1); a.addInst(K_TINE); a.addInst(K_ELECTRIC); a.addMic(); wait(); want("adding instruments and a microphone", e.inst.size() == n + 1 && a.selMic == (int)e.mic.size() - 1); }
    { WavOut w; w.open("obj\\tour_voice.wav", 1); std::vector<float> x(SR); for (int i = 0; i < SR; i++) x[i] = 0.3f * sinf(TAU * 220 * i / SR); const float* q = x.data(); w.write(&q, SR); w.close(); a.voiceFile("obj\\tour_voice.wav"); Inst* v = a.sel(); want("a voice file goes to the singer", v && v->o.kind == K_VOICE && ((Voice*)v->parts[0].get())->m.size() == SR); if (v) { for (auto& i : e.inst) i->o.on = i.get() == v; e.play(true); e.block(L, Rr); want("and sings when the song starts", ((Voice*)v->parts[0].get())->pos > 0); e.play(false); for (auto& i : e.inst) i->o.on = true; } }
    { std::vector<Mic> m = e.mic; Room r = e.room; size_t n = e.inst.size(); a.shots = false; a.save(); a.shots = true; e.clearScene(); bool g = a.load(); bool same = g && e.mic.size() == m.size() && e.inst.size() == n && !memcmp(&e.room, &r, sizeof(Room)); for (size_t i = 0; same && i < m.size(); i++) same = len(m[i].pos - e.mic[i].pos) < 0.01f && m[i].type == e.mic[i].type && fabsf(m[i].gain - e.mic[i].gain) < 0.01f && !strcmp(m[i].name, e.mic[i].name); want("the session saves and loads", same); a.wantLevels = false; }
    { static const u8 M[] = { 'M','T','h','d',0,0,0,6,0,0,0,1,0,96, 'M','T','r','k',0,0,0,20, 0,0xC0,0, 0,0x90,60,100, 96,0x80,60,0, 0,0x99,38,90, 48,0xFF,0x2F,0,0 }; FILE* f = fopen("obj\\tour.mid", "wb"); if (f) { fwrite(M, 1, sizeof M, f); fclose(f); } a.midiFile("obj\\tour.mid"); bool pn = false, dr = false; for (auto& v : e.song.ev) { pn |= v.kind == K_PIANO; dr |= v.kind == K_DRUMS; } want("a MIDI file becomes the song", pn && dr && fabs(e.song.ev[1].t - 0.5) < 0.01); }
    { a.loadStage(4); a.wantLevels = false; autoTrim(e, e.song, 4); a.exportSong(); std::string stamp = App::stamp(); wait(); want(("export: " + a.note).c_str(), a.note.find("Saved") == 0); int files = 0; ULONGLONG big = 0; WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA("recordings\\*.wav", &fd); std::vector<std::string> mine; if (h != INVALID_HANDLE_VALUE) { do { std::string n = std::string("recordings\\") + fd.cFileName; if (n.substr(0, stamp.size() - 2) == stamp.substr(0, stamp.size() - 2)) { files++; big = tmax(big, (ULONGLONG)fd.nFileSizeLow); mine.push_back(n); } } while (FindNextFileA(h, &fd)); FindClose(h); } want(sfmt("%d files, the mix is %.1f MB", files, big / 1e6).c_str(), files >= 5 && big > 3000000); for (auto& n : mine) DeleteFileA(n.c_str()); RemoveDirectoryA("recordings"); }

    // the sound card, with every microphone muted
    { a.loadStage(0); a.wantLevels = false; ir(); for (auto& m : e.mic) m.mute = true; e.play(true); a.audio.start(&e); for (int i = 0; i < 60 && !a.audio.ok; i++) Sleep(20); bool g = a.audio.ok; Sleep(4000); float ld = e.load; a.audio.stop(); e.play(false); if (g) want(sfmt("sound output runs, whole band costs %.0f%% of the time available", ld * 100).c_str(), ld > 0 && ld < 0.8f); else LOG("--   no sound output on this PC to test"); }

    // pictures
    auto stage = [&](int s, float from) { a.loadStage(s); a.wantLevels = false; ir(); autoTrim(e, e.song, 5); e.play(true); e.seek(from); float pk; finite(1.2f, pk); };
    away(); stage(0, 21); shot("band"); for (auto& i : e.inst) if (i->o.kind == K_DRUMS) a.selId = i->id; look(V(3.6f, .75f, 2.0f), 3.4f, 0.5f, 0.30f); shot("drums"); a.selId = 0; a.selMic = 8; look(V(3.6f, 1.35f, 5.7f), 2.4f, 0.75f, 0.12f); shot("vocal_mic"); a.selMic = -1; for (auto& i : e.inst) if (i->o.kind == K_ELECTRIC) a.selId = i->id; look(V(6.1f, .6f, 1.8f), 3.0f, -0.35f, 0.25f); shot("electric");
    a.selId = 0; look(V(1.4f, .6f, 1.7f), 3.0f, 0.55f, 0.25f); shot("bass"); look(V(5.7f, .7f, 5.1f), 2.4f, -0.4f, 0.2f); shot("acoustic"); stage(2, 8); for (auto& i : e.inst) a.selId = i->id; look(V(11.6f, .9f, 8.4f), 5.0f, 0.1f, 0.35f); shot("piano"); a.selId = 0; a.lookAtBand(); a.cdist = 26; shot("hall"); stage(3, 6); a.selMic = 2; shot("singer_guitar"); a.selMic = -1; a.addInst(K_TINE); { vec3 p = a.sel()->o.pos; look(p + V(0, .5f, 0), 2.6f, -0.9f, 0.45f); } ir(); shot("tine");
    stage(4, 4); a.setRoom(ROOMS[0].r); a.preset = 0; a.lookAtBand(); ir(); click(120, PT + 47); away(); shot("anechoic_list"); u.pid = 0; a.help = true; shot("help"); a.help = false;
    a.openCmp(); wait(); int got = 0; for (int i = 0; i < NREF; i++) got += a.ci[i].st == 1 && a.ci[i].rd.ok; LOG("     %d of %d recordings found", got, NREF); a.csel = 2; shot("compare_acoustic"); a.csel = 16; shot("compare_piano"); a.cmp = false; stage(0, 21); W = a.R.hw = 1280; H = a.R.hh = 720; a.R.dirty = true; shot("band_720p");
    // frame time from two sides, in short batches: a wide spread between best and worst means the PC was busy with something else
    LARGE_INTEGER f, b, c; QueryPerformanceFrequency(&f); const float yaws[2] = { 0.4f, -0.9f }; for (float yw : yaws) { a.cyaw = yw; double lo = 1e9, hi = 0; for (int k = 0; k < 8; k++) { QueryPerformanceCounter(&b); for (int i = 0; i < 50; i++) fr(); vkDeviceWaitIdle(a.R.dev); QueryPerformanceCounter(&c); double ms = (c.QuadPart - b.QuadPart) * 1000.0 / f.QuadPart / 50; lo = tmin(lo, ms); hi = tmax(hi, ms); } LOG("     camera %+.1f: %.2f to %.2f ms a frame at 720p", yw, lo, hi); }
    return ok;
}
