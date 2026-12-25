// crt_params.h - every look of the television that can be adjusted, in one table.
//
// One row in TV_PARAMS is all a setting needs. It becomes a named field (TV.noise), a slider in the "Picture tube" window, a line in
// tv.txt and a case in the self test. The defaults are what a well kept television of 1997 does. The limits end where glass, phosphor
// or electronics would no longer behave like that, so no slider can turn the picture into a caricature.
#pragma once

enum TvGroup { TG_PICTURE, TG_TUBE, TG_BEAM, TG_POWER, TG_CABLE, TG_CABINET, TG_ROOM, TG_N };
static const char* const TV_GROUPS[TG_N] = { "Picture", "Glass", "Beam and mask", "Phosphor, power", "Cable", "Cabinet", "Room" };

// LIVE is used in every frame. BAKED is part of the pictures that are worked out once, so a change makes them again. SWITCH is baked too, 0 or 1.
enum TvKind { LIVE, BAKED, SWITCH };

//  name              group       kind    normal   lowest  highest  label                          what it does
#define TV_PARAMS(P) \
  P(exposure,         TG_PICTURE, LIVE,   1.0f,    0.5f,   1.6f,    "Exposure",                    "How far the eye is open, for the tube and the room together") \
  P(brightness,       TG_PICTURE, LIVE,   1.0f,    0.5f,   1.4f,    "Tube brightness",             "The light of the tube. The room stays as it is") \
  P(gamma,            TG_PICTURE, LIVE,   2.25f,   1.9f,   2.6f,    "Gamma",                       "How much faster than the signal the beam gets brighter") \
  P(bloom,            TG_PICTURE, LIVE,   0.035f,  0.0f,   0.12f,   "Bloom",                       "The part of all light that is scattered in the eye") \
  P(show_glass,       TG_PICTURE, SWITCH, 1.0f,    0.0f,   1.0f,    "The glass",                   "Reflections and tint in front of the picture") \
  P(show_cabinet,     TG_PICTURE, SWITCH, 1.0f,    0.0f,   1.0f,    "The cabinet and the room",    "Everything around the picture") \
  \
  P(tube_radius,      TG_TUBE,    BAKED,  5.8f,    4.0f,   30.0f,   "Radius of the glass",         "In half screen heights. Small is round, large is nearly flat") \
  P(corner_radius,    TG_TUBE,    BAKED,  0.040f,  0.010f, 0.120f,  "Round corners",               "Radius of the corners of the glass, in half screen heights") \
  P(yoke,             TG_TUBE,    BAKED,  0.005f,  0.0f,   0.025f,  "Barrel error",                "What the coils on the neck add to the curve of the glass") \
  P(glass_tint,       TG_TUBE,    BAKED,  0.32f,   0.0f,   0.8f,    "Tint",                        "Dark glass takes light from the room twice, from the picture once") \
  P(glass_reflection, TG_TUBE,    BAKED,  1.0f,    0.0f,   1.0f,    "Reflections",                 "1 is bare glass, less is a coating against reflections") \
  P(smears,           TG_TUBE,    BAKED,  1.0f,    0.0f,   1.5f,    "Smears",                      "Fingers and a dry cloth: they blur the reflections a little") \
  P(dispersion,       TG_TUBE,    LIVE,   0.34f,   0.0f,   1.2f,    "Color fringes of the glass",  "Thick glass bends blue more than red. In thousandths of the width") \
  P(halation,         TG_TUBE,    LIVE,   0.060f,  0.0f,   0.18f,   "Halation",                    "The part of the light that runs around in the glass") \
  P(halo_ring,        TG_TUBE,    LIVE,   0.30f,   0.0f,   0.8f,    "Halation as a ring",          "How much of that is thrown back by the front of the glass") \
  \
  P(spot_dark,        TG_BEAM,    LIVE,   0.30f,   0.22f,  0.50f,   "Thin beam",                   "Width of the beam where the picture is dark, 1 = a scan line") \
  P(spot_bright,      TG_BEAM,    LIVE,   0.47f,   0.30f,  0.70f,   "Fat beam",                    "Width of the beam where the picture is bright") \
  P(mask_size,        TG_BEAM,    LIVE,   1.0f,    1.0f,   2.5f,    "Mask size",                   "1 is as fine as the desktop's dots allow, 2 has half as many groups") \
  P(mask_depth,       TG_BEAM,    LIVE,   0.31f,   0.0f,   0.60f,   "Mask depth",                  "How much darker it is between the colors") \
  P(damper_wires,     TG_BEAM,    LIVE,   0.0f,    0.0f,   0.30f,   "Damper wires",                "The two thin shadows that only a tube with stripes has") \
  P(convergence,      TG_BEAM,    LIVE,   1.0f,    0.0f,   3.0f,    "Guns that miss",              "How far red and blue drift away from green in the corners") \
  P(corner_falloff,   TG_BEAM,    LIVE,   0.055f,  0.0f,   0.14f,   "Dark corners",                "A beam that lands at an angle makes less light") \
  \
  P(phosphor_ms,      TG_POWER,   LIVE,   9.2f,    1.0f,   25.0f,   "Afterglow, ms",               "Time until the phosphor has lost two thirds of its light") \
  P(phosphor_tail_ms, TG_POWER,   LIVE,   55.0f,   10.0f,  150.0f,  "Last glow, ms",               "The same for the last faint rest of it") \
  P(phosphor_gray,    TG_POWER,   BAKED,  0.24f,   0.0f,   0.8f,    "Gray of the phosphor, %",     "What unlit phosphor sends back of the light in the room") \
  P(flicker,          TG_POWER,   LIVE,   0.30f,   0.0f,   1.2f,    "Flicker, %",                  "How restless the power supply is") \
  P(hum_bar,          TG_POWER,   LIVE,   0.8f,    0.0f,   3.0f,    "Hum bar, %",                  "The mains, wandering through the picture as a soft bar") \
  P(sag,              TG_POWER,   LIVE,   4.0f,    0.0f,   10.0f,   "Sag, %",                      "How much a white picture pulls the power supply down") \
  \
  P(noise,            TG_CABLE,   LIVE,   0.010f,  0.0f,   0.040f,  "Noise",                       "Snow. 0.010 is a good signal, 0.030 a bad antenna") \
  P(ghost,            TG_CABLE,   LIVE,   0.018f,  0.0f,   0.10f,   "Ghost",                       "The part of the signal that runs through the cable twice") \
  P(ghost_delay,      TG_CABLE,   LIVE,   11.0f,   3.0f,   40.0f,   "Ghost distance",              "How much later it arrives, in picture dots") \
  P(ringing,          TG_CABLE,   LIVE,   0.045f,  0.0f,   0.20f,   "Ringing",                     "The amplifier swings over after every edge") \
  P(line_jitter,      TG_CABLE,   LIVE,   0.07f,   0.0f,   0.50f,   "Line jitter",                 "Lines that start too early or too late, in picture dots") \
  P(wobble,           TG_CABLE,   LIVE,   0.10f,   0.0f,   1.0f,    "Wobble",                      "A slow wave through the whole picture, in picture dots") \
  P(top_bend,         TG_CABLE,   LIVE,   0.50f,   0.0f,   4.0f,    "Bent first lines",            "The first lines have not settled yet, in picture dots") \
  \
  P(yellowing,        TG_CABINET, BAKED,  0.70f,   0.0f,   1.6f,   "Yellowing",                   "What sunlight has done to the plastic") \
  P(roughness,        TG_CABINET, BAKED,  0.50f,   0.25f,  0.80f,   "Roughness",                   "Low is polished, high is chalky") \
  P(scratches,        TG_CABINET, BAKED,  1.0f,    0.0f,   3.0f,    "Scratches",                  "How deep they are") \
  P(dust,             TG_CABINET, BAKED,  0.28f,   0.0f,   1.2f,    "Dust, %",                     "How much of the plastic has a speck on it") \
  P(dirt,             TG_CABINET, BAKED,  0.32f,   0.0f,   0.60f,   "Dirt in the corners",         "It collects where nobody wipes") \
  P(rim_gloss,        TG_CABINET, LIVE,   0.055f,  0.0f,   0.15f,   "Shine of the bezel",          "How clearly the picture is mirrored in the slope around it") \
  P(power_light,      TG_CABINET, BAKED,  1.0f,    0.0f,   2.0f,    "Power light",                 "How bright the green LED is. 0 is a dead one") \
  \
  P(lamp,             TG_ROOM,    BAKED,  1.0f,    0.0f,   2.0f,    "Lamp",                        "The warm lamp up left. It makes the shadows") \
  P(window,           TG_ROOM,    BAKED,  1.0f,    0.0f,   2.0f,    "Window",                      "The cool light of the window up right") \
  P(screen_light,     TG_ROOM,    LIVE,   1.0f,    0.0f,   2.0f,    "Light of the screen",         "On the cabinet, the wall and the desk. 1 is what physics says") \
  P(light_smooth_ms,  TG_ROOM,    LIVE,   55.0f,   20.0f,  300.0f,  "Smooth light, ms",            "How slowly that light follows, so that it never flashes")

struct TvParams {
#define TV_FIELD(name, group, kind, normal, low, high, label, what) float name = normal;
    TV_PARAMS(TV_FIELD)
#undef TV_FIELD
};
static TvParams TV;

struct TvParam {
    const char* name; TvGroup group; TvKind kind; float normal, low, high; const char *label, *what; float TvParams::* at;
    float& value(TvParams& p = TV) const { return p.*at; }
};
static const TvParam TV_LIST[] = {
#define TV_ROW(name, group, kind, normal, low, high, label, what) { #name, group, kind, normal, low, high, label, what, &TvParams::name },
    TV_PARAMS(TV_ROW)
#undef TV_ROW
};
static const int TV_COUNT = (int)(sizeof TV_LIST / sizeof *TV_LIST);

static float tvClamp(const TvParam& p, float v) {
    if (!(v >= p.low)) return p.low;                       // also catches what is not a number
    v = std::min(v, p.high);
    return p.kind == SWITCH ? (v >= .5f ? 1.f : 0.f) : v;
}
static str tvNumber(const TvParam& p, float v) {
    char b[32];
    snprintf(b, sizeof b, p.kind == SWITCH ? "%.0f" : p.high >= 10 ? "%.1f" : p.high > .25f ? "%.2f" : "%.3f", v);
    return b;
}
static bool tvIsNormal(const TvParam& p, const TvParams& from = TV) { return tvNumber(p, p.value(const_cast<TvParams&>(from))) == tvNumber(p, p.normal); }
// Changes whenever a baked setting does
static u64 tvBakeKey() {
    u64 key = 14695981039346656037ull;
    for (auto& p : TV_LIST) if (p.kind != LIVE) { u32 bits; const float v = p.value(); memcpy(&bits, &v, 4); key = (key ^ bits) * 1099511628211ull; }
    return key;
}

// ------------------------------------------------------------------ tv.txt
static str tvWrite(const TvParams& from) {
    str o = "# The picture tube of NETSCAPE NAVIGATION. The game sees at once when this file is saved.\r\n"
            "# A line that starts with # is at its normal value. Take the # away to change it.\r\n"
            "# The same settings have sliders: Control Panel, Display, Monitor, Adjust.\r\n";
    int group = -1;
    for (auto& p : TV_LIST) {
        if (p.group != group) { group = p.group; o += str("\r\n# ---- ") + TV_GROUPS[group] + "\r\n"; }
        str line = (tvIsNormal(p, from) ? "# " : "") + str(p.name) + " = " + tvNumber(p, p.value(const_cast<TvParams&>(from)));
        line.resize(std::max<size_t>(line.size() + 1, 30), ' ');
        o += line + "(" + tvNumber(p, p.low) + " to " + tvNumber(p, p.high) + ", normally " + tvNumber(p, p.normal) + ")  " + p.label + ": " + p.what + "\r\n";
    }
    return o;
}
// What the file does not mention is normal, what is out of range goes to the nearest limit, what nobody knows is skipped
static TvParams tvRead(const str& text) {
    TvParams to;
    for (auto& raw : split(text, '\n')) {
        const str line = trim(raw);
        const size_t eq = line.find('=');
        if (line.empty() || line[0] == '#' || eq == str::npos) continue;
        const str name = lower(trim(line.substr(0, eq)));
        str number = trim(line.substr(eq + 1));
        number = swapAll(number.substr(0, number.find_first_of(" \t(")), ",", ".");
        char* end = nullptr;
        const float v = strtof(number.c_str(), &end);
        if (end == number.c_str()) continue;
        for (auto& p : TV_LIST) if (name == p.name) p.value(to) = tvClamp(p, v);
    }
    return to;
}
static struct { std::wstring path; FILETIME stamp = {}; double next = 0; } g_tvFile;
static FILETIME tvStamp() {
    WIN32_FILE_ATTRIBUTE_DATA a = {};
    return GetFileAttributesExW(g_tvFile.path.c_str(), GetFileExInfoStandard, &a) ? a.ftLastWriteTime : FILETIME{};
}
static void tvSave() {
    if (g_tvFile.path.empty()) return;                     // the self test never sets a path
    const str s = tvWrite(TV);
    writeFile(g_tvFile.path, std::vector<u8>(s.begin(), s.end()));
    g_tvFile.stamp = tvStamp();
}
static void tvLoad() {
    FILE* f = _wfopen(g_tvFile.path.c_str(), L"rb");
    if (!f) return;
    str s; char b[4096]; size_t n;
    while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n);
    fclose(f);
    if (!s.empty()) TV = tvRead(s);                        // an editor may have emptied it a moment before writing it
}
static void tvOpen(const std::wstring& path) {
    g_tvFile.path = path;
    g_tvFile.stamp = tvStamp();
    if (g_tvFile.stamp.dwLowDateTime) tvLoad(); else tvSave();
}
// Call it as often as you like: twice a second it looks whether somebody has changed the file
static void tvWatch(double ms) {
    if (g_tvFile.path.empty() || ms < g_tvFile.next) return;
    g_tvFile.next = ms + 500;
    const FILETIME t = tvStamp();
    if (!t.dwLowDateTime || !CompareFileTime(&t, &g_tvFile.stamp)) return;
    g_tvFile.stamp = t;
    tvLoad();
}
