// ggtex.h - the door to ggtexture. The texture maker itself lives in ..\ggtexture and is developed there; build.bat copies its
// newest headers into src\ggtexture, and ggtex.cpp wraps them. Nothing else in ggmap knows what is inside.
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace ggtex {
enum Kind { K_WALL, K_PLAIN, K_CLEAN, K_TECH, K_GRAPHIC, K_FLOOR, K_CEILING, K_TRIM, K_PILLAR, K_LIGHTS, K_SHEET, K_COUNT };   // what a texture is for, whatever the theme calls it
struct Info { std::string name; int kind = K_WALL, w = 0, h = 0; bool tileX = true, tileY = true; };
struct SetData; typedef std::shared_ptr<const SetData> Set;   // never changes, so it can be handed to another thread
struct Shot {   // rendered pictures, RGBA
    int w = 0, h = 0; std::vector<uint32_t> lit, color, normal, glow;   // lit: light baked in, the only one if maps was false. color: plain, alpha is ambient occlusion. normal: x, y (up is bright), roughness, metal
    float glowing = 0;   // how much of it glows, 0..1
};
struct Cell { int x, y, w, h; bool tile; };   // of the trim sheet, in units of a 1024 x 1024 picture
enum { SHEET = 1024 }; extern const Cell CELLS[]; extern const int NCELL;
enum { CE_WIDE, CE_VENTS, CE_PIPES, CE_HAZARD, CE_BEAM, CE_LED, CE_RAIL, CE_EDGE, CE_PANEL, CE_HATCH, CE_LIGHT, CE_FAN };

std::vector<std::string> themes(), palettes(int theme), sizes();
Set make(int theme, int palette, uint32_t seed, int size);
Set parse(const std::string& text);            // null if it is not a ggtexture set
std::string text(const Set& s);                // the .ggt file, ggtexture reads and writes the same
Set recolor(const Set& s, int palette);
Set another(const Set& s, int i, uint32_t seed);   // texture i in a different version
Set withSheet(const Set& s, uint32_t seed);    // adds a trim sheet in the colors of the set, or makes a new one
Set withoutSheet(const Set& s);
int theme(const Set& s); uint32_t seed(const Set& s);
const std::vector<Info>& list(const Set& s);
bool render(const Set& s, int i, float scale, bool maps, Shot& out);   // scale 1: 1024 pixels for a wall tile
}
