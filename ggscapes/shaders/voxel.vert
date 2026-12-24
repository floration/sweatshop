#version 450
#extension GL_GOOGLE_include_directive : enable
#define NO_DEEP
#include "common.glsl"
#include "surface.glsl"
// The ground in blocks, out of one number for each column. 8 x 8 parts of the tile, so that those out of sight can be left out;
// for each column its top and the walls to the columns west and north of it. After those the walls along the far edges.
layout(std430,set=0,binding=2) readonly buffer Land { uint C[]; };
layout(push_constant) uniform P { vec4 off; vec4 cut; vec4 water; } p;   // off.y: size of a block. water.x for the ground: how far down the edges go
layout(location=0) out vec3 rel;
layout(location=1) out vec2 txz;
layout(location=2) out vec3 nrm;
layout(location=3) out vec3 land;
layout(location=4) out vec3 tn;
layout(location=5) out vec4 own;
layout(location=6) out float deep;
layout(location=7) out float wy;
layout(location=8) flat out vec2 span;     // the top of the column this belongs to, and where the lower one begins
layout(location=9) flat out ivec2 cell;
const uint SLOT = 257u*257u*5u;
int n;
float B, up;
uint raw(ivec2 c) { return C[uint(p.off.w)*SLOT + uint(c.y*n + c.x)]; }
bool open(ivec2 c) { return p.water.w > 2.5 && p.water.w < 3.5 && raw(c) >> 19 == 8191u; } // a hole in the roof of a cave
float top(ivec2 c) { return open(c) ? p.water.x : float(int(raw(c) >> 19) - 4096)*B; }
bool inside(ivec2 c) {
    if (c.x < 0 || c.y < 0 || c.x >= n || c.y >= n) return false;
    if (p.cut.w < 0.5) return true;
    vec2 e = abs((vec2(c) + 0.5)*B - p.cut.xy);
    return p.cut.w > 1.5 ? dot(e,e) <= p.cut.z*p.cut.z : max(e.x,e.y) <= p.cut.z;
}
void main() {
    const vec2 Q[6] = vec2[6](vec2(0,0), vec2(1,0), vec2(0,1), vec2(1,0), vec2(1,1), vec2(0,1));
    B = p.off.y;
    bool roof = p.water.w > 2.5 && p.water.w < 3.5;
    up = roof ? v.env.w : -v.env.w;
    n = int(512.0/B + 0.5);
    int m = n/8, per = m*m*18, id = gl_VertexIndex, total = n*n*18, what, k;
    ivec2 c;
    if (id < total) {
        int ch = id/per, r = id%per, q = r/18;
        c = ivec2(ch%8, ch/8)*m + ivec2(q%m, q/m);
        what = r%18/6;
        k = r%6;
    } else {
        int q = (id - total)/6;
        k = (id - total)%6;
        what = q < n ? 3 : 4;
        c = q < n ? ivec2(n-1, q) : ivec2(q-n, n-1);
    }
    bool wet = p.water.w > 0.5 && !roof, none = false;
    ivec2 mine = c;
    vec3 at, N = vec3(0,up,0);
    vec2 f = Q[k];
    if (what == 0) {
        float h = top(c);
        none = !inside(c) || open(c);
        span = vec2(h, h);
        if (wet) {
            none = none || (p.water.x - h)*up <= 0.0;
            h = p.water.x;
        }
        at = vec3((float(c.x) + f.x)*B, h, (float(c.y) + f.y)*B);
    } else {
        ivec2 to = what == 1 || what == 3 ? ivec2(1,0) : ivec2(0,1), o = what < 3 ? c - to : c + to;
        bool a = inside(c), b = inside(o);
        float ha = top(c), hb = b ? top(o) : p.water.x;
        float dir = what < 3 ? -1.0 : 1.0;
        if (!b) none = !a || p.cut.w > 0.5;      // the edge of the tile. A piece that is cut out has walls of its own
        else none = !a || ha == hb;
        if (b && a && hb*up > ha*up) {
            mine = o;
            dir = -dir;
            float s = ha;
            ha = hb;
            hb = s;
        }
        none = none || wet;
        span = vec2(ha, hb);
        N = vec3(to.x, 0, to.y)*dir;
        vec2 e = vec2(c) + (what < 3 ? vec2(0) : vec2(to));
        e += vec2(to.y, to.x)*f.x;
        at = vec3(e.x*B, mix(hb, ha, f.y), e.y*B);
    }
    uint q = none ? 0u : raw(mine);
    own = vec4(float(q >> 13 & 63u)/63.0, float(q >> 6 & 127u)/127.0, float(q & 63u)/63.0, 1);
    land = vec3(14,0,0);
    cell = mine;
    txz = at.xz;
    wy = at.y;
    deep = (p.water.x - span.x)*up;
    tn = N;
    nrm = N;
    rel = bend(vec3(at.x + p.off.x, at.y, at.z + p.off.z), nrm) - v.cam.xyz;
    gl_Position = none ? vec4(0,0,0,1) : shiver(v.vp*vec4(rel,1));
}
