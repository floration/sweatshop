// app_x.h - what the wall does for the table modes: phones, keygens, text screens, teletext and cursors. Included inside struct App.
#pragma once
    // one set of dice for each of them: five selects (0 is mixed) and the ticks of the second list
    int xsel[NMODE - 6][5] = {}; std::vector<u8> xgrp[NMODE - 6]; bool xm() const { return mode >= 6; } const XMode& xx() const { return xmode(mode); }
    static int groupN(const XMode& m) { if (m.gf == R_OBJ) return IC_COUNT; for (auto& q : m.f) if (q.f == m.gf) return (int)q.v.size(); return 0; }
    static std::string groupName(const XMode& m, int i) { if (m.gf == R_OBJ) return IC_NAMES[i]; for (auto& q : m.f) if (q.f == m.gf) return q.v[i]; return ""; }
    std::vector<u8>& xticks() { auto& v = xgrp[mode - 6]; if (v.empty()) v.assign(groupN(xx()), 1); return v; }
    void xLeft(int x, int y, int iw, int bottom, const std::function<void(std::vector<u8>&, int, int, int)>& all) {
        if (mode == 20) { y = picHead(x, y, iw); if (mode != 20) return; } if (mode == 23) y = wpHead(x, y, iw);
        const XMode& m = xx(); const int k0 = this->k0(), k1 = this->k1(), gn = groupN(m); auto& gv = xticks(); rowH = clampv((bottom - y - leftScroll - 216) / ((k1 - k0 + 1) / 2 + (gn + 1) / 2), 11, 16); int yy = y; head(x, y, iw, "Kinds"); kindsA(yy); all(opt.kinds, yy, k0, k1); toggles(x, y, iw, opt.kinds, [](int i) { return std::string(KD_NAMES[i]); }, "kind", k0, k1);
        yy = y; head(x, y, iw, m.group); ticksA(7, x + iw + 10, yy, { m.gf }, [&](const Recipe& r) { return !fieldUsed(r, m.gf) || (m.gf == R_OBJ ? thingOn(gv, r) : r[m.gf] >= (int)gv.size() || gv[r[m.gf]] != 0); }); all(gv, yy, 0, gn); toggles(x, y, iw, gv, [&](int i) { return groupName(m, i); }, "one", 0, gn); y = wordsA(x, y, iw, m.hint) + 2; head(x, y, iw, "The dice");
        for (int i = 0; i < 5; i++) { static std::vector<std::string> L[NMODE - 6][5]; static std::string N[NMODE - 6][5]; auto& l = L[mode - 6][i]; if (l.empty()) { l.push_back("mixed"); for (auto& q : m.f) if (q.f == m.sel[i]) { for (auto& s : q.v) l.push_back(s); std::string n = *q.name ? q.name : R_NAMES[q.f]; n[0] = (char)toupper((u8)n[0]); N[mode - 6][i] = n; } } selectA(i, x, y, 78, iw, N[mode - 6][i].c_str(), xsel[mode - 6][i], l, { m.sel[i] }); y += 17; }
        y += 2; leftEnd = y;
    }
    // the selected one with a knob on another value: what a new kind needs is rolled, always the same way, so the thumbnail does not lie
    Recipe xWith(int f, int v) {
        const Recipe& s = sel->r; Recipe r = s; r[f] = v; for (int k = 0; k < R_N; k++) r[k] = clampv(r[k], 0, fieldCount(r, k) - 1); if (v == s[f]) return r; const XMode& m = xOf(r[R_KIND]); Rng g((u64)v * 977 + r[R_SEED] + 1); RollOpts o; for (auto& w : split(words, ',')) { std::string t = trim(w); if (!t.empty()) o.words.push_back(t); }
        if (f != R_KIND && f != R_LAYOUT) { if (m.moves(r) && !m.moves(s)) for (int k : { R_FRAMES, R_DELAY }) if (!lock[k] && FRAMES[r[R_FRAMES]] < 4) rollXField(r, k, o, g); return r; }
        for (auto& q : m.f) { const int k = q.f; if (k == R_KIND || k == R_LAYOUT || lock[k] || !fieldUsed(r, k)) continue; if (!fieldUsed(s, k)) rollXField(r, k, o, g); } const bool more = m.words(r) > m.words(s); if (!lock[R_N] && f == R_KIND && (more || r.text.empty())) { const std::string t = r.text; m.text(r, o, g); if (m.words(s)) r.text = t; } return r;
    }
    // ---- files next to the gif, the way each of these really traveled
    static bool put(const std::wstring& f, const std::string& s) { return writeFile(f, std::vector<u8>(s.begin(), s.end())); }
    static std::string saveMore(const Recipe& r, const std::wstring& gif) {   // says what it wrote, "!" when something went wrong
        Words own_; own_.e = &r.edits; WordsOn on_(&own_); const std::wstring b = gif.substr(0, gif.size() - 4); bool ok = true; std::string s; switch (kindMode(r[R_KIND])) {
        case 6: if (phSaves(r)) { ok = writeFile(b + (r[R_KIND] == KD_P_LOGO ? L".ngg" : L".wbmp"), r[R_KIND] == KD_P_LOGO ? phNgg(r) : phWbmp(r)); s = r[R_KIND] == KD_P_LOGO ? ".ngg" : ".wbmp"; } else if (r[R_KIND] == KD_P_RING) { const Tune t = phTune(r); ok = writeFile(b + L".wav", tuneWav(t, true)) && put(b + L".txt", tuneRtttl(t, r.text)); s = ".wav and the ring tone as text"; } break;
        case 7: if (r[R_X6]) { ok = writeFile(b + L".wav", tuneWav(makeTune(r[R_X6], r[R_SEED]))); s = ".wav"; } break;
        case 8: ok = writeFile(b + L".ans", anAns(r)); s = ".ans"; if (r[R_KIND] == KD_A_NFO || r[R_KIND] == KD_A_DIZ) { ok &= writeFile(b + (r[R_KIND] == KD_A_NFO ? L".nfo" : L".diz"), anNfo(r)); s += r[R_KIND] == KD_A_NFO ? " and .nfo" : " and .diz"; } break;
        case 10: ok = cuSave(r, b, cuFolder(r)); s = "a folder with 15 cursors"; break;
        case 12: ok = writeFile(b + L".ngg", lgNgg(r)) && writeFile(b + L".wbmp", lgWbmp(r)); s = ".ngg and .wbmp"; break;
        case 13: ok = put(b + L".html", hpHtml(r)); s = "a real .html"; break;
        case 14: if (r[R_X6]) { ok = writeFile(b + L".wav", tuneWav(makeTune(r[R_X6], r[R_SEED]))); s = "its tune as .wav"; } break;
        case 19: ok = thSave(r, b, themeName(r)); s = "a folder Windows can install"; break;
        case 20: if (r[R_KIND] == KD_UP + 1) { ok = writeFile(b + L".ngg", upNgg(r)); s = ".ngg"; } break;
        case 21: ok = put(b + L".txt", asPlain(r)); s = "the characters as .txt"; break;
        case 29: ok = wpFile(laSheet(r), b + L"_sheet.png", WF_PNG); s = "a page to print and cut"; break;
        case 31: ok = put(b + L".svg", inkSvg(r)) && inkPng(r, b + L".png"); s = "an .svg and a big .png with nothing behind it"; break;
        case 22: ok = writeFile(b + L".bmp", btBmp(r)); s = ".bmp"; break; } return ok ? s : "!";
    }
    static std::string cuFolder(const Recipe& r) { std::string o; for (char c : r.text) if (isalnum((u8)c) || c == ' ' || c == '-') o += c; o = trim(o.substr(0, 40)); return o.empty() ? "ggeocities" : o; }
    static std::string themeName(const Recipe& r) { return cuFolder(r); }
    // ---- a keygen without its music would only be half of one
    std::vector<u8> tuneBytes; Recipe tuneR; bool playing = false;
    static bool hasTune(const Recipe& r) { return kindMode(r[R_KIND]) == 7 || kindMode(r[R_KIND]) == 14 ? r[R_X6] != 0 : r[R_KIND] == KD_P_RING; }
    void stopTune() { if (playing) PlaySoundW(0, 0, 0); playing = false; }
    void toggleTune() {
        if (!sel || !hasTune(sel->r)) { say(sel && kindMode(sel->r[R_KIND]) == 7 ? "This one came without a tune, pick one under \"tune\"" : "Click a keygen or a ring tone first"); return; } if (playing) { stopTune(); say("Quiet again"); return; }
        tuneR = sel->r; const bool ph = tuneR[R_KIND] == KD_P_RING; stopTune(); tuneBytes = ph ? tuneWav(phTune(tuneR), true) : tuneWav(makeTune(tuneR[R_X6], tuneR[R_SEED])); playing = mute || PlaySoundW((LPCWSTR)tuneBytes.data(), 0, SND_MEMORY | SND_ASYNC | SND_NODEFAULT | (ph ? 0 : SND_LOOP)); say(playing ? "Playing. T turns it off" : "No sound device");
    }
    void keepTune() { if (!playing) return; if (!sel || !hasTune(sel->r)) stopTune(); else if (sel->r[R_X6] != tuneR[R_X6] || sel->r[R_SEED] != tuneR[R_SEED] || sel->r[R_KIND] != tuneR[R_KIND]) { stopTune(); toggleTune(); } } bool mute = false;
    // ---- worlds have genes, so they can have children
    static void relative(Recipe& r, const Recipe& like, Rng& g) { const auto turn = [&] { r.text2 = dnaText(dnaMutant(dnaOf(like.text2), g)); }; turn(); emLive(r, turn); }
    void mutate() { if (!sel) { say("Click a world first"); return; } sel->r.text2 = dnaText(dnaMutant(dnaOf(sel->r.text2), rng)); edited(R_N); say("Changed a gene or two"); }
    // ---- a set of pointers: worn over the wall, or given to Windows
    bool wearing = false; Recipe worn; HCURSOR hc[3] = {}; bool overGif = false;
    static HCURSOR loadCur(const Recipe& r, int role) { wchar_t d[MAX_PATH], f[MAX_PATH]; if (!GetTempPathW(MAX_PATH, d) || !GetTempFileNameW(d, L"ggc", 0, f)) return 0; HCURSOR c = 0; if (writeFile(f, cuRoleMoves(r, role) ? cuAni(r, role) : cuFile(cuDraw(r, role, 0)))) c = LoadCursorFromFileW(f); DeleteFileW(f); return c; }
    void takeOff() { wearing = false; SetCursor(LoadCursorW(0, (LPCWSTR)IDC_ARROW)); for (auto& c : hc) { if (c) DestroyCursor(c); c = 0; } }
    void wear() { if (wearing && sel && sameR(worn, sel->r)) { takeOff(); say("The old pointer is back"); return; } takeOff(); if (!sel) return; static const int R_[] = { CR_ARROW, CR_HAND, CR_WAIT }; for (int i = 0; i < 3; i++) hc[i] = loadCur(sel->r, R_[i]); worn = sel->r; wearing = hc[0] != 0; say(wearing ? "Wearing it inside this window" : "That did not load"); }
    HCURSOR cursorNow() const { if (!wearing || !hc[0]) return 0; return busy > 0 && !wallReady && hc[2] ? hc[2] : overGif && hc[1] ? hc[1] : hc[0]; } bool wallReady = true;
    void installSet() {   // adds the scheme to the list of the mouse settings and opens them; nothing changes until it is picked there
        if (!sel) return; std::wstring gif = saveGif(sel); if (gif.empty()) { say("That did not save"); return; } const std::wstring dir = gif.substr(0, gif.size() - 4); std::wstring v; for (int k = 0; k < CR_COUNT; k++) v += (k ? L"," : L"") + dir + L"\\" + widen(cuName(sel->r, k)); const std::string n = cuFolder(sel->r); HKEY h; bool ok = RegCreateKeyExW(HKEY_CURRENT_USER, L"Control Panel\\Cursors\\Schemes", 0, 0, 0, KEY_SET_VALUE, 0, &h, 0) == ERROR_SUCCESS;
        if (ok) { ok = RegSetValueExW(h, widen(n).c_str(), 0, REG_EXPAND_SZ, (const BYTE*)v.c_str(), (DWORD)((v.size() + 1) * 2)) == ERROR_SUCCESS; RegCloseKey(h); } if (ok) ShellExecuteW(0, L"open", L"control.exe", L"main.cpl,,1", 0, SW_SHOW); say(ok ? "Pick \"" + n + "\" in the list of schemes" : "Windows did not take it");
    }
