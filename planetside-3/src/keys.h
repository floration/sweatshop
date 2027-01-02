// keys.h - what is pressed, and which key does what. Every key can be changed in the settings; the two main mouse buttons stay fire and aim.
#pragma once
#include <windows.h>
#include <stdio.h>
#include <string.h>

struct Keys {
    bool down[256] = {}, hit[256] = {}, mb[3] = {}, mbHit[3] = {}; // by Windows' own numbers, where the middle and side mouse buttons are 4, 5 and 6
    float mx = 0, my = 0, cx = 0, cy = 0;
    int wheel = 0;
    void next() { memset(hit, 0, sizeof hit), memset(mbHit, 0, sizeof mbHit), mx = my = 0, wheel = 0; }
};
enum { KB_FWD, KB_BACK, KB_LEFT, KB_RIGHT, KB_JUMP, KB_RUN, KB_CROUCH, KB_RELOAD, KB_GUN1, KB_GUN2, KB_GUN3, KB_GUN4, KB_GUN5, KB_POWER, KB_NADE, KB_NADE2, KB_KNIFE, KB_USE, KB_TEAM, KB_SPOT, KB_CALL1, KB_CALL2, KB_CALL3, KB_MAP, KB_SCORES, KB_UNDER, KB_WORK, KB_STRIKE, KB_TORCH, KB_COUNT };
static const struct { const char* name; int key; } BIND[KB_COUNT] = {
    { "Forward", 'W' }, { "Back", 'S' }, { "Left", 'A' }, { "Right", 'D' }, { "Jump, fly up", VK_SPACE }, { "Run, boost", VK_SHIFT }, { "Crouch, fly down", VK_CONTROL },
    { "Reload", 'R' }, { "Class weapon", '1' }, { "Second weapon", '2' }, { "Pistol", '3' }, { "Class tool", '4' }, { "Rocket launcher", '5' }, { "Class ability", 'F' }, { "Gadget", 'G' }, { "Second gadget", 'B' }, { "Rifle butt", 'V' },
    { "Get in, take, steal", 'E' }, { "Orders (hold)", 'Q' }, { "Mark an enemy", 'T' }, { "Artillery", '6' }, { "Scan", '7' }, { "Supply pod", '8' }, { "Map", 'M' }, { "Scores", VK_TAB }, { "Grenade tube", 'X' }, { "What to build, to load", 'Z' },{ "Tower strike", '9' }, { "Flashlight, headlights", 'L' } };
static bool bindable(int k) { return k >= 4 && k < 255 && k != VK_ESCAPE && k != VK_RETURN && k != VK_F11 && k != VK_F12 && k != VK_LWIN && k != VK_RWIN; }
static const char* keyName(int k) {
    static char b[8][20];
    static int at = 0;
    char* s = b[at = (at + 1) & 7];
    static const struct { int k; const char* n; } N[] = { { VK_SPACE, "SPACE" }, { VK_SHIFT, "SHIFT" }, { VK_CONTROL, "CTRL" }, { VK_MENU, "ALT" }, { VK_TAB, "TAB" }, { VK_CAPITAL, "CAPS" }, { VK_BACK, "BACK" }, { VK_MBUTTON, "MOUSE 3" }, { VK_XBUTTON1, "MOUSE 4" }, { VK_XBUTTON2, "MOUSE 5" }, { VK_UP, "UP" }, { VK_DOWN, "DOWN" }, { VK_LEFT, "LEFT" }, { VK_RIGHT, "RIGHT" }, { VK_INSERT, "INS" }, { VK_DELETE, "DEL" }, { VK_HOME, "HOME" }, { VK_END, "END" }, { VK_PRIOR, "PG UP" }, { VK_NEXT, "PG DN" } };
    for (auto& e : N)
        if (e.k == k) return e.n;
    if ((k >= 'A' && k <= 'Z') || (k >= '0' && k <= '9')) s[0] = (char)k, s[1] = 0;
    else if (k >= VK_F1 && k <= VK_F24) snprintf(s, 20, "F%d", k - VK_F1 + 1);
    else if (k >= VK_NUMPAD0 && k <= VK_NUMPAD9) snprintf(s, 20, "NUM %d", k - VK_NUMPAD0);
    else {
        const UINT c = MapVirtualKeyA((UINT)k, MAPVK_VK_TO_CHAR) & 0xff; // on any keyboard: what is printed on it
        if (c > 32 && c < 127) s[0] = (char)c, s[1] = 0;
        else snprintf(s, 20, "KEY %d", k);
    }
    return s;
}
