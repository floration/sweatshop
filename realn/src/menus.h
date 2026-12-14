// Title, character select, join, pause and death screens, plus the per-frame dispatcher.
#pragma once
#include "render.h"

static Map* g_titleMap = nullptr;

static void drawTitleBackdrop() {
  if (!g_titleMap) { g_titleMap = new Map(); genRealm(*g_titleMap, g.sv.realmSeed ? g.sv.realmSeed : 12345); }
  VL = &VW;
  float t = (float)g.time;
  TS = g_H / 13.0f; VIEWW = g_W; CAMR = 0;
  V2 c = g_titleMap->center;
  float r = REALM_N * 0.28f;
  CAM = c + v2(cosf(t * 0.02f) * r, sinf(t * 0.02f) * r * 0.8f);
  CAMR = t * 0.03f;   // the title camera slowly circles
  PMAP = g_titleMap; CAMH = groundH(*g_titleMap, CAM);
  drawGround(*g_titleMap, 0, g_W, true);
  int x0, x1, y0, y1;
  viewTiles(g_W, x0, x1, y0, y1);
  struct TD { float d; int x, y; };
  std::vector<TD> td;
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
    int dc = g_titleMap->deco(x, y);
    if (dc && decoBlocks(dc)) td.push_back({depthOf(v2(x + 0.5f, y + 0.5f)), x, y});
  }
  std::sort(td.begin(), td.end(), [](const TD& a, const TD& b) { return a.d < b.d; });
  for (auto& q : td) { V2 sp = w2sG(v2(q.x + 0.5f, q.y + 0.5f)); drawTallDeco(*g_titleMap, q.x, q.y, g_titleMap->deco(q.x, q.y), sp.x, sp.y, TS); }
  rectF(0, 0, g_W, g_H, rgba(.03f, .02f, .07f, .55f));
  vignette(0, g_W, 0.7f);
}
static void drawLogo(float y) {
  float u = US(), t = (float)g.time;
  softS(g_W * 0.5f, y + 50 * u, 420 * u, rgba(.5f, .35f, 1, .25f));
  text(g_W * 0.5f + 4 * u, y + 6 * u, "REALN", 120 * u, rgba(0, 0, 0, .6f), 1, 0, 0.1f);
  text(g_W * 0.5f, y, "REALN", 120 * u, rgba(1, .92f, .75f), 1, 0.35f + 0.1f * sinf(t * 2), 0.05f);
  text(g_W * 0.5f, y + 132 * u, "a realm of bullets, loot and pets", 22 * u, rgba(.8f, .78f, .95f), 1);
}

static void titleScreen(const Input& in) {
  drawTitleBackdrop();
  VL = &VO;
  float u = US();
  drawLogo(g_H * 0.16f);
  float bw = 340 * u, bh = 54 * u, x = (g_W - bw) * 0.5f, y = g_H * 0.5f;
  if (button(in, x, y, bw, bh, "Play")) { g.net = NET_SOLO; g.joinAfterSelect = 0; g.state = ST_SELECT; g.stateT = 0; g.confirmAbandon = false; g.selPage = 0; }
  if (button(in, x, y + 66 * u, bw, bh, "Join a friend")) { g.state = ST_JOIN; g.stateT = 0; }
  if (button(in, x, y + 132 * u, bw, bh, "Quit")) g_quit = true;
  char b[128];
  snprintf(b, sizeof b, "Fame %d to spend (%d lifetime)    Best level %d    Deaths %d", (int)g.sv.fameBank, (int)g.sv.totalFame, g.sv.bestLevel, g.sv.deaths);
  text(g_W * 0.5f, y + 210 * u, b, 17 * u, rgba(.75f, .75f, .85f), 1);
  text(g_W * 0.5f, g_H - 40 * u, "Solo by default. Open your game to friends from the Esc menu, or join theirs here.", 15 * u, rgba(.6f, .6f, .7f), 1);
  if (g.netMsgT > 0) text(g_W * 0.5f, y - 50 * u, g.netMsg, 18 * u, rgba(1, .6f, .5f), 1);
  if (in.esc) g_quit = true;
}

static void joinScreen(const Input& in) {
  drawTitleBackdrop();
  VL = &VO;
  float u = US();
  drawLogo(g_H * 0.12f);
  for (int i = 0; i < in.ntyped; i++) {
    char c = in.typed[i];
    size_t L = strlen(g.joinIp);
    if (((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '.' || c == '-' || c == ':') && L < 60) { g.joinIp[L] = c; g.joinIp[L + 1] = 0; }
  }
  if (in.back) { size_t L = strlen(g.joinIp); if (L) g.joinIp[L - 1] = 0; }
  float w = 480 * u, x = (g_W - w) * 0.5f, y = g_H * 0.45f;
  text(g_W * 0.5f, y - 40 * u, "Host address (IP or name)", 20 * u, rgba(.85f, .85f, .95f), 1);
  panel(x, y, w, 52 * u, rgba(.05f, .05f, .08f, .95f), rgba(.55f, .45f, 1), 8 * u);
  char b[80]; snprintf(b, sizeof b, "%s%s", g.joinIp, fmodf((float)g.time, 1.0f) < 0.5f ? "_" : " ");
  text(x + 16 * u, y + 13 * u, b, 24 * u, rgba(1, 1, 1));
  text(g_W * 0.5f, y + 64 * u, "The host opens their game from the Esc menu (UDP port 47123).", 15 * u, rgba(.6f, .6f, .7f), 1);
  if (button(in, x, y + 100 * u, w * 0.48f, 50 * u, "Back") || in.esc) { g.state = ST_TITLE; return; }
  if (button(in, x + w * 0.52f, y + 100 * u, w * 0.48f, 50 * u, "Next: pick hero") || in.enter) {
    if (g.joinIp[0]) { g.joinAfterSelect = 1; g.state = ST_SELECT; g.stateT = 0; g.confirmAbandon = false; g.selPage = 0; }
  }
}

static void startWithCurrent() {
  if (g.joinAfterSelect) beginJoin();
  else { g.net = NET_SOLO; startPlaying(); }
}

static void selectScreen(const Input& in) {
  drawTitleBackdrop();
  VL = &VO;
  float u = US(), t = (float)g.time;
  char b[160];
  if (g.selPage == 0) {
    // ---- the roster: up to 8 heroes side by side ----
    if (in.esc) { g.state = ST_TITLE; return; }
    text(g_W * 0.5f, 34 * u, g.joinAfterSelect ? "Choose a hero to bring along" : "Your heroes", 40 * u, rgba(1, .92f, .75f), 1, 0.2f);
    int used = 0; for (int i = 0; i < MAXSLOT; i++) if (g.sv.slots[i].used) used++;
    snprintf(b, sizeof b, "%d / %d slots used.  The vault, fame, blessings and save-wide feats are shared by all of them.", used, MAXSLOT);
    text(g_W * 0.5f, 84 * u, b, 15 * u, rgba(.65f, .65f, .75f), 1);
    if (g.selSlot >= 0 && !g.sv.slots[g.selSlot].used) g.selSlot = -1;
    float cw = 300 * u, ch = 230 * u, gp = 16 * u;
    float x0 = (g_W - (cw * 4 + gp * 3)) * 0.5f, y0 = 116 * u;
    for (int i = 0; i < MAXSLOT; i++) {
      HeroSlot& s = g.sv.slots[i];
      float x = x0 + (i % 4) * (cw + gp), y = y0 + (i / 4) * (ch + gp);
      bool hot = inRect(in.mouse, x, y, cw, ch), sel = g.selSlot == i;
      if (!s.used) {
        panel(x, y, cw, ch, hot ? rgba(.1f, .1f, .14f, .9f) : rgba(.06f, .06f, .09f, .8f), hot ? rgba(.7f, .6f, 1) : rgba(.28f, .26f, .38f), 10 * u);
        text(x + cw * 0.5f, y + ch * 0.5f - 34 * u, "+", 54 * u, hot ? rgba(1, .9f, .6f) : rgba(.45f, .45f, .55f), 1);
        text(x + cw * 0.5f, y + ch * 0.5f + 24 * u, "New hero", 20 * u, hot ? rgba(1, 1, 1) : rgba(.55f, .55f, .62f), 1);
        if (hot && in.lClick) {
          slotLoad(i); g.selPage = 1; g.confirmAbandon = false; sfx(500, 700, 0.06f, 0.1f, W_SINE);
          char un[64] = "Hero"; DWORD un_n = sizeof un;
          if (!GetUserNameA(un, &un_n)) strcpy(un, "Hero");
          snprintf(g.newName, sizeof g.newName, "%.12s", un);
          return;
        }
        continue;
      }
      Player& p = s.ch;
      panel(x, y, cw, ch, sel ? rgba(.14f, .11f, .2f, .95f) : hot ? rgba(.1f, .1f, .14f, .92f) : rgba(.07f, .07f, .1f, .88f),
            sel ? rgba(1, .8f, .4f) : p.hardcore ? rgba(.8f, .35f, .3f) : rgba(.45f, .4f, .65f), 10 * u);
      drawCharacter(v2(x + 62 * u, y + 82 * u), p.cls, sel ? sinf(t * 2) * 0.6f : 0.2f, 96 * u, 1, p.eq[0].kind ? p.eq[0].rar : 0, sel ? t * 0.4f : 0, false);
      text(x + 120 * u, y + 16 * u, p.name, 22 * u, rgba(1, 1, 1));
      snprintf(b, sizeof b, "Lv %d %s", p.level, CLASSES[p.cls].name);
      text(x + 120 * u, y + 46 * u, b, 16 * u, rgba(.85f, .85f, .92f));
      if (p.hardcore) text(x + 120 * u, y + 68 * u, "HARDCORE", 13 * u, rgba(1, .45f, .35f));
      snprintf(b, sizeof b, "Fame %d   Kills %d", (int)p.fame, p.kills);
      text(x + 120 * u, y + 88 * u, b, 13 * u, rgba(.7f, .7f, .78f));
      if (p.pet.has) { snprintf(b, sizeof b, "%s Lv %d", PET_N[p.pet.species], p.pet.level); text(x + 120 * u, y + 108 * u, b, 13 * u, PET_COL[p.pet.species]); }
      for (int k = 0; k < 4; k++) {
        float sx = x + 16 * u + k * 70 * u, sy = y + 148 * u;
        panel(sx, sy, 60 * u, 60 * u, rgba(.12f, .12f, .17f), p.eq[k].uniq ? legendGlow(t) : rgba(.3f, .3f, .38f), 6 * u);
        drawItemIcon(p.eq[k], sx + 30 * u, sy + 30 * u, 44 * u);
      }
      if (s.hasGrave) text(x + cw - 12 * u, y + 16 * u, "grave", 12 * u, rgba(.7f, .7f, .8f), 2);
      if (hot && in.lClick) { g.selSlot = i; g.confirmAbandon = false; sfx(500, 700, 0.06f, 0.1f, W_SINE); }
    }
    float by = y0 + 2 * (ch + gp) + 10 * u, bw = 240 * u;
    bool have = g.selSlot >= 0;
    if (button(in, g_W * 0.5f - bw * 1.5f - 20 * u, by, bw, 54 * u, "Back")) { g.state = ST_TITLE; return; }
    if (button(in, g_W * 0.5f - bw * 0.5f, by, bw, 54 * u, "Play", have) || (have && in.enter)) {
      slotLoad(g.selSlot);
      g.me = g.sv.ch; g.me.alive = 1;
      recalcStats();
      startWithCurrent();
      return;
    }
    if (button(in, g_W * 0.5f + bw * 0.5f + 20 * u, by, bw, 54 * u, g.confirmAbandon ? "Really retire?" : "Retire hero", have, rgba(1, .4f, .3f))) {
      if (g.confirmAbandon) {
        slotLoad(g.selSlot);
        Player& p = g.sv.ch;
        g.sv.totalFame += p.fame * 0.5f; g.sv.fameBank += p.fame * 0.5f;
        g.sv.hasChar = 0; g.sv.hasGrave = 0; g.confirmAbandon = false; g.selSlot = -1;
        saveGame();
      } else g.confirmAbandon = true;
    }
    text(g_W * 0.5f, by + 70 * u, "Retiring a hero frees the slot and adds half its fame to your total.", 14 * u, rgba(.6f, .6f, .7f), 1);
    g_tipItem = nullptr;
    return;
  }
  // ---- new hero in the chosen empty slot ----
  if (in.esc) { g.selPage = 0; return; }
  text(g_W * 0.5f, 40 * u, "Choose a class for your new hero", 40 * u, rgba(1, .92f, .75f), 1, 0.2f);
  g_tipItem = nullptr;
  float cw = 300 * u, ch = 250 * u, gp = 20 * u;
  float x0 = (g_W - (cw * 3 + gp * 2)) * 0.5f, y0 = 110 * u;
  for (int c = 0; c < NCLASS; c++) {
    const ClassDef& cd = CLASSES[c];
    float x = x0 + (c % 3) * (cw + gp), y = y0 + (c / 3) * (ch + gp);
    bool locked = g.sv.totalFame < cd.fame;
    bool hot = inRect(in.mouse, x, y, cw, ch);
    bool sel = g.selCls == c;
    panel(x, y, cw, ch, sel ? rgba(.13f, .11f, .2f, .95f) : hot ? rgba(.1f, .1f, .14f, .92f) : rgba(.07f, .07f, .1f, .88f),
          sel ? rgba(1, .8f, .4f) : rgba(.4f, .35f, .6f), 10 * u);
    drawCharacter(v2(x + 70 * u, y + 105 * u), c, sel ? -PI / 4 + sinf(t * 2) * 0.3f : -PI / 4, 110 * u, locked ? 0.35f : 1, 0, sel ? t * 0.4f : 0, false);
    text(x + 140 * u, y + 20 * u, cd.name, 26 * u, locked ? rgba(.5f, .5f, .55f) : rgba(1, 1, 1));
    snprintf(b, sizeof b, "%s / %s / %s", WEAPON_N[c], ABIL_N[c], ARMOR_N[cd.ar]); text(x + 140 * u, y + 56 * u, b, 13 * u, rgba(.7f, .7f, .8f));
    // wrap the blurb
    {
      const char* s = cd.blurb; float ly = y + 160 * u; char line[96]; int L = 0; const char* lastSp = 0; int lastL = 0;
      for (const char* p = s;; p++) {
        if (*p == ' ' || *p == 0) {
          line[L] = 0;
          if (textW(line, 14 * u) > cw - 30 * u && lastSp) {
            line[lastL] = 0; text(x + 15 * u, ly, line, 14 * u, rgba(.8f, .8f, .85f)); ly += 19 * u;
            const char* rest = lastSp + 1; L = (int)(p - rest); memcpy(line, rest, L);
          }
          lastSp = p; lastL = L;
          if (!*p) { line[L] = 0; text(x + 15 * u, ly, line, 14 * u, rgba(.8f, .8f, .85f)); break; }
        }
        if (L < 94) line[L++] = *p;
      }
    }
    snprintf(b, sizeof b, "HP %d  ATT %d  SPD %d  DEX %d", cd.base[S_HP], cd.base[S_ATT], cd.base[S_SPD], cd.base[S_DEX]);
    text(x + 140 * u, y + 84 * u, b, 12 * u, rgba(.6f, .65f, .7f));
    if (locked) {
      snprintf(b, sizeof b, "Unlocks at %d total fame", cd.fame);
      text(x + cw * 0.5f, y + ch - 32 * u, b, 15 * u, rgba(1, .6f, .4f), 1);
    }
    if (hot && in.lClick && !locked) { g.selCls = c; sfx(500, 700, 0.06f, 0.1f, W_SINE); }
  }
  if (g.sv.totalFame < CLASSES[g.selCls].fame) g.selCls = 0;
  float by = y0 + 2 * (ch + gp) + 6 * u;
  float hx = g_W * 0.5f - 320 * u;
  bool hhot = inRect(in.mouse, hx, by, 300 * u, 50 * u);
  panel(hx, by, 300 * u, 50 * u, rgba(.07f, .07f, .1f, .9f), g.selHardcore ? rgba(1, .4f, .3f) : rgba(.4f, .35f, .6f), 8 * u);
  panel(hx + 14 * u, by + 13 * u, 24 * u, 24 * u, g.selHardcore ? rgba(1, .4f, .3f) : rgba(.15f, .15f, .2f), rgba(.6f, .6f, .7f), 5 * u);
  text(hx + 50 * u, by + 8 * u, "Hardcore", 18 * u, rgba(1, 1, 1));
  text(hx + 50 * u, by + 29 * u, "one life, double fame", 12 * u, rgba(.7f, .7f, .75f));
  if (hhot && in.lClick) g.selHardcore = !g.selHardcore;
  if (button(in, hx - 200 * u, by, 180 * u, 50 * u, "Back")) { g.selPage = 0; return; }
  // hero name: just type
  for (int i = 0; i < in.ntyped; i++) {
    char c = in.typed[i]; size_t L = strlen(g.newName);
    if (((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == ' ' || c == '-' || c == '_' || c == '\'') && L < 12) { g.newName[L] = c; g.newName[L + 1] = 0; }
  }
  if (in.back) { size_t L = strlen(g.newName); if (L) g.newName[L - 1] = 0; }
  {
    float nw = 340 * u, nx = g_W * 0.5f - nw * 0.5f, ny = by + 62 * u;
    text(nx - 12 * u, ny + 10 * u, "Name", 18 * u, rgba(.8f, .8f, .9f), 2);
    panel(nx, ny, nw, 40 * u, rgba(.05f, .05f, .08f, .95f), rgba(.55f, .45f, 1), 8 * u);
    char nb[32]; snprintf(nb, sizeof nb, "%s%s", g.newName, fmodf((float)g.time, 1.0f) < 0.5f ? "_" : " ");
    text(nx + 12 * u, ny + 8 * u, nb, 22 * u, rgba(1, 1, 1));
    by += 52 * u;
  }
  if (button(in, g_W * 0.5f + 20 * u, by - 52 * u, 300 * u, 50 * u, "Start") || in.enter) {
    newCharacter(g.selCls, g.selHardcore);
    if (g.newName[0] && g.newName[0] != ' ') snprintf(g.me.name, sizeof g.me.name, "%s", g.newName);
    g.selPage = 0; g.selSlot = g.sv.curSlot;
    startWithCurrent();
    return;
  }
  text(g_W * 0.5f, by + 66 * u, g.selHardcore ? "Hardcore: death is permanent. Your vault survives." : "Normal: if you die you wake in the Haven; your pack waits in a grave.", 14 * u, rgba(.65f, .65f, .72f), 1);
}

static void pauseMenu(const Input& in) {
  VL = &VO;
  float u = US();
  rectF(0, 0, viewW(), g_H, rgba(0, 0, 0, .55f));
  float w = 440 * u, h = 650 * u, x = (viewW() - w) * 0.5f, y = (g_H - h) * 0.5f;
  panel(x, y, w, h, rgba(.07f, .07f, .1f, .97f), rgba(.55f, .45f, 1), 12 * u);
  text(x + w * 0.5f, y + 18 * u, g.net == NET_SOLO ? "Paused" : "Menu", 32 * u, rgba(1, .92f, .75f), 1);
  float bx = x + 30 * u, bw = w - 60 * u, bh = 46 * u, by = y + 70 * u;
  if (button(in, bx, by, bw, bh, "Resume")) g.paused = false;
  by += 56 * u;
  if (g.net == NET_SOLO) { if (button(in, bx, by, bw, bh, "Open to friends (host co-op)", true, rgba(.3f, .9f, .5f))) startHosting(); }
  else if (g.net == NET_HOST) {
    char b[200]; snprintf(b, sizeof b, "Hosting: %s", g.hostIps[0] ? g.hostIps : "?");
    text(x + w * 0.5f, by + 4 * u, b, 15 * u, rgba(.6f, 1, .7f), 1);
    text(x + w * 0.5f, by + 24 * u, "port 47123 UDP (forward it for internet play)", 12 * u, rgba(.6f, .6f, .7f), 1);
  } else text(x + w * 0.5f, by + 12 * u, g.connected ? "Connected to a friend's realm" : "Connecting...", 16 * u, rgba(.6f, .8f, 1), 1);
  by += 56 * u;
  if (button(in, bx, by, bw, bh, "Return to the Haven")) { if (g.zone != 0) enterZone(0, g.maps[0]->spawn); g.paused = false; }
  by += 56 * u;
  char b[64];
  snprintf(b, sizeof b, "Music  %d%%", (int)(g_musVol * 100 + 0.5f));
  text(bx, by + 12 * u, b, 18 * u, rgba(.85f, .85f, .9f));
  if (button(in, bx + bw - 110 * u, by, 50 * u, 40 * u, "-")) g_musVol = std::max(0.0f, g_musVol - 0.1f);
  if (button(in, bx + bw - 50 * u, by, 50 * u, 40 * u, "+")) g_musVol = std::min(1.0f, g_musVol + 0.1f);
  by += 50 * u;
  snprintf(b, sizeof b, "Sound  %d%%", (int)(g_sfxVol * 100 + 0.5f));
  text(bx, by + 12 * u, b, 18 * u, rgba(.85f, .85f, .9f));
  if (button(in, bx + bw - 110 * u, by, 50 * u, 40 * u, "-")) g_sfxVol = std::max(0.0f, g_sfxVol - 0.1f);
  if (button(in, bx + bw - 50 * u, by, 50 * u, 40 * u, "+")) g_sfxVol = std::min(1.0f, g_sfxVol + 0.1f);
  by += 50 * u;
  // gameplay options (saved)
  {
    static const char* FILT[3] = {"Show all", "Hide Common", "Hide Com+Unc"};
    struct Opt { const char* label; const char* val; uint8_t* v; int n; } opts[3] = {
      {"Screen shake", g.sv.optShake ? "Off" : "On", &g.sv.optShake, 2},
      {"Damage numbers", g.sv.optNums ? "Off" : "On", &g.sv.optNums, 2},
      {"Loot filter", FILT[g.sv.optFilter % 3], &g.sv.optFilter, 3},
    };
    for (auto& o : opts) {
      text(bx, by + 11 * u, o.label, 17 * u, rgba(.85f, .85f, .9f));
      if (button(in, bx + bw - 170 * u, by, 170 * u, 38 * u, o.val)) { *o.v = (uint8_t)((*o.v + 1) % o.n); saveGame(); }
      by += 44 * u;
    }
  }
  by += 10 * u;
  if (button(in, bx, by, bw, bh, "Save and quit to title", true, rgba(1, .5f, .35f))) { leaveToTitle(); return; }
}

static void deadScreen(const Input& in) {
  drawWorld();
  VL = &VO;
  float u = US();
  float k = clampf(g.stateT, 0, 1);
  rectF(0, 0, g_W, g_H, rgba(.08f, 0, 0, .7f * k));
  text(g_W * 0.5f, g_H * 0.25f, "YOU DIED", 90 * u, rgba(1, .35f, .3f, k), 1, 0.3f);
  char b[128];
  snprintf(b, sizeof b, "%s the level %d %s was slain by %s.", g.me.name, g.deathLevel, CLASSES[g.me.cls].name, g.deathBy);
  text(g_W * 0.5f, g_H * 0.25f + 120 * u, b, 22 * u, rgba(1, .9f, .85f, k), 1);
  snprintf(b, sizeof b, "Fame earned: %d     Total fame: %d", (int)g.deathFame, (int)g.sv.totalFame);
  text(g_W * 0.5f, g_H * 0.25f + 160 * u, b, 22 * u, rgba(1, .8f, .4f, k), 1);
  snprintf(b, sizeof b, "Kills %d   Bosses %d", g.me.kills, g.me.bossKills);
  text(g_W * 0.5f, g_H * 0.25f + 196 * u, b, 18 * u, rgba(.8f, .8f, .85f, k), 1);
  drawRecap(g_W * 0.5f, g_H * 0.25f + 232 * u, k);
  if (g.stateT > 1.2f) {
    float bw = 320 * u;
    if (button(in, (g_W - bw) * 0.5f, g_H * 0.65f, bw, 54 * u, "Continue")) {
      bool wasClient = g.net == NET_CLIENT;
      leaveToTitle();
      g.joinAfterSelect = wasClient ? 1 : 0;
      g.state = ST_SELECT; g.stateT = 0; g.selPage = 0;
    }
  }
}

static void frame(float dt, Input& in) {
  g.time += dt; g.stateT += dt;
  g_tipItem = nullptr;
  switch (g.state) {
    case ST_TITLE: g_mood = 0; g_tension = 0; titleScreen(in); break;
    case ST_JOIN: g_mood = 0; joinScreen(in); break;
    case ST_SELECT: g_mood = 0; selectScreen(in); break;
    case ST_DEAD: g_tension = 0; deadScreen(in); break;
    case ST_PLAY: {
      if (in.esc) {
        if (g.showMap) g.showMap = false;
        else if (g.vaultOpen) g.vaultOpen = false;
        else if (g.shopOpen) g.shopOpen = false;
        else if (g.bookOpen) g.bookOpen = false;
        else if (g.potOpen) g.potOpen = false;
        else if (g.boardOpen) g.boardOpen = false;
        else g.paused = !g.paused;
      }
      Input gi = in;
      bool overUi = in.mouse.x >= viewW() || g.paused;
      if (g.vaultOpen) {
        float u = US(), vs = 58 * u, vg = 6 * u, vw = 6 * vs + 5 * vg + 40 * u, vh = 5 * vs + 4 * vg + 90 * u;
        if (inRect(in.mouse, (viewW() - vw) * 0.5f, (g_H - vh) * 0.5f, vw, vh)) overUi = true;
      }
      if (g.shopOpen) { float sx, sy, sw, sh; VIEWW = viewW(); shopRect(sx, sy, sw, sh); if (inRect(in.mouse, sx, sy, sw, sh)) overUi = true; }
      if (g.bookOpen) { float sx, sy, sw, sh; VIEWW = viewW(); bookRect(sx, sy, sw, sh); if (inRect(in.mouse, sx, sy, sw, sh)) overUi = true; }
      if (g.potOpen) { float sx, sy, sw, sh; VIEWW = viewW(); potRect(sx, sy, sw, sh); if (inRect(in.mouse, sx, sy, sw, sh)) overUi = true; }
      if (g.boardOpen) { float sx, sy, sw, sh; VIEWW = viewW(); boardRect(sx, sy, sw, sh); if (inRect(in.mouse, sx, sy, sw, sh)) overUi = true; }
      if (overUi) { gi.lDown = false; gi.lClick = false; }
      if (g.paused) { gi.move = v2(0, 0); gi.ability = gi.hpPot = gi.mpPot = gi.interact = gi.haven = gi.mapToggle = gi.autoToggle = gi.rotReset = false; gi.rotate = gi.rotDrag = 0; gi.wheel = 0; }
      if (in.num >= 1 && in.num <= INV_N && !g.paused) { if (in.shift && g.me.pet.has) feedPet(in.num - 1); else useInv(in.num - 1); }
      if (!g.paused || g.net != NET_SOLO) updatePlay(dt, gi);
      if (g.state != ST_PLAY) break;
      drawWorld();
      Input hi = in;
      if (g.paused) { hi.lClick = hi.rClick = false; }
      drawHud(hi);
      if (g.paused) pauseMenu(in);
      break;
    }
  }
  updateFx(dt);
}
