// flight.h - getting about on the Earth, 1 to 1,000: from out in space down to the ground, always with the feet toward its middle. Its page
// in the panel, and the names of the cities. What it looks like is in planet.h. Included by main.cpp.
#pragma once

planet::Ball App::ball() {
    Live* l = s.kind ? at(0, 0) : 0;
    return planet::ballIn(l ? l->d.get() : 0);
}
ViewDesc App::look_() const {
    ViewDesc v = viewOf(cam.p, cam.yaw, cam.pitch, 60, vpW / (float)vpH);
    if (s.kind)
        if (const planet::Ball b = const_cast<App*>(this)->ball(); b.on) planet::turnView(b, v);
    return v;
}
void App::standOn(const planet::Ball& b, planet::D3 dir, float over, float yaw, float pitch) { // over: the ground
    const float g = planet::spotAt(b, dir).h;
    cam.p = planet::placeAt(b, dir, g + clampf(over, planet::EYE, planet::TOP));
    cam.yaw = yaw - 2 * PI * floorf(yaw / (2 * PI) + .5f);
    cam.pitch = clampf(pitch, -PI / 2 + .02f, 1.5f);
}
void App::fly(const planet::Ball& b, const Input& in, bool lmb, bool rmb, bool mmb, float dx, float dy, float dt, bool typing) {
    using namespace planet;
    if (trip.on) {
        Trip& q = trip;
        if (lmb || rmb || mmb || in.wheel != 0) q.on = false;
        else {
            q.t = tmin(1.0f, q.t + dt / q.time);
            const float e = q.t * q.t * (3 - 2 * q.t);
            const double w = acos(tmax(-1.0, tmin(1.0, planet::dot(q.a, q.b))));
            const D3 dir = w < 1e-7 ? q.b : planet::norm(q.a * (sin((1 - e) * w) / sin(w)) + q.b * (sin(e * w) / sin(w)));
            const float up = q.far_ * .45f * sinf(PI * e) * sinf(PI * e), h = expf(lerpf(logf(q.h0), logf(q.h1), e)) + tmin(up, 9000.0f);
            float turn = q.yaw1 - q.yaw0;
            turn -= 2 * PI * floorf(turn / (2 * PI) + .5f);
            const float high = clampf(up / tmax(h, .1f), 0, 1), pit = lerpf(q.pit0, q.pit1, e);
            standOn(b, dir, h, q.yaw0 + turn * e, lerpf(pit, tmin(pit, usual(h)), high));
            if (q.t >= 1) q.on = false;
            return;
        }
    }
    const Stand s0 = standAt(b, cam.p);
    D3 dir = s0.dir;
    float yaw = cam.yaw, pitch = cam.pitch, over = tmax(EYE, s0.h - spotAt(b, dir).h);
    if (rmb) {
        yaw += dx * .0035f;
        pitch = clampf(pitch - dy * .0035f, -PI / 2 + .02f, 1.5f);
    }
    vec3 way = V(0, 0, 0); // as seen standing there, in meters: x to the right hand of north, y up, -z north
    const vec3 ahead = V(sinf(yaw), 0, -cosf(yaw)), right = V(cosf(yaw), 0, sinf(yaw));
    if (lmb || mmb) { // the ground goes with the mouse
        const float seen = tmin(over / tmax(sinf(tmax(-pitch, 0.0f)), .22f), 14000.0f), per = seen * 1.1547f / tmax(vpH, 1);
        way = way + (right * -dx + ahead * (dy / tmax(sinf(tmax(-pitch, 0.0f)), .35f))) * per;
    }
    if (in.wheel != 0) {
        const float f = powf(.84f, in.wheel);
        if (in.wheel > 0) { // closer to what is under the mouse
            const vec3 d = b.unturn(ray(in.x, in.y));
            const D3 eye = unoval(b.geo(cam.p)), r = planet::norm(unoval(D(d)));
            const double q = planet::dot(eye, r), c = planet::dot(eye, eye) - (ER + s0.h - over) * (ER + s0.h - over), root = q * q - c;
            if (root > 0 && -q - sqrt(root) > 0) {
                const D3 to = planet::norm(eye + r * (-q - sqrt(root)));
                const double w = acos(tmax(-1.0, tmin(1.0, planet::dot(dir, to))));
                if (w > 1e-7 && w * ER < over * 6 + 1) {
                    const vec3 e = into(s0, b.turn(to - dir));
                    way = way + V(e.x, 0, e.z) * (float)(w * ER * (1 - f) / tmax(sqrtf(e.x * e.x + e.z * e.z), 1e-12f));
                }
            }
        }
        const float was = usual(over);
        over = clampf(over * f, EYE, TOP);
        pitch = clampf(pitch + usual(over) - was, -PI / 2 + .02f, 1.5f); // from space one looks down, on the ground one looks ahead
        if (in.wheel < 0 && over > 1500) pitch = lerpf(pitch, usual(over), 1 - powf(.75f, -in.wheel)); // and never loses it
    }
    bool lift = false;
    if (!typing) {
        auto key = [](int c) { return !g_test && (GetAsyncKeyState(c) & 0x8000) != 0; };
        const vec3 f = dirFrom(yaw, pitch);
        vec3 g = V(0, 0, 0);
        if (key('W')) g += f;
        if (key('S')) g += -f;
        if (key('D')) g += right;
        if (key('A')) g += -right;
        if (key('E')) g += V(0, 1, 0);
        if (key('Q')) g += V(0, -1, 0);
        if (::dot(g, g) > 0 && !key(VK_CONTROL)) {
            g = ::norm(g) * (tmin(over * .9f + 1.1f, 6000.0f) * (key(VK_SHIFT) ? 4.0f : 1.0f) * dt);
            way = way + V(g.x, 0, g.z);
            over += g.y;
            lift = true;
        }
    }
    const float m = sqrtf(way.x * way.x + way.z * way.z);
    if (m > 1e-7f) {
        const float keep = spotAt(b, dir).h + over; // while flying, hills pass under one instead of shaking one about
        const vec3 fw = outOf(s0, dirFrom(yaw, 0));
        const D3 to = moved(dir, D(b.unturn(outOf(s0, way))), m);
        const Stand s1 = standAt(b, placeAt(b, to, s0.h));
        // the way one looks is carried along: near a pole north turns round quickly, and the view must not
        const vec3 axis = ::cross(s0.u, s1.u), f1 = fw + ::cross(axis, fw) + ::cross(axis, ::cross(axis, fw)) * (1 / (1 + ::dot(s0.u, s1.u)));
        yaw = yawOf(into(s1, f1));
        dir = to;
        const float g1 = spotAt(b, dir).h;
        over = over > 3 ? tmax(keep - g1, tmin(over * .5f, 3.0f)) : tmax(keep - g1, over * .97f);
    }
    if (lift || rmb || in.wheel != 0 || m > 1e-7f || s0.h - spotAt(b, s0.dir).h < EYE * .9f) standOn(b, dir, over, yaw, pitch); // else not a digit changes
}
void App::goTo(int i, bool now) {
    const planet::Ball b = ball();
    if (!b.on || i < 0 || i >= planet::NPLACE) return;
    const planet::Place& p = planet::PLACES[i];
    float over, pitch, back;
    planet::aimFor(p, over, pitch, back);
    const planet::D3 to = planet::dirOf(p.lat, p.lon), n = planet::cross(to, planet::norm(planet::D(to.z, 0, -to.x)));
    const float yaw = p.lat > 0 || fabsf(p.lat) > 80 ? 0 : PI; // looking away from the equator, so that the sun does not stand behind it
    const planet::D3 from = planet::moved(to, n, p.lat > 0 || fabsf(p.lat) > 80 ? -back : back);
    const planet::Stand s0 = planet::standAt(b, cam.p);
    const float h0 = planet::spotAt(b, s0.dir).h, peak = tmax(planet::spotAt(b, to).h, 0.0f), here = planet::spotAt(b, from).h;
    over = tmax(over, peak + over * .6f - here);
    if (now) {
        trip.on = false;
        return standOn(b, from, over, yaw, pitch);
    }
    planet::Trip t;
    t.on = true;
    t.a = s0.dir, t.b = from;
    t.h0 = tmax(planet::EYE, s0.h - h0), t.h1 = over;
    t.yaw0 = cam.yaw, t.yaw1 = yaw, t.pit0 = cam.pitch, t.pit1 = pitch;
    t.far_ = (float)(acos(tmax(-1.0, tmin(1.0, planet::dot(t.a, t.b)))) * planet::ER);
    t.time = clampf(1.2f + .45f * fabsf(log2f((t.h0 + t.far_) / t.h1)), 1.5f, 6);
    trip = t;
}
void App::goUp(bool now) {
    const planet::Ball b = ball();
    if (!b.on) return;
    const planet::Stand s0 = planet::standAt(b, cam.p);
    if (now) {
        trip.on = false;
        return standOn(b, s0.dir, 14500, 0, -PI / 2);
    }
    planet::Trip t;
    t.on = true;
    t.a = t.b = s0.dir;
    t.h0 = tmax(planet::EYE, s0.h - planet::spotAt(b, s0.dir).h), t.h1 = 14500;
    t.yaw0 = cam.yaw, t.pit0 = cam.pitch, t.pit1 = -PI / 2 + .02f;
    t.time = 3.5f;
    trip = t;
}
void App::sunOver(const planet::Ball& b, float lat, float lon) {
    const vec3 d = b.turn(planet::dirOf(lat, lon));
    s.sky.v[SK_AZ] = wrapAngle(yawOf(d) - 150 * PI / 180) * 180 / PI;
    s.sky.v[SK_EL] = pitchOf(d) * 180 / PI;
}
void App::earthRows(float x, float& y, float w1) {
    const float K = k;
    const planet::Ball b = ball();
    if (!b.on) return;
    const planet::Stand st = planet::standAt(b, cam.p);
    float lat, lon, far_;
    planet::degrees(st.dir, lat, lon);
    const planet::Spot g = planet::spotAt(b, st.dir);
    const int near_ = planet::nearest(lat, lon, far_);
    ui.heading(x, y, w1, "where you are");
    y += 13 * K;
    ui.write(x, y, planet::degreesText(lat, lon), BODY, INK);
    y += 16 * K;
    char t[160];
    const float over = tmax(0.0f, st.h - g.h);
    snprintf(t, sizeof t, over < 100 ? "%.2f m up, which is %.1f km" : "%.0f m up, which is %.0f km", over, over);
    ui.write(x, y, t, BODY, INK);
    y += 16 * K;
    if (g.sd < 0) snprintf(t, sizeof t, g.km < 0 ? "over water, %.2f m deep" : "over a lake", -g.km);
    else snprintf(t, sizeof t, "the ground is %.2f m above the sea", g.h);
    ui.write(x, y, t, BODY, INK);
    y += 16 * K;
    snprintf(t, sizeof t, "%s is %.0f m from here", planet::PLACES[near_].name, far_);
    ui.write(x, y, t, BODY, SOFT, 0, w1);
    y += 20 * K;
    ui.wrap(x, y, w1, "A meter here is a kilometer. Left drag turns it, the wheel goes down to the ground, W A S D fly.", SMALL, SOFT, 14 * K);
    ui.heading(x, y, w1, "go to");
    y += 6 * K;
    ui.field("eplace", x, y, w1, 26 * K, placeWord, "a city, a mountain, a sea");
    y += 32 * K;
    auto low = [](const std::string& a) { std::string o; for (char c : a) o += (char)tolower((u8)c); return o; };
    const std::string want_ = low(placeWord);
    static const char* const FIRST[10] = { "Fort Worth", "New York", "London", "Hong Kong", "Mount Everest", "Grand Canyon", "Nile Delta", "Norwegian fjords", "Alps", "Hawaii" };
    const float bw = floorf((w1 - 5 * K) / 2);
    int n = 0;
    auto one = [&](int i) {
        if (i >= planet::NPLACE) return;
        if (ui.button("epl" + std::to_string(i), x + (n % 2) * (bw + 5 * K), y, bw, 23 * K, planet::PLACES[i].name)) goTo(i, false);
        if (n++ % 2) y += 27 * K;
    };
    if (want_.empty())
        for (const char* i : FIRST) one(planet::find(i));
    else
        for (int i = 0; i < planet::NPLACE && n < 12; i++)
            if (low(planet::PLACES[i].name).find(want_) != std::string::npos) one(i);
    if (n % 2) y += 27 * K;
    if (!n) {
        ui.write(x, y + 13 * K, "not on the list", SMALL, SOFT);
        y += 20 * K;
    }
    if (ui.button("eup", x, y, w1, 24 * K, "Out into space")) goUp(false);
    ui.heading(x, y += 26 * K, w1, "time of day here");
    y += 6 * K;
    static const char* const T[4] = { "Morning", "Noon", "Evening", "Night" };
    const int q = ui.segments("etime", x, y, w1, 24 * K, T, 4, -1);
    if (q >= 0) sunOver(b, clampf(lat * .3f, -23.4f, 23.4f), lon + (q == 0 ? 72 : q == 1 ? 18 : q == 2 ? -80 : 180)), autoSky = false;
    y += 30 * K;
    ui.toggle("enames", x, y, w1, "names of places", names);
}
void App::placeNames() {
    const planet::Ball b = names && s.kind ? ball() : planet::Ball();
    if (!b.on || !panels) return;
    const float K = k;
    const planet::Stand st = planet::standAt(b, cam.p);
    float lat, lon;
    planet::degrees(st.dir, lat, lon);
    struct Box {
        float x0, y0, x1, y1;
    };
    std::vector<Box> put;
    std::vector<int> order(planet::NPLACE);
    for (int i = 0; i < planet::NPLACE; i++) order[i] = i;
    auto rank = [](int i) { const planet::Place& p = planet::PLACES[i]; return p.sight ? tmin(p.much * .02f, 6.0f) : p.much; };
    std::sort(order.begin(), order.end(), [&](int a, int c) { return rank(a) > rank(c); });
    ui.clip((float)vpX, (float)vpY, (float)vpW, (float)vpH);
    const float edge = sqrtf(tmax(0.0f, st.h) * (2 * 6371 + tmax(0.0f, st.h)));
    int n = 0;
    for (int i : order) {
        if (n >= 26) break;
        const planet::Place& p = planet::PLACES[i];
        const planet::D3 d = planet::dirOf(p.lat, p.lon);
        const float g = tmax(planet::apart(lat, lon, p.lat, p.lon), .0f);
        if (g > edge * 1.6f + 400 && st.h < 20000) continue;
        const float h = planet::spotAt(d, b.tall, (b.code & 1) != 0, 2).h; // a rough one will do
        const vec3 w = planet::placeAt(b, d, h + (st.h < 40 ? .35f : 0));
        const float far_ = len(w - cam.p) / b.s;
        if (far_ > edge + sqrtf(tmax(h, 0.0f) * 2 * 6371) + 2) continue; // behind the horizon
        if (far_ > 900 * (.35f + rank(i)) + st.h * .8f || (p.sight && p.much > 500 && st.h < 60)) continue;
        float x, y;
        if (!onScreen(w, x, y)) continue;
        x = floorf(x), y = floorf(y);
        const float wd = ui.font.width(p.name, SMALL);
        const Box q = { x - 4 * K, y - 9 * K, x + wd + 12 * K, y + 9 * K };
        if (q.x1 < vpX || q.x0 > vpX + vpW || q.y1 < vpY || q.y0 > vpY + vpH) continue;
        bool free_ = true;
        for (const Box& o : put) free_ = free_ && (q.x0 > o.x1 || q.x1 < o.x0 || q.y0 > o.y1 || q.y1 < o.y0);
        if (!free_) continue;
        put.push_back(q);
        n++;
        const float r = (p.sight ? 1.5f : 2.0f) * K;
        ui.rect(x - r - K, y - r - K, 2 * r + 2 * K, 2 * r + 2 * K, INK, .7f);
        ui.rect(x - r, y - r, 2 * r, 2 * r, WHITE);
        const float ty = ui.mid(y - 7 * K, 14 * K, SMALL);
        ui.write(x + 7 * K + K, ty + K, p.name, SMALL, INK);
        ui.write(x + 7 * K, ty, p.name, SMALL, WHITE);
    }
    ui.noClip();
}
