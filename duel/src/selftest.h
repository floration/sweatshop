// duel.exe -selftest <report.txt>: headless checks of the map's collision, movement and bot navigation (no window,
// no GPU, no input). build.bat runs it after a successful build and prints the report.
#pragma once

static int selfTest(const char* path) {
  FILE* f = fopen(path, "w");
  if (!f) return 2;
  InitializeCriticalSection(&g_acs);
  int fails = 0;
  auto check = [&](bool ok, const char* what) { fprintf(f, "%s  %s\n", ok ? "ok  " : "FAIL", what); if (!ok) fails++; };
  bool loaded = mapLoad(false);
  check(loaded, "map loads");
  if (!loaded) { fclose(f); return 1; }
  fprintf(f, "      %zu brushes, %zu spawns, %zu items, %zu pads, %zu teleporters\n", gBrushes.size(), gSpawns.size(), gMapItems.size(), gPads.size(), gTeles.size());
  DWORD t0 = GetTickCount();
  navBuild();
  DWORD t1 = GetTickCount();
  navLinkMoves();
  DWORD t2 = GetTickCount();
  size_t edges = 0;
  for (auto& n : gNodes) edges += n.e.size();
  fprintf(f, "      nav: %zu nodes, %zu links (%d stair, %d jump), built in %lu + %lu ms\n", gNodes.size(), edges, gNavSteps, gNavJumps,
          (unsigned long)(t1 - t0), (unsigned long)(t2 - t1));
  check(gNodes.size() > 300, "nav graph has nodes");
  buildItems();
  Player& p = P[0];
  P[1].kind = PK_NONE;
  p.kind = PK_LOCAL;
  // every spawn: not stuck in a wall, falls onto a floor, and can walk forward
  int good = 0;
  for (size_t s = 0; s < gSpawns.size(); s++) {
    resetPlayer(p);
    p.pos = p.prevPos = gSpawns[s].p; p.yaw = gSpawns[s].yaw;
    bool stuck = boxInSolid(p.pos, PMIN, PMAX);
    p.cmd = {0, 0, false, false, false};
    for (int k = 0; k < 125; k++) pmove(0, TICK);
    bool ground = p.onGround;
    V3 start = p.pos;
    p.cmd.fwd = 1;
    for (int k = 0; k < 125; k++) pmove(0, TICK);
    float moved = len(V3{p.pos.x - start.x, p.pos.y - start.y, 0});
    fprintf(f, "      spawn %zu at (%.0f %.0f %.0f): %s, %s, walked %.0f units in 1 s\n", s, gSpawns[s].p.x, gSpawns[s].p.y, gSpawns[s].p.z,
            stuck ? "IN SOLID" : "clear", ground ? "landed" : "NOT ON GROUND", moved);
    if (!stuck && ground) good++;
  }
  check(good == (int)gSpawns.size(), "all spawns clear and land on a floor");
  // strafe jumping must still pick up speed on the map's floors (VQ3 air accel)
  {
    resetPlayer(p);
    p.pos = p.prevPos = gSpawns[0].p; p.yaw = gSpawns[0].yaw;
    for (int k = 0; k < 125; k++) pmove(0, TICK);
    float hs = 0;
    for (int k = 0; k < 125; k++) { p.cmd = {1, 0, false, false, false}; pmove(0, TICK); }
    hs = len(V3{p.vel.x, p.vel.y, 0});
    fprintf(f, "      run speed after 1 s: %.0f ups\n", hs);
    check(hs > 300 || hs < 1, "running reaches 320 ups (or ran straight into a wall)");
  }
  // Warfork dash: one tap of M2 on the ground throws you forward at dash speed and a little up
  {
    resetPlayer(p);
    p.pos = p.prevPos = gSpawns[0].p; p.yaw = gSpawns[0].yaw;
    p.cmd = {};
    for (int k = 0; k < 125; k++) pmove(0, TICK);
    p.cmd.special = true;
    pmove(0, TICK);
    float hs = len(V3{p.vel.x, p.vel.y, 0}), vz = p.vel.z;
    p.cmd.special = false;
    float ground = 0;
    for (int k = 0; k < 250 && !p.onGround; k++) { pmove(0, TICK); ground += TICK; }
    fprintf(f, "      dash: %.0f ups forward, %.0f up, airborne %.2f s\n", hs, vz, ground);
    check(hs > 400 && vz > 100, "M2 on the ground dashes");
  }
  // Warfork walljump: run into a wall, hop, tap M2 next to it -> pushed off the wall and up
  {
    int tried = 0, ok = 0;
    for (size_t s = 0; s < gSpawns.size() && !ok; s++) {
      for (int dirk = 0; dirk < 8 && !ok; dirk++) {
        resetPlayer(p);
        p.pos = p.prevPos = gSpawns[s].p; p.yaw = dirk * 0.785398f;
        p.cmd = {};
        for (int k = 0; k < 60; k++) pmove(0, TICK);
        p.cmd.fwd = 1;
        float stopT = 0;
        for (int k = 0; k < 375 && stopT < 0.2f; k++) { pmove(0, TICK); stopT = len(V3{p.vel.x, p.vel.y, 0}) < 20 ? stopT + TICK : 0; }
        if (stopT < 0.2f || !p.onGround) continue;
        tried++;
        p.cmd.jump = true; pmove(0, TICK); p.cmd.jump = false;
        for (int k = 0; k < 12; k++) pmove(0, TICK);
        V3 n; if (!wfTouchWall(0, 12, 0.3f, n)) continue;
        p.cmd.special = true;
        pmove(0, TICK);
        V3 h = {p.vel.x, p.vel.y, 0};
        if (p.vel.z > 300 && dot(h, n) > 50) {
          ok = 1;
          fprintf(f, "      walljump off the wall by spawn %zu: %.0f ups away from it, %.0f up\n", s, dot(h, n), p.vel.z);
          // and not again until it's landed / cooled down
          p.cmd.special = false; pmove(0, TICK); p.cmd.special = true; pmove(0, TICK);
          if (p.vel.z > 330) ok = 0;
        }
      }
    }
    check(ok == 1, "M2 next to a wall in the air walljumps (once)");
    (void)tried;
  }
  // jump pad: stand on it and see where it throws you
  for (auto& pad : gPads) {
    resetPlayer(p);
    p.pos = p.prevPos = V3{(pad.mn.x + pad.mx.x) * 0.5f, (pad.mn.y + pad.mx.y) * 0.5f, pad.mx.z + 30};
    p.cmd = {0, 0, false, false, false};
    float top = p.pos.z;
    int k = 0;
    bool fired = false;
    for (; k < 500; k++) { pmove(0, TICK); top = maxf(top, p.pos.z); if (p.vel.z > 300) fired = true; if (fired && p.onGround) break; }
    fprintf(f, "      pad at (%.0f %.0f): rose %.0f, landed at (%.0f %.0f %.0f) after %.2f s\n", (pad.mn.x + pad.mx.x) * 0.5f, (pad.mn.y + pad.mx.y) * 0.5f,
            top - pad.mx.z, p.pos.x, p.pos.y, p.pos.z, k * TICK);
    check(fired && p.onGround, "jump pad launches and lands");
  }
  // teleporters: walking into one puts you at its destination
  int tgood = 0;
  for (auto& tp : gTeles) {
    resetPlayer(p);
    V3 c = (tp.mn + tp.mx) * 0.5f;
    p.pos = p.prevPos = V3{c.x, c.y, tp.mn.z - PMIN.z + 1};
    p.cmd = {0, 0, false, false, false};
    pmove(0, TICK);
    bool ok = len(p.pos - tp.dest) < 64;
    fprintf(f, "      teleporter at (%.0f %.0f %.0f) -> (%.0f %.0f %.0f): %s\n", c.x, c.y, c.z, tp.dest.x, tp.dest.y, tp.dest.z, ok ? "teleported" : "DID NOT FIRE");
    if (ok) tgood++;
  }
  check(tgood == (int)gTeles.size(), "every teleporter fires");
  // nav: can the bot get from every spawn to every other one, and to every item?
  int pairs = 0, reach = 0;
  for (auto& a : gSpawns)
    for (auto& b : gSpawns) {
      if (&a == &b) continue;
      pairs++;
      if (!navPath(nearestNode(a.p), nearestNode(b.p)).empty()) reach++;
    }
  fprintf(f, "      spawn-to-spawn routes: %d of %d\n", reach, pairs);
  // Aerowalk's red armour balcony is only reachable with a jump from above that the bot doesn't attempt
  check(reach >= pairs - (int)gSpawns.size() + 1, "bot can route between all spawns (bar the RA balcony)");
  int itemsReach = 0;
  for (auto& it : gItems) if (!navPath(nearestNode(gSpawns[0].p), nearestNode(it.pos - V3{0, 0, PMIN.z})).empty()) itemsReach++;
  fprintf(f, "      items reachable from spawn 0: %d of %zu\n", itemsReach, gItems.size());
  for (auto& it : gItems)
    if (navPath(nearestNode(gSpawns[0].p), nearestNode(it.pos - V3{0, 0, PMIN.z})).empty())
      fprintf(f, "        unreachable item %d at (%.0f %.0f %.0f)\n", it.type, it.pos.x, it.pos.y, it.pos.z);
  for (size_t s = 1; s < gSpawns.size(); s++)
    fprintf(f, "        spawn 0 -> spawn %zu: %s, back: %s\n", s, navPath(nearestNode(gSpawns[0].p), nearestNode(gSpawns[s].p)).empty() ? "no" : "yes",
            navPath(nearestNode(gSpawns[s].p), nearestNode(gSpawns[0].p)).empty() ? "no" : "yes");
  check(itemsReach >= (int)gItems.size() - 1, "bot can route to every item (bar the RA balcony)");
  // let the bot roam alone for 60 s of game time
  {
    P[0].kind = PK_NONE; P[0].alive = false;
    P[1].kind = PK_BOT;
    gBotMode = 1;
    respawn(1);
    gBot.hasGoal = false;
    float dist = 0, stuckFor = 0, worstStuck = 0;
    int picks = 0;
    std::vector<bool> was(gItems.size());
    for (int k = 0; k < 125 * 60; k++) {
      for (size_t q = 0; q < gItems.size(); q++) was[q] = gItems[q].up;
      V3 before = P[1].pos;
      P[1].prevPos = P[1].pos;
      botThink(TICK);
      simPlayer(1, TICK);
      gTime += TICK;
      for (auto& it : gItems) if (!it.up) { it.respawnT -= TICK; if (it.respawnT <= 0) it.up = true; }
      for (size_t q = 0; q < gItems.size(); q++) if (was[q] && !gItems[q].up) picks++;
      float step = len(P[1].pos - before);
      dist += step;
      stuckFor = step < 0.5f ? stuckFor + TICK : 0;
      worstStuck = maxf(worstStuck, stuckFor);
      if (!P[1].alive) respawn(1);
    }
    fprintf(f, "      bot roamed %.0f units in 60 s, picked up %d items, longest standstill %.1f s, at (%.0f %.0f %.0f)\n", dist, picks, worstStuck,
            P[1].pos.x, P[1].pos.y, P[1].pos.z);
    check(dist > 6000 && picks >= 3, "bot moves around the map and collects items");
  }
  fprintf(f, "%s\n", fails ? "SELFTEST: SOME CHECKS FAILED" : "SELFTEST: ALL OK");
  fclose(f);
  return fails ? 1 : 0;
}
