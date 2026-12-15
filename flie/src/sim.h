// sim.h - the flight model. A rigid body (mass, centre of mass and full inertia tensor summed from the parts) moved
// at 240 Hz by:
//   * every lifting surface cut into spanwise strips. Each strip sees its own airflow (aircraft velocity + rotation
//     + propeller slipstream), works out its angle of attack, and makes lift and drag from a lift curve with a real
//     stall, flap and control-surface increments, induced drag from its wing's aspect ratio, and wave drag past its
//     critical Mach number. Stability, damping, spins and stalls all fall out of that.
//   * fuselage drag and crossflow at each section; fixed gear drag; transonic drag rise on the body
//   * propellers (momentum theory: static thrust from disc area, then power / speed), supercharger critical
//     altitudes, prop torque; turbojets that spool slowly; rocket chambers
//   * the ISA atmosphere: density and the speed of sound with altitude
//   * sprung, damped landing gear with tyre friction, brakes, a steerable nose or tail wheel; skids; belly scrapes
#pragma once
#include "parts.h"
#include "world.h"

struct Strip { vec3 r, f, n, s; float area, cla, clmax, cd0, mcrit, ar; int role; float ailK, flapK, elevK, rudK, incid; float alpha, cl; bool slip; int eng; };
struct WheelS { vec3 r; int part, type; bool retract; float wr, k, c, travel, comp, spin; bool contact; int surf; float steer; };
struct EngS { int def; vec3 r; float spool, rpm, thrust, power, propAng; bool dead, burning; };
struct DragItem { vec3 r; float cda, side, plan; bool gear; };
struct Probe { vec3 r; int kind, eng; };   // kind 0 structure, 1 propeller tip

enum { FL_FLYING, FL_CRASHED };
struct Plane {
    Craft craft; Analysis an; float payload;
    std::vector<Strip> strips; std::vector<WheelS> wheels; std::vector<EngS> engs; std::vector<DragItem> drags; std::vector<Probe> probes;
    std::vector<PM> dry, fuelPts; float fuelCap, fuel, frontArea, wingAR, propK;
    vec3 I0d[3], I0f[3]; vec3 Sd, Sf; float Md;   // first and second moments about the body origin (rows of the inertia tensor)
    // state
    vec3 pos, vel, w; quat q; vec3 com; float mass; mat3 Ii, If;
    // controls
    float pitch, roll, yaw, throttle, flaps, flapsT, gear, gearT, brake, trim, thrEff;
    // readouts
    float tas, ias, mach, aoa, beta, gload, vs, alt, agl, fuelFlow, meanWingCl, maxAlpha; bool onGround, stall, overG, ditched; int state; const char* crashWhy;
    float hardest, touchV; int touchSurf, touchField; bool justTouched; float stallWarn, scrape, skidNoise, rumble, sinceTakeoff;
    vec3 lastAero; float time; bool propStrike;

    vec3 toWorld(vec3 b) const { return pos + qrot(q, b - com); }
    vec3 dirW(vec3 b) const { return qrot(q, b); }

    void setup(const Craft& c, float payloadKg) {
        craft = c; payload = payloadKg; an = analyse(c, payloadKg); strips.clear(); wheels.clear(); engs.clear(); drags.clear(); probes.clear();
        massPoints(c, dry, fuelPts); fuelCap = 0; for (PM& p : fuelPts) fuelCap += p.m; fuel = fuelCap * c.fuel;
        // payload sits in the cargo holds (or the cockpit, for a mail sack)
        if (payload > 0) { vec3 at = V(0, 0, 0); float w = 0; for (const Part& p : c.parts) if (DEFS[p.def].kind == K_CARGO) { at += (p.pos - V(0, 0, p.a * 0.5f)) * cargoCap(p); w += cargoCap(p); }
            if (w <= 0) for (const Part& p : c.parts) if (DEFS[p.def].kind == K_COCKPIT) { at = p.pos - V(0, 0, p.a * 0.5f); w = 1; break; }
            PM pm = { payload, w > 0 ? at * (1 / w) : V(0, 0, 0) }; dry.push_back(pm); }
        Md = 0; Sd = Sf = V(0, 0, 0); for (int i = 0; i < 3; i++) I0d[i] = I0f[i] = V(0, 0, 0);
        auto acc = [&](const std::vector<PM>& v, vec3* I, vec3& S, float* M) { for (const PM& p : v) { vec3 r = p.p; float m = p.m, rr = dot(r, r); if (M) *M += m; S += r * m;
            I[0] += V(m * (rr - r.x * r.x), -m * r.x * r.y, -m * r.x * r.z); I[1] += V(-m * r.y * r.x, m * (rr - r.y * r.y), -m * r.y * r.z); I[2] += V(-m * r.z * r.x, -m * r.z * r.y, m * (rr - r.z * r.z)); } };
        acc(dry, I0d, Sd, &Md); float fc = 0; acc(fuelPts, I0f, Sf, &fc);
        if (fc > 0) { Sf = Sf * (1 / fc); for (int i = 0; i < 3; i++) I0f[i] = I0f[i] * (1 / fc); }   // per kg of fuel
        // add some spread for parts modelled as points (wing panels, engines), so the inertia isn't too small
        for (int i = 0; i < 3; i++) { I0d[i] = I0d[i] * 1.0f; }
        // engines
        for (const Part& p : c.parts) { const PartDef& D = DEFS[p.def]; if (D.kind != K_ENGINE) continue; for (int s = 0; s < (mirrored(p) ? 2 : 1); s++) { EngS e; memset(&e, 0, sizeof e); e.def = p.def; e.r = p.pos; if (s) e.r.x = -e.r.x; e.spool = 0.15f; e.rpm = D.rpmMax * 0.3f; engs.push_back(e); } }
        // lifting strips
        float wingArea = 0, wingSpan = 0;
        for (const Part& p : c.parts) { const PartDef& D = DEFS[p.def]; if (D.kind != K_WING && D.kind != K_HTAIL && D.kind != K_VTAIL) continue;
            int N = D.kind == K_WING ? 6 : 3; float area = partArea(p);
            if (D.kind == K_VTAIL) { float a1 = area / (mirrored(p) ? 2 : 1); float ar = clampf(2 * p.a * p.a / tmax(a1, 0.05f), 1, 8); float cla = liftSlope(ar, p.f);
                for (int s = 0; s < (mirrored(p) ? 2 : 1); s++) for (int i = 0; i < N; i++) { float eta = (i + 0.5f) / N; Strip st; memset(&st, 0, sizeof st); Part q2 = p; if (s) q2.pos.x = -q2.pos.x;
                    st.r = surfPoint(q2, eta, 0.25f, false); st.f = V(0, 0, 1); st.n = V(1, 0, 0); st.s = cross(st.n, st.f); st.area = p.a / N * p.b * (1 - (1 - p.c) * eta); st.cla = cla; st.clmax = D.clmax; st.cd0 = D.cd0; st.mcrit = D.mcrit; st.ar = ar; st.role = 2; st.rudK = -0.5f; st.eng = -1; strips.push_back(st); }
                continue; }
            float semi = p.a + fabsf(p.pos.x); float ar = clampf((2 * semi) * (2 * semi) / tmax(area, 0.1f), 1.5f, 14); float cla = liftSlope(ar, p.f);
            if (D.kind == K_WING) { wingArea += area; wingSpan = tmax(wingSpan, 2 * semi); }
            for (int s = 0; s < 2; s++) for (int i = 0; i < N; i++) { float eta = (i + 0.5f) / N; bool left = s == 1; Strip st; memset(&st, 0, sizeof st);
                float dh = p.d * DEG; st.r = surfPoint(p, eta, 0.25f, left); st.f = V(0, 0, 1); st.n = V(left ? sinf(dh) : -sinf(dh), cosf(dh), 0); st.s = cross(st.n, st.f);
                st.area = p.a / N * p.b * (1 - (1 - p.c) * eta); st.cla = cla * cosf(p.f * DEG * 0.5f) / cosf(p.f * DEG * 0.5f); st.clmax = D.clmax * (1 - 0.25f * sinf(p.f * DEG)); st.cd0 = D.cd0; st.mcrit = D.mcrit / sqrtf(tmax(cosf(p.f * DEG), 0.5f)) * (p.f > 25 ? 0.92f : 1.0f); st.ar = ar; st.incid = p.e * DEG; st.eng = -1;
                if (D.kind == K_WING) { st.role = 0; if (eta > 0.5f) st.ailK = left ? 0.42f : -0.42f; else if (D.flaps) st.flapK = 0.8f; }
                else { st.role = 1; st.elevK = -0.6f; }
                strips.push_back(st); }
        }
        wingAR = wingArea > 0 ? wingSpan * wingSpan / wingArea : 6;
        // which strips sit in a propeller slipstream
        for (Strip& st : strips) { st.slip = false; for (size_t e = 0; e < engs.size(); e++) { const PartDef& D = DEFS[engs[e].def]; if (D.eng != E_PROP) continue; float R = propR(D); vec3 d = st.r - engs[e].r; if (d.z < 0 && d.x * d.x + d.y * d.y < R * R * 0.8f) { st.slip = true; st.eng = (int)e; } } }
        // drag items: fuselage sections, cockpits, holds, engines, gear
        frontArea = 0;
        for (const Part& p : c.parts) { const PartDef& D = DEFS[p.def]; int n = mirrored(p) ? 2 : 1;
            for (int s = 0; s < n; s++) { vec3 at = p.pos; if (s) at.x = -at.x; DragItem di; memset(&di, 0, sizeof di);
                switch (D.kind) {
                case K_FUSE: case K_COCKPIT: case K_CARGO: { float w0 = p.b * p.d, h0 = p.e * p.d, w1 = p.b * p.c, h1 = p.e * p.c; float wet = 1.6f * (w0 + h0 + w1 + h1) * 0.5f * p.a; float cf = D.look == L_METAL ? 0.0048f : 0.0075f;
                    di.r = at - V(0, 0, p.a * 0.5f); di.cda = wet * cf * 1.35f; if (D.kind == K_COCKPIT) di.cda += D.look == L_WOOD ? 0.08f : D.look == L_FABRIC ? 0.06f : 0.025f;
                    di.side = (h0 + h1) * 0.5f * p.a; di.plan = (w0 + w1) * 0.5f * p.a; frontArea = tmax(frontArea, tmax(w0 * h0, w1 * h1) * 0.8f); drags.push_back(di); break; }
                case K_ENGINE: { di.r = at - V(0, 0, D.L * 0.5f); if (D.eng == E_PROP) di.cda = D.cyl >= 7 ? (D.power < 200 ? 0.28f : 0.1f + propR(D) * 0.04f) : D.cyl == 3 ? 0.07f : 0.05f; else if (D.eng == E_JET) di.cda = fabsf(at.x) > 0.3f ? 0.11f + D.propD * 0.05f : 0.03f; else di.cda = 0.02f;
                    if (D.eng == E_JET && fabsf(at.x) > 0.3f) { di.side = D.propD * D.L * 0.5f; di.plan = di.side; frontArea += D.propD * D.propD * 0.6f; } drags.push_back(di); break; }
                case K_GEAR: { di.r = at - V(0, p.a * 0.6f, 0); di.cda = D.gear == G_MAIN ? 0.03f + D.wheelR * 0.2f + p.a * 0.03f : D.gear == G_SKID ? 0.015f : 0.025f + D.wheelR * 0.12f; di.gear = D.retract != 0; drags.push_back(di); break; }
                case K_TANK: { bool inside = false; for (const Part& f2 : c.parts) { const PartDef& F = DEFS[f2.def]; if (F.kind != K_FUSE && F.kind != K_COCKPIT && F.kind != K_CARGO) continue; if (fabsf(at.x) < f2.b * 0.5f && fabsf(at.y - f2.pos.y) < f2.e * 0.5f && at.z <= f2.pos.z + 0.3f && at.z >= f2.pos.z - f2.a - 0.3f) inside = true;
                        if (F.kind == K_FUSE || F.kind == K_CARGO || F.kind == K_COCKPIT) {} }
                    if (!inside) { for (const Part& w2 : c.parts) if (DEFS[w2.def].kind == K_WING && fabsf(at.y - w2.pos.y) < 0.4f && at.z < w2.pos.z + 0.2f && at.z > w2.pos.z - w2.b) inside = true; }
                    if (!inside) { di.r = at - V(0, 0, D.L * 0.5f); di.cda = D.Wd * D.Wd * 0.08f + 0.01f; drags.push_back(di); } break; }
                default: break; } } }
        // landing gear
        int nw = 0; for (const Part& p : c.parts) { const PartDef& D = DEFS[p.def]; if (D.kind == K_GEAR) nw += mirrored(p) ? 2 : 1; }
        for (size_t pi = 0; pi < c.parts.size(); pi++) { const Part& p = c.parts[pi]; const PartDef& D = DEFS[p.def]; if (D.kind != K_GEAR) continue;
            for (int s = 0; s < (mirrored(p) ? 2 : 1); s++) { WheelS wl; memset(&wl, 0, sizeof wl); wl.r = p.pos - V(0, p.a, 0); if (s) wl.r.x = -wl.r.x; wl.part = (int)pi; wl.type = D.gear; wl.retract = D.retract != 0; wl.wr = D.wheelR; wl.travel = D.gear == G_SKID ? 0.12f : 0.22f + D.wheelR * 0.2f; wheels.push_back(wl); } }
        // structure probes
        for (const Part& p : c.parts) { const PartDef& D = DEFS[p.def];
            if (D.kind == K_FUSE || D.kind == K_COCKPIT || D.kind == K_CARGO) { for (int e = 0; e < 2; e++) { float sc = e ? p.c : p.d; vec3 cc = p.pos - V(0, 0, e ? p.a : 0); for (int k = 0; k < 4; k++) { Probe pr; pr.kind = 0; pr.eng = -1; pr.r = cc + V((k & 1 ? 0.45f : -0.45f) * p.b * sc, (k & 2 ? 0.45f : -0.45f) * p.e * sc, 0); probes.push_back(pr); } } }
            if (D.kind == K_WING || D.kind == K_HTAIL) for (int s = 0; s < 2; s++) { Probe pr; pr.kind = 0; pr.eng = -1; pr.r = surfPoint(p, 1, 0.1f, s == 1); probes.push_back(pr); pr.r = surfPoint(p, 1, 0.9f, s == 1); probes.push_back(pr); pr.r = surfPoint(p, 0.5f, 0.5f, s == 1); probes.push_back(pr); }
            if (D.kind == K_VTAIL) { Probe pr; pr.kind = 0; pr.eng = -1; pr.r = surfPoint(p, 1, 0.5f, false); if (mirrored(p)) { probes.push_back(pr); pr.r.x = -pr.r.x; } probes.push_back(pr); }
        }
        for (size_t e = 0; e < engs.size(); e++) { const PartDef& D = DEFS[engs[e].def]; Probe pr; pr.eng = (int)e;
            if (D.eng == E_PROP) { pr.kind = 1; pr.r = engs[e].r - V(0, propR(D), 0); probes.push_back(pr); }
            else if (D.eng == E_JET && fabsf(engs[e].r.x) > 0.3f) { pr.kind = 0; pr.r = engs[e].r - V(0, D.propD * 0.5f, 0); probes.push_back(pr); pr.r.z -= D.L; probes.push_back(pr); } }
        massUpdate(true);
        pitch = roll = yaw = 0; throttle = 0; thrEff = 0; flaps = flapsT = 0; gear = gearT = 0; brake = 0; trim = 0; state = FL_FLYING; crashWhy = ""; hardest = 0; justTouched = false; stallWarn = 0; time = 0; propStrike = false; ditched = false; sinceTakeoff = 0; meanWingCl = 0; maxAlpha = 0;
        propK = 1; w = V(0, 0, 0); vel = V(0, 0, 0);
    }
    void massUpdate(bool first) {
        float mf = fuel; mass = tmax(Md + mf, 1.0f); vec3 S = Sd + Sf * mf; vec3 nc = S * (1 / mass);
        vec3 I[3]; for (int i = 0; i < 3; i++) I[i] = I0d[i] + I0f[i] * mf;
        float cc = dot(nc, nc); float* c3 = &nc.x; mat3 Ic; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { float v = (&I[i].x)[j] - mass * ((i == j ? cc : 0) - c3[i] * c3[j]); Ic.m[i][j] = v; }
        for (int i = 0; i < 3; i++) Ic.m[i][i] += mass * 0.15f;   // the parts are not points: a little extra spread
        If = Ic; Ii = inverse(Ic);
        if (!first) pos += qrot(q, nc - com); com = nc;
    }
    // ------------------------------------------------------------------ placing it
    void restAttitude(float* pitchOut, float* lowY) {   // nose-up angle and the height of the contact points when sitting on its wheels
        float zm = 0, ym = 0; int nm = 0; float zt = 0, yt = 0; int nt = 0;
        for (WheelS& wl : wheels) { if (wl.type == G_MAIN) { zm += wl.r.z; ym += wl.r.y; nm++; } else { zt += wl.r.z; yt += wl.r.y; nt++; } }
        float th = 0; if (nm && nt) { zm /= nm; ym /= nm; zt /= nt; yt /= nt; if (fabsf(zm - zt) > 0.1f) th = atanf((yt - ym) / (zm - zt)); th = clampf(th, -0.3f, 0.35f); }
        *pitchOut = th; float lo = 1e9f; quat pq = qaxis(V(1, 0, 0), -th); for (WheelS& wl : wheels) lo = tmin(lo, qrot(pq, wl.r - com).y); if (wheels.empty()) for (Probe& p : probes) lo = tmin(lo, qrot(pq, p.r - com).y); *lowY = lo;
    }
    void placeOnGround(const World& wd, vec3 at, float hdg) {
        float th, lo; restAttitude(&th, &lo); q = qnorm(headingQ(hdg) * qaxis(V(1, 0, 0), -th)); vec3 p = at; float g = wd.ground(p.x, p.z).h; pos = V(p.x, g - lo + 0.02f, p.z); vel = V(0, 0, 0); w = V(0, 0, 0); onGround = true;
        brake = 1; throttle = 0; gearT = gear = 0; tas = ias = mach = vs = 0; alt = pos.y; agl = 0; gload = 1; aoa = beta = 0;
    }
    void placeInAir(vec3 at, float hdg, float speed) { q = headingQ(hdg); pos = at; vel = V(sinf(hdg), 0, -cosf(hdg)) * speed; w = V(0, 0, 0); gearT = gear = 1; for (WheelS& wl : wheels) if (!wl.retract) { gearT = gear = 0; break; } throttle = 0.6f; thrEff = 0.6f; brake = 0; for (EngS& e : engs) e.spool = 0.6f; onGround = false; sinceTakeoff = 10; tas = ias = speed; vs = 0; alt = pos.y; gload = 1; }

    // ------------------------------------------------------------------ one physics step
    void step(const World& wd, float dt) {
        if (state != FL_FLYING) return; time += dt;
        vec3 vb = qinv(q, vel); float h = pos.y; float rho = airDensity(tmax(h, -100.0f)); float a = soundSpeed(h); float V2 = dot(vel, vel); tas = sqrtf(V2); mach = tas / a; ias = tas * sqrtf(rho / 1.225f);
        vec3 F = V(0, 0, 0), T = V(0, 0, 0);   // body-frame aero/engine force and torque about the CoM
        // engines
        thrEff = approach(thrEff, throttle, dt * 1.6f);
        fuelFlow = 0; bool haveFuel = fuel > 0.01f;
        for (size_t e = 0; e < engs.size(); e++) { EngS& E = engs[e]; const PartDef& D = DEFS[E.def]; E.thrust = 0; E.power = 0; E.burning = false;
            bool run = haveFuel && !E.dead;
            if (D.eng == E_PROP) {
                float sig = rho / 1.225f, sc = airDensity(D.critAlt) / 1.225f; float alt = h < D.critAlt ? 1.0f : sig / sc;
                float thr = run ? 0.06f + 0.94f * thrEff : 0; float P = D.power * 1000 * thr * alt;
                float R = propR(D), A = PI * R * R; float Ts = 0.7f * cbrtf(P * P * 2 * rho * A); float Vf = tmax(vb.z, 0.0f);
                float tipM = sqrtf(V2 + powf(255 * E.rpm / D.rpmMax, 2)) / a; float eta = 0.84f * (1 - 0.5f * smooth(0.9f, 1.2f, tipM));
                float Tp = eta * P / tmax(Vf, 0.5f); float Tq = P > 1 ? 1 / cbrtf(1 / (Ts * Ts * Ts + 1) + 1 / (Tp * Tp * Tp + 1)) : 0;
                E.thrust = Tq - (run ? 0 : 0.5f * rho * Vf * Vf * A * 0.02f); E.power = P;
                float rpmT = run ? D.rpmMax * (0.3f + 0.7f * powf(thr, 0.6f)) * (0.9f + 0.1f * smooth(0, 80, Vf)) : D.rpmMax * 0.25f * smooth(10, 60, Vf); E.rpm = approach(E.rpm, rpmT, dt * D.rpmMax * 0.6f);
                if (run) fuelFlow += P / 1000 * D.sfc / 3600 * (0.15f + 0.85f * thr);
                if (P > 0 && E.rpm > 10) { float Om = E.rpm / 60 * 2 * PI; T += V(0, 0, P / Om * 0.5f * propK); }   // reaction torque rolls you left
            } else if (D.eng == E_JET) {
                float target = run ? 0.25f + 0.75f * throttle : 0; float rate = D.power < 10000 ? 0.18f : 0.35f; E.spool = approach(E.spool, target, dt * (target > E.spool ? rate : rate * 1.5f));
                float sig = rho / 1.225f; float th = D.power * powf(clampf((E.spool - 0.25f) / 0.75f, 0, 1), 1.6f) * powf(sig, 0.75f) * (1 + 0.15f * mach);
                if (E.spool > 0.26f) th += D.power * 0.03f * sig; E.thrust = run ? th : 0; E.rpm = E.spool; E.burning = run && E.spool > 0.3f;
                if (run) fuelFlow += (E.thrust + D.power * 0.05f) * D.sfc / 3600;
            } else {
                int ch = run ? (int)ceilf(throttle * 4 - 0.01f) : 0; float th = D.power * ch / 4.0f * (1 + 0.12f * (1 - rho / 1.225f)); E.thrust = th; E.rpm = ch / 4.0f; E.burning = ch > 0;
                if (run) fuelFlow += th * D.sfc / 3600;
            }
            F += V(0, 0, E.thrust); T += cross(E.r - com, V(0, 0, E.thrust));
            if (D.eng == E_PROP) E.propAng = fmodf(E.propAng + E.rpm / 60 * 2 * PI * dt, 2 * PI); else if (D.eng == E_ROCKET) E.propAng = fmodf(E.propAng + dt * 7.3f, 1.0f);
        }
        if (fuel > 0) { fuel = tmax(0.0f, fuel - fuelFlow * dt); }
        // slipstream speed behind each propeller
        float wash[16] = { 0 }; for (size_t e = 0; e < engs.size() && e < 16; e++) { const PartDef& D = DEFS[engs[e].def]; if (D.eng != E_PROP || engs[e].thrust <= 0) continue; float R = propR(D), A = PI * R * R; float Vf = tmax(vb.z, 0.0f); wash[e] = (sqrtf(Vf * Vf + 2 * engs[e].thrust / (rho * A)) - Vf) * 0.85f; }
        // the lifting strips
        float eps = 2 * meanWingCl / (PI * tmax(wingAR, 2.0f)) * 0.9f; float clSum = 0, clW = 0; bool stalled = false; float aMax = 0; float flapEff = flaps;
        for (Strip& st : strips) {
            vec3 rr = st.r - com; vec3 u = vb + cross(w, rr); if (st.slip && st.eng >= 0) u += st.f * wash[st.eng];
            vec3 up = u - st.s * dot(u, st.s); float v2 = dot(up, up); if (v2 < 0.04f) { st.alpha = 0; continue; }
            float vm = sqrtf(v2); float al = atan2f(-dot(up, st.n), dot(up, st.f)) + st.incid; if (st.role == 1) al -= eps; al = wrapAngle(al);
            float dcl = st.ailK * roll + st.flapK * flapEff + st.elevK * clampf(pitch + trim, -1.2f, 1.2f) + st.rudK * yaw;
            float clmax = st.clmax + (st.flapK > 0 ? 0.5f * flapEff : 0); float cla = st.cla;
            float as = clmax / cla; float aa = fabsf(al); float t = smooth(as * 0.92f, as + 0.16f, aa);
            float lin = clampf(cla * al + dcl, -clmax - 0.3f, clmax + 0.3f); float flat = 1.05f * sinf(2 * al);
            float cl = lerpf(lin, flat + dcl * 0.3f, t);
            float wave = 0.11f * smooth(st.mcrit, st.mcrit + 0.25f, mach) * (1 - 0.45f * smooth(1.15f, 1.7f, mach));
            if (mach > st.mcrit) cl *= 1 - 0.25f * smooth(st.mcrit, st.mcrit + 0.2f, mach) * (1 - smooth(1.1f, 1.4f, mach));
            float cd = st.cd0 * (1 + 0.6f * sinf(aa) * (1 - t)) + cl * cl / (PI * 0.8f * st.ar) * (1 - t) + 1.25f * sinf(aa) * sinf(aa) * t + wave + (st.flapK > 0 ? 0.03f * flapEff : 0) + fabsf(dcl) * 0.01f;
            vec3 d = up * (-1 / vm); vec3 ld = norm(cross(st.s, d)); float qd = 0.5f * rho * v2 * st.area;
            vec3 f = (ld * cl + d * cd) * qd; F += f; T += cross(rr, f);
            st.alpha = al; st.cl = cl;
            if (st.role == 0) { clSum += cl * st.area; clW += st.area; if (st.ailK == 0 || true) { if (aa > as * 0.85f && vm > 3) stalled = true; aMax = tmax(aMax, aa / as); } }
        }
        meanWingCl = clW > 0 ? clSum / clW : 0; maxAlpha = aMax; stall = stalled && !onGround;
        { float aSum = 0, n = 0; for (Strip& st : strips) if (st.role == 0) { aSum += st.alpha * st.area; n += st.area; } aoa = n > 0 ? aSum / n : 0; }
        beta = tas > 1 ? asinf(clampf(vb.x / tas, -1, 1)) : 0;
        // bodies: drag along the flow and crossflow drag
        for (DragItem& di : drags) { vec3 rr = di.r - com; vec3 u = vb + cross(w, rr); float um = len(u); if (um < 0.01f) continue; float cda = di.cda * (di.gear ? 1 - gear : 1);
            vec3 f = u * (-0.5f * rho * um * cda); f += V(-0.5f * rho * 0.9f * di.side * fabsf(u.x) * u.x, -0.5f * rho * 0.9f * di.plan * fabsf(u.y) * u.y, 0); F += f; T += cross(rr, f); }
        { float wave = frontArea * 0.32f * smooth(0.82f, 1.05f, mach) * (1 - 0.35f * smooth(1.2f, 1.8f, mach)); if (tas > 1) F += vb * (-0.5f * rho * tas * wave); }
        lastAero = F;
        gload = F.y / (mass * 9.81f); overG = fabsf(gload) > an.glim;
        if (!onGround && (gload > an.glim * 1.5f || gload < -an.glim * 0.75f)) { crash("THE WINGS FOLDED: OVER-STRESSED"); return; }
        // to world
        vec3 Fw = qrot(q, F) + V(0, -9.81f * mass, 0); vec3 Tb = T;
        // ground: wheels
        onGround = false; justTouched = false; scrape = 0; rumble = 0; skidNoise = 0;
        auto applyW = [&](vec3 pw, vec3 fw) { Fw += fw; Tb += cross(qinv(q, pw - pos), qinv(q, fw)); };
        float nwheels = (float)tmax((int)wheels.size(), 1); float kBase = mass * 9.81f / (nwheels * 0.10f); float cBase = 2 * 0.75f * sqrtf(kBase * mass / nwheels);
        for (WheelS& wl : wheels) {
            wl.contact = false; if (wl.retract && gear > 0.05f) { wl.comp = 0; continue; }
            vec3 pw = toWorld(wl.r); World::Ground g = wd.ground(pw.x, pw.z); float pen = (g.h - pw.y) * g.n.y; if (pen <= 0) { wl.comp = 0; continue; }
            vec3 vp = vel + qrot(q, cross(w, wl.r - com)); float vn = dot(vp, g.n);
            if (g.surf == SF_WATER) { crash("DITCHED IN THE WATER"); ditched = true; return; }
            if (!wl.contact && wl.comp <= 0.001f && vn < -0.3f) { justTouched = true; touchV = -vn; touchSurf = g.surf; hardest = tmax(hardest, -vn); }
            if (vn < -4.2f && wl.type != G_SKID) { crash(wl.type == G_MAIN ? "THE UNDERCARRIAGE COLLAPSED" : "SNAPPED THE GEAR LEG"); return; }
            wl.contact = true; wl.comp = pen; wl.surf = g.surf; onGround = true;
            float Fn = kBase * tmin(pen, wl.travel) - cBase * vn; if (pen > wl.travel) Fn += kBase * 12 * (pen - wl.travel); Fn = tmax(Fn, 0.0f);
            float steer = 0; if (wl.type == G_NOSE) steer = yaw * 0.45f * (1 - 0.8f * smooth(8, 30, tas)); if (wl.type == G_TAIL) steer = -yaw * 0.35f * (1 - 0.8f * smooth(8, 30, tas)); wl.steer = steer;
            vec3 fb = V(sinf(steer), 0, cosf(steer));
            vec3 fw = qrot(q, fb); fw = norm(fw - g.n * dot(fw, g.n)); vec3 side = cross(g.n, fw);
            float vl = dot(vp, fw), vs2 = dot(vp, side);
            float roll0 = g.surf == SF_RUNWAY ? 0.018f : g.surf == SF_STRIP ? 0.04f : g.surf == SF_GRAVEL ? 0.06f : g.surf == SF_ROUGH ? 0.14f : 0.06f;
            float mu = wl.type == G_SKID ? 0.38f : roll0 + (wl.type == G_MAIN ? brake * 0.65f : 0); float muS = wl.type == G_SKID ? 0.35f : 0.75f;
            float Fl = -clampf(vl / 0.5f, -1, 1) * mu * Fn, Fs = -clampf(vs2 / 0.35f, -1, 1) * muS * Fn;
            applyW(pw, g.n * Fn + fw * Fl + side * Fs);
            wl.spin += vl / tmax(wl.wr, 0.05f) * dt; rumble += fabsf(vl) * (g.surf == SF_RUNWAY ? 0.3f : 1.0f); if (fabsf(vs2) > 2) skidNoise += fabsf(vs2);
            if (g.surf == SF_ROUGH && fabsf(vl) > 25 && wl.type == G_MAIN) { crash("NOSED OVER IN ROUGH GROUND"); return; }
        }
        // ground: the rest of the aircraft
        for (Probe& pr : probes) { vec3 pw = toWorld(pr.r); World::Ground g = wd.ground(pw.x, pw.z); float pen = (g.h - pw.y) * g.n.y; if (pen <= 0) continue;
            vec3 vp = vel + qrot(q, cross(w, pr.r - com)); float vn = dot(vp, g.n); vec3 vt = vp - g.n * vn; float vtm = len(vt);
            if (pr.kind == 1) { if (pr.eng >= 0 && !engs[pr.eng].dead && engs[pr.eng].rpm > 300) { engs[pr.eng].dead = true; propStrike = true; } continue; }
            if (g.surf == SF_WATER) { if (tas > 3) { crash("DITCHED IN THE WATER"); ditched = true; return; } continue; }
            if (vn < -5.0f || vtm > 42) { crash(vtm > 42 ? "HIT THE GROUND TOO FAST" : "SLAMMED INTO THE GROUND"); return; }
            float Fn = tmax(0.0f, kBase * 2 * pen - cBase * vn); vec3 ff = g.n * Fn - (vtm > 0.01f ? vt * (1 / vtm) : V(0, 0, 0)) * (0.55f * Fn * clampf(vtm / 0.5f, 0, 1)); applyW(pw, ff); scrape += vtm; onGround = true;
        }
        // integrate
        vel += Fw * (dt / mass); pos += vel * dt;
        vec3 Iw = mul(If, w); vec3 dw = mul(Ii, Tb - cross(w, Iw)); w += dw * dt;
        if (len(w) > 12) w = norm(w) * 12.0f;
        quat dq = q * Q(0, w.x, w.y, w.z); q = qnorm(Q(q.w + dq.w * 0.5f * dt, q.x + dq.x * 0.5f * dt, q.y + dq.y * 0.5f * dt, q.z + dq.z * 0.5f * dt));
        massUpdate(false);
        vs = vel.y; alt = pos.y; agl = pos.y - tmax(wd.height(pos.x, pos.z), 0.0f); if (!onGround) sinceTakeoff += dt; else sinceTakeoff = 0;
        gear = approach(gear, onGround ? tmin(gearT, gear) : gearT, dt * 0.25f); flaps = approach(flaps, flapsT, dt * 0.35f);
        if (pos.y < -5 || !(pos.y == pos.y)) { crash("LOST"); }
    }
    void crash(const char* why) { if (state == FL_CRASHED) return; state = FL_CRASHED; crashWhy = why; LOG("crash: %s at %.0f km/h", why, tas * 3.6f); }

    // ------------------------------------------------------------------ helpers for the HUD and tests
    vec3 fwd() const { return qrot(q, V(0, 0, 1)); } vec3 up() const { return qrot(q, V(0, 1, 0)); } vec3 right() const { return qrot(q, V(1, 0, 0)); }
    float heading() const { vec3 f = fwd(); return atan2f(f.x, -f.z); }
    float pitchAng() const { return asinf(clampf(fwd().y, -1, 1)); }
    float bank() const { vec3 r = right(), f = fwd(); vec3 hz = norm(cross(V(0, 1, 0), f)); (void)hz; return atan2f(-r.y, up().y); }
    float rpmFrac() const { if (engs.empty()) return 0; const PartDef& D = DEFS[engs[0].def]; return D.eng == E_PROP ? engs[0].rpm / D.rpmMax : engs[0].rpm; }
    float thrustTotal() const { float t = 0; for (const EngS& e : engs) t += e.thrust; return t; }
    bool hasRetract() const { for (const WheelS& wl : wheels) if (wl.retract) return true; return false; }
    bool stopped() const { return onGround && tas < 1.0f; }
};
