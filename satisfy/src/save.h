// save.h - writing the world to satisfy.sav and getting it back, including out of old, cut-off or damaged files.
// Layout: header, player, machines, elevators, crops, edited chunks, a tail (cursor item, everything lying on the ground), a checksum.
// The save before the newest one is kept as satisfy.sav.bak.
#pragma once
#include "game.h"

static const u32 SAVE_NOW = 6; static u32 g_saveVer = SAVE_NOW;   // 5 added the hole's craving, 6 the remote terminal's battery. The self-test sets 2 or 3 to write an old-style save
static const u32 SAVE_MAGIC = 0x53415400,SAVE_TAIL = 0x4c494154, SAVE_SEALED = 0x4b4f5653;
static u32 saveSum(const u8* p, size_t n) { u32 h = 2166136261u; for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u; return h; }

bool Game::save() {
    if (!started) return false; std::vector<u8> o; o.reserve(1 << 20); auto wr = [&](const void* p, size_t n) { o.insert(o.end(), (const u8*)p, (const u8*)p + n); }; u32 h[2] = { SAVE_MAGIC + g_saveVer, g_seed }; wr(h, 8); fields([&](void* p, size_t n) { wr(p, n); }, (int)g_saveVer);
    auto vec = [&](const void* p, size_t n, size_t sz) { u32 k = (u32)n; wr(&k, 4); if (k) wr(p, n * sz); }; vec(ms.data(), ms.size(), sizeof(Mach)); vec(el.data(), el.size(), sizeof(Elev)); vec(crops.data(), crops.size(), sizeof(iv3));
    std::vector<u8> pk; for (int i = 0; i < LAYERS * 64; i++) { const std::vector<u8>* v = &w.packed[i]; if (w.grid[i]) { if (!w.grid[i]->modified) continue; packRle(w.grid[i]->b, pk); v = &pk; } if (v->empty()) continue; wr(&i, 4); vec(v->data(), v->size(), 1); } int e = -1; wr(&e, 4);
    u32 tail = SAVE_TAIL; wr(&tail, 4); wr(&held, sizeof held); vec(drops.data(), drops.size(), sizeof(Drop)); u32 end[2] = { saveSum(o.data(), o.size()), SAVE_SEALED }; wr(end, 8);
    std::string tmp = savePath() + ".tmp"; FILE* f = fopen(tmp.c_str(), "wb"); bool ok = f != 0; if (f) { ok = fwrite(o.data(), 1, o.size(), f) == o.size(); if (fclose(f)) ok = false; }
    if (ok) { MoveFileExA(savePath().c_str(), bakPath().c_str(), MOVEFILE_REPLACE_EXISTING); ok = MoveFileExA(tmp.c_str(), savePath().c_str(), MOVEFILE_REPLACE_EXISTING) != 0; }
    if (!ok) { remove(tmp.c_str()); toast("Could not write the save file. Is the disk full?", 0xff5090ff); } return ok;
}
// Falls back to the previous save when the newest one is damaged. If neither opens you stay on the title screen and nothing is overwritten.
bool Game::load() {
    loadMsg.clear(); if (loadFrom(savePath())) return true;
    bool had = GetFileAttributesA(savePath().c_str()) != INVALID_FILE_ATTRIBUTES; if (had) CopyFileA(savePath().c_str(), (dir + "satisfy_damaged.sav").c_str(), FALSE);
    if (loadFrom(bakPath())) { toast(had ? "The last save was damaged. This is the one before it." : "Restored from the backup save.", 0xff5090ff); return true; }
    newGame(1); started = false; screen = SC_TITLE; loadMsg = "That save can't be opened. A copy is kept as satisfy_damaged.sav."; return false;
}
bool Game::loadFrom(const std::string& path) {
    std::vector<u8> d; FILE* f = fopen(path.c_str(), "rb"); if (!f) return false; fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET); if (sz < 16 || sz > 1000000000) { fclose(f); return false; } d.resize(sz); bool ok = fread(d.data(), 1, sz, f) == (size_t)sz; fclose(f); if (!ok) return false;
    u32 h[2], end[2]; memcpy(h, d.data(), 8); int ver = (int)(h[0] - SAVE_MAGIC); if (ver < 2 || ver > (int)SAVE_NOW) return false; memcpy(end, d.data() + sz - 8, 8); size_t n = sz, at = 8; bool sealed = end[1] == SAVE_SEALED; if (sealed) { n -= 8; if (saveSum(d.data(), n) != end[0]) return false; }
    auto rd = [&](void* p, size_t k) { if (!ok || k > n - at) { ok = false; return; } memcpy(p, d.data() + at, k); at += k; }; auto cnt = [&](size_t each) -> u32 { u32 k = 0; rd(&k, 4); if (!ok || k > (n - at) / each) { ok = false; return 0; } return k; };
    newGame(h[1]); bannerT = 0; fields([&](void* p, size_t k) { rd(p, k); }, ver); ms.resize(cnt(sizeof(Mach))); if (ms.size()) rd(ms.data(), ms.size() * sizeof(Mach)); el.resize(cnt(sizeof(Elev))); if (el.size()) rd(el.data(), el.size() * sizeof(Elev)); crops.resize(cnt(sizeof(iv3))); if (crops.size()) rd(crops.data(), crops.size() * sizeof(iv3));
    for (int i = 0; i < LAYERS * 64; i++) if (w.grid[i]) { delete w.grid[i]; w.grid[i] = 0; w.loaded--; }
    while (ok) { int i = 0; rd(&i, 4); if (!ok || i == -1) break; if (i < 0 || i >= LAYERS * 64) { ok = false; break; } u32 k = cnt(1); w.packed[i].resize(k); if (k) rd(w.packed[i].data(), k); }
    if (ok && sealed) { u32 t = 0; rd(&t, 4); if (t != SAVE_TAIL) ok = false; rd(&held, sizeof held); drops.resize(cnt(sizeof(Drop))); if (drops.size()) rd(drops.data(), drops.size() * sizeof(Drop)); }
    if (!ok) { newGame(1); started = false; screen = SC_TITLE; return false; }
    repair(); if (ver == 3) for (int id : { I_COAT, I_VEST }) for (auto& s : inv) if (s.n && s.id == id && !wears(id)) wear(s); if (!sealed) w.computeTop(); curStrata = strata(); screen = SC_NONE; safePos = pos; if (hp <= 0) respawn(); else { preload(); unstick(); if (boxHit(pos, 0.3f, 1.75f)) goHome(); }
    if (held.n) { int l = give(held.id, held.n); if (l) spill(eye(), held.id, l); held.n = held.id = 0; } return true;
}
// A save from an older build has no checksum, so nothing read from a file is trusted: every number is put back in range.
void Game::repair() {
    auto num = [](float& v, float lo, float hi, float def) { if (!(v >= lo && v <= hi)) v = def; }; auto place = [&](vec3& p, vec3 def) { if (!(p.x >= 0.31f && p.x <= 255.69f && p.z >= 0.31f && p.z <= 255.69f && p.y >= 4 && p.y <= WTOP + 40)) p = def; };
    auto st = [](Stack& s, int mx) { if (!s.n || s.id == 0 || s.id >= I_COUNT || !ID[s.id].stack || ID[s.id].kind == K_RELIC) { s.n = 0; s.id = 0; } else s.n = (u16)tmin((int)s.n, mx ? mx : ID[s.id].stack); }; auto flag = [](void* b) { u8 v; memcpy(&v, b, 1); v = v ? 1 : 0; memcpy(b, &v, 1); };
    for (auto& t : w.top) t = (i16)clampi(t, 0, WTOP - 1); vec3 home = V(128.5f, 0, 137.5f); int y = SURF + 46; while (y > 5 && !w.solid(128, y - 1, 137)) y--; home.y = (float)y; place(spawn, home); place(pos, spawn); place(recallPos, spawn); vel = V(0, 0, 0);
    num(yaw, -PI, PI, 0); num(pitch, -1.55f, 1.55f, 0); num(food, 0, 100, 50); num(water, 0, 100, 50); num(body, 30, 44, 37); for (float& n : nut) num(n, 0, 100, 45); num(warmT, 0, 300, 0); num(coolT, 0, 300, 0); num(dayT, 0, 1, 0); num(digPot, 0, 300, 0); num(stonePot, 0, 300, 0); if (!(played >= 0 && played < 1e9)) played = 0; flag(&hasRecall); flag(&wide); for (auto& e : ever) flag(&e);
    num(bless, 0, 480, 0); num(charge, 0, 100, 100); fedN = clampi(fedN, 0, 999999); crN = clampi(crN, 0, 99); if (crId <= 0 || crId >= I_COUNT || !ID[crId].stack || ID[crId].kind == K_RELIC) { crId = crN = 0; crDay = -1; }
    sel = clampi(sel, 0, 9); life = clampi(life, 0, 20); bossDead &= 255; relics &= 255; deaths = clampi(deaths, 0, 999999); days = clampi(days, 0, 999999); maxDepth = clampi(maxDepth, 0, SURF); num(hp, 0, (float)maxHp(), (float)maxHp());
    for (auto& s : inv) st(s, 0); st(held, 0); for (int i = 0; i < 3; i++) { st(armor[i], 1); if (armor[i].n && ID[armor[i].id].kind != K_HELM + i) { armor[i].n = 0; armor[i].id = 0; } st(gear[i], 1); if (gear[i].n && ID[gear[i].id].kind != K_GEAR) { gear[i].n = 0; gear[i].id = 0; } }
    for (size_t i = 0; i < el.size();) { Elev& e = el[i]; if (e.x < 1 || e.z < 1 || e.x > 254 || e.z > 254 || !(e.y >= 1 && e.y <= SURF + 40) || !(fabsf(e.v) < 100)) { el.erase(el.begin() + i); continue; } e.dir = clampi(e.dir, -1, 1); i++; }
    for (size_t i = 0; i < crops.size();) { iv3 p = crops[i]; if ((unsigned)p.x > 255 || (unsigned)p.z > 255 || p.y < 1 || p.y >= WTOP) { crops[i] = crops.back(); crops.pop_back(); } else i++; }
    for (size_t i = 0; i < drops.size();) { Drop& p = drops[i]; bool rel = p.s.n && p.s.id >= I_RELIC && p.s.id <= I_RELIC_END; if (rel) p.s.n = 1; else st(p.s, 0); if (!p.s.n || !(p.p.x > 0 && p.p.x < 256 && p.p.z > 0 && p.p.z < 256 && p.p.y > 0 && p.p.y < WTOP + 60) || !(len(p.v) < 200) || !(p.age > -10 && p.age < 1e7f)) { drops[i] = drops.back(); drops.pop_back(); } else i++; }
    mmap.clear();
    for (size_t i = 0; i < ms.size(); i++) {
        Mach& m = ms[i]; u8 a; memcpy(&a, &m.alive, 1); bool ok = a && (unsigned)m.x < 256 && (unsigned)m.z < 256 && m.y > 0 && m.y < WTOP && m.type < B_COUNT && (BD[m.type].fl & F_MACH) && w.get(m.x, m.y, m.z) == m.type && !mmap.count(key(m.x, m.y, m.z)); m.alive = ok; if (!ok) continue; mmap[key(m.x, m.y, m.z)] = (int)i;
        m.dir = m.dir < 6 ? m.dir : 0; num(m.t, -100, 100, 0); num(m.t2, -1e6f, 1e6f, 0); m.pow = 0; m.net = -1; if (m.type == EXPORTER ? m.recipe >= I_COUNT || !ID[m.recipe].stack : m.recipe > RC.size()) m.recipe = 0; m.boreY = clampi(m.boreY, 0, WTOP - 1); m.state = clampi(m.state, 0, 2);
        if (m.type >= DRILL1 && m.type <= DRILL3) m.boreI = clampi(m.boreI, 0, 49); else if (m.type == TURRET) { float an; memcpy(&an, &m.boreI, 4); if (!(fabsf(an) < 10)) m.boreI = 0; }
        for (auto& s : m.s) st(s, 999); if (m.type == GENERATOR || m.type == SMELTER || m.type == ASSEMBLER || m.type == CONDENSER) for (int k = 0; k < (m.type == ASSEMBLER ? 4 : 1); k++) if (m.s[k].n && !fits(m, k, m.s[k].id)) { m.s[k].n = 0; m.s[k].id = 0; }
    }
    powT = 0;
}
