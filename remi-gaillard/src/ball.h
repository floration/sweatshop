// ball.h - the football as a rigid body. SI units everywhere (m, kg, s, N, rad), double precision, no randomness: the same
// inputs give the same bits. Nothing in here knows about the game or the renderer.
//
// State:    position, orientation (quaternion), linear velocity, ANGULAR MOMENTUM. Angular velocity comes out of the momentum
//           through the world inertia tensor, so spin is conserved exactly in free flight and the gyroscopic wobble of a
//           ball with a heavy spot (the valve) is simply there, without a term of its own that could blow up.
// Air:      drag with the drag crisis (Reynolds number) and a spin part, Magnus lift, wandering side force of a ball that
//           hardly spins (the knuckleball), wind and gusts, buoyancy, spin decay. Integrated kick-drift-kick, midpoint per kick.
// Contact:  continuous: the time of impact is found inside the substep, the ball is moved there, an impulse is solved, and the
//           rest of the substep goes on from there. The impulse has a normal part (restitution that falls with speed, off for
//           slow contacts), a friction part at the contact point (static grip or kinetic sliding), a drilling part (spin around
//           the normal, over the contact patch) and rolling resistance. How deep the ball is squeezed sets the patch and the lever.
#pragma once
#include "base.h"

struct d3 { double x, y, z; };
static inline d3 D(double x, double y, double z) { d3 r = { x, y, z }; return r; }
static inline d3 D(vec3 a) { return D(a.x, a.y, a.z); }
static inline vec3 F(d3 a) { return V((float)a.x, (float)a.y, (float)a.z); }
static inline d3 operator+(d3 a, d3 b) { return D(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline d3 operator-(d3 a, d3 b) { return D(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline d3 operator-(d3 a) { return D(-a.x, -a.y, -a.z); }
static inline d3 operator*(d3 a, double s) { return D(a.x * s, a.y * s, a.z * s); }
static inline d3& operator+=(d3& a, d3 b) { a = a + b; return a; }
static inline double dot(d3 a, d3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline d3 cross(d3 a, d3 b) { return D(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline double len(d3 a) { return sqrt(dot(a, a)); }
static inline double len2d(d3 a) { return sqrt(a.x * a.x + a.z * a.z); }
static inline d3 norm(d3 a, d3 other = D(0, 1, 0)) { double l = len(a); return l > 1e-12 ? a * (1 / l) : other; }
static inline d3 flat(d3 a) { return D(a.x, 0, a.z); }
static inline double clampd(double x, double a, double b) { return x < a ? a : x > b ? b : x; }
static inline double smoothd(double a, double b, double x) { double t = clampd((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }

struct quat { double w, x, y, z; };
static inline quat qmul(quat a, quat b) { quat r = { a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w }; return r; }
static inline quat qnorm(quat q) { double l = 1 / sqrt(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z); quat r = { q.w * l, q.x * l, q.y * l, q.z * l }; return r; }
static inline d3 qrot(quat q, d3 v) { d3 u = D(q.x, q.y, q.z), t = cross(u, v) * 2; return v + t * q.w + cross(u, t); }
static inline d3 qinv(quat q, d3 v) { quat c = { q.w, -q.x, -q.y, -q.z }; return qrot(c, v); }
static inline quat qturn(d3 rv) { double a = len(rv); if (a < 1e-12) { quat i = { 1, 0, 0, 0 }; return i; } double s = sin(a / 2) / a; quat q = { cos(a / 2), rv.x * s, rv.y * s, rv.z * s }; return q; }

// what a surface does to a ball. bounce: restitution of a slow hit. grip / slide: static and kinetic friction. roll: rolling
// resistance (how far ahead of the middle the ground pushes back, over the radius). drag: blades, grains and mud holding the ball, 1/s.
// drill: how fast it eats spin around the vertical, 1/s
enum SurfId { SF_GRASS, SF_CONCRETE, SF_ICE, SF_SAND, SF_MUD, SF_RUBBER, SF_WOOD, SF_METAL, SF_NET, SF_BOOT, SF_BODY, SF_BALL, SF_FENCE, SF_HEDGE, SF_GUY, SF_BIN, SF_GLASS, SF_COUNT };
struct Surf { const char* name; double bounce, grip, slide, roll, drag, drill; };
static const Surf SURF0[SF_COUNT] = {
    { "GRASS",    0.68, 0.70, 0.55, 0.105, 0.10, 0.80 }, { "CONCRETE", 0.90, 0.75, 0.62, 0.012, 0.00, 0.10 }, { "ICE",      0.76, 0.05, 0.03, 0.004, 0.00, 0.02 },
    { "SAND",     0.18, 0.65, 0.60, 0.420, 1.40, 4.00 }, { "MUD",      0.36, 0.42, 0.32, 0.220, 0.70, 2.50 }, { "RUBBER",   0.94, 1.10, 0.95, 0.020, 0.00, 0.20 },
    { "WOOD",     0.80, 0.55, 0.42, 0.012, 0.00, 0.10 }, { "METAL",    0.82, 0.35, 0.28, 0.010, 0.00, 0.05 }, { "NET",      0.08, 0.90, 0.80, 0.100, 0.00, 3.00 },
    { "BOOT",     0.60, 0.65, 0.55, 0.000, 0.00, 0.00 }, { "BODY",     0.25, 0.60, 0.50, 0.000, 0.00, 0.00 }, { "BALL",     0.78, 0.35, 0.30, 0.000, 0.00, 0.00 },
    { "FENCE",    0.48, 0.50, 0.42, 0.010, 0.00, 0.10 }, { "HEDGE",    0.12, 0.90, 0.80, 0.100, 0.00, 3.00 }, { "READER",   0.32, 0.65, 0.55, 0.060, 0.00, 1.50 }, { "TRASH CAN", 0.34, 0.45, 0.38, 0.030, 0.00, 0.50 }, { "WINDOW", 0.45, 0.40, 0.32, 0.010, 0.00, 0.10 } };

struct BallParams {
    double radius = 0.11, mass = 0.43, casing = 0.008, valve = 0.012;      // a size 5 ball: a shell 8 mm thick, 1.2 % more inertia around two axes because of the valve
    double gravity = 9.81, airDensity = 1.2, viscosity = 1.5e-5, buoyancy = 1;
    double dragSlow = 0.47, dragFast = 0.19, crisis = 13.5, crisisWidth = 1.6, dragSpin = 0.25;      // drag coefficient below and above the speed where the air around the ball turns turbulent
    double magnus = 2.2, spinDecay = 0.012, knuckle = 0.30, windX = 0, windZ = 0, gust = 0;
    double stiffness = 52000, bounceLoss = 0.006, restSpeed = 0.25, tangentBounce = 0.12;      // N/m of the inflated ball; restitution lost per m/s; below this no bounce; how much the casing springs back sideways when it grips
    double footMass = 1.9;      // what the foot and shin weigh as far as the ball can tell
    double substeps = 4;
};

struct Impact { d3 p, n; double speed, slip, spin, jn, jt, depth, ms, e, lost; int surf, ball; bool grip; };

struct Ball {
    d3 p, v, L, w; quat q;
    d3 fDrag, fMagnus, fSide; double Re, Cd, Cl, S;                        // what the air does, for display
    bool touch, asleep; int surf; double slip, still; d3 tn; Impact hit;   // the contact of the last substep, and the last real knock
    double squash; d3 sqN;
};

// A solid thing the ball can hit. Boxes at any angle and capsules, both convex: that is what makes the sweep below exact
enum ShapeType { SH_BOX, SH_CAPSULE };
struct Shape { int type; d3 c, ax[3], h; double r, bound; int surf; float col[3]; int mat; bool solid, shadow, wall; float uv; };      // wall: stops the player only
#include "net.h"

struct Sole { bool on = false; int ball = 0; d3 vTop = { 0, 0, 0 }; double force = 30; };      // a foot resting on top of a ball, rolling it
struct Body { bool on = false; d3 a = { 0, 0, 0 }, b = { 0, 0, 0 }, v = { 0, 0, 0 }; double r = 0.17, low = 0.55; };       // the player's legs and chest

struct Phys {
    BallParams P; Surf surf[SF_COUNT]; std::vector<Shape> shapes; std::vector<Ball> balls; std::vector<Impact> events; Sole sole; Body body; double t = 0; int maxIter = 0; std::vector<Net> net; std::vector<d3> from; std::vector<Net::Hit> hits;
    int (*groundAt)(double x, double z) = 0; int ground = SF_GRASS; bool hasGround = true;
    Phys() { memcpy(surf, SURF0, sizeof surf); }

    // ---- inertia. A thick shell; the valve sits on the body's y axis, so the two axes across it carry a little more
    double shellI() const { double R = P.radius, r = tmax(0.0, R - P.casing); return r <= 0 ? 0.4 * P.mass * R * R : 0.4 * P.mass * (pow(R, 5) - pow(r, 5)) / (pow(R, 3) - pow(r, 3)); }
    d3 bodyI() const { double i = shellI(); return D(i * (1 + P.valve), i, i * (1 + P.valve)); }
    d3 invI(const Ball& b, d3 a) const { d3 I = bodyI(), l = qinv(b.q, a); return qrot(b.q, D(l.x / I.x, l.y / I.y, l.z / I.z)); }
    d3 mulI(const Ball& b, d3 a) const { d3 I = bodyI(), l = qinv(b.q, a); return qrot(b.q, D(l.x * I.x, l.y * I.y, l.z * I.z)); }
    void setSpin(Ball& b, d3 w) const { b.w = w; b.L = mulI(b, w); }
    double energyLin(const Ball& b) const { return 0.5 * P.mass * dot(b.v, b.v); }
    double energyRot(const Ball& b) const { return 0.5 * dot(b.w, b.L); }
    double energyPot(const Ball& b) const { return P.mass * P.gravity * (b.p.y - P.radius); }

    int add(d3 p) { Ball b; memset(&b, 0, sizeof b); b.p = p; b.q.w = 1; b.sqN = D(0, 1, 0); b.tn = D(0, 1, 0); b.hit.surf = -1; balls.push_back(b); return (int)balls.size() - 1; }

    // ---- air
    d3 windAt(d3 p) const {      // a few eddies of different sizes drifting past
        d3 w = D(P.windX, 0, P.windZ); if (P.gust <= 0) return w;
        double a = sin(0.9 * t + 0.31 * p.x) + 0.6 * sin(2.3 * t + 0.7 * p.z + 1.3) + 0.35 * sin(5.9 * t + 1.9 * p.x + 0.4), b = sin(1.1 * t + 0.27 * p.z + 2.1) + 0.6 * sin(2.7 * t + 0.6 * p.x) + 0.35 * sin(6.7 * t + 1.7 * p.z), c = sin(1.7 * t + 0.4 * p.x + 0.5 * p.z);
        return w + D(a, c * 0.35, b) * (P.gust * 0.6);
    }
    // acceleration from everything that is not a contact, and the torque of the air. store: keep the parts for display
    d3 forces(Ball& b, d3 v, d3& torque, bool store) const {
        const double R = P.radius, A = PI * R * R; d3 rel = v - windAt(b.p); double s = len(rel); d3 acc = D(0, -P.gravity + P.buoyancy * P.airDensity * (4.0 / 3) * PI * R * R * R * P.gravity / P.mass, 0); torque = D(0, 0, 0);
        if (store) { b.fDrag = b.fMagnus = b.fSide = D(0, 0, 0); b.Re = b.Cd = b.Cl = b.S = 0; }
        double wl = len(b.w);
        if (wl > 1e-6) torque = b.w * (-0.5 * P.airDensity * A * R * P.spinDecay * R * (s + wl * R));      // the air drags the surface along: slower spin, sooner in fast flight
        if (s < 1e-4) return acc;
        const double q = 0.5 * P.airDensity * A * s * s; d3 d = rel * (1 / s);
        // drag. The crisis is a Reynolds number; the parameter is the speed it happens at for a normal ball in normal air
        double Re = s * 2 * R / P.viscosity, reC = P.crisis * 0.22 / 1.5e-5, reW = P.crisisWidth * 0.22 / 1.5e-5;
        d3 wp = b.w - d * dot(b.w, d); double S = len(wp) * R / s, thin = 1 / (1 + exp((Re - reC) / reW));
        double Cd = P.dragFast + (P.dragSlow - P.dragFast) * thin + P.dragSpin * tmin(S, 1.0) * (1 - thin);
        d3 fd = d * (-q * Cd);
        // Magnus: across the flight, only the spin that is across it counts
        double Cl = P.magnus * S / (2 * S + 1); d3 fm = S > 1e-9 ? cross(norm(wp), d) * (q * Cl) : D(0, 0, 0);
        // knuckleball: with next to no spin the air lets go of the ball unevenly. Which way depends on how the
        // panels face the wind and on the wake, which stays on one side for some meters and then jumps over: the ball swerves all of a sudden
        double still = 1 - smoothd(0.03, 0.16, S), k = P.knuckle * still * (1 - 0.85 * thin); d3 fs = D(0, 0, 0);
        if (k > 1e-6) { d3 e1 = norm(cross(d, D(0, 1, 0)), D(1, 0, 0)), e2 = cross(e1, d), f = qinv(b.q, d);
            double s1 = sin(3.1 * f.x + 2.3 * f.y + 1.3) + sin(2.7 * f.z - 1.9 * f.x + 0.4), s2 = sin(2.7 * f.y + 2.9 * f.z + 2.2) + sin(3.1 * f.x + 2.1 * f.y + 5.0), w1 = sin(0.41 * b.p.x + 0.47 * b.p.z + 1.7 * t + s1), w2 = sin(0.38 * b.p.x - 0.43 * b.p.z + 2.1 * t + 1.9 + s2);
            fs = (e1 * (0.75 * tanh(5 * w1)) + e2 * (0.55 * tanh(5 * w2))) * (q * k); }
        if (store) { b.fDrag = fd; b.fMagnus = fm; b.fSide = fs; b.Re = Re; b.Cd = Cd; b.Cl = Cl; b.S = S; }
        return acc + (fd + fm + fs) * (1 / P.mass);
    }
    void kick(Ball& b, double h) {      // midpoint rule
        d3 tq, a = forces(b, b.v, tq, false); a = forces(b, b.v + a * (h / 2), tq, true); b.v += a * h; b.L += tq * h; b.w = invI(b, b.L);
    }

    // ---- shapes: how far p is from the surface (negative inside), and which way is out
    static double distTo(const Shape& s, d3 p, d3& n) {
        if (s.type == SH_CAPSULE) { d3 a = s.c - s.ax[1] * s.h.y, u = s.ax[1]; double k = clampd(dot(p - a, u), 0, 2 * s.h.y); d3 e = p - (a + u * k); double l = len(e); n = norm(e, s.ax[0]); return l - s.r; }
        d3 o = p - s.c; double l[3] = { dot(o, s.ax[0]), dot(o, s.ax[1]), dot(o, s.ax[2]) }, h[3] = { s.h.x, s.h.y, s.h.z }; d3 e = D(0, 0, 0); bool in = true; for (int i = 0; i < 3; i++) { double c = clampd(l[i], -h[i], h[i]); if (c != l[i]) in = false; e += s.ax[i] * (l[i] - c); }
        if (!in) { double d = len(e); n = e * (1 / d); return d; }
        int k = 0; double best = 1e30; for (int i = 0; i < 3; i++) { double g = h[i] - fabs(l[i]); if (g < best) { best = g; k = i; } } n = s.ax[k] * (l[k] < 0 ? -1.0 : 1.0); return -best;
    }
    // Time of impact of a sphere with a convex shape. At any moment the plane through the closest point keeps the two apart, so
    // it is safe to go gap / closing speed further; doing that again and again runs into the exact moment from the safe side.
    // A ball that is not closing in on that plane never hits. -1: no hit within tmax_
    static const double SKIN;
    template<class DIST> static double sweep(DIST dist, d3 p, d3 v, double R, double tmax_, d3& n) {
        double t = 0; for (int i = 0; i < 40; i++) { double gap = dist(p + v * t, n) - R, vn = dot(v, n); if (vn >= -1e-10) return -1; if (gap <= SKIN) return t; t += gap / -vn; if (t > tmax_) return -1; } return t;
    }

    // ---- one contact. n points from the other thing to the ball. other: null for the world or a foot
    struct Con { d3 n; int surf; d3 v; double invM; Ball* b2; bool fixed; };
    void solve(Ball& b, const Con& c, int idx, bool report) {
        const double R = P.radius, im = 1 / P.mass, g2 = c.b2 ? 1 : 0; const Surf& s = surf[c.surf];
        double v0 = -dot(b.v - (c.b2 ? c.b2->v : c.v), c.n); if (v0 <= 0) return;
        double meff = 1 / (im + (c.b2 ? im : c.invM)), depth = tmin(v0 * sqrt(meff / P.stiffness), R * 0.4), patch = sqrt(2 * R * (depth + 1e-4));      // squeezed like a spring: v * sqrt(m / k)
        double arm = R - depth * (c.b2 ? 0.5 : 1); d3 r = c.n * -arm, r2 = c.n * arm; double before = energyLin(b) + energyRot(b) + (c.b2 ? energyLin(*c.b2) + energyRot(*c.b2) : 0);
        d3 u = b.v + cross(b.w, r) - (c.b2 ? c.b2->v + cross(c.b2->w, r2) : c.v); double vn = dot(u, c.n); d3 ut = u - c.n * vn; double slip = len(ut);
        double e = clampd(s.bounce - P.bounceLoss * v0, 0.02, 1) * smoothd(P.restSpeed, P.restSpeed * 2, v0), jn = (1 + e) * v0 * meff, jt = 0; bool grip = true;
        if (slip > 1e-9) {      // friction: the impulse that stops the slip, unless the surface cannot hold that much
            d3 th = ut * (1 / slip); double k = im + (c.b2 ? im : c.invM) + dot(th, cross(invI(b, cross(r, th)), r)) + (c.b2 ? dot(th, cross(invI(*c.b2, cross(r2, th)), r2)) : 0), stop = slip / k;
            if (stop <= s.grip * jn) jt = tmin(stop * (1 + (v0 > P.restSpeed ? P.tangentBounce : 0)), s.grip * jn); else { jt = tmin(stop, s.slide * jn); grip = false; }
            d3 J = th * -jt; b.v += J * im; b.L += cross(r, J); if (c.b2) { c.b2->v += J * -im; c.b2->L += cross(r2, -J); }
        }
        b.v += c.n * (jn * im); if (c.b2) c.b2->v += c.n * (-jn * im);
        b.w = invI(b, b.L); if (c.b2) c.b2->w = invI(*c.b2, c.b2->L);
        const double I = shellI(); double wn = dot(b.w - (c.b2 ? c.b2->w : D(0, 0, 0)), c.n), jd = tmin(2.0 / 3 * s.slide * patch * jn, fabs(wn) * I / (1 + g2));      // drilling friction
        if (jd > 0) { d3 a = c.n * (wn < 0 ? jd : -jd); b.L += a; if (c.b2) c.b2->L += -a; }
        if (c.fixed && s.roll > 0) {      // rolling resistance: a torque against the roll, at most what brings ball and roll to a stop together
            d3 wt = b.w - c.n * dot(b.w, c.n); double wl = len(wt); if (wl > 1e-9) b.L += wt * (-tmin(s.roll * jn * R, wl * (I + P.mass * R * R)) / wl); }
        b.w = invI(b, b.L); if (c.b2) { c.b2->w = invI(*c.b2, c.b2->L); c.b2->asleep = false; c.b2->still = 0; }
        if (v0 > 0.35 || !c.fixed) { b.asleep = false; b.still = 0; }
        if (report && v0 > 0.35) { Impact h; h.p = b.p - c.n * R; h.n = c.n; h.speed = v0; h.slip = slip; h.spin = len(b.w); h.jn = jn; h.jt = jt; h.depth = depth; h.ms = PI * sqrt(meff / P.stiffness) * 1000; h.e = e; h.surf = c.surf; h.ball = idx; h.grip = grip; h.lost = c.fixed || c.b2 ? before - energyLin(b) - energyRot(b) - (c.b2 ? energyLin(*c.b2) + energyRot(*c.b2) : 0) : 0;
            b.hit = h; if (events.size() < 256) events.push_back(h); if (depth > b.squash) { b.squash = depth; b.sqN = c.n; } if (c.b2 && depth > c.b2->squash) { c.b2->squash = depth; c.b2->sqN = -c.n; } }
        if (c.fixed) { b.touch = true; b.surf = c.surf; b.tn = c.n; }
    }
    // a foot hits the ball. c: from the middle of the ball to where it is hit, length 1. This is all there is to an off-center kick: the
    // contact point and the foot's velocity decide how much of it becomes speed and how much spin
    void strike(int i, d3 c, d3 vFoot, bool report = true) { Con k = { -c, SF_BOOT, vFoot, 1 / P.footMass, 0, false }; balls[i].asleep = false; solve(balls[i], k, i, report); }

    // The way back: which contact point and foot velocity change the ball's velocity by dv. high: how far above the middle, in radii.
    // The foot goes along with the ball's surface, so nothing rubs and the push is clean
    d3 footFor(const Ball& b, d3 dv, double high, d3& c) const {
        double want = len(dv); c = norm(-norm(dv, D(0, 0, 1)) + D(0, high, 0)); d3 n = -c; double along = tmax(0.3, dot(n, norm(dv, n))), J = P.mass * want / along, meff = 1 / (1 / P.mass + 1 / P.footMass);
        double v0 = J / meff / 1.5; for (int i = 0; i < 6; i++) { double e = clampd(surf[SF_BOOT].bounce - P.bounceLoss * v0, 0.02, 1) * smoothd(P.restSpeed, P.restSpeed * 2, v0); v0 = J / meff / (1 + e); }
        d3 at = b.v + cross(b.w, c * P.radius); return at - n * dot(at, n) + n * (dot(b.v, n) + v0);
    }
    // speed a ball on the ground ends up rolling at once it stops slipping: angular momentum about the contact point stays
    double rollK() const { return shellI() / (P.mass * P.radius * P.radius); }
    d3 rollSpeed(const Ball& b) const { double k = rollK(); return (flat(b.v) + cross(b.w, D(0, P.radius, 0)) * k) * (1 / (1 + k)); }
    // velocity change that makes it roll at vr in the end: a clean push goes through the middle, and starting to roll costs k of it
    d3 pushFor(const Ball& b, d3 vr) const { return (flat(vr) - rollSpeed(b)) * (1 + rollK()); }
    // how fast a rolling ball slows down here
    double rollDecel(int sf, double v) const { return surf[sf].roll * P.gravity / (1 + rollK()) + surf[sf].drag * v; }
    int groundSurf(double x, double z) const { return groundAt ? groundAt(x, z) : ground; }

    void press(Ball& b, double h) {      // the sole on top: a steady push down, and friction that drags the top of the ball along
        const double R = P.radius; double jn = sole.force * h; d3 r = D(0, R, 0), u = b.v + cross(b.w, r) - sole.vTop; u.y = 0; double sl = len(u); b.v.y -= jn / P.mass; b.asleep = false; b.still = 0; if (sl < 1e-9) return;
        d3 th = u * (1 / sl); double k = 1 / P.mass + dot(th, cross(invI(b, cross(r, th)), r)), jt = tmin(sl / k, surf[SF_BOOT].grip * jn); d3 J = th * -jt; b.v += J * (1 / P.mass); b.L += cross(r, J); b.w = invI(b, b.L);
    }

    // the axis of a lopsided ball moves while it turns, so the turn uses the angular velocity halfway through
    void advance(double h) { if (h <= 0) return; for (Ball& b : balls) { if (b.asleep) continue; b.p += b.v * h; Ball m = b; m.q = qnorm(qmul(qturn(b.w * (h / 2)), b.q)); b.q = qnorm(qmul(qturn(invI(m, b.L) * h), b.q)); b.w = invI(b, b.L); } }
    void drift(double h) {
        double rem = h; const double R = P.radius; int it = 0;
        const int most = 32 + 8 * (int)balls.size(); for (; it < most; it++) {
            double best = rem + 1; int bi = -1; Con bc = {}; d3 n;
            for (int i = 0; i < (int)balls.size(); i++) { Ball& b = balls[i];
                if (!b.asleep) {
                    if (hasGround) { double t = sweep([](d3 p, d3& m) { m = D(0, 1, 0); return p.y; }, b.p, b.v, R, rem, n); if (t >= 0 && t < best) { d3 q = b.p + b.v * t; best = t; bi = i; Con c = { n, groundSurf(q.x, q.z), D(0, 0, 0), 0, 0, true }; bc = c; } }
                    double reach = len(b.v) * rem + R + 0.01;
                    for (const Shape& s : shapes) { if (!s.solid) continue; d3 o = b.p - s.c; double far = s.bound + reach; if (dot(o, o) > far * far) continue; double t = sweep([&](d3 p, d3& m) { return distTo(s, p, m); }, b.p, b.v, R, rem, n); if (t >= 0 && t < best) { best = t; bi = i; Con c = { n, s.surf, D(0, 0, 0), 0, 0, true }; bc = c; } }
                    if (body.on && b.p.y > body.low) { Shape s; s.type = SH_CAPSULE; d3 ax = body.b - body.a; double l = len(ax); s.c = (body.a + body.b) * 0.5; s.ax[1] = norm(ax); s.ax[0] = D(1, 0, 0); s.h = D(0, l / 2, 0); s.r = body.r; double t = sweep([&](d3 p, d3& m) { return distTo(s, p, m); }, b.p, b.v - body.v, R, rem, n); if (t >= 0 && t < best) { best = t; bi = i; Con c = { n, SF_BODY, body.v, 1.0 / 75, 0, false }; bc = c; } }
                }
                for (int j = i + 1; j < (int)balls.size(); j++) { Ball& o = balls[j]; if (b.asleep && o.asleep) continue; d3 q = o.p; double t = sweep([&](d3 p, d3& m) { d3 e = p - q; m = norm(e); return len(e) - R; }, b.p, b.v - o.v, R, rem, n); if (t >= 0 && t < best) { best = t; bi = i; Con c = { n, SF_BALL, D(0, 0, 0), 0, &o, false }; bc = c; } }
            }
            if (bi < 0) break; advance(best); rem -= best; solve(balls[bi], bc, bi, true); if (rem <= 0) { rem = 0; break; }
        }
        maxIter = tmax(maxIter, it); if (it < most) advance(rem);
    }
    // A ball at rest is not looked at any more, so somebody has to notice when what it lies on is gone: a net that swings back, another ball that was
    // kicked away, a can that fell over. Then it wakes up and falls
    bool held(int i) const {
        const Ball& b = balls[i]; const double R = P.radius, NEAR_ = 0.003; if (hasGround && b.p.y < R + NEAR_) return true; d3 n; for (const Net& N : net) if (i < Net::MOST && N.held[i].on && !N.awake) return true;
        for (const Shape& s : shapes) { if (!s.solid) continue; d3 o = b.p - s.c; const double far = s.bound + R + NEAR_; if (dot(o, o) > far * far) continue; if (distTo(s, b.p, n) < R + NEAR_ && n.y > 0.05) return true; } return false;
    }
    void unstick(Ball& b) {      // rounding only, or something was put on top of a ball
        d3 n; if (hasGround && b.p.y < P.radius) b.p.y = P.radius; for (const Shape& s : shapes) { if (!s.solid) continue; d3 o = b.p - s.c; double far = s.bound + P.radius; if (dot(o, o) > far * far) continue; double g = distTo(s, b.p, n) - P.radius; if (g < -1e-5) b.p += n * tmin(-g, 0.02); }
    }
    // ---- goal nets (net.h). The net gives way and takes the ball's speed with it; what the ball gets back is a push away from the
    // strings, limited by the net's bounce, and friction where they rub on it
    void nets(Net& N, double h) {
        hits.clear(); bool wake = false, busy = false, any = false; const int nb = tmin((int)balls.size(), (int)Net::MOST);
        for (int i = 0; i < nb; i++) { Ball& b = balls[i]; Net::Held& H = N.held[i]; if (!N.awake && b.asleep) continue; if (N.awake && b.asleep && b.surf == SF_NET && H.on) { b.asleep = false; b.still = 0; } Net::Hit k; k.ball = i; k.from = F(from[i]); k.p = F(b.p); k.still = b.asleep; k.invM = b.asleep ? 0 : (float)(1 / P.mass); k.R = (float)P.radius; k.speed = (float)len(b.v);
            bool on = N.gather(k, (float)h) && N.meets(k); if (on != H.on) wake = true; H.on = on; any |= on; if (on) { H.gone = 0; if (!b.asleep) wake = true; if (k.speed > (b.surf == SF_NET ? 0.05f : 0.15f)) busy = true; } else { H.gone = tmin(H.gone + (float)h, 1.0f); if (H.gone > 0.12f) H.peak = 0; } if (!k.tri.empty()) hits.push_back(k); }
        const vec3 ba = F(body.a), bb = F(body.b); const float br = (float)body.r + 0.17f; if (body.on && len(body.v) > 0.1 && N.body(ba, bb, br, true)) wake = busy = true;
        if (wake && !N.awake) { N.awake = true; N.quiet = 4; } if (busy) N.quiet = 0; if (!N.awake) return;
        N.solve((float)h, (float)P.gravity, hits, any ? 7 : 4); if (body.on) N.body(ba, bb, br, false);
        for (Net::Hit& k : hits) { Ball& b = balls[k.ball]; Net::Held& H = N.held[k.ball]; double l = len(k.dp); if (k.still || l < 1e-9) continue; const Surf& s = surf[SF_NET]; d3 n = D(k.dp) * (1 / l); double v0 = dot(b.v, n);
            if (H.gone < 0.5f && H.peak == 0 && -v0 > 0.35 && events.size() < 256) { Impact m; memset(&m, 0, sizeof m); m.p = b.p - n * P.radius; m.n = n; m.speed = -v0; m.slip = len(b.v - n * v0); m.spin = len(b.w); m.e = s.bounce; m.surf = SF_NET; m.ball = k.ball; m.ms = 0; b.hit = m; events.push_back(m); } if (H.peak == 0) N.struck(F(b.p), (float)-v0);
            H.peak = tmax(H.peak, tmax((float)-v0, 1e-3f)); const double hold = 75 - (N.limZ != 0 ? 5 : 35) * smoothd(8, 34, H.peak);      // the harder the shot the further it takes the net along. With a fence right behind it there is less room for that
            double add = clampd(v0 + l / h, v0, tmax(v0, s.bounce * H.peak)) - v0; if (v0 < 0) add = tmax(add, -v0 * (1 - exp(-hold * h))); b.v += n * add; b.p += n * (add * h); if (n.y > 0.6) { b.touch = true; b.surf = SF_NET; b.tn = n; }
            d3 r = n * -P.radius, u = b.v + cross(b.w, r); u = u - n * dot(u, n); double sl = len(u); if (sl > 1e-6 && add > 0) { d3 th = u * (1 / sl); double e = 1 / P.mass + dot(th, cross(invI(b, cross(r, th)), r)); d3 J = th * -tmin(sl / e, s.slide * P.mass * add); b.v += J * (1 / P.mass); b.L += cross(r, J); b.w = invI(b, b.L); }
            k.p = F(b.p); }
        N.finish((float)h, hits, 1.2f + 1.5f * N.quiet);
        if (!N.awake) for (const Net::Hit& k : hits) { Ball& b = balls[k.ball]; if (N.held[k.ball].on && b.touch && b.surf == SF_NET && !b.asleep) rest(b); }      // the net and what lies on it come to rest together
    }
    static void rest(Ball& b) { b.asleep = true; b.v = b.w = b.L = D(0, 0, 0); b.slip = 0; b.fDrag = b.fMagnus = b.fSide = D(0, 0, 0); }
    void substep(double h) {
        t += h; for (Ball& b : balls) { if (b.asleep) continue; b.touch = false; kick(b, h / 2); } if (sole.on && sole.ball < (int)balls.size()) press(balls[sole.ball], h);
        from.clear(); for (const Ball& b : balls) from.push_back(b.p); drift(h); for (Net& n : net) nets(n, h);
        for (Ball& b : balls) { b.squash *= exp(-h * 22); if (b.asleep) continue; unstick(b);
            if (b.touch) { const Surf& s = surf[b.surf]; if (b.tn.y > 0.6) { double k = exp(-s.drag * h); b.v.x *= k; b.v.z *= k; b.L += b.tn * (-dot(b.L, b.tn) * (1 - exp(-s.drill * h))); b.w = invI(b, b.L); } b.slip = len(b.v - b.tn * dot(b.v, b.tn) + cross(b.w, b.tn * -P.radius)); }
            if (b.touch && b.surf != SF_NET && len(b.v) < 0.03 && len(b.w) * P.radius < 0.03) { b.still += h; if (b.still > 0.25) rest(b); } else b.still = 0;
            if (!b.asleep) kick(b, h / 2); }
    }
    void step(double dt) { for (int i = 0; i < (int)balls.size(); i++) { Ball& b = balls[i]; if (b.asleep && !held(i)) { b.asleep = false; b.still = 0; } } int n = (int)clampd(P.substeps, 1, 32); for (int i = 0; i < n; i++) substep(dt / n); }

    static const char* stateName(const Ball& b) { return b.asleep ? "AT REST" : !b.touch ? "IN THE AIR" : b.slip < 0.04 + 0.02 * len(b.v) ? "ROLLING" : "SLIDING"; }
    u32 hash() const { u32 h = 2166136261u; for (const Ball& b : balls) { const u8* p = (const u8*)&b.p; for (size_t i = 0; i < sizeof(d3) * 4 + sizeof(quat); i++) h = (h ^ p[i]) * 16777619u; } return h; }
};
const double Phys::SKIN = 1e-7;
