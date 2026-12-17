// The ragdoll, built from the model's real skeleton (the .mdl's v4 SKEL section: every Mixamo bone's name, parent and
// bind-pose joint position).
//
// 16 particles sit on the actual joints: pelvis, mid spine, neck, top of the head, both shoulders, elbows, wrists,
// hips, knees and ankles. They make 11 bodies:
//   lower torso  (pelvis, mid spine, both hips)        - rigid, all pairs held
//   upper torso  (mid spine, neck, both shoulders)     - rigid, all pairs held
//   head         (neck -> top of head)
//   upper arms   (shoulder -> elbow), forearms (elbow -> wrist)
//   thighs       (hip -> knee),       shins    (knee -> ankle)
// The torso halves share the mid-spine particle (a ball joint); every limb shares its joint particle with its
// parent. Hands and fingers are frozen onto the forearm, and feet and toes onto the shin: they keep exactly the pose
// they died in and get no physics of their own.
//
// Joint limits, solved with the stick constraints each pass, all measured against the parent body's current frame
// (bind-pose axes: the model faces +x, z up, arms out in the T-pose):
//   spine:     the upper torso can bend at most 40 degrees off the lower torso
//   neck:      the head stays within 45 degrees of the upper torso's up
//   shoulders: the upper arm stays within 100 degrees of straight out to the side (never in through the chest)
//   elbows:    one-way hinges: the forearm stays in the elbow's plane and bends 0-150 degrees, forward only
//   hips:      the thigh stays within 80 degrees of pointing down-and-a-bit-forward
//   knees:     one-way hinges: the shin bends 0-150 degrees, backward only
// A body's orientation: the torso halves by best-fit rotation of their 4 particles; a limb or the head by turning
// its parent's orientation the shortest way onto its current direction (so limbs never get a twist of their own).
// Verlet at a fixed 240 Hz, 8 passes, swept collision against the map with a radius per particle.
#pragma once

struct SkelBone { char name[32]; int parent; int skin; V3 head, tail; };
static std::vector<SkelBone> gSkel;  // from the .mdl (empty with an older file: no ragdoll)

enum { RP_PELVIS, RP_SPINE, RP_NECK, RP_HEADTOP, RP_SHO_L, RP_SHO_R, RP_ELB_L, RP_ELB_R, RP_WRI_L, RP_WRI_R,
       RP_HIP_L, RP_HIP_R, RP_KNE_L, RP_KNE_R, RP_ANK_L, RP_ANK_R, RP_N };
enum { RB_LOWER, RB_UPPER, RB_HEAD, RB_UARM_L, RB_UARM_R, RB_FARM_L, RB_FARM_R, RB_THIGH_L, RB_THIGH_R, RB_SHIN_L,
       RB_SHIN_R, RB_N };
static const int RAG_TORSO[2][4] = {{RP_PELVIS, RP_SPINE, RP_HIP_L, RP_HIP_R}, {RP_SPINE, RP_NECK, RP_SHO_L, RP_SHO_R}};
// the line bodies: from, to, parent body (in order: a parent always comes before its children)
struct RagLine { int body, a, b, parent; };
static const RagLine RAG_LINES[9] = {
    {RB_HEAD, RP_NECK, RP_HEADTOP, RB_UPPER},
    {RB_UARM_L, RP_SHO_L, RP_ELB_L, RB_UPPER},   {RB_UARM_R, RP_SHO_R, RP_ELB_R, RB_UPPER},
    {RB_FARM_L, RP_ELB_L, RP_WRI_L, RB_UARM_L},  {RB_FARM_R, RP_ELB_R, RP_WRI_R, RB_UARM_R},
    {RB_THIGH_L, RP_HIP_L, RP_KNE_L, RB_LOWER},  {RB_THIGH_R, RP_HIP_R, RP_KNE_R, RB_LOWER},
    {RB_SHIN_L, RP_KNE_L, RP_ANK_L, RB_THIGH_L}, {RB_SHIN_R, RP_KNE_R, RP_ANK_R, RB_THIGH_R}};
// the bones' thickness: what touches the map is a box of this half-size (world units) on every joint and on the
// middle of every limb / the head, so a shin or a forearm lies on the floor along its length
static const float RAG_RADIUS[RP_N] = {6, 6, 4, 4.5f, 4, 4, 3, 3, 2.5f, 2.5f, 4.5f, 4.5f, 3.5f, 3.5f, 3, 3};
struct RagCol { int a, b; float r; };  // a == b: a joint, else the middle of the a-b bone
static const int RAG_NCOL = RP_N + 9;
static RagCol RAG_COLS[RAG_NCOL];
static void ragColsInit() {
  static const float mid[9] = {5.5f, 3.5f, 3.5f, 3, 3, 5, 5, 3.5f, 3.5f};  // head, upper arms, forearms, thighs, shins
  for (int i = 0; i < RP_N; i++) RAG_COLS[i] = {i, i, RAG_RADIUS[i]};
  for (int i = 0; i < 9; i++) RAG_COLS[RP_N + i] = {RAG_LINES[i].a, RAG_LINES[i].b, mid[i]};
}

struct RagRig {
  bool ok = false;
  int ptBone[RP_N];          // skeleton bone whose head is the particle
  int ptSkin[RP_N];          // skin bone that carries the particle (the bone itself, or its nearest skinned parent)
  V3 bind[RP_N];             // model-space bind positions
  std::vector<int> bodyOf;   // per skin bone: its ragdoll body
  int found = 0;             // how many particle bones were found by name
};
static RagRig gRig;

// ---- small 3x3 helpers (row-major) ----
struct M3 { float m[9]; };
static M3 m3Id() { return {{1, 0, 0, 0, 1, 0, 0, 0, 1}}; }
static M3 m3Mul(const M3& a, const M3& b) {
  M3 r;
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++) r.m[i * 3 + j] = a.m[i * 3] * b.m[j] + a.m[i * 3 + 1] * b.m[3 + j] + a.m[i * 3 + 2] * b.m[6 + j];
  return r;
}
static M3 m3T(const M3& a) { return {{a.m[0], a.m[3], a.m[6], a.m[1], a.m[4], a.m[7], a.m[2], a.m[5], a.m[8]}}; }
static V3 m3V(const M3& a, V3 v) {
  return {a.m[0] * v.x + a.m[1] * v.y + a.m[2] * v.z, a.m[3] * v.x + a.m[4] * v.y + a.m[5] * v.z, a.m[6] * v.x + a.m[7] * v.y + a.m[8] * v.z};
}
// the shortest rotation taking unit u onto unit v
static M3 m3Swing(V3 u, V3 v) {
  V3 k = cross(u, v);
  float c = dot(u, v);
  if (c < -0.9999f) {  // opposite: half a turn about any axis square to u
    V3 a = fabsf(u.x) < 0.9f ? V3{1, 0, 0} : V3{0, 1, 0};
    a = norm(cross(u, a));
    return {{2 * a.x * a.x - 1, 2 * a.x * a.y, 2 * a.x * a.z, 2 * a.y * a.x, 2 * a.y * a.y - 1, 2 * a.y * a.z,
             2 * a.z * a.x, 2 * a.z * a.y, 2 * a.z * a.z - 1}};
  }
  float f = 1 / (1 + c);
  // I + K + K^2 / (1 + c), K = skew(k)
  M3 r = {{1 - f * (k.y * k.y + k.z * k.z), -k.z + f * k.x * k.y, k.y + f * k.x * k.z,
           k.z + f * k.x * k.y, 1 - f * (k.x * k.x + k.z * k.z), -k.x + f * k.y * k.z,
           -k.y + f * k.x * k.z, k.x + f * k.y * k.z, 1 - f * (k.x * k.x + k.y * k.y)}};
  return r;
}
// rotation part of a 3x3 (Mueller et al., "A Robust Method to Extract the Rotational Part of Deformations")
static M3 m3Polar(const float A[9], M3 start) {
  M3 R = start;
  for (int it = 0; it < 20; it++) {
    V3 om = {0, 0, 0}; float den = 0;
    for (int c = 0; c < 3; c++) {
      V3 rc = {R.m[c], R.m[3 + c], R.m[6 + c]}, ac = {A[c], A[3 + c], A[6 + c]};
      om = om + cross(rc, ac); den += dot(rc, ac);
    }
    om = om * (1.0f / (fabsf(den) + 1e-9f));
    float ang = len(om);
    if (ang < 1e-6f) break;
    V3 k = om * (1.0f / ang);
    float cs = cosf(ang), sn = sinf(ang), t = 1 - cs;
    M3 Q = {{cs + k.x * k.x * t, k.x * k.y * t - k.z * sn, k.x * k.z * t + k.y * sn,
             k.y * k.x * t + k.z * sn, cs + k.y * k.y * t, k.y * k.z * t - k.x * sn,
             k.z * k.x * t - k.y * sn, k.z * k.y * t + k.x * sn, cs + k.z * k.z * t}};
    R = m3Mul(Q, R);
  }
  return R;
}
// p turned about the unit axis k through c by angle a
static V3 ragRot(V3 p, V3 c, V3 k, float a) {
  V3 v = p - c;
  float cs = cosf(a), sn = sinf(a);
  return c + v * cs + cross(k, v) * sn + k * (dot(k, v) * (1 - cs));
}

static int skelFind(const char* name) {
  for (size_t i = 0; i < gSkel.size(); i++) if (!strcmp(gSkel[i].name, name)) return (int)i;
  return -1;
}
static void ragBuild() {
  RagRig& r = gRig;
  r = RagRig();
  const Model& m = gModel;
  if (gSkel.empty()) return;
  static const char* PT[RP_N] = {"Hips", "Spine1", "Neck", "HeadTop_End", "LeftArm", "RightArm", "LeftForeArm",
                                 "RightForeArm", "LeftHand", "RightHand", "LeftUpLeg", "RightUpLeg", "LeftLeg",
                                 "RightLeg", "LeftFoot", "RightFoot"};
  for (int i = 0; i < RP_N; i++) {
    int b = skelFind(PT[i]);
    if (i == RP_HEADTOP && b < 0) b = skelFind("Head");  // no end bone: the head's tail
    r.ptBone[i] = b;
    if (b < 0) continue;
    r.found++;
    r.bind[i] = (i == RP_HEADTOP && strcmp(gSkel[b].name, "Head") == 0) ? gSkel[b].tail : gSkel[b].head;
    int s = b;
    while (s >= 0 && gSkel[s].skin < 0) s = gSkel[s].parent;
    r.ptSkin[i] = s >= 0 ? gSkel[s].skin : 0;
  }
  if (r.found != RP_N) return;
  // each skin bone's body: walk up the skeleton to the first bone named here
  struct BN { const char* n; int b; };
  static const BN BODY[] = {{"Hips", RB_LOWER}, {"Spine", RB_LOWER}, {"Spine1", RB_UPPER}, {"Spine2", RB_UPPER},
                            {"LeftShoulder", RB_UPPER}, {"RightShoulder", RB_UPPER}, {"Neck", RB_HEAD}, {"Head", RB_HEAD},
                            {"LeftArm", RB_UARM_L}, {"RightArm", RB_UARM_R}, {"LeftForeArm", RB_FARM_L},
                            {"RightForeArm", RB_FARM_R}, {"LeftUpLeg", RB_THIGH_L}, {"RightUpLeg", RB_THIGH_R},
                            {"LeftLeg", RB_SHIN_L}, {"RightLeg", RB_SHIN_R}};
  r.bodyOf.assign(m.nb, RB_UPPER);
  for (size_t i = 0; i < gSkel.size(); i++) {
    if (gSkel[i].skin < 0 || gSkel[i].skin >= (int)m.nb) continue;
    int b = (int)i, body = -1;
    while (b >= 0 && body < 0) {
      for (const BN& e : BODY) if (!strcmp(gSkel[b].name, e.n)) { body = e.b; break; }
      b = gSkel[b].parent;
    }
    r.bodyOf[gSkel[i].skin] = body >= 0 ? body : RB_UPPER;
  }
  ragColsInit();
  r.ok = true;
}

static V3 gRagFocus = {0, 0, 0};    // world position of the last ragdoll drawn (its waist), for the -shot camera
static const float RAG_THROW = 1;  // (no extra throw on death: goochie)
static int gRagPull = 0;            // F1 CHARACTER: RAGDOLL STIFFNESS, damping of the limbs' swing (0 = none)
struct Ragdoll {
  bool fresh = true;          // set on death: start from the current pose
  float dt = 0;               // seconds since the last draw
  float acc = 0;              // time not yet simulated
  V3 v0 = {0, 0, 0};          // velocity at death (model frame, world units)
  std::vector<float> M0;      // the skin matrices frozen at death
  V3 x[RP_N], xp[RP_N];       // particles (the drawn shape's space)
  V3 d[RP_N];                 // their death positions
  M3 Rd[RB_N];                // each body's bind -> death rotation
  std::vector<std::pair<int, int>> sticks;
  std::vector<float> rest;
  // limits fitted to the pose it died in, so nothing snaps on the first frame: each cone (spine, neck, shoulders,
  // hips) is at least as wide as the death pose needs, and each hinge (elbows, knees) bends in the plane it was
  // bent in at death (its bend direction kept in the upper bone's frame)
  float coneMax[6];
  V3 hingeFront[4];
  // contacts kept from the last step (a plane per collider, shape space): the constraint passes keep everything on
  // the right side of them, so the sticks can't shove a limb back into the floor and have it pop out again
  bool con[RAG_NCOL];
  V3 cp[RAG_NCOL], cn[RAG_NCOL];
  float age = 0, still = 0;   // seconds simulated, seconds barely moving
  bool asleep = false;        // settled: stop simulating (it just lies there)
};

// each body's rotation from the bind pose to positions p (bindS = the bind positions in the same space)
static void ragFrames(const V3* p, const V3* bindS, M3* R) {
  for (int t = 0; t < 2; t++) {
    V3 qc = {0, 0, 0}, pc = {0, 0, 0};
    for (int i : RAG_TORSO[t]) { qc = qc + bindS[i]; pc = pc + p[i]; }
    qc = qc * 0.25f; pc = pc * 0.25f;
    float A[9] = {};
    for (int i : RAG_TORSO[t]) {
      V3 q = bindS[i] - qc, d = p[i] - pc;
      float qq[3] = {q.x, q.y, q.z}, dd[3] = {d.x, d.y, d.z};
      for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) A[a * 3 + b] += dd[a] * qq[b];
    }
    R[t == 0 ? RB_LOWER : RB_UPPER] = m3Polar(A, t == 0 ? m3Id() : R[RB_LOWER]);
  }
  for (const RagLine& l : RAG_LINES) {
    V3 db = norm(bindS[l.b] - bindS[l.a]), dn = p[l.b] - p[l.a];
    const M3& P = R[l.parent];
    if (len(dn) < 1e-4f) { R[l.body] = P; continue; }
    R[l.body] = m3Mul(m3Swing(m3V(P, db), norm(dn)), P);
  }
}

// keep unit-ish direction (x[b] - x[a]) within maxA of unit axis ax, turning the points idx about x[a]
static void ragCone(V3* x, int a, int b, V3 ax, float maxA, const int* idx, int nIdx) {
  V3 d = x[b] - x[a];
  float L = len(d);
  if (L < 1e-4f) return;
  d = d * (1 / L);
  float ang = acosf(clampf(dot(d, ax), -1, 1));
  if (ang <= maxA) return;
  V3 k = cross(d, ax);
  float s = len(k);
  if (s < 1e-5f) { k = fabsf(ax.z) < 0.9f ? cross(ax, V3{0, 0, 1}) : cross(ax, V3{1, 0, 0}); s = len(k); }
  k = k * (1 / s);
  for (int i = 0; i < nIdx; i++) x[idx[i]] = ragRot(x[idx[i]], x[a], k, ang - maxA);
}
// a one-way hinge at joint j between the upper segment (a -> j) and the lower one (j -> b): the lower segment is put
// in the plane of the upper one and its bend direction (front, unit), at a bend of 0..maxA toward front
static void ragHinge(V3* x, int a, int j, int b, V3 front, float maxA) {
  V3 u = x[j] - x[a], v = x[b] - x[j];
  float Lu = len(u), Lv = len(v);
  if (Lu < 1e-4f || Lv < 1e-4f) return;
  u = u * (1 / Lu);
  V3 f = front - u * dot(front, u);
  if (len(f) < 1e-4f) return;
  f = norm(f);
  float th = atan2f(dot(v, f), dot(v, u));  // the bend, measured in the hinge plane
  th = clampf(th, 0, maxA);
  x[b] = x[j] + (u * cosf(th) + f * sinf(th)) * Lv;
}
// the cones: joint particle, child particle, parent body, the cone's axis in the bind pose (null: the bind direction
// of the child segment), default half-angle (degrees), and the points that turn with the child
struct RagConeDef { int a, b, parent; V3 axis; bool bindDir; float deg; int idx[8]; int n; };
static const RagConeDef RAG_CONES[6] = {
    {RP_SPINE, RP_NECK, RB_LOWER, {0, 0, 0}, true, 40, {RP_NECK, RP_HEADTOP, RP_SHO_L, RP_SHO_R, RP_ELB_L, RP_ELB_R, RP_WRI_L, RP_WRI_R}, 8},
    {RP_NECK, RP_HEADTOP, RB_UPPER, {0, 0, 0}, true, 45, {RP_HEADTOP}, 1},
    {RP_SHO_L, RP_ELB_L, RB_UPPER, {0, 0, 0}, true, 100, {RP_ELB_L, RP_WRI_L}, 2},   // around the T-pose arm
    {RP_SHO_R, RP_ELB_R, RB_UPPER, {0, 0, 0}, true, 100, {RP_ELB_R, RP_WRI_R}, 2},
    {RP_HIP_L, RP_KNE_L, RB_LOWER, {0.35f, 0, -1}, false, 80, {RP_KNE_L, RP_ANK_L}, 2},  // down, a bit forward
    {RP_HIP_R, RP_KNE_R, RB_LOWER, {0.35f, 0, -1}, false, 80, {RP_KNE_R, RP_ANK_R}, 2}};
// the hinges: upper start, joint, lower end, upper body, default bend direction in the bind pose
struct RagHingeDef { int a, j, b, body; V3 front; };
static const RagHingeDef RAG_HINGES[4] = {{RP_SHO_L, RP_ELB_L, RP_WRI_L, RB_UARM_L, {1, 0, 0}},   // elbows bend forward
                                          {RP_SHO_R, RP_ELB_R, RP_WRI_R, RB_UARM_R, {1, 0, 0}},
                                          {RP_HIP_L, RP_KNE_L, RP_ANK_L, RB_THIGH_L, {-1, 0, 0}},  // knees backward
                                          {RP_HIP_R, RP_KNE_R, RP_ANK_R, RB_THIGH_R, {-1, 0, 0}}};
static V3 ragConeAxis(int c, const V3* bindS, const M3* R) {
  const RagConeDef& d = RAG_CONES[c];
  V3 a = d.bindDir ? bindS[d.b] - bindS[d.a] : d.axis;
  return norm(m3V(R[d.parent], a));
}
// fit the limits to the death pose x (frames R)
static void ragFitLimits(Ragdoll* rd, const V3* x, const V3* bindS, const M3* R) {
  const float D = 3.14159265f / 180;
  for (int c = 0; c < 6; c++) {
    const RagConeDef& d = RAG_CONES[c];
    V3 dir = norm(x[d.b] - x[d.a]);
    float ang = acosf(clampf(dot(dir, ragConeAxis(c, bindS, R)), -1, 1));
    rd->coneMax[c] = maxf(d.deg * D, ang + 5 * D);
  }
  for (int k = 0; k < 4; k++) {
    const RagHingeDef& d = RAG_HINGES[k];
    V3 u = norm(x[d.j] - x[d.a]), v = norm(x[d.b] - x[d.j]);
    V3 f = v - u * dot(v, u);
    // bent more than ~8 degrees: that's its plane; nearly straight: the default bend direction
    if (len(f) > 0.14f) rd->hingeFront[k] = m3V(m3T(R[d.body]), norm(f));
    else rd->hingeFront[k] = d.front;
  }
}
static void ragLimits(V3* x, const V3* bindS, const M3* R, const Ragdoll* rd) {
  const float D = 3.14159265f / 180;
  for (int c = 0; c < 6; c++) {
    const RagConeDef& d = RAG_CONES[c];
    ragCone(x, d.a, d.b, ragConeAxis(c, bindS, R), rd->coneMax[c], d.idx, d.n);
  }
  for (int k = 0; k < 4; k++) {
    const RagHingeDef& d = RAG_HINGES[k];
    ragHinge(x, d.a, d.j, d.b, m3V(R[d.body], rd->hingeFront[k]), 150 * D);
  }
}

// One ragdoll step for drawModel. M: the frozen skin matrices (rewritten to follow the bodies), NM: per bone normal
// matrices out. toS / placeS / unplaceS: model <-> drawn-shape space <-> world. SC: the shape scale.
template <class TS, class PS, class US>
static bool ragApply(Ragdoll* rd, std::vector<float>& M, std::vector<float>& NM, const float SC[3], float cy, float sy,
                     TS toS, PS placeS, US unplaceS) {
  const RagRig& g = gRig;
  const Model& m = gModel;
  if (!rd || !g.ok) return false;
  V3 bindS[RP_N];
  for (int i = 0; i < RP_N; i++) bindS[i] = toS(g.bind[i]);
  auto posed = [&](int i) {  // particle i in the frozen death pose
    const float* a = &M[(size_t)g.ptSkin[i] * 12];
    V3 p = g.bind[i];
    return toS(V3{a[0] * p.x + a[1] * p.y + a[2] * p.z + a[3], a[4] * p.x + a[5] * p.y + a[6] * p.z + a[7],
                  a[8] * p.x + a[9] * p.y + a[10] * p.z + a[11]});
  };
  if (rd->fresh) {
    rd->fresh = false;
    for (int i = 0; i < RP_N; i++) {
      rd->d[i] = rd->x[i] = posed(i);
      rd->xp[i] = rd->x[i] - rd->v0 * (1.0f / 240);  // the body's own velocity, nothing added
    }
    ragFrames(rd->d, bindS, rd->Rd);
    ragFitLimits(rd, rd->d, bindS, rd->Rd);
    rd->sticks.clear(); rd->rest.clear();
    for (int t = 0; t < 2; t++)
      for (int i = 0; i < 4; i++)
        for (int j = i + 1; j < 4; j++) rd->sticks.push_back({RAG_TORSO[t][i], RAG_TORSO[t][j]});
    for (const RagLine& l : RAG_LINES) rd->sticks.push_back({l.a, l.b});
    for (auto& s : rd->sticks) rd->rest.push_back(len(rd->d[s.first] - rd->d[s.second]));
    rd->acc = 0;
    for (int c = 0; c < RAG_NCOL; c++) rd->con[c] = false;
    rd->age = rd->still = 0; rd->asleep = false;
  }
  V3* x = rd->x; V3* xp = rd->xp;
  const float h = 1.0f / 240;
  rd->acc = minf(rd->acc + clampf(rd->dt, 0, 0.05f), 0.05f);
  if (rd->asleep) rd->acc = 0;
  float damp = 0.995f - gRagPull / 100.0f * 0.05f;
  V3 nf = {cy, sy, 0}, nr = {-sy, cy, 0};  // world -> model rotation rows
  M3 R[RB_N];
  auto colPos = [&](const V3* p, int c) {
    const RagCol& k = RAG_COLS[c];
    return k.a == k.b ? p[k.a] : (p[k.a] + p[k.b]) * 0.5f;
  };
  auto pushCol = [&](int c, V3 corr) {  // move a collider: a joint itself, or both ends of a bone
    const RagCol& k = RAG_COLS[c];
    x[k.a] = x[k.a] + corr;
    if (k.b != k.a) x[k.b] = x[k.b] + corr;
  };
  auto onPlanes = [&]() {  // keep every collider on the outside of its contact plane
    for (int c = 0; c < RAG_NCOL; c++) {
      if (!rd->con[c]) continue;
      float dd = dot(colPos(x, c) - rd->cp[c], rd->cn[c]);
      if (dd < 0) pushCol(c, rd->cn[c] * -dd);
    }
  };
  const float VMAX = 2500 * h;  // no particle moves faster than 2500 ups (nothing can fling it apart)
  while (rd->acc >= h) {
    rd->acc -= h;
    rd->age += h;
    for (int i = 0; i < RP_N; i++) {
      V3 v = (x[i] - xp[i]) * damp;
      float vl = len(v);
      if (vl > VMAX) v = v * (VMAX / vl);
      xp[i] = x[i];
      x[i] = x[i] + v + V3{0, 0, -800 * h * h};
    }
    ragFrames(x, bindS, R);
    onPlanes();
    for (int it = 0; it < 8; it++) {
      for (size_t c = 0; c < rd->sticks.size(); c++) {
        V3& a = x[rd->sticks[c].first]; V3& b = x[rd->sticks[c].second];
        V3 d = b - a;
        float l = len(d);
        if (l < 1e-5f) continue;
        V3 corr = d * ((l - rd->rest[c]) / l * 0.5f);
        a = a + corr; b = b - corr;
      }
      ragLimits(x, bindS, R, rd);
      onPlanes();
    }
    // the map: every collider (joints, then bone middles) swept from where it was to where it is now with its
    // thickness; a hit leaves it touching the surface (never pushed further out) and becomes its contact plane.
    // One not hitting anything but resting just above a floor keeps that floor as its plane.
    V3 nAcc[RP_N];
    for (int i = 0; i < RP_N; i++) nAcc[i] = V3{0, 0, 0};
    if (gRagCollide)
      for (int c = 0; c < RAG_NCOL; c++) {
        const RagCol& k = RAG_COLS[c];
        V3 m1 = colPos(x, c);
        V3 w0 = placeS(colPos(xp, c)), w1 = placeS(m1);
        V3 hit, n;
        bool got = gRagCollide(w0, w1, k.r, hit, n);
        if (!got) got = gRagCollide(w1, w1 - V3{0, 0, 1.0f}, k.r, hit, n);
        rd->con[c] = got;
        if (!got) continue;
        V3 nm = norm(V3{dot(nf, n), dot(nr, n), n.z});
        rd->cp[c] = unplaceS(hit); rd->cn[c] = nm;
        float dd = dot(m1 - rd->cp[c], nm);
        if (dd < 0) pushCol(c, nm * -dd);
        nAcc[k.a] = nAcc[k.a] + nm;
        if (k.b != k.a) nAcc[k.b] = nAcc[k.b] + nm;
      }
    // touching something: no bounce off it (the velocity into or out of it is dropped) and friction on the slide
    float maxMove = 0;
    for (int i = 0; i < RP_N; i++) {
      V3 v = x[i] - xp[i];
      if (dot(nAcc[i], nAcc[i]) > 1e-6f) {
        V3 n = norm(nAcc[i]);
        float vn = dot(v, n);
        V3 vt = v - n * vn;
        v = vt * 0.8f + n * (vn > 0 ? vn * 0.2f : 0.0f);
        xp[i] = x[i] - v;
      }
      maxMove = maxf(maxMove, len(v));
    }
    // settled (everything slower than ~5 ups for half a second, after the first second): it stops for good
    rd->still = maxMove < 0.02f ? rd->still + h : 0;
    if (rd->age > 1 && rd->still > 0.5f) { rd->asleep = true; rd->acc = 0; break; }
  }
  // the bodies now, and each skin bone carried along by its body's turn since death
  ragFrames(x, bindS, R);
  gRagFocus = placeS((x[RP_PELVIS] + x[RP_SPINE]) * 0.5f);
  M3 G[RB_N]; V3 qc[RB_N], dc[RB_N];
  for (int t = 0; t < 2; t++) {
    int b = t == 0 ? RB_LOWER : RB_UPPER;
    qc[b] = dc[b] = V3{0, 0, 0};
    for (int i : RAG_TORSO[t]) { qc[b] = qc[b] + rd->d[i]; dc[b] = dc[b] + x[i]; }
    qc[b] = qc[b] * 0.25f; dc[b] = dc[b] * 0.25f;
  }
  for (const RagLine& l : RAG_LINES) { qc[l.body] = rd->d[l.a]; dc[l.body] = x[l.a]; }
  for (int b = 0; b < RB_N; b++) G[b] = m3Mul(R[b], m3T(rd->Rd[b]));
  NM.assign((size_t)m.nb * 9, 0.0f);
  for (uint32_t b = 0; b < m.nb; b++) {
    int k = g.bodyOf[b];
    const float* o = G[k].m;
    float* a = &M[(size_t)b * 12];
    float sa[12];
    for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) sa[r * 4 + c] = a[r * 4 + c] * SC[r];  // S M
    float n[12];
    float q[3] = {qc[k].x, qc[k].y, qc[k].z}, dd[3] = {dc[k].x, dc[k].y, dc[k].z};
    for (int r = 0; r < 3; r++) {
      for (int c = 0; c < 3; c++) n[r * 4 + c] = (o[r * 3] * sa[c] + o[r * 3 + 1] * sa[4 + c] + o[r * 3 + 2] * sa[8 + c]) / SC[r];
      float t0 = sa[3] - q[0], t1 = sa[7] - q[1], t2 = sa[11] - q[2];
      n[r * 4 + 3] = (o[r * 3] * t0 + o[r * 3 + 1] * t1 + o[r * 3 + 2] * t2 + dd[r]) / SC[r];
    }
    float* nm = &NM[(size_t)b * 9];
    for (int r = 0; r < 3; r++)
      for (int c = 0; c < 3; c++)
        nm[r * 3 + c] = o[r * 3] * a[c] / SC[0] + o[r * 3 + 1] * a[4 + c] / SC[1] + o[r * 3 + 2] * a[8 + c] / SC[2];
    memcpy(a, n, sizeof n);
  }
  return true;
}
