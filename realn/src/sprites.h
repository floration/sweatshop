// All the pixel art. Every sprite is 8x8 (bosses and two big props are 16x16), written as text below and baked into
// one RGBA atlas at startup. Letters are palette slots, so one drawing can be recoloured for many monsters / tiers:
//   P D L  main colour, its shade and highlight      S s T  second colour      M m  metal (item tier)   Q  gem / cloth
//   k x    outline-dark / black      w white   g G greys   y Y gold   r red   b blue   c cyan   o orange   p purple
//   n N    wood / dark wood          f skin    h H greens  m pink    e  pupil
#pragma once
#include "game.h"

struct Pal { Col c[128]; };
static Pal palBase() {
  Pal p;
  for (auto& c : p.c) c = rgba(0, 0, 0, 0);
  p.c['k'] = rgba(.1f, .08f, .12f); p.c['x'] = rgba(.03f, .03f, .05f); p.c['e'] = rgba(.03f, .03f, .05f);
  p.c['w'] = rgba(1, 1, 1); p.c['g'] = rgba(.64f, .64f, .68f); p.c['G'] = rgba(.38f, .38f, .43f);
  p.c['y'] = rgba(1, .83f, .25f); p.c['Y'] = rgba(.72f, .52f, .12f); p.c['r'] = rgba(.92f, .2f, .2f);
  p.c['b'] = rgba(.28f, .45f, .95f); p.c['c'] = rgba(.5f, .9f, 1); p.c['o'] = rgba(1, .55f, .15f);
  p.c['p'] = rgba(.62f, .3f, .92f); p.c['n'] = rgba(.52f, .34f, .2f); p.c['N'] = rgba(.32f, .2f, .12f);
  p.c['f'] = rgba(.97f, .79f, .63f); p.c['h'] = rgba(.34f, .74f, .3f); p.c['H'] = rgba(.17f, .46f, .2f);
  p.c['m'] = rgba(1, .5f, .72f);
  p.c['P'] = rgba(.6f, .6f, .6f); p.c['D'] = rgba(.4f, .4f, .4f); p.c['L'] = rgba(.8f, .8f, .8f);
  p.c['S'] = rgba(.5f, .5f, .5f); p.c['s'] = rgba(.3f, .3f, .3f); p.c['T'] = rgba(.75f, .75f, .75f);
  p.c['M'] = rgba(.75f, .78f, .85f); p.c['m'] = rgba(.45f, .47f, .52f); p.c['Q'] = rgba(.5f, .7f, 1);
  return p;
}
static void palP(Pal& p, Col c) { p.c['P'] = c; p.c['D'] = mulc(c, .62f); p.c['L'] = mixc(c, rgba(1, 1, 1), .38f); }
static void palS(Pal& p, Col c) { p.c['S'] = c; p.c['s'] = mulc(c, .62f); p.c['T'] = mixc(c, rgba(1, 1, 1), .38f); }
static void palM(Pal& p, Col c) { p.c['M'] = c; p.c['m'] = mulc(c, .6f); }

static int bakeRows(const char* const* rows, int w, int h, const Pal& p) {
  int id = sprNew(w, h);
  for (int y = 0; y < h; y++) {
    const char* r = rows[y]; int L = (int)strlen(r);
    for (int x = 0; x < w; x++) {
      char ch = x < L ? r[x] : '.';
      if (ch == '.' || ch == ' ') continue;
      Col c = p.c[ch & 127];
      if (c.a > 0) sprPut(id, x, y, c);
    }
  }
  return id;
}
static int bake8(const char* const* rows, const Pal& p) { return bakeRows(rows, 8, 8, p); }
static int bake16(const char* const* rows, const Pal& p) { return bakeRows(rows, 16, 16, p); }
// 8x8 working copy so drawings can be combined / altered before baking
struct Buf8 { char r[8][9]; const char* rows[8]; };
static void bufLoad(Buf8& b, const char* const* rows) {
  for (int y = 0; y < 8; y++) { int L = (int)strlen(rows[y]); for (int x = 0; x < 8; x++) b.r[y][x] = x < L ? rows[y][x] : '.'; b.r[y][8] = 0; b.rows[y] = b.r[y]; }
}
static void bufOver(Buf8& b, const char* const* rows) {
  for (int y = 0; y < 8; y++) { int L = (int)strlen(rows[y]); for (int x = 0; x < 8 && x < L; x++) if (rows[y][x] != '.') b.r[y][x] = rows[y][x]; }
}
// walking frame: feet step apart
static void bufStep(Buf8& b) {
  char row[9]; memcpy(row, b.r[7], 9);
  for (int x = 0; x < 8; x++) b.r[7][x] = '.';
  for (int x = 0; x < 4; x++) if (row[x] != '.' && x > 0) b.r[7][x - 1] = row[x];
  for (int x = 4; x < 8; x++) if (row[x] != '.' && x < 7) b.r[7][x + 1] = row[x];
}

// ================= characters (facing right, hand at (6,4)) =================
static const char* CL_KNIGHT[8] = {"..PPP...", ".PLPPP..", ".PPkkP..", "..PPP...", ".SPPPSf.", "..SSS...", "..P.P...", ".DD.DD.."};
static const char* CL_RANGER[8] = {"..PPP...", ".PPLPP..", ".PPffk..", "..fff...", ".PPSPPf.", "..PSP...", "..s.s...", ".ss.ss.."};
static const char* CL_MAGE[8] = {"...PP...", "..PPP...", ".SSSSS..", "..ffk...", ".PPSPPf.", ".PPPPP..", ".PPPPP..", ".DD.DD.."};
static const char* CL_ROGUE[8] = {"..PPP...", ".PPPPP..", ".PPfrf..", "..SSSS..", ".PPPPPf.", "..PDP...", "..P.P...", ".DD.DD.."};
static const char* CL_PRIEST[8] = {"..yyy...", "..fff...", "..ffk...", ".PSSSP..", ".PPSPPf.", ".PPSPP..", ".PPPPP..", ".DDDDD.."};
static const char* CL_BERSERK[8] = {"w....w..", "wSSSSw..", ".SffkS..", "..fff...", ".PPPPPf.", ".PNNPP..", "..P.P...", ".DD.DD.."};
static const char* const* CL_ART[NCLASS] = {CL_KNIGHT, CL_RANGER, CL_MAGE, CL_ROGUE, CL_PRIEST, CL_BERSERK};
static const char* WO_SWORD[8] = {"......M.", "......M.", "......M.", ".....yyy", "........", "........", "........", "........"};
static const char* WO_BOW[8] = {"........", "......n.", ".......n", "......wn", ".......n", "......wn", "......n.", "........"};
static const char* WO_STAFF[8] = {"......QQ", "......QQ", ".......n", ".......n", ".......n", ".......n", ".......n", ".......n"};
static const char* WO_DAGGER[8] = {"........", "........", ".......M", ".......M", ".......y", "........", "........", "........"};
static const char* WO_WAND[8] = {"........", ".......Q", ".......n", ".......n", "........", "........", "........", "........"};
static const char* WO_AXE[8] = {".....MnM", ".....MnM", "......n.", "......n.", "........", "........", "........", "........"};
static const char* const* WO_ART[NWT] = {WO_SWORD, WO_BOW, WO_STAFF, WO_DAGGER, WO_WAND, WO_AXE};

// ================= monsters (facing right) =================
enum { ET_SLIME, ET_CRAB, ET_BIRD, ET_BEAST, ET_HUMAN, ET_GOLEM, ET_WISP, ET_EYE, ET_SPIKE, ET_SERPENT, ET_TREE, ET_SKULL, ET_BUG,
       ET_SHROOM, ET_IMP, ET_ARCHER, ET_CASTER, ET_TOAD, ET_GHOST, NET_ };
static const char* E_ART[NET_][8] = {
  {"........", "...LL...", "..LPPP..", ".LPPPPP.", ".PwxPwx.", ".PPPPPP.", "PPPDDPPP", ".DDDDDD."},   // slime
  {"LL....LL", "L.L..L.L", ".L.ww.L.", "..PxPxP.", ".PPPPPP.", "PLPPPPLP", "P.D..D.P", "..D..D.."},   // crab
  {"........", "L......L", "LL....LL", ".LLPPLL.", "..PPPPxy", "...PPP..", "...D.D..", "........"},   // bird
  {"........", "......LD", "D....PPP", ".DPPPPxP", ".PPPPPPw", ".PPPPPP.", ".D.D.D.D", ".D...D.."},   // beast
  {"..DDD...", ".DPPPD..", "..LLx...", "..LLL..g", ".PPPPLg.", ".DPPPDg.", "..P.P...", ".DD.DD.."},   // humanoid warrior
  {"..PPPP..", ".PyPPyP.", ".PPPPPP.", "LPDPPDPL", "LPPPPPPL", "DPPDDPPD", ".PP..PP.", ".DD..DD."},   // golem
  {"...L....", "..LPL...", ".LPPPL..", ".PwPwP..", ".PPPPPL.", "..PPPP..", "...PP.P.", "....P..."},   // wisp
  {"..D..D..", "D.DDDD.D", ".DwwwwD.", "DwPPPwwD", "DwPxPwwD", ".DwwwwD.", "D.DDDD.D", "..D..D.."},   // eye
  {"....L...", "..L.LP..", "..LPLP.L", ".LPPPPLP", ".PPwPwPD", "LPPPPPPD", ".DPPPPD.", "..DDDD.."},   // crystal
  {"........", ".....PP.", "....PPxw", "....PPP.", "..PPP...", ".PDP....", "PPP..PP.", ".DPPPD.."},   // serpent
  {"..LLPL..", ".LPPPPP.", "LPPPPPPD", ".DPPPPD.", "..nnnn..", "..nynyn.", "..nnnn..", ".nn..nn."},   // treant
  {"..www...", ".wwwww..", ".wxwxw..", "..www..g", ".g.w.gg.", "..www.g.", "..g.g...", ".gg.gg.."},   // skeleton
  {"........", ".ww.ww..", ".wwPww..", "..PkPk..", ".PkPkPx.", "..PkPk..", "...D.D..", "........"},   // bug
  {"..LPPL..", ".PPwPPP.", "PwPPPwPP", "PPPPPPPP", "..wwww..", "..wxwx..", "..wwww..", ".ww..ww."},   // mushroom
  {".D...D..", ".DPPPD..", ".PyPyP..", "..PPP...", ".DPPPDP.", "D.PPP..P", "..P.P...", ".D...D.."},   // imp
  {"..DDD...", ".DPPPD..", "..LLx..n", "..LLL.wn", ".PPPPLwn", ".DPPPD.n", "..P.P...", ".DD.DD.."},   // archer
  {"..PPP..y", ".PPPPP.n", ".PDyDP.n", ".PPPPPLn", ".PPPPP.n", ".PPDPP.n", ".PPPPP.n", ".DDDDD.."},   // caster
  {"........", ".LL..LL.", "LwxLLwxL", "PPPPPPPP", "PDDDDDDP", "PPPPPPPP", "LP.PP.PL", "D..DD..D"},   // toad
  {"..LLL...", ".LPPPL..", ".PxPxP..", ".PPPPP..", ".PPPPPL.", "PPPPPP..", "P.PP.P..", "..P..P.."},   // ghost
};
static const uint8_t ETPL[] = {
  ET_CRAB, ET_BIRD, ET_SLIME, 0, ET_HUMAN, ET_BUG, ET_SLIME, ET_BEAST, 0, ET_TOAD, ET_SERPENT, ET_CASTER, ET_WISP, 0,
  ET_BEAST, ET_TREE, ET_ARCHER, ET_SHROOM, 0, ET_CRAB, ET_WISP, ET_SERPENT, ET_HUMAN, 0, ET_BEAST, ET_SPIKE, ET_GOLEM, ET_GHOST, 0,
  ET_GOLEM, ET_BIRD, ET_HUMAN, ET_SERPENT, 0, ET_IMP, ET_BIRD, ET_EYE, ET_GHOST, 0, 0,
  ET_CRAB, ET_SERPENT, ET_SPIKE, 0, ET_SKULL, ET_ARCHER, ET_GHOST, 0, ET_SPIKE, ET_HUMAN, ET_EYE, 0, ET_SLIME, ET_WISP, ET_GOLEM, 0,
  0, 0, 0, 0, ET_GOLEM, ET_HUMAN, ET_GHOST, 0};
enum { BT_GIANT, BT_BLOB, BT_BEAST, BT_KING, BT_CRYSTAL, BT_SERPENT, BT_EYE, BT_GOLEM, NBT };
static const char* B_ART[NBT][16] = {
  {"......PPPP......", ".....PLLLPP.....", ".....PkkkkP.....", ".....PPPPPP...w.", "......PPPP...wg.", "...SSPPPPPPSSg..",
   "..SPPPPPPPPPyy..", "..SPLPPPPPPPfy..", "..fPPPSSSSPP....", "..f.PPSSSSPP....", "....PPPPPPPP....", "....DPPDDPPD....",
   "....PPP..PPP....", "....PPP..PPP....", "...DDDD..DDDD...", "...DDDD..DDDD..."},
  {"................", "......LLLL......", "....LLPPPPLL....", "...LPPPPPPPPL...", "..LPPPPPPPPPPL..", "..PPwwPPPPwwPP..",
   "..PPwxPPPPwxPP..", ".PPPPPPPPPPPPPP.", ".PPPPPDDDDPPPPP.", ".PPPPDrrrrDPPPP.", "PPPPPPDDDDPPPPPP", "PPPPPPPPPPPPPPPP",
   "PDPPPPPPPPPPPPDP", ".DDPPPPPPPPPPDD.", "..DDDDDDDDDDDD..", "................"},
  {"..........w..w..", "..........ww.w..", "...........www..", "...........PPP..", "..........PPxPP.", "D........PPPPPw.",
   ".D.PPPPPPPPPP...", "..PPPPPPPPPPP...", ".PPLPPPPPPPPP...", ".PPPPPPPPPPPP...", ".PPPPPPPPPPPD...", "..PPD.....PPD...",
   "..PP.......PP...", "..PP.......PP...", "..DD.......DD...", "................"},
  {".....y.y.y......", ".....yyyyy...SS.", "....PPPPPPP..SS.", "....PfxffxP...n.", "....PffffffP..n.", "....PPffffP...n.",
   "...SPPPPPPPS..n.", "..SPPPPSPPPPSfn.", "..PPPPPSPPPPP.n.", "..PPPPPSPPPPP.n.", ".PPPPPPSPPPPPPn.", ".PPPPPPSPPPPPPn.",
   ".PPPPPPPPPPPPP..", "PPPPPPPPPPPPPPP.", "DDDDDDDDDDDDDDD.", "................"},
  {".......L........", "......LL....L...", "..L...LP...LL...", "..LL.LPP..LP....", "...LLPPPPLPP....", "...LPPPPPPPP..L.",
   ".L.PPwwPPwwPPLL.", ".LLPPwxPPwxPPP..", "..LPPPPPPPPPPP..", "...PPPPDDPPPPPL.", "..PPPPDrrDPPPPLL", ".LPPPPPDDPPPPP..",
   "..DPPPPPPPPPPD..", "...DDPPPPPPDD...", ".....DDDDDD.....", "................"},
  {"..........PPPP..", ".........PPPPPP.", ".........PxPPPLw", "..........PPPPw.", "...PPPP...PPP...", "..PLLLPP..PPP...",
   ".PLPPPPPP.PPP...", ".PPP..PPPPPP....", ".PPP...PPPPD....", ".PPPD...........", "..PPPPPPPPPP....", "...DPPPPPPPPPP..",
   ".........DPPPP..", "..PPPPPPPPPPPD..", ".DPPPPPPPPPDD...", "..DDDDDDDDD....."},
  {".......yy.......", "..y....yy....y..", "...y..DDDD..y...", "....DDDDDDDD....", "...DwwwwwwwwD...", "..DwwwwPPwwwwD..",
   "yyDwwwPPPPwwwDyy", "yyDwwPPxxPPwwDyy", "..DwwPPxxPPwwD..", "..DwwwPPPPwwwD..", "...DwwwPPwwwD...", "....DDDDDDDD....",
   "...y..DDDD..y...", "..y....yy....y..", ".......yy.......", "................"},
  {"....PPPPPPPP....", "...PLLPPPPLLP...", "...PPyyPPyyPP...", "...PPPPPPPPPP...", ".LLPPPDDDDPPPLL.", "LPPPPDooooDPPPPL",
   "LPPLPDooooDPLPPL", "LPPPPPDDDDPPPPPL", "DPP.PPPPPPPP.PPD", "DPP.PPPPPPPP.PPD", ".DD.PPPDDPPP.DD.", "....PPP..PPP....",
   "....PPP..PPP....", "...DPPP..PPPD...", "...DDDD..DDDD...", "................"},
};
static int bossTpl(int t) {
  switch (t) {
    case 3: case 55: return BT_GOLEM;
    case 8: return BT_GIANT;
    case 13: return BT_BLOB;
    case 18: case 33: return BT_BEAST;
    case 23: case 47: return BT_KING;
    case 28: case 38: return BT_CRYSTAL;
    case 39: return BT_EYE;
    case 43: case 51: return BT_SERPENT;
    case 56: return BT_BEAST;     // Gilded Caravan
    case 57: return BT_CRYSTAL;   // Star Shard
    case 58: return BT_GIANT;     // Warband Chieftain
    case 59: return BT_EYE;       // Void Rift
    case 63: return BT_KING;      // The Hollow Sovereign
  }
  return BT_GIANT;
}

// ================= projectiles (grey, tinted when drawn; drawn pointing right) =================
static const char* PJ_ART[NPJ][8] = {
  {"........", "..gggg..", ".gLLLLg.", ".gLwwLg.", ".gLwwLg.", ".gLLLLg.", "..gggg..", "........"},   // orb
  {"........", "........", "......g.", "gLLLLwwg", "gLLLLwwg", "......g.", "........", "........"},   // shard
  {"...w....", "...L....", "..gLg...", "wLLwLLw.", "..gLg...", "...L....", "...w....", "........"},   // star
  {"........", "g..gg...", ".gLLLLg.", "gLLLwwLg", ".gLLwwLg", "g.gLLLg.", "...gg...", "........"},   // fire
  {"........", "..LLLL..", ".L....L.", ".L.w..L.", ".L....L.", ".L....L.", "..LLLL..", "........"},   // bubble
  {"........", "ww....ww", "wLLLLLLw", "wLLLLLLw", "ww....ww", "........", "........", "........"},   // bone
  {"........", "......Lg", "....LLLg", "..LLwLg.", ".LLwLLg.", "gLLLg...", "gg......", "........"},   // leaf
  {"..gggg..", ".gLLLLg.", "gLwLLLGg", "gLLLLLGg", "gLLLLGGg", "gLLLGGGg", ".gGGGGg.", "..gggg.."},   // rock
  {"........", "...g....", "..gLLg..", "gLLLwwwL", "..gLLg..", "...g....", "........", "........"},   // ice
  {"........", "..g..g..", ".gLLLLg.", "..LwwL..", "..LwwL..", ".gLLLLg.", "..g..g..", "........"},   // spore
  {"........", "..LLLL..", ".LwwwwL.", ".LGwGwL.", ".LwwwwL.", "..LwLw..", "........", "........"},   // skull
  {"...gL...", ".....Lw.", "......Lw", "......Lw", "......Lw", "......Lw", ".....Lw.", "...gL..."},   // blade
  {"........", "........", "........", "gLLLLLww", "........", "........", "........", "........"},   // needle
  {"........", "...gg...", "..gLLg..", ".gLwLLg.", ".gLLLLg.", ".gLLLLg.", "..gggg..", "........"},   // venom
  {"........", "........", "g.....g.", "LLLLLLLw", "g.....g.", "........", "........", "........"},   // arrow
  {"........", "........", "...gLLL.", "GGgLwwww", "...gLLL.", "........", "........", "........"},   // dagger
  {"..LLL...", ".LwwL...", ".LwLGG..", "..LGGG..", "...GG...", "...G....", "........", "........"},   // axe
  {"........", "........", "..gLL...", "gLLwwwL.", "..gLL...", "........", "........", "........"},   // bolt
};
static bool pjSpins(int pj) { return pj == PJ_STAR || pj == PJ_BONE || pj == PJ_AXE || pj == PJ_ROCK; }
static bool pjAims(int pj) { return !pjSpins(pj) && pj != PJ_ORB && pj != PJ_BUBBLE && pj != PJ_SPORE && pj != PJ_SKULL; }

// ================= items =================
static const char* IT_WEAPON[NWT][8] = {
  {"......wM", ".....MMm", "....MMm.", ".y.MMm..", "..yMm...", "..Ny....", ".N..y...", "N......."},
  {"..Nn....", "..w.n...", "..w..n..", "..w...n.", "..w...n.", "..w..n..", "..w.n...", "..Nn...."},
  {"......QQ", ".....QwQ", "....nQQ.", "...n....", "..n.....", ".n......", "n.......", "........"},
  {"........", "......wM", ".....MM.", "....MM..", "..yMm...", "..Ny....", ".N.y....", "........"},
  {"......Q.", ".....QwQ", "......Q.", ".....n..", "....n...", "...n....", "..N.....", "........"},
  {"..MMM...", ".MwMMn..", ".MMMMn..", "..MM.n..", ".....n..", ".....n..", ".....N..", ".....N.."},
};
static const char* IT_ABIL[NWT][8] = {
  {"MMMMMMMM", "MQQyyQQM", "MQQyyQQM", "MyyyyyyM", "MQQyyQQM", ".MQyyQM.", "..MyyM..", "...MM..."},
  {".w.w.w..", ".M.M.M..", ".n.n.n..", "nnnnnn..", "NnnnnN..", "NnQQnN..", "NnnnnN..", ".NNNN..."},
  {"........", ".QQQQQQ.", ".QmmmmQw", ".QmyymQw", ".QmyymQw", ".QmmmmQw", ".QQQQQQw", "..wwwwww"},
  {"...QQ...", "..QQQQ..", "..QxxQ..", ".QQQQQQ.", ".QQQQQQ.", "QQQQQQQQ", "QQ.QQ.QQ", "Q...Q..Q"},
  {".QQQQQQ.", ".QQyyQQ.", ".QyyyyQ.", ".QQyyQQ.", ".QQyyQQ.", ".QQQQQQw", ".QQQQQQw", "..wwwwww"},
  {"w......w", "wM.MM.Mw", ".MMMMMM.", "MMMyyMMM", "MMxMMxMM", "MMxMMxMM", "MM.MM.MM", "M......M"},
};
static const char* IT_ARMOR[3][8] = {
  {"MMM..MMM", "MMMMMMMM", ".MyMMyM.", ".MMMMMM.", ".MmMMmM.", ".MMMMMM.", ".MmyymM.", "..MMMM.."},
  {"QQ....QQ", "QQQ..QQQ", ".QQQQQQ.", ".QNQQNQ.", ".QQQQQQ.", ".QNNNNQ.", ".QQQQQQ.", "..QQQQ.."},
  {"..Q..Q..", ".QQQQQQ.", ".QQyyQQ.", "..QyyQ..", ".QQyyQQ.", ".QQyyQQ.", "QQQyyQQQ", "QQQQQQQQ"},
};
static const char* IT_RING[8] = {"...QQ...", "..QwQQ..", "..QQQQ..", "..MMMM..", ".M....M.", ".M....M.", "..M..M..", "...MM..."};
static const char* IT_POT[8] = {"...nn...", "...ww...", "..wQQw..", ".wQQQQw.", ".QQwQQQ.", ".QQQQQQ.", ".QQQQQQ.", "..QQQQ.."};
static const char* IT_EGG[8] = {"...ww...", "..wwww..", ".wwQwww.", ".wwwwQw.", ".wQwwww.", ".wwwQww.", ".wwwwww.", "..wwww.."};
static const char* IT_UNIQ[][8] = {
  {"......wc", ".....cwc", "....cwc.", ".b.cwc..", "..bwc...", "..yb....", ".y..b...", "y......."},   // Tidebreaker
  {"..ww....", "..c.w...", "..c..w..", "..c...b.", "..c...b.", "..c..w..", "..c.w...", "..ww...."},   // Hailstorm
  {"c....y..", "....yyy.", "...ypwpy", "....yyy.", "...n.y..", "..n....c", ".n......", "n......."},   // Orrery Staff
  {"w......w", ".w....w.", "..r..r..", "...rr...", "...rr...", "..y..y..", ".N....N.", "N......N"},   // Twin Fangs
  {"...yy...", "..y..y..", ".yyyyyy.", ".yhwwhy.", ".yhhwhy.", ".yhhhhy.", ".yyyyyy.", "...yy..."},   // Lantern of Ending
  {"..pGG...", ".pwGGn..", ".pGGGn..", "..pG.n..", ".....n..", ".....n..", ".....N..", ".....N.."},   // Gravecleaver
  {"yyyyyyyy", "ywwwwwwy", "ywwoowwy", "ywoyyowy", "ywwoowwy", ".ywwwwy.", "..yyyy..", "...yy..."},   // Aegis of Dawn
  {".c.c.c..", ".w.w.w..", ".b.b.b..", "bbbbbb..", "bbybbb..", "bbbybb..", "bbybbb..", ".bbbb..."},   // Stormquiver
  {".bbbbbb.", ".bkkkkbw", ".bkywkbw", ".bkkywbw", ".bkkkkbw", ".bbbbbbw", "..wwwwww", "........"},   // Comet Codex
  {"...pp...", "..pkkp..", "..pwkp..", ".pkkkkp.", ".pkwkkp.", "pkkkkwkp", "pk.kk.kp", "p...p..p"},   // Veil of Nothing
  {".hhhhhh.", ".hyhhyhw", ".hhyyhhw", ".hyyyyhw", ".hhyyhhw", ".hyhhyhw", ".hhhhhhw", "..wwwwww"},   // Tome of Rebirth
  {"o......o", "oy.yy.yo", ".yrrrry.", "yrrrrrry", "yrxrrxry", "yrxrrxry", "yr.rr.ry", "y......y"},   // Warhorn Helm
  {"oo....oo", "ooy..yoo", ".oyyyyo.", ".oyrryo.", ".oyrryo.", ".oyyyyo.", ".oryyro.", "..oooo.."},   // Phoenix Mantle
  {"kk....kk", "kpk..kpk", ".kkkkkk.", ".kpkkpk.", ".kkkkkk.", ".kppppk.", ".kkkkkk.", "..kkkk.."},   // Shadowweave
  {"..b..b..", ".bbbbbb.", ".bwbbyb.", "..bybb..", ".bbbbwb.", ".byb.bb.", "bbbbbybb", "bwbbbbbb"},   // Starwoven Robe
  {"..rhb...", ".rwyhb..", "..myp...", "..yyyy..", ".y....y.", ".y....y.", "..y..y..", "...yy..."},   // Band of the Hoard
  {"...rr...", "..rwrr..", "..rrrr..", "..GGGG..", ".G....G.", ".G....G.", "..G..G..", "...GG..."},   // Bloodstone Ring
};
static const Col TIERC[12] = {rgba(.62f, .42f, .3f), rgba(.6f, .6f, .63f), rgba(.8f, .82f, .87f), rgba(.55f, .7f, .92f),
                              rgba(.4f, .85f, .8f), rgba(1, .82f, .3f), rgba(.75f, .6f, 1), rgba(.55f, .32f, .78f),
                              rgba(1, .55f, .2f), rgba(.42f, .42f, .6f), rgba(.42f, .92f, .42f), rgba(1, .42f, .62f)};
static const Col RINGC[6] = {rgba(.85f, .5f, .3f), rgba(.82f, .84f, .9f), rgba(.42f, .8f, .55f), rgba(.35f, .5f, 1), rgba(.95f, .3f, .35f), rgba(.85f, .95f, 1)};

// ================= pets, world bits =================
static const char* PET_ART[NPET][8] = {
  {"........", "w..PP..w", "wwPLLPww", ".wPxPxw.", "..PPPP..", "...PP...", "........", "........"},
  {"...L....", "..LPL...", ".LPwPL..", ".PwxwP..", ".PPPPP..", "..PPP...", "...P....", "........"},
  {"........", ".....D.D", ".....PPP", "D.PPPPxP", ".PPPPPPw", ".PPPPP..", ".D.D.D..", "........"},
  {"...y....", "..yo....", "..oPPP..", ".oPPxPy.", ".PPPPP..", "..PPP...", "..y.y...", "........"},
};
static const char* DC_TREE[8] = {"..LLPP..", ".LLPPPP.", "LLPPPPPD", "LPPPPPDD", ".PPPPDD.", "...nn...", "...nN...", "..NnnN.."};
static const char* DC_PINE[8] = {"...w....", "..wPP...", "..PPP...", ".wPPPP..", ".PPPPPD.", "wPPPPPDD", "...nN...", "...nN..."};
static const char* DC_PALM[8] = {".hh..hh.", "hHhhhhHh", "h..nn..h", "....n...", "....n...", "...n....", "...n....", "..NnN..."};
static const char* DC_ROCK[8] = {"........", "...LLP..", "..LLPPP.", ".LPPPPPD", ".PPPPPDD", "PPPPPDDD", ".DDDDDD.", "........"};
static const char* DC_CACTUS[8] = {"...hh...", "...hH...", "h..hH...", "hH.hH.h.", "hHhhHhH.", "...hH.H.", "...hH...", "...hH..."};
static const char* DC_DEAD[8] = {"N.....N.", ".N...N..", "..N.N..N", "N..NN.N.", ".N.NNN..", "...NN...", "...NN...", "..NNNN.."};
static const char* DC_ICE[8] = {"...c....", "..cw..c.", "..cw.cw.", ".ccwccw.", ".cbccbc.", ".cbcbbc.", "bbbbbbbb", "........"};
static const char* DC_SPIRE[8] = {"...L....", "...LP...", "..LPP...", "..LPPD..", ".LPPPD..", ".LPPPDD.", "LPPPPDDD", "DDDDDDDD"};
static const char* DC_PILLAR[8] = {"PPPPPPPP", ".LPPPPD.", ".LPPPPD.", ".LPPPPD.", ".LPPPPD.", ".LPPPPD.", ".LPPPPD.", "DDDDDDDD"};
static const char* DC_FLOWER[8] = {"........", "..Q.....", ".QyQ..Q.", "..Q..QyQ", "..h...Q.", ".h.h..h.", "....h...", "........"};
static const char* DC_REED[8] = {"..n...n.", "..N.n.N.", "..h.N.h.", "..h.h.h.", ".h..h.h.", ".h.h..h.", "..hh.h..", "........"};
static const char* DC_BUSH[8] = {"........", "........", "..LPP...", ".LPPPP..", "LPPPPPD.", "PPPDPPD.", ".DDDDD..", "........"};
static const char* DC_BONES[8] = {"........", "........", ".w...ww.", "..w.wxw.", "...w.ww.", "..w.w...", ".w...w..", "........"};
static const char* DC_PEBBLE[8] = {"........", "........", "........", "...LP...", "..PPPD..", "...DD...", "........", "........"};
static const char* DC_TUFT[8] = {"........", "........", "........", "..L.L...", ".LP.PL..", "..P.P.L.", "........", "........"};
static const char* MS_BAG[8] = {"........", "...NN...", "..PNNP..", ".PLPPPP.", ".PLPPPD.", ".PPPPPD.", "..DDDD..", "........"};
static const char* MS_CHEST[8] = {"........", ".yyyyyy.", "yYYYYYYy", "yyyyyyyy", "yYYwwYYy", "yYYwwYYy", "yYYYYYYy", ".yyyyyy."};
static const char* MS_GRAVE[8] = {"..gggg..", ".gLLLLg.", ".gLGGLg.", ".gGGGGg.", ".gLGGLg.", ".gLGGLg.", ".gLLLLg.", "GGGGGGGG"};
static const char* MS_CROWN[8] = {"........", "........", "y..y..y.", "yy.y.yy.", "yyyyyyy.", "yryyryy.", "yyyyyyy.", "........"};
static const char* MS_PORTAL[8] = {"..LLLL..", ".LPPPPL.", "LPDDDwPL", "LPDwDDPL", "LPDDwDPL", "LPwDDDPL", ".LPPPPL.", "..LLLL.."};
static const char* MS_VAULT[8] = {"........", ".NNNNNN.", "NnnnnnnN", "yyyyyyyy", "NnnyynnN", "NnnnnnnN", "NNNNNNNN", "........"};
static const char* MS_FOUNTAIN[16] = {"................", ".......cc.......", "......cwwc......", ".......cc.......", "......gLLg......",
  ".......gg.......", ".......gg.......", "...LLLLLLLLLL...", "..LbbbbbbbbbbL..", ".LbbcbbbbbcbbbL.", ".LbbbbbwbbbbbbL.",
  ".LbbbbbbbbbcbbL.", "..LbbbbbbbbbbL..", "...gLLLLLLLLg...", "....gggggggg....", "................"};
static const char* MS_GATE[16] = {"....LLLLLLLL....", "..LLLggggggLLL..", ".LLgppppppppgLL.", ".LgppppwpppppgL.", "LLgpppppppwppgLL",
  "LgpppwppppppppgL", "LgppppppppwpppgL", "LgpppppwppppppgL", "LgppwpppppppppgL", "LgpppppppwppppgL", "LgppppwpppppppgL",
  "LgpppppppppwppgL", "LgppppppppppppgL", "LLgpppppppppgLLL", "GGGGGGGGGGGGGGGG", "GGGGGGGGGGGGGGGG"};
static const char* MS_SPARK[8] = {"........", "...w....", "...w....", ".wwwww..", "...w....", "...w....", "........", "........"};

// ================= ids =================
struct SprIds {
  int cls[NCLASS][NRAR][2];
  int enemy[64];
  int proj[NPJ];
  int tile[NTILE][4];
  int dfloor[6][4], dwall[6][2], dface[6][2];
  int tree[3], pine, palm, rock[3], cactus, dead, ice, spire[2], pillar, flower[3], reed, bush[3], bones, pebble, tuft;
  int weapon[NWT][12], abil[NWT][12], armor[3][12], ring[6][NSTAT], statpot[NSTAT], hppot, mppot, egg[NPET], uniq[32];
  int pet[NPET], bag[NRAR], chest, grave, crown, portal, fountain, gate, vault, spark;
};
static SprIds S;

// ---- procedural ground tiles ----
enum { TS_GRASS, TS_SAND, TS_WATER, TS_DEEP, TS_MARSH, TS_FOREST, TS_DESERT, TS_SNOW, TS_BAD, TS_ASH, TS_LAVA, TS_FLOOR, TS_BRICK, TS_FACE };
static int genTile(Col base, int style, uint32_t seed) {
  int id = sprNew(8, 8);
  Col W = rgba(1, 1, 1);
  for (int y = 0; y < 8; y++)
    for (int x = 0; x < 8; x++) {
      float n = hashf(x, y, seed), n2 = hashf(x + 31, y + 17, seed ^ 0x9e37);
      Col c = mulc(base, 0.94f + n * 0.1f);
      switch (style) {
        case TS_GRASS:
          if (n2 < 0.12f) c = mixc(base, rgba(.75f, 1, .5f), 0.25f);
          else if (n2 > 0.9f) c = mulc(base, 0.82f);
          break;
        case TS_SAND: if (n2 < 0.1f) c = mixc(base, W, 0.2f); else if (n2 > 0.93f) c = mulc(base, 0.85f); break;
        case TS_WATER: case TS_DEEP: {
          int wy = (int)(hashf(seed, 1, 2) * 8), wx = (int)(hashf(seed, 3, 4) * 6);
          int wy2 = (wy + 4) & 7, wx2 = (wx + 3) % 6;
          if ((y == wy && x >= wx && x < wx + 3) || (style == TS_WATER && y == wy2 && x >= wx2 && x < wx2 + 2)) c = mixc(base, W, style == TS_WATER ? 0.28f : 0.14f);
          else c = mulc(base, 0.97f + n * 0.05f);
          break;
        }
        case TS_MARSH: if (n2 < 0.18f) c = mixc(base, rgba(.15f, .25f, .22f), 0.5f); else if (n2 > 0.9f) c = mixc(base, rgba(.5f, .6f, .3f), 0.3f); break;
        case TS_FOREST: if (n2 < 0.14f) c = mixc(base, rgba(.4f, .6f, .25f), 0.4f); else if (n2 > 0.9f) c = mixc(base, rgba(.35f, .25f, .15f), 0.5f); break;
        case TS_DESERT: if (((x + y * 2 + (int)(seed & 7)) % 6) == 0) c = mixc(base, W, 0.16f); else if (n2 > 0.94f) c = mulc(base, 0.85f); break;
        case TS_SNOW: if (n2 < 0.09f) c = mixc(base, rgba(.6f, .75f, 1), 0.35f); else c = mixc(base, W, n * 0.08f); break;
        case TS_BAD: {
          bool crack = (x == (int)(hashf(seed, y, 9) * 3) + 2 && n2 < 0.5f) || (y == (int)(hashf(seed, 7, 9) * 8) && n2 < 0.35f);
          if (crack) c = mulc(base, 0.62f); else if (n2 > 0.92f) c = mixc(base, W, 0.15f);
          break;
        }
        case TS_ASH: if (n2 < 0.04f) c = rgba(1, .45f, .12f); else if (n2 > 0.88f) c = mulc(base, 0.75f); break;
        case TS_LAVA: {
          float b2 = hashf(x / 2, y / 2, seed);
          if (b2 > 0.72f) c = mixc(base, rgba(1, .95f, .45f), 0.6f); else if (n2 < 0.1f) c = mulc(base, 0.55f);
          break;
        }
        case TS_FLOOR:
          if (x == 0 || y == 0) c = mulc(base, 0.72f);
          else if (x == 7 || y == 7) c = mulc(base, 0.86f);
          else if (n2 < 0.08f) c = mulc(base, 0.85f);
          else if (x == 1 && y == 1) c = mixc(base, W, 0.1f);
          break;
        case TS_BRICK: {
          bool mortar = (y % 4 == 3) || (x == ((y / 4) % 2 ? 1 : 5));
          c = mortar ? mulc(base, 0.6f) : mulc(base, 0.95f + n * 0.12f);
          if (!mortar && y % 4 == 0) c = mixc(c, W, 0.1f);
          break;
        }
        case TS_FACE: {
          bool mortar = (y % 4 == 3) || (x == ((y / 4) % 2 ? 3 : 7));
          c = mortar ? mulc(base, 0.4f) : mulc(base, 0.62f + n * 0.08f);
          break;
        }
      }
      c.a = 1;
      sprPut(id, x, y, c);
    }
  return id;
}

static void sprInit() {
  Pal p0 = palBase();
  // characters: class x weapon rarity x walk frame
  for (int c = 0; c < NCLASS; c++)
    for (int r = 0; r < NRAR; r++) {
      Pal p = p0;
      palP(p, CLASSES[c].body); palS(p, CLASSES[c].trim);
      Col wc = weaponCol(c, r);
      palM(p, wc); p.c['Q'] = mixc(wc, rgba(1, 1, 1), 0.2f);
      if (c == 4) p.c['D'] = mulc(CLASSES[c].body, 0.75f);
      Buf8 b; bufLoad(b, CL_ART[c]); bufOver(b, WO_ART[c]);
      S.cls[c][r][0] = bake8(b.rows, p);
      bufStep(b);
      S.cls[c][r][1] = bake8(b.rows, p);
    }
  // monsters
  for (int i = 0; i < NED && i < 64; i++) {
    Pal p = p0; palP(p, ED[i].col);
    if (ED[i].boss) {
      int bt = bossTpl(i);
      palS(p, mixc(ED[i].col, rgba(1, .85f, .4f), 0.5f));
      if (i == 47) p.c['f'] = rgba(.75f, .85f, .7f);   // the lich is pale
      S.enemy[i] = bake16(B_ART[bt], p);
    } else {
      int et = i < (int)sizeof(ETPL) ? ETPL[i] : 0;
      S.enemy[i] = bake8(E_ART[et], p);
    }
  }
  // projectiles
  for (int k = 0; k < NPJ; k++) {
    Pal p = p0; p.c['g'] = rgba(.62f, .62f, .62f); p.c['G'] = rgba(.42f, .42f, .42f); p.c['L'] = rgba(.86f, .86f, .86f);
    S.proj[k] = bake8(PJ_ART[k], p);
  }
  // realm ground
  static const Col RT[11] = {rgba(.1f, .22f, .42f), rgba(.2f, .42f, .66f), rgba(.87f, .79f, .56f), rgba(.38f, .64f, .3f), rgba(.3f, .4f, .26f),
                             rgba(.2f, .43f, .21f), rgba(.89f, .71f, .42f), rgba(.87f, .91f, .96f), rgba(.67f, .39f, .27f), rgba(.29f, .26f, .27f), rgba(1, .42f, .1f)};
  static const int RS[11] = {TS_DEEP, TS_WATER, TS_SAND, TS_GRASS, TS_MARSH, TS_FOREST, TS_DESERT, TS_SNOW, TS_BAD, TS_ASH, TS_LAVA};
  for (int t = 0; t < NTILE; t++) for (int v = 0; v < 4; v++) S.tile[t][v] = -1;
  for (int t = 0; t <= T_LAVA; t++) for (int v = 0; v < 4; v++) S.tile[t][v] = genTile(RT[t], RS[t], 1000 + t * 17 + v * 101);
  // dungeons (4 themes + the Haven + the Sovereign's Keep)
  static const Col FL[6] = {rgba(.2f, .34f, .4f), rgba(.36f, .33f, .29f), rgba(.56f, .66f, .76f), rgba(.26f, .16f, .13f), rgba(.52f, .48f, .42f), rgba(.24f, .2f, .3f)};
  static const Col WL[6] = {rgba(.12f, .24f, .3f), rgba(.24f, .21f, .19f), rgba(.3f, .42f, .6f), rgba(.22f, .1f, .08f), rgba(.36f, .32f, .38f), rgba(.16f, .11f, .22f)};
  for (int th = 0; th < 6; th++) {
    for (int v = 0; v < 4; v++) S.dfloor[th][v] = genTile(FL[th], TS_FLOOR, 5000 + th * 31 + v * 7);
    for (int v = 0; v < 2; v++) { S.dwall[th][v] = genTile(WL[th], TS_BRICK, 6000 + th * 13 + v); S.dface[th][v] = genTile(WL[th], TS_FACE, 7000 + th * 13 + v); }
  }
  // decorations
  static const Col LEAF[3] = {rgba(.25f, .56f, .24f), rgba(.15f, .38f, .17f), rgba(.3f, .4f, .2f)};
  for (int k = 0; k < 3; k++) { Pal p = p0; palP(p, LEAF[k]); S.tree[k] = bake8(DC_TREE, p); S.bush[k] = bake8(DC_BUSH, p); }
  { Pal p = p0; palP(p, rgba(.14f, .34f, .28f)); S.pine = bake8(DC_PINE, p); }
  S.palm = bake8(DC_PALM, p0); S.cactus = bake8(DC_CACTUS, p0); S.dead = bake8(DC_DEAD, p0); S.ice = bake8(DC_ICE, p0);
  static const Col ROCK[3] = {rgba(.52f, .52f, .55f), rgba(.58f, .35f, .26f), rgba(.25f, .22f, .25f)};
  for (int k = 0; k < 3; k++) { Pal p = p0; palP(p, ROCK[k]); S.rock[k] = bake8(DC_ROCK, p); }
  { Pal p = p0; palP(p, rgba(.2f, .15f, .22f)); S.spire[0] = bake8(DC_SPIRE, p); palP(p, rgba(.56f, .33f, .25f)); S.spire[1] = bake8(DC_SPIRE, p); }
  { Pal p = p0; palP(p, rgba(.78f, .76f, .72f)); S.pillar = bake8(DC_PILLAR, p); }
  static const Col FLW[3] = {rgba(1, .9f, .3f), rgba(1, .5f, .65f), rgba(.72f, .62f, 1)};
  for (int k = 0; k < 3; k++) { Pal p = p0; p.c['Q'] = FLW[k]; p.c['y'] = k == 0 ? rgba(1, .55f, .2f) : rgba(1, .9f, .4f); S.flower[k] = bake8(DC_FLOWER, p); }
  S.reed = bake8(DC_REED, p0); S.bones = bake8(DC_BONES, p0);
  { Pal p = p0; palP(p, rgba(.55f, .53f, .5f)); S.pebble = bake8(DC_PEBBLE, p); }
  { Pal p = p0; palP(p, rgba(.3f, .55f, .25f)); S.tuft = bake8(DC_TUFT, p); }
  // items
  for (int t = 0; t < 12; t++) {
    Pal p = p0; palM(p, TIERC[t]); p.c['Q'] = mixc(TIERC[t], rgba(1, 1, 1), 0.25f);
    for (int w = 0; w < NWT; w++) { S.weapon[w][t] = bake8(IT_WEAPON[w], p); S.abil[w][t] = bake8(IT_ABIL[w], p); }
    S.armor[0][t] = bake8(IT_ARMOR[0], p);
    Pal pl = p; pl.c['Q'] = mixc(rgba(.55f, .36f, .2f), TIERC[t], 0.35f); S.armor[1][t] = bake8(IT_ARMOR[1], pl);
    Pal pr = p; pr.c['Q'] = mixc(rgba(.42f, .28f, .66f), TIERC[t], 0.45f); S.armor[2][t] = bake8(IT_ARMOR[2], pr);
  }
  for (int r = 0; r < 6; r++) for (int s = 0; s < NSTAT; s++) {
    Pal p = p0; palM(p, RINGC[r]); p.c['Q'] = s == S_DEF ? rgba(.35f, .35f, .45f) : STATCOL[s];
    S.ring[r][s] = bake8(IT_RING, p);
  }
  for (int s = 0; s < NSTAT; s++) { Pal p = p0; p.c['Q'] = s == S_DEF ? rgba(.3f, .3f, .4f) : STATCOL[s]; p.c['w'] = rgba(.85f, .9f, .95f); S.statpot[s] = bake8(IT_POT, p); }
  { Pal p = p0; p.c['Q'] = rgba(.95f, .22f, .25f); p.c['w'] = rgba(.85f, .9f, .95f); S.hppot = bake8(IT_POT, p); p.c['Q'] = rgba(.3f, .5f, 1); S.mppot = bake8(IT_POT, p); }
  for (int k = 0; k < NPET; k++) { Pal p = p0; p.c['Q'] = PET_COL[k]; p.c['w'] = rgba(.96f, .93f, .86f); S.egg[k] = bake8(IT_EGG, p); }
  for (int u = 0; u < NUNIQ && u < 32; u++) S.uniq[u] = bake8(IT_UNIQ[u], p0);
  // pets and props
  for (int k = 0; k < NPET; k++) { Pal p = p0; palP(p, PET_COL[k]); S.pet[k] = bake8(PET_ART[k], p); }
  static const Col BC[NRAR] = {rgba(.58f, .42f, .26f), rgba(.3f, .72f, .35f), rgba(.3f, .5f, .95f), rgba(.65f, .35f, .92f), rgba(1, .6f, .15f)};
  for (int r = 0; r < NRAR; r++) { Pal p = p0; palP(p, BC[r]); S.bag[r] = bake8(MS_BAG, p); }
  S.chest = bake8(MS_CHEST, p0); S.grave = bake8(MS_GRAVE, p0); S.crown = bake8(MS_CROWN, p0);
  { Pal p = p0; palP(p, rgba(.85f, .85f, .85f)); S.portal = bake8(MS_PORTAL, p); }
  { Pal p = p0; p.c['L'] = rgba(.8f, .78f, .74f); p.c['b'] = rgba(.28f, .52f, .85f); S.fountain = bake16(MS_FOUNTAIN, p); }
  { Pal p = p0; p.c['L'] = rgba(.8f, .77f, .7f); p.c['g'] = rgba(.6f, .57f, .52f); p.c['G'] = rgba(.42f, .4f, .38f); p.c['p'] = rgba(.5f, .35f, .95f);
    p.c['w'] = rgba(.9f, .85f, 1); S.gate = bake16(MS_GATE, p); }
  S.vault = bake8(MS_VAULT, p0);
  S.spark = bake8(MS_SPARK, p0);
}

// item -> sprite
static int itemSprite(const Item& it) {
  if (it.uniq && it.uniq - 1 < NUNIQ) return S.uniq[it.uniq - 1];
  int t = clampi(it.tier, 0, 11);
  switch (it.kind) {
    case K_WEAPON: return S.weapon[it.sub % NWT][t];
    case K_ABILITY: return S.abil[it.sub % NWT][t];
    case K_ARMOR: return S.armor[it.sub % 3][t];
    case K_RING: return S.ring[clampi(it.tier, 0, 5)][it.sub % NSTAT];
    case K_STATPOT: return S.statpot[it.sub % NSTAT];
    case K_HPPOT: return S.hppot;
    case K_MPPOT: return S.mppot;
    case K_EGG: return S.egg[it.sub % NPET];
  }
  return -1;
}
