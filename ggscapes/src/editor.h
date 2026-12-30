// editor.h - everything you can do to what is on show: brushes, placing and picking things, the board of nodes, objects of your own,
// and taking it all back. The rest of App is in main.cpp.
#pragma once

static const char* const TOOLS[T_COUNT] = { "Look", "Pick", "Place", "Raise", "Lower", "Smooth", "Flatten", "Paint", "Clear", "Restore", "Road" };
static const char* const TOOL_ABOUT[T_COUNT] = {
    "", "Click a thing to choose it. Drag it to put it somewhere else, Del takes it away.", "Click the ground to put one down. Cards under Objects choose what.",
    "Hold to push the ground up.", "Hold to press the ground down.", "Hold to take the edges off.", "Hold to bring everything to the height where you started.",
    "Hold to color the ground.", "Hold to take away whatever stands there.", "Hold to bring back what the land was like before you touched it.",
    "Roads and power lines. Click from place to place, double click at the end. Click one to choose it, drag its dots, click on it for one more. Shift starts a new one on it.",
};
void App::setTool(int t) {
    if (t != tool) endRoad();
    if (t == T_ROAD && tool != T_ROAD) road = roadDot = -1, drawing = true;
    if (t != T_ROAD) road = roadDot = -1;
    tool = t;
    sel.on = false;
}
static int fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static float wrapF(float a) { return a - TILE * floorf(a / TILE); }

// ---- undo
void App::commit() {
    if (we || oneStep || ui.in.down || !ui.editing.empty()) return;
    for (int id : drafts) { // models that were only on the way while a knob was dragged
        bool used = false;
        if (s.asset)
            for (const Piece& q : s.asset->pieces) used = used || q.mesh == id;
        if (!used) grow::retire(id);
    }
    drafts.clear();
    if (!hist.empty() && hist[histAt].baked == baked) {
        if (sameScene(hist[histAt].s, s)) return;
        if (s.graph && clockDrives(*s.graph) && sameGrowth(hist[histAt].s, s) && hist[histAt].s.edits == s.edits && sameLay(hist[histAt].s.lay, s.lay)) return; // only its clock went on
    }
    if (!hist.empty()) hist.resize(histAt + 1);
    Snap q = { s, baked };
    hist.push_back(q);
    if (hist.size() > 120) hist.erase(hist.begin());
    histAt = (int)hist.size() - 1;
}
void App::step(int d) {
    if (we || histAt + d < 0 || histAt + d >= (int)hist.size()) return;
    histAt += d;
    Snap q = hist[histAt];
    Scene old = s;
    bool grow = !sameGrowth(s, q.s) || baked != q.baked;
    s = q.s;
    if (grow) {
        changed();
        s.baked = q.s.baked;
        baked = q.baked;
        if ((old.lay.mode == LAY_ENDLESS) != (s.lay.mode == LAY_ENDLESS)) dropAll();
    }
    for (auto& l : live) l->stale = true;
    if (old.kind != s.kind || old.land.gen != s.land.gen || old.obj != s.obj || old.lay.mode != s.lay.mode) {
        cam = camFor(s, 0);
        reframe = true;
    }
    sel.on = false;
    if (!s.graph || node >= (int)s.graph->n.size()) node = -1;
    if (!s.asset || piece >= (int)s.asset->pieces.size()) piece = -1;
}

// ---- where the mouse points
bool App::canEdit() const { return !s.kind && s.lay.mode != LAY_SURFACE; }
Live* App::tileAt(float x, float z, float& lx, float& lz, int& tx, int& tz) { // from meters around the camera to a tile and meters on it
    int dx = (int)floorf(x / TILE), dz = (int)floorf(z / TILE);
    lx = x - dx * TILE;
    lz = z - dz * TILE;
    tx = tz = 0;
    if (s.lay.mode == LAY_ENDLESS) {
        tx = cam.tx + dx;
        tz = cam.tz + dz;
    } else if (s.lay.mode == LAY_PIECE && (dx || dz))
        return 0;
    return at(tx, tz);
}
bool App::groundAt(float x, float z, float& y, bool smooth_) {
    float lx, lz;
    int tx, tz;
    Live* l = tileAt(x, z, lx, lz, tx, tz);
    if (!l || l->d->h.empty() || (s.lay.mode == LAY_PIECE && !cutOf(s.lay).has(lx, lz, 0))) return false;
    y = (smooth_ ? l->d : l->see)->ground(lx, lz);
    return true;
}
vec3 App::ray(float mx, float my) const {
    ViewDesc v = look_();
    float a =((mx - vpX) / vpW * 2 - 1) * v.tx, b = (1 - (my - vpY) / vpH * 2) * v.ty;
    return norm(v.f + v.r * a + v.u * b);
}
bool App::onScreen(vec3 p, float& x, float& y) const {
    ViewDesc v = look_();
    vec3 r =p - v.cam;
    float z = dot(r, v.f);
    if (z < .1f) return false;
    x = vpX + vpW * (.5f + .5f * dot(r, v.r) / (z * v.tx));
    y = vpY + vpH * (.5f - .5f * dot(r, v.u) / (z * v.ty));
    return true;
}
bool App::pickGround(float mx, float my, vec3& hit) {
    vec3 d = ray(mx, my), p = cam.p;
    float side = s.hang() ? -1.0f : 1.0f, t0 = 0, far_ = tmax(1500.0f, cam.dist * 3);
    for (float t = 0; t < far_;) {
        vec3 q = p + d * t;
        float y;
        bool have = groundAt(q.x, q.z, y);
        float over = have ? (q.y - y) * side : 1;
        if (have && over <= 0) {
            float a = t0, b = t;
            for (int i = 0; i < 18; i++) {
                float m = (a + b) * .5f, g = 0;
                q = p + d * m;
                if (groundAt(q.x, q.z, g) && (q.y - g) * side <= 0) b = m;
                else a = m;
            }
            hit = p + d * b;
            groundAt(hit.x, hit.z, hit.y);
            return true;
        }
        t0 = t;
        t += tmax(.4f, have ? tmin(over * .4f, 12.0f) : 4.0f);
    }
    return false;
}
// The nearest part a line goes through, or -1.
static int hitPart(const TileData& d, vec3 o, vec3 dir, float& best, const Cut& cut) {
    int found = -1;
    for (size_t i = 0; i < d.parts.size(); i++) {
        const Part& p = d.parts[i];
        if (cut.on && !cut.has(p.ax, p.az, p.ar * .8f)) continue;
        vec3 c = p.p - o;
        float al = dot(c, dir), R = p.bound * 1.05f + (p.mat == MAT_ROCK || p.mat == MAT_WATER ? tmax(fabsf(p.s.y), 1.0f) : 0);
        if (al < -R || al - R > best || dot(c, c) - al * al > R * R) continue;
        Xf m = partXf(p);
        grow::Verts k = grow::vertsOf(p.mesh);
        for (u32 q = 0; q + 2 < k.n; q += 3) {
            const Vtx* v = k.p + q;
            vec3 a = mul(m, V(v[0].p[0], v[0].p[1], v[0].p[2])), e1 = mul(m, V(v[1].p[0], v[1].p[1], v[1].p[2])) - a, e2 = mul(m, V(v[2].p[0], v[2].p[1], v[2].p[2])) - a;
            vec3 h = cross(dir, e2);
            float det = dot(e1, h);
            if (fabsf(det) < 1e-9f) continue;
            vec3 w = o - a, n = cross(w, e1);
            float u = dot(w, h) / det, vv = dot(dir, n) / det, t = dot(e2, n) / det;
            if (u < 0 || vv < 0 || u + vv > 1 || t < .05f || t >= best) continue;
            best = t;
            found = (int)i;
        }
    }
    return found;
}

// On foot: the highest thing under one's eyes that is made to be walked on. Bridges, roads and walls are, flowers are not
float App::bridgeAt(const TileData& d, vec3 p, float g) const {
    float best = g;
    const float from = tmax(p.y - STANDING, g) + .75f; // no step is higher than that
    for (const Part& t : d.parts) {
        const float x = t.p.x - p.x, z = t.p.z - p.z, R = t.bound * 1.05f;
        if (x * x + z * z > R * R || t.p.y - R > from) continue;
        const std::string& n = lib().m[t.mesh].name;
        grow::Made q;
        if (grow::isGrown(n) ? grow::parse(n, q) && q.kind != 10 && q.kind != 11 : t.bound < 6) continue;
        const Xf m = partXf(t);
        const grow::Verts k = grow::vertsOf(t.mesh);
        for (u32 i = 0; i + 2 < k.n; i += 3) {
            const Vtx* v = k.p + i;
            const vec3 a = mul(m, V(v[0].p[0], v[0].p[1], v[0].p[2])), b = mul(m, V(v[1].p[0], v[1].p[1], v[1].p[2])), c = mul(m, V(v[2].p[0], v[2].p[1], v[2].p[2]));
            const float D = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
            if (fabsf(D) < 1e-6f) continue;
            const float u = ((p.x - a.x) * (c.z - a.z) - (c.x - a.x) * (p.z - a.z)) / D, w = ((b.x - a.x) * (p.z - a.z) - (p.x - a.x) * (b.z - a.z)) / D;
            if (u < 0 || w < 0 || u + w > 1) continue;
            const float y = a.y + (b.y - a.y) * u + (c.y - a.y) * w;
            if (y > best && y < from) best = y;
        }
    }
    return best;
}

// ---- changing what was done by hand. Everything between the first touch and endTouch is one step to undo
TileEdit& App::touch(int tx, int tz) {
    if (!we) {
        we = std::make_shared<Edits>(s.edits ? *s.edits : Edits());
        s.edits = we;
    }
    auto key = std::make_pair(tx, tz);
    std::shared_ptr<TileEdit>& q = wt[key];
    if (!q) {
        const TileEdit* old = we->at(tx, tz);
        q = std::make_shared<TileEdit>(old ? *old : TileEdit());
        we->t[key] = q;
    }
    return *q;
}
void App::touched() {
    for (auto& l : live)
        for (auto& k : wt)
            if (l->tx == k.first.first && l->tz == k.first.second) l->stale = true;
}
void App::endTouch() {
    if (!we) return;
    touched();
    we.reset();
    wt.clear();
}
void App::brush(vec3 c, float dt) {
    const float R = brushR, pw = brushPow;
    if (tool == T_CLEAR || tool == T_RESTORE) {
        std::vector<std::pair<int, int>> tiles;
        int a0 = (int)floorf((c.x - R) / TILE), a1 = (int)floorf((c.x + R) / TILE), b0 = (int)floorf((c.z - R) / TILE), b1 = (int)floorf((c.z + R) / TILE);
        for (int b = b0; b <= b1; b++)
            for (int a = a0; a <= a1; a++) {
                float lx, lz;
                int tx, tz;
                Live* l = tileAt((a + .5f) * TILE, (b + .5f) * TILE, lx, lz, tx, tz);
                if (!l) continue;
                float mx = c.x - a * TILE, mz = c.z - b * TILE;
                auto in = [&](float x, float z) { return (x - mx) * (x - mx) + (z - mz) * (z - mz) < R * R; };
                if (tool == T_RESTORE) {
                    const TileEdit* e = s.edits ? s.edits->at(tx, tz) : 0;
                    if (!e) continue;
                    bool any = false;
                    for (const Gone& g : e->gone) any = any || in(g.x, g.z);
                    if (!any) continue;
                    std::vector<Gone> keep;
                    for (const Gone& g : e->gone)
                        if (!in(g.x, g.z)) keep.push_back(g);
                    touch(tx, tz).gone = keep;
                    continue;
                }
                const TileData& d = *l->d;
                float px = -1, pz = -1;
                for (size_t i = 0; i < d.parts.size(); i++) {
                    const Part& p = d.parts[i];
                    if ((p.ax == px && p.az == pz) || !in(p.ax, p.az) || (i < d.owner.size() && d.owner[i] != -1)) continue;
                    px = p.ax;
                    pz = p.az;
                    Gone g = { px, pz };
                    std::vector<Gone>& list = touch(tx, tz).gone;
                    bool have = false;
                    for (const Gone& q : list) have = have || sameSpot(px, pz, q);
                    if (!have) list.push_back(g);
                }
                const TileEdit* e = s.edits ? s.edits->at(tx, tz) : 0;
                bool any = false;
                if (e)
                    for (const Placed& p : e->put) any = any || in(p.x, p.z);
                if (any) {
                    std::vector<Placed> keep;
                    for (const Placed& p : e->put)
                        if (!in(p.x, p.z)) keep.push_back(p);
                    touch(tx, tz).put = keep;
                }
            }
        if (tool == T_CLEAR) {
            touched();
            return;
        }
    }
    int x0 = (int)ceilf((c.x - R) / GCELL), x1 = (int)floorf((c.x + R) / GCELL), z0 = (int)ceilf((c.z - R) / GCELL), z1 = (int)floorf((c.z + R) / GCELL);
    struct Dot {
        int x, z;
        float add;
    };
    std::vector<Dot> todo;
    float out = s.hang() ? -1.0f : 1.0f;
    for (int z = z0; z <= z1; z++)
        for (int x = x0; x <= x1; x++) {
            float dx = x * GCELL - c.x, dz = z * GCELL - c.z, r = sqrtf(dx * dx + dz * dz) / R;
            if (r >= 1 || (s.lay.mode == LAY_PIECE && (x < 0 || z < 0 || x > GN || z > GN))) continue;
            float w = smooth(1, 1 - tmax(brushSoft, .02f), r), y = 0;
            Dot q = { x, z, 0 };
            if (tool == T_RAISE || tool == T_LOWER) q.add = w * dt * (2 + 60 * pw * pw) * (tool == T_RAISE ? out : -out);
            else if (tool == T_SMOOTH || tool == T_FLATTEN) {
                if (!groundAt(x * GCELL, z * GCELL, y, true)) continue;
                float want = flatY, k = clampf(dt * w * (2 + 14 * pw), 0, 1);
                if (tool == T_SMOOTH) {
                    float sum = 0;
                    int n = 0;
                    for (int j = -2; j <= 2; j += 2)
                        for (int i = -2; i <= 2; i += 2) {
                            float h;
                            if (groundAt((x + i) * GCELL, (z + j) * GCELL, h, true)) sum += h, n++;
                        }
                    want = n ? sum / n : y;
                }
                q.add = (want - y) * k;
            } else q.add = clampf(tmax(w * dt * (1.5f + 12 * pw), w > .05f ? .012f : 0), 0, 1);
            todo.push_back(q);
        }
    for (const Dot& q : todo) {
        int dx = fdiv(q.x, GN), dz = fdiv(q.z, GN), tx = 0, tz = 0;
        if (s.lay.mode == LAY_ENDLESS) tx = cam.tx + dx, tz = cam.tz + dz;
        int k = (q.z - dz * GN) * GN + q.x - dx * GN;
        const TileEdit* was = s.edits ? s.edits->at(tx, tz) : 0;
        if (tool == T_RESTORE) {
            if (!was || (was->dh.empty() && was->paint.empty())) continue;
            TileEdit& e = touch(tx, tz);
            if (!e.dh.empty()) {
                e.dh[k] *= 1 - q.add;
                if (fabsf(e.dh[k]) < .01f) e.dh[k] = 0;
            }
            if (!e.paint.empty()) {
                u32 a = e.paint[k] >> 24, b = (u32)(a * (1 - q.add));
                e.paint[k] = (e.paint[k] & 0xffffff) | (b < 3 ? 0 : b) << 24;
            }
            continue;
        }
        TileEdit& e = touch(tx, tz);
        if (tool == T_PAINT) {
            if (e.paint.empty()) e.paint.assign(GN * GN, 0);
            e.paint[k] = coat(e.paint[k], packCol(V(paintC[0], paintC[1], paintC[2]), q.add));
        } else {
            if (e.dh.empty()) e.dh.assign(GN * GN, 0);
            e.dh[k] = clampf(e.dh[k] + q.add, -400, 400);
        }
    }
    touched();
    if (s.lay.mode != LAY_ENDLESS) return;
    float far_ = R + 3 * GCELL; // the neighbors share the corners along the border
    for (int b = (int)floorf((c.z - far_) / TILE); b <= (int)floorf((c.z + far_) / TILE); b++)
        for (int a = (int)floorf((c.x - far_) / TILE); a <= (int)floorf((c.x + far_) / TILE); a++)
            if (Live* l = at(cam.tx + a, cam.tz + b)) l->stale = true;
}

// ---- placing and picking
AssetP App::itemAsset() { // what is grown comes out a little different every time
    int v = placeAlike ? 0 : placeN % 6;
    return item.compare(0, 6, "tuned:") ? assetFor(item, &mine, v) : tuned;
}
void App::placeOne(vec3 p) {
    AssetP a = itemAsset();
    float lx, lz;
    int tx, tz;
    if (!a || !tileAt(p.x, p.z, lx, lz, tx, tz)) return;
    for (const Piece& q : a->pieces)
        if (lib().m[q.mesh].big) return say("that Earth is 12.7 km across: look at it by itself, or put the one 1 to 100,000 here");
    Placed q = { a, lx, placeUp, lz, placeTurn * PI / 180, placeSize, V(placeC[0], placeC[1], placeC[2]) };
    u32 r = hash2((int)(lx * 64), (int)(lz * 64), 901 + placeN++) | 1;
    if (placeSpin) q.yaw = rnd01(r) * 2 * PI;
    q.size *= 1 + (rnd01(r) * 2 - 1) * placeVary;
    touch(tx, tz).put.push_back(q);
    lastPut = p;
    touched();
}
const Placed* App::chosen() const {
    if (!sel.on || sel.put < 0 || !s.edits) return 0;
    const TileEdit* e = s.edits->at(sel.tx, sel.tz);
    return e && sel.put < (int)e->put.size() ? &e->put[sel.put] : 0;
}
bool App::pickThing(float mx, float my, vec3* where) {
    vec3 d = ray(mx, my), ground;
    float best = 1e5f;
    if (pickGround(mx, my, ground)) best = len(ground - cam.p) + 1.5f; // not what is behind the hill
    Sel q;
    bool wide_ = s.lay.mode != LAY_PIECE;
    Cut cut = cutOf(s.lay);
    for (int z = wide_ ? -1 : 0; z <= (wide_ ? 1 : 0); z++)
        for (int x = wide_ ? -1 : 0; x <= (wide_ ? 1 : 0); x++) {
            bool en = s.lay.mode == LAY_ENDLESS;
            Live* l = en ? at(cam.tx + x, cam.tz + z) : at(0, 0);
            if (!l) continue;
            const vec3 from = cam.p - V(x * TILE, 0, z * TILE);
            int k = hitPart(*l->see, from, d, best, cut);
            if (k < 0 && l->see != l->d && !q.on) { // a road in blocks is only paint on the ground: feel for the smooth one
                float deep = best + s.lay.block;
                k = hitPart(*l->d, from, d, deep, cut);
                if (k >= 0 && !(l->see->parts[k].bound <= 0)) k = -1;
            }
            if (k < 0 || k >= (int)l->d->parts.size()) continue; // the style put it there: it goes with the style
            const Part& p = l->d->parts[k];
            q.on = true;
            q.tx = l->tx;
            q.tz = l->tz;
            q.x = p.ax;
            q.z = p.az;
            q.r = p.ar;
            q.put = k < (int)l->d->owner.size() ? l->d->owner[k] : -1;
        }
    if (where) *where = cam.p + d * best;
    if (q.on && q.put < -1) { // it is a road
        q.on = false;
        int n = -2 - q.put;
        if (s.edits && n < (int)s.edits->roads.size()) {
            setTool(T_ROAD);
            drawing = false;
            road = n;
            roadStyleQ = s.edits->roads[n]->q;
        } else say("the Roads node made this one. Open Nodes to change it");
    }
    sel = q;
    return q.on;
}
void App::makeMovable() { // something the generator put there becomes something you put there
    if (!sel.on || sel.put >= 0) return;
    Live* l = at(sel.tx, sel.tz);
    if (!l) return;
    TileData only;
    for (size_t i = 0; i < l->d->parts.size(); i++) {
        const Part& p = l->d->parts[i];
        Gone g = { sel.x, sel.z };
        if (sameSpot(p.ax, p.az, g) && (i >= l->d->owner.size() || l->d->owner[i] == -1)) only.parts.push_back(p);
    }
    if (only.parts.empty()) return;
    for (vec3 q : l->d->lamps)
        if ((q.x - sel.x) * (q.x - sel.x) + (q.z - sel.z) * (q.z - sel.z) < 4) only.lamps.push_back(q);
    std::string nm = lib().m[only.parts[0].mesh].name;
    nm = whatName("mesh:" + nm);
    if (only.parts.size() > 5) nm = "building";
    auto a = std::make_shared<Asset>(assetFrom(only, standAt(V(sel.x, l->d->ground(sel.x, sel.z), sel.z), 0, l->d->hang), nm));
    TileEdit& e = touch(sel.tx, sel.tz);
    Gone g = { sel.x, sel.z };
    e.gone.push_back(g);
    Placed p = { a, sel.x, 0, sel.z, 0, 1, V(1, 1, 1) };
    e.put.push_back(p);
    sel.put = (int)e.put.size() - 1;
    touched();
}
void App::removeChosen() {
    if (!sel.on) return;
    if (chosen()) {
        std::vector<Placed>& v = touch(sel.tx, sel.tz).put;
        v.erase(v.begin() + sel.put);
    } else {
        Gone g = { sel.x, sel.z };
        touch(sel.tx, sel.tz).gone.push_back(g);
    }
    endTouch();
    sel.on = false;
}
void App::copyChosen() { // one more, beside it
    if (!sel.on) return;
    makeMovable();
    const Placed* c = chosen();
    if (!c) return;
    Placed q = *c;
    float by = clampf(sel.r * .8f, 1.5f, 60);
    q.x += q.x + by < TILE ? by : -by;
    if (s.lay.mode == LAY_PIECE && !cutOf(s.lay).has(q.x, q.z, 0)) q.x = c->x;
    std::vector<Placed>& v = touch(sel.tx, sel.tz).put;
    v.push_back(q);
    sel.put = (int)v.size() - 1;
    sel.x = q.x;
    endTouch();
}
void App::moveChosen(vec3 p) {
    float lx, lz;
    int tx, tz;
    if (!chosen() || !tileAt(p.x, p.z, lx, lz, tx, tz)) return;
    if (s.lay.mode == LAY_PIECE && !cutOf(s.lay).has(lx, lz, 0)) return;
    if (tx == sel.tx && tz == sel.tz) {
        Placed& q = touch(tx, tz).put[sel.put];
        q.x = lx;
        q.z = lz;
    } else {
        Placed q = *chosen();
        std::vector<Placed>& v = touch(sel.tx, sel.tz).put;
        v.erase(v.begin() + sel.put);
        q.x = lx;
        q.z = lz;
        std::vector<Placed>& n = touch(tx, tz).put;
        n.push_back(q);
        sel.tx = tx;
        sel.tz = tz;
        sel.put = (int)n.size() - 1;
    }
    sel.x = lx;
    sel.z = lz;
    touched();
}

// The left button in the view. True while a tool has hold of it, so that it does not turn the camera too.
bool App::useTool(const Input& in, bool inside, float dt) {
    if (!in.down) {
        endTouch();
        holding = false;
        axis = -1;
    }
    hover = false;
    if (bigEarth(s)) return false; // it is turned with the left button, not dragged about
    if (s.kind) return s.asset ? shapeTool(in, inside) : false;
    if (orbTool(in, inside)) return true;
    if (tool == T_LOOK || !canEdit()) return false;
    hover = (inside || holding) && pickGround(in.x, in.y, hoverP);
    if (tool == T_ROAD) return roadTool(in, inside);
    if (in.pressed && inside) {
        pressX = in.x;
        pressY = in.y;
        if (tool == T_PICK) {
            Sel was = sel;
            bool got = pickThing(in.x, in.y, 0);
            holding = got;
            dragOff = V(0, 0, 0);
            if (got && hover) {
                float ox = s.lay.mode == LAY_ENDLESS ? (sel.tx - cam.tx) * TILE : 0, oz = s.lay.mode == LAY_ENDLESS ? (sel.tz - cam.tz) * TILE : 0;
                dragOff = V(sel.x + ox - hoverP.x, 0, sel.z + oz - hoverP.z);
                if (s.lay.mode == LAY_LOOP) { // the nearest copy
                    dragOff.x -= TILE * floorf(dragOff.x / TILE + .5f);
                    dragOff.z -= TILE * floorf(dragOff.z / TILE + .5f);
                }
            }
            (void)was;
            return holding;
        }
        if (hover) {
            holding = true;
            flatY = hoverP.y;
            if (tool == T_PLACE) placeOne(hoverP);
        }
    }
    if (!holding || !in.down || !hover) return holding;
    if (tool == T_PICK) {
        if (fabsf(in.x - pressX) + fabsf(in.y - pressY) > 5 * k || we) {
            makeMovable();
            moveChosen(hoverP + dragOff);
        }
    } else if (tool == T_PLACE) {
        AssetP a = itemAsset();
        vec3 m = hoverP - lastPut;
        m.y = 0;
        if (placeDrag && a && len(m) > tmax(placeGap, .5f)) placeOne(hoverP);
    } else
        brush(hoverP, tmin(dt, .05f));
    return true;
}

// ---- an object of your own: its pieces in the view
static Xf shapeFrame(bool hang) { return standAt(V(256, hang ? hangtown::CEIL : 0, 256), 0, hang); }
bool App::shapeTool(const Input& in, bool inside) {
    Xf at0 = shapeFrame(s.objHang);
    bool have = piece >= 0 && piece < (int)s.asset->pieces.size();
    if (in.pressed && inside) {
        axis = -1;
        if (have) {
            float L = gizmoSize(), ox, oy;
            Xf m = pieceFrame();
            for (int i = 2; i >= 0; i--) {
                vec3 a = i == 0 ? m.x : i == 1 ? m.y : m.z;
                if (onScreen(m.t + a * L, ox, oy) && fabsf(ox - in.x) < 11 * k && fabsf(oy - in.y) < 11 * k) axis = i;
            }
            if (axis < 0 && gizmo == 0 && onScreen(m.t, ox, oy) && fabsf(ox - in.x) < 9 * k && fabsf(oy - in.y) < 9 * k) axis = 3;
            if (axis >= 0) {
                grabbed = s.asset->pieces[piece];
                pressX = in.x;
                pressY = in.y;
                holding = true;
                return true;
            }
        }
        Live* l = this->at(0, 0);
        float best = 1e5f;
        Cut none = Cut();
        none.on = false;
        int hit = l ? hitPart(*l->see, cam.p, ray(in.x, in.y), best, none) : -1;
        piece = hit >= 0 && hit < (int)l->d->owner.size() ? l->d->owner[hit] : -1;
        return false;
    }
    if (!holding || !have || axis < 0) return holding;
    Piece q = grabbed;
    Xf own = turnXf(q.p, q.yaw * PI / 180, q.pitch * PI / 180, q.roll * PI / 180);
    vec3 world = mul(at0, q.p);
    if (axis == 3) { // over the ground, at the height it has
        vec3 a = ray(pressX, pressY), b = ray(in.x, in.y);
        float ta = (world.y - cam.p.y) / a.y, tb = (world.y - cam.p.y) / b.y;
        if (ta > 0 && tb > 0 && tb < 2000) {
            vec3 m = b * tb - a * ta;
            q.p += V(dot(m, at0.x), 0, dot(m, at0.z));
        }
    } else {
        vec3 a = axis == 0 ? V(1, 0, 0) : axis == 1 ? V(0, 1, 0) : V(0, 0, 1);
        if (gizmo == 2) a = axis == 0 ? own.x : axis == 1 ? own.y : own.z;
        float x0, y0, x1, y1, L = gizmoSize();
        vec3 dir = rot(at0, a);
        if (onScreen(world, x0, y0) && onScreen(world + dir * L, x1, y1)) {
            float ex = x1 - x0, ey = y1 - y0, n = tmax(ex * ex + ey * ey, 16.0f), t = ((in.x - pressX) * ex + (in.y - pressY) * ey) / n * L; // meters along it
            if (gizmo == 0) q.p += a * t;
            else if (gizmo == 1) {
                float turn = ((in.x - pressX) - (in.y - pressY)) * .5f;
                (axis == 0 ? q.pitch : axis == 1 ? q.yaw : q.roll) += turn;
            } else {
                float* sc = axis == 0 ? &q.s.x : axis == 1 ? &q.s.y : &q.s.z;
                *sc = tmax(.02f, *sc * tmax(.02f, 1 + t / L));
            }
        }
    }
    if (snap || in.ctrl) {
        auto r = [](float v, float st) { return floorf(v / st + .5f) * st; };
        if (gizmo == 0) q.p = V(r(q.p.x, .25f), r(q.p.y, .25f), r(q.p.z, .25f));
        if (gizmo == 1) q.yaw = r(q.yaw, 15), q.pitch = r(q.pitch, 15), q.roll = r(q.roll, 15);
        if (gizmo == 2) q.s = V(tmax(.25f, r(q.s.x, .25f)), tmax(.25f, r(q.s.y, .25f)), tmax(.25f, r(q.s.z, .25f)));
    }
    if (memcmp((void*)&q, (const void*)&s.asset->pieces[piece], sizeof q)) editAsset([&](Asset& a) { a.pieces[piece] = q; });
    return true;
}
Xf App::pieceFrame() const { // where the handles of the chosen piece go
    const Piece& q = s.asset->pieces[piece];
    Xf at0 = shapeFrame(s.objHang), own = xfIdent();
    if (gizmo == 2) own = turnXf(V(0, 0, 0), q.yaw * PI / 180, q.pitch * PI / 180, q.roll * PI / 180);
    own.t = q.p;
    return mul(at0, own);
}
float App::gizmoSize() const { return tmax(.3f, len(pieceFrame().t - cam.p) * .17f); }
template <class F> void App::editAsset(F f) {
    auto a = std::make_shared<Asset>(*s.asset);
    f(*a);
    s.asset = a;
    changed();
}
template <class F> void App::editGraph(F f, bool grows) {
    auto g = std::make_shared<Graph>(s.graph ? *s.graph : Graph());
    f(*g);
    bool same = sketchOf == s.graph;
    s.graph = g;
    if (grows) changed();
    else if (same) sketchOf = g; // only moved about on the board
}

// Rings, ghosts and frames in the view, once the camera is known.
void App::marks() {
    orbMarks();
    if (s.kind) {
        if (bigEarth(s)) return;
        if (s.asset && piece >= 0 && piece < (int)s.asset->pieces.size()) {
            Live* l = at(0, 0);
            for (size_t i = 0; l && i < l->d->parts.size() && i < l->d->owner.size(); i++) {
                if (l->d->owner[i] != piece) continue;
                const Part& p = l->d->parts[i];
                Xf m = partXf(p);
                grow::Verts d = grow::vertsOf(p.mesh);
                vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo;
                for (u32 q = 0; q < d.n; q++) {
                    const float* v = d.p[q].p;
                    lo = V(tmin(lo.x, v[0]), tmin(lo.y, v[1]), tmin(lo.z, v[2]));
                    hi = V(tmax(hi.x, v[0]), tmax(hi.y, v[1]), tmax(hi.z, v[2]));
                }
                auto c = [&](int j) { return mul(m, V(j & 1 ? hi.x : lo.x, j & 2 ? hi.y : lo.y, j & 4 ? hi.z : lo.z)) - f.view.cam; };
                for (int a = 0; a < 8; a++)
                    for (int b = 1; b < 8; b <<= 1)
                        if (!(a & b)) fxLine(f.fx, c(a), c(a | b), tmax(.004f, dot(c(a), f.view.f) * .0014f), V(MARK.r, MARK.g, MARK.b), 1);
            }
        }
        return;
    }
    if (!canEdit()) return;
    float side = s.hang() ? -1.0f : 1.0f;
    auto ring = [&](vec3 c, float r, vec3 col) {
        vec3 last = V(0, 0, 0);
        for (int i = 0; i <= 64; i++) {
            float a = 2 * PI * i / 64, y = c.y;
            vec3 p = V(c.x + cosf(a) * r, 0, c.z + sinf(a) * r);
            groundAt(p.x, p.z, y);
            p.y = y + side * .25f;
            p = p - f.view.cam;
            float z = dot(p, f.view.f);
            if (i && z > .3f && dot(last, f.view.f) > .3f) fxLine(f.fx, last, p, tmax(.03f, z * .0022f), col, 1);
            last = p;
        }
    };
    vec3 mk = V(MARK.r, MARK.g, MARK.b);
    if (sel.on && tool == T_PICK) {
        float ox = s.lay.mode == LAY_ENDLESS ? (sel.tx - cam.tx) * TILE : 0, oz = s.lay.mode == LAY_ENDLESS ? (sel.tz - cam.tz) * TILE : 0, y = 0;
        if (s.lay.mode == LAY_LOOP) { // round the copy nearest to where you look
            ox = TILE * floorf((cam.aim().x - sel.x) / TILE + .5f);
            oz = TILE * floorf((cam.aim().z - sel.z) / TILE + .5f);
        }
        groundAt(sel.x + ox, sel.z + oz, y);
        ring(V(sel.x + ox, y, sel.z + oz), clampf(sel.r * .7f, .6f, 40), mk);
    }
    if (tool == T_ROAD) roadMarks();
    if (!hover) return;
    if (tool >= T_RAISE && tool <= T_RESTORE) {
        ring(hoverP, brushR, mk);
        if (brushSoft > .05f && brushSoft < .98f) ring(hoverP, brushR * (1 - brushSoft), mk * .6f);
    }
    if (tool == T_PLACE && !holding) {
        AssetP a = itemAsset();
        if (!a) return;
        TileData t;
        t.hang = s.hang();
        stamp(*a, standAt(hoverP + V(0, placeUp * side, 0), placeTurn * PI / 180, t.hang), placeSize, V(placeC[0], placeC[1], placeC[2]), 0, t);
        for (const Part& p : t.parts) {
            Xf m = partXf(p);
            Inst q = { { m.x.x, m.y.x, m.z.x, m.t.x, m.x.y, m.y.y, m.z.y, m.t.y, m.x.z, m.y.z, m.z.z, m.t.z }, { p.tint.x, p.tint.y, p.tint.z, 1 }, { (float)p.mat, 0, p.tex, p.seed } };
            f.add(p.mesh, q);
        }
        ring(hoverP, tmax(.6f, a->reach() * placeSize * .7f), mk);
    }
}

// ---- lists to choose from, on top of everything else
void App::openPop(float x, float y, std::vector<PopCol> cols, std::function<void(int)> f1) {
    pop.on = true;
    pop.fresh = true;
    pop.wide = 128;
    pop.x = x;
    pop.y = y;
    pop.mx = ui.in.x;
    pop.my = ui.in.y;
    pop.cols.clear();
    pop.find.clear();
    pop.at = -1;
    pop.atCol = 0;
    pop.tell = nullptr;
    pop.pick = f1;
    for (PopCol& c : cols) // long ones go on in the next column
        for (size_t i = 0; i < c.items.size(); i += 22) {
            PopCol q;
            q.name = i ? "" : c.name;
            q.fam = c.fam;
            q.items.assign(c.items.begin() + i, c.items.begin() + tmin(c.items.size(), i + 22));
            pop.cols.push_back(q);
        }
}
static const Col FAM[F_COUNT] = { hex(0x2F6C82), hex(0x57704A), hex(0x8A6A2C), hex(0x7C2A55), hex(0x4B4A8C), hex(0x8C4A2E), hex(0x2E6B6B) };
static std::string small_(std::string t) {
    for (char& c : t) c = (char)tolower(c);
    return t;
}
void App::drawPop() {
    const float K = k, cw = pop.wide * K, rh = 19 * K;
    size_t rows = 1, all = 0;
    for (const PopCol& c : pop.cols) rows = tmax(rows, c.items.size()), all += c.items.size();
    const bool search = all > 12;
    const float top = (search ? 54 : 26) * K, foot = pop.tell ? 66 * K : 0;
    const float w1 = tmax(cw * pop.cols.size(), pop.tell ? 340 * K : 0) + 12 * K, h1 = top + rh * rows + 6 * K + foot;
    const float x = clampf(pop.x, 4 * K, tmax(4 * K, W - w1 - 4 * K)), y = clampf(pop.y, 4 * K, tmax(4 * K, H - h1 - 4 * K));
    bool typed = false;
    if (search)
        for (int c : ui.in.chars) {
            if (c == 8 && !pop.find.empty()) pop.find.pop_back(), typed = true;
            if (((c > 32 && c < 127) || (c == 32 && !pop.find.empty())) && pop.find.size() < 24) pop.find += (char)c, typed = true;
        }
    std::vector<PopCol> found;
    if (!pop.find.empty()) { // whatever it is in: a name that starts with it first, then a word in one, then any part, then what is said about them
        const std::string f1 = small_(pop.find);
        std::vector<std::pair<int, std::pair<int, int>>> hits;
        for (size_t c = 0; c < pop.cols.size(); c++)
            for (size_t i = 0; i < pop.cols[c].items.size(); i++) {
                const std::string n = small_(pop.cols[c].items[i].first);
                const size_t p = n.find(f1);
                int rank = p == 0 ? 0 : n.find(" " + f1) != std::string::npos ? 1 : p != std::string::npos ? 2 : -1;
                if (rank < 0 && f1.size() > 2 && pop.tell && small_(pop.tell(pop.cols[c].items[i].second)).find(f1) != std::string::npos) rank = 3;
                if (rank >= 0) hits.push_back(std::make_pair(rank, std::make_pair((int)c, (int)i)));
            }
        std::stable_sort(hits.begin(), hits.end(), [](const std::pair<int, std::pair<int, int>>& a, const std::pair<int, std::pair<int, int>>& b) { return a.first < b.first; });
        for (size_t i = 0; i < hits.size(); i++) {
            if (i % rows == 0) found.push_back(PopCol());
            const std::pair<int, int> h = hits[i].second;
            found.back().fams.push_back(pop.cols[h.first].fam);
            found.back().items.push_back(pop.cols[h.first].items[h.second]);
        }
    }
    const std::vector<PopCol>& cols = pop.find.empty() ? pop.cols : found;
    if (typed) pop.atCol = 0, pop.at = pop.find.empty() || found.empty() ? -1 : 0;
    if (!cols.empty()) { // the arrows
        const int d = ui.in.key(VK_DOWN) - ui.in.key(VK_UP), e = ui.in.key(VK_RIGHT) - ui.in.key(VK_LEFT), n = (int)cols.size();
        if ((d || e) && pop.at < 0) pop.at = pop.atCol = 0;
        else if (d) {
            pop.at += d;
            if (pop.at < 0) pop.atCol = (pop.atCol + n - 1) % n, pop.at = (int)cols[pop.atCol].items.size() - 1;
            else if (pop.at >= (int)cols[pop.atCol].items.size()) pop.atCol = (pop.atCol + 1) % n, pop.at = 0;
        } else if (e) {
            pop.atCol = (pop.atCol + n + e) % n;
            pop.at = tmin(pop.at, (int)cols[pop.atCol].items.size() - 1);
        }
    }
    ui.noClip();
    ui.rect(x + 3 * K, y + 3 * K, w1, h1, INK, .25f);
    ui.rect(x, y, w1, h1, PANEL);
    ui.frame(x, y, w1, h1, K, INK);
    if (search) {
        ui.rect(x + 6 * K, y + 6 * K, w1 - 12 * K, 22 * K, WHITE);
        ui.frame(x + 6 * K, y + 6 * K, w1 - 12 * K, 22 * K, K, pop.find.empty() ? RULE : MARK);
        ui.write(x + 13 * K, ui.mid(y + 6 * K, 22 * K, BODY), pop.find.empty() ? "type to find one" : pop.find + "_", BODY, pop.find.empty() ? SOFT : INK);
        if (!pop.find.empty() && found.empty()) ui.write(x + 12 * K, y + top + 13 * K, "nothing like that in here", BODY, SOFT);
    }
    int got = -1;
    const bool moved = ui.in.x != pop.mx || ui.in.y != pop.my;
    pop.mx = ui.in.x;
    pop.my = ui.in.y;
    for (size_t c = 0; c < cols.size(); c++) {
        float px = x + 6 * K + c * cw;
        ui.write(px + 6 * K, y + top - 8 * K, cols[c].name, BODY, SOFT, 0, cw - 8 * K);
        for (size_t i = 0; i < cols[c].items.size(); i++) {
            float py = y + top + i * rh;
            if (ui.over(px, py, cw, rh) && (moved || (pop.at < 0 && pop.find.empty()))) pop.at = (int)i, pop.atCol = (int)c;
            const bool o = pop.at == (int)i && pop.atCol == (int)c;
            if (o) ui.rect(px, py, cw, rh, INK);
            const int fam = cols[c].fams.empty() ? cols[c].fam : cols[c].fams[i];
            if (fam >= 0) ui.rect(px, py + 3 * K, 3 * K, rh - 6 * K, FAM[fam]);
            ui.write(px + 7 * K, ui.mid(py, rh, BODY), cols[c].items[i].first, BODY, o ? WHITE : INK, 0, cw - 11 * K);
            if (ui.hit("pop" + std::to_string(c) + "_" + std::to_string(i), px, py, cw, rh)) got = cols[c].items[i].second;
            ui.name("item", cols[c].items[i].first);
        }
    }
    const bool there = pop.atCol < (int)cols.size() && pop.at >= 0 && pop.at < (int)cols[pop.atCol].items.size();
    if (there && ui.in.key(VK_RETURN)) got = cols[pop.atCol].items[pop.at].second;
    if (pop.tell) {
        float ty = y + h1 - foot + 14 * K;
        ui.rect(x + 6 * K, y + h1 - foot, w1 - 12 * K, K, RULE);
        ui.clip(x, y, w1, h1 - 2 * K);
        ui.wrap(x + 12 * K, ty, w1 - 24 * K, there ? pop.tell(cols[pop.atCol].items[pop.at].second) : "Arrows and Enter choose too.", SMALL, there ? INK : SOFT, 13 * K);
        ui.noClip();
    }
    bool away = ui.in.pressed && !ui.over(x, y, w1, h1);
    if (got >= 0) {
        pop.on = false;
        auto f1 = pop.pick;
        f1(got);
    } else if ((away && !pop.fresh) || ui.in.key(VK_ESCAPE))
        pop.on = false;
    if (!ui.in.down) pop.fresh = false;
}
void App::choosePiece(float x, float y, std::function<void(std::string)> f1, bool meshesOnly) {
    static const char* const G[3] = { "shapes", "plants", "stones and things" };
    std::vector<PopCol> cols(3);
    std::vector<std::string> what;
    for (int g = 0; g < 3; g++) cols[g].name = G[g];
    for (const plants::Info& i : plants::INFO) {
        cols[i.group].items.push_back(std::make_pair(std::string(i.name), (int)what.size()));
        what.push_back(std::string("mesh:") + i.mesh);
    }
    PopCol grown;
    grown.name = "grown from knobs";
    for (const grow::Preset& p : grow::PRESETS) {
        grown.items.push_back(std::make_pair(std::string(p.name), (int)what.size()));
        what.push_back(meshesOnly ? "mesh:" + grow::nameOf(grow::madeOf(p)) : std::string("grown:") + p.name);
    }
    cols.insert(cols.begin(), grown);
    if (!meshesOnly) {
        PopCol h, m;
        h.name = "hangtown";
        for (int i = 0; i < hangtown::O_COUNT; i++) {
            h.items.push_back(std::make_pair(std::string(hangtown::object(i).name), (int)what.size()));
            what.push_back(std::string("object:") + hangtown::object(i).name);
        }
        m.name = "yours";
        for (const AssetP& a : mine) {
            m.items.push_back(std::make_pair(a->name, (int)what.size()));
            what.push_back("asset:" + a->name);
        }
        cols.push_back(h);
        if (!mine.empty()) cols.insert(cols.begin(), m);
    }
    openPop(x, y, cols, [what, f1](int i) { f1(what[i]); });
}
static std::string whatName(const std::string& w) {
    size_t c = w.find(':');
    std::string n = c == std::string::npos ? w : w.substr(c + 1);
    if (!w.compare(0, 5, "mesh:"))
        for (const plants::Info& i : plants::INFO)
            if (n == i.mesh) return i.name;
    return grow::label(n);
}

// ---- the board of nodes
static const float NW = 152, NH = 90, OUT_Y = 54;
static float dotY(int type, int slot) { return NODES[type].nIn > 3 ? 27 + slot * 14.0f : 33 + slot * 20.0f; } // from the top of the node
static tracks::Router routerFor(const Graph& g) {
    tracks::Router r;
    for (const Node& q : g.n) r.boxes.push_back({ q.x, q.y, q.x + NW, q.y + NH });
    r.prepare();
    return r;
}
// The way of every wire: node * NI + the place it goes into. square: as they were, with their corners. keep: those that still fit stay
static std::vector<tracks::Path> waysOf(const Graph& g, int style, std::vector<tracks::Path>* square = 0, bool keep = false) {
    std::vector<tracks::Path> o(g.n.size() * NI);
    keep = keep && square && square->size() == o.size();
    std::vector<std::pair<float, int>> all;
    for (int i = 0; i < (int)g.n.size(); i++)
        for (int s = 0; s < NODES[g.n[i].type].nIn; s++)
            if (g.n[i].in[s] >= 0) {
                const Node &a = g.n[g.n[i].in[s]], &b = g.n[i];
                all.push_back(std::make_pair(fabsf(b.x - a.x - NW) + fabsf(b.y + dotY(b.type, s) - a.y - OUT_Y), i * NI + s));
            }
    std::sort(all.begin(), all.end()); // the short ones go straight there, the long ones find their way round them
    tracks::Router r = routerFor(g);
    for (int fresh = keep ? 0 : 1; fresh < 2; fresh++)
        for (auto& w : all) {
            const int i = w.second / NI, s = w.second % NI, a = g.n[i].in[s];
            const tracks::Pt from = { g.n[a].x + NW, g.n[a].y + OUT_Y }, to = { g.n[i].x, g.n[i].y + dotY(g.n[i].type, s) };
            tracks::Path& p = o[w.second];
            if (!fresh) {
                const tracks::Path& q = (*square)[w.second];
                if (q.size() < 2 || fabsf(q[0].x - from.x) + fabsf(q[0].y - from.y) + fabsf(q.back().x - to.x) + fabsf(q.back().y - to.y) > .05f) continue;
                p = q;
            } else if (p.empty()) p = r.route(from, to, a, a, i);
            else continue;
            r.lay(p, a);
        }
    if (square) *square = o;
    if (style == tracks::SUBWAY)
        for (tracks::Path& p : o)
            if (p.size() > 2) p = r.cut(p);
    return o;
}
void App::layWires(const Graph& g) {
    if (wires == tracks::CURVED) return;
    std::vector<float> now = { (float)wires };
    for (const Node& q : g.n) {
        now.push_back(q.x), now.push_back(q.y), now.push_back((float)q.type);
        for (int a : q.in) now.push_back((float)a);
    }
    const bool held = ui.active == "node" && ui.in.down; // while a node is dragged only its own wires move, the others wait until it is let go
    if (now == waysFor && (held || !waysRough)) return;
    ways = waysOf(g, wires, &square, held);
    waysRough = held;
    waysFor.swap(now);
}
void App::setWires(int i) { // it stays like that the next time
    wires = i;
    saveCfg();
}
void App::saveCfg() {
    if (g_test) return;
    if (FILE* f1 = open_(g_dir + "ggscapes.cfg", "w")) {
        fprintf(f1, "wires=%s\n", tracks::NAMES[wires]);
        fprintf(f1, "look=%d\ntaa=%d\ncurve=%s\n", lk.on, lk.taa, CURVES[lk.curve]);
        fprintf(f1, "ai_serve=%d\nai_sees=%d\nai_pace=%d\nai_who=%d\n", aic.serve, aic.sees, aic.pace, aic.who);
        for (int i = 0; i < AI_WHO; i++) {
            const std::string* const v[3] = { &aic.url[i], &aic.model[i], &aic.key[i] };
            static const char* const N[3] = { "url", "model", "key" };
            for (int q = 0; q < 3; q++)
                if (!v[q]->empty()) fprintf(f1, "ai_%s%d=%s\n", N[q], i, q == 2 ? wire::lock(*v[q]).c_str() : v[q]->c_str());
        }
        for (int k = 0; k < LK_N; k++) fprintf(f1, "%s=%g\n", LOOK_KNOBS[k].key, lk.v[k]);
        fclose(f1);
    }
}
void App::loadWires() {
    FILE* f1 = open_(g_dir + "ggscapes.cfg", "r");
    if (!f1) return;
    char ln[8192];
    while (fgets(ln, sizeof ln, f1)) {
        ln[strcspn(ln, "\r\n")] = 0;
        char* to = strchr(ln, '=');
        const std::string key(ln, to ? to - ln : 0);
        if (key == "ai_serve") aic.serve = atoi(to + 1) != 0;
        if (key == "ai_sees") aic.sees = atoi(to + 1) != 0;
        if (key == "ai_pace") aic.pace = tmax(0, tmin(2, atoi(to + 1)));
        if (key == "ai_who") aic.who = tmax(0, tmin(AI_WHO - 1, atoi(to + 1)));
        for (int i = 0; i < AI_WHO; i++) {
            const std::string n = std::to_string(i);
            if (key == "ai_url" + n) aic.url[i] = to + 1;
            if (key == "ai_model" + n) aic.model[i] = to + 1;
            if (key == "ai_key" + n) aic.key[i] = wire::unlock(to + 1);
        }
        if (key == "look") lk.on = atoi(to + 1) != 0;
        if (key == "taa") lk.taa = atoi(to + 1) != 0;
        for (int i = 0; i < CURVE_N; i++)
            if (key == "curve" && !strcmp(to + 1, CURVES[i])) lk.curve = i;
        for (int i = 0; i < LK_N; i++)
            if (key == LOOK_KNOBS[i].key) lk.v[i] = clampf((float)atof(to + 1), LOOK_KNOBS[i].lo, LOOK_KNOBS[i].hi);
        for (int i = 0; i < tracks::STYLES; i++)
            if (!strncmp(ln, "wires=", 6) && !strncmp(ln + 6, tracks::NAMES[i], strlen(tracks::NAMES[i]))) wires = i;
    }
    lkWas = lk;
    fclose(f1);
}
void App::wiresMenu(float mx, float my) {
    PopCol c;
    c.name = "how the wires run";
    for (int i = 0; i < tracks::STYLES; i++) c.items.push_back(std::make_pair(std::string(tracks::NAMES[i]), i));
    openPop(mx, my, { c }, [this](int i) { setWires(i); });
    pop.wide = 170;
}
void App::sketches() {
    Job j;
    if (w.take(j, 2)) {
        sketching = false;
        int n = tmin((int)j.s.graph->n.size(), 32 * 20);
        if (n) r.putAtlas(0, SKETCH_Y, SK, SK, 32, n, j.px.data());
        ranges = j.range;
        sketched = true;
    }
    if (s.kind || !s.graph || !nodes || sketching) return;
    int tx = s.lay.mode == LAY_ENDLESS ? cam.tx : 0, tz = s.lay.mode == LAY_ENDLESS ? cam.tz : 0;
    if (sketchOf == s.graph && sketchSeed == s.land.seed && sketchMode == s.lay.mode && sketchX == tx && sketchZ == tz && sketchSky == skyUse(s)) return;
    sketchSky = skyUse(s);
    if (!sketchOf || sketchOf->n.size() != s.graph->n.size()) sketched = false;
    sketchOf = s.graph;
    sketchSeed = s.land.seed;
    sketchMode = s.lay.mode;
    sketchX = tx;
    sketchZ = tz;
    j.kind = 2;
    j.version = 0;
    j.tx = tx;
    j.tz = tz;
    j.slot = -1;
    j.s = s;
    j.out.reset();
    sketching = true;
    w.add(j);
}
void App::fitBoard(bool chosen) {
    if (!s.graph || s.graph->n.empty()) return;
    regroup();
    chosen = chosen && !group.empty();
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
    for (size_t i = 0; i < s.graph->n.size(); i++) {
        if (chosen && !inGroup((int)i)) continue;
        const Node& q = s.graph->n[i];
        x0 = tmin(x0, q.x);
        x1 = tmax(x1, q.x + NW);
        y0 = tmin(y0, q.y);
        y1 = tmax(y1, q.y + NH);
    }
    boardX = (x0 + x1) * .5f;
    boardY = (y0 + y1) * .5f;
    boardZ = clampf(tmin(boardW / k / (x1 - x0 + 40), (boardH / k - 34) / (y1 - y0 + 24)), .42f, 1);
}
// ---- choosing several, and what can be done with them
void App::regroup() { // node is set from many places: whoever chose one there chose only that one
    const size_t n = s.graph ? s.graph->n.size() : 0;
    if (node >= (int)n) node = -1;
    if (node == groupOf && n == groupN) return;
    group.clear();
    if (node >= 0) group.push_back(node);
    groupOf = node;
    groupN = n;
}
bool App::inGroup(int i) const { return std::find(group.begin(), group.end(), i) != group.end(); }
void App::choose(int i, bool more) {
    regroup();
    if (!more) group.clear();
    if (i >= 0) {
        auto it = std::find(group.begin(), group.end(), i);
        if (it == group.end()) group.push_back(i);
        else group.erase(it);
    }
    node = groupOf = group.empty() ? -1 : group.back();
}
void App::chooseAll() {
    choose(-1, false);
    for (int i = 0; i < (int)s.graph->n.size(); i++) choose(i, true);
}
void App::chooseAlong(bool up) { // everything that feeds them, or everything they feed
    regroup();
    const Graph& g = *s.graph;
    for (size_t had = 0; had != group.size();) {
        had = group.size();
        for (int i = 0; i < (int)g.n.size(); i++)
            for (int a : g.n[i].in)
                if (a >= 0 && inGroup(up ? i : a) && !inGroup(up ? a : i)) choose(up ? a : i, true);
    }
}
void App::switchGroup() {
    regroup();
    if (!s.graph || group.empty()) return;
    bool any = false;
    for (int i : group) any = any || (!s.graph->n[i].off && s.graph->n[i].type != N_WORLD);
    editGraph([&](Graph& g) {
        for (int i : group)
            if (g.n[i].type != N_WORLD) g.n[i].off = any;
    });
}
void App::rename() {
    if (!s.graph || node < 0) return;
    choose(node, false);
    scrollR = 0;
    ui.next = "nlabel" + std::to_string(node);
    ui.nextText = s.graph->n[node].label;
}
static void settleIn(Graph& g, size_t first) { // new ones go down until they lie on none of the others
    for (int go = 0; go < 60; go++) {
        float down = 0;
        for (size_t i = first; i < g.n.size(); i++)
            for (size_t j = 0; j < first; j++)
                if (fabsf(g.n[i].x - g.n[j].x) < NW + 6 && fabsf(g.n[i].y - g.n[j].y) < NH + 6) down = tmax(down, g.n[j].y + NH + 14 - g.n[i].y);
        if (down <= 0) return;
        for (size_t i = first; i < g.n.size(); i++) g.n[i].y += down;
    }
}
static void wedge(Graph& g, int a, int me, int to) { // it went in between those two: whatever is further right makes room
    const float from = g.n[a].x + NW + 20, edge = g.n[to].x;
    if (edge <= g.n[a].x) return;
    g.n[me].x = tmax(from, tmin(g.n[me].x, edge - NW - 20));
    const float need = g.n[me].x + NW + 20 - edge;
    for (int i = 0; i < (int)g.n.size() && need > 0; i++)
        if (i != me && g.n[i].x > edge - 1) g.n[i].x += need;
}
Lift App::lift() {
    Lift c;
    regroup();
    if (!s.graph) return c;
    std::vector<int> o = group;
    std::sort(o.begin(), o.end());
    for (int i : o)
        if (s.graph->n[i].type != N_WORLD) c.n.push_back(s.graph->n[i]), c.from.push_back(i);
    for (const Node& q : s.graph->n) c.kinds.push_back(q.type);
    c.own = s.graph->own;
    return c;
}
void App::putDown(const Lift& c, float dx, float dy) {
    if (c.n.empty() || !s.graph) return;
    const int first = (int)s.graph->n.size();
    editGraph([&](Graph& g) {
        for (Node q : c.n) {
            q.x += dx, q.y += dy;
            for (int& i : q.in) {
                if (i < 0) continue;
                auto it = std::find(c.from.begin(), c.from.end(), i);
                if (it != c.from.end()) i = first + (int)(it - c.from.begin()); // a wire between two of them
                else if (i >= first || i >= (int)c.kinds.size() || g.n[i].type != c.kinds[i]) i = -1; // from outside: only if that is still there
            }
            for (const std::string* w2 : { &q.what, &q.into })
                for (const AssetP& a : c.own) {
                    bool has = w2->compare(0, 6, "asset:") || a->name != w2->substr(6);
                    for (const AssetP& b : g.own) has = has || b->name == a->name;
                    if (!has) g.own.push_back(a);
                }
            g.n.push_back(q);
        }
        settleIn(g, first);
    });
    choose(-1, false);
    for (int i = first; i < (int)s.graph->n.size(); i++) choose(i, true);
}
void App::copyNodes() { putDown(lift(), 24, NH + 14); }
void App::deleteNode() {
    regroup();
    if (!s.graph || group.empty()) return;
    std::vector<int> o = group;
    std::sort(o.rbegin(), o.rend());
    choose(-1, false);
    editGraph([&](Graph& g) {
        for (int i : o)
            if (o.size() == 1 || g.n[i].type != N_WORLD) g.erase(i);
    });
}
bool App::join(int from, int to, int slot) {
    const Graph& g = *s.graph;
    Graph test = g;
    if (test.plug(from, to, slot)) {
        editGraph([&](Graph& e) { e.plug(from, to, slot); });
        choose(to, false);
        return true;
    }
    if (test.weave(from, to, slot) >= 0) { // it closes a circle
        editGraph([&](Graph& e) { e = test; });
        choose((int)test.n.size() - 1, false);
        say("that closes a circle, so there is a Round again node in it now: it says how often they go round");
        return true;
    }
    const bool thing = NODES[g.n[from].type].fam == F_THING;
    say(!NODES[g.n[to].type].nIn ? "nothing can be plugged into that one" : !feeds(g.n[from].type) ? "nothing comes out of that one" : thing != wantsThing(g.n[to].type, slot) ? (thing ? "that wants a number, and this is a thing" : "a thing goes in there, not a number") : ends(NODES[g.n[from].type].fam) && g.n[to].type != N_NEAR ? "put a Near node in between: it says how far away those are" : "that one cannot follow itself");
    return false;
}
void App::nodeMenu(float mx, float my) {
    regroup();
    if (group.empty()) return;
    const Node q = s.graph->n[node];
    const bool one = group.size() == 1, world = one && q.type == N_WORLD;
    PopCol c;
    c.name = one ? std::string(q.title()) : std::to_string(group.size()) + " nodes";
    auto add = [&](const char* t, int i) { c.items.push_back(std::make_pair(std::string(t), i)); };
    if (!world) add("Duplicate", 0), add(q.off ? "Switch on" : "Switch off", 1);
    if (one) add("Rename", 2);
    if (one && shineNode(node) >= 0) add(shine ? "Stop showing it on the land" : "Show it on the land", 3);
    add("Pull its wires off", 4);
    add("Numbers back to the start", 5);
    add("Choose all that leads to it", 6);
    add("Choose all it leads to", 7);
    add("Look at it", 8);
    add("Delete", 9);
    openPop(mx, my, { c }, [this](int a) {
        regroup();
        if (!s.graph || group.empty()) return;
        if (a == 0) copyNodes();
        else if (a == 1) switchGroup();
        else if (a == 2) rename();
        else if (a == 3) shine = !shine;
        else if (a == 6 || a == 7) chooseAlong(a == 6);
        else if (a == 8) fitBoard(true);
        else if (a == 9) deleteNode();
        else
            editGraph([&](Graph& g) {
                for (int i : group) {
                    if (a == 5) memcpy(g.n[i].v, NODES[g.n[i].type].def, sizeof g.n[i].v);
                    else
                        for (int& w2 : g.n[i].in) w2 = -1;
                }
                if (a == 4)
                    for (Node& q1 : g.n)
                        for (int& w2 : q1.in)
                            if (w2 >= 0 && inGroup(w2)) w2 = -1;
            });
    });
    pop.wide = 190;
}
void App::wireMenu(float mx, float my, int to, int slot) {
    const float gx = (mx - boardPX) / (boardZ * k) + boardX, gy = (my - boardPY) / (boardZ * k) + boardY;
    PopCol c;
    c.name = "this wire";
    c.items = { { "Put a node in between", 0 }, { "Take it out", 1 }, { "Curved, Manhattan, Subway...", 2 } };
    openPop(mx, my, { c }, [=](int a) {
        if (a == 2) {
            wiresMenu(mx, my);
            return;
        }
        if (!s.graph || to >= (int)s.graph->n.size()) return;
        if (a) editGraph([&](Graph& g) { g.n[to].in[slot] = -1; });
        else if (s.graph->n[to].in[slot] >= 0) addNodeMenu(mx, my, gx - NW * .5f, gy - NH * .5f, s.graph->n[to].in[slot], to, slot);
    });
    pop.wide = 200;
}

// ---- a node on the land: what it gives, as a color
int App::shineNode(int i) const { // the one whose numbers are shown for it, or -1
    if (!s.graph || i < 0 || i >= (int)s.graph->n.size()) return -1;
    const std::vector<Node>& n = s.graph->n;
    if (ends(NODES[n[i].type].fam)) { // it gives nothing, so what tells it where
        if (!NODES[n[i].type].nIn || wantsThing(n[i].type, 0)) return -1;
        i = n[i].in[0];
    }
    return i < 0 || NODES[n[i].type].fam == F_THING || ends(NODES[n[i].type].fam) ? -1 : i;
}
static const vec3 SHINE_LO = { .08f, .17f, .38f }, SHINE_HI = { 1, .84f, .36f };
GraphP App::shineGraph() const { // the same land under one more coat of paint, with nothing standing on it
    if (!s.graph || lit >= (int)s.graph->n.size()) return s.graph;
    auto g = std::make_shared<Graph>(*s.graph);
    std::vector<char> used(g->n.size(), 0);
    for (const Node& q : g->n)
        for (int i : q.in)
            if (i >= 0) used[i] = 1;
    for (size_t i = 0; i < used.size(); i++)
        if (!used[i] && (isStand(g->n[i].type) || g->n[i].type == N_LIFE)) g->n[i].off = true;
    Node l = newNode(N_LEVELS), p = newNode(N_PAINT);
    l.v[0] = litLo;
    l.v[1] = tmax(litHi, litLo + 1e-3f);
    l.in[0] = lit;
    memcpy(p.v, &SHINE_LO, 12);
    memcpy(p.v + 3, &SHINE_HI, 12);
    p.v[6] = 1;
    p.v[7] = 0;
    p.v[8] = 99;
    p.in[1] = (int)g->n.size();
    g->n.push_back(l);
    g->n.push_back(p);
    return g;
}
void App::shineTick() {
    if (baked || s.baked) {
        lit = -1;
        return;
    }
    const int now = shine && nodes && panels && !s.kind ? shineNode(node) : -1;
    bool news = now != lit;
    if (now >= 0 && sketched && sketchOf == s.graph && now < (int)ranges.size() && (news || litOf != s.graph)) {
        const vec3 r = ranges[now];
        litOf = s.graph;
        if (news || fabsf(r.x - litLo) + fabsf(r.y - litHi) > .06f * tmax(litHi - litLo, .001f)) litLo = r.x, litHi = r.y, news = true;
    }
    if (!news) return;
    lit = now;
    changed();
}
void App::tipBox(float x, float top, float bottom, const std::string& head, const std::string& text) {
    const float K = k, w1 = 256 * K;
    float h1 = 0;
    ui.wrap(0, h1, w1 - 16 * K, text, SMALL, INK, 13 * K, false);
    h1 += 32 * K;
    float y = bottom + 6 * K;
    if (y + h1 > H - 4 * K) y = tmax(4 * K, top - 6 * K - h1);
    x = clampf(x, 4 * K, W - w1 - 4 * K);
    ui.noClip();
    ui.rect(x + 2 * K, y + 2 * K, w1, h1, INK, .25f);
    ui.rect(x, y, w1, h1, WHITE);
    ui.frame(x, y, w1, h1, K, INK);
    ui.write(x + 8 * K, y + 17 * K, head, BODY, INK, 0, w1 - 16 * K);
    float ty = y + 32 * K;
    ui.wrap(x + 8 * K, ty, w1 - 16 * K, text, SMALL, SOFT, 13 * K);
}
// from: it is fed by that one. to, slot: it feeds that one. Both: it goes in between
void App::addNodeMenu(float mx, float my, float gx, float gy, int from, int to, int slot) {
    static const char* const F[F_COUNT] = { "where it starts", "change it", "put together", "into the world", "links", "things to build", "sky and layout" };
    if (!s.graph) return;
    auto goesIn = [=](int type) { // is there an input it fits into?
        Graph t = *s.graph;
        t.n.push_back(newNode(type));
        const int me = (int)t.n.size() - 1;
        return (from < 0 || t.slotFor(from, me) >= 0) && (to < 0 || t.fits(me, to, slot));
    };
    std::vector<PopCol> cols;
    for (int f1 = 0; f1 < F_COUNT; f1++) {
        PopCol c;
        c.name = F[f1];
        c.fam = f1;
        for (int i = 0; i < N_COUNT; i++)
            if (NODES[i].fam == f1 && ((from < 0 && to < 0) || goesIn(i)) && !(i == N_WORLD && s.graph && s.graph->find(N_WORLD) >= 0)) c.items.push_back(std::make_pair(std::string(NODES[i].name), i));
        if (!c.items.empty()) cols.push_back(c);
    }
    openPop(mx, my, cols, [=](int t) {
        editGraph([&](Graph& g) {
            Node n = newNode(t, gx, gy);
            if (t == N_SKYIS) n.what = nameOfSky(s.sky.id); // as it is now
            if (t == N_STYLE) n.what = style::all()[s.style.id].name;
            if (t == N_LAYOUT) {
                const Layout& l = s.lay;
                const float v[10] = { (float)l.mode, (float)l.shape, (float)l.wraps, (float)l.inside, (float)l.round, l.cx, l.cz, l.size, l.thick, l.block > 4 ? 4.0f : l.block > 2 ? 3.0f : l.block };
                memcpy(n.v, v, sizeof v);
            }
            g.n.push_back(n);
            const int me = (int)g.n.size() - 1;
            if (from >= 0) g.plug(from, me, g.slotFor(from, me));
            if (to >= 0) g.plug(me, to, slot);
            if (from >= 0 && to >= 0) wedge(g, from, me, to);
            settleIn(g, me);
        });
        choose((int)s.graph->n.size() - 1, false);
    });
    pop.tell = [](int i) { return std::string(NODES[i].about); };
}
void App::linkMenu(float mx, float my) { // ready-made ones: see links.h
    std::vector<PopCol> cols;
    for (int i = 0; i < links::NLINK; i++) {
        if (cols.empty() || cols.back().name != links::LINKS[i].from) cols.push_back(PopCol{ links::LINKS[i].from, {} });
        cols.back().items.push_back(std::make_pair(std::string(links::LINKS[i].name), i));
    }
    openPop(mx, my, cols, [this](int i) {
        if (!s.graph) return;
        Live* l = s.lay.mode == LAY_ENDLESS ? at(cam.tx, cam.tz) : at(0, 0);
        Graph t = *s.graph;
        const size_t had = t.n.size();
        const std::string no = links::add(t, i, l ? l->raw->lo : 0, l ? l->raw->hi : 30);
        if (!no.empty()) {
            say(no);
            return;
        }
        editGraph([&](Graph& g) { g = t; });
        if (t.n.size() > had) node = (int)had;
        fitNext = true;
        say(links::LINKS[i].about);
    });
    pop.tell = [](int i) { return std::string(links::LINKS[i].about); };
    pop.wide = 190;
}
void App::mutate() { // the same nodes, with other numbers in them
    u32 r = newSeed() | 1;
    editGraph([&](Graph& g) {
        for (Node& q : g.n) {
            const NodeDef& d = NODES[q.type];
            if (q.type == N_GROUND) {
                q.v[4] = floorf((rnd01(r) - .5f) * 3000);
                q.v[5] = floorf((rnd01(r) - .5f) * 3000);
                continue;
            }
            if (q.type == N_SPOT || q.type == N_LINE || q.type == N_GLOBE) continue; // you said where
            if (q.type == N_CITY) {
                q.v[1] = (float)(rnd32(r) % 10000);
                continue;
            }
            if (d.fam != F_SOURCE && q.type != N_REPEAT && q.type != N_PRINT && q.type != N_WARP && q.type != N_SPREAD) continue;
            for (int i = 0; i < d.nPar; i++) {
                const ParamDef& p = d.p[i];
                std::string nm = p.name;
                if (nm == "seed") q.v[i] = (float)(rnd32(r) % 1000);
                else if (d.names[i] || nm == "low" || nm == "high" || nm == "value" || nm == "runs" || nm == "per tile") {
                    if (q.type == N_NOISE && i == 0 && rnd01(r) < .3f) q.v[i] = (float)(rnd32(r) % 5);
                } else {
                    float st = p.step, v = q.v[i] * expf((rnd01(r) - .5f) * .9f);
                    q.v[i] = clampf(p.lo + floorf((v - p.lo) / st + .5f) * st, p.lo, p.hi);
                }
            }
        }
    });
}
void App::asNodes() { // hangtown or Fort Worth, the way it is now, as a graph
    if (s.kind || s.graph || GENS[s.land.gen].graph) return;
    const Recipe was = s.land;
    auto g = std::make_shared<Graph>();
    Node c = newNode(N_CITY, 0, 0), w1 = newNode(N_WORLD, 220, 0);
    c.what = GENS[was.gen].id;
    c.v[0] = (float)was.preset, c.v[1] = (float)tmin(was.seed, 99999u);
    char b[40];
    for (int i = 0; i < GENS[was.gen].nPar; i++) {
        snprintf(b, sizeof b, "%s%.9g", i ? " " : "", was.v[i]);
        c.into += b;
    }
    w1.in[0] = 0;
    g->n = { c, w1 };
    const EditsP e = s.edits;
    int at_ = 0;
    for (int i = 0; i < NGEN; i++)
        if (GENS[i].graph && worlds::isStart(i)) {
            at_ = i;
            break;
        }
    setLand(s, at_, worlds::cityStart(), 0);
    s.land.seed = 1;
    s.graph = g;
    s.edits = e;
    changed();
    node = 0;
    nodes = fitNext = true;
    say("the whole city is one node now. Give it a mask to keep only a part of it, or add to it with other nodes");
}
// The dots of a node, on a map of the tile, to drag about
bool App::dotMap(int i, Node& q, float x, float& y, float w1) {
    const float K = k;
    const int n = dotsOf(q.type, q.v);
    const bool every = q.v[5] > .5f, far_ = s.lay.mode == LAY_ENDLESS && !every;
    const float bx = far_ ? cam.tx * TILE : 0, bz = far_ ? cam.tz * TILE : 0, sc = w1 / TILE;
    float* v = q.v + dotAt(q.type);
    bool diff = false;
    y += 6 * K;
    const int wi = s.graph->find(N_WORLD);
    if (sketched && wi >= 0 && wi < 640 && sketchOf && wi < (int)sketchOf->n.size()) {
        const float u = (wi % 32) * (float)SK / Renderer::ATLAS_W, t = (SKETCH_Y + wi / 32 * SK) / (float)Renderer::ATLAS_H;
        const Col c = { 1, 1, 1 };
        ui.quad(x, y, x + w1, y + w1, u, t, u + SK / (float)Renderer::ATLAS_W, t + SK / (float)Renderer::ATLAS_H, 2, c, 1);
    } else
        ui.rect(x, y, w1, w1, WATER);
    auto X = [&](float a) { return x + clampf(a - (every ? TILE * floorf(a / TILE) : bx), 0, TILE) * sc; };
    auto Z = [&](float a) { return y + clampf(a - (every ? TILE * floorf(a / TILE) : bz), 0, TILE) * sc; };
    if (n > 1) {
        const std::vector<Dot2> d = lineThrough(v, n, q.type == N_LINE ? (int)q.v[4] : q.v[2] > .5f ? 2 : 1);
        for (size_t a = 1; a < d.size(); a++) ui.line(X(d[a - 1].x), Z(d[a - 1].z), X(d[a].x), Z(d[a].z), 2.5f * K, MARK);
    } else if (q.type == N_SPOT)
        for (int a = 0; a < 40; a++) {
            const float p = a * PI / 20, p2 = (a + 1) * PI / 20, r = q.v[2] * sc, cx = X(v[0]), cz = Z(v[1]);
            auto in = [&](float b, float lo) { return clampf(b, lo, lo + w1); };
            ui.line(in(cx + cosf(p) * r, x), in(cz + sinf(p) * r, y), in(cx + cosf(p2) * r, x), in(cz + sinf(p2) * r, y), 1.5f * K, MARK);
        }
    for (int a = 0; a < n; a++) {
        const std::string id = "dot" + std::to_string(i) + "_" + std::to_string(a);
        const float px = X(v[a * 2]), pz = Z(v[a * 2 + 1]);
        ui.mark(id, "handle", "dot " + std::to_string(a + 1) + " on the map of the tile", Ui::num(v[a * 2], 1) + ", " + Ui::num(v[a * 2 + 1], 1), px - 8 * K, pz - 8 * K, 16 * K, 16 * K);
        if (ui.in.pressed && ui.over(px - 8 * K, pz - 8 * K, 16 * K, 16 * K)) ui.active = id;
        if (ui.active == id && ui.in.down) {
            const float nx = bx + floorf(clampf((ui.in.x - x) / sc, 0, TILE - 1)), nz = bz + floorf(clampf((ui.in.y - y) / sc, 0, TILE - 1));
            diff = diff || nx != v[a * 2] || nz != v[a * 2 + 1];
            v[a * 2] = clampf(nx, -4096, 4096), v[a * 2 + 1] = clampf(nz, -4096, 4096);
        }
        ui.rect(px - 4 * K, pz - 4 * K, 8 * K, 8 * K, WHITE);
        ui.rect(px - 3 * K, pz - 3 * K, 6 * K, 6 * K, ui.active == id ? MARK : INK);
    }
    ui.frame(x, y, w1, w1, K, SOFT);
    y += w1 + 6 * K;
    return diff;
}
AssetP App::thingOf(int i) { // what a node builds
    if (!s.graph || i < 0 || i >= (int)s.graph->n.size()) return AssetP();
    Eval e(*s.graph, s.land.seed, s.lay.mode != LAY_ENDLESS, 0, 0, 8);
    e.sky = skyInOf(s);
    return e.thing(i);
}
// What goes with a node besides its numbers: a formula, a city, the name of a knob
void App::nodeWords(int i, Node& q, float x, float& y, float w1) {
    const float K = k;
    auto set = [this, i](std::string w2) {
        editGraph([&](Graph& g) {
            if (i < (int)g.n.size()) g.n[i].what = w2;
        });
    };
    auto row = [&](const char* label, const std::string& now) {
        y += 4 * K;
        ui.write(x, ui.mid(y, 24 * K, BODY), label, BODY, INK);
        const bool hit = ui.button("w" + std::to_string(i) + label, x + 60 * K, y, w1 - 60 * K, 24 * K, now);
        y += 30 * K;
        return hit;
    };
    const float px = ui.in.x - 260 * K;
    if (q.type == N_FORMULA) {
        std::string t = q.what;
        y += 4 * K;
        if (ui.field("formula" + std::to_string(i), x, y, w1, 26 * K, t, "for example 10 * sin(x / 20)", 240)) set(t);
        y += 30 * K;
        const Formula f = formulaOf(t);
        if (!f.bad.empty()) ui.write(x, y + 8 * K, f.bad, SMALL, MARK, 0, w1);
        y += 16 * K;
    } else if (q.type == N_CITY) {
        const int gen = cityOfName(q.what);
        if (row("which", gen < 0 ? "?" : GENS[gen].name)) {
            PopCol c;
            c.name = "cities";
            for (int a = 0; a < NGEN; a++)
                if (!GENS[a].graph) c.items.push_back(std::make_pair(std::string(GENS[a].name), a));
            openPop(px, y, { c }, [this, i](int a) {
                editGraph([&](Graph& g) {
                    if (i < (int)g.n.size()) g.n[i].what = GENS[a].id, g.n[i].into.clear(), g.n[i].v[0] = 0;
                });
            });
        }
        if (gen < 0) return;
        const int place = tmax(0, tmin((int)q.v[0], GENS[gen].nPresets - 1));
        if (row("place", GENS[gen].presets[place])) {
            PopCol c;
            c.name = "places";
            for (int a = 0; a < GENS[gen].nPresets; a++) c.items.push_back(std::make_pair(std::string(GENS[gen].presets[a]), a));
            openPop(px, y, { c }, [this, i](int a) {
                editGraph([&](Graph& g) {
                    if (i < (int)g.n.size()) g.n[i].v[0] = (float)a, g.n[i].into.clear();
                });
            });
        }
    } else if (q.type == N_SKYIS) {
        if (row("sky", skyNamed(q.what) < 0 ? "as it is" : q.what)) {
            PopCol c;
            c.name = "skies";
            for (int a = 0; a < SKY_COUNT; a++) c.items.push_back(std::make_pair(std::string(skyPal(a).name), a));
            for (size_t a = 0; a < g_pics.size(); a++) c.items.push_back(std::make_pair(g_pics[a].name, SKY_PIC + (int)a));
            openPop(px, y, { c }, [set](int a) { set(nameOfSky(a)); });
        }
    } else if (q.type == N_STYLE) {
        if (row("style", q.what.empty() ? "as it is" : q.what)) {
            PopCol c;
            c.name = "styles";
            for (int a = 0; a < style::count(); a++) c.items.push_back(std::make_pair(std::string(style::all()[a].name), a));
            openPop(px, y, { c }, [set](int a) { set(style::all()[a].name); });
        }
    } else if (q.type == N_SET) {
        if (row("knob", whatName(q.what))) {
            std::vector<PopCol> c(3);
            std::vector<std::string> w2;
            c[0].name = "sky", c[1].name = "universe", c[2].name = "style";
            auto add = [&](int a, const char* name) { c[a].items.push_back(std::make_pair(std::string(name), (int)w2.size())), w2.push_back(c[a].name + ":" + name); };
            for (int a = 0; a < SK_N; a++) add(0, SKY_KNOB[a]);
            for (int a = 0; a < UX_N; a++) add(1, UBX_KNOB[a].name);
            for (int a = 0; a < ST_N; a++)
                if (a != ST_HUES) add(2, style::knob(a).name);
            openPop(px - 200 * K, y, c, [set, w2](int a) { set(w2[a]); });
        }
    } else if (q.type == N_KNOB) {
        if (row("knob", q.what)) {
            PopCol c;
            c.name = "its knobs";
            if (AssetP a = thingOf(q.in[0]))
                for (const Piece& p : a->pieces) {
                    grow::Made m;
                    if (!grow::parse(lib().m[p.mesh].name, m)) continue;
                    for (int b = 0; b < grow::KINDS[m.kind].n; b++) {
                        const std::string name = grow::KINDS[m.kind].k[b].name;
                        bool has = false;
                        for (auto& t : c.items) has = has || t.first == name;
                        if (!has) c.items.push_back(std::make_pair(name, (int)c.items.size()));
                    }
                }
            if (c.items.empty()) say("nothing that is plugged in there was grown, so it has no knobs");
            else openPop(px, y, { c }, [set, c](int a) { set(c.items[a].first); });
        }
    }
}
void App::board(float x, float y, float w1, float h1) {
    const float K = k;
    boardW = w1;
    boardH = h1;
    ui.noClip();
    ui.rect(x, y, w1, h1, PANEL2);
    ui.rect(x, y, w1, K, INK);
    ui.section = "board of nodes";
    ui.mark("boardedge", "handle", "upper edge of the board, drag it up or down", "", x, y - 3 * K, w1, 7 * K);
    const bool edge = ui.over(x, y - 3 * K, w1, 7 * K); // pull its upper edge up or down
    if (edge && ui.in.pressed) ui.active = "boardedge";
    if (edge && ui.in.dbl) boardPart = .52f;
    else if (ui.active == "boardedge" && ui.in.down) boardPart = clampf((H - 26 * K - ui.in.y) / (H - 66 * K), .25f, .86f);
    if (edge || ui.active == "boardedge") ui.rect(x, y - K, w1, 3 * K, MARK);
    boardHot = false;
    if (!s.graph || s.kind) {
        ui.write(x + w1 * .5f, y + h1 * .5f, s.kind ? "Nodes belong to a land. Choose one under Lands." : "This land is grown by a program of its own. As nodes it is one node, with room for everything else round it.", BODY, SOFT, 1, w1 - 20 * K);
        if (!s.kind && !s.baked && ui.button("asnodes2", x + w1 * .5f - 80 * K, y + h1 * .5f + 14 * K, 160 * K, 24 * K, "Open as nodes")) asNodes();
        return;
    }
    if (fitNext) {
        fitBoard();
        fitNext = false;
    }
    regroup();
    const Graph g = *s.graph;
    const int count = (int)g.n.size();
    if (wireFrom >= count || wireTo >= count) wireFrom = wireTo = -1;
    float bar = 30 * K, by = y + 4 * K, bx = x + 8 * K;
    float z = boardZ * K, cx = x + w1 * .5f, cy = y + bar + (h1 - bar) * .5f;
    auto SX = [&](float a) { return cx + (a - boardX) * z; };
    auto SY = [&](float a) { return cy + (a - boardY) * z; };
    auto GX = [&](float a) { return (a - cx) / z + boardX; };
    auto GY = [&](float a) { return (a - cy) / z + boardY; };
    ui.clip(x, y + bar, w1, h1 - bar);
    boardPX = cx;
    boardPY = cy;
    const bool in = boardHot = ui.over(x, y + bar, w1, h1 - bar);
    const float mx = ui.in.x, my = ui.in.y;
    if (in && ui.in.wheel != 0) { // closer, toward the mouse
        float ax = GX(ui.in.x), ay = GY(ui.in.y);
        boardZ = clampf(boardZ * powf(1.13f, ui.in.wheel), .3f, 1.6f);
        z = boardZ * K;
        boardX = ax - (ui.in.x - cx) / z;
        boardY = ay - (ui.in.y - cy) / z;
    }
    float grid = 40 * (boardZ < .6f ? 2 : 1);
    for (float a = floorf(GX(x) / grid) * grid; SX(a) < x + w1; a += grid) ui.rect(SX(a), y, K, h1, RULE, .45f);
    for (float a = floorf(GY(y) / grid) * grid; SY(a) < y + h1; a += grid) ui.rect(x, SY(a), w1, K, RULE, .45f);
    auto inY = [&](const Node& q, int i) { return SY(q.y) + dotY(q.type, i) * z; };
    auto outY = [&](const Node& q) { return SY(q.y) + OUT_Y * z; };
    if (ui.record) { // by hand: drag from out:3 to in:5.0, or node:3 to wherever it is to be
        ui.region = 3;
        for (int i = 0; i < count; i++) {
            const Node& q = g.n[i];
            const NodeDef& d = NODES[q.type];
            const std::string n = std::to_string(i), r1 = std::string(" of node ") + n + ", " + q.title();
            const float e = 4 * K;
            ui.mark("node:" + n, "node", q.title(), q.off ? "off" : "on", SX(q.x) + 12 * z, SY(q.y), (NW - 24) * z, NH * z, inGroup(i));
            for (int a = 0; a < d.nIn; a++) ui.mark("in:" + n + "." + std::to_string(a), "handle", std::string("input ") + d.in[a] + r1, q.in[a] >= 0 ? "from node " + std::to_string(q.in[a]) : "free", SX(q.x) - e, inY(q, a) - e, 2 * e, 2 * e);
            if (feeds(q.type)) ui.mark("out:" + n, "handle", "output" + r1, "", SX(q.x + NW) - e, outY(q) - e, 2 * e, 2 * e);
        }
        ui.region = 0;
    }
    layWires(g);
    auto along = [&](float x0, float y0, float x1, float y1, auto f1) { // piece by piece down a wire
        float px = x0, py = y0, d = tmax(30 * z, fabsf(x1 - x0) * .5f);
        for (int i = 1; i <= 18; i++) {
            float u = i / 18.0f, a = (1 - u) * (1 - u) * (1 - u), b = 3 * u * (1 - u) * (1 - u), e = 3 * u * u * (1 - u), c = u * u * u, nx = a * x0 + b * (x0 + d) + e * (x1 - d) + c * x1, ny = a * y0 + b * y0 + e * y1 + c * y1;
            f1(px, py, nx, ny);
            px = nx;
            py = ny;
        }
    };
    auto wire = [&](float x0, float y0, float x1, float y1, Col c, float t) {
        along(x0, y0, x1, y1, [&](float a, float b, float e, float f1) { ui.line(a, b, e, f1, t, c); });
    };
    auto onDot = [&](tracks::Pt p) { return tracks::Pt{ floorf(SX(p.x)) + .5f, floorf(SY(p.y)) + .5f }; };
    auto track = [&](const tracks::Path& p, Col c, float t) { // straight pieces, each as much longer as its corners need to be filled
        for (size_t i = 0; i + 1 < p.size(); i++) {
            tracks::Pt a = onDot(p[i]), b = onDot(p[i + 1]);
            const float ex = b.x - a.x, ey = b.y - a.y, l = sqrtf(ex * ex + ey * ey);
            if (l < .5f) continue;
            const float dx = ex / l, dy = ey / l;
            auto more = [&](size_t u, size_t v) { // half the thickness times the tangent of half the turn
                const float fx = p[v].x - p[u].x, fy = p[v].y - p[u].y, m = tmax(sqrtf(fx * fx + fy * fy), 1e-4f), cs = clampf((fx * dx + fy * dy) / m, -.5f, 1);
                return t * .5f * sqrtf((1 - cs) / (1 + cs));
            };
            const float m0 = i ? more(i - 1, i) : 0, m1 = i + 2 < p.size() ? more(i + 1, i + 2) : 0;
            ui.line(a.x - dx * m0, a.y - dy * m0, b.x + dx * m1, b.y + dy * m1, t, c);
        }
    };
    auto nearest = [&](float px, float py, float far_, int& to, int& slot, auto may) { // the wire that comes closest to a place
        to = slot = -1;
        for (int i = 0; i < count; i++)
            for (int q = 0; q < NODES[g.n[i].type].nIn; q++) {
                const int a = g.n[i].in[q];
                if (a < 0 || !may(a, i, q)) continue;
                auto look = [&](float x0, float y0, float x1, float y1) {
                    const float ex = x1 - x0, ey = y1 - y0, t = clampf(((px - x0) * ex + (py - y0) * ey) / tmax(ex * ex + ey * ey, 1e-6f), 0, 1), qx = x0 + ex * t - px, qy = y0 + ey * t - py, l = sqrtf(qx * qx + qy * qy);
                    if (l < far_) far_ = l, to = i, slot = q;
                };
                if (wires == tracks::CURVED) along(SX(g.n[a].x + NW), outY(g.n[a]), SX(g.n[i].x), inY(g.n[i], q), look);
                else {
                    const tracks::Path& p = ways[i * NI + q];
                    for (size_t e = 0; e + 1 < p.size(); e++) look(SX(p[e].x), SY(p[e].y), SX(p[e + 1].x), SY(p[e + 1].y));
                }
            }
    };
    // what is under the mouse, topmost first
    int over = -1, overIn = -1, overOut = -1, overSlot = -1;
    float pr = tmax(8 * K, 9 * z);
    if (in)
        for (int i = (int)g.n.size() - 1; i >= 0; i--) {
            const Node& q = g.n[i];
            const NodeDef& d = NODES[q.type];
            if (feeds(q.type) && overOut < 0 && over < 0 && fabsf(ui.in.x - SX(q.x + NW)) < pr && fabsf(ui.in.y - outY(q)) < pr) overOut = i;
            float close = pr; // from afar the dots stand so near each other that it has to be the nearest
            for (int a = 0; a < d.nIn; a++)
                if ((overIn < 0 || overIn == i) && over < 0 && fabsf(ui.in.x - SX(q.x)) < pr && fabsf(ui.in.y - inY(q, a)) < close) close = fabsf(ui.in.y - inY(q, a)), overIn = i, overSlot = a;
            if (over < 0 && ui.over(SX(q.x), SY(q.y), NW * z, NH * z)) over = i;
        }
    int onTo = -1, onSlot = -1;
    const bool bare = over < 0 && overIn < 0 && overOut < 0;
    if (in && bare && ui.active.empty()) nearest(mx, my, 7 * K, onTo, onSlot, [](int, int, int) { return true; });
    if (in && ui.in.pressed) {
        boardMoved = false;
        downX = mx;
        downY = my;
        wireTo = -1;
        if (ui.in.dbl && onTo >= 0) addNodeMenu(mx, my, GX(mx) - NW * .5f, GY(my) - NH * .5f, g.n[onTo].in[onSlot], onTo, onSlot);
        else if (ui.in.dbl && bare) addNodeMenu(mx, my, GX(mx), GY(my), -1);
        else if (overOut >= 0) {
            wireFrom = overOut;
            ui.active = "wire";
        } else if (overIn >= 0 && g.n[overIn].in[overSlot] >= 0) { // take the end of this wire
            wireFrom = g.n[overIn].in[overSlot];
            int a = overIn, b = overSlot;
            editGraph([&](Graph& e) { e.n[a].in[b] = -1; });
            ui.active = "wire";
        } else if (overIn >= 0) { // from here back to whatever is to feed it
            wireTo = overIn;
            wireSlot = overSlot;
            wireFrom = -1;
            ui.active = "wire";
        } else if (over >= 0) {
            if (ui.in.shift || !inGroup(over)) choose(over, ui.in.shift);
            else { // one of several: the others come along
                group.erase(std::find(group.begin(), group.end(), over));
                group.push_back(over);
                node = groupOf = over;
            }
            if (ui.in.dbl && my < SY(g.n[over].y) + tmax(19 * z, 14 * K)) rename();
            else if (inGroup(over)) ui.active = "node";
            dragX = GX(mx) - g.n[over].x;
            dragY = GY(my) - g.n[over].y;
        } else {
            ui.active = ui.in.shift ? "box" : "board";
            dragX = GX(mx);
            dragY = GY(my);
        }
    }
    if (in && ui.in.rpressed) {
        if (overIn >= 0 && g.n[overIn].in[overSlot] >= 0) {
            const int a = overIn, b = overSlot;
            editGraph([&](Graph& e) { e.n[a].in[b] = -1; });
        } else if (over >= 0) {
            if (!inGroup(over)) choose(over, false);
            nodeMenu(mx, my);
        } else if (onTo >= 0) wireMenu(mx, my, onTo, onSlot);
        else addNodeMenu(mx, my, GX(mx), GY(my), -1);
    }
    if (ui.in.down && fabsf(mx - downX) + fabsf(my - downY) > 5 * K) boardMoved = true;
    const bool moving = ui.active == "node", boxing = ui.active == "box", wiring = ui.active == "wire" && (wireFrom >= 0 || wireTo >= 0);
    if ((moving || boxing || wiring) && boardMoved && ui.in.down) { // at the edges the board goes along
        const float v = 420 * K / z / clampf(fps, 20, 240), m = 20 * K;
        boardX += ((mx > x + w1 - m) - (mx < x + m)) * v;
        boardY += ((my > y + h1 - m) - (my < y + bar + m)) * v;
    }
    float lineX = 1e9f, lineY = 1e9f; // it stands in line with another one there
    int dropTo = -1, dropSlot = -1;   // the wire a node would go into if it were let go here
    if (moving && boardMoved && node >= 0 && node < count) {
        float nx = floorf(GX(mx) - dragX + .5f), ny = floorf(GY(my) - dragY + .5f), sx = 7 * K / z, sy = sx, ax = nx, ay = ny;
        if (ui.in.down) {
            for (int i = 0; i < count && !ui.in.ctrl; i++) {
                const Node& q = g.n[i];
                if (inGroup(i) || SX(q.x) > x + w1 || SX(q.x + NW) < x || SY(q.y) > y + h1 || SY(q.y + NH) < y) continue;
                if (fabsf(q.x - nx) < sx) sx = fabsf(q.x - nx), ax = lineX = q.x;
                if (fabsf(q.y - ny) < sy) sy = fabsf(q.y - ny), ay = lineY = q.y;
            }
            const float dx = ax - g.n[node].x, dy = ay - g.n[node].y;
            if (dx || dy)
                editGraph([&](Graph& e) {
                    for (int i : group) e.n[i].x += dx, e.n[i].y += dy;
                }, false);
        }
        bool idle = group.size() == 1; // a loose one can be dropped right onto a wire
        for (int i = 0; i < count; i++)
            for (int a : g.n[i].in) idle = idle && (a < 0 || (i != node && a != node));
        if (idle) nearest(SX(g.n[node].x + NW * .5f), SY(g.n[node].y + NH * .5f), 44 * z, dropTo, dropSlot, [&](int a, int to, int q) { return g.slotFor(a, node) >= 0 && g.fits(node, to, q); });
        if (ui.in.released && dropTo >= 0) {
            Graph t = g;
            const int a = g.n[dropTo].in[dropSlot];
            if (t.plug(a, node, t.slotFor(a, node)) && t.plug(node, dropTo, dropSlot)) {
                wedge(t, a, node, dropTo);
                editGraph([&](Graph& e) { e = t; });
            }
        }
    } else if (moving && ui.in.released && !ui.in.shift)
        choose(node, false);
    if (ui.active == "board") {
        if (ui.in.down) {
            boardX += dragX - GX(mx);
            boardY += dragY - GY(my);
        } else if (ui.in.released && !boardMoved)
            choose(-1, false);
    }
    if (boxing && ui.in.released) {
        const float x0 = tmin(dragX, GX(mx)), x1 = tmax(dragX, GX(mx)), y0 = tmin(dragY, GY(my)), y1 = tmax(dragY, GY(my));
        for (int i = 0; i < count; i++)
            if (!inGroup(i) && g.n[i].x < x1 && g.n[i].x + NW > x0 && g.n[i].y < y1 && g.n[i].y + NH > y0) choose(i, true);
    }
    // a wire in hand: what it could go to lights up, and it jumps to the closest of those
    int aimTo = -1, aimSlot = 0;
    const int hand = wireFrom >= 0 ? wireFrom : wireTo;
    std::vector<char> can;
    auto may = [&](int from, int to, int slot) { return g.fits(from, to, slot) && (comesBack(g.n[to].type, slot) || !wantsThing(g.n[to].type, slot) || !g.uses(from, to)); };
    if (wiring) {
        can.assign(count, 0);
        can[hand] = 1;
        float best = 26 * K;
        auto close = [&](float px, float py, int i, int slot) {
            const float l = sqrtf((mx - px) * (mx - px) + (my - py) * (my - py));
            can[i] = 1;
            if (l < best) best = l, aimTo = i, aimSlot = slot;
        };
        for (int i = 0; i < count; i++) {
            if (wireFrom < 0) {
                if (may(i, wireTo, wireSlot)) close(SX(g.n[i].x + NW), outY(g.n[i]), i, wireSlot);
            } else
                for (int a = 0; a < NODES[g.n[i].type].nIn; a++)
                    if (may(wireFrom, i, a)) close(SX(g.n[i].x), inY(g.n[i], a), i, a);
        }
        if (over >= 0 && over != hand && over != aimTo && best > pr) aimTo = over, aimSlot = wireFrom < 0 ? wireSlot : tmax(0, g.slotFor(wireFrom, over)); // dropped on the node itself: the first free place
        else if (aimTo < 0 && wireFrom >= 0 && overIn >= 0 && overIn != hand) aimTo = overIn, aimSlot = overSlot;
        else if (aimTo < 0 && wireFrom < 0 && overOut >= 0 && overOut != hand) aimTo = overOut;
        if (ui.in.released) {
            const bool still = !boardMoved;
            if (still && (wireFrom < 0 || overOut == wireFrom)) { // only clicked: a list of what goes there
                if (wireFrom < 0) addNodeMenu(mx, my, g.n[wireTo].x - NW - 40, g.n[wireTo].y, -1, wireTo, wireSlot);
                else addNodeMenu(mx, my, g.n[wireFrom].x + NW + 40, g.n[wireFrom].y, wireFrom);
            } else if (aimTo >= 0) {
                if (wireFrom < 0) join(aimTo, wireTo, wireSlot);
                else join(wireFrom, aimTo, aimSlot);
            } else if (in && over < 0) {
                if (wireFrom < 0) addNodeMenu(mx, my, GX(mx) - NW, GY(my) - 54, -1, wireTo, wireSlot);
                else addNodeMenu(mx, my, GX(mx), GY(my) - 40, wireFrom);
            }
        }
    }
    for (int pass = 0; pass < 2; pass++) // the bright ones over the others
    for (int i = 0; i < count; i++)
        for (int q = 0; q < NODES[g.n[i].type].nIn; q++) {
            int a = g.n[i].in[q];
            if (a < 0) continue;
            const bool here = (onTo == i && onSlot == q) || (dropTo == i && dropSlot == q), bright = here || inGroup(i) || inGroup(a);
            const bool round_ = comesBack(g.n[i].type, q); // the way back of a circle
            if (bright != (pass == 1)) continue;
            if (wires != tracks::CURVED) {
                const bool sub = wires == tracks::SUBWAY; // every line has the color of where it starts
                const int fam = NODES[g.n[a].type].fam;
                track(ways[i * NI + q], bright ? MARK : round_ ? hex(0x4B4A8C) : sub && fam != F_OUT ? FAM[fam] : SOFT, (here ? 4.4f : sub ? 3 : bright || round_ ? 2.4f : 1.7f) * K);
            } else wire(SX(g.n[a].x + NW), outY(g.n[a]), SX(g.n[i].x), inY(g.n[i], q), bright ? MARK : round_ ? hex(0x4B4A8C) : SOFT, (here ? 4 : bright || round_ ? 2.4f : 1.7f) * K);
        }
    for (int i = 0; i < count; i++) {
        const Node& q = g.n[i];
        const NodeDef& d = NODES[q.type];
        float nx = SX(q.x), ny = SY(q.y), w2 = NW * z, h2 = NH * z, th = tmax(19 * z, 14 * K);
        if (nx > x + w1 || ny > y + h1 || nx + w2 < x || ny + h2 < y) continue;
        bool on = inGroup(i);
        ui.rect(nx + 2 * K, ny + 2 * K, w2, h2, INK, .18f);
        ui.rect(nx, ny, w2, h2, q.off ? PANEL2 : PANEL);
        ui.rect(nx, ny, w2, th, q.off ? SOFT : FAM[d.fam]);
        int fs = z < .8f * K ? SMALL : BODY;
        ui.write(nx + 6 * z, ui.mid(ny, th, fs), q.title(), fs, WHITE, 0, w2 - 10 * z);
        float ps = tmin(64 * z, h2 - th - 5 * z), px = nx + w2 - ps - 4 * z, py = ny + th + 3 * z;
        if (sketched && i < (int)ranges.size() && i < 640) {
            float u = (i % 32) * (float)SK / Renderer::ATLAS_W, v = (SKETCH_Y + i / 32 * SK) / (float)Renderer::ATLAS_H, dim = q.off ? .6f : 1;
            Col c = { dim, dim, dim };
            ui.quad(px, py, px + ps, py + ps, u, v, u + SK / (float)Renderer::ATLAS_W, v + SK / (float)Renderer::ATLAS_H, 2, c, 1);
        } else
            ui.rect(px, py, ps, ps, WATER);
        float lw = w2 - ps - 18 * z;
        for (int a = 0; a < d.nIn; a++) {
            const bool fits_ = wiring && wireFrom >= 0 && may(wireFrom, i, a), full = q.in[a] >= 0, o = wiring ? (wireFrom < 0 ? wireTo == i && wireSlot == a : aimTo == i && aimSlot == a) : overIn == i && overSlot == a;
            const float iy = inY(q, a), rr = (fits_ || o ? 6 : 4.5f) * tmax(z, .7f * K);
            const Col ink = wantsThing(q.type, a) ? FAM[F_THING] : INK; // things and numbers do not go into each other
            ui.rect(nx - rr, iy - rr, rr * 2, rr * 2, o ? MARK : full ? ink : fits_ ? LAND : WHITE);
            ui.frame(nx - rr, iy - rr, rr * 2, rr * 2, K, o || fits_ ? MARK : ink);
            if (boardZ > .55f && (d.nIn < 4 || 14 * z > 12.5f * K || (full && (!a || q.in[a - 1] < 0)))) ui.write(nx + 9 * z, ui.mid(iy - 8 * z, 16 * z, SMALL), d.in[a], SMALL, full ? INK : SOFT, 0, lw);
        }
        if (!d.nIn && boardZ > .55f) ui.write(nx + 7 * z, ny + 40 * z, q.type == N_SKYIS || q.type == N_STYLE || q.type == N_THING ? whatName(q.what) : d.names[0] && q.type != N_GROUND ? std::string(d.names[0][(int)q.v[0]]) : std::string(), SMALL, SOFT, 0, lw);
        if (q.type == N_AGAIN && !q.off && boardZ > .55f) ui.write(nx + 7 * z, ny + 82 * z, std::to_string((int)q.v[0]) + (q.v[0] > 1.5f ? " times" : " time"), SMALL, INK, 0, lw);
        if (q.off && boardZ > .55f) ui.write(nx + 7 * z, ny + 82 * z, "off", SMALL, MARK);
        if (feeds(q.type)) {
            const bool fits_ = wiring && wireFrom < 0 && can[i] && i != hand, o = wiring ? wireFrom == i || (wireFrom < 0 && aimTo == i) : overOut == i;
            float oy = outY(q), rr = (fits_ || o ? 6 : 4.5f) * tmax(z, .7f * K);
            ui.rect(nx + w2 - rr, oy - rr, rr * 2, rr * 2, o ? MARK : fits_ ? LAND : d.fam == F_THING ? FAM[F_THING] : INK);
            if (fits_) ui.frame(nx + w2 - rr, oy - rr, rr * 2, rr * 2, K, MARK);
        }
        ui.frame(nx, ny, w2, h2, on || (wiring && aimTo == i) ? 2 * K : K, on || (wiring && aimTo == i) ? MARK : over == i ? INK : SOFT);
        if (i == lit) ui.frame(nx - 3 * K, ny - 3 * K, w2 + 6 * K, h2 + 6 * K, 2 * K, hex(0xE0A93A)); // the land shows this one
        if (wiring && boardMoved && !can[i]) ui.rect(nx, ny, w2, h2, PANEL2, .66f);
    }
    if (wiring) {
        const bool snug = aimTo >= 0 && can[aimTo];
        if (wires != tracks::CURVED) {
            const tracks::Router r1 = routerFor(g);
            const tracks::Pt m = { GX(mx), GY(my) }, from = wireFrom >= 0 ? tracks::Pt{ g.n[hand].x + NW, g.n[hand].y + OUT_Y } : snug ? tracks::Pt{ g.n[aimTo].x + NW, g.n[aimTo].y + OUT_Y } : m;
            const tracks::Pt to = wireFrom < 0 ? tracks::Pt{ g.n[hand].x, g.n[hand].y + dotY(g.n[hand].type, wireSlot) } : snug ? tracks::Pt{ g.n[aimTo].x, g.n[aimTo].y + dotY(g.n[aimTo].type, aimSlot) } : m;
            const tracks::Path p = r1.route(from, to, hand, wireFrom >= 0 ? hand : snug ? aimTo : -1, wireFrom < 0 ? hand : snug ? aimTo : -1);
            track(wires == tracks::SUBWAY ? r1.cut(p) : p, MARK, (wires == tracks::SUBWAY ? 3 : 2.4f) * K);
        } else if (wireFrom >= 0) wire(SX(g.n[hand].x + NW), outY(g.n[hand]), snug ? SX(g.n[aimTo].x) : mx, snug ? inY(g.n[aimTo], aimSlot) : my, MARK, 2.4f * K);
        else wire(snug ? SX(g.n[aimTo].x + NW) : mx, snug ? outY(g.n[aimTo]) : my, SX(g.n[hand].x), inY(g.n[hand], wireSlot), MARK, 2.4f * K);
    }
    if (lineX < 1e8f) ui.rect(SX(lineX), y, K, h1, MARK, .7f);
    if (lineY < 1e8f) ui.rect(x, SY(lineY), w1, K, MARK, .7f);
    if (boxing) {
        const float x0 = tmin(SX(dragX), mx), y0 = tmin(SY(dragY), my), bw = fabsf(SX(dragX) - mx), bh = fabsf(SY(dragY) - my);
        ui.rect(x0, y0, bw, bh, MARK, .12f);
        ui.frame(x0, y0, bw, bh, K, MARK);
    }
    if (wiring && ui.in.released) wireFrom = wireTo = -1;
    // the row of buttons
    ui.noClip();
    ui.rect(x, y + K, w1, bar - K, PANEL);
    ui.rect(x, y + bar - K, w1, K, RULE);
    auto b = [&](const char* id, const char* label, float bw, bool on = false) {
        bool q = ui.button(id, bx, by, bw * K, 22 * K, label, on);
        bx += (bw + 5) * K;
        return q;
    };
    if (b("nadd", "Add a node", 86)) addNodeMenu(bx - 91 * K, by + 24 * K, boardX - NW * .5f, boardY - NH * .5f, -1);
    if (b("nlink", "Connect", 70)) linkMenu(bx - 75 * K, by + 24 * K);
    if (b("ntidy", "Tidy up", 66)) {
        editGraph([](Graph& e) { e.tidy(); }, false);
        fitNext = true;
    }
    if (b("nfit", "See all", 62)) fitBoard();
    if (b("nmut", "Surprise me", 90)) mutate();
    if (b("nshow", "Show on the land", 132, shine)) {
        shine = !shine;
        if (shine && shineNode(node) < 0) say("choose a node, and the land shows what it gives");
    }
    if (bx + 128 * K < x + w1 - 66 * K && b("nwires", (std::string("Wires: ") + tracks::NAMES[wires]).c_str(), 128)) wiresMenu(bx - 133 * K, by + 24 * K); // no room: it is in the menu of a wire too
    const std::string hint = wiring ? "The bright ones take it. Let go on nothing to add a node there." : group.size() > 1 ? std::to_string(group.size()) + " chosen. Drag moves them, Ctrl+D doubles them, Del deletes them." : dropTo >= 0 ? "Let go and it goes into that wire." : "Tab adds a node. Right click for more.";
    ui.write(bx + 8 * K, ui.mid(by, 22 * K, SMALL), hint, SMALL, SOFT, 0, x + w1 - bx - 76 * K);
    if (ui.button("nclose", x + w1 - 64 * K, by, 56 * K, 22 * K, "Close")) nodes = false;
    // what the mouse rests on
    long long key = !in || pop.on || ui.in.down || !ui.editing.empty() ? -1 : overOut >= 0 ? 10000 + overOut : overIn >= 0 ? 100000 + overIn * 8 + overSlot : over >= 0 ? (inGroup(over) ? -1 : 20000 + over) : onTo >= 0 ? 200000 + onTo * 8 + onSlot : -1;
    if (key != restKey) restKey = key, restSince = now_();
    if (key < 0 || now_() - restSince < .5) return;
    if (overOut >= 0) tipBox(mx - 20 * K, my - 12 * K, my + 14 * K, std::string("out of ") + g.n[overOut].title(), "Drag it to where it goes, or click for a list of what it could go into.");
    else if (overIn >= 0) {
        const int a = g.n[overIn].in[overSlot];
        const std::string wants = wantsThing(g.n[overIn].type, overSlot) ? "A thing goes in here" : "A number goes in here";
        tipBox(mx - 20 * K, my - 12 * K, my + 14 * K, NODES[g.n[overIn].type].in[overSlot], a >= 0 ? std::string("Comes from ") + g.n[a].title() + ". Drag it off, or right click to pull it out." : wants + ". Drag from here back to one, or click for a list of what fits.");
    } else if (over >= 0) {
        const Node& q = g.n[over];
        tipBox(SX(q.x), SY(q.y), SY(q.y + NH), q.label.empty() ? std::string(q.title()) : q.label + ": " + NODES[q.type].name, NODES[q.type].about);
    } else
        tipBox(mx - 20 * K, my - 12 * K, my + 14 * K, std::string(g.n[g.n[onTo].in[onSlot]].title()) + " to " + g.n[onTo].title(), "Double click to put a node in between, right click to take it out.");
}
// What one node can be told, in the panel on the right.
void App::nodeRows(int i, float x, float& y, float w1) {
    const float K = k;
    Node q = s.graph->n[i];
    const NodeDef& d = NODES[q.type];
    bool diff = false;
    std::string id = "n" + std::to_string(i) + "_";
    nodeWords(i, q, x, y, w1);
    if (dotsOf(q.type, q.v)) diff |= dotMap(i, q, x, y, w1);
    for (int two = 0; two < (q.type == N_SCATTER ? 2 : q.type == N_PRINT || q.type == N_THING || q.type == N_PLACE ? 1 : 0); two++) {
        if (q.type == N_SCATTER ? q.in[3 + two] >= 0 : q.in[0] >= 0) continue; // that comes in by a wire
        y += 4 * K;
        const float in = (two ? 82 : 60) * K;
        ui.write(x, ui.mid(y, 24 * K, BODY), two ? "turns into" : "what", BODY, INK);
        if (ui.button(id + (two ? "into" : "what"), x + in, y, w1 - in, 24 * K, two && q.into.empty() ? "nothing else" : whatName(two ? q.into : q.what)))
            choosePiece(ui.in.x - 500 * K, y, [this, i, two](std::string w2) {
                editGraph([&](Graph& g) {
                    if (i >= (int)g.n.size()) return;
                    if (!two && g.n[i].label == whatName(g.n[i].what)) g.n[i].label = whatName(w2);
                    (two ? g.n[i].into : g.n[i].what) = w2;
                    if (w2.compare(0, 6, "asset:")) return;
                    for (size_t a = g.own.size(); a-- > 0;)
                        if (g.own[a]->name == w2.substr(6)) g.own.erase(g.own.begin() + a);
                    for (const AssetP& a : mine)
                        if (a->name == w2.substr(6)) g.own.push_back(a);
                });
            });
        y += 30 * K;
    }
    if (::isLane(q.type)) {
        y += 4 * K;
        ui.write(x, ui.mid(y, 24 * K, BODY), "what", BODY, INK);
        if (ui.button(id + "what", x + 60 * K, y, w1 - 60 * K, 24 * K, whatName(q.what)))
            chooseRoad(ui.in.x - 260 * K, y, [this, i](std::string n) {
                editGraph([&](Graph& g) {
                    if (i >= (int)g.n.size()) return;
                    if (g.n[i].label == whatName(g.n[i].what)) g.n[i].label = n;
                    g.n[i].what = "grown:" + n;
                });
            });
        y += 30 * K;
    }
    if (q.type == N_CURVE) { // five points to drag
        float h1 = 110 * K;
        y += 6 * K;
        ui.rect(x, y, w1, h1, WHITE);
        for (int a = 1; a < 4; a++) ui.rect(x + w1 * a / 4, y, K, h1, RULE);
        float py = Eval::curve(q.v + 2, 0);
        for (int a = 1; a <= 48; a++) {
            float ny = Eval::curve(q.v + 2, a / 48.0f);
            ui.line(x + w1 * (a - 1) / 48, y + h1 * (1 - py), x + w1 * a / 48, y + h1 * (1 - ny), 2 * K, MARK);
            py = ny;
        }
        for (int a = 0; a < 5; a++) {
            float px = x + w1 * a / 4, qy = y + h1 * (1 - q.v[2 + a]);
            std::string ci = id + "c" + std::to_string(a);
            ui.mark(ci, "handle", "point " + std::to_string(a + 1) + " of the curve, drag it up or down", Ui::num(q.v[2 + a], .01f), px - 4 * K, qy - 4 * K, 8 * K, 8 * K);
            if (ui.in.pressed && ui.over(px - w1 / 8, y, w1 / 4, h1)) ui.active = ci;
            if (ui.active == ci && ui.in.down) {
                q.v[2 + a] = floorf(clampf(1 - (ui.in.y - y) / h1, 0, 1) * 100 + .5f) / 100;
                diff = true;
            }
            ui.rect(px - 3 * K, qy - 3 * K, 7 * K, 7 * K, ui.active == ci ? MARK : INK);
        }
        ui.frame(x, y, w1, h1, K, SOFT);
        y += h1 + 6 * K;
    }
    for (int p = 0; p < d.nPar; p++) {
        const ParamDef& a = d.p[p];
        if ((q.type == N_CURVE && p >= 2 && p <= 6) || a.name[0] == '-' || (q.type == N_CITY && !p)) continue;
        if (a.group) ui.heading(x, y, w1, a.group);
        std::string pid = id + std::to_string(p);
        if (a.name[0] == '#') {
            diff |= ui.color(pid, x, y, w1, a.name + 1, q.v + p, d.def + p);
            p += 2;
            continue;
        }
        if (d.names[p] == YESNO) {
            bool on = q.v[p] > .5f;
            if (ui.toggle(pid, x, y, w1, a.name, on)) {
                q.v[p] = on;
                diff = true;
            }
            continue;
        }
        if (d.names[p]) {
            y += 3 * K;
            ui.write(x, ui.mid(y, 24 * K, BODY), a.name, BODY, INK);
            if (ui.button(pid, x + 60 * K, y, w1 - 60 * K, 24 * K, d.names[p][(int)q.v[p]])) {
                PopCol c;
                c.name = q.type == N_GROUND ? "from the games" : a.name;
                for (int v = 0; v <= (int)a.hi; v++) c.items.push_back(std::make_pair(std::string(d.names[p][v]), v));
                openPop(ui.in.x - 260 * K, y, { c }, [this, i, p](int v) {
                    editGraph([&](Graph& g) {
                        if (i < (int)g.n.size()) g.n[i].v[p] = (float)v;
                    });
                });
            }
            y += 28 * K;
            continue;
        }
        diff |= ui.slider(pid, x, y, w1, a.name, q.v[p], a.lo, a.hi, a.step, d.def[p]);
    }
    grow::Made rs;
    if (q.type == N_CITY) { // the knobs of the generator itself
        Recipe r;
        if (cityRecipe(q.what, q.into, q.v, r)) {
            const GenDef& g1 = GENS[r.gen];
            const Recipe def = recipeOf(r.gen, r.preset, 0);
            bool turned = false;
            for (int p = 0; p < g1.nPar; p++) {
                if (g1.par[p].group) ui.heading(x, y, w1, g1.par[p].group);
                turned |= ui.slider(id + "g" + std::to_string(p), x, y, w1, g1.par[p].name, r.v[p], g1.par[p].lo, g1.par[p].hi, g1.par[p].step, def.v[p]);
            }
            if (turned) {
                std::string t;
                char b[40];
                for (int p = 0; p < g1.nPar; p++) snprintf(b, sizeof b, "%s%.9g", p ? " " : "", r.v[p]), t += b;
                editGraph([&](Graph& g) { g.n[i].into = t; });
            }
        }
    }
    if (q.type == N_THING) {
        const AssetP a = assetFor(q.what, &s.graph->own, 0);
        if (a && a->pieces.size() == 1 && q.what.compare(0, 6, "asset:") && grow::parse(lib().m[a->pieces[0].mesh].name, rs)) {
            ui.heading(x, y, w1, "how it is grown");
            if (knobRows(x, y, w1, rs, false)) {
                const std::string w2 = "mesh:" + grow::nameOf(rs);
                editGraph([&](Graph& g) { g.n[i].what = w2; });
            }
        }
    }
    if (::isLane(q.type) && roadStyle(q.what, rs)) {
        ui.heading(x, y, w1, "how they are built");
        if (knobRows(x, y, w1, rs, true)) {
            std::string w2 = "mesh:" + grow::nameOf(rs);
            editGraph([&](Graph& g) { g.n[i].what = w2; });
        }
    }
    if (diff) editGraph([&](Graph& g) { memcpy(g.n[i].v, q.v, sizeof q.v); });
}
void App::nodePanel(float x, float& y, float w1) {
    const float K = k;
    regroup();
    const Node q = s.graph->n[node];
    const NodeDef& d = NODES[q.type];
    if (group.size() > 1) {
        ui.heading(x, y, w1, std::to_string(group.size()) + " nodes");
        y += 13 * K;
        ui.wrap(x, y, w1, "Drag one of them on the board and all of them go along. Shift and a click takes one out or adds one.", SMALL, SOFT, 14 * K);
        const char* const T[5] = { "Duplicate them", "Switch them off or on", "Choose all that leads to them", "Delete them", "Back to the whole land" };
        int hit = -1;
        for (int i = 0; i < 5; i++, y += 29 * K)
            if (ui.button(std::string("ng") + T[i], x, y, w1, 24 * K, T[i])) hit = i;
        if (hit == 0) copyNodes();
        if (hit == 1) switchGroup();
        if (hit == 2) chooseAlong(true);
        if (hit == 3) deleteNode();
        if (hit == 4) choose(-1, false);
        return;
    }
    ui.heading(x, y, w1, d.name);
    y += 13 * K;
    ui.wrap(x, y, w1, d.about, SMALL, SOFT, 14 * K);
    std::string nm = q.label;
    if (ui.field("nlabel" + std::to_string(node), x, y - 4 * K, w1, 24 * K, nm, "a name of your own for it")) editGraph([&](Graph& g) { g.n[node].label = nm; }, false);
    y += 26 * K;
    if (sketched && node < (int)ranges.size() && node < 640) { // its picture, larger than on the board
        const float ps = 92 * K, tx = x + ps + 9 * K, u = (node % 32) * (float)SK / Renderer::ATLAS_W, v = (SKETCH_Y + node / 32 * SK) / (float)Renderer::ATLAS_H;
        const Col c = { 1, 1, 1 };
        y += 4 * K;
        ui.quad(x, y, x + ps, y + ps, u, v, u + SK / (float)Renderer::ATLAS_W, v + SK / (float)Renderer::ATLAS_H, 2, c, 1);
        ui.frame(x, y, ps, ps, K, SOFT);
        float ty = y;
        if ((!ends(d.fam) && d.fam != F_THING) || q.type == N_WORLD) {
            char b[100];
            snprintf(b, sizeof b, "from %.4g to %.4g", ranges[node].x, ranges[node].y);
            ui.write(tx, y + 13 * K, "around here it goes", SMALL, SOFT, 0, w1 - ps - 9 * K);
            ui.write(tx, y + 29 * K, b, BODY, INK, 0, w1 - ps - 9 * K);
            ty = y + 36 * K;
        }
        if (shineNode(node) >= 0) {
            ui.toggle("nshine", tx, ty, w1 - ps - 9 * K, "show on the land", shine);
            if (lit >= 0) {
                const Col a = Ui::col(SHINE_LO), b = Ui::col(SHINE_HI);
                ui.shade(tx, ty + 4 * K, w1 - ps - 9 * K, 8 * K, a, b, b, a);
                ui.write(tx, ty + 25 * K, Ui::num(litLo, .01f), SMALL, SOFT);
                ui.write(x + w1, ty + 25 * K, Ui::num(litHi, .01f), SMALL, SOFT, 2);
            }
        }
        y += ps + 6 * K;
    }
    bool on = !q.off;
    if (q.type != N_WORLD && ui.toggle("non", x, y, w1, d.nIn && !ends(d.fam) && q.type != N_PRINT ? "on (off lets its input straight through)" : "on", on)) editGraph([&](Graph& g) { g.n[node].off = !on; });
    nodeRows(node, x, y, w1);
    y += 8 * K;
    float bw = (w1 - 6 * K) / 2;
    bool copy = q.type != N_WORLD && ui.button("ncopy", x, y, bw, 24 * K, "Duplicate"), del = ui.button("ndel", x + bw + 6 * K, y, bw, 24 * K, "Delete");
    y += 30 * K;
    const bool open_ = d.fam == F_THING && ui.button("nopen", x, y, w1, 24 * K, "Open as an object");
    if (d.fam == F_THING) y += 30 * K;
    if (ui.button("nback", x, y, w1, 24 * K, "Back to the whole land")) node = -1;
    y += 30 * K;
    if (open_)
        if (AssetP a = thingOf(node)) {
            openAsset(a, "");
            return;
        }
    if (copy) copyNodes();
    if (del) deleteNode();
}

// ---- the other panels
void App::toolRows(float x, float& y, float w1) {
    const float K = k;
    if (tool == T_LOOK) return;
    ui.heading(x, y, w1, TOOLS[tool]);
    y += 13 * K;
    ui.wrap(x, y, w1, canEdit() ? TOOL_ABOUT[tool] : "This works on a land that lies flat. Choose Loop, Endless or Set piece at the top first.", SMALL, SOFT, 14 * K);
    y -= 8 * K;
    if (tool == T_ROAD) {
        if (canEdit()) roadRows(x, y, w1);
    } else if (tool >= T_RAISE) {
        ui.slider("bsize", x, y, w1, "radius, m", brushR, 2, 120, .5f, 20);
        if (tool != T_CLEAR) {
            ui.slider("bpow", x, y, w1, "strength", brushPow, 0, 1, .01f, .4f);
            ui.slider("bsoft", x, y, w1, "soft edge", brushSoft, 0, 1, .01f, .7f);
        }
        if (tool == T_PAINT) ui.color("bcol", x, y, w1, "color", paintC);
    } else if (tool == T_PLACE) {
        y += 4 * K;
        if (ui.button("pwhat", x, y, w1, 24 * K, whatName(item))) choosePiece(ui.in.x - 500 * K, y, [this](std::string w2) { item = w2; });
        y += 28 * K;
        AssetP it = itemAsset();
        bool can = false;
        if (it)
            for (const Piece& p : it->pieces) can = can || lib().m[p.mesh].grown;
        bool differ = !placeAlike;
        if (can && ui.toggle("palike", x, y, w1, "each one grown differently", differ)) placeAlike = !differ;
        ui.toggle("pspin", x, y, w1, "turned any way", placeSpin);
        if (!placeSpin) ui.slider("pturn", x, y, w1, "turn, degrees", placeTurn, 0, 360, 1, 0);
        ui.slider("psz", x, y, w1, "size", placeSize, .1f, 10, .01f, 1);
        ui.slider("pvary", x, y, w1, "sizes differ by", placeVary, 0, .9f, .01f, .2f);
        ui.slider("pup", x, y, w1, "off the ground, m", placeUp, -20, 300, .1f, 0);
        ui.toggle("pdrag", x, y, w1, "one after the other while dragging", placeDrag);
        if (placeDrag) ui.slider("pgap", x, y, w1, "apart, m", placeGap, .5f, 60, .5f, 6);
        static const float one[3] = { 1, 1, 1 };
        ui.color("pcol", x, y, w1, "tint", placeC, one);
    } else if (tool == T_PICK && sel.on) {
        const Placed* c = chosen();
        y += 4 * K;
        if (c) {
            Placed q = *c;
            bool diff = false;
            float turn = q.yaw * 180 / PI;
            turn -= 360 * floorf(turn / 360);
            ui.write(x, y + 13 * K, q.a->name, BODY, INK);
            y += 18 * K;
            if (ui.slider("cturn", x, y, w1, "turn, degrees", turn, 0, 360, 1, 0)) q.yaw = turn * PI / 180, diff = true;
            diff |= ui.slider("csize", x, y, w1, "size", q.size, .1f, 10, .01f, 1);
            diff |= ui.slider("cup", x, y, w1, "off the ground, m", q.up, -20, 300, .1f, 0);
            float t[3] = { q.tint.x, q.tint.y, q.tint.z };
            static const float one[3] = { 1, 1, 1 };
            if (ui.color("ccol", x, y, w1, "tint", t, one)) q.tint = V(t[0], t[1], t[2]), diff = true;
            if (diff) {
                touch(sel.tx, sel.tz).put[sel.put] = q;
                touched();
                if (!ui.in.down) endTouch();
            }
        } else {
            ui.write(x, y + 13 * K, "part of the land", BODY, SOFT);
            y += 20 * K;
            if (ui.button("cmove", x, y, w1, 24 * K, "Make it movable")) {
                makeMovable();
                endTouch();
            }
            y += 30 * K;
        }
        y += 4 * K;
        float bw = (w1 - 6 * K) / 2;
        if (c && ui.button("cedit", x, y, bw, 24 * K, "Open as object")) {
            AssetP a = c->a;
            openAsset(a, "");
            return;
        }
        if (ui.button("cdel", x + (c ? bw + 6 * K : 0), y, c ? bw : w1, 24 * K, "Take it away")) removeChosen();
        y += 30 * K;
    }
}
void App::worldRows(float x, float& y, float w1) {
    const float K = k;
    int wi = s.graph->find(N_WORLD);
    if (wi >= 0) nodeRows(wi, x, y, w1);
    ui.heading(x, y, w1, "made of");
    for (int i = 0; i < (int)s.graph->n.size(); i++) {
        const Node& q = s.graph->n[i];
        if (i == wi) continue;
        float h = 21 * K, sw = 12 * K;
        bool o = ui.over(x, y, w1 - 24 * K, h);
        if (o) ui.rect(x - 4 * K, y, w1 - 18 * K, h, WHITE);
        ui.write(x, ui.mid(y, h, BODY), q.title(), BODY, q.off ? SOFT : INK, 0, w1 - 110 * K);
        ui.write(x + w1 - 26 * K, ui.mid(y, h, SMALL), q.label.empty() ? "" : NODES[q.type].name, SMALL, SOFT, 2, 84 * K);
        ui.rect(x + w1 - sw, y + (h - sw) * .5f, sw, sw, q.off ? WHITE : INK);
        ui.frame(x + w1 - sw, y + (h - sw) * .5f, sw, sw, K, SOFT);
        if (ui.hit("ron" + std::to_string(i), x + w1 - 20 * K, y, 20 * K, h)) {
            editGraph([&](Graph& g) { g.n[i].off = !g.n[i].off; });
            return;
        }
        if (ui.hit("row" + std::to_string(i), x, y, w1 - 24 * K, h)) {
            node = i;
            if (!nodes) fitNext = true;
            nodes = true;
        }
        y += h;
    }
    y += 6 * K;
    if (ui.button("connect", x, y, w1, 24 * K, "Connect land, sky and things")) linkMenu(ui.in.x - 330 * K, y);
    y += 28 * K;
    if (ui.button("mutate", x, y, w1, 24 * K, "Surprise me")) mutate();
    y += 28 * K;
}
void App::skyRows(float x, float& y, float w1) {
    if (s.sky.id >= SKY_PIC) return;
    bool own = s.sky.own != 0;
    if (ui.toggle("ownsky", x, y, w1, "colors of my own", own)) {
        if (own) ownColors(s.sky, s.hang());
        s.sky.own = own;
    }
    if (!s.sky.own) return;
    for (int i = 0; i < 10; i++) ui.color("sky" + std::to_string(i), x, y, w1, SKY_COLOR[i], &s.sky.c[i].x);
}

// ---- more suns and planets
void App::addOrb(const Orb& q) {
    if (s.sky.n >= MAXORB) {
        say("a sky has room for eight of them");
        return;
    }
    s.sky.orb[s.sky.n] = q;
    orb = s.sky.n++;
    autoSky = false;
}
void App::removeOrb(int i) {
    if (i < 0 || i >= s.sky.n) return;
    for (int j = i; j + 1 < s.sky.n; j++) s.sky.orb[j] = s.sky.orb[j + 1];
    s.sky.n--;
    memset((void*)&s.sky.orb[s.sky.n], 0, sizeof(Orb));
    orb = orb == i ? -1 : orb > i ? orb - 1 : orb;
    autoSky = false;
}
void App::swapOrbs(int i, int j) { // later in the list is nearer
    if (i < 0 || j < 0 || i >= s.sky.n || j >= s.sky.n) return;
    std::swap(s.sky.orb[i], s.sky.orb[j]);
    orb = orb == i ? j : orb == j ? i : orb;
    autoSky = false;
}
void App::lookAtOrb(int i) {
    if (i < 0 || i >= s.sky.n) return;
    cam.yaw = (s.sky.orb[i].v[OB_AZ] + (s.kind ? 150 : 0)) * PI / 180;
    cam.pitch = clampf(s.sky.orb[i].v[OB_EL] * PI / 180 - .16f, -1.5f, 1.5f); // a bit of land under it
}
int App::orbAt(vec3 d) const { // the nearest one there. ORB_OWN: the sky's own sun
    for (int i = s.sky.n; i-- > 0;) {
        const Orb& q = s.sky.orb[i];
        if (acosf(clampf(dot(d, orbDir(q)), -1, 1)) < tmax(q.v[OB_SIZE] * PI / 360, .012f)) return i;
    }
    const float r = s.sky.v[SK_SIZE] * PI / 360;
    if (s.sky.id < SKY_PIC && r > 0 && acosf(clampf(dot(d, dirFrom(s.sky.v[SK_AZ] * PI / 180, s.sky.v[SK_EL] * PI / 180)), -1, 1)) < tmax(r, .012f)) return ORB_OWN;
    return -1;
}
bool App::orbTool(const Input& in, bool inside) { // the chosen one can be dragged with Look, any of them with Pick
    if (!in.down) orbHeld = -1;
    if (tool != T_LOOK && tool != T_PICK) return false;
    vec3 d = ray(in.x, in.y);
    if (in.pressed && inside) {
        vec3 hit;
        int i = orbAt(d);
        if (i == -1 || (tool == T_LOOK && i != orb) || (canEdit() && pickGround(in.x, in.y, hit))) return false;
        if (tool == T_PICK && canEdit()) { // something may stand in front of it
            if (pickThing(in.x, in.y, 0)) return false;
        }
        const bool own = i == ORB_OWN;
        orb = own ? -1 : i;
        orbHeld = i;
        orbAz = (own ? s.sky.v[SK_AZ] : s.sky.orb[i].v[OB_AZ]) - yawOf(d) * 180 / PI;
        orbEl = (own ? s.sky.v[SK_EL] : s.sky.orb[i].v[OB_EL]) - pitchOf(d) * 180 / PI;
        return true;
    }
    if (orbHeld == -1 || (orbHeld != ORB_OWN && orbHeld >= s.sky.n)) return false;
    float az = wrapAngle((orbAz + yawOf(d) * 180 / PI) * PI / 180) * 180 / PI, el = orbEl + pitchOf(d) * 180 / PI;
    if (orbHeld == ORB_OWN) {
        s.sky.v[SK_AZ] = az;
        s.sky.v[SK_EL] = clampf(el, skyLo(SK_EL), skyHi(SK_EL));
    } else {
        s.sky.orb[orbHeld].v[OB_AZ] = az;
        s.sky.orb[orbHeld].v[OB_EL] = clampf(el, ORB_KNOB[OB_EL].lo, ORB_KNOB[OB_EL].hi);
    }
    autoSky = false;
    return true;
}
void App::orbMarks() { // a ring round the chosen one
    if (orb < 0 || orb >= s.sky.n || !panels) return;
    Orb q = s.sky.orb[orb];
    if (s.kind) q.v[OB_AZ] += 150;
    vec3 d = orbDir(q), a = norm(cross(fabsf(d.y) < .9f ? V(0, 1, 0) : V(1, 0, 0), d)), b = cross(d, a);
    float r = tmax(q.v[OB_SIZE] * PI / 360, .01f) * 1.04f + .006f;
    vec3 last = V(0, 0, 0);
    const float far_ = 900;
    for (int i = 0; i <= 96; i++) {
        float t = 2 * PI * i / 96;
        vec3 p = (d * cosf(r) + (a * cosf(t) + b * sinf(t)) * sinf(r)) * far_;
        if (i && dot(p, f.view.f) > 1 && dot(last, f.view.f) > 1) fxLine(f.fx, last, p, far_ * .0016f, V(MARK.r, MARK.g, MARK.b), 1);
        last = p;
    }
}
void App::orbRows(float x, float& y, float w1) {
    const float K = k;
    ui.heading(x, y, w1, "suns and planets");
    SkyR was = s.sky;
    if (orb >= s.sky.n) orb = -1;
    if (!s.sky.n) {
        y += 13 * K;
        ui.wrap(x, y, w1, "Up to eight more. Suns light the land, planets are lit by the suns.", SMALL, SOFT, 14 * K);
        y -= 8 * K;
    }
    for (int i = 0; i < s.sky.n; i++) {
        Orb& q = s.sky.orb[i];
        const float h = 24 * K, sw = 13 * K;
        const std::string id = "orb" + std::to_string(i);
        bool on = i == orb, o = ui.over(x, y, w1 - 24 * K, h);
        if (on || o) ui.rect(x - 4 * K, y, w1 - 18 * K, h, on ? PANEL2 : WHITE);
        ui.rect(x, y + (h - sw) * .5f, sw, sw, Ui::col(q.a));
        ui.frame(x, y + (h - sw) * .5f, sw, sw, K, SOFT);
        ui.write(x + sw + 8 * K, ui.mid(y, h, BODY), ORB_NAME[(int)q.v[OB_KIND]], BODY, INK);
        ui.write(x + w1 - 28 * K, ui.mid(y, h, SMALL), i == s.sky.n - 1 && i ? "nearest" : i == 0 && s.sky.n > 1 ? "furthest" : "", SMALL, SOFT, 2);
        bool x1 = ui.over(x + w1 - 20 * K, y, 20 * K, h);
        ui.write(x + w1 - 10 * K, ui.mid(y, h, BODY), "x", BODY, x1 ? MARK : SOFT, 1);
        if (ui.hit(id + "x", x + w1 - 20 * K, y, 20 * K, h)) {
            removeOrb(i);
            return;
        }
        if (ui.hit(id, x, y, w1 - 24 * K, h)) orb = on ? -1 : i;
        y += h;
        if (orb != i) continue;
        const int kind = (int)q.v[OB_KIND];
        const Orb def = newOrb(kind, q.v[OB_AZ], q.v[OB_EL], q.v[OB_SIZE], (u32)q.v[OB_SEED]);
        for (int j = 0; j < OB_N; j++) {
            if (kind == ORB_SUN && (j == OB_AIR || j == OB_DARK || j == OB_TILT || j == OB_TIP || j == OB_RING)) continue;
            if (ui.slider(id + ORB_KNOB[j].name, x, y, w1, ORB_KNOB[j].name, q.v[j], ORB_KNOB[j].lo, ORB_KNOB[j].hi, ORB_KNOB[j].step, def.v[j], j == OB_KIND ? ORB_NAME : 0) && j == OB_KIND && (int)q.v[j] != kind) {
                Orb n = newOrb((int)q.v[j], q.v[OB_AZ], q.v[OB_EL], q.v[OB_SIZE], (u32)q.v[OB_SEED]); // another kind starts with its own colors and light
                n.v[OB_TILT] = q.v[OB_TILT];
                n.v[OB_TIP] = q.v[OB_TIP];
                q = n;
            }
        }
        ui.color(id + "a", x, y, w1, "main color", &q.a.x, &def.a.x);
        ui.color(id + "b", x, y, w1, "second color", &q.b.x, &def.b.x);
        y += 5 * K;
        const float bw = (w1 - 5 * K) * .5f, bh = 23 * K;
        if (ui.button(id + "look", x, y, bw, bh, "Look at it")) lookAtOrb(i);
        bool copy = ui.button(id + "copy", x + bw + 5 * K, y, bw, bh, "One more like it");
        y += bh + 5 * K;
        bool back = ui.button(id + "back", x, y, bw, bh, "Further away"), front = ui.button(id + "front", x + bw + 5 * K, y, bw, bh, "Nearer");
        y += bh + 8 * K;
        if (back) swapOrbs(i, i - 1);
        else if (front) swapOrbs(i, i + 1);
        else if (copy) {
            Orb c = q;
            c.v[OB_AZ] = wrapAngle((c.v[OB_AZ] + c.v[OB_SIZE] * 1.2f) * PI / 180) * 180 / PI;
            c.v[OB_SEED] = (float)(1 + newSeed() % 999);
            addOrb(c);
        }
        if (back || front || copy) return;
    }
    y += 6 * K;
    static const char* const ADD[3] = { "+ sun", "+ planet", "+ moon" };
    static const int KIND[3] = { ORB_SUN, ORB_GAS, ORB_MOON };
    float bw = (w1 - 10 * K) / 3;
    for (int i = 0; i < 3; i++)
        if (ui.button(ADD[i], x + i * (bw + 5 * K), y, bw, 24 * K, ADD[i])) {
            static const float SIZE[3] = { 6, 22, 8 };
            int before = s.sky.n;
            float az = wrapAngle(cam.yaw - (s.kind ? 150 * PI / 180 : 0)) * 180 / PI; // where you are looking, over the horizon
            addOrb(newOrb(KIND[i], floorf(az), clampf(floorf(cam.pitch * 180 / PI), 14, 75), SIZE[i], 1 + newSeed() % 999));
            if (s.sky.n > before) lookAtOrb(orb);
        }
    y += 29 * K;
    if (ui.button("orbsany", x, y, w1, 24 * K, "Surprise me with a sky full")) {
        memset((void*)s.sky.orb, 0, sizeof s.sky.orb);
        s.sky.n = orbsAtRandom(newSeed(), (cam.yaw * 180 / PI) - (s.kind ? 150 : 0), s.sky.orb);
        for (int i = 0; i < s.sky.n; i++) s.sky.orb[i].v[OB_AZ] = wrapAngle(s.sky.orb[i].v[OB_AZ] * PI / 180) * 180 / PI;
        orb = -1;
    }
    y += 30 * K;
    if (memcmp((const void*)&was, (const void*)&s.sky, sizeof was)) autoSky = false;
}

// ---- objects of your own
void App::openAsset(AssetP a, const std::string& file) {
    grow::Made m;
    const bool globe = !a->pieces.empty() && grow::parse(lib().m[a->pieces[0].mesh].name, m) && m.kind == grow::K_EARTH && (m.v[grow::EA_STAND] < .5f || grow::earthBig(m));
    if (autoSky && globe != inSpace) { // the Earth is looked at from space, and what comes after it is not
        if (globe) skyBefore = s.sky, s.sky = earthSky(), orb = -1;
        else s.sky = skyBefore;
        inSpace = globe;
    }
    trip.on = false;
    if (globe && autoSky && grow::earthBig(m) && a->pieces.size() == 1) { // the sun where it lights what one sees first
        TileData t;
        makeAsset(*a, false, t);
        sunOver(planet::ballIn(&t), 12, -78);
    }
    s.kind = 1;
    s.asset = a;
    assetFile = file;
    piece = -1;
    changed();
    cam = camFor(s, 0);
    reframe = true;
}
void App::newAsset() {
    auto a = std::make_shared<Asset>();
    a->name = "new object";
    Piece q = newPiece(plants::meshOf("block"));
    q.p.y = .5f;
    a->pieces.push_back(q);
    s.objHang = false;
    openAsset(a, "");
    piece = 0;
}
void App::openGrown(const std::string& name) {
    AssetP a = assetFor("grown:" + name, 0, 0);
    if (!a) return;
    s.objHang = false;
    openAsset(a, "");
    piece = 0; // its knobs are what you came for
}
// The knobs of a grown piece. True when it has become another model.
bool App::growRows(float x, float& y, float w1, Piece& q) {
    const float K = k;
    grow::Made g;
    if (!grow::parse(lib().m[q.mesh].name, g)) return false;
    const grow::Kind& kd = grow::KINDS[g.kind];
    const grow::Preset& first = grow::firstOf(g.kind);
    y += 13 * K;
    const bool big = g.kind == grow::K_EARTH && grow::earthBig(g);
    ui.wrap(x, y, w1, big ? "The Earth from measured maps: 12.742 km across, 1 to 1,000. Everest is 8.85 m high on it, the deepest sea 11 m deep. What the maps are too coarse for is made up." : kd.about, SMALL, SOFT, 14 * K);
    y -= 6 * K;
    if (!knobRows(x, y, w1, g, false)) return false;
    bool fresh;
    int id = grow::meshOf(g, &fresh);
    if (fresh) drafts.push_back(id);
    if (id == q.mesh) return false;
    q.mesh = id;
    return true;
}
bool App::knobRows(float x, float& y, float w1, grow::Made& g, bool land) { // land: a road that lies in one, where the knobs of the sample mean nothing
    const float K = k;
    const grow::Kind& kd = grow::KINDS[g.kind];
    const grow::Preset& first = grow::firstOf(g.kind);
    bool d = false;
    seedRow(x, y, w1, g.seed, d);
    if (ui.button("gsur", x, y, w1, 24 * K, "Surprise me")) grow::surprise(g, newSeed()), d = true;
    y += 30 * K;
    for (int i = 0; i < kd.n; i++) {
        const grow::Knob& a = kd.k[i];
        if (land && (i == grow::RD_LEN || i == grow::RD_BEND)) continue;
        const bool big = g.kind == grow::K_EARTH && grow::earthBig(g); // 1 to 1,000: see earthOf
        if (big && (i == grow::EA_BIG || i == grow::EA_STAND)) continue;
        if (big && i == grow::EA_SHOW) g.v[i] = tmin(g.v[i], 1.0f);
        if (a.group) ui.heading(x, y, w1, a.group);
        d |= ui.slider(std::string("g") + kd.id + std::to_string(i), x, y, w1, a.name, g.v[i], a.lo, big && i == grow::EA_SHOW ? 1.0f : a.hi, a.step, first.v[i], a.words);
    }
    ui.heading(x, y, w1, "colors");
    grow::Made was = grow::madeOf(first);
    for (int i = 0; i < 3; i++) d |= ui.color(std::string("gc") + std::to_string(i), x, y, w1, kd.colors[i], &g.c[i].x, &was.c[i].x);
    return d;
}
static std::string cleanName(const std::string& n) {
    std::string o;
    for (char c : n)
        if (!strchr("\\/:*?\"<>|", c) && (u8)c >= 32) o += c;
    while (!o.empty() && (o.back() == ' ' || o.back() == '.')) o.pop_back();
    while (!o.empty() && o[0] == ' ') o.erase(0, 1);
    return o;
}
static bool saveAssetFile(const std::string& path, const Asset& a) {
    std::string t = "ggasset 1\n" + assetText(a);
    return save_(path, t.data(), t.size());
}
static AssetP loadAssetFile(const std::string& path) {
    std::vector<u8> d;
    if (!load_(path, d)) return AssetP();
    auto a = std::make_shared<Asset>();
    std::string ln;
    bool first = true;
    d.push_back('\n');
    for (u8 c : d) {
        if (c != '\n') {
            if (c != '\r') ln += (char)c;
            continue;
        }
        if (first && ln.compare(0, 7, "ggasset")) return AssetP();
        first = false;
        size_t q = ln.find('=');
        if (q != std::string::npos) {
            std::string k1 = ln.substr(0, q), v = ln.substr(q + 1);
            if (k1 == "asset") a->name = v;
            else if (!assetLine(*a, k1, v)) return AssetP();
        }
        ln.clear();
    }
    return a;
}
void App::saveAsset() {
    std::string n = cleanName(s.asset->name);
    if (n.empty()) n = "object";
    std::string old = s.asset->name;
    if (n + ".asset" != assetFile) n = freeName("assets", n, ".asset");
    folder("assets");
    if (n != s.asset->name) {
        auto a = std::make_shared<Asset>(*s.asset);
        a->name = n;
        s.asset = a;
        changed();
    }
    if (!saveAssetFile(g_dir + "assets\\" + n + ".asset", *s.asset)) {
        say("could not write to the assets folder");
        return;
    }
    assetFile = n + ".asset";
    forgetThumb(mineKey(assetFile));
    if (s.graph) { // a land that uses it gets the new one
        bool uses = false;
        for (const AssetP& a : s.graph->own) uses = uses || a->name == n;
        if (uses) {
            auto g = std::make_shared<Graph>(*s.graph);
            for (AssetP& a : g->own)
                if (a->name == n) a = s.asset;
            s.graph = g;
        }
    }
    scan();
    say("saved as " + n + ", it is under Objects now");
}
void App::shapeRows(float x, float& y, float w1) {
    const float K = k;
    std::string nm = s.asset->name;
    y += 10 * K;
    if (ui.field("aname", x, y, w1, 26 * K, nm, "a name for it")) editAsset([&](Asset& a) { a.name = cleanName(nm); });
    y += 34 * K;
    if (bigEarth(s)) earthRows(x, y, w1);
    else {
    static const char* const G[3] = { "Move", "Turn", "Stretch" };
    int m = ui.segments("gizmo", x, y, w1, 24 * K, G, 3, gizmo);
    if (m >= 0) gizmo = m;
    y += 28 * K;
    ui.toggle("snap", x, y, w1, "in steps of 0.25 m and 15 degrees", snap);
    ui.toggle("hangs", x, y, w1, "show it hanging", s.objHang) ? (changed(), reframe = true) : false;
    ui.toggle("grid", x, y, w1, "grid in meters", grid);
    blockRows(x, y, w1);
    }
    int n = (int)s.asset->pieces.size();
    if (piece >= n) piece = -1;
    if (piece >= 0) {
        Piece q = s.asset->pieces[piece];
        const std::string mesh = lib().m[q.mesh].name;
        ui.heading(x, y, w1, whatName("mesh:" + mesh));
        bool d = growRows(x, y, w1, q);
        if (lib().m[q.mesh].grown) ui.heading(x, y, w1, "where it is");
        int at_ = piece;
        if (ui.button("pmodel", x, y, w1, 24 * K, "Use another model"))
            choosePiece(ui.in.x - 420 * K, y, [this, at_](std::string w2) {
                int id = plants::meshOf(w2.substr(5));
                if (id >= 0 && s.asset && at_ < (int)s.asset->pieces.size()) editAsset([&](Asset& a) { a.pieces[at_].mesh = id; });
            }, true);
        y += 28 * K;
        d |= ui.slider("ax", x, y, w1, "east, m", q.p.x, -50, 50, .01f, 0);
        d |= ui.slider("ay", x, y, w1, "up, m", q.p.y, -50, 50, .01f, 0);
        d |= ui.slider("az", x, y, w1, "south, m", q.p.z, -50, 50, .01f, 0);
        auto wr = [](float a) { return a - 360 * floorf((a + 180) / 360); };
        q.yaw = wr(q.yaw);
        q.pitch = wr(q.pitch);
        q.roll = wr(q.roll);
        d |= ui.slider("ayaw", x, y, w1, "turn", q.yaw, -180, 180, .5f, 0);
        d |= ui.slider("apit", x, y, w1, "tip forward", q.pitch, -180, 180, .5f, 0);
        d |= ui.slider("arol", x, y, w1, "tip sideways", q.roll, -180, 180, .5f, 0);
        float all = (q.s.x + q.s.y + q.s.z) / 3, was = all;
        if (ui.slider("aall", x, y, w1, "size", all, .02f, 50, .01f, 1) && was > 0) q.s = q.s * (all / was), d = true;
        d |= ui.slider("asx", x, y, w1, "wide", q.s.x, .02f, 50, .01f, 1);
        d |= ui.slider("asy", x, y, w1, "high", q.s.y, .02f, 50, .01f, 1);
        d |= ui.slider("asz", x, y, w1, "deep", q.s.z, .02f, 50, .01f, 1);
        d |= ui.color("acol", x, y, w1, lib().m[q.mesh].grown ? "tint over all" : "color", &q.tint.x);
        static const char* const MATS[7] = { "paint", "wall with windows", "ledge", "neon", "even light", "rock", "falling water" };
        float mt = (float)q.mat;
        if (ui.slider("amat", x, y, w1, "made of", mt, 0, 6, 1, 0, MATS)) q.mat = (int)mt, d = true;
        d |= ui.slider("atex", x, y, w1, "speckles", q.tex, 0, 6, .1f, 0);
        if (q.mat == MAT_WALL || q.mat == MAT_WATER || q.mat == MAT_NEON) d |= ui.slider("aseed", x, y, w1, "pattern", q.seed, 0, 999, 1, 1);
        float cp = (float)q.copies;
        if (ui.slider("acop", x, y, w1, "how many", cp, 1, 100, 1, 1)) {
            q.copies = (int)cp;
            if (len(q.step) == 0 && q.turn == 0) q.step.x = 1;
            d = true;
        }
        if (q.copies > 1) {
            d |= ui.slider("astx", x, y, w1, "each further east", q.step.x, -20, 20, .05f, 0);
            d |= ui.slider("asty", x, y, w1, "each further up", q.step.y, -20, 20, .05f, 0);
            d |= ui.slider("astz", x, y, w1, "each further south", q.step.z, -20, 20, .05f, 0);
            d |= ui.slider("atrn", x, y, w1, "each round the middle", q.turn, -180, 180, .5f, 0);
        }
        bool mi = q.mirror != 0;
        if (ui.toggle("amir", x, y, w1, "and mirrored", mi)) q.mirror = mi, d = true;
        if (d) editAsset([&](Asset& a) { a.pieces[piece] = q; });
        y += 6 * K;
        float bw = (w1 - 6 * K) / 2;
        if (ui.button("adup", x, y, bw, 24 * K, "Duplicate")) copyPiece();
        if (ui.button("adel", x + bw + 6 * K, y, bw, 24 * K, "Delete")) deletePiece();
        y += 28 * K;
        n = (int)s.asset->pieces.size();
    }
    ui.heading(x, y, w1, "pieces");
    if (ui.button("aadd", x, y, w1, 24 * K, "Add a piece"))
        choosePiece(ui.in.x - 420 * K, y, [this](std::string w2) {
            int id = plants::meshOf(w2.substr(5));
            if (id < 0 || !s.asset) return;
            editAsset([&](Asset& a) {
                Piece q = newPiece(id);
                bool shape = !w2.compare(5, 5, "shape") || w2 == "mesh:block";
                if (shape) q.p.y = .5f;
                else q.tint = V(1, 1, 1);
                if (piece >= 0 && piece < (int)a.pieces.size()) q.p += V(a.pieces[piece].p.x + 1, 0, a.pieces[piece].p.z);
                a.pieces.push_back(q);
            });
            piece = (int)s.asset->pieces.size() - 1;
        }, true);
    y += 30 * K;
    for (int i = 0; i < tmin(n, 60); i++) {
        const Piece& q = s.asset->pieces[i];
        float h = 20 * K;
        bool o = ui.over(x, y, w1, h), on = i == piece;
        if (o || on) ui.rect(x - 4 * K, y, w1 + 4 * K, h, on ? INK : WHITE);
        ui.rect(x, y + 4 * K, 12 * K, 12 * K, Ui::col(q.tint));
        ui.write(x + 18 * K, ui.mid(y, h, BODY), whatName("mesh:" + lib().m[q.mesh].name) + (q.copies > 1 ? " x " + std::to_string(q.copies) : ""), BODY, on ? WHITE : INK, 0, w1 - 24 * K);
        if (ui.hit("pc" + std::to_string(i), x, y, w1, h)) piece = on ? -1 : i;
        y += h;
    }
    if (n > 60) {
        ui.write(x, y + 13 * K, "and " + std::to_string(n - 60) + " more: click them in the view", SMALL, SOFT);
        y += 18 * K;
    }
    ui.heading(x, y, w1, "lights");
    for (size_t i = 0; i < tmin(s.asset->lamps.size(), (size_t)12); i++) {
        vec3 l = s.asset->lamps[i];
        std::string id = "lg" + std::to_string(i);
        bool d = ui.slider(id + "x", x, y, w1, "light " + std::to_string(i + 1) + ", east", l.x, -50, 50, .01f, 0);
        d |= ui.slider(id + "y", x, y, w1, "up", l.y, -50, 50, .01f, 2);
        d |= ui.slider(id + "z", x, y, w1, "south", l.z, -50, 50, .01f, 0);
        if (d) editAsset([&](Asset& a) { a.lamps[i] = l; });
        if (ui.button(id + "r", x, y, w1, 22 * K, "Remove this light")) {
            editAsset([&](Asset& a) { a.lamps.erase(a.lamps.begin() + i); });
            break;
        }
        y += 27 * K;
    }
    if (ui.button("ladd", x, y, w1, 24 * K, "Add a light")) editAsset([](Asset& a) { a.lamps.push_back(V(0, 2, 0)); });
    y += 34 * K;
    if (!bigEarth(s) && ui.button("toland", x, y, w1, 24 * K, "Put it into the land")) {
        if (assetFile.empty()) saveAsset();
        for (size_t i = mine.size(); i-- > 0;)
            if (mine[i]->name == s.asset->name) mine[i] = s.asset;
        item = "asset:" + s.asset->name;
        backToLand();
        tool = T_PLACE;
    }
    y += 32 * K;
}
void App::copyPiece() {
    if (piece < 0) return;
    editAsset([&](Asset& a) {
        Piece q = a.pieces[piece];
        q.p.x += tmax(.25f, lib().m[q.mesh].reach * q.s.x);
        a.pieces.push_back(q);
    });
    piece = (int)s.asset->pieces.size() - 1;
}
void App::deletePiece() {
    if (piece < 0 || !s.asset || piece >= (int)s.asset->pieces.size()) return;
    int i = piece;
    piece = -1;
    editAsset([&](Asset& a) { a.pieces.erase(a.pieces.begin() + i); });
}
void App::backToLand() {
    s.kind = 0;
    if (inSpace && autoSky) s.sky = skyBefore;
    inSpace = false;
    changed();
    cam = landCam;
    reframe = false;
}

// Over the view: the tools down its left side, and the handles of a chosen piece.
bool App::overlay() { // true: the mouse is on one of the buttons
    const float K = k;
    bool on = false;
    std::vector<int> row = { -1, -2 };
    if (!s.kind) {
        for (int i = 0; i <= T_RESTORE; i++) {
            row.push_back(i);
            if (i == T_PLACE) row.push_back(T_ROAD);
        }
        row.push_back(-3);
    }
    row.push_back(-4);
    int fit = tmax(1, (int)((vpH - 16 * K) / (25 * K)));
    float bw = 70 * K, bh = 23 * K;
    for (size_t i = 0; i < row.size(); i++) {
        float x = vpX + 8 * K + (i / fit) * (bw + 3 * K), y = vpY + 8 * K + (i % fit) * 25 * K;
        on = on || ui.over(x - 2 * K, y - 2 * K, bw + 4 * K, bh + 4 * K);
        int t = row[i];
        if (t >= 0) {
            if (ui.button("tool" + std::to_string(t), x, y, bw, bh, TOOLS[t], tool == t)) {
                setTool(t);
                node = -1;
            }
        } else if (t == -3) {
            if (ui.button("nodes", x, y, bw, bh, "Nodes", nodes)) {
                nodes = !nodes;
                fitNext = nodes;
            }
        } else if (t == -4) {
            if (ui.button("aipage", x, y, bw, bh, "AI", aiOpen)) aiOpen = !aiOpen;
        } else {
            bool can = t == -1 ? histAt > 0 : histAt + 1 < (int)hist.size();
            if (ui.button(t == -1 ? "undo" : "redo", x, y, bw, bh, t == -1 ? "Undo" : "Redo") && can) step(t == -1 ? -1 : 1);
            if (!can) ui.rect(x, y, bw, bh, PANEL, .55f);
        }
    }
    roadDots();
    if (s.kind && s.asset && piece >= 0 && piece < (int)s.asset->pieces.size() && !bigEarth(s)) {
        static const Col AX[3] = { hex(0xC23B2E), hex(0x3F8F3F), hex(0x2F6FC0) };
        Xf m = pieceFrame();
        float L = gizmoSize(), x0, y0, x1, y1;
        ui.clip((float)vpX, (float)vpY, (float)vpW, (float)vpH);
        if (onScreen(m.t, x0, y0)) {
            for (int i = 0; i < 3; i++)
                if (onScreen(m.t + (i == 0 ? m.x : i == 1 ? m.y : m.z) * L, x1, y1)) {
                    float e = (axis == i ? 7 : 5) * K;
                    ui.line(x0, y0, x1, y1, (axis == i ? 4 : 2.5f) * K, AX[i]);
                    ui.rect(x1 - e, y1 - e, 2 * e, 2 * e, gizmo == 1 ? WHITE : AX[i]);
                    ui.frame(x1 - e, y1 - e, 2 * e, 2 * e, 2 * K, AX[i]);
                }
            if (gizmo == 0) {
                ui.rect(x0 - 5 * K, y0 - 5 * K, 10 * K, 10 * K, LAND);
                ui.frame(x0 - 5 * K, y0 - 5 * K, 10 * K, 10 * K, 2 * K, INK);
            }
        }
        ui.noClip();
    }
    return on;
}
void App::keys(const Input& in) {
    if (!ui.editing.empty() || !ui.next.empty() || pop.on) return;
    if (in.ctrl) {
        if (in.key('Z')) step(in.shift ? 1 : -1);
        if (in.key('Y')) step(1);
        if (in.key('S')) save();
        const bool board_ = nodes && !s.kind && s.graph, nd = board_ && node >= 0 && node < (int)s.graph->n.size();
        if (in.key('A') && board_) chooseAll();
        if ((in.key('C') || in.key('X')) && nd) {
            clip = lift();
            if (in.key('X') && !clip.n.empty()) deleteNode();
        }
        if (in.key('V') && board_ && !clip.n.empty()) {
            float dx = 24, dy = 24;
            if (boardHot) { // the middle of them goes to the mouse
                float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
                for (const Node& q : clip.n) x0 = tmin(x0, q.x), x1 = tmax(x1, q.x + NW), y0 = tmin(y0, q.y), y1 = tmax(y1, q.y + NH);
                dx = floorf((in.x - boardPX) / (boardZ * k) + boardX - (x0 + x1) * .5f);
                dy = floorf((in.y - boardPY) / (boardZ * k) + boardY - (y0 + y1) * .5f);
            }
            putDown(clip, dx, dy);
        }
        if (in.key('D')) {
            if (s.kind && s.asset) copyPiece();
            else if (nd) copyNodes();
            else if (!s.kind && tool == T_PICK) copyChosen();
        }
        return;
    }
    if (in.key(VK_DELETE) || in.key(VK_BACK)) {
        if (s.kind) deletePiece();
        else if (nodes && node >= 0) deleteNode();
        else if (tool == T_ROAD) dropRoad();
        else if (tool == T_PICK && sel.on) removeChosen();
        else if (orb >= 0) removeOrb(orb);
    }
    if (in.key(VK_RETURN) && tool == T_ROAD) endRoad();
    if (in.key(VK_ESCAPE)) {
        if (s.kind) piece = -1;
        else if (tool == T_ROAD && drawing && theRoad()) endRoad();
        else if (tool == T_ROAD && theRoad()) road = roadDot = -1;
        else if (sel.on || node >= 0) sel.on = false, node = -1;
        else if (orb >= 0) orb = -1;
        else setTool(T_LOOK);
    }
    if (in.key('P') && !s.kind) setTool(T_ROAD);
    const bool board_ = nodes && !s.kind && s.graph;
    if (in.key(VK_TAB) && board_) {
        const float mx = boardHot ? in.x : boardPX - 200 * k, my = boardHot ? in.y : boardPY - 100 * k;
        addNodeMenu(mx, my, (mx - boardPX) / (boardZ * k) + boardX, (my - boardPY) / (boardZ * k) + boardY, -1);
        return;
    }
    if (in.key('M') && board_) switchGroup();
    if (in.key('L') && board_) {
        shine = !shine;
        if (shine && shineNode(node) < 0) say("choose a node, and the land shows what it gives");
    }
    if (in.key(VK_F2) && board_ && node >= 0) rename();
    if (in.key('F') && boardHot) fitBoard(true);
    else if (in.key('F')) frameIt();
    if (in.key('V')) setBlocks(s.lay.block > 0 ? 0 : lastBlock);
    if (in.key('G')) setWalk(!walk);
    if (in.key('H')) panels = !panels;
    if (in.key('N') && !s.kind) nodes = !nodes, fitNext = nodes;
    grow::Made g;
    if (in.key('R') && s.kind && s.asset && piece >= 0 && piece < (int)s.asset->pieces.size() && grow::parse(lib().m[s.asset->pieces[piece].mesh].name, g)) {
        g.seed = newSeed();
        editAsset([&](Asset& a) { a.pieces[piece].mesh = grow::meshOf(g); });
    } else if (in.key('R') && !(s.kind && s.asset)) {
        (s.kind ? s.objSeed : s.land.seed) = newSeed();
        changed();
    }
    for (int i = 0; i <= T_RESTORE; i++)
        if (!s.kind && in.key(i == 9 ? '0' : '1' + i)) setTool(i);
    if (in.key(VK_OEM_4)) brushR = tmax(2.0f, brushR * .8f);
    if (in.key(VK_OEM_6)) brushR = tmin(120.0f, brushR * 1.25f);
}
