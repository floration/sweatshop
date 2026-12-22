// Character set: printable ASCII + Latin-1 Supplement + the Windows-1252 extras (Western European).
// Glyphs are either a skeleton (ASCII from skeletons.h, or a raw skeleton here), a copy, a base letter plus an
// accent, a superior, or a fraction. Raw skeleton class: 'U' drawn on cap height, 'L' drawn on a 500 x-height.
#pragma once
#include <vector>

enum { K_SK, K_COPY, K_ACC, K_SUP, K_FRAC, K_SPACE };
enum { A_NONE, A_GRAVE, A_ACUTE, A_CIRC, A_TILDE, A_DIER, A_RING, A_CEDIL, A_CARON, A_MACRON };

// Accent skeletons, drawn around x = 0 with the bottom stroke on y = 0 (cedilla hangs below).
static const char* ACC[] = {
    "",
    "M40,0 L-60,110",
    "M-40,0 L60,110",
    "M-110,0 L0,110 L110,0",
    "A-55,40,55,40,180,0 A55,40,55,40,180,360",
    "M-95,40 L-95,41 M95,40 L95,41",
    "A0,65,65,65,0,360",
    "M0,0 L0,-70 L50,-110 L-30,-170",
    "M-110,110 L0,0 L110,110",
    "M-110,30 L110,30",
};

struct GDef { int cp; int kind; int base; int acc; const char* sk; char cls; };

static std::vector<GDef> g_defs;

static void defineGlyphs() {
    auto sk = [](int cp, char cls, const char* s) { g_defs.push_back({ cp, K_SK, 0, 0, s, cls }); };
    auto acc = [](int cp, int base, int a) { g_defs.push_back({ cp, K_ACC, base, a, nullptr, 0 }); };
    g_defs.push_back({ 32, K_SPACE, 0, 0, nullptr, 0 });
    for (int c = 33; c < 127; c++) g_defs.push_back({ c, K_SK, 0, 0, nullptr, 0 });
    g_defs.push_back({ 0xA0, K_SPACE, 0, 0, nullptr, 0 });
    sk(0xA1, 'U', "M0,500 L0,501 M0,280 L0,-200");
    sk(0xA2, 'L', "A230,250,230,250,45,315 M240,600 L240,-100");
    sk(0xA3, 'U', "A270,520,170,180,30,180 L100,60 L40,0 M0,0 L440,0 M0,330 L300,330");
    sk(0xA4, 'U', "A230,350,160,160,0,360 M60,180 L120,240 M400,180 L340,240 M60,520 L120,460 M400,520 L340,460");
    sk(0xA5, 'U', "M0,700 L250,340 L500,700 M250,340 L250,0 M80,280 L420,280 M80,140 L420,140");
    sk(0xA6, 'U', "M0,760 L0,380 M0,240 L0,-100");
    sk(0xA7, 'U', "A200,580,180,110,10,270 A200,360,200,110,90,-270 | A200,140,180,110,90,-170");
    acc(0xA8, 0, A_DIER);
    sk(0xA9, 'U', "A350,350,350,350,0,360 | A360,350,150,170,45,315");
    g_defs.push_back({ 0xAA, K_SUP, 'a', 1, nullptr, 0 });
    sk(0xAB, 'U', "M220,420 L60,250 L220,80 M420,420 L260,250 L420,80");
    sk(0xAC, 'U', "M0,380 L420,380 L420,200");
    g_defs.push_back({ 0xAD, K_COPY, '-', 0, nullptr, 0 });
    sk(0xAE, 'U', "A350,350,350,350,0,360 M250,150 L250,550 L380,550 A380,465,85,85,90,-90 L250,380 M350,380 L470,150");
    acc(0xAF, 0, A_MACRON);
    sk(0xB0, 'U', "A140,580,110,110,0,360");
    sk(0xB1, 'U', "M0,400 L400,400 M200,200 L200,600 M0,40 L400,40");
    g_defs.push_back({ 0xB2, K_SUP, '2', 0, nullptr, 0 });
    g_defs.push_back({ 0xB3, K_SUP, '3', 0, nullptr, 0 });
    acc(0xB4, 0, A_ACUTE);
    sk(0xB5, 'L', "M0,500 L0,-200 M0,220 A210,220,210,220,180,360 M420,500 L420,0");
    sk(0xB6, 'U', "M300,-100 L300,700 M440,-100 L440,700 L200,700 A200,500,200,200,90,270 L300,300");
    sk(0xB7, 'U', "M0,330 L0,331");
    acc(0xB8, 0, A_CEDIL);
    g_defs.push_back({ 0xB9, K_SUP, '1', 0, nullptr, 0 });
    g_defs.push_back({ 0xBA, K_SUP, 'o', 1, nullptr, 0 });
    sk(0xBB, 'U', "M60,420 L220,250 L60,80 M260,420 L420,250 L260,80");
    g_defs.push_back({ 0xBC, K_FRAC, '1', '4', nullptr, 0 });
    g_defs.push_back({ 0xBD, K_FRAC, '1', '2', nullptr, 0 });
    g_defs.push_back({ 0xBE, K_FRAC, '3', '4', nullptr, 0 });
    sk(0xBF, 'U', "A200,170,200,170,340,90 L200,470 M200,700 L200,701");
    const int Agr[6] = { A_GRAVE, A_ACUTE, A_CIRC, A_TILDE, A_DIER, A_RING };
    for (int i = 0; i < 6; i++) acc(0xC0 + i, 'A', Agr[i]);
    sk(0xC6, 'U', "M0,0 L340,700 L720,700 M380,700 L380,0 L720,0 M380,360 L680,360 M120,240 L380,240");
    acc(0xC7, 'C', A_CEDIL);
    const int Egr[4] = { A_GRAVE, A_ACUTE, A_CIRC, A_DIER };
    for (int i = 0; i < 4; i++) acc(0xC8 + i, 'E', Egr[i]);
    for (int i = 0; i < 4; i++) acc(0xCC + i, 'I', Egr[i]);
    sk(0xD0, 'U', "M0,0 L0,700 L200,700 A200,350,280,350,90,-90 L0,0 M-90,360 L160,360");
    acc(0xD1, 'N', A_TILDE);
    const int Ogr[5] = { A_GRAVE, A_ACUTE, A_CIRC, A_TILDE, A_DIER };
    for (int i = 0; i < 5; i++) acc(0xD2 + i, 'O', Ogr[i]);
    sk(0xD7, 'U', "M40,100 L360,420 M40,420 L360,100");
    sk(0xD8, 'U', "A270,350,270,350,0,360 M30,-40 L510,740");
    for (int i = 0; i < 4; i++) acc(0xD9 + i, 'U', Egr[i]);
    acc(0xDD, 'Y', A_ACUTE);
    sk(0xDE, 'U', "M0,0 L0,700 M0,560 L260,560 A260,400,160,160,90,-90 L0,240");
    sk(0xDF, 'L', "M0,0 L0,580 A190,580,190,170,180,-80 L200,400 A220,200,200,200,90,-120");
    for (int i = 0; i < 6; i++) acc(0xE0 + i, 'a', Agr[i]);
    sk(0xE6, 'L', "M400,0 L400,330 A200,330,200,170,0,155 M400,280 L190,280 A190,140,190,140,90,300 L400,110 M400,250 L800,250 A600,250,200,250,0,320");
    acc(0xE7, 'c', A_CEDIL);
    for (int i = 0; i < 4; i++) acc(0xE8 + i, 'e', Egr[i]);
    for (int i = 0; i < 4; i++) acc(0xEC + i, 0x131, Egr[i]);
    sk(0xF0, 'L', "A220,250,220,250,0,360 M440,250 A160,250,280,500,0,110 M150,700 L360,600");
    acc(0xF1, 'n', A_TILDE);
    for (int i = 0; i < 5; i++) acc(0xF2 + i, 'o', Ogr[i]);
    sk(0xF7, 'U', "M0,300 L400,300 M200,520 L200,521 M200,80 L200,81");
    sk(0xF8, 'L', "A230,250,230,250,0,360 M20,-30 L440,530");
    for (int i = 0; i < 4; i++) acc(0xF9 + i, 'u', Egr[i]);
    acc(0xFD, 'y', A_ACUTE);
    sk(0xFE, 'L', "M0,750 L0,-200 | A220,250,220,250,0,360");
    acc(0xFF, 'y', A_DIER);
    sk(0x131, 'L', "M0,0 L0,500");
    sk(0x152, 'U', "A300,350,300,350,90,270 L720,0 M300,700 L720,700 M460,700 L460,0 M460,360 L680,360");
    sk(0x153, 'L', "A220,250,220,250,0,360 | M440,250 L880,250 A660,250,220,250,0,320");
    acc(0x160, 'S', A_CARON);
    acc(0x161, 's', A_CARON);
    acc(0x178, 'Y', A_DIER);
    acc(0x17D, 'Z', A_CARON);
    acc(0x17E, 'z', A_CARON);
    sk(0x192, 'U', "A290,610,90,90,60,180 L130,-100 A40,-100,90,90,0,-150 M70,420 L330,420");
    acc(0x2C6, 0, A_CIRC);
    acc(0x2DC, 0, A_TILDE);
    sk(0x2013, 'U', "M0,280 L460,280");
    sk(0x2014, 'U', "M0,280 L920,280");
    sk(0x2018, 'U', "M10,560 L10,610 L40,700");
    sk(0x2019, 'U', "M30,700 L30,650 L0,560");
    sk(0x201A, 'U', "M30,30 L30,-20 L0,-110");
    sk(0x201C, 'U', "M10,560 L10,610 L40,700 M150,560 L150,610 L180,700");
    sk(0x201D, 'U', "M30,700 L30,650 L0,560 M170,700 L170,650 L140,560");
    sk(0x201E, 'U', "M30,30 L30,-20 L0,-110 M170,30 L170,-20 L140,-110");
    sk(0x2020, 'U', "M200,700 L200,-150 M40,480 L360,480");
    sk(0x2021, 'U', "M200,700 L200,-150 M40,500 L360,500 M40,120 L360,120");
    sk(0x2022, 'U', "A60,330,30,30,0,360");
    sk(0x2026, 'U', "M0,0 L0,1 M220,0 L220,1 M440,0 L440,1");
    sk(0x2030, 'U', "M0,0 L460,700 | A100,580,100,120,0,360 | A360,120,100,120,0,360 | A620,120,100,120,0,360");
    sk(0x2039, 'U', "M220,420 L60,250 L220,80");
    sk(0x203A, 'U', "M60,420 L220,250 L60,80");
    sk(0x20AC, 'U', "A300,350,270,350,50,310 M0,420 L360,420 M0,280 L340,280");
    sk(0x2122, 'U', "M0,700 L240,700 M120,700 L120,420 M320,420 L320,700 L420,540 L520,700 L520,420");
}
