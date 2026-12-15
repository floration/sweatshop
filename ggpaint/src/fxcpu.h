#pragma once
// Just enough GLSL in C++ to compile shaders/fx.glsl on the CPU (for exports and thumbnails).
#include "base.h"

namespace fxs {
typedef uint32_t uint;
struct vec2 {
    float x, y;
    vec2() : x(0), y(0) {}
    explicit vec2(float a) : x(a), y(a) {}
    vec2(float a, float b) : x(a), y(b) {}
};
struct vec3 {
    float x, y, z;
    vec3() : x(0), y(0), z(0) {}
    explicit vec3(float a) : x(a), y(a), z(a) {}
    vec3(float a, float b, float c) : x(a), y(b), z(c) {}
};
static inline vec3 operator+(vec3 a, vec3 b) { return vec3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 operator-(vec3 a, vec3 b) { return vec3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 operator*(vec3 a, vec3 b) { return vec3(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline vec3 operator*(vec3 a, float b) { return vec3(a.x * b, a.y * b, a.z * b); }
static inline vec3 operator*(float b, vec3 a) { return vec3(a.x * b, a.y * b, a.z * b); }
static inline float fract(float x) { return x - floorf(x); }
static inline float mod(float x, float y) { return x - y * floorf(x / y); }
static inline float mix(float a, float b, float t) { return a + (b - a) * t; }
static inline vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
static inline float clamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float step(float e, float x) { return x < e ? 0.f : 1.f; }
static inline float smoothstep(float a, float b, float x) { float t = clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
static inline float min(float a, float b) { return a < b ? a : b; }
static inline float max(float a, float b) { return a > b ? a : b; }
static inline float exp(float x) { return expf(x); }
static inline float atan(float y, float x) { return atan2f(y, x); }   // GLSL's two-argument atan
#define FXFN static inline
#define FABS fabsf
#include "../shaders/fx.glsl"
#undef FXFN
#undef FABS
}

static const char* FX_NAMES[FX_COUNT + 1] = { "Plain", "Rainbow", "Strobe", "Waves", "Plasma", "Sparkle", "Fire", "Pulse", "Static", "Ocean",
                                              "Hue Spin", "March", "Shine", "Matrix", "Lava", "Galaxy", "Checker", "Glitch", "Aurora",
                                              "Neon", "Disco", "Chrome", "Rain", "Electric", "Shimmer", "Bubbles", "Hypno", "Camo",
                                              "Heartbeat", "Candy", "Ripples", "Embers",
                                              "Sunset", "Ice", "Toxic", "Stars", "Scanlines", "Lightning", "Tie-Dye", "Lava Lamp",
                                              "Zebra", "Leopard", "Wood", "Marble", "Gold", "Holo", "Confetti", "Snow",
                                              "Clouds", "Smoke", "Caustics", "Radar", "Kaleido", "Trippy", "Swirl", "Blocks",
                                              "Equalizer", "Marquee", "Fireflies", "Sonar", "Thermal", "X-Ray", "Night Vision", "Sepia",
                                              "VHS", "TV Snow", "Halftone", "Stripes", "Polka", "Zigzag", "Argyle", "Tide",
                                              "Blend", "Target", "Ooze", "Magma", "Inferno", "Laser Grid", "Circuit", "Stained Glass",
                                              "Prism", "Opal", "Rust", "Slime", "Jelly", "Fish Scales", "Honey", "Wormhole",
                                              "Sparks", "Blink", "Breathe", "Invert", "Dither Fade", "Interference", "Spectrum", "Bokeh",
                                              "Scroll Up", "Scroll Up-Right", "Scroll Right", "Scroll Down-Right",
                                              "Scroll Down", "Scroll Down-Left", "Scroll Left", "Scroll Up-Left",
                                              "Rainbow Bands", "Rainbow Swirl", "Rainbow Rings", "Rainbow Glitter", "Rainbow Tiles", "Rainbow Wave" };

static bool patBit(int pat, int x, int y);   // in paint.h
// colour of one painted pixel at time t (col = stored base colour, fx = id | s << 8 | seed << 16)
static u32 fxEval(u32 col, u32 fx, int x, int y, float t) {
    int id = fx & 255; if (!id || id > FX_COUNT) return col;   /* grass and balls are drawn by their own code */
    if (fxs::fxScrollId(id)) {   // a scrolling pattern: foreground where the slid pattern is set, the packed background elsewhere
        fxs::vec2 d = fxs::fxScrollShift(id, t);
        if (patBit((int)(fx >> 24 & 127), x - (int)d.x, y - (int)d.y)) return col;
        u32 v = fx >> 8 & 0xFFFF;
        return RGBA((int)((v >> 11) * 255 / 31), (int)((v >> 5 & 63) * 255 / 63), (int)((v & 31) * 255 / 31), CA(col));
    }
    int sc = (int)(fx >> 24 & 127) + 1;   // the shader's scale (top byte, 0 = 1x; bit 31 is "painted after the grass")
    if (sc > 1) { x = x >= 0 ? x / sc : -((-x + sc - 1) / sc); y = y >= 0 ? y / sc : -((-y + sc - 1) / sc); }
    fxs::vec3 c = fxs::fxShade(id, fxs::vec2((float)x, (float)y), t, fxs::vec3(CR(col) / 255.f, CG(col) / 255.f, CB(col) / 255.f), (float)(fx >> 8 & 255), (float)(fx >> 16 & 255));
    auto q = [](float v) { return (int)lroundf(tclamp(v, 0.f, 1.f) * 255); };
    return RGBA(q(c.x), q(c.y), q(c.z), CA(col));
}
