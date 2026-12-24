// earthtest.h - self-tests for the Earth, 1 to 100,000. Included by main.cpp.
#pragma once

static void earthRules() {
    const double t0 = now_();
    const EarthMaps& m = earthMaps();
    CHECK(m.w == 4096 && m.h == 2048 && m.w2 == 2048 && m.h2 == 1024, "the maps are there: %d x %d and %d x %d, in %.0f ms", m.w, m.h, m.w2, m.h2, (now_() - t0) * 1000);
    static const struct {
        const char* name;
        float lat, lon, lo, hi; // km it has to lie between
        int wet;                // 1 water, 0 land, -1 either
    } AT[] = { { "Mount Everest", 27.99f, 86.93f, 5, 8.9f, 0 },     { "Tibet", 33, 88, 4.2f, 6, 0 },          { "Mariana Trench", 11.35f, 142.2f, -11, -7, 1 }, { "Fort Worth", 32.75f, -97.33f, .02f, .5f, 0 },
               { "the Amazon", -5, -62, 0, .3f, 0 },                { "mid Atlantic", 0, -30, -6, -2.5f, 1 }, { "the Sahara", 23, 10, .3f, 2, 0 },              { "the North Sea", 56, 3, -.2f, 0, 1 },
               { "the South Pole", -89, 0, 2, 3.6f, 0 },            { "Greenland", 72, -40, 2.2f, 3.8f, 0 },  { "Lake Superior", 47.7f, -87.5f, -.1f, .4f, 1 }, { "Australia", -25, 134, .1f, 1, 0 } };
    for (auto& a : AT) {
        const vec3 d = grow::earthDir(a.lat, a.lon);
        float u, v;
        grow::earthUv(d, u, v);
        const float km = grow::earthHigh(d), wet = grow::earthTap(m.look, m.w, m.h, 3, u, v) / 255;
        CHECK(km >= a.lo && km <= a.hi && fabsf(u * 360 - 180 - a.lon) < .01f && (a.wet < 0 || (wet > .5f) == (a.wet == 1)), "%s: %.2f km, %s", a.name, km, wet > .5f ? "water" : "land");
    }
    for (const grow::Preset& p : grow::PRESETS) {
        if (p.kind != grow::K_EARTH) continue;
        const double t1 = now_();
        const grow::Made q = grow::madeOf(p);
        const grow::VtxP a = grow::growNow(q, true);
        const double ms = (now_() - t1) * 1000;
        const grow::VtxP b = grow::growNow(q, false);
        const float mid = grow::earthIs(q).mid;
        float lo = 1e9f, hi = -1e9f, wide = 0, far_ = 0;
        vec3 at = V(0, 0, 0);
        const u8 tag = grow::earthByte(q);
        for (const Vtx& w : *a) {
            if (w.c[3] != tag) continue;
            const vec3 d = V(w.p[0], w.p[1] - mid, w.p[2]);
            lo = tmin(lo, w.p[1]), hi = tmax(hi, w.p[1]), wide = tmax(wide, 2 * sqrtf(d.x * d.x + d.z * d.z));
            const float r = len(V(d.x / grow::EARTH_WIDE, d.y / grow::EARTH_FLAT, d.z / grow::EARTH_WIDE));
            if (r > far_) far_ = r, at = norm(d);
        }
        LOG("  %-34s %6d triangles, %5d from afar, %4.0f ms, %.3f m wide, %.3f m high", p.name, (int)a->size() / 3, (int)b->size() / 3, ms, wide, hi - lo);
        const float most = grow::earthBig(q) ? 12800.0f : 1000.0f; // the big one stands on the ground, so its top is as high as it is wide
        CHECK(sound(*a, most) && sound(*b, most) && a->size() / 3 < 230000 && b->size() / 3 < 12000, "%s is sound", p.name);
        if (grow::earthBig(q)) {
            CHECK(fabsf(wide - 12756.3f) < 16 && hi - lo > 12690 && hi - lo < 12760, "  %.1f m wide, %.1f m from pole to pole: 1 to 1,000", wide, hi - lo);
            continue;
        }
        if (q.v[grow::EA_BIG] == 1 && q.v[grow::EA_TALL] == 1) CHECK(fabsf(wide - 127.563f) < .16f && (hi - lo > 127.1f || q.v[0] == 2) && hi - lo < 127.6f, "  %.2f m wide, %.2f m from pole to pole: 1 to 100,000", wide, hi - lo);
        if (q.v[grow::EA_TALL] > 10 && q.v[grow::EA_TILT] < .5f) {
            float u, v;
            grow::earthUv(at, u, v);
            const float lon = u * 360 - 180, lat = 90 - v * 180;
            CHECK(lat > 26 && lat < 40 && lon > 72 && lon < 104, "  its highest place is at %.1f north, %.1f east", lat, lon);
        }
    }
}
static void earthShot(const char* name, const char* what, float lat, float lon, float dist, float side = 50) { // looking straight down at a place, the sun off to one side
    A.openGrown(what);
    A.grid = false;
    settle();
    const TileData& d = *A.at(0, 0)->d;
    grow::Made q;
    grow::parse(lib().m[d.parts[0].mesh].name, q);
    vec3 e = grow::earthDir(lat, lon);
    if (q.v[grow::EA_TILT] > .5f) {
        const float c = cosf(grow::EARTH_TILT), s = sinf(grow::EARTH_TILT);
        e = V(e.x * c + e.y * s, e.y * c - e.x * s, e.z);
    }
    const vec3 to = -e;
    A.cam = camAt(d.parts[0].p + V(0, grow::earthIs(q).mid, 0), yawOf(to), pitchOf(to), dist);
    A.s.sky = earthSky();
    A.s.sky.v[SK_AZ] = wrapAngle(yawOf(e) - 150 * PI / 180 + side * PI / 180) * 180 / PI;
    A.airy = A.reframe = false;
    A.piece = -1;
    A.noteT = 0;
    settle();
    const double t0 = now_();
    shot(name, false);
    LOG("  drawn in %.0f ms", (now_() - t0) * 1000);
}
static void earthScenes() {
    A.size(1280, 720, 1);
    A.show(firstScene());
    A.autoSky = true;
    A.openGrown("Earth, 1 to 100,000");
    settle();
    A.noteT = 0;
    shot("earth_first", true);
    CHECK(A.s.sky.v[SK_NIGHT] > .5f, "it opens in space");
    A.openGrown("oak");
    settle();
    CHECK(A.s.sky.v[SK_NIGHT] < .5f, "and an oak does not");
    const char *one = "Earth, 1 to 100,000", *tall = "Earth, mountains 15 times as high";
    earthShot("earth_africa", one, 12, 20, 170);
    earthShot("earth_pacific", one, 5, -165, 170, -60);
    earthShot("earth_pole", one, 80, 20, 170);
    earthShot("earth_night", one, 40, 10, 150, 168);
    earthShot("earth_texas", one, 32.75f, -97.33f, 76);
    earthShot("earth_clouds", "Earth under its clouds", 15, -60, 170);
    earthShot("earth_himalaya", tall, 30, 86, 92, 75);
    earthShot("earth_dry", "Earth without its water", 20, -45, 165, 60);
    earthShot("earth_lines", "Earth with map lines", 30, 60, 170);
    earthShot("earth_cut", "Earth, cut open", 28, -100, 190, 35);
    earthShot("earth_andes", tall, -20, -66, 90, 80);
    A.cam.p += V(0, -8, 0);
    A.cam.pitch += .55f; // along the ground
    shot("earth_andes_low", false);
    A.openGrown("desk globe");
    A.s.sky = skyDefault(SKY_FIRST_OWN);
    settle();
    A.reframe = false;
    A.piece = -1;
    A.noteT = 0;
    shot("earth_desk", false);
    A.openGrown(one); // in blocks
    A.piece = -1;
    A.s.lay.block = 2;
    settle();
    A.noteT = 0;
    shot("earth_blocks", false);
    A.s.lay.block = 0;
    { // beside something everybody knows the size of
        Scene s = firstScene();
        setLand(s, cityGen(), 0, 4242);
        s.lay.mode = LAY_ENDLESS;
        s.sky = citySky();
        A.show(s);
        settle();
        const bool spin = A.placeSpin;
        const float vary = A.placeVary;
        A.placeSpin = false, A.placeVary = 0, A.placeSize = 1, A.placeUp = 0;
        A.item = std::string("grown:") + one;
        const float ox = fw::AT[0][0] * TILE, oz = fw::AT[0][1] * TILE;
        const vec3 at = V(80 - ox, 0, 470 - oz);
        A.cam = camAt(V(at.x + 60, 70, at.z - 30), .75f, -.12f, 40); // on the tile it goes to
        settle();
        A.placeOne(at);
        A.endTouch();
        settle();
        int there = 0;
        if (Live* l = A.at(0, 0))
            for (const Part& p : l->d->parts) there += lib().m[p.mesh].earth != 0;
        CHECK(there == 1, "it stands in Fort Worth");
        A.cam = camAt(V(at.x + 60, 70, at.z - 30), .75f, -.12f, 420);
        A.airy = A.reframe = false;
        A.noteT = 0;
        settle();
        shot("earth_fort_worth", false);
        A.placeSpin = spin, A.placeVary = vary;
    }
    A.grid = true;
    A.show(firstScene());
    A.size(1600, 900, 1);
}
// ---- 1 to 1,000: planet.h and flight.h
static void planetShot(const char* name, float hour = 1e9f) { // hour: how far to the east of here the sun stands, in degrees
    const planet::Ball b = A.ball();
    float lat, lon;
    planet::degrees(planet::standAt(b, A.cam.p).dir, lat, lon);
    if (hour < 1e8f) A.sunOver(b, clampf(lat * .3f, -23, 23), lon + hour);
    A.noteT = 0;
    settle();
    const double t0 = now_();
    shot(name, false);
    LOG("  %d squares, drawn in %.0f ms", (int)A.f.globe.sq.size(), (now_() - t0) * 1000);
}
static void planetRules() {
    using namespace planet;
    double t0 = now_();
    const EarthFine& e = earthFine();
    size_t deep = 0, most = 0;
    for (int i = 0; i < e.gw * e.gh; i++) deep += e.riv[3 + i * 2], most = tmax(most, (size_t)e.riv[3 + i * 2]);
    CHECK(e.w == 8640 && e.h == 4320 && deep > 10000, "coasts and rivers are there, in %.0f ms: %d pieces of river in the grid, at most %d in a cell", (now_() - t0) * 1000, (int)deep, (int)most);
    static const struct {
        const char* name;
        float lat, lon, lo, hi;
        int wet;
    } AT[] = { { "Himalaya", 27.99f, 86.93f, 4.5f, 9.6f, 0 }, { "Tibet", 33, 88, 4, 6.6f, 0 }, { "Fort Worth", 32.755f, -97.33f, .01f, .7f, 0 }, { "mid Atlantic", 0, -30, 0, 0, 1 }, { "the Sahara", 23, 10, .2f, 2.6f, 0 }, { "Isle of Wight", 50.68f, -1.3f, .005f, .5f, 0 },
               { "Manhattan's bay", 40.45f, -73.9f, 0, .001f, 1 }, { "Lake Superior", 47.7f, -87.5f, 0, .5f, 1 }, { "the English Channel", 50.2f, -.5f, 0, .02f, 1 } };
    for (auto& a : AT) {
        const Spot s = spotAt(dirOf(a.lat, a.lon), 1, false);
        CHECK(s.h >= a.lo && s.h <= a.hi && (s.sd < 0) == (a.wet == 1), "1 to 1,000, %s: %.3f m high, %s, a river %.1f m away", a.name, s.h, s.sd < 0 ? "water" : "land", s.river);
    }
    int wet = 0;
    for (int i = 0; i < NPLACE; i++)
        if (!PLACES[i].sight) {
            float best = -9;
            for (int k = 0; k < 9; k++) best = tmax(best, spotAt(moved(dirOf(PLACES[i].lat, PLACES[i].lon), k & 1 ? D(.3, 1, .2) : D(1, .1, -.4), k * 1.2 - 4.8), 1, false).sd);
            if (best < 0) wet++, LOG("  %s lies in the water", PLACES[i].name);
        }
    CHECK(!wet, "%d places, no city in the sea", NPLACE);
    t0 = now_();
    float sum = 0;
    for (int i = 0; i < 2000; i++) sum += spotAt(dirOf(i * .04 - 40, i * .17 - 170), 1, false).h;
    LOG("  one look at the ground takes %.1f us (%.0f)", (now_() - t0) * 1e6 / 2000, sum);
}
static void planetFlight() {
    using namespace planet;
    { // a desk globe whose scale is turned up: in its place, whole and with nothing under it
        grow::Made g;
        grow::parse(lib().m[A.at(0, 0)->d->parts[0].mesh].name, g);
        g.v[grow::EA_BIG] = .003f, g.v[grow::EA_STAND] = 1, g.v[grow::EA_SHOW] = 2;
        const grow::EarthIs e = grow::earthIs(g);
        CHECK(e.big && fabsf(e.mid - 6356.75f) < 1 && !(e.code & 1), "the size, the stand and the cut do not move it: its middle is at %.2f m", e.mid);
    }
    const Ball b = A.ball();
    CHECK(b.on, "it is on show");
    A.goTo(find("Alps"), true);
    Input in;
    memset((void*)&in, 0, offsetof(Input, chars));
    in.x = A.vpX + A.vpW * .5f, in.y = A.vpY + A.vpH * .5f;
    auto over = [&] { const Stand s = standAt(b, A.cam.p); return s.h - spotAt(b, s.dir).h; };
    float lo = 1e9f;
    for (int i = 0; i < 400; i++) A.move(in, true, false, false, 3, 14, .016f, false), lo = tmin(lo, over());
    CHECK(lo > EYE * .98f, "dragged over the Alps it never goes under ground: %.2f m at the lowest", lo);
    in.wheel = 1;
    for (int i = 0; i < 80; i++) A.move(in, false, false, false, 0, 0, .016f, false);
    CHECK(fabsf(over() - EYE) < .02f && A.cam.pitch > -.4f, "the wheel ends %.2f m over the ground, looking ahead (%.2f)", over(), A.cam.pitch);
    in.wheel = -1;
    for (int i = 0; i < 120; i++) A.move(in, false, false, false, 0, 0, .016f, false);
    CHECK(over() > TOP * .9f && A.cam.pitch < -1.4f, "and the other way %.0f m, looking down (%.2f)", over(), A.cam.pitch);
    in.wheel = 0;
    A.standOn(b, dirOf(89.6, 10), 30, 0, -.3f); // over the pole: the view must not jump
    float jump = 0;
    vec3 was = A.look_().f;
    for (int i = 0; i < 300; i++) {
        A.move(in, true, false, false, 0, 9, .016f, false);
        const vec3 now = A.look_().f;
        jump = tmax(jump, len(now - was));
        was = now;
    }
    float lat, lon;
    degrees(standAt(b, A.cam.p).dir, lat, lon);
    CHECK(jump < .02f && fabsf(lon - 10) > 90, "across the north pole to %.1f, %.1f: the view turns %.4f at most", lat, lon, jump);
    A.goTo(find("Tokyo"), true);
    A.goTo(find("Lima"), false);
    lo = 1e9f;
    int n = 0;
    float top = 0;
    for (; n < 2000 && A.trip.on; n++) A.move(in, false, false, false, 0, 0, .016f, false), lo = tmin(lo, over()), top = tmax(top, over());
    degrees(standAt(b, A.cam.p).dir, lat, lon);
    CHECK(!A.trip.on && lo > EYE * .98f && apart(lat, lon, -12.06f, -77.03f) < 60, "a trip from Tokyo to Lima takes %.1f s, up to %.0f m, never under ground (%.2f m)", n * .016f, top, lo);
}
static void planetScenes(bool some) {
    using namespace planet;
    A.size(1280, 720, 1);
    A.show(firstScene());
    A.autoSky = true;
    A.look = LOOK_SMOOTH;
    A.openGrown("Earth, 1 to 1,000");
    settle();
    planetFlight();
    A.openGrown("Earth, 1 to 1,000");
    settle();
    A.noteT = 0;
    shot("planet_first", true);
    planetShot("planet_space");
    const Ball b = A.ball();
    struct Go {
        const char *name, *place;
        float sun;
    };
    static const Go GO[] = { { "planet_fort_worth", "Fort Worth", 40 }, { "planet_new_york", "New York", 45 }, { "planet_himalaya", "Mount Everest", -60 }, { "planet_alps", "Alps", 60 }, { "planet_nile", "Nile Delta", 30 }, { "planet_fjords", "Norwegian fjords", 40 }, { "planet_canyon", "Grand Canyon", -65 },
                             { "planet_greece", "Greek islands", 30 }, { "planet_sahara", "Sahara dunes", -62 }, { "planet_japan", "Japan", 40 }, { "planet_amazon", "Amazon", 30 }, { "planet_night", "Italy", 165 }, { "planet_hawaii", "Hawaii", -70 }, { "planet_south", "Antarctic Peninsula", 30 } };
    for (const Go& g : GO) {
        if (some && &g > GO + 3) break;
        A.goTo(find(g.place), true);
        planetShot(g.name, g.sun);
    }
    A.standOn(b, dirOf(46.35, 9.3), 1.7f, .6f, -.03f); // on foot, eyes 1.7 m up
    planetShot("planet_foot_alps", 55);
    A.standOn(b, dirOf(32.68, -97.33), .5f, 0, -.05f);
    planetShot("planet_foot_worth", -76);
    A.standOn(b, dirOf(36.2, 24.6), 1.2f, .5f, 0);
    planetShot("planet_foot_sea", 84);
    A.standOn(b, dirOf(33, 150), 14, 1.2f, -.22f); // above the clouds
    planetShot("planet_clouds", 60);
    A.standOn(b, dirOf(20, -40), 420, 1.2f, -.33f); // the edge of the air
    planetShot("planet_edge", 80);
    A.goTo(find("New York"), true);
    A.noteT = 0;
    shot("planet_panel", true);
    if (some) return;
    A.openGrown("Earth, 1 to 1,000, without its water");
    settle();
    A.goTo(find("Hawaii"), true);
    planetShot("planet_dry", -60);
    A.openGrown("Earth, 1 to 1,000");
    A.s.lay.block = 2;
    A.s.style = style::def(1);
    settle();
    A.goTo(find("Italy"), true);
    planetShot("planet_style", 40);
    A.s.lay.block = 0;
    A.s.style = style::def(0);
    A.show(firstScene());
    A.size(1600, 900, 1);
}
static void earthTest(bool models, bool scenes, bool rules) {
    const bool all = !models && !scenes && !rules;
    if (all || models) planetRules(), planetScenes(false); // "earth models": the big one
    if (all || rules) earthRules();
    if (all || scenes) earthScenes();
}
