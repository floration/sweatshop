// shadertab.h - all the rest of the program knows about the shader editor. The editor itself (src/ggs) is a translation unit of its own, because both sides grew up apart and use the same names.
#pragma once
#include <windows.h>
#include <string>
#include <vector>

namespace shadertab {
struct Glyphs { int top, adv[95]; unsigned rows[95][20]; };   // the letters of the interface
bool open(HWND parent, HINSTANCE inst, const std::wstring& dir, const Glyphs& g);   // parent 0: only for drawing into memory. False: error() says why
bool ready();
const std::string& error();
void place(int x, int y, int w, int h, int k);   // where in the window, and the size of a pixel
void show(bool on);
void frame();   // one step and one picture. Waits for the screen, so it sets the pace
bool wantsTab();   // M was pressed in there
std::vector<std::string> effects();   // everything a demo can show: ready-made effects, saved ones, and what lies on the board
int paint(const std::string& effect, float time, int w, int h, unsigned* px);   // 0: still building, 1: drawn, -1: does not work
void give(const std::string& name, const std::string& graph);   // a shader that came along inside a demo; paint() finds it under that name
std::string textOf(const std::string& effect);   // the other way: a shader as text, to put into a demo
void shape(int k, std::vector<float>& v);   // the triangles of prop shape k: position, normal, texture place. Needs no graphics card
void close();
bool test(const std::wstring& out, const Glyphs& g, std::string& log, bool full);   // the self test, without a window
}
