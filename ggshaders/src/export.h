// export.h - what leaves the program: Vulkan shaders with a header that runs them, pictures, frames, sprite sheets and texture maps.
#pragma once
#include "files.h"
#include "preset.h"
#include "render.h"

static std::string g_runtime; // the text of ggfx.h
static std::string flt(float v) {
    char b[40];
    snprintf(b, sizeof b, "%.7g", v);
    std::string s = b;
    if (s.find_first_of(".en") == std::string::npos) s += ".0";
    return s + "f";
}
static std::string quoted(const std::string& s) {
    std::string o = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') o += '\\';
        o += c;
    }
    return o + "\"";
}
static std::string spirv(const std::string& name, const glsl::Code& c) {
    std::string o = "static const uint32_t " + name + "[" + std::to_string(c.size()) + "] = {";
    char b[24];
    for (size_t i = 0; i < c.size(); i++) {
        snprintf(b, sizeof b, "%s0x%08x,", i % 12 ? "" : "\n    ", c[i]);
        o += b;
    }
    return o + "\n};\n";
}
static float knobOf(const Graph& g, int node, const char* id) {
    const Node* n = g.find(node);
    if (n && n->def)
        for (size_t i = 0; i < n->def->kn.size(); i++)
            if (n->def->kn[i].id == id) return n->kn[i][0];
    return 0;
}
static std::string headerOf(const Graph& g, const Shader& s, const std::string& id) {
    std::string o = "// " + g.name + " - made with ggshaders. How to use it is written at the top of ggfx.h.\n#pragma once\n#include \"ggfx.h\"\n\nnamespace fx_" + id + " {\n";
    std::vector<u8> v(s.size, 0);
    s.fill(g, v.data());
    o += "struct Knobs { // the uniform block of that name in the shaders\n";
    int used = 0;
    for (const Uni& u : s.un) {
        const float* f = (const float*)(v.data() + u.off);
        o += "    float " + u.name + (u.comps == 4 ? "[4] = { " + flt(f[0]) + ", " + flt(f[1]) + ", " + flt(f[2]) + ", " + flt(f[3]) + " };" : " = " + flt(f[0]) + ";") + " // " + u.label + "\n";
        used = u.off + u.comps * 4;
    }
    if (used < s.size) o += "    float unused_[" + std::to_string((s.size - used) / 4) + "] = {};\n";
    o += "};\nstatic_assert(sizeof(Knobs) == " + std::to_string(s.size) + ", \"Knobs block\");\n\n";
    o += "static const ggfx::KnobInfo KNOBS[" + std::to_string(tmax((size_t)1, s.un.size())) + "] = {\n";
    for (const Uni& u : s.un) o += "    { " + quoted(u.name) + ", " + quoted(u.label) + ", " + std::to_string(u.off) + ", " + std::to_string(u.comps) + ", " + flt(u.lo) + ", " + flt(u.hi) + " },\n";
    if (s.un.empty()) o += "    { \"\", \"\", 0, 0, 0, 0 },\n";
    o += "};\n\n";
    std::string p = "static const ggfx::Pass PASSES[" + std::to_string(s.pass.size()) + "] = {\n";
    for (const Pass& q : s.pass) {
        o += spirv(q.name + "_vert", q.cv) + spirv(q.name + "_frag", q.cf);
        static const char* const K[] = { "BUFFER", "SKY", "SURFACE", "PARTICLES", "SCREEN" };
        static const char* const T[] = { "SCENE", "DISTANCE", "NOW", "LAST", "IMAGE" };
        p += std::string("    { ggfx::") + K[q.kind] + ", " + quoted(q.name) + ", " + q.name + "_vert, sizeof " + q.name + "_vert, " + q.name + "_frag, sizeof " + q.name + "_frag, " + (q.tile ? "true" : "false") + ", " + (q.twice ? "true" : "false") + ", " +
             std::to_string(q.steps) + ", " + std::to_string(q.kind == PS_PARTICLES ? (int)clampf(knobOf(g, q.node, "count"), 1, 20000) : 0) + ", " + std::to_string(q.tex.size()) + ", {";
        for (size_t i = 0; i < q.tex.size(); i++) p += std::string(i ? ", " : " ") + "{ ggfx::" + T[q.tex[i].kind] + ", " + std::to_string(q.tex[i].pass) + ", " + quoted(q.tex[i].file) + " }";
        p += q.tex.empty() ? "} },\n" : " } },\n";
    }
    o += "\n" + p + "};\n";
    o += "static const int ORDER[" + std::to_string(tmax((size_t)1, s.order.size())) + "] = { ";
    for (size_t i = 0; i < s.order.size(); i++) o += (i ? ", " : "") + std::to_string(s.order[i]);
    if (s.order.empty()) o += "0";
    o += " };\nstatic const ggfx::Desc EFFECT = { " + quoted(g.name) + ", PASSES, " + std::to_string(s.pass.size()) + ", ORDER, " + std::to_string(s.order.size()) + ", KNOBS, " + std::to_string(s.un.size()) + ", " + std::to_string(s.size) + " };\n} // namespace fx_" + id + "\n";
    return o;
}
static std::string picPath(const std::string& n) {
    std::string p = g_dir + "pictures\\" + n;
    return n.empty() || there(p) ? p : n;
}
// Everything into exports\<name>. Returns what to tell the user.
static bool exportEffect(const Graph& g, std::string& dir, std::string& say) {
    Shader s;
    generate(g, s);
    if (s.pass.empty()) {
        say = "Nothing to export: plug something into a result first";
        return false;
    }
    if (!compileAll(s, false)) {
        say = s.error;
        return false;
    }
    std::string id = identName(g.name);
    folder(g_dir + "exports");
    dir = g_dir + "exports\\" + id;
    folder(dir);
    dir += "\\";
    bool ok = writeFile(dir + id + ".h", headerOf(g, s, id)) && writeFile(dir + "ggfx.h", g_runtime) && writeFile(dir + id + ".ggs", g.write());
    for (const Pass& p : s.pass) {
        ok = ok && writeFile(dir + p.name + ".vert", forExport(p.vert)) && writeFile(dir + p.name + ".frag", forExport(p.frag));
        ok = ok && writeFile(dir + p.name + ".vert.spv", p.cv.data(), p.cv.size() * 4) && writeFile(dir + p.name + ".frag.spv", p.cf.data(), p.cf.size() * 4);
        for (const TexRef& t : p.tex)
            if (t.kind == TX_IMAGE && !t.file.empty()) CopyFileW(wide(picPath(t.file)).c_str(), wide(dir + t.file.substr(t.file.find_last_of("\\/") + 1)).c_str(), FALSE);
    }
    say = ok ? "Wrote " + std::to_string(s.pass.size()) + (s.pass.size() == 1 ? " shader pair" : " shader pairs") + " and " + id + ".h to exports\\" + id : "Could not write to " + dir;
    return ok;
}

typedef std::vector<float> Pixels; // r g b a, colors times alpha
static std::vector<u8> bytes(const Pixels& p, bool opaque) { // for a PNG: light that adds itself becomes something half see-through
    std::vector<u8> o(p.size());
    for (size_t i = 0; i < p.size(); i += 4) {
        float a = opaque ? 1 : clampf(tmax(p[i + 3], tmax(p[i], tmax(p[i + 1], p[i + 2]))), 0, 1);
        for (int c = 0; c < 3; c++) o[i + c] = (u8)(clampf(a > 0 ? p[i + c] / a : 0, 0, 1) * 255 + .5f);
        o[i + 3] = (u8)(a * 255 + .5f);
    }
    return o;
}
struct Film { // draws an effect frame after frame into a picture of its own
    Renderer& r;
    Shot s;
    Buffers b;
    View v = {};
    int w, h, over;
    Film(Renderer& r_, const Shot& s_, int w_, int h_) : r(r_), s(s_), w(w_), h(h_), over(tmax(w_, h_) <= 1200 ? 2 : 1) { r.sizeView(v, w * over, h * over); }
    ~Film() {
        r.bury(b);
        r.bury(v);
    }
    void take(float time, int warm, float dt, Pixels& px) {
        s.time = time;
        if (over == 1) {
            r.take(s, b, v, warm, dt, px);
            return;
        }
        Pixels big;
        r.take(s, b, v, warm, dt, big);
        px.resize((size_t)w * h * 4);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                for (int c = 0; c < 4; c++) {
                    size_t i = ((size_t)y * 2 * w * 2 + x * 2) * 4 + c, row = (size_t)w * 2 * 4;
                    px[((size_t)y * w + x) * 4 + c] = (big[i] + big[i + 4] + big[i + row] + big[i + row + 4]) * .25f;
                }
    }
};
static bool remembers(const Shader& s) { // looks at its own last frame
    for (const Pass& p : s.pass)
        if (p.twice) return true;
    return false;
}
static ProgramP programOf(Renderer& r, const Graph& g) {
    ProgramP p = std::make_shared<Program>();
    r.build(*p, g);
    return p;
}
// n frames that run around in a circle: the start is blended with what comes after the end
static void loopFrames(Film& f, float from, float seconds, int n, std::vector<Pixels>& out) {
    const int more = tmax(1, (int)(n * .35f));
    const float dt = seconds / n;
    out.assign(n + more, Pixels());
    for (int i = 0; i < n + more; i++) f.take(from + i * dt, i || !remembers(f.s.p->sh) ? 0 : 90, 1 / 60.0f, out[i]);
    for (int i = 0; i < more; i++) {
        float k = i / (float)more;
        for (size_t c = 0; c < out[i].size(); c++) out[i][c] = lerpf(out[n + i][c], out[i][c], k);
    }
    out.resize(n);
}
static void sheet(const std::vector<Pixels>& f, int w, int h, int cols, Pixels& out, int& W, int& H) {
    int rows = ((int)f.size() + cols - 1) / cols;
    W = w * cols;
    H = h * rows;
    out.assign((size_t)W * H * 4, 0);
    for (size_t i = 0; i < f.size(); i++)
        for (int y = 0; y < h; y++) memcpy(&out[(((i / cols) * h + y) * W + (i % cols) * w) * 4], &f[i][(size_t)y * w * 4], w * 16);
}
// One input of a result node, drawn flat and made to repeat: a wider piece is drawn, and what sticks out is blended over the other side
static bool tileMap(Renderer& r, const Graph& g, int result, const char* port, int n, float time, Pixels& out) {
    Graph q = g;
    const Node* a = q.find(result);
    Link from;
    for (size_t i = 0; i < a->def->in.size(); i++)
        if (a->def->in[i].id == port) from = a->from[i];
    if (!from.node) return false;
    for (size_t i = 0; i < q.n.size(); i++)
        if (isResult(q.n[i].def)) q.n.erase(q.n.begin() + i--);
    int o = q.add("core.out_screen", 0, 0);
    q.wire(from.node, o, "color", from.out);
    Shot s;
    s.p = programOf(r, q);
    s.g = &q;
    s.stage = ST_NONE;
    if (s.p->state != PG_READY) return false;
    const int m = n * 35 / 100, w = n + m;
    Pixels px;
    {
        Film f(r, s, w, w);
        f.take(time, remembers(s.p->sh) ? 120 : 0, 1 / 60.0f, px);
    }
    r.bury(s.p);
    out.resize((size_t)n * n * 4);
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            float kx = x < m ? x / (float)m : 1, ky = y < m ? y / (float)m : 1;
            kx = kx * kx * (3 - 2 * kx);
            ky = ky * ky * (3 - 2 * ky);
            int x2 = x < m ? x + n : x, y2 = y < m ? y + n : y;
            for (int c = 0; c < 4; c++) {
                auto at = [&](int X, int Y) { return px[((size_t)Y * w + X) * 4 + c]; };
                out[((size_t)y * n + x) * 4 + c] = lerpf(lerpf(at(x2, y2), at(x, y2), kx), lerpf(at(x2, y), at(x, y), kx), ky);
            }
        }
    return true;
}
static void normals(const Pixels& h, int n, float strong, Pixels& out) { // OpenGL style: green points up
    out.resize(h.size());
    auto at = [&](int x, int y) { return h[((size_t)((y + n) % n) * n + (x + n) % n) * 4]; };
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            vec3 v = norm(V((at(x - 1, y) - at(x + 1, y)) * strong * n * .5f, (at(x, y + 1) - at(x, y - 1)) * strong * n * .5f, 1));
            float* o = &out[((size_t)y * n + x) * 4];
            o[0] = v.x * .5f + .5f;
            o[1] = v.y * .5f + .5f;
            o[2] = v.z * .5f + .5f;
            o[3] = 1;
        }
}
static int exportMaps(Renderer& r, const Graph& g, const std::string& path, int n, float time) { // how many pictures were written
    int res = g.result(S_SURFACE), count = 0;
    if (!res) res = g.result(S_SCREEN);
    if (!res) return 0;
    Pixels p, q;
    for (const char* port : { "color", "height", "rough", "metal", "glow" }) {
        bool has = false;
        for (const Port& k : g.find(res)->def->in) has = has || k.id == port;
        if (!has || !tileMap(r, g, res, port, n, time, p)) continue;
        count += savePng(path + "_" + port + ".png", n, n, bytes(p, true).data(), false);
        if (!strcmp(port, "height")) {
            normals(p, n, .15f * knobOf(g, res, "relief") + knobOf(g, res, "push"), q);
            count += savePng(path + "_normal.png", n, n, bytes(q, true).data(), false);
        }
    }
    return count;
}
