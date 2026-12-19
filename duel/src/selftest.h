// duel.exe -selftest <report.txt>: headless checks of the map's collision, movement and bot navigation (no window,
// no GPU, no input). build.bat runs it after a successful build and prints the report.
#pragma once

static int selfTest(const char* path) {
  FILE* f = fopen(path, "w");
  if (!f) return 2;
  InitializeCriticalSection(&g_acs);
  int fails = 0;
  auto check = [&](bool ok, const char* what) { fprintf(f, "%s  %s\n", ok ? "ok  " : "FAIL", what); if (!ok) fails++; };
  // the other levels (goochie's Warfork BSPs): they load, every spawn stands free on a floor, the bot can find its way
  for (int lv = 1; lv < NLEVELS; lv++) {
    gLevel = lv;
    gHaveMap = false;
    bool ok = mapLoad(false);
    char what[96]; snprintf(what, sizeof what, "level %s loads", LEVELS[lv].name);
    check(ok, what);
    if (!ok) continue;
    fprintf(f, "      %zu brushes (%d patches as %d triangles, %d model triangles), %zu faces, %zu spawns, %zu items, %zu pads, %zu teleporters\n",
            gBrushes.size(), gBspPatches, gBspPatchTris, gBspSoupTris, gMapFaces.size(), gSpawns.size(), gMapItems.size(), gPads.size(), gTeles.size());
    int free = 0, floor = 0;
    for (auto& s : gSpawns) {
      if (!boxInSolid(s.p, PMIN, PMAX)) free++;
      Tr t = trace(s.p, s.p - V3{0, 0, 64}, PMIN, PMAX, -1, false);
      if (t.frac < 1) floor++;
    }
    fprintf(f, "      spawns free %d, on a floor %d of %zu\n", free, floor, gSpawns.size());
    snprintf(what, sizeof what, "level %s: spawns free and on a floor", LEVELS[lv].name);
    check(!gSpawns.empty() && free == (int)gSpawns.size() && floor == (int)gSpawns.size(), what);
    navBuild();
    fprintf(f, "      nav: %zu nodes\n", gNodes.size());
    snprintf(what, sizeof what, "level %s: nav graph has nodes", LEVELS[lv].name);
    check(gNodes.size() > 100, what);
  }
  gLevel = 0;
  gHaveMap = false;
  bool loaded = mapLoad(false);
  check(loaded, "map loads");
  if (!loaded) { fclose(f); return 1; }
  fprintf(f, "      %zu brushes, %zu spawns, %zu items, %zu pads, %zu teleporters\n", gBrushes.size(), gSpawns.size(), gMapItems.size(), gPads.size(), gTeles.size());
  mapBuildMesh(false);
  fprintf(f, "      ambient occlusion lightmap: %d texels at %.1f units each, %d layers of 512, %d rays each, baked in %lu ms\n",
          gAOTexels, gAOLux, gAOLayers, AO_RAYS, gAOms);  DWORD t0 = GetTickCount();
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
  {
    int cnt[NW] = {0}, missing = 0;
    for (auto& it : gItems) if (it.gun >= 0 && it.gun < NW) cnt[it.gun]++;
    fprintf(f, "      weapon pickups:");
    for (int w = 0; w < NW; w++) { fprintf(f, " %s %d", WD[w].name, cnt[w]); if (w != W_PISTOL && !cnt[w]) missing++; }
    fprintf(f, "\n");
    check(missing == 0, "every gun (bar the pistol) is on the map");
  }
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
  // wall sliding: from in front of both ends of every diagonal wall, walk / run / fly along it into the corner it
  // makes and count the runs stopped dead while a slide was still open (most left are sloped ceilings you bump
  // your head on). Done once without the brush bevels and once with.
  {
    int pinned[2] = {0, 0}, runs = 0;
    // start points: in front of the bottom corners of every steep diagonal brush face (|n.x| and |n.y| both
    // well off zero), 30 units out, so each run ends in whatever corner that wall makes with its neighbour
    struct Start { V3 p, n; };
    std::vector<Start> gStarts;
    for (auto& b : gBrushes) {
      for (uint32_t k = 0; k < b.nOrig; k++) {
        const Plane& pl = gPlanes[b.p0 + k];
        if (fabsf(pl.n.z) > 0.1f || fabsf(pl.n.x) < 0.25f || fabsf(pl.n.y) < 0.25f) continue;
        V3 nh = norm(V3{pl.n.x, pl.n.y, 0}), tg = {-nh.y, nh.x, 0};
        // the face's horizontal extent along tg inside the brush box, at its middle
        V3 c = (b.mn + b.mx) * 0.5f;
        c = c + nh * (pl.d - dot(c, pl.n));  // onto the plane
        float half = 0.5f * (fabsf(tg.x) * (b.mx.x - b.mn.x) + fabsf(tg.y) * (b.mx.y - b.mn.y));
        for (int e = -1; e <= 1; e += 2) {
          V3 q = c + tg * (e * maxf(0, half - 40)) + nh * 30;
          // down onto whatever floor is in front of the wall
          for (float z = b.mx.z - 40; z > b.mn.z - 40; z -= 64) {
            V3 a = {q.x, q.y, z};
            if (boxInSolid(a, PMIN, PMAX)) continue;
            Tr t = trace(a, a - V3{0, 0, 300}, PMIN, PMAX, -1, false);
            if (t.ent == -1 || t.n.z < 0.7f) continue;
            gStarts.push_back({t.end + V3{0, 0, 1}, nh});
          }
        }
      }
    }
    fprintf(f, "      diagonal wall corner starts: %zu\n", gStarts.size());
    for (int pass = 0; pass < 2; pass++) {
      gBevels = pass == 1;
      runs = 0;
      for (size_t si = 0; si < gStarts.size(); si++) {
        for (int dk = 0; dk < 6; dk++) {
          // dk: direction along the wall (bit 0) x walk / run at 450 / airborne at 450 (dk / 2)
          int mode = dk / 2;
          resetPlayer(p);
          p.pos = p.prevPos = gStarts[si].p;
          if (boxInSolid(p.pos, PMIN, PMAX)) continue;
          p.cmd = {};
          for (int k = 0; k < 10; k++) pmove(0, TICK);
          if (!p.onGround) continue;
          V3 n = gStarts[si].n, tg = {-n.y, n.x, 0};
          if (dk & 1) tg = tg * -1;
          V3 want = norm(tg - n * 0.25f);
          p.yaw = atan2f(want.y, want.x);
          if (mode >= 1) { p.vel = tg * 450; p.vel.z = mode == 2 ? 200.0f : 0.0f; if (mode == 2) p.onGround = false; }
          runs++;
          p.cmd.fwd = 1;
          float slow = 0, moving = 0;
          bool pin = false;
          V3 wv = {cosf(p.yaw), sinf(p.yaw), 0};
          for (int k = 0; k < 250 && !pin; k++) {
            V3 pv = {p.vel.x, p.vel.y, 0};
            float ph = len(pv);
            pmove(0, TICK);
            float hs = len(V3{p.vel.x, p.vel.y, 0});
            if (hs > 100) moving += TICK;
            slow = p.onGround && hs < 10 && moving > 0.2f ? slow + TICK : 0;
            if (slow > 0.3f) pin = true;
            // a fast slide stopped dead in one frame
            if (ph > 200 && hs < ph * 0.3f) { pin = true; wv = pv * (1 / ph); }
          }
          if (!pin) continue;
          // a real dead end, or a snag? collect the walls touching us; it's a snag when sliding along one of
          // them would still go the way we were heading without walking into any of the others
          std::vector<V3> ns;
          for (int a = 0; a < 24; a++) {
            float ang = a * 6.2831853f / 24;
            Tr t = trace(p.pos, p.pos + V3{cosf(ang), sinf(ang), 0} * 3, PMIN, pmaxs(p), 0, false);
            if (t.ent == -1 || fabsf(t.n.z) > 0.7f) continue;
            bool dup = false;
            for (auto& q : ns) if (dot(q, t.n) > 0.98f) dup = true;
            if (!dup) ns.push_back(t.n);
          }
          bool snag = ns.empty();
          for (auto& n : ns) {
            V3 s = wv - n * dot(wv, n); s.z = 0;
            if (len(s) < 0.4f) continue;  // pushing nearly straight into a wall stops you in Quake too
            s = norm(s);
            bool ok = true;
            for (auto& m : ns) if (dot(s, m) < -0.02f) ok = false;
            if (ok) snag = true;
          }
          if (!snag) continue;
          pinned[pass]++;
        }
      }
    }
    gBevels = true;
    fprintf(f, "      runs along diagonal walls into their corners: %d, stopped with a way still open: %d without bevels, %d with\n", runs, pinned[0], pinned[1]);
    check(pinned[1] <= pinned[0], "brush bevels don't add snags");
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
    check(ground > CF_CD, "a dash hop outlasts the CUTEFUSION cooldown (autodash dashes on every landing)");
  }
  // CUTEFUSION: holding the key autodashes on every landing; let go + press again in the air switches to bunny
  // hops (jump speed, no dash speed), and again back to dashes
  {
    int saveAbil = gAbil; gAbil = 1;
    resetPlayer(p);
    p.pos = p.prevPos = gSpawns[0].p; p.yaw = gSpawns[0].yaw;
    p.cmd = {};
    for (int k = 0; k < 125; k++) pmove(0, TICK);
    // hold for 2 s: count the dashes and the time spent standing on the ground
    int dashes = 0; float onGroundT = 0;
    p.cmd.special = true;
    for (int k = 0; k < 250; k++) {
      float vz0 = p.vel.z;
      pmove(0, TICK);
      if (p.vel.z > 150 && vz0 < 100) dashes++;
      if (p.onGround) onGroundT += TICK;
    }
    fprintf(f, "      cutefusion: held 2 s -> %d dashes, %.3f s standing\n", dashes, onGroundT);
    check(dashes >= 3 && onGroundT < 0.05f, "CUTEFUSION autodash: holding the key dashes on every landing");
    // the mode switch, somewhere open (next to a wall the second press is a walljump instead, as it should be):
    // dash, let go in the air, press and hold -> the landing jumps (270 up); let go, press again -> it dashes
    int switchOk = 0; float jumpVz = 0, dashVz = 0, dashHs = 0;
    for (size_t s = 0; s < gSpawns.size() && !switchOk; s++)
      for (int d = 0; d < 8 && !switchOk; d++) {
        resetPlayer(p);
        p.pos = p.prevPos = gSpawns[s].p; p.yaw = d * 0.785398f;
        p.cmd = {};
        for (int k = 0; k < 60; k++) pmove(0, TICK);
        p.cmd.special = true;
        for (int k = 0; k < 250 && (p.onGround || p.vel.z < 100); k++) pmove(0, TICK);  // up off the first dash
        auto relPress = [&]() { p.cmd.special = false; for (int k = 0; k < 3; k++) pmove(0, TICK); p.cmd.special = true; };
        // the next hop off the ground (up speed going from <= 0 to well above)
        auto nextHop = [&](float& vz, float& hs) {
          vz = hs = 0;
          for (int k = 0; k < 250; k++) {
            bool was = p.vel.z <= 0;
            pmove(0, TICK);
            if (was && p.vel.z > 100) { vz = p.vel.z; hs = len(V3{p.vel.x, p.vel.y, 0}); return; }
          }
        };
        float h1;
        relPress(); nextHop(jumpVz, h1);
        relPress(); nextHop(dashVz, dashHs);
        if (jumpVz > 220 && jumpVz < 300 && dashVz > 100 && dashVz < 200 && dashHs > 440) switchOk = 1;
      }
    fprintf(f, "      cutefusion switch: bunny landing %.0f up, then dash %.0f up %.0f across\n", jumpVz, dashVz, dashHs);
    check(switchOk, "CUTEFUSION: let go + press in the air switches dash <-> bunny hop");
    // stairs: autodash every way from every spawn; any dash flight that steps up a stair should be launched
    gStairSteps = gStairLaunches = 0;
    for (size_t s = 0; s < gSpawns.size(); s++)
      for (int d = 0; d < 8; d++) {
        resetPlayer(p);
        p.pos = p.prevPos = gSpawns[s].p; p.yaw = d * 0.785398f;
        p.cmd = {};
        for (int k = 0; k < 30; k++) pmove(0, TICK);
        p.cmd.special = true; p.cmd.fwd = 1;
        for (int k = 0; k < 190; k++) pmove(0, TICK);
      }
    fprintf(f, "      dash flights stepping up: %d measured, %d launched up the stairs\n", gStairSteps, gStairLaunches);
    check(gStairSteps == 0 || gStairLaunches > 0, "dashing into stairs slides you up them like a ramp");
    gAbil = saveAbil;
    resetPlayer(p);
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
  // Warfork ramp sliding: hit a walkable ramp fast going up it -> the ground lets go and it slides up the ramp;
  // at a normal run up the same ramp it stays on the ground
  {
    int ramps = 0, slid = 0, walked = 0;
    float bestRise = 0, bestZ = 0;
    int slopeFaces = 0;
    for (size_t bi = 0; bi < gBrushes.size() && ramps < 40; bi++) {
      const Brush& b = gBrushes[bi];
      const Plane* top = nullptr;
      for (uint32_t k = 0; k < b.nOrig; k++) {
        const Plane& pl = gPlanes[b.p0 + k];
        if (pl.n.z >= 0.7f && pl.n.z < 0.98f) top = &pl;
      }
      if (!top) continue;
      slopeFaces++;
      // the bottom third of the ramp, along its fall line, through the brush's middle
      V3 c = (b.mn + b.mx) * 0.5f;
      V3 dn = norm(V3{top->n.x, top->n.y, 0});  // downhill
      float ext = 0.5f * (fabsf(dn.x) * (b.mx.x - b.mn.x) + fabsf(dn.y) * (b.mx.y - b.mn.y));
      V3 q = c + dn * (ext * 0.4f);
      q.z = b.mx.z + 80;
      Tr g = trace(q, q - V3{0, 0, 400}, PMIN, PMAX, 0, true);
      if (g.ent == -1 || g.frac <= 0 || dot(g.n, top->n) < 0.99f) continue;
      V3 up = norm(V3{-g.n.x, -g.n.y, 0});
      float yaw = atan2f(up.y, up.x);
      auto run = [&](float speed, float& rise, bool& left) {
        resetPlayer(p);
        p.pos = p.prevPos = g.end; p.yaw = yaw;
        p.cmd = {}; p.cmd.fwd = 1;
        p.vel = up * speed; p.onGround = true;
        float z0 = p.pos.z; left = false;
        for (int s = 0; s < 40; s++) { pmove(0, TICK); if (!p.onGround && p.vel.z > 0) left = true; }
        rise = p.pos.z - z0;
      };
      float r1, r2; bool l1, l2;
      run(320, r1, l1);
      run(700, r2, l2);
      ramps++;
      if (!l1) walked++;
      if (l2 && r2 > r1) { slid++; if (r2 - r1 > bestRise) { bestRise = r2 - r1; bestZ = g.n.z; } }
    }
    fprintf(f, "      walkable sloped brush faces: %d\n", slopeFaces);
    fprintf(f, "      ramps tried: %d, stay on the ground running up at 320: %d, slide up at 700: %d (best: %.0f units higher, slope normal z %.2f)\n",
            ramps, walked, slid, bestRise, bestZ);
    check(ramps == 0 || slid > 0, "hitting a ramp fast slides you up it (Warfork ramp sliding)");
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
  // held armour: better replaces worse, worse is only taken off the map, held ones never respawn, death drops it
  // for ARMOR_DROP_T and then it goes home, and red soaks 70%
  {
    int ga = -1, ya = -1, ra = -1;
    for (size_t q = 0; q < gItems.size(); q++) {
      if (gItems[q].type == IT_GA && ga < 0) ga = (int)q;
      if (gItems[q].type == IT_YA && ya < 0) ya = (int)q;
      if (gItems[q].type == IT_RA && ra < 0) ra = (int)q;
    }
    if (ga >= 0 && ya >= 0 && ra >= 0) {
      Player& p = P[0];
      p.kind = PK_LOCAL; p.alive = true; p.armorItem = -1; p.health = 120;
      takeItem(ya, 0);
      bool okHold = p.armorItem == ya && gItems[ya].holder == 0 && !gItems[ya].up;
      takeItem(ga, 0);
      bool okWorse = p.armorItem == ya && gItems[ga].holder < 0 && !gItems[ga].up;
      for (int k = 0; k < 125 * 60; k++) fxTick(TICK);
      bool okNoRespawn = !gItems[ya].up && gItems[ga].up;
      V3 home = gItems[ya].home;
      p.pos = home + V3{200, 0, 40};
      dropArmor(0);
      bool okDrop = p.armorItem < 0 && gItems[ya].up && gItems[ya].dropT > 0 && len(gItems[ya].pos - home) > 1;
      for (int k = 0; k < (int)(125 * (ARMOR_DROP_T + 0.1f)); k++) fxTick(TICK);
      bool okHome = gItems[ya].up && len(gItems[ya].pos - home) < 0.01f;
      takeItem(ra, 0);
      p.health = 100;
      applyDamage(0, 1, 100, V3{0, 0, 0}, AT_RAIL);
      bool okSoak = p.health == 70;
      fprintf(f, "      armor: hold %d worse %d noRespawn %d drop %d home %d soak %d (health %d)\n", okHold, okWorse, okNoRespawn, okDrop,
              okHome, okSoak, p.health);
      check(okHold && okWorse && okNoRespawn && okDrop && okHome && okSoak, "armor is a held powerup that drops on death");
      p.armorItem = -1;
      buildItems();
    }
  }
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
      for (auto& it : gItems) if (!it.up && it.holder < 0) { it.respawnT -= TICK; if (it.respawnT <= 0) it.up = true; }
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
