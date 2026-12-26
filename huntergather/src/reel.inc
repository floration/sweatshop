// reel.inc - included inside struct Game: pulling a fish out. It fights at the surface, bursts out with a splash, swings through the air on the line, wriggling,
// and lands in the curator's hands, from where the pose with the find goes on. With a full bag it jumps back into the water.
static constexpr float R_PULL = 0.32f, R_LAND = 1.02f;      // seconds: when it leaves the water, when it is in the hands
float reelRoll = 1; bool fromRod = false; int splashes = 0;      // which of its sides it shows on the way, so that it does not have to roll over at the end; the find in the hands came from the rod
struct Toss { int item = -1; float t = 0; vec3 from, to; } toss;
static vec3 foam() { return V(0.88f, 0.96f, 1.0f); }
vec3 handsAt() const { return pos + dirOf(yaw) * 0.42f + V(0, 0.93f, 0); }      // about where a find is held up
vec3 middleOf(int it) const { const Model& q = P->models[iModel[it]]; const vec3 st = stretch(it); return V(q.c[0] * st.x, q.c[1] * st.y, q.c[2] * st.z); }
Mat shownMat(int it, vec3 m) const { const Mat M = standing(it, 0.40f, 0.50f); const vec3 c = mPt(M, middleOf(it)); return mT(m) * mY(yaw) * mT(-c.x, -c.y * 0.80f, -c.z) * M; }
// the fish on the hook, a seconds after the pull. All fish models look along -x and have their back at +y
Mat hooked(int it, float a, vec3* mouth = 0, vec3* mid = 0) const {
    const Mat A = shownMat(it, handsAt()); const vec3 c = middleOf(it), up = V(0, 1, 0); const Model& q = P->models[iModel[it]]; const float s0 = len(lying(it, ITEM[it].size).x), s1 = len(A.x), half = (q.hi[0] - q.lo[0]) * 0.5f * stretch(it).x;
    const vec3 home = norm(V(pos.x - bob.x, 0, pos.z - bob.z) + V(1e-4f, 0, 0)), side = cross(up, home); const float b = tmin(a, R_PULL), u = clampf((a - R_PULL) / (R_LAND - R_PULL), 0, 1), calm = 1 - smooth(0.6f, 1, u);
    vec3 head = norm(home * 0.8f + up * (0.35f + 0.5f * smooth(0, R_PULL, a)) + side * (0.55f * sinf(b * 40))); const vec3 lip = V(bob.x, -0.36f + 0.16f * fabsf(sinf(b * 21)) + 0.10f * smooth(0.2f, R_PULL, a), bob.z) + side * (0.12f * sinf(b * 40 + 0.8f)), p0 = lip - head * (half * s0), p1 = mPt(A, c);
    vec3 p = mix(p0, p1, u); p.y += 4.6f * u * (1 - u); const vec3 line = norm(rodTip - p); head = norm(mix(head, line, smooth(0, 0.25f, u)) + side * (0.42f * sinf(a * 27) * calm * smooth(0, 0.1f, u)));
    vec3 X = head * -1, Y = cross(norm(camP - p + side * (1.8f * sinf(a * 27 + 1.2f) * calm)), X) * reelRoll; const float k = smooth(0.50f, 1, u), s = lerpf(s0, s1, smooth(0.4f, 1, u)); X = norm(mix(X, A.x * (1 / s1), k)); Y = mix(Y, A.y * (1 / s1), k); Y = norm(Y - X * dot(X, Y)); const vec3 Z = cross(X, Y);
    if (mouth) *mouth = p - X * (half * s); if (mid) *mid = p; Mat M = { X * s, Y * s, Z * s, p }; M.t = p - mDir(M, c); return M;
}
void startReel() {
    Fish& f = fish[fi]; f.p = V(bob.x, f.p.y, bob.z); f.yaw = angOf(pos - bob); reelRoll = 1; splashes = 0; const Mat A = shownMat(f.item, handsAt()), M = hooked(f.item, (R_PULL + R_LAND) / 2); if (dot(M.y, A.y) < 0) reelRoll = -1;
    setAct(A_REEL); play(S_REEL); play(S_SPLASH, 0.35f, 1.3f); puff(bob, foam(), 10, 1.4f, 5);
}
void updateReel(float dt) {
    const int it = fish[fi].item; vec3 mid; hooked(it, at, 0, &mid); const bool tick = (int)(at / 0.07f) != (int)((at - dt) / 0.07f);
    if (at < R_PULL) { if (tick) puff(V(bob.x + rnd(-0.2f, 0.2f), -0.28f, bob.z + rnd(-0.2f, 0.2f)), foam(), 4, 1.5f, 5); return; }
    if (!hit) { hit = true; splashes++; play(S_SPLASH, 0.9f, 0.8f); play(S_SWING, 0.5f, 0.9f); puff(V(bob.x, -0.28f, bob.z), foam(), 30, 2.9f, 8); puff(mid, foam(), 12, 1.6f, 6); }
    if (tick) puff(mid, foam(), 2, 0.5f, 4);      // it drips
    if (at < R_LAND) return;
    fish[fi].gone = true; fish[fi].t = -rnd(8, 18); fi = -1; play(S_CATCH, 0.7f); puff(mid, foam(), 8, 1.0f, 4);
    if (give(it, true)) fromRod = act == A_SHOW; else { toss = { it, 0, mid, V(bob.x, -0.40f, bob.z) }; setAct(A_NONE); }
}
void updateToss(float dt) {
    if (act != A_SHOW) fromRod = false; if (toss.item < 0) return; toss.t += dt / 0.75f; if (toss.t < 1) return;
    play(S_SPLASH, 0.7f); puff(V(toss.to.x, -0.28f, toss.to.z), foam(), 20, 2.0f, 7); toss.item = -1;
}
void drawToss(std::vector<DrawCmd>& d) const {
    if (toss.item < 0) return; const float t = clampf(toss.t, 0, 1); vec3 p = mix(toss.from, toss.to, t); p.y += 3.0f * t * (1 - t); const vec3 c = middleOf(toss.item), way = toss.to - toss.from;
    d.push_back({ rModel[toss.item], mT(p) * mY(angOf(way) + PI / 2 + 0.3f * sinf(t * 30)) * mZ(-1.0f + 2.1f * t) * lying(toss.item, ITEM[toss.item].size) * mT(c * -1), 0.02f, 0, 0, 0 });
}
