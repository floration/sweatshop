// tests.h - part of main.cpp: self tests for the fonts and effects. They draw off-screen and leave pictures in obj\.
#pragma once

static bool savePng(const std::wstring& path, const Pic& p) {      // PNG without compression
    GdiFlush(); static uint32_t tab[256]; if (!tab[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; tab[i] = c; }
    std::string raw; raw.reserve((size_t)(p.w * 3 + 1) * p.h); for (int y = 0; y < p.h; y++) { raw += (char)0; for (int x = 0; x < p.w; x++) { uint32_t c = p.px[(size_t)y * p.w + x]; raw += (char)(c >> 16); raw += (char)(c >> 8); raw += (char)c; } }
    std::string z = "\x78\x01"; uint32_t a = 1, b = 0; for (unsigned char c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
    for (size_t i = 0; i < raw.size(); i += 65535) { size_t n = std::min<size_t>(65535, raw.size() - i); z += (char)(i + n == raw.size()); z += (char)n; z += (char)(n >> 8); z += (char)~n; z += (char)(~n >> 8); z.append(raw, i, n); }
    auto be = [](uint32_t v) { std::string s; for (int k = 24; k >= 0; k -= 8) s += (char)(v >> k); return s; }; z += be(b << 16 | a);
    std::string out("\x89PNG\r\n\x1a\n", 8);
    auto chunk = [&](const char* t, const std::string& d) { std::string s = std::string(t, 4) + d; uint32_t c = ~0u; for (unsigned char q : s) c = tab[(c ^ q) & 255] ^ (c >> 8); out += be((uint32_t)d.size()) + s + be(~c); };
    chunk("IHDR", be(p.w) + be(p.h) + std::string("\x08\x02\x00\x00\x00", 5)); chunk("IDAT", z); chunk("IEND", "");
    FILE* f = _wfopen(path.c_str(), L"wb"); if (!f) return false; fwrite(out.data(), 1, out.size(), f); fclose(f); return true;
}

static void testFonts(const std::wstring& dir) {
    double t0 = nowMs(); const auto& L = fontgen::list(); tlog("font list: %zu fonts in %zu collections, %.1f ms\n", L.size(), fontgen::groups().size(), nowMs() - t0);
    const int CW = 400, RH = 34, COLS = 4, ROWS = 42; Pic P(CW * COLS, RH * ROWS); int cell = 0, sheet = 0, bad = 0; double worst = 0, total = 0, sum[8] = {}; std::string worstName; size_t bytes = 0;
    auto flush = [&] { if (!cell) return; savePng(dir + L"fonts" + std::to_wstring(sheet++) + L".png", P); cell = 0; };
    for (int i = 0; i < (int)L.size(); i++) {
        if (!genPresent(i)) { tlog("  %s isn't in this build\n", L[i].name.c_str()); continue; }
        if (!cell) fillRect(P.dc, 0, 0, P.w, P.h, RGB(255, 255, 255));
        char fam[32]; snprintf(fam, sizeof fam, "ggtest%d", i); double a = nowMs(); auto b = genBytes(i, 0, nullptr, fam); double ms = nowMs() - a; total += ms; sum[L[i].kind] += ms; bytes += b.size(); if (ms > worst) { worst = ms; worstName = L[i].name; }
        HANDLE h = addFontBytes(b); if (!h) { tlog("FAIL %s: Windows won't load it (%zu bytes)\n", L[i].name.c_str(), b.size()); bad++; continue; }
        std::wstring face(fam, fam + strlen(fam)); int c = pixelCells(face.c_str()); int px = snapPx(18, c);
        HFONT f = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, c ? NONANTIALIASED_QUALITY : ANTIALIASED_QUALITY, 0, face.c_str()); SelectObject(P.dc, f);
        wchar_t got[64] = {}; GetTextFaceW(P.dc, 64, got); if (face != got) { tlog("FAIL %s: Windows uses %ls instead\n", L[i].name.c_str(), got); bad++; }
        wchar_t all[95]; WORD gi[95]; int miss = 0; std::string which; for (int k = 0; k < 95; k++) all[k] = (wchar_t)(32 + k); GetGlyphIndicesW(P.dc, all, 95, gi, GGI_MARK_NONEXISTING_GLYPHS); for (int k = 0; k < 95; k++) if (gi[k] == 0xFFFF) { miss++; which += (char)all[k]; }
        if (miss) tlog("  %s: %d of 95 characters missing: %s\n", L[i].name.c_str(), miss, which.c_str());
        TEXTMETRICW tm; GetTextMetricsW(P.dc, &tm); int x = cell % COLS * CW, y = cell / COLS * RH; RECT r = { x + 4, y, x + CW - 4, y + RH }; std::wstring s(L[i].name.begin(), L[i].name.end()); s += L" gjQ&@ 0369 {a;b}";
        SetBkMode(P.dc, TRANSPARENT); SetTextColor(P.dc, c ? RGB(0, 60, 160) : RGB(0, 0, 0)); ExtTextOutW(P.dc, r.left, y + (RH - tm.tmHeight) / 2, ETO_CLIPPED, &r, s.c_str(), (UINT)s.size(), nullptr);
        SelectObject(P.dc, GetStockObject(SYSTEM_FONT)); DeleteObject(f); RemoveFontMemResourceEx(h);
        if (++cell == COLS * ROWS) flush();
    }
    flush();
    for (int k = 0; k < 7; k++) tlog("  kind %d: %.0f ms\n", k, sum[k]);
    // the other cuts, a few of each
    for (int i = 0; i < (int)L.size(); i++) if (L[i].kind == fontgen::SMITH && i % 7 == 0) for (int c = 1; c < 5; c++) { HANDLE h = addFontBytes(genBytes(i, c, nullptr, "ggcut")); if (!h) { tlog("FAIL %s %s\n", L[i].name.c_str(), fontgen::CUTS[c]); bad++; } else RemoveFontMemResourceEx(h); }
    tlog("%s fonts: %.0f ms for all, slowest %s %.0f ms, %.1f MB made\n", bad ? "FAIL" : "PASS", total, worstName.c_str(), worst, bytes / 1048576.0);
}

static void sampleDoc() {
    newDoc();
    replaceSel("Shopping list\r\n\teggs, milk and 2 loaves of bread\r\n\tcoffee (the good one!)\r\n\r\nThe quick brown fox jumps over the lazy dog. "
               "Pack my box with five dozen liquor jugs, then type 0123456789 and some symbols: @ # $ % & * ( ) [ ] { } < > / \\ = + - _ ; : ' \" ? !\r\n\r\n"
               "caf\xC3\xA9  na\xC3\xAFve  \xE4\xB8\xAD\xE6\x96\x87  \xCE\xB1\xCE\xB2\xCE\xB3  \xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82\r\n\r\nTo do\r\n1. fix the search\r\n2. import all the fonts\r\n3. and the effects\r\n", K_OTHER);
}
static void showPart(Pic& to, int x, int y, int w, int h) { Pic a(g_clientW, g_clientH); paint(a.dc); BitBlt(to.dc, x, y, w, h, a.dc, 0, 0, SRCCOPY); }
static int fontNamed(const char* n) { const auto& L = fontgen::list(); for (int i = 0; i < (int)L.size(); i++) if (L[i].name == n) return i; return -1; }
static void testEditorFonts(const std::wstring& dir) {
    sampleDoc(); bool ok = true; int k = 0; Pic P(1640, 1875); fillRect(P.dc, 0, 0, P.w, P.h, RGB(128, 0, 128));
    for (const char* n : { "Determination", "Minecraftia", "Early GameBoy", "Vesper", "Glamorous", "Redline", "Butterknife", "Slipstream", "Dear Friend", "Blob Grid" }) {
        int i = fontNamed(n); if (i < 0 || !useGen(i, 0)) { tlog("FAIL editor font %s\n", n); ok = false; continue; }
        fontChanged(); g_set.wrap = 1; if (!checkLayout(n)) ok = false;
        // a click in the middle of any letter has to land on that letter
        VIter it; it.at(0); do { u64 a = it.a(), b = it.b(); for (u64 p = a; p < b; p = nextPos(p)) { int x0 = colOf(it, p), x1 = colOf(it, nextPos(p)); if (x1 > x0 + 1 && posAtCol(it, (x0 * 3 + x1) / 4.0) != p) { tlog("FAIL %s: click on %llu\n", n, (unsigned long long)p); ok = false; p = b; break; } } } while (it.next() && ok);
        g_anchor = 20; g_caret = 60; tlog("  %s: %d px, %d pixels per em, line %d px\n", n, g_fontPx, g_fontCells, g_lineH); showPart(P, k % 2 * 820, k / 2 * 375, 810, 365); k++;
    }
    savePng(dir + L"editor_fonts.png", P);
    int z0 = g_fontPx; setZoom(g_zoom + 10); int z1 = g_fontPx; setZoom(g_zoom - 10); if (z1 <= z0 || g_fontPx != z0) { tlog("FAIL zoom %d %d %d\n", z0, z1, g_fontPx); ok = false; } setZoom(100);
    // the font window itself, drawn into a picture without ever being shown
    g_set.cut = 0; for (int dark = 0; dark < 2; dark++) {
        g_set.dark = dark; useGen(fontNamed("Determination"), 0); fontChanged(); pickOpen(false); RECT r; GetWindowRect(PK.dlg, &r); Pic W(r.right - r.left, r.bottom - r.top);
        ShowWindow(PK.dlg, SW_SHOWNOACTIVATE); RedrawWindow(PK.dlg, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW); for (int k = 0; k < 6; k++) { MSG q; while (PeekMessageW(&q, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&q); Sleep(20); } PrintWindow(PK.dlg, W.dc, 0); savePng(dir + (dark ? L"picker_dark.png" : L"picker.png"), W); pickClose();
    }
    g_set.dark = 0; dropGen(); g_set.face = L"Consolas"; fontChanged(); tlog("%s editor with imported fonts\n", ok ? "PASS" : "FAIL"); newDoc();
}

// every effect once, each on its own tile of a contact sheet: does its shader compile, and does it change the page?
static void testEffects(const std::wstring& dir, const std::wstring& part) {
    const bool text = part == L"text", fill = part == L"paint", look = part == L"look", pic = part.compare(0, 3, L"pic") == 0; int quarter = pic && part.size() > 3 ? part[3] - L'0' : 0;
    const int n = text ? (int)fxList(300).v.size() : fill ? NPAINT : look ? (int)fxList(302).v.size() : funt::count(), W = g_clientW, H = textH();
    const int CW = text || fill ? 400 : 440, CH = text ? 100 : fill ? 60 : 270, COLS = 4, PER = text || fill ? 60 : 16; int bad = 0, cell = 0, sheet = 0; double t0 = nowMs(), worst = 0; std::string worstName;
    Pic P(CW * COLS, (CH + 16) * ((PER + COLS - 1) / COLS)), page(W, g_clientH), plain(W, g_clientH);
    auto flush = [&] { if (cell) savePng(dir + part + L"_" + std::to_wstring(sheet++) + L".png", P); cell = 0; };
    newDoc(); if (text || fill) replaceSel("Fire and Ice 2026!\r\nquick brown fox, jumps\r\n", K_OTHER); else { sampleDoc(); g_caret = g_anchor = 0; }
    g_caretOn = false; if (text || fill) setZoom(200);
    paint(plain.dc);
    for (int i = 0; i < n; i++) {
        if (pic && i % 4 != quarter) continue;
        std::string name = text ? fxList(300).v[i].name : fill ? PAINTS[i] : look ? fxList(302).v[i].name : picName(i); double a = nowMs();
        if (pic) {
            std::vector<uint32_t> px(plain.px, plain.px + (size_t)W * H); int w = W, h = H; picRun(i, 7, px, w, h); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
            SetStretchBltMode(page.dc, HALFTONE); StretchDIBits(page.dc, 0, 0, W, H, 0, 0, w, h, px.data(), &bi, DIB_RGB_COLORS, SRCCOPY); if (w != W || h != H) tlog("  %s made %d x %d out of %d x %d\n", name.c_str(), w, h, W, H);
        } else {
            g_set.fx = text ? "text:" + fxList(300).v[i].id : fill ? std::string("paint:") + PAINTS[i] : ""; g_set.look = look ? "look:" + fxList(302).v[i].id : ""; fxResolve();
            bool ok = fxContent(W, H); for (int k = 0; ok && k < (look ? 12 : 1); k++) ok = fxFrame(look ? 1.9 + k * 0.016 : 1.7);
            unsigned e = G.rc ? glGetError() : 0; if (!ok || e) { tlog("FAIL %s: gl error %x\n%s\n", name.c_str(), e, G.err.c_str()); bad++; if (G.failed) break; continue; }
            BitBlt(page.dc, 0, 0, W, H, g_fxOut->dc, 0, 0, SRCCOPY);
        }
        GdiFlush(); double ms = nowMs() - a; if (ms > worst) { worst = ms; worstName = name; }
        size_t diff = 0, flat = 0; for (size_t k = 0; k < (size_t)W * H; k++) { diff += (page.px[k] ^ plain.px[k]) << 8 ? 1 : 0; flat += (page.px[k] ^ page.px[0]) << 8 ? 1 : 0; }
        if (!diff || !flat) { tlog("FAIL %s: %s\n", name.c_str(), !diff ? "changes nothing" : "the page is one flat color"); if (!fill || i) bad++; }
        if (!cell) fillRect(P.dc, 0, 0, P.w, P.h, RGB(90, 90, 90));
        int x = cell % COLS * CW, y = cell / COLS * (CH + 16); SetStretchBltMode(P.dc, HALFTONE);
        if (text || fill) BitBlt(P.dc, x, y + 16, CW - 4, CH - 2, page.dc, 0, 0, SRCCOPY); else StretchBlt(P.dc, x, y + 16, CW - 4, CH - 2, page.dc, 0, 0, W, H, SRCCOPY);
        SelectObject(P.dc, g_uiFont); SetBkMode(P.dc, TRANSPARENT); SetTextColor(P.dc, RGB(255, 255, 255)); std::wstring s = wide(name); TextOutW(P.dc, x + 4, y, s.c_str(), (int)s.size()); if (++cell == PER) flush();
    }
    flush();
    if (!pic && !G.failed && bad < n) {     // a full page of small text, and how fast it runs
        setZoom(100); newDoc(); std::string s; for (int k = 0; k < 60; k++) s += "Pack my box with five dozen liquor jugs, then type " + std::to_string(k * 7919) + " more words while the quick brown fox watches from the hill over there.\r\n"; replaceSel(s, K_OTHER); g_caret = g_anchor = g_top = 0; g_caretOn = false;
        g_set.fx = text ? "text:fire" : fill ? "paint:Rainbow" : ""; g_set.look = look ? "look:worntape" : ""; fxResolve(); double d0 = 0, a = nowMs(); fxContent(W, H); fxFrame(1);double b = nowMs(); for (int k = 0; k < 10; k++) { fxContent(W, H); fxFrame(1.1); } double c = b + (nowMs() - b) / 10; { std::vector<RowText> rows; double q = nowMs(); paint(g_fxBase->dc, P_BASE, &rows); double q1 = nowMs(); if (text) fxWords(rows, false); double q2 = nowMs(); fxFrame(1.15); tlog("  parts of a key press: page %.1f, words %.1f, frame %.1f ms\n", q1 - q, q2 - q1, nowMs() - q2); } d0 = nowMs(); for (int k = 0; k < 60; k++) fxFrame(1.2 + k * 0.016); double d = nowMs();
        tlog("  full page %d x %d: first %.1f ms, after a key press %.1f ms, moving %.2f ms a frame (%d words, %d different)\n", W, H, b - a, c - b, (d - d0) / 60, (int)g_words.size(), (int)g_tiles.size()); savePng(dir + part + L"_page.png", *g_fxOut);
        tlog("  graphics card: %s\n", (const char*)glGetString(0x1F01));
        // the way the window does it, then off again
        HDC dc = GetDC(g_hwnd); fxPaint(dc); ReleaseDC(g_hwnd, dc); fxSet("", ""); if (G.rc || !g_tiles.empty() || g_fxBase) { tlog("FAIL turning effects off leaves things behind\n"); bad++; }
    }
    if (pic && quarter == 0) {    // the background thread, end to end
        fxSet("", std::string("funt:") + funt::name(17)); g_caretOn = true; HDC dc = GetDC(g_hwnd); fxPaint(dc); picStart(); double a = nowMs(); MSG m; while (g_picBusy && nowMs() - a < 20000) { while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m); Sleep(2); }
        Pic t(W, g_clientH); fxPaint(t.dc); ReleaseDC(g_hwnd, dc); if (!g_picDone || g_picNext) { tlog("FAIL picture effect in the window (done %d, waiting %d)\n", g_picDone, g_picNext != nullptr); bad++; } savePng(dir + L"pic_window.png", t); fxSet("", "");
    }
    { fxMenuOpen(); int subs = GetMenuItemCount(g_fxMenu); if (subs < 9) { tlog("FAIL effects menu has %d entries\n", subs); bad++; } }
    tlog("%s %ls effects: %d, %d bad, %.1f s, slowest %s %.0f ms\n", bad ? "FAIL" : "PASS", part.c_str(), pic ? (n + 3 - quarter) / 4 : n, bad, (nowMs() - t0) / 1000, worstName.c_str(), worst);
}
