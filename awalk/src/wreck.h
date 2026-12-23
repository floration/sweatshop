// wreck.h - what a car does once nobody is driving it. A rigid body with sixteen places to land on: four tires that roll one way
// and scrub the other, four bumper corners, four shoulders and the corners of the roof. Everything is per kilo, so mass only
// matters when two cars meet. Included by sim.h, after Car.
#pragma once

enum Dent { D_FRONT, D_REAR, D_LEFT, D_RIGHT, D_ROOF, NDENT };
struct Bump { float imp, slide; vec3 at, slideAt; int popped; bool down; };   // the hardest knock of the step, the fastest scrape, wheels torn off (bits), touching anything

static const BodySpec& specOf(const Car& c) { return c.kind == K_TRAFFIC ? TRAFFIC[c.model] : CARS[c.model].b; }
static bool isTruck(const Car& c) { return c.kind == K_TRAFFIC && c.model == 5; }
static float comH(const Car& c) { return isTruck(c) ? 1.15f : .50f; }                  // how high the middle of its weight sits
static vec3 invInertia(const Car& c) { const BodySpec& b = specOf(c); float H = isTruck(c) ? 3.0f : b.H; return V(12 / (H * H + b.L * b.L), 12 / (b.W * b.W + b.L * b.L), 12 / (b.W * b.W + H * H)); }
static vec3 spinFrom(const Car& c, vec3 torque) { return qrot(c.q, qrot(qconj(c.q), torque) * invInertia(c)); }

static void hull(const Car& c, vec3* p) {   // from the middle of the weight; x right, y up, forward is -z
    const BodySpec& b = specOf(c); float h = comH(c), w = b.W * .5f; bool tr = isTruck(c);
    for (int i = 0; i < 4; i++) {
        float s = i & 1 ? 1.0f : -1.0f; bool fr = i < 2; float lift = c.lost >> i & 1 ? .24f : 0;
        p[i] = V(s * (w - .12f), lift - h, -(fr ? b.zf : b.zr)); p[4 + i] = V(s * w * .84f, (tr ? .75f : .42f) - h, (fr ? -1 : 1) * b.L * .485f);
        p[8 + i] = V(s * w * .98f, (tr ? 1.8f : b.top[2][1] - .06f) - h, (fr ? -1 : 1) * b.L * .32f);
        p[12 + i] = tr ? V(s * 1.16f, 3.08f - h, fr ? -1.2f : 3.5f) : V(s * w * b.gb * (1 - b.tum) * .94f, b.H - .03f - h, -b.L * (.5f - (fr ? b.roofF : b.roofR))); }
}
static int dentAt(const Car& c, vec3 at) {   // which panel is this point of the world nearest to
    vec3 l = qrot(qconj(c.crashed ? c.q : qyaw(c.yaw())), at - c.p); const BodySpec& b = specOf(c); if (l.y > b.H * .8f) return D_ROOF;
    float z = -l.z / (b.L * .5f), x = l.x / (b.W * .5f); return fabsf(z) > fabsf(x) * .75f ? (z > 0 ? D_FRONT : D_REAR) : x < 0 ? D_LEFT : D_RIGHT; }
static void dent(Car& c, vec3 at, float k) { float& d = c.dent[dentAt(c, at)]; d = tmin(1.0f, d + k); }

static Bump tumble(Car& c, const Track& T, float dt, float wet, u32& rs) {
    Bump out = { 0, 0, c.p, c.p, 0, false }; float h0 = comH(c); vec3 com = c.p + V(0, h0, 0), pt[16]; hull(c, pt); vec3 inv = invInertia(c);
    T.locate(c.path, c.p, c.s, c.lat); RoadAt q = T.at(c.path, c.s); float lim = c.path ? BWALL : WALL, dy = c.path ? 0 : tmax(-.3f, T.surf(c.s, clampf(c.lat, -9.8f, 9.8f)) - q.p.y); bool off = c.path > 0 || fabsf(c.lat) > HW;
    vec3 up = norm(V(-q.grade * q.f.x, 1, -q.grade * q.f.z)); int n = tmax(1, (int)ceilf(dt / .0045f)); float h = dt / n;
    for (int s = 0; s < n; s++) {
        c.cv.y -= 16 * h; com += c.cv * h; float wl = len(c.cw); if (wl > 15) { c.cw = c.cw * (15 / wl); wl = 15; } if (wl > 1e-4f) c.q = qnorm(qmul(qaxis(c.cw, wl * h), c.q));
        vec3 fw = qrot(c.q, V(0, 0, -1)), r[16]; float deep = 0, push = 0; bool touch = false; for (int i = 0; i < 16; i++) r[i] = qrot(c.q, pt[i]);
        auto spin = [&](vec3 t) { return qrot(c.q, qrot(qconj(c.q), t) * inv); };
        for (int it = 0; it < 3; it++) for (int i = 0; i < 16; i++) {
            vec3 P = com + r[i], d = P - q.p; float along = dot(d, q.f), gy = q.p.y + dy + q.grade * along, in = gy - P.y; bool tire = i < 4 && !(c.lost >> i & 1);
            for (int wall = 0; wall < 2; wall++) {
                vec3 nn = up; if (wall) { float l = dot(d, q.r); in = fabsf(l) - lim; if (in <= 0 || (P.y > gy + 1.1f && q.tun < .5f)) continue; nn = q.r * (l > 0 ? -1.0f : 1.0f); if (in > fabsf(push)) push = l > 0 ? -in : in; } else if (in <= 0) continue; else deep = tmax(deep, in);
                touch = true; vec3 v = c.cv + cross(c.cw, r[i]); float vn = dot(v, nn), J = 0; if (vn < 0) {
                    float e = it || vn > -2.2f ? 0 : tire ? .16f : .30f; J = -(1 + e) * vn / (1 + dot(cross(spin(cross(r[i], nn)), r[i]), nn)); c.cv += nn * J; c.cw += spin(cross(r[i], nn * J)); }
                if (it == 0 && J > out.imp) { out.imp = J; out.at = P; } if (it == 0 && J > 1.5f) { if (i >= 4) { int z = i >= 12 ? D_ROOF : i >= 8 ? (pt[i].x < 0 ? D_LEFT : D_RIGHT) : i < 6 ? D_FRONT : D_REAR; c.dent[z] = tmin(1.0f, c.dent[z] + J * .045f); } else if (tire && J > 1.5f && c.kind != K_TRAFFIC && rnd01(rs) < J * .13f) { c.lost |= 1 << i; out.popped |= 1 << i; } }
                v = c.cv + cross(c.cw, r[i]); vec3 t = v - nn * dot(v, nn); float vt = len(t); if (vt < .01f) continue; float jn = tmax(J, it ? 0.0f : 16 * h * .25f);
                if (!tire || wall) { if (vt > out.slide) { out.slide = vt; out.slideAt = P; } vec3 td = t * (1 / vt); float k = 1 + dot(cross(spin(cross(r[i], td)), r[i]), td), j = tmin(vt / k, (wall ? .30f : off ? .74f : .56f) * jn); c.cv -= td * j; c.cw -= spin(cross(r[i], td * j)); }
                else { vec3 a = norm(fw - nn * dot(fw, nn)), b = cross(nn, a); for (int ax = 0; ax < 2; ax++) { vec3 td = ax ? b : a; float vv = dot(c.cv + cross(c.cw, r[i]), td), k = 1 + dot(cross(spin(cross(r[i], td)), r[i]), td), mu = (ax ? .85f : off ? .70f : .60f) * wet, j = clampf(vv / k, -mu * jn, mu * jn); c.cv -= td * j; c.cw -= spin(cross(r[i], td * j)); } } } }
        if (deep > .012f) com.y += (deep - .012f) * .30f; com += q.r * (push * .4f);
        float l = dot(com - q.p, q.r), hard = lim - .5f; if (fabsf(l) > hard) { float sg = l > 0 ? 1.0f : -1.0f, o = dot(c.cv, q.r) * sg; com -= q.r * (l - hard * sg); if (o > 0) c.cv -= q.r * (o * 1.25f * sg); }
        if (q.tun > .5f && com.y > q.p.y + 4.0f) { com.y = q.p.y + 4.0f; c.cv.y = tmin(c.cv.y, 0.0f); }
        if (touch) { out.down = true; c.cw = c.cw * expf(-.55f * h); if (len(c.cv) < .8f && len(c.cw) < .7f) c.still += h; else c.still = tmax(0.0f, c.still - h); if (c.still > .15f) { c.cv = c.cv * expf(-12 * h); c.cw = c.cw * expf(-12 * h); } } else c.cw = c.cw * expf(-.10f * h); }
    c.p = com - V(0, h0, 0); T.locate(c.path, c.p, c.s, c.lat); return out;
}
