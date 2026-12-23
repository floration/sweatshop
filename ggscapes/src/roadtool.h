// roadtool.h - drawing paths and roads by hand: dots on the ground, a way found between them, and the knobs of what is built there.
// Included by main.cpp after editor.h.
#pragma once

static const float DOT = 9; // how near the mouse has to be to a dot, in design pixels

// ---- a road's dots count from its own tile; the view counts from the camera's
vec3 App::fromRoad(const Road& r, vec3 d) const {
    if (s.lay.mode == LAY_ENDLESS) return V(d.x + (r.tx - cam.tx) * TILE, 0, d.z + (r.tz - cam.tz) * TILE);
    if (s.lay.mode == LAY_PIECE) return V(d.x - TILE * floorf((d.x - s.lay.cx) / TILE + .5f), 0, d.z - TILE * floorf((d.z - s.lay.cz) / TILE + .5f));
    // in a loop the whole road is moved to the copy closest to where you look
    vec3 m = r.dots.empty() ? d : r.dots[r.dots.size() / 2], a = cam.aim();
    return V(d.x + TILE * floorf((a.x - m.x) / TILE + .5f), 0, d.z + TILE * floorf((a.z - m.z) / TILE + .5f));
}
vec3 App::toRoad(const Road& r, vec3 p) const {
    vec3 o = fromRoad(r, V(0, 0, 0));
    if (s.lay.mode == LAY_PIECE) o = V(0, 0, 0);
    return V(p.x - o.x, 0, p.z - o.z);
}
const Road* App::theRoad() const { return s.edits && road >= 0 && road < (int)s.edits->roads.size() ? s.edits->roads[road].get() : 0; }
void App::roadStale(const Road& r) { // the tiles it lies on have to be done again
    if (s.lay.mode != LAY_ENDLESS) {
        for (auto& l : live) l->stale = true;
        return;
    }
    float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    for (vec3 d : r.dots) x0 = tmin(x0, d.x), x1 = tmax(x1, d.x), z0 = tmin(z0, d.z), z1 = tmax(z1, d.z);
    const float far_ = ROAD_REACH + 44;
    for (auto& l : live) {
        float ox = (l->tx - r.tx) * TILE, oz = (l->tz - r.tz) * TILE;
        if (x0 - far_ < ox + TILE && x1 + far_ > ox && z0 - far_ < oz + TILE && z1 + far_ > oz) l->stale = true;
    }
}
// Put this in the place of road i, or add it, or with nothing in r take it away.
void App::setRoad(int i, RoadP r) {
    if (!we) {
        we = std::make_shared<Edits>(s.edits ? *s.edits : Edits());
        s.edits = we;
    }
    if (i < (int)we->roads.size()) roadDirty.push_back(we->roads[i]);
    if (r) roadDirty.push_back(r);
    if (i >= (int)we->roads.size()) {
        if (r) we->roads.push_back(r);
    } else if (r) we->roads[i] = r;
    else we->roads.erase(we->roads.begin() + i);
}
template <class F> void App::editRoad(F f1) {
    const Road* r = theRoad();
    if (!r) return;
    auto q = std::make_shared<Road>(*r);
    f1(*q);
    bool same = q->dots.size() == r->dots.size() && !memcmp((const void*)q->dots.data(), (const void*)r->dots.data(), q->dots.size() * sizeof(vec3));
    if (!same) {
        if (!r->g.empty()) q->was = s.edits->roads[road];
        q->g.clear();
    }
    setRoad(road, q);
}
// In an endless world no tile sees all of a road, so its heights are measured here, where all tiles are at hand, and kept with it.
void App::settleRoads() {
    if (s.kind || s.lay.mode != LAY_ENDLESS || !s.edits || s.edits->roads.empty()) {
        roadKeys.clear();
        return;
    }
    for (auto& l : live)
        if (l->stale) return;
    std::vector<RoadP> roads = s.edits->roads;
    std::vector<u64> keys;
    bool diff = false;
    std::vector<RoadP> moved;
    Digest before; // whatever the earlier ones are made of
    for (size_t i = 0; i < roads.size(); i++) {
        const Road& r = *roads[i];
        FlowP f = flowOf(r);
        Digest d = before;
        d.eat(&f->q, sizeof f->q);
        for (const auto& p : f->s) d.num(p.x), d.num(p.z);
        int ax = 1 << 30, az = 0;
        for (const auto& p : f->s) {
            int tx = r.tx + (int)floorf(p.x / TILE), tz = r.tz + (int)floorf(p.z / TILE);
            if (tx == ax && tz == az) continue;
            ax = tx;
            az = tz;
            Live* l = at(tx, tz);
            int k[3] = { tx, tz, l ? l->serial : -1 };
            d.eat(k, sizeof k);
        }
        keys.push_back(d.k);
        before = d;
        if (i < roadKeys.size() && roadKeys[i] == d.k && r.g.size() == f->s.size()) continue;
        std::vector<FlowP> earlier, lanes;
        for (size_t j = 0; j < i; j++) {
            const Road& e = *roads[j];
            if (grow::isLine(e.q) || grow::isLine(r.q)) continue; // a line changes nothing, and stands on what the roads left
            FlowP q = flowOf(e, (e.tx - r.tx) * TILE, (e.tz - r.tz) * TILE);
            if (e.g.size() != q->s.size()) continue;
            Live* l = at(r.tx, r.tz);
            settle(*q, e.g, l && !l->d->hang && l->d->water > -1e8f ? l->d->water : NO_WATER);
            earlier.push_back(q);
        }
        std::vector<Sam> g;
        const float up = s.hang() ? -1.0f : 1.0f;
        Live* was = 0;
        FlowP wasFlow = r.was ? flowOf(*r.was) : FlowP();
        bool all = measure(*f, [&](float x, float z, float& y) {
            int tx = r.tx + (int)floorf(x / TILE), tz = r.tz + (int)floorf(z / TILE);
            if (!was || was->tx != tx || was->tz != tz) was = at(tx, tz);
            if (!was || was->d->h.empty()) return false;
            float lx = x - (tx - r.tx) * TILE, lz = z - (tz - r.tz) * TILE;
            const TileData& t = *was->d;
            if (t.under.empty() || grow::isLine(r.q)) y = t.ground(lx, lz);
            else { // before any of the roads drawn by hand
                float gx = clampf(lx / GCELL, 0, GN - .001f), gz = clampf(lz / GCELL, 0, GN - .001f);
                int a = (int)gx, b = (int)gz;
                float u = gx - a, v = gz - b;
                auto q = [&](int c, int e) { return t.under[e * GW + c]; };
                y = u + v <= 1 ? q(a, b) + (q(a + 1, b) - q(a, b)) * u + (q(a, b + 1) - q(a, b)) * v : q(a + 1, b + 1) + (q(a, b + 1) - q(a + 1, b + 1)) * (1 - u) + (q(a + 1, b) - q(a + 1, b + 1)) * (1 - v);
            }
            y *= up;
            for (size_t j = 0; j < earlier.size(); j++) {
                float n = carve(*earlier[j], x, z, y, 0, 1e9f);
                if (n != y) y = lerpf(y, n, guard(earlier, j, x, z, 0));
            }
            return true;
        }, earlier, 0, g, wasFlow.get(), r.was ? &r.was->g : 0);
        if (!all && r.g.size() == f->s.size()) continue; // part of it is out of sight: what was measured before still holds
        if (!all) continue;
        // the nodes' roads are there first as well: meet them at their height
        for (size_t k = 0; k < g.size() && !grow::isLine(r.q); k++) {
            const auto& p = f->s[k];
            Live* l = at(r.tx + (int)floorf(p.x / TILE), r.tz + (int)floorf(p.z / TILE));
            if (!l) continue;
            float lx = wrapF(p.x), lz = wrapF(p.z);
            for (const FlowP& q : l->d->flows)
                if (isLane(*l->d, q->from) && onRoad(*q, lx, lz, 0, 0)) g[k].pin = 1;
        }
        for (const vec3 e : { V(f->s[0].x, 0, f->s[0].z), V(f->s.back().x, 0, f->s.back().z) }) {
            int tx = (int)floorf(e.x / TILE), tz = (int)floorf(e.z / TILE);
            if (grow::isLine(r.q)) break;
            if (Live* l = at(r.tx + tx, r.tz + tz))
                for (const FlowP& q : l->d->flows)
                    if (isLane(*l->d, q->from)) meet(*f, *q, 0, g, tx * TILE, tz * TILE);
        }
        bool same = r.g.size() == g.size();
        for (size_t k = 0; k < g.size() && same; k++) same = fabsf(g[k].l - r.g[k].l) < .003f && fabsf(g[k].m - r.g[k].m) < .003f && fabsf(g[k].r - r.g[k].r) < .003f && g[k].pin == r.g[k].pin;
        if (same) continue;
        auto q = std::make_shared<Road>(r);
        q->g = g;
        q->was.reset();
        roads[i] = q;
        moved.push_back(q);
        diff = true;
    }
    roadKeys = keys;
    if (!diff) return;
    EditsP was = s.edits;
    if (we) we->roads = roads;
    else {
        auto e = std::make_shared<Edits>(*s.edits);
        e->roads = roads;
        s.edits = e;
        if (!hist.empty() && hist[histAt].s.edits == was) hist[histAt].s.edits = e; // nothing to undo: it only knows its heights now
    }
    for (const RoadP& r : moved) roadStale(*r);
}
bool App::isLane(const TileData& d, const void* from) {
    for (const RoadP& r : d.lanes)
        if (r.get() == from) return true;
    return false;
}

// ---- in the view
bool App::snapToRoad(vec3& p, int except) { // onto the middle of a road that is there. except: not this one
    float best = 1e9f;
    vec3 to = p;
    float lx, lz;
    int tx, tz;
    Live* l = tileAt(p.x, p.z, lx, lz, tx, tz);
    if (!l) return false;
    const void* not_ = s.edits && except >= 0 && except < (int)s.edits->roads.size() ? s.edits->roads[except].get() : 0;
    float wrap = s.lay.mode == LAY_ENDLESS ? 0 : TILE;
    if (grow::isLine(roadStyleQ)) { // a line only takes hold of the poles of another
        best = 4;
        for (const FlowP& f : l->d->wires)
            for (const grow::Post& q : f->posts) {
                float dx = q.p.x - lx, dz = q.p.z - lz;
                if (wrap > 0) dx -= wrap * floorf(dx / wrap + .5f), dz -= wrap * floorf(dz / wrap + .5f);
                float d = sqrtf(dx * dx + dz * dz);
                if (f->from != not_ && d < best) best = d, to = V(p.x + dx, p.y, p.z + dz);
            }
        p = to;
        return best < 4;
    }
    for (const FlowP& f : l->d->flows) {
        if ((not_ && f->from == not_) || f->s.size() < 2) continue;
        float a = 0, o = 0, reach = f->half + 1.5f, d = f->nearest(lx, lz, wrap, reach, a, o);
        if (d >= reach || d >= best) continue;
        auto k = f->at(a);
        best = d;
        to = V(p.x + k.dz * o, p.y, p.z - k.dx * o);
    }
    p = to;
    return best < 1e8f;
}
int App::roadUnder(vec3 p) { // the number of the hand-drawn road at a spot, or -1
    float lx, lz, best = 1e9f;
    int tx, tz, got = -1;
    Live* l = tileAt(p.x, p.z, lx, lz, tx, tz);
    if (!l || !s.edits) return -1;
    float wrap = s.lay.mode == LAY_ENDLESS ? 0 : TILE;
    std::vector<FlowP> all = l->d->flows;
    all.insert(all.end(), l->d->wires.begin(), l->d->wires.end());
    for (const FlowP& f : all) {
        if (f->s.size() < 2) continue;
        float a = 0, o = 0, reach = f->half + (grow::isLine(f->q) ? 2 : 1), d = f->nearest(lx, lz, wrap, reach, a, o);
        if (d >= reach || d >= best) continue;
        for (size_t i = 0; i < s.edits->roads.size(); i++)
            if (s.edits->roads[i].get() == f->from) best = d, got = (int)i;
    }
    return got;
}
std::vector<vec3> App::wayTo(vec3 a, vec3 b) { // in the view's meters, without its ends
    std::vector<vec3> o;
    float up = s.hang() ? -1.0f : 1.0f, water = NO_WATER;
    if (Live* l = at(s.lay.mode == LAY_ENDLESS ? cam.tx : 0, s.lay.mode == LAY_ENDLESS ? cam.tz : 0))
        if (!l->d->hang) water = l->d->water;
    if (!roadFinds || grow::isLine(roadStyleQ) || len(V(b.x - a.x, 0, b.z - a.z)) < 14) return o;
    findWay(a, b, roadStyleQ.v[grow::RD_CLIMB] / 100, water, [&](float x, float z, float& y) {
        if (!groundAt(x, z, y, true)) return false;
        y *= up;
        return true;
    }, std::function<bool(float, float)>(), o);
    return o;
}
void App::refind(int k) { // dot k was moved: look for the way to it, and from it, again
    editRoad([&](Road& r) {
        if (k < 0 || k >= (int)r.dots.size()) return;
        r.dots[k].y = 0;
        for (int dir = -1; dir <= 1; dir += 2) {
            int me = 0;
            for (size_t i = 0; i < r.dots.size(); i++)
                if (r.dots[i].y < .5f && (int)i <= k) me = (int)i;
            int j = me + dir;
            while (j >= 0 && j < (int)r.dots.size() && r.dots[j].y > .5f) j += dir;
            if (j < 0 || j >= (int)r.dots.size()) continue;
            int lo = tmin(me, j), hi = tmax(me, j);
            vec3 a = fromRoad(r, r.dots[lo]), b = fromRoad(r, r.dots[hi]);
            std::vector<vec3> w1 = wayTo(a, b);
            for (vec3& p : w1) p = toRoad(r, p), p.y = 1;
            r.dots.erase(r.dots.begin() + lo + 1, r.dots.begin() + hi);
            r.dots.insert(r.dots.begin() + lo + 1, w1.begin(), w1.end());
            if (dir < 0) k = lo + 1 + (int)w1.size();
        }
    });
    roadDot = k;
}
void App::endRoad() { // done drawing
    if (!drawing) return;
    drawing = false;
    const Road* r = theRoad();
    if (r && r->dots.size() < 2) {
        setRoad(road, RoadP());
        road = -1;
        endTouch();
    }
}
void App::newRoad() {
    endRoad();
    drawing = true;
    road = roadDot = -1;
}
void App::dropRoad() { // Del: the chosen dot, or the last one while drawing, or else the whole road
    const Road* r = theRoad();
    if (!r) return;
    if (drawing || (roadDot >= 0 && roadDot < (int)r->dots.size() && r->dots.size() > 2)) {
        int k = drawing ? (int)r->dots.size() - 1 : roadDot, lo = k, hi = k;
        while (lo > 0 && r->dots[lo - 1].y > .5f) lo--;
        if (!drawing)
            while (hi + 1 < (int)r->dots.size() && r->dots[hi + 1].y > .5f) hi++;
        bool inside = lo > 0 && hi + 1 < (int)r->dots.size();
        if (lo == 0 && hi + 1 >= (int)r->dots.size()) {
            setRoad(road, RoadP());
            road = -1;
        } else editRoad([&](Road& q) { q.dots.erase(q.dots.begin() + lo, q.dots.begin() + hi + 1); });
        roadDot = -1;
        if (inside && theRoad()) refind(lo);
        roadDot = -1;
    } else {
        setRoad(road, RoadP());
        road = roadDot = -1;
    }
    endTouch();
}
void App::addDot(vec3 p) { // the next one while drawing
    snapToRoad(p, road);
    const Road* r = theRoad();
    if (!r) {
        auto q = std::make_shared<Road>();
        q->q = roadStyleQ;
        q->tx = s.lay.mode == LAY_ENDLESS ? cam.tx : 0;
        q->tz = s.lay.mode == LAY_ENDLESS ? cam.tz : 0;
        q->dots.push_back(V(p.x, 0, p.z));
        road = s.edits ? (int)s.edits->roads.size() : 0;
        setRoad(road, q);
        return;
    }
    vec3 last = fromRoad(*r, r->dots.back());
    if (s.lay.mode == LAY_LOOP) p.x += TILE * floorf((last.x - p.x) / TILE + .5f), p.z += TILE * floorf((last.z - p.z) / TILE + .5f);
    if (len(V(p.x - last.x, 0, p.z - last.z)) < 1) return;
    std::vector<vec3> w1 = wayTo(last, p);
    editRoad([&](Road& q) {
        for (vec3 a : w1) {
            a = toRoad(*r, a);
            q.dots.push_back(V(a.x, 1, a.z));
        }
        vec3 e = toRoad(*r, p);
        q.dots.push_back(V(e.x, 0, e.z));
    });
}
bool App::roadTool(const Input& in, bool inside) {
    const Road* r = theRoad();
    if (road >= 0 && !r) road = -1, drawing = false;
    if (in.pressed && inside) {
        pressX = in.x;
        pressY = in.y;
        if (drawing && in.dbl) {
            endRoad();
            return true;
        }
        int hit = -1;
        float best = DOT * k * 1.3f;
        for (size_t i = 0; r && i < r->dots.size(); i++) {
            vec3 p = fromRoad(*r, r->dots[i]);
            float x, y;
            if (!groundAt(p.x, p.z, p.y) || !onScreen(p, x, y)) continue;
            float d = tmax(fabsf(x - in.x), fabsf(y - in.y));
            if (d < best) best = d, hit = (int)i;
        }
        if (drawing && r) {
            int hands = 0;
            for (vec3 d : r->dots) hands += d.y < .5f;
            if (hit == (int)r->dots.size() - 1) return true;
            if (hit == 0 && hands > 2) { // back at the start: round it goes
                vec3 a = fromRoad(*r, r->dots.back()), b = fromRoad(*r, r->dots[0]);
                std::vector<vec3> w1 = wayTo(a, b);
                editRoad([&](Road& q) {
                    for (vec3 p : w1) p = toRoad(*r, p), q.dots.push_back(V(p.x, 1, p.z));
                    q.dots.push_back(V(q.dots[0].x, 0, q.dots[0].z));
                });
                drawing = false;
                return true;
            }
            if (hover) addDot(hoverP);
            return true;
        }
        if (drawing) {
            if (hover) addDot(hoverP);
            return hover;
        }
        roadDot = hit;
        if (hit >= 0) {
            holding = true;
            return true;
        }
        if (!hover) return false;
        int on = in.shift ? -1 : roadUnder(hoverP);
        if (on >= 0 && on != road) {
            road = on;
            roadStyleQ = s.edits->roads[on]->q;
            return true;
        }
        if (on >= 0) { // one more dot, where it was clicked
            const Road& q = *r;
            grow::Flow f;
            grow::follow(q.dots, q.q, f);
            vec3 p = toRoad(q, hoverP);
            float al = 0, of = 0;
            f.nearest(p.x, p.z, s.lay.mode == LAY_LOOP ? TILE : 0, 1e4f, al, of);
            size_t at_ = q.dots.size() - 1;
            float d0 = 0, d1 = 0;
            for (size_t i = 1; i < q.dots.size(); i++) { // between which two is that?
                vec3 u = q.dots[i];
                f.nearest(u.x, u.z, 0, 1e4f, d1, of);
                if (i + 1 == q.dots.size()) d1 = f.len;
                if (al >= d0 && al <= d1) {
                    at_ = i;
                    break;
                }
                d0 = d1;
            }
            auto k1 = f.at(al);
            editRoad([&](Road& e) { e.dots.insert(e.dots.begin() + at_, V(k1.x, 0, k1.z)); });
            roadDot = (int)at_;
            holding = true;
            return true;
        }
        newRoad();
        addDot(hoverP);
        return true;
    }
    if (!holding || !in.down || !hover || !r || roadDot < 0 || roadDot >= (int)r->dots.size()) {
        if (!in.down && roadMoved) {
            refind(roadDot);
            endTouch();
            roadMoved = false;
        }
        return holding && in.down;
    }
    if (fabsf(in.x - pressX) + fabsf(in.y - pressY) > 5 * k || roadMoved) {
        vec3 p = hoverP;
        snapToRoad(p, road);
        vec3 q = toRoad(*r, p);
        if (len(q - V(r->dots[roadDot].x, 0, r->dots[roadDot].z)) > .05f)
            editRoad([&](Road& e) {
                bool ring = e.dots.size() > 3 && len(V(e.dots[0].x - e.dots.back().x, 0, e.dots[0].z - e.dots.back().z)) < .6f;
                e.dots[roadDot] = V(q.x, 0, q.z);
                if (ring && (roadDot == 0 || roadDot == (int)e.dots.size() - 1)) e.dots[0] = e.dots[e.dots.size() - 1] = V(q.x, 0, q.z);
            });
        roadMoved = true;
    }
    return true;
}
void App::roadMarks() { // the line it follows, and where the next stretch would go
    const Road* r = theRoad();
    float side = s.hang() ? -1.0f : 1.0f;
    vec3 mk = V(MARK.r, MARK.g, MARK.b);
    auto line = [&](vec3 a, vec3 b, float al) {
        int n = tmax(1, (int)(len(V(b.x - a.x, 0, b.z - a.z)) / 3));
        vec3 last = V(0, 0, 0);
        bool ok = false;
        for (int i = 0; i <= n; i++) {
            vec3 p = mix(a, b, i / (float)n);
            bool have = groundAt(p.x, p.z, p.y);
            p.y += side * .5f;
            p = p - f.view.cam;
            float z = dot(p, f.view.f);
            if (i && ok && have && z > .3f && dot(last, f.view.f) > .3f) fxLine(f.fx, last, p, tmax(.04f, z * .0022f), mk, al);
            last = p;
            ok = have;
        }
    };
    if (r && r->dots.size() > 1) {
        grow::Flow f1;
        grow::follow(r->dots, r->q, f1);
        int st = tmax(3, (int)f1.s.size() / 300);
        for (int i = 0; i + 1 < (int)f1.s.size(); i += st) {
            const auto &a = f1.s[i], &b = f1.s[tmin(i + st, (int)f1.s.size() - 1)];
            line(fromRoad(*r, V(a.x, 0, a.z)), fromRoad(*r, V(b.x, 0, b.z)), 1);
        }
    }
    if (drawing && hover && !holding) {
        vec3 p = hoverP;
        bool snapped = snapToRoad(p, road);
        if (r && !r->dots.empty()) {
            vec3 l = fromRoad(*r, r->dots.back());
            if (s.lay.mode == LAY_LOOP) p.x += TILE * floorf((l.x - p.x) / TILE + .5f), p.z += TILE * floorf((l.z - p.z) / TILE + .5f);
            line(l, p, .5f);
        }
        float w1 = tmax(.4f, grow::roadHalf(roadStyleQ));
        vec3 last = V(0, 0, 0);
        for (int i = 0; i <= 32; i++) {
            vec3 c = V(p.x + cosf(2 * PI * i / 32) * w1, p.y, p.z + sinf(2 * PI * i / 32) * w1);
            if (i) line(last, c, snapped ? 1 : .7f);
            last = c;
        }
    }
}
void App::roadDots() { // small squares over the view
    const Road* r = theRoad();
    if (!r || tool != T_ROAD || s.kind) return;
    const float K = k;
    ui.clip((float)vpX, (float)vpY, (float)vpW, (float)vpH);
    for (size_t i = 0; i < r->dots.size(); i++) {
        vec3 p = fromRoad(*r, r->dots[i]);
        float x, y;
        if (!groundAt(p.x, p.z, p.y) || !onScreen(p, x, y)) continue;
        bool hand = r->dots[i].y < .5f, on = (int)i == roadDot;
        float e = (hand ? 5 : 3) * K;
        ui.rect(x - e, y - e, 2 * e, 2 * e, on ? MARK : hand ? WHITE : LAND);
        ui.frame(x - e, y - e, 2 * e, 2 * e, (hand ? 2 : 1) * K, INK);
    }
    ui.noClip();
}

// ---- in the panel
void App::chooseRoad(float x, float y, std::function<void(std::string)> f1) {
    PopCol c, w1;
    c.name = "paths and roads";
    w1.name = "power and phone";
    std::vector<std::string> what;
    for (const grow::Preset& p : grow::PRESETS)
        if (p.kind == grow::K_ROAD || p.kind == grow::K_LINE) {
            (p.kind == grow::K_ROAD ? c : w1).items.push_back(std::make_pair(std::string(p.name), (int)what.size()));
            what.push_back(p.name);
        }
    openPop(x, y, { c, w1 }, [what, f1](int i) { f1(what[i]); });
}
void App::useStyle(const grow::Made& q) {
    roadStyleQ = q;
    if (theRoad()) {
        editRoad([&](Road& r) { r.q = q; });
        if (!ui.in.down) endTouch();
    }
}
void App::roadRows(float x, float& y, float w1) {
    const float K = k;
    const Road* r = theRoad();
    float bw = (w1 - 6 * K) / 2;
    y += 6 * K;
    if (drawing && r) {
        if (ui.button("rdone", x, y, w1, 24 * K, "Finish it", false, true)) endRoad();
    } else if (ui.button("rnew", x, y, w1, 24 * K, drawing ? "Click the ground to begin" : "Draw a new one", drawing)) newRoad();
    y += 30 * K;
    r = theRoad();
    if (r) {
        FlowP f1 = flowOf(*r);
        float steep = 0, over = 0;
        for (auto& l : live)
            for (const FlowP& q : l->d->flows)
                if (q->from == r) {
                    over = 0;
                    for (auto& sp : q->spans) over += sp.second - sp.first;
                    for (size_t i = 1; i < q->s.size(); i++) steep = tmax(steep, fabsf(q->s[i].y - q->s[i - 1].y) / q->step);
                }
        char b[160];
        snprintf(b, sizeof b, over > 1 ? "%.0f m long, climbs up to %.0f %%, %.0f m of bridge" : "%.0f m long, climbs up to %.0f %%", f1->len, steep * 100, over);
        if (grow::isLine(r->q)) snprintf(b, sizeof b, "%.0f m long, %d poles", f1->len, (int)f1->posts.size());
        ui.write(x, y + 10 * K, b, SMALL, SOFT);
        y += 18 * K;
    }
    ui.write(x, ui.mid(y, 24 * K, BODY), "kind", BODY, INK);
    if (ui.button("rkind", x + 60 * K, y, w1 - 60 * K, 24 * K, grow::label(grow::nameOf(roadStyleQ))))
        chooseRoad(ui.in.x - 260 * K, y, [this](std::string n) {
            if (const grow::Preset* p = grow::preset(n)) useStyle(grow::madeOf(*p, roadStyleQ.seed)), endTouch();
        });
    y += 30 * K;
    if (!grow::isLine(roadStyleQ)) ui.toggle("rfind", x, y, w1, "finds its own way round hills", roadFinds);
    grow::Made g = roadStyleQ;
    if (knobRows(x, y, w1, g, true)) useStyle(g);
    y += 6 * K;
    if (theRoad() && !drawing) {
        bool dot = roadDot >= 0;
        if (dot && ui.button("rdot", x, y, bw, 24 * K, "Remove the dot")) dropRoad();
        if (ui.button("rdel", x + (dot ? bw + 6 * K : 0), y, dot ? bw : w1, 24 * K, grow::isLine(theRoad()->q) ? "Take the line away" : "Take the road away")) {
            roadDot = -1;
            dropRoad();
        }
        y += 30 * K;
    }
}
