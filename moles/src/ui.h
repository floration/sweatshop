#pragma once
// The few things menus and the level editor are made of. Everything works with the position of the mouse in the 640x360 picture.
static int g_drag = -1;   // the slider that is being held
static bool over(int x, int y, int w, int h) { return g_curX >= x && g_curX < x + w && g_curY >= y && g_curY < y + h; }
static bool clicked(int x, int y, int w, int h) { if (!g_lmbHit || !over(x, y, w, h)) return false; g_lmbHit = false; sfx(S_CLICK); return true; }
static bool slider(int id, int x, int y, int w, float& v, float hi, u32 c) {   // y: the middle
    if (g_lmbHit && over(x - 4, y - 6, w + 8, 13)) { g_drag = id; g_lmbHit = false; } bool on = g_drag == id, moved = false;
    if (on) { float n = tclamp((g_curX - x) / (float)(w - 1), 0.f, 1.f) * hi; moved = n != v; v = n; }
    int k = (int)(v / hi * (w - 1) + .5f); rectFill(x, y - 1, w, 3, TK(2)); rectFill(x, y - 1, k, 3, c); rectFill(x + k - 2, y - 5, 5, 11, TK(0)); rectFill(x + k - 1, y - 4, 3, 9, on || over(x - 4, y - 6, w + 8, 13) ? TK(7) : TK(5)); return moved;
}
static bool buttonAt(int x, int y, int w, const char* s, int h = 22) {
    bool on = over(x, y, w, h); barBox(x, y, w, h); if (on) { rectFill(x + 1, y + 1, w - 2, h - 2, TK(2)); rectBlend(x + 1, y + 1, w - 2, h - 2, TK(1), 0.5f); rectLine(x, y, w, h, TK(7)); }
    textC(x + w / 2, y + h / 2 - 4, s, TK(7)); return clicked(x, y, w, h);
}
static bool button(int y, const char* s) { return buttonAt(W / 2 - 95, y, 190, s); }
// One out of many: the left end goes back by one, everything else goes on by one. -1, 0 or 1
static int stepAt(int x, int y, int w, const char* s) { int r = 0; if (buttonAt(x, y, 20, "<")) r = -1; if (buttonAt(x + w - 20, y, 20, ">")) r = 1; if (buttonAt(x + 21, y, w - 42, s)) r = 1; return r; }
// The lines one can type into: your name, the address of the host, and in the editor the name of the level
static int g_field = -1;
static void typeField(int id, int x, int y, int w, const char* s, const char* empty, float time) {
    bool on = g_field == id; if (g_lmbHit && over(x, y, w, 22)) { g_field = id; on = true; g_lmbHit = false; } rectFill(x, y, w, 22, TK(0)); rectLine(x, y, w, 22, on ? TK(7) : TK(3)); std::string t = s; while (t.size() && textW(t.c_str()) > w - 20) t.erase(0, 1);
    text(x + 8, y + 7, t.empty() && !on ? empty : t.c_str(), t.empty() && !on ? TK(4) : TK(7)); if (on && fmodf(time, 1) < .55f) rectFill(x + 10 + textW(t.c_str()), y + 5, 1, 12, TK(7));
}
