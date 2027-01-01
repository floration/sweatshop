// headcam.h - part of struct Game: your head. It's ../remi-gaillard's (headcam.inc there): it hangs on springs from the body and gets pushed around by what the
// body really does, steps when a foot lands, starting and stopping, turning, landing, the breath. On top of that sits a second, slower and looser spring, the sway:
// changing direction, crouching, being shot at, being hit and firing push that one, and it wobbles until it has calmed down. The closer to death, the more of everything.
// What it does to the view is also what it does to your aim: bullets go where the crosshair is.
struct Head {
    float ang[3] = { 0, 0, 0 }, angV[3] = { 0, 0, 0 }, sw[3] = { 0, 0, 0 }, swV[3] = { 0, 0, 0 }; vec3 off = { 0, 0, 0 }, offV = { 0, 0, 0 }, vel = { 0, 0, 0 }, wish = { 0, 0, 0 };   // yaw, pitch, lean to the right
    float yaw = 0, gait = 0, run = 0, amp = 1, bank = 0, lean = 0, tired = 0, breath = 0, accT = 1, accK = 0, accS = 1, t = 0, aim = 0; bool first = true; int low = 0, n = 0, cur = -1;
    float out[6] = { 0, 0, 0, 0, 0, 0 };   // right, up, forward in meters, then yaw, pitch, lean
} head;
float headK() const { return GP.wobble * (1 + .75f * GP.wobbleLow * me.sick) * lerpf(1, .35f, head.aim); }   // how much of it there is right now
float viewYaw() const { return me.yaw + head.out[3] + me.punchS; }
float viewPitch() const { return clampf(me.pitch + head.out[4] + me.punch, -1.55f, 1.55f); }
void sway(float yaw, float pitch, float lean) { const float k = headK(); head.swV[0] += yaw * k; head.swV[1] += pitch * k; head.swV[2] += lean * k; }   // a push, in radians a second
void scare(float k) { sway(rnd(-.35f, .35f) * k, rnd(-.55f, .15f) * k, (rnd() < .5f ? -1.0f : 1.0f) * rnd(.35f, .8f) * k); head.offV += V(rnd(-.25f, .25f), -.22f, -.10f) * (k * headK()); }   // you flinch
void shoved(vec3 from, float k) {   // something hits you out of that direction: the head goes the other way
    vec3 d = delta(me.pos, from); d.y = 0; d = len(d) > .01f ? norm(d) : V(0, 0, 0); const float s = dot(d, right), f = dot(d, dirFrom(me.yaw, 0)); sway(s * .5f * k, f * -.60f * k + .20f * k, s * 1.1f * k); head.offV += V(s, -.15f, f) * (.55f * k * headK()); }
void landed(float v) { const float k = clampf(v / 6, 0, 2) * headK(); head.offV.y -= 4.6f * k; head.angV[1] -= 1.6f * k; head.swV[1] -= .45f * k; head.swV[2] += (rnd() < .5f ? -.35f : .35f) * k; }
void calmHead(float dt) { for (float& o : head.out) o *= expf(-dt * 6); head.first = true; }
void moveHead(float dt, bool foot, vec3 wish) {   // foot: one just came down. wish: where you want to go, 0..1
    Head& H = head; const float D2 = PI / 180, WR = 2 * PI * 9, ZR = .6f, WP = 2 * PI * 6, ZP = .5f, hurt = GP.wobbleLow * me.sick; const vec3 vel = V(me.vel.x, 0, me.vel.z), F_ = dirFrom(me.yaw, 0); const float sp = len(vel);
    if (H.first || H.cur != cur) { const float a = H.aim; H = Head(); H.aim = a; H.first = false; H.cur = cur; H.vel = vel; H.yaw = me.yaw; H.wish = wish; H.low = stance(); } H.t += dt; H.aim = damp(H.aim, me.zoom ? 1.0f : 0.0f, 9, dt); const float mo = headK();
    float A[3] = { 0, 0, 0 }; vec3 P = V(0, 0, 0); const auto wob = [&](float a, float b, float c, float ph) { return sinf(H.t * a + ph) * .5f + sinf(H.t * b + ph * 1.7f) * .3f + sinf(H.t * c + ph * 2.9f) * .2f; };

    // ---- going. Walking the head goes up and over the standing leg, running it sinks into every step and flies in between
    const bool moving = me.grounded && sp > .4f; H.run = damp(H.run, smooth(2.6f, 4.6f, sp), 4, dt); H.gait = damp(H.gait, moving ? 1.0f : 0.0f, moving ? 5.0f : 7.0f, dt); const float rw = H.run; H.tired = clampf(H.tired + ((sp > 5 ? .07f : 0) - H.tired * .1f) * dt, 0, 1); const float ex = tmax(H.tired, tmin(1.0f, hurt));
    if (foot) { const float side = (int)floorf(me.bobT / PI) & 1 ? 1.0f : -1.0f; H.n++; H.amp = 1 + .22f * (rnd() - .5f); const float k = mo * (.35f + .65f * rw) * clampf(sp / 6, .25f, 1.6f) * H.amp * (1 + .5f * ex); H.offV.y -= .34f * k; H.angV[2] += side * .8f * D2 * k * WR * .15f; H.angV[0] += side * .3f * D2 * k * WR * .15f; H.angV[1] -= .75f * D2 * k * WR * .15f; H.accT = 0; H.accS = side; H.accK = .34f * mo * (.3f + .7f * rw) * clampf(sp / 5, .3f, 1.5f) * H.amp; }
    if (H.gait > .003f) {
        const float S = me.bobT / (2 * PI) - floorf(me.bobT / (2 * PI)), s = S * 2 - floorf(S * 2), a = H.gait * mo * H.amp, sn = sinf(2 * PI * S), c = clampf(.45f - .02f * sp, .26f, .45f), dn = clampf(.038f - .0015f * sp, .02f, .035f), hi = clampf(.03f - .0012f * sp, .015f, .027f), q = (s - c) / (1 - c);
        const float yW = clampf(.02f + .015f * sp, 0, .055f) * (sinf(PI * s) - .6366f), yR = (s < c ? -dn * sinf(PI * s / c) : hi * 4 * q * (1 - q)) + dn * c * .6366f - hi * (1 - c) * .6667f, y = lerpf(yW, yR, rw) * a, on = (sn < 0 ? -1.0f : 1.0f) * powf(fabsf(sn), .35f) * .3f * rw * a, heave = sinf(me.bobT * .5f) * .3f * rw * a;
        P += V(-(lerpf(.025f, .010f, rw) * sn * .5f * a + on * .015f), y + heave * .012f, -lerpf(.008f, .006f, rw) * sinf(2 * PI * s) * a);
        A[0] += -(.5f + .6f * rw) * D2 * .75f * sinf(2 * PI * S + .6f) * a - on * .6f * D2; A[1] += -.5f * y / 4 - .17f * D2 * sinf(2 * PI * s) * a + heave * .8f * D2; A[2] += -(.3f + .15f * rw) * D2 * sn * a - on * D2; }
    const vec3 acc = (vel - H.vel) * (1 / dt); H.vel = vel; vec3 la = V(dot(acc, right), 0, dot(acc, F_)); { const float l = len(la); if (l > 45) la = la * (45 / l); } H.lean = damp(H.lean, clampf(-la.z * .0016f, -.05f, .05f) * mo, 5, dt); A[1] += H.lean; A[2] += clampf(la.x * .0011f, -.04f, .04f) * mo;
    const float turn_ = wrapAngle(me.yaw - H.yaw) / dt; H.yaw = me.yaw; H.bank = damp(H.bank, clampf(turn_ * .010f, -.06f, .06f) * mo, 6, dt); A[2] += H.bank;
    H.breath += 2 * PI * 14 * (1 + 1.6f * ex) / 60 * dt; if (H.breath > 200 * PI) H.breath -= 200 * PI; { const float b = (sinf(H.breath) + .3f * sinf(2 * H.breath - .6f)) * .25f * (1 + 2 * ex) * D2 * mo; A[1] += b * .5f; P.y += b * .35f; }
    { const float k = mo * (.10f + .75f * hurt) * D2; A[0] += k * wob(1.3f, 2.1f, .7f, 1.1f); A[1] += k * wob(.83f, 1.61f, 2.71f, 6.3f); A[2] += k * 1.8f * wob(.57f, 1.19f, 1.93f, 7.7f); }   // never quite still, and close to death it drifts off

    // ---- the sway
    const vec3 dw = wish - H.wish; if (len(dw) > .55f) { const float s = dot(dw, right), f = dot(dw, F_), k = me.grounded ? 1.0f : .3f, w = tmin(1.0f, .55f + sp * .09f); sway(s * -.10f * k * w, (-f * .24f - .10f) * k * w, s * -.42f * k * w); head.offV += V(-s, -.35f, -f) * (.13f * k * mo); H.wish = wish; }   // the body goes, the head is late
    if (H.low != stance()) { const bool dn = stance() > H.low; const float q = abs(stance() - H.low) > 1 || stance() == 2 ? 1.5f : 1.0f, s = H.n & 1 ? 1.0f : -1.0f; H.low = stance(); sway(s * .10f * q, (dn ? -.55f : .42f) * q, s * .45f * q); H.offV += V(s * .10f, dn ? -.35f : .25f, dn ? .12f : -.05f) * (mo * q); }
    const float WS = 2 * PI * 2.1f, ZS = lerpf(.34f, .20f, tmin(1.0f, hurt));

    for (int k = 0; k < 4; k++) { const float h = dt / 4; for (int i = 0; i < 3; i++) { H.angV[i] += (WR * WR * (A[i] - H.ang[i]) - 2 * ZR * WR * H.angV[i]) * h; H.ang[i] += H.angV[i] * h; H.swV[i] += (-WS * WS * H.sw[i] - 2 * ZS * WS * H.swV[i]) * h; H.sw[i] = clampf(H.sw[i] + H.swV[i] * h, -.22f, .22f); } H.offV += ((P - H.off) * (WP * WP) - H.offV * (2 * ZP * WP) - la * (.20f * mo)) * h; H.off += H.offV * h; }
    H.off = V(clampf(H.off.x, -.16f, .16f), clampf(H.off.y, -.24f, .14f), clampf(H.off.z, -.16f, .16f)); H.accT += dt; const float x = H.accT / .02f, hit_ = H.accT < .25f ? H.accK * x * expf(1 - x) : 0;   // the knock of the heel, too quick for the springs
    const float o[6] = { H.off.x + hit_ * H.accS * .004f, H.off.y - hit_ * .012f, H.off.z, H.ang[0] + H.sw[0] + hit_ * H.accS * .25f * D2, H.ang[1] + H.sw[1] - hit_ * .7f * D2, H.ang[2] + H.sw[2] + hit_ * H.accS * .5f * D2 }; memcpy(H.out, o, sizeof o); }
// ---- the lamp on your left shoulder. It points where the shoulder does, not where you look: it stays behind when you turn, swings past, and goes along with every step
struct Lamp_ { float yaw = 0, pitch = 0, vy = 0, vp = 0; } lamp;   // how far off your view it is, and how fast that changes
int stance() const { return me.prone ? 2 : me.crouch ? 1 : 0; }
vec3 lampAt() const { return V(cosf(me.yaw), 0, sinf(me.yaw)) * -.25f - V(0, me.low > 1 ? lerpf(.22f, .10f, me.low - 1) : .22f, 0); }   // from your eye
vec3 lampDir() const { return dirFrom(me.yaw + .025f + lamp.yaw, clampf(me.pitch + .015f + lamp.pitch, -1.55f, 1.55f)); }   // .025: turned in a little, so the beam crosses your view some way off
void moveLamp(float dt, float hs) {   // before moveGun, which takes note of where you looked
    const float ty_ = wrapAngle(me.yaw - me.yawWas), tp_ = me.pitch - me.pitchWas; if (fabsf(ty_) < 1) { lamp.yaw -= ty_ * GP.lightLag; lamp.pitch -= tp_ * GP.lightLag; }
    const float k = me.bobA * GP.lightSway, run = smooth(3, 6, hs), to = sinf(me.bobT + .4f) * (.07f + .10f * run) * k + head.sw[0] * .8f, tp = (sinf(2 * me.bobT + .9f) * (.035f + .065f * run) - .03f * run) * k + sinf(head.breath) * .006f * GP.lightSway + head.sw[1] * .8f, W_ = 11, Z_ = .42f;
    for (int i = 0; i < 3; i++) { const float h = dt / 3; lamp.vy += ((to - lamp.yaw) * W_ * W_ - 2 * Z_ * W_ * lamp.vy) * h; lamp.vp += ((tp - lamp.pitch) * W_ * W_ - 2 * Z_ * W_ * lamp.vp) * h; lamp.yaw += lamp.vy * h; lamp.pitch += lamp.vp * h; } lamp.yaw = clampf(lamp.yaw, -.60f, .60f); lamp.pitch = clampf(lamp.pitch, -.45f, .45f); }
void moveGun(float dt) {   // the weapon in the picture is heavy as well: it stays behind when you turn, is thrown back by a shot and swings back
    const float heft = me.w >= 0 ? WPN[me.w].heft : .3f, W_ = lerpf(17, 11, tmin(1.0f, heft)), Z_ = .52f, dy = clampf(wrapAngle(me.yaw - me.yawWas) / dt, -9, 9), dp = clampf((me.pitch - me.pitchWas) / dt, -6, 6); me.yawWas = me.yaw; me.pitchWas = me.pitch;
    const float side = dot(me.vel, right), tx = clampf(-dy * 7 * heft - side * .9f * heft, -34, 34) + head.sw[2] * 90, ty = clampf(dp * 7 * heft, -5, 30) + fabsf(head.sw[1]) * 60; for (int k = 0; k < 3; k++) { const float h = dt / 3; me.gvx += ((tx - me.gx) * W_ * W_ - 2 * Z_ * W_ * me.gvx) * h; me.gvy += ((ty - me.gy) * W_ * W_ - 2 * Z_ * W_ * me.gvy) * h; me.gx += me.gvx * h; me.gy += me.gvy * h; } me.gx = clampf(me.gx, -44, 44); me.gy = clampf(me.gy, -5, 60); }
