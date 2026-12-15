#version 450
#extension GL_GOOGLE_include_directive : require
// The whole window in one pass: the layers are composited (shader paints animated live),
// then the CPU-drawn UI goes on top. Holes in the UI (alpha 0) show the canvas or a shader swatch.
#include "fx.glsl"

layout(location = 0) out vec4 outColor;
layout(binding = 0) uniform sampler2D uiTex;
layout(binding = 1) uniform sampler2DArray layCol;
layout(binding = 2) uniform sampler2DArray layFx;
struct Sw { vec4 rect; vec4 info; };
layout(binding = 3, std140) uniform U {
    vec4 view;     // canvas origin x,y in window px, zoom, time
    vec4 canvas;   // canvas w, h, layer count, swatch count
    vec4 clip;     // canvas viewport x0,y0,x1,y1 in window px
    vec4 misc;     // ui scale, grid on, checker size, unused
    vec4 layer[64];// x = opacity (0 = hidden), y = 1 if the layer has swaying grass
    Sw sw[80];     // shader swatches: rect x0,y0,x1,y1 (window px); info = id, base rgb
} u;

// a grass pixel's under colour (RGB565 in fx green/blue, "was empty" flag in fx alpha bit 6)
vec4 grassUnder(vec4 f) {
    float v = floor(f.g * 255.0 + 0.5) + 256.0 * floor(f.b * 255.0 + 0.5), a = floor(f.a * 255.0 + 0.5);
    vec3 rgb = vec3(floor(v / 2048.0) / 31.0, mod(floor(v / 32.0), 64.0) / 63.0, mod(v, 32.0) / 31.0);
    return vec4(rgb, mod(floor(a / 64.0), 2.0) >= 1.0 ? 0.0 : 1.0);
}
// layer i at pixel ip: swaying grass first (the tallest grass pixel blown onto this spot wins), then the paint itself
vec4 layerPx(int i, ivec2 ip, float t, bool grass) {
    vec4 c = texelFetch(layCol, ivec3(ip, i), 0);
    vec4 f = texelFetch(layFx, ivec3(ip, i), 0);
    int id = int(f.r * 255.0 + 0.5);
    if (grass) {
        float bestH = -1.0; vec4 bc = vec4(0.0);
        for (int dx = -GRASS_REACH; dx <= GRASS_REACH; dx++) {
            int qx = ip.x + dx;
            if (qx < 0 || float(qx) >= u.canvas.x) continue;
            vec4 qf = texelFetch(layFx, ivec3(qx, ip.y, i), 0);
            if (int(qf.r * 255.0 + 0.5) != FX_GRASS) continue;
            float h = mod(floor(qf.a * 255.0 + 0.5), 64.0) * 2.0;
            if (grassSway(float(qx), h, t) != float(-dx) || h <= bestH) continue;
            bestH = h; bc = texelFetch(layCol, ivec3(qx, ip.y, i), 0);
        }
        if (bestH >= 0.0) return bc;
        if (id == FX_GRASS) return grassUnder(f);
    }
    if (id == FX_GRASS) return c;
    if (c.a > 0.0 && id > 0) {
        float sc = floor(f.a * 255.0 + 0.5) + 1.0;   // the paint's scale (0 = 1x)
        c.rgb = fxShade(id, floor(vec2(ip) / sc), t, c.rgb, floor(f.g * 255.0 + 0.5), floor(f.b * 255.0 + 0.5));
    }
    return c;
}

void main() {
    vec2 fc = gl_FragCoord.xy;
    float s = u.misc.x;
    vec4 ui = texelFetch(uiTex, ivec2(floor(fc / s)), 0);
    if (ui.a >= 1.0) { outColor = vec4(ui.rgb, 1.0); return; }
    float t = u.view.w;
    vec3 under = vec3(0.5);
    bool done = false;
    int nsw = int(u.canvas.w);
    for (int i = 0; i < nsw; i++) {
        vec4 r = u.sw[i].rect;
        if (fc.x >= r.x && fc.y >= r.y && fc.x < r.z && fc.y < r.w) {
            vec2 p = floor((fc - vec2(r.x, r.y)) / s);
            int id = int(mod(u.sw[i].info.x, 256.0));
            float c2 = floor(u.sw[i].info.x / 256.0);   // a two-colour paint's background colour (RGB565)
            float ss = fxTwoColor(id) ? mod(c2, 256.0) : p.x / 2.0, sd = fxTwoColor(id) ? floor(c2 / 256.0) : 77.0;
            under = fxShade(id, p, t, vec3(u.sw[i].info.y, u.sw[i].info.z, u.sw[i].info.w), ss, sd);
            done = true;
            break;
        }
    }
    if (!done && fc.x >= u.clip.x && fc.y >= u.clip.y && fc.x < u.clip.z && fc.y < u.clip.w) {
        vec2 cp = (fc - vec2(u.view.x, u.view.y)) / u.view.z;
        ivec2 ip = ivec2(floor(cp));
        if (ip.x >= 0 && ip.y >= 0 && float(ip.x) < u.canvas.x && float(ip.y) < u.canvas.y) {
            vec2 ck = floor(fc / (u.misc.z * s));
            vec3 acc = mod(ck.x + ck.y, 2.0) < 1.0 ? vec3(1.0) : vec3(0.8);
            int n = int(u.canvas.z);
            for (int i = 0; i < n; i++) {
                float op = u.layer[i].x;
                if (op <= 0.0) continue;
                vec4 c = layerPx(i, ip, t, u.layer[i].y > 0.5);
                if (c.a <= 0.0) continue;
                acc = mix(acc, c.rgb, c.a * op);
            }
            if (u.misc.y > 0.5 && u.view.z >= 6.0) {
                vec2 fr = cp - vec2(ip);
                if (fr.x * u.view.z < 1.0 || fr.y * u.view.z < 1.0) acc = mix(acc, vec3(0.5), 0.45);
            }
            under = acc;
        } else under = vec3(123.0 / 255.0);   // the concept's 7B7B7B workspace
    }
    outColor = vec4(mix(under, ui.rgb, ui.a), 1.0);
}
