// skywin.h - the window that shows the skies of the game and puts one on the map
#pragma once
#include "gamewin.h"

static std::string g_skyFind; static int g_skyScroll = 0; static bool g_skyToCur = false;
static void openSky() { A.modal = MO_SKY; A.look = false; g_skyToCur = true; if (!g_skyOn) { g_skyOn = true; g_rev++; saveConfig(); } if (A.view) setView(0); }
static int sideWinH() { return std::min(560, ui.h - 60); }
static int aiWinH();
static bool sideWin() { return A.modal == MO_MODELS || A.modal == MO_SKY || A.modal == MO_AI; }   // windows that leave the 3D view usable
static bool overSideWin(int mx, int my) { return mx >= LEFTW + 8 && my >= TOPH + 8 && mx < LEFTW + 8 + (A.modal == MO_AI ? 435 : 335) && my < TOPH + 8 + (A.modal == MO_AI ? aiWinH() : sideWinH()) + 5; }
static void winSky() {
    const int H = sideWinH(), g = g_save.game; int x, y; if (!window(330, H, std::string("Skies of ") + GAME[g], x, y, LEFTW + 8, TOPH + 8)) return; const int w = 310, y1 = y - 26 + H; skyList(); const int cur = skyCurrent();
    if (ui.edit(x, y, w, g_skyFind, true, "Search")) g_skyScroll = 0; y += 21; std::vector<int> ix; { std::string q = lower(g_skyFind); for (size_t i = 0; i < g_skies.size(); i++) if (q.empty() || g_skies[i].id.find(q) != std::string::npos) ix.push_back((int)i); }
    const bool spin = g == G_Q2; const int foot = 96 + (spin ? 21 : 0), lh = y1 - y - foot, cw = 149, ch = THH + 17; ui.bevel(x, y, w - 12, lh, true, U_PAPER); if (ui.over(x, y, w, lh)) g_skyScroll -= ui.in.wheel * 48; const int rows = ((int)ix.size() + 1) / 2; if (g_skyToCur) { g_skyToCur = false; for (size_t i = 0; i < ix.size(); i++) if (ix[i] == cur) g_skyScroll = (int)i / 2 * ch - (lh - ch) / 2; } ui.scrollbar(x + w - 11, y, lh, rows * ch + 2, lh - 2, g_skyScroll);
    const int cx0 = ui.cx0, cy0 = ui.cy0, cx1 = ui.cx1, cy1 = ui.cy1; ui.clip(x + 1, y + 1, w - 14, lh - 2); int todo = 1;
    if (ix.empty()) { int ty = ui.para(x + 7, y + 8, w - 30, !g_skies.empty() ? "Nothing with that name." : !GI.there && !shaderSkies(g) && g == G_Q1 ? "No skies yet. Pick the folder of the game in the Settings, or add a WAD that has a sky texture." : !GI.there ? "The skies come from the files of the game. Pick its folder in the Settings first." : "The game's folder has no skies in it.", U_DIM); if (g_skies.empty() && !GI.there && ui.button(x + 7, ty + 6, 90, 19, "Settings")) { openSettings(); return; } }
    for (int i = std::max(0, g_skyScroll / ch * 2); i < (int)ix.size(); i++) {
        const int cx = x + 1 + i % 2 * cw, cy = y + 1 + i / 2 * ch - g_skyScroll; if (cy > y + lh) break; const int k = ix[i]; if (!g_skies[k].thumbed) { if (todo-- > 0) skyThumb(k); else A.wantFrame = true; } const Sky& s = g_skies[k]; const bool on = k == cur, ho = ui.over(cx, cy, cw, ch); if (on || ho) ui.rect(cx, cy, cw, ch, on ? U_TITLE : U_HOVER);
        if (s.thumb.size() == (size_t)THW * THH) { for (int j = 0; j < THH; j++) for (int q = 0; q < THW; q++) ui.dot(cx + 1 + q, cy + 2 + j, s.thumb[(size_t)j * THW + q]); } else { ui.rect(cx + 1, cy + 2, THW, THH, U_HOLE); if (s.thumbed) ui.text(cx + 10, cy + 36, "Pictures missing", U_GTXT); }
        std::string n = s.name; while (UI::textW(n) > cw - 8 && n.size() > 6) n = "..." + n.substr(n[0] == '.' ? 5 : 2); ui.text(cx + 3, cy + THH + 5, n, on ? U_WHITE : U_INK); if (ho) ui.tip = s.name; if (ui.hit(cx, cy, cw, ch)) { if (s.state == 2) say("The pictures of %s are not there", s.name.c_str()); else skyPick(k); }
    }
    ui.cx0 = cx0; ui.cy0 = cy0; ui.cx1 = cx1; ui.cy1 = cy1; y += lh + 5;
    if (ui.toggle(x, y, 110, "Show the sky", g_skyOn, "Off: sky faces show their plain texture")) { g_rev++; saveConfig(); } if (ui.toggle(x + 116, y, 80, "Moving", g_skyMove, "Clouds drift and layers turn as in the game")) saveConfig(); if (ui.button(x + 200, y - 2, 110, 19, "On the selection", false, "Turns the selected faces or brushes into sky")) skyOnSel(); y += 21;
    if (spin) { double d = atof(getKey(*M.en[0], "skyrotate").c_str()); if (ui.num(x, y, 150, "Turns", d, 1, -360, 360, "Degrees per second, 0 stands still")) { pushUndo("sky"); setKey(edE(0), "skyrotate", d ? num(d) : ""); } std::string a = getKey(*M.en[0], "skyaxis"); ui.text(x + 160, y + 4, "Around", U_DIM); if (ui.edit(x + 206, y, 104, a, false, "0 0 1")) { pushUndo("sky"); setKey(edE(0), "skyaxis", a); } y += 21; }
    ui.para(x, y + 2, w, g == G_CD ? "Cocaine Diesel draws the same sky over every map, wherever there is nothing." : keySkies(g) ? std::string("The map keeps it in the ") + skyKey(g) + " key of worldspawn." : g == G_Q1 ? "A sky texture goes onto the sky faces. Six pictures go into the sky key, for newer engines." : "The shader goes onto every sky face of the map.", U_DIM);
    ui.text(x, y1 - 21, std::to_string(ix.size()) + (ix.size() == 1 ? " sky, " : " skies, ") + std::to_string(skyFaces()) + " sky faces", U_DIM); if (ui.button(x + w - 70, y1 - 26, 70, 19, "Done")) A.modal = MO_NONE;
}
