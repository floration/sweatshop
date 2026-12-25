// code.h - song codes: the whole song as one line of text, to paste to a friend. The bytes are the settings, then every page
// with paint on it, row by row: a byte below 128 is one cell, and 128 + n repeats the cell before it n + 1 more times. A
// checksum closes it, and base64 makes it safe to paste anywhere. Included once from main.cpp, after the song.
#pragma once

static const char* CODEHEAD = "GGM2:";
static const char* B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
static u8 q8(float v) { return (u8)(clampf(v, 0, 1) * 255 + 0.5f); }

static std::string songCode(const Song& s) {
    std::vector<u8> d; d.push_back((u8)s.bpm); d.push_back((u8)s.key); d.push_back((u8)s.path);
    const float F[6] = { s.swing, s.warm, s.space, s.master, s.dust, s.loose }; for (float v : F) d.push_back(q8(v));
    for (int i = 0; i < I_COUNT; i++) { d.push_back(q8(s.vol[i])); d.push_back(q8(s.tone[i])); d.push_back(s.mute[i] ? 1 : 0); }
    for (int k = 0; k < 4; k++) d.push_back((u8)s.mine[k]);
    d.push_back((u8)(s.mineScale | (s.mineSev ? 4 : 0) | (s.chain ? 8 : 0) | s.moment << 4));
    u8 mask = 0; for (int m = 0; m < MOMENTS; m++) if (momentUsed(s, m)) mask |= 1 << m;
    d.push_back(mask);
    for (int m = 0; m < MOMENTS; m++) {
        if (!(mask >> m & 1)) continue; int prev = -1, run = 0;
        for (int k = 0; k <= COLS * ROWS; k++) {
            int v = k < COLS * ROWS ? s.cell[m][k % COLS][k / COLS] & 127 : -2;
            if (v == prev && run < 128) { run++; continue; }
            if (run) d.push_back((u8)(127 + run));
            run = 0; prev = v; if (v >= 0) d.push_back((u8)v);
        }
    }
    u32 sum = 5381; for (u8 b : d) sum = sum * 33 + b;
    d.push_back((u8)sum); d.push_back((u8)(sum >> 8));
    std::string o = CODEHEAD;
    for (size_t i = 0; i < d.size(); i += 3) {
        u32 v = d[i] << 16 | (i + 1 < d.size() ? d[i + 1] << 8 : 0) | (i + 2 < d.size() ? d[i + 2] : 0);
        int n = i + 2 < d.size() ? 4 : i + 1 < d.size() ? 3 : 2; for (int k = 0; k < n; k++) o += B64[v >> (18 - 6 * k) & 63];
    }
    return o;
}
// anything can be on the clipboard, so nothing in it is trusted: out is only written once the whole code has checked out
static bool parseCode(const char* text, Song& out) {
    const char* p = strstr(text, CODEHEAD); if (!p) return false; p += strlen(CODEHEAD);
    std::vector<u8> d; u32 acc = 0; int bits = 0;
    for (; *p; p++) {
        if (*p == ' ' || *p == '\r' || *p == '\n' || *p == '\t') continue; const char* c = strchr(B64, *p); if (!c) break;
        acc = acc << 6 | (u32)(c - B64); bits += 6; if (bits >= 8) { bits -= 8; d.push_back((u8)(acc >> bits)); }
    }
    if (d.size() < 3) return false;
    size_t end = d.size() - 2, at = 0; u32 sum = 5381; for (size_t i = 0; i < end; i++) sum = sum * 33 + d[i];
    if (d[end] != (u8)sum || d[end + 1] != (u8)(sum >> 8)) return false;
    bool bad = false; auto rd = [&]() -> int { if (at >= end) { bad = true; return 0; } return d[at++]; };
    static Song t; memset(&t, 0, sizeof t); t.magic = SONG_MAGIC; t.bpm = rd(); t.key = rd(); t.path = rd();
    float* F[6] = { &t.swing, &t.warm, &t.space, &t.master, &t.dust, &t.loose }; for (float* v : F) *v = rd() / 255.0f;
    for (int i = 0; i < I_COUNT; i++) { t.vol[i] = rd() / 255.0f; t.tone[i] = rd() / 255.0f; t.mute[i] = rd() != 0; }
    for (int k = 0; k < 4; k++) t.mine[k] = rd();
    int f = rd(), mask = rd(); t.mineScale = f & 3; t.mineSev = f >> 2 & 1; t.chain = f >> 3 & 1; t.moment = f >> 4 & 3;
    for (int m = 0; m < MOMENTS && !bad; m++) {
        if (!(mask >> m & 1)) continue; int k = 0, prev = 0;
        while (k < COLS * ROWS && !bad) {
            int v = rd(), n = 1; if (v < 128) prev = v; else n = v - 127;
            while (n-- > 0) { if (k >= COLS * ROWS) return false; t.cell[m][k % COLS][k / COLS] = (u8)prev; k++; }
        }
    }
    if (bad || !songOk(t)) return false;
    memcpy(&out, &t, sizeof t); return true;
}
static bool toClipboard(const std::string& txt) {
    if (!OpenClipboard(g_hwnd)) return false;
    EmptyClipboard(); HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, txt.size() + 1); bool ok = false;
    if (h) { memcpy(GlobalLock(h), txt.c_str(), txt.size() + 1); GlobalUnlock(h); ok = SetClipboardData(CF_TEXT, h) != 0; if (!ok) GlobalFree(h); }
    CloseClipboard(); return ok;
}
static std::string fromClipboard() {
    std::string o; if (!OpenClipboard(g_hwnd)) return o;
    HANDLE h = GetClipboardData(CF_TEXT); if (h) { const char* p = (const char*)GlobalLock(h); if (p) { o.assign(p, strnlen(p, GlobalSize(h))); GlobalUnlock(h); } }
    CloseClipboard(); return o;
}
