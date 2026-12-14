// tweak.h - a registry of live-tunable numbers. Modules register pointers to their own parameter structs;
// the F1 menu (menu.h) edits them and car.cfg saves/loads them. Nothing here knows what the numbers mean.
#pragma once
#include "base.h"

struct Tweak {
    const char* page; const char* name; const char* help;
    float* v; float mn, mx, step, def; int kind;   // kind 0 = number, 1 = on/off, 2 = choice (labels)
    const char* const* labels; int decimals;
};
static std::vector<Tweak> g_tweaks;
static std::vector<const char*> g_pages;

static void twPage(const char* p) { for (auto q : g_pages) if (!strcmp(q, p)) return; g_pages.push_back(p); }
static int autoDecimals(float step) { return step >= 1 ? 0 : step >= 0.1f ? 1 : step >= 0.01f ? 2 : 3; }
static void tw(const char* page, const char* name, float* v, float mn, float mx, float step, const char* help) {
    twPage(page); g_tweaks.push_back({ page, name, help, v, mn, mx, step, *v, 0, 0, autoDecimals(step) });
}
static void twBool(const char* page, const char* name, float* v, const char* help) {
    twPage(page); g_tweaks.push_back({ page, name, help, v, 0, 1, 1, *v, 1, 0, 0 });
}
static void twChoice(const char* page, const char* name, float* v, int n, const char* const* labels, const char* help) {
    twPage(page); g_tweaks.push_back({ page, name, help, v, 0, (float)(n - 1), 1, *v, 2, labels, 0 });
}
static void twFormat(const Tweak& t, char* out, size_t n) {
    if (t.kind == 1) snprintf(out, n, "%s", *t.v > 0.5f ? "ON" : "OFF");
    else if (t.kind == 2) snprintf(out, n, "%s", t.labels[(int)clampf(roundf(*t.v), t.mn, t.mx)]);
    else snprintf(out, n, "%.*f", t.decimals, *t.v);
}
static void twNudge(Tweak& t, float steps) {
    if (t.kind == 1) { *t.v = *t.v > 0.5f ? 0.0f : 1.0f; return; }
    if (t.kind == 2) { int n = (int)t.mx + 1; int i = ((int)roundf(*t.v) + (steps > 0 ? 1 : n - 1)) % n; *t.v = (float)i; return; }
    float v = *t.v + t.step * steps; v = roundf(v / (t.step * 0.1f)) * (t.step * 0.1f);   // keep values tidy
    *t.v = clampf(v, t.mn, t.mx);
}

static void cfgPath(char* out, size_t n) { snprintf(out, n, "%scar.cfg", g_exeDir); }
static bool twSave() {
    char p[MAX_PATH]; cfgPath(p, sizeof p); FILE* f = fopen(p, "w"); if (!f) return false;
    fprintf(f, "# car tuning - written by the F1 menu (F5 saves, F9 loads)\n");
    for (auto& t : g_tweaks) fprintf(f, "%s.%s = %g\n", t.page, t.name, *t.v);
    fclose(f); return true;
}
static bool twLoad() {
    char p[MAX_PATH]; cfgPath(p, sizeof p); FILE* f = fopen(p, "r"); if (!f) return false;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '#') continue; char* eq = strchr(line, '='); if (!eq) continue; *eq = 0;
        char* k = line; while (*k == ' ') k++; char* e = k + strlen(k); while (e > k && (e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
        float val = (float)atof(eq + 1);
        for (auto& t : g_tweaks) { char full[128]; snprintf(full, sizeof full, "%s.%s", t.page, t.name); if (!strcmp(full, k)) { *t.v = clampf(val, t.mn, t.mx); break; } }
    }
    fclose(f); return true;
}
static void twResetAll() { for (auto& t : g_tweaks) *t.v = t.def; }
