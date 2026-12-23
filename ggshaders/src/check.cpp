// check.cpp - part of the self-test: turns every node of the library into shaders by itself and writes them to obj\check, where build.bat
// lets the Vulkan SDK's own tools look at them. Needs no graphics card.
#include "gen.h"

void logf_(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    vprintf(fmt, a);
    va_end(a);
    printf("\n");
}
void fatal(const char* fmt, ...) {
    puts(fmt);
    exit(2);
}
static std::string readAll(const std::string& p) {
    std::string s;
    FILE* f = fopen(p.c_str(), "rb");
    if (!f) return s;
    char b[65536];
    for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) s.append(b, n);
    fclose(f);
    return s;
}
static void save(const std::string& p, const void* d, size_t n) {
    FILE* f = fopen(p.c_str(), "wb");
    if (!f) return;
    fwrite(d, 1, n, f);
    fclose(f);
}
int main() {
    for (int i = 0; i < LIB_N; i++) {
        std::string n = LIB_FILES[i], t = readAll("shaders\\lib\\" + n + ".glsl");
        if (t.empty()) t = readAll("shaders\\imported\\" + n + ".glsl");
        if (t.empty()) LOG("missing: %s", n.c_str());
        addLibFile(i, t);
    }
    for (const std::string& e : g_lib.errors) LOG("LIB %s", e.c_str());
    std::set<u64> seen;
    int bad = 0, n = 0, files = 0;
    std::map<std::string, int> per;
    for (auto& d : g_lib.defs) {
        per[g_lib.mods[d->mod]->name]++;
        for (size_t o = 0; o < d->out.size(); o++) {
            Graph g;
            int id = g.add(d->key, 0, 0);
            Shader s;
            generate(showNode(g, id, (int)o), s);
            n++;
            for (int pre = 0; pre < 2; pre++)
                if (!compileAll(s, pre != 0)) {
                    if (!pre) LOG("BAD %s: %s", d->key.c_str(), s.error.c_str());
                    if (!pre) bad++;
                    break;
                }
            if (!s.error.empty()) continue;
            for (Pass& p : s.pass)
                for (int v = 0; v < 2; v++) {
                    const glsl::Code& c = v ? p.cv : p.cf;
                    std::string t = forExport(v ? p.vert : p.frag);
                    if (!seen.insert(hashOf(t)).second) continue;
                    std::string f = "obj\\check\\" + d->key + (o ? "_" + std::to_string(o) : "") + "_" + p.name;
                    save(f + (v ? ".vert" : ".frag") + ".spv", c.data(), c.size() * 4);
                    save(f + (v ? ".vert" : ".frag"), t.data(), t.size());
                    files++;
                }
        }
    }
    // Three that are wrong on purpose: if these are not caught, the check itself is broken
    glsl::Error e;
    glsl::Code ok = glsl::compile("layout(location = 0) out vec4 o;\nvoid main() { o = vec4(1.0); }\n", false, e);
    LOG("control: a good one %s", ok.empty() ? "WAS REFUSED" : "compiled");
    static const char* const WRONG[] = { "void main() { float a = vec2(1.0); }", "void main() { float a = b; }", "void main() { vec3 a = vec3(1.0, 2.0); }", "void main() { int a = 1.5; }", "float f(float x) { return x; } void main() { f(1.0, 2.0); }", "void main() { if (1.0) {} }" };
    for (const char* w : WRONG)
        if (!glsl::compile(w, false, e).empty()) LOG("CONTROL FAILED, this was accepted: %s", w);
        else LOG("control refused: %s", e.what.c_str());
    for (size_t i = 5; i < ok.size(); i += ok[i] >> 16)
        if ((ok[i] & 0xffff) == 62) ok[i + 2] = 9999; // store something that does not exist
    save("obj\\check\\zz_control.frag.spv", ok.data(), ok.size() * 4);
    const char* t = "#version 450\nvoid main() { undefined_thing(); }\n";
    save("obj\\check\\zz_control.frag", t, strlen(t));
    for (auto& p : per) LOG("%s: %d", p.first.c_str(), p.second);
    LOG("%d nodes, %d tries, %d shaders, %d bad", (int)g_lib.defs.size(), n, files, bad);
    return bad != 0;
}
