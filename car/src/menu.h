// menu.h - the F1 tuning menu over the tweak registry: pages, keyboard + mouse editing, save/load.
#pragma once
#include "tweak.h"
#include "ui.h"

struct Menu { bool open = false; int page = 0, sel = 0, scroll = 0; float msgT = 0; char msg[96] = ""; int dragRow = -1; };
static Menu g_menu;

static const float MX = 6, MY = 6, MW = 318, MH = 348, ROW = 13, LIST_Y = 62;
static const int VISIBLE = 16;

static void menuFlash(const char* s) { snprintf(g_menu.msg, sizeof g_menu.msg, "%s", s); g_menu.msgT = 2.5f; }
static std::vector<int> menuRows() { std::vector<int> r; for (int i = 0; i < (int)g_tweaks.size(); i++) if (!strcmp(g_tweaks[i].page, g_pages[g_menu.page])) r.push_back(i); return r; }

// returns true when the key was used by the menu
static bool menuKey(int vk) {
    Menu& m = g_menu;
    if (vk == VK_F1) { m.open = !m.open; return true; }
    if (vk == VK_F5) { menuFlash(twSave() ? "SAVED car.cfg" : "COULD NOT SAVE car.cfg"); return true; }
    if (vk == VK_F9) { menuFlash(twLoad() ? "LOADED car.cfg" : "NO car.cfg YET (F5 SAVES)"); return true; }
    if (!m.open) return false;
    std::vector<int> rows = menuRows(); int n = (int)rows.size();
    bool shift = g_down[VK_SHIFT], ctrl = g_down[VK_CONTROL];
    float mul = shift ? 10.0f : ctrl ? 0.1f : 1.0f;
    switch (vk) {
    case VK_ESCAPE: m.open = false; return true;
    case VK_UP: m.sel = (m.sel + n - 1) % std::max(n, 1); return true;
    case VK_DOWN: m.sel = (m.sel + 1) % std::max(n, 1); return true;
    case VK_LEFT: if (n) twNudge(g_tweaks[rows[m.sel]], -mul); return true;
    case VK_RIGHT: if (n) twNudge(g_tweaks[rows[m.sel]], mul); return true;
    case VK_TAB: case VK_NEXT: case VK_PRIOR: {
        int np = (int)g_pages.size(); bool back = vk == VK_PRIOR || (vk == VK_TAB && shift);
        m.page = (m.page + (back ? np - 1 : 1)) % np; m.sel = 0; m.scroll = 0; return true; }
    case VK_BACK: if (n) { *g_tweaks[rows[m.sel]].v = g_tweaks[rows[m.sel]].def; menuFlash("RESET TO DEFAULT"); } return true;
    case VK_DELETE: for (int i : rows) *g_tweaks[i].v = g_tweaks[i].def; menuFlash("PAGE RESET TO DEFAULTS"); return true;
    case VK_HOME: twResetAll(); menuFlash("EVERYTHING RESET TO DEFAULTS"); return true;
    case VK_RETURN: if (n && g_tweaks[rows[m.sel]].kind != 0) twNudge(g_tweaks[rows[m.sel]], 1); return true;
    }
    return false;
}

static void menuMouse(float ux, float uy, bool down, bool click, int wheel) {
    Menu& m = g_menu; if (!m.open) return;
    std::vector<int> rows = menuRows(); int n = (int)rows.size();
    // tabs
    if (click) {
        float tx = MX + 6, ty = MY + 18;
        for (int p = 0; p < (int)g_pages.size(); p++) {
            float w = (float)textW(g_pages[p]) + 8; if (tx + w > MX + MW - 4) { tx = MX + 6; ty += ROW + 1; }
            if (ux >= tx && ux < tx + w && uy >= ty - 2 && uy < ty + ROW - 1) { m.page = p; m.sel = 0; m.scroll = 0; return; }
            tx += w + 2;
        }
    }
    int hover = -1;
    if (ux >= MX && ux < MX + MW && uy >= MY + LIST_Y) { int r = (int)((uy - (MY + LIST_Y)) / ROW); if (r < VISIBLE && r + m.scroll < n) hover = r + m.scroll; }
    if (click && hover >= 0) { m.sel = hover; m.dragRow = (ux >= MX + 214) ? hover : -1; if (g_tweaks[rows[hover]].kind != 0 && ux >= MX + 160) twNudge(g_tweaks[rows[hover]], 1); }
    if (!down) m.dragRow = -1;
    if (m.dragRow >= 0 && m.dragRow < n) {
        Tweak& t = g_tweaks[rows[m.dragRow]];
        if (t.kind == 0) { float f = clampf((ux - (MX + 214)) / 96.0f, 0, 1); float v = t.mn + (t.mx - t.mn) * f; v = roundf(v / t.step) * t.step; *t.v = clampf(v, t.mn, t.mx); }
    }
    if (wheel && hover >= 0) { m.sel = hover; twNudge(g_tweaks[rows[hover]], (float)wheel * (g_down[VK_SHIFT] ? 10.0f : 1.0f)); }
    else if (wheel && ux < MX + MW) m.scroll = std::max(0, std::min(m.scroll - wheel, std::max(0, n - VISIBLE)));
}

static void menuDraw(float dt) {
    Menu& m = g_menu; if (m.msgT > 0) m.msgT -= dt;
    if (!m.open) { if (m.msgT > 0) uiTextC(UIW * 0.5f, 40, C_YEL, m.msg); return; }
    std::vector<int> rows = menuRows(); int n = (int)rows.size();
    if (m.sel >= n) m.sel = std::max(0, n - 1);
    if (m.sel < m.scroll) m.scroll = m.sel; if (m.sel >= m.scroll + VISIBLE) m.scroll = m.sel - VISIBLE + 1;
    uiFrame(MX, MY, MW, MH, rgba(0.03f, 0.04f, 0.06f, 0.88f), rgba(1, 1, 1, 0.2f));
    uiText(MX + 6, MY + 5, "F1 TUNING", C_YEL); uiTextR(MX + MW - 6, MY + 5, m.msgT > 0 ? C_YEL : C_DIM, m.msgT > 0 ? m.msg : "F5 SAVE  F9 LOAD");
    float tx = MX + 6, ty = MY + 18;
    for (int p = 0; p < (int)g_pages.size(); p++) {
        float w = (float)textW(g_pages[p]) + 8; if (tx + w > MX + MW - 4) { tx = MX + 6; ty += ROW + 1; }
        bool on = p == m.page; uiRect(tx, ty - 2, w, ROW - 1, on ? rgba(1, 0.75f, 0.2f, 0.9f) : rgba(1, 1, 1, 0.08f));
        uiText(tx + 4, ty, g_pages[p], on ? rgba(0.05f, 0.05f, 0.05f) : C_DIM, !on); tx += w + 2;
    }
    for (int r = 0; r < VISIBLE && r + m.scroll < n; r++) {
        int i = r + m.scroll; const Tweak& t = g_tweaks[rows[i]];
        float y = MY + LIST_Y + r * ROW; bool sel = i == m.sel;
        if (sel) uiRect(MX + 2, y - 2, MW - 4, ROW, rgba(0.3f, 0.5f, 1.0f, 0.3f));
        bool changed = fabsf(*t.v - t.def) > t.step * 0.01f;
        uiText(MX + 8, y, t.name, sel ? C_WHITE : C_DIM);
        if (changed) uiRect(MX + 4, y + 2, 2, 5, C_ORG);
        char val[48]; twFormat(t, val, sizeof val); uiTextR(MX + 208, y, sel ? C_YEL : C_WHITE, val);
        if (t.kind == 0) {
            float f = (*t.v - t.mn) / std::max(t.mx - t.mn, 1e-6f), fd = (t.def - t.mn) / std::max(t.mx - t.mn, 1e-6f);
            uiRect(MX + 214, y + 3, 96, 4, rgba(1, 1, 1, 0.12f)); uiRect(MX + 214, y + 3, 96 * clampf(f, 0, 1), 4, sel ? C_YEL : rgba(0.6f, 0.7f, 0.9f, 0.8f));
            uiRect(MX + 214 + 96 * clampf(fd, 0, 1), y + 1, 1, 8, rgba(1, 1, 1, 0.6f));
        }
    }
    if (n > VISIBLE) { float h = VISIBLE * ROW, bh = h * VISIBLE / n, by = MY + LIST_Y - 2 + (h - bh) * m.scroll / std::max(1, n - VISIBLE); uiRect(MX + MW - 4, by, 2, bh, rgba(1, 1, 1, 0.4f)); }
    // help for the selected row
    float hy = MY + LIST_Y + VISIBLE * ROW + 4;
    uiRect(MX + 4, hy - 3, MW - 8, 1, rgba(1, 1, 1, 0.15f));
    if (n) {
        const Tweak& t = g_tweaks[rows[m.sel]];
        // word wrap into two lines
        std::string line, word; const char* p = t.help; float yy = hy; int lines = 0;
        while (lines < 2) { char ch = *p; if (ch == ' ' || ch == 0) { std::string tt = line.empty() ? word : line + " " + word; if (textW(tt.c_str()) > MW - 16 && !line.empty()) { uiText(MX + 8, yy, line.c_str(), C_WHITE); yy += ROW; lines++; line = word; } else line = tt; word.clear(); if (!ch) break; } else word += ch; p++; }
        if (!line.empty() && lines < 2) uiText(MX + 8, yy, line.c_str(), C_WHITE);
        if (t.kind == 0) { char b[96]; snprintf(b, sizeof b, "default %.*f   range %g .. %g", t.decimals, t.def, t.mn, t.mx); uiText(MX + 8, hy + ROW * 2, b, C_DIM); }
    }
    uiText(MX + 8, MY + MH - 15 - ROW, "UP/DN PICK  </> CHANGE  SHIFT x10  CTRL /10", C_DIM);
    uiText(MX + 8, MY + MH - 15, "TAB PAGE  BKSP/DEL/HOME RESET  DRAG SLIDERS", C_DIM);
}
