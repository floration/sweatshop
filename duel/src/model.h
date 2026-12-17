// The player model: a Mixamo character converted by tools/export_model.py and baked into the exe as two RCDATA
// resources (the .mdl and its JPEG texture, decoded with Windows' own WIC codec). Skinned on the CPU each frame:
// every bone has a 3x4 skin matrix per animation frame, blended between frames and weighted onto up to 4 bones
// per vertex.
#pragma once
#include <wincodec.h>
#undef small

struct Clip {
  char name[16];
  uint32_t nf; float fps; bool loop;
  std::vector<float> mats;   // nf * nb * 12
  std::vector<float> hands;  // nf * 12: right hand pose in model space
};
struct Model {
  bool ok = false;
  uint32_t nv = 0, ni = 0, nb = 0;
  std::vector<float> pos, nrm, uv, w;  // 3, 3, 2, 4 per vertex
  std::vector<uint8_t> bi;             // 4 per vertex
  std::vector<uint32_t> idx;
  std::vector<Clip> clips;
  std::vector<uint8_t> body; // per skin bone: the bone leading its ragdoll body (empty: read the rig off the skin)
  std::vector<uint8_t> bodyPar;  // per skin bone: its body's parent body's lead (255: none)
  std::vector<V3> sp, sn;    // skinned scratch
};
static Model gModel;
enum { AN_IDLE, AN_RUNF, AN_RUNB, AN_RUNL, AN_RUNR, AN_JUMP, AN_DEATH, AN_N };
static const char* AN_NAME[AN_N] = {"idle", "run_f", "run_b", "run_l", "run_r", "jump", "death"};
static int gClipOf[AN_N];  // -1 when the file lacks that clip

static bool loadResource(int id, const uint8_t*& data, size_t& size) {
  HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(id), MAKEINTRESOURCEA(10));
  if (!r) return false;
  HGLOBAL g = LoadResource(0, r);
  if (!g) return false;
  data = (const uint8_t*)LockResource(g);
  size = SizeofResource(0, r);
  return data && size;
}

static bool decodeImage(const uint8_t* data, size_t size, uint32_t& w, uint32_t& h, std::vector<uint8_t>& rgba) {
  CoInitializeEx(0, COINIT_MULTITHREADED);
  IWICImagingFactory* f = 0;
  if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f)))) return false;
  bool ok = false;
  IWICStream* st = 0; IWICBitmapDecoder* dec = 0; IWICBitmapFrameDecode* fr = 0; IWICFormatConverter* cv = 0;
  if (SUCCEEDED(f->CreateStream(&st)) && SUCCEEDED(st->InitializeFromMemory((BYTE*)data, (DWORD)size)) &&
      SUCCEEDED(f->CreateDecoderFromStream(st, 0, WICDecodeMetadataCacheOnLoad, &dec)) && SUCCEEDED(dec->GetFrame(0, &fr)) &&
      SUCCEEDED(f->CreateFormatConverter(&cv)) &&
      SUCCEEDED(cv->Initialize(fr, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom))) {
    UINT ww, hh;
    cv->GetSize(&ww, &hh);
    w = ww; h = hh;
    rgba.resize((size_t)w * h * 4);
    ok = SUCCEEDED(cv->CopyPixels(0, w * 4, (UINT)rgba.size(), rgba.data()));
  }
  if (cv) cv->Release();
  if (fr) fr->Release();
  if (dec) dec->Release();
  if (st) st->Release();
  f->Release();
  return ok;
}

// bilinear resample of an RGBA8 image to tw x th
static std::vector<uint8_t> resampleRGBA(const std::vector<uint8_t>& s, uint32_t w, uint32_t h, uint32_t tw, uint32_t th) {
  if (w == tw && h == th) return s;
  std::vector<uint8_t> o((size_t)tw * th * 4);
  for (uint32_t y = 0; y < th; y++)
    for (uint32_t x = 0; x < tw; x++) {
      float fx = (x + 0.5f) * w / tw - 0.5f, fy = (y + 0.5f) * h / th - 0.5f;
      fx = fx < 0 ? 0 : fx; fy = fy < 0 ? 0 : fy;
      uint32_t x0 = (uint32_t)fx, y0 = (uint32_t)fy;
      if (x0 > w - 1) x0 = w - 1;
      if (y0 > h - 1) y0 = h - 1;
      uint32_t x1 = x0 + 1 < w ? x0 + 1 : w - 1, y1 = y0 + 1 < h ? y0 + 1 : h - 1;
      float ax = fx - x0, ay = fy - y0;
      for (int c = 0; c < 4; c++) {
        float a = s[(y0 * w + x0) * 4 + c] * (1 - ax) + s[(y0 * w + x1) * 4 + c] * ax;
        float b = s[(y1 * w + x0) * 4 + c] * (1 - ax) + s[(y1 * w + x1) * 4 + c] * ax;
        o[((size_t)y * tw + x) * 4 + c] = (uint8_t)(a * (1 - ay) + b * ay + 0.5f);
      }
    }
  return o;
}

static bool gMatcap = true;  // F1 debug menu: matcap shading on players (else diffuse + rim glow)
static int gEnemyHue = 0;    // F1 debug menu ENEMY HUE: degrees the enemy's matcap and colour are hue-rotated
// rotate a colour's hue by deg degrees (around the grey axis, same as shaders/skin.frag)
static void hueRotate(const float* in, float deg, float* out) {
  float th = deg * 3.14159265f / 180.0f, cs = cosf(th), sn = sinf(th), k = 0.57735027f;
  float d = k * (in[0] + in[1] + in[2]);
  float cr[3] = {k * (in[2] - in[1]), k * (in[0] - in[2]), k * (in[1] - in[0])};  // k x in
  for (int i = 0; i < 3; i++) out[i] = clampf(in[i] * cs + cr[i] * sn + k * d * (1 - cs), 0, 1);
}

// ---- ragdoll rig --------------------------------------------------------------------------------------------------
// The .mdl holds only skin matrices (no hierarchy), so the rig is read off the mesh's skin weights: each bone that
// owns enough of the mesh gets a particle at its weighted centre, and every pair of such bones that share blended
// vertices gets a joint particle where they meet (the weighted centre of the shared vertices). Each bone keeps its
// points rigid (distance constraints between all of them), a shared joint particle makes a ball joint. Bones with
// too little mesh (fingers, toes, end bones) ride along with the neighbour they share most with.
struct RagRig {
  std::vector<int> active;               // bone -> rig body index, or -1
  std::vector<int> owner;                // bone -> bone whose motion it follows (itself when active)
  std::vector<V3> bindPt;                // bind-space position of each particle
  std::vector<std::vector<int>> pts;     // per bone (active only): its particle indices, centre first
  std::vector<std::pair<int, int>> jointBones;  // per joint particle (index - nCentres): the two bones it joins
  int nCentres = 0;
  std::vector<std::pair<int, int>> cons; // distance constraints (particle pairs)
  // proper joint limits (see ragLimits): limbs found from the joint graph, each an upper bone (thigh / upper arm)
  // and a lower one (shin / forearm). Each limb bone gets an extra "axis" particle sticking out along its hinge
  // axis, so its twist is simulated (a bone's points on one line can't say how it's turned) and the knee / elbow
  // can be a real one-way hinge.
  struct Limb {
    int p0, p1, uc, lc, ua, la;   // shoulder/hip joint, elbow/knee joint, centres, axis particles
    bool leg;
    float sgn;                     // which way round the hinge bends (from the bind pose)
    float outSide;                 // +1 / -1: which side of the body
    std::vector<int> up, lo;       // particles that turn with the whole limb (not p0) / with the lower bone (not p1)
  };
  std::vector<Limb> limbs;
  std::vector<int> extraBone;            // per axis particle (index - nCentres - joints): its bone
  std::vector<int> torso;                // particles that define the torso's frame
  int neck = -1;                         // the head's joint particle
  std::vector<int> head;                 // the head's other particles
  V3 F = {1, 0, 0}, S = {0, 1, 0};       // model-space forward and the sideways (T-pose arm) axis
  int nLegs = 0, nArms = 0;
};
static RagRig gRig;
static void ragBuild() {
  Model& m = gModel;
  int nb = (int)m.nb;
  std::vector<float> ws(nb, 0);
  std::vector<V3> cs(nb, V3{0, 0, 0});
  std::vector<float> shared((size_t)nb * nb, 0);
  std::vector<V3> sj((size_t)nb * nb, V3{0, 0, 0});
  // with a named skeleton (v3) the bodies are given: every skin bone counts as its body's lead bone (twist bones,
  // fingers and the hand all pool into the forearm, and so on)
  bool named = m.body.size() == (size_t)nb;
  auto B = [&](int b) { return named ? (int)m.body[b] : b; };
  for (uint32_t i = 0; i < m.nv; i++) {
    V3 p = {m.pos[i * 3], m.pos[i * 3 + 1], m.pos[i * 3 + 2]};
    for (int k = 0; k < 4; k++) {
      float w = m.w[i * 4 + k];
      if (w <= 0) continue;
      int b = B(m.bi[i * 4 + k]);
      ws[b] += w; cs[b] = cs[b] + p * w;
      for (int l = k + 1; l < 4; l++) {
        float w2 = m.w[i * 4 + l];
        int c = B(m.bi[i * 4 + l]);
        if (w2 <= 0.05f || w <= 0.05f || c == b) continue;
        float s = minf(w, w2);
        int a0 = b < c ? b : c, a1 = b < c ? c : b;
        shared[(size_t)a0 * nb + a1] += s; sj[(size_t)a0 * nb + a1] = sj[(size_t)a0 * nb + a1] + p * s;
      }
    }
  }
  RagRig& r = gRig;
  r = RagRig();
  r.active.assign(nb, -1); r.owner.assign(nb, -1); r.pts.assign(nb, {});
  float total = 0;
  for (float w : ws) total += w;
  float minW = maxf(8.0f, total * 0.006f);
  // hands and feet are locked (goochie): they never get a body of their own, so they ride rigidly on the forearm /
  // shin like the fingers and toes do. Found by where they sit in the T-pose bind: feet are the bones centred in
  // the bottom tenth of the model, hands the ones out past 78% of the arm span.
  std::vector<bool> locked(nb, false);
  V3 lo = {1e9f, 1e9f, 1e9f}, hi = {-1e9f, -1e9f, -1e9f};
  for (uint32_t i = 0; i < m.nv; i++) {
    V3 p = {m.pos[i * 3], m.pos[i * 3 + 1], m.pos[i * 3 + 2]};
    lo = {minf(lo.x, p.x), minf(lo.y, p.y), minf(lo.z, p.z)}; hi = {maxf(hi.x, p.x), maxf(hi.y, p.y), maxf(hi.z, p.z)};
  }
  bool sx = (hi.x - lo.x) > (hi.y - lo.y);
  float mid = sx ? 0.5f * (lo.x + hi.x) : 0.5f * (lo.y + hi.y), half = sx ? 0.5f * (hi.x - lo.x) : 0.5f * (hi.y - lo.y);
  float H = hi.z - lo.z;
  if (!named) {  // (a named skeleton already rides the hands on the forearms and the feet on the shins)
    for (int b = 0; b < nb; b++) {
      if (ws[b] <= 0) continue;
      V3 c = cs[b] * (1.0f / ws[b]);
      float side = fabsf((sx ? c.x : c.y) - mid);
      if (c.z - lo.z < 0.1f * H || side > 0.78f * half) locked[b] = true;
    }
  }
  for (int b = 0; b < nb; b++)
    if (ws[b] >= minW && !locked[b]) { r.active[b] = r.nCentres++; r.owner[b] = b; r.bindPt.push_back(cs[b] * (1.0f / ws[b])); r.pts[b].push_back(r.active[b]); }
  if (!r.nCentres) return;
  // the skeleton: bones sharing skin with several others would get a joint with each (a web: a thigh tied to the
  // spine as well as the hips), so only a tree is kept: the maximum spanning tree of how much skin each pair
  // shares, grown from the heaviest bone (Prim). A joint particle sits only on each tree edge.
  std::vector<int> par(nb, -2);  // -2 not in the tree, -1 root
  if (named) {  // the skeleton's own hierarchy
    for (int b = 0; b < nb; b++) {
      if (r.active[b] < 0) continue;
      int q = m.bodyPar[b];
      par[b] = (q < nb && r.active[q] >= 0) ? q : -1;
    }
  } else {
    int root = -1;
    for (int b = 0; b < nb; b++) if (r.active[b] >= 0 && (root < 0 || ws[b] > ws[root])) root = b;
    par[root] = -1;
    for (;;) {
      float best = 0; int ba = -1, bb = -1;
      for (int a = 0; a < nb; a++) {
        if (par[a] == -2 || r.active[a] < 0) continue;
        for (int b = 0; b < nb; b++) {
          if (par[b] != -2 || r.active[b] < 0) continue;
          float s = shared[(size_t)(a < b ? a : b) * nb + (a < b ? b : a)];
          if (s > best) { best = s; ba = a; bb = b; }
        }
      }
      if (bb < 0 || best < 2.0f) break;
      par[bb] = ba;
    }
  }
  for (int a = 0; a < nb; a++)
    for (int b = a + 1; b < nb; b++) {
      float s = shared[(size_t)a * nb + b];
      if (s < 2.0f || r.active[a] < 0 || r.active[b] < 0) continue;
      if (par[a] != b && par[b] != a) continue;  // not a skeleton edge
      int pi = (int)r.bindPt.size();
      r.bindPt.push_back(sj[(size_t)a * nb + b] * (1.0f / s));
      r.jointBones.push_back({a, b});
      r.pts[a].push_back(pi); r.pts[b].push_back(pi);
    }
  // named: every bone follows its body's lead
  if (named)
    for (int b = 0; b < nb; b++) if (r.owner[b] < 0 && r.active[B(b)] >= 0) r.owner[b] = B(b);
  // inactive bones follow the neighbour they blend with most (spreading outward until every bone has one)
  for (int pass = 0; pass < nb; pass++) {
    bool changed = false;
    for (int b = 0; b < nb; b++) {
      if (r.owner[b] >= 0) continue;
      float best = 0; int bo = -1;
      for (int c = 0; c < nb; c++) {
        if (c == b || r.owner[c] < 0) continue;
        float s = shared[(size_t)(b < c ? b : c) * nb + (b < c ? c : b)];
        if (s > best) { best = s; bo = r.owner[c]; }
      }
      if (bo >= 0) { r.owner[b] = bo; changed = true; }
    }
    if (!changed) break;
  }
  if (named)
    for (int b = 0; b < nb; b++) if (r.owner[b] < 0 && r.owner[B(b)] >= 0) r.owner[b] = r.owner[B(b)];
  int heavy = 0;
  for (int b = 0; b < nb; b++) if (ws[b] > ws[heavy]) heavy = b;
  for (int b = 0; b < nb; b++) if (r.owner[b] < 0) r.owner[b] = heavy;
  // ---- limbs, head and torso, read off the joint graph ----
  // axes: sideways = the T-pose arm span; forward = the way the feet point (the sole reaches further forward of
  // the ankle than behind it)
  {
    V3 Sx = sx ? V3{1, 0, 0} : V3{0, 1, 0}, Fx = sx ? V3{0, 1, 0} : V3{1, 0, 0};
    float footF = 0, ankF = 0; int nf = 0, na = 0;
    for (uint32_t i = 0; i < m.nv; i++) {
      V3 p = {m.pos[i * 3], m.pos[i * 3 + 1], m.pos[i * 3 + 2]};
      float z = p.z - lo.z;
      if (z < 0.06f * H) { footF += dot(p, Fx); nf++; }
      else if (z < 0.11f * H) { ankF += dot(p, Fx); na++; }
    }
    r.S = Sx;
    r.F = (nf && na && footF / nf < ankF / na) ? Fx * -1.0f : Fx;
  }
  const V3 Z = {0, 0, 1};
  std::vector<std::vector<std::pair<int, int>>> adj(nb);  // bone -> (joint particle, other bone)
  for (size_t j = 0; j < r.jointBones.size(); j++) {
    int a = r.jointBones[j].first, b = r.jointBones[j].second, pi = r.nCentres + (int)j;
    adj[a].push_back({pi, b}); adj[b].push_back({pi, a});
  }
  auto cen = [&](int b) { return r.bindPt[r.active[b]]; };
  auto sideOf = [&](V3 p) { return dot(p, r.S) - mid; };
  int headB = -1;
  for (int b = 0; b < nb; b++) {
    if (r.active[b] < 0 || adj[b].size() != 1) continue;
    V3 c = cen(b);
    if (c.z - lo.z > 0.75f * H && fabsf(sideOf(c)) < 0.3f * half && (headB < 0 || c.z > cen(headB).z)) headB = b;
  }
  std::vector<bool> inLimb(nb, false);
  int jointCount = (int)r.jointBones.size();
  auto addAxis = [&](int b, V3 axis) {
    int pi = (int)r.bindPt.size();
    r.bindPt.push_back(cen(b) + axis * (0.05f * H));
    r.extraBone.push_back(b);
    r.pts[b].push_back(pi);
    return pi;
  };
  for (int L = 0; L < nb; L++) {
    if (L == headB || r.active[L] < 0 || adj[L].size() != 1) continue;
    int U = adj[L][0].second, p1 = adj[L][0].first;
    if (adj[U].size() != 2) continue;
    int p0 = adj[U][0].second == L ? adj[U][1].first : adj[U][0].first;
    V3 cl = cen(L), cu = cen(U);
    bool leg = cl.z - lo.z < 0.45f * H;
    if (!leg && fabsf(sideOf(cl)) < 0.35f * half) continue;  // not an arm (a weapon or hair bone)
    RagRig::Limb lb;
    lb.p0 = p0; lb.p1 = p1; lb.uc = r.active[U]; lb.lc = r.active[L]; lb.leg = leg;
    lb.outSide = sideOf(cl) >= 0 ? 1.0f : -1.0f;
    // hinge axes: knees turn about the sideways axis, elbows (T-pose arms) about the vertical
    V3 ax = leg ? r.S : Z;
    lb.ua = addAxis(U, ax); lb.la = addAxis(L, ax);
    // the bend direction: knees fold the shin backward, elbows bring the forearm forward
    V3 u = norm(r.bindPt[p1] - r.bindPt[p0]);
    V3 want = leg ? r.F * -1.0f : r.F;
    lb.sgn = dot(cross(u, want), ax) >= 0 ? 1.0f : -1.0f;
    for (int q : r.pts[U]) if (q != p0) lb.up.push_back(q);
    for (int q : r.pts[L]) if (q != p1) { lb.lo.push_back(q); lb.up.push_back(q); }
    inLimb[U] = inLimb[L] = true;
    r.limbs.push_back(lb);
    if (leg) r.nLegs++; else r.nArms++;
  }
  if (headB >= 0) {
    r.neck = adj[headB][0].first;
    for (int q : r.pts[headB]) if (q != r.neck) r.head.push_back(q);
  }
  for (int b = 0; b < nb; b++) if (r.active[b] >= 0 && !inLimb[b] && b != headB) r.torso.push_back(r.active[b]);
  for (int j = 0; j < jointCount; j++) {
    int a = r.jointBones[j].first, b = r.jointBones[j].second;
    if (!inLimb[a] && !inLimb[b] && a != headB && b != headB) r.torso.push_back(r.nCentres + j);
  }
  for (int b = 0; b < nb; b++)
    for (size_t i = 0; i < r.pts[b].size(); i++)
      for (size_t j = i + 1; j < r.pts[b].size(); j++) r.cons.push_back({r.pts[b][i], r.pts[b][j]});
}

// One body's ragdoll state (kept by the caller while the player is dead).
// how hard a body is thrown on death: the velocity it had and the topple kick, x this (goochie: 4x)
static const float RAG_THROW = 4;
struct Ragdoll {
  bool fresh = true;           // set on death: start from the current pose
  float dt = 0;                // seconds since the last draw
  float acc = 0;               // time not yet simulated
  V3 v0 = {0, 0, 0};           // model-space velocity at death (already x RAG_THROW)
  std::vector<V3> x, xp;       // particles (model space)
  std::vector<float> rest;     // per constraint
  std::vector<float> bend;     // per joint: closest the two bone centres may get
  std::vector<float> M0;       // the skin matrices frozen at death (no animation after it)
};
static int gRagPull = 0;      // F1 CHARACTER: RAGDOLL STIFFNESS, how hard the body holds the pose it died in (0 = limp)

// rotation part of a 3x3 (row-major) via quaternion iteration (Mueller et al., "A Robust Method to Extract the
// Rotational Part of Deformations"), warm-started from identity
static void ragRotation(const float A[9], float R[9]) {
  float q[4] = {1, 0, 0, 0};  // w x y z
  for (int it = 0; it < 16; it++) {
    float w = q[0], x = q[1], y = q[2], z = q[3];
    float M[9] = {1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y),
                  2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x),
                  2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y)};
    V3 om = {0, 0, 0}; float den = 0;
    for (int c = 0; c < 3; c++) {
      V3 rc = {M[c], M[3 + c], M[6 + c]}, ac = {A[c], A[3 + c], A[6 + c]};
      om = om + cross(rc, ac); den += dot(rc, ac);
    }
    om = om * (1.0f / (fabsf(den) + 1e-9f));
    float ang = len(om);
    if (ang < 1e-6f) break;
    V3 ax = om * (1.0f / ang);
    float h = ang * 0.5f, s = sinf(h);
    float d[4] = {cosf(h), ax.x * s, ax.y * s, ax.z * s};
    float n[4] = {d[0] * q[0] - d[1] * q[1] - d[2] * q[2] - d[3] * q[3], d[0] * q[1] + d[1] * q[0] + d[2] * q[3] - d[3] * q[2],
                  d[0] * q[2] - d[1] * q[3] + d[2] * q[0] + d[3] * q[1], d[0] * q[3] + d[1] * q[2] - d[2] * q[1] + d[3] * q[0]};
    float l = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2] + n[3] * n[3]);
    for (int k = 0; k < 4; k++) q[k] = n[k] / l;
  }
  float w = q[0], x = q[1], y = q[2], z = q[3];
  float M[9] = {1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y),
                2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x),
                2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y)};
  memcpy(R, M, sizeof M);
}

// ---- joint limits ----
// p turned about the unit axis k through c by angle a (Rodrigues)
static V3 ragRot(V3 p, V3 c, V3 k, float a) {
  V3 v = p - c;
  float cs = cosf(a), sn = sinf(a);
  return c + v * cs + cross(k, v) * sn + k * (dot(k, v) * (1 - cs));
}
static void ragTurn(std::vector<V3>& x, const std::vector<int>& idx, V3 c, V3 k, float a) {
  for (int i : idx) x[i] = ragRot(x[i], c, k, a);
}
// the smallest turn taking unit u onto unit v, applied to idx about c (amount 0..1 of it)
static void ragAlign(std::vector<V3>& x, const std::vector<int>& idx, V3 c, V3 u, V3 v, float amount) {
  V3 k = cross(u, v);
  float s = len(k);
  if (s < 1e-5f) return;
  ragTurn(x, idx, c, k * (1 / s), atan2f(s, dot(u, v)) * amount);
}
// keep unit d within half-angle maxA of unit axis c: returns the turn (axis, angle) needed, angle 0 when inside
static float ragCone(V3 d, V3 c, float maxA, V3& k) {
  float a = acosf(clampf(dot(d, c), -1, 1));
  if (a <= maxA) return 0;
  V3 kk = cross(d, c);
  float s = len(kk);
  if (s < 1e-5f) { kk = fabsf(c.z) < 0.9f ? cross(c, V3{0, 0, 1}) : cross(c, V3{1, 0, 0}); s = len(kk); }
  k = kk * (1 / s);
  return a - maxA;
}
// The limits, on the simulated particles x (fr = the torso's turn from its death pose: R * forward / side / up):
//  - knees and elbows are one-way hinges: the lower bone stays in the hinge plane, its twist locked to the upper
//    bone's, bending only the natural way, from straight (a hair past) to 150 degrees
//  - hips: the thigh stays in a cone pointing down and a bit forward (no kicking up behind or through the belly)
//  - shoulders: the upper arm can't swing in through the chest
//  - thigh / upper-arm twist about their own length is limited against the torso
//  - the head stays within 50 degrees of the torso's up
static void ragLimits(const RagRig& g, std::vector<V3>& x, V3 Fn, V3 Sn, V3 Un) {
  const float D = 3.14159265f / 180;
  for (const auto& lb : g.limbs) {
    V3 P0 = x[lb.p0], P1 = x[lb.p1];
    V3 u = P1 - P0;
    if (len(u) < 1e-4f) continue;
    u = norm(u);
    // hip / shoulder cone
    V3 cax = lb.leg ? norm(Un * -1.0f + Fn * 0.45f) : norm(Sn * lb.outSide + Fn * 0.4f);
    float maxA = lb.leg ? 85 * D : 115 * D;
    V3 k;
    float a = ragCone(u, cax, maxA, k);
    if (a > 0) { ragTurn(x, lb.up, P0, k, a); P1 = x[lb.p1]; u = norm(P1 - P0); }
    // upper-bone twist about its length, against the torso (knees face forward-ish, elbows anywhere but in)
    {
      V3 ua = x[lb.ua] - x[lb.uc];
      ua = ua - u * dot(ua, u);
      V3 ref = lb.leg ? Sn : Un;
      ref = ref - u * dot(ref, u);
      if (len(ua) > 1e-4f && len(ref) > 0.3f) {
        ua = norm(ua); ref = norm(ref);
        float tw = atan2f(dot(cross(ua, ref), u), dot(ua, ref));
        float lim = (lb.leg ? 35 : 90) * D;
        if (tw > lim) ragTurn(x, lb.up, P0, u, tw - lim);
        else if (tw < -lim) ragTurn(x, lb.up, P0, u, tw + lim);
      }
    }
    // the hinge: axis = the upper bone's axis particle direction, made square to the upper bone
    P1 = x[lb.p1];
    u = norm(P1 - x[lb.p0]);
    V3 ax = x[lb.ua] - x[lb.uc];
    ax = ax - u * dot(ax, u);
    if (len(ax) < 1e-4f) continue;
    ax = norm(ax);
    V3 v = x[lb.lc] - P1;
    if (len(v) < 1e-4f) continue;
    v = norm(v);
    // signed bend about the axis (positive = the natural way), clamped
    V3 vp = v - ax * dot(v, ax);
    if (len(vp) < 1e-4f) vp = u;
    vp = norm(vp);
    float th = atan2f(dot(cross(u, vp), ax), dot(u, vp)) * lb.sgn;
    float thC = clampf(th, -3 * D, 150 * D);
    // where the lower bone should point: u turned about the axis by the clamped bend, in the hinge plane
    V3 want = ragRot(P1 + u, P1, ax, thC * lb.sgn) - P1;
    ragAlign(x, lb.lo, P1, v, norm(want), 1.0f);
    // its twist: the lower axis particle lined up with the hinge axis
    V3 w = norm(want);
    V3 la = x[lb.la] - x[lb.lc];
    la = la - w * dot(la, w);
    if (len(la) > 1e-4f) {
      la = norm(la);
      V3 axw = ax - w * dot(ax, w);
      if (len(axw) > 1e-4f) {
        axw = norm(axw);
        float tw = atan2f(dot(cross(la, axw), w), dot(la, axw));
        ragTurn(x, lb.lo, P1, w, tw);
      }
    }
  }
  // the neck
  if (g.neck >= 0 && !g.head.empty()) {
    V3 hc = {0, 0, 0};
    for (int i : g.head) hc = hc + x[i];
    hc = hc * (1.0f / g.head.size());
    V3 d = hc - x[g.neck];
    if (len(d) > 1e-4f) {
      V3 k;
      float a = ragCone(norm(d), Un, 50 * D, k);
      if (a > 0) ragTurn(x, g.head, x[g.neck], k, a);
    }
  }
}

// the heels, for the foot trails: per foot, the bind-pose vertices of the back quarter of the sole region. Their
// skinned average (drawModel -> gHeel) sits inside the heel. Read off the mesh: the sideways axis is the one the
// T-pose arms span widest, each foot is the low vertices on one side, and the heel is the end of the foot nearer
// the ankle (the toes stick out away from it).
static std::vector<uint32_t> gHeelV[2];
static V3 gHeel[2];
static bool gHeelOK = false;
static void heelFind() {
  Model& m = gModel;
  gHeelV[0].clear(); gHeelV[1].clear(); gHeelOK = false;
  if (!m.nv) return;
  auto P = [&](uint32_t i) { return V3{m.pos[i * 3], m.pos[i * 3 + 1], m.pos[i * 3 + 2]}; };
  V3 lo = P(0), hi = P(0);
  for (uint32_t i = 1; i < m.nv; i++) { V3 p = P(i); lo = {minf(lo.x, p.x), minf(lo.y, p.y), minf(lo.z, p.z)}; hi = {maxf(hi.x, p.x), maxf(hi.y, p.y), maxf(hi.z, p.z)}; }
  float H = hi.z - lo.z;
  if (H <= 0) return;
  int side = (hi.x - lo.x) > (hi.y - lo.y) ? 0 : 1, fwd = 1 - side;
  auto C = [](V3 p, int a) { return a == 0 ? p.x : p.y; };
  float mid = 0.5f * (C(lo, side) + C(hi, side));
  for (int f = 0; f < 2; f++) {
    std::vector<uint32_t> foot;
    V3 ank = {0, 0, 0}; int na = 0;
    for (uint32_t i = 0; i < m.nv; i++) {
      V3 p = P(i);
      if ((C(p, side) > mid) != (f == 1)) continue;
      float z = p.z - lo.z;
      if (z < 0.06f * H) foot.push_back(i);
      else if (z < 0.11f * H) { ank = ank + p; na++; }
    }
    if (foot.empty() || !na) return;
    ank = ank * (1.0f / na);
    float f0 = 1e9f, f1 = -1e9f;
    for (uint32_t i : foot) { float c = C(P(i), fwd); f0 = minf(f0, c); f1 = maxf(f1, c); }
    // the heel end: whichever end of the foot the ankle is closer to
    bool heelLow = fabsf(C(ank, fwd) - f0) < fabsf(C(ank, fwd) - f1);
    float L = f1 - f0;
    for (uint32_t i : foot) {
      V3 p = P(i);
      float c = C(p, fwd);
      bool back = heelLow ? c < f0 + 0.3f * L : c > f1 - 0.3f * L;
      if (back && p.z - lo.z < 0.045f * H) gHeelV[f].push_back(i);
    }
    if (gHeelV[f].empty()) return;
  }
  gHeelOK = true;
}
static void modelInit() {
  const uint8_t* d; size_t n;
  if (!loadResource(101, d, n) || n < 28 || memcmp(d, "DMDL", 4)) return;
  Model& m = gModel;
  uint32_t hdr[5]; memcpy(hdr, d + 4, 20);
  if (hdr[0] != 2 && hdr[0] != 3) return;
  m.nv = hdr[1]; m.ni = hdr[2]; m.nb = hdr[3];
  uint32_t nclips = hdr[4];
  size_t need = 28 + (size_t)m.nv * 52 + (size_t)m.ni * 4;
  if (n < need || !nclips || !m.nb) return;
  const uint8_t* p = d + 28;
  const uint8_t* end = d + n;
  m.pos.resize(m.nv * 3); m.nrm.resize(m.nv * 3); m.uv.resize(m.nv * 2); m.w.resize(m.nv * 4); m.bi.resize(m.nv * 4);
  for (uint32_t i = 0; i < m.nv; i++) {
    float f[8]; memcpy(f, p, 32); p += 32;
    memcpy(&m.pos[i * 3], f, 12); memcpy(&m.nrm[i * 3], f + 3, 12); memcpy(&m.uv[i * 2], f + 6, 8);
    memcpy(&m.bi[i * 4], p, 4); p += 4;
    memcpy(&m.w[i * 4], p, 16); p += 16;
    for (int k = 0; k < 4; k++) if (m.bi[i * 4 + k] >= m.nb) { m.bi[i * 4 + k] = 0; m.w[i * 4 + k] = 0; }
  }
  m.idx.resize(m.ni); memcpy(m.idx.data(), p, m.ni * 4); p += m.ni * 4;
  for (auto& x : m.idx) if (x >= m.nv) x = 0;
  for (uint32_t c = 0; c < nclips; c++) {
    if (end - p < 28) return;
    Clip cl;
    memcpy(cl.name, p, 16); cl.name[15] = 0; p += 16;
    uint32_t lp; memcpy(&cl.nf, p, 4); memcpy(&cl.fps, p + 4, 4); memcpy(&lp, p + 8, 4); p += 12;
    cl.loop = lp != 0;
    size_t bytes = (size_t)cl.nf * m.nb * 48 + (size_t)cl.nf * 48;
    if (!cl.nf || (size_t)(end - p) < bytes) return;
    cl.mats.resize((size_t)cl.nf * m.nb * 12); memcpy(cl.mats.data(), p, cl.mats.size() * 4); p += cl.mats.size() * 4;
    cl.hands.resize((size_t)cl.nf * 12); memcpy(cl.hands.data(), p, cl.hands.size() * 4); p += cl.hands.size() * 4;
    m.clips.push_back(std::move(cl));
  }
  // v3 (the UE5 skeleton): which ragdoll body each skin bone belongs to, by its lead bone
  m.body.clear(); m.bodyPar.clear();
  if (hdr[0] == 3 && end - p >= 4 + 2 * (ptrdiff_t)m.nb && !memcmp(p, "BODY", 4)) {
    m.body.assign(p + 4, p + 4 + m.nb);
    m.bodyPar.assign(p + 4 + m.nb, p + 4 + 2 * m.nb);
    for (auto& b : m.body) if (b >= m.nb) b = 0;
  }
  for (int a = 0; a < AN_N; a++) {
    gClipOf[a] = -1;
    for (size_t c = 0; c < m.clips.size(); c++) if (!strcmp(m.clips[c].name, AN_NAME[a])) gClipOf[a] = (int)c;
  }
  if (gClipOf[AN_IDLE] < 0) gClipOf[AN_IDLE] = 0;
  m.sp.resize(m.nv); m.sn.resize(m.nv);
  // texture with a box-filtered mip chain
  uint32_t w, h; std::vector<uint8_t> px;
  if (!loadResource(102, d, n) || !decodeImage(d, n, w, h, px)) return;
  std::vector<std::vector<uint8_t>> levels;
  levels.push_back(px);
  uint32_t w0 = w, h0 = h;
  while (w > 1 || h > 1) {
    uint32_t nw = w > 1 ? w / 2 : 1, nh = h > 1 ? h / 2 : 1;
    const std::vector<uint8_t>& s = levels.back();
    std::vector<uint8_t> o((size_t)nw * nh * 4);
    for (uint32_t y = 0; y < nh; y++)
      for (uint32_t x = 0; x < nw; x++)
        for (int c = 0; c < 4; c++) {
          uint32_t x0 = x * 2 < w ? x * 2 : w - 1, x1 = x * 2 + 1 < w ? x * 2 + 1 : w - 1;
          uint32_t y0 = y * 2 < h ? y * 2 : h - 1, y1 = y * 2 + 1 < h ? y * 2 + 1 : h - 1;
          int sum = s[(y0 * w + x0) * 4 + c] + s[(y0 * w + x1) * 4 + c] + s[(y1 * w + x0) * 4 + c] + s[(y1 * w + x1) * 4 + c];
          o[(y * nw + x) * 4 + c] = (uint8_t)((sum + 2) / 4);
        }
    levels.push_back(o);
    w = nw; h = nh;
  }
  // matcaps ride along as layers 1 (enemy, red) and 2 (friendly, orange) of the skin texture array, resampled to
  // the diffuse map's size. Without an orange matcap of its own the red one is recoloured: green pulled halfway
  // up toward red turns its reds into oranges.
  std::vector<uint8_t> mcF, mcE;
  uint32_t mw = 0, mh = 0, ew = 0, eh = 0;
  std::vector<uint8_t> raw;
  if (loadResource(105, d, n) && decodeImage(d, n, mw, mh, raw)) mcF = resampleRGBA(raw, mw, mh, w0, h0);
  if (loadResource(106, d, n) && decodeImage(d, n, ew, eh, raw)) mcE = resampleRGBA(raw, ew, eh, w0, h0);
  if (mcE.empty()) mcE.assign((size_t)w0 * h0 * 4, 128);
  if (mcF.empty()) {
    std::vector<uint8_t> red;
    if (loadResource(108, d, n) && decodeImage(d, n, ew, eh, raw)) red = resampleRGBA(raw, ew, eh, w0, h0);
    if (red.empty()) red = mcE;
    mcF = red;
    for (size_t i = 0; i < mcF.size(); i += 4) {
      int r = red[i], g = red[i + 1];
      if (r > g) mcF[i + 1] = (uint8_t)(g + (r - g) * 50 / 100);
    }
  }
  // mips for the two matcap layers, then interleave per level: diffuse, enemy, friendly
  auto mipChain = [](std::vector<uint8_t> px, uint32_t w, uint32_t h) {
    std::vector<std::vector<uint8_t>> out; out.push_back(px);
    while (w > 1 || h > 1) {
      uint32_t nw = w > 1 ? w / 2 : 1, nh = h > 1 ? h / 2 : 1;
      const std::vector<uint8_t>& s = out.back();
      std::vector<uint8_t> o((size_t)nw * nh * 4);
      for (uint32_t y = 0; y < nh; y++)
        for (uint32_t x = 0; x < nw; x++)
          for (int c = 0; c < 4; c++) {
            uint32_t x0 = x * 2 < w ? x * 2 : w - 1, x1 = x * 2 + 1 < w ? x * 2 + 1 : w - 1;
            uint32_t y0 = y * 2 < h ? y * 2 : h - 1, y1 = y * 2 + 1 < h ? y * 2 + 1 : h - 1;
            int sum = s[(y0 * w + x0) * 4 + c] + s[(y0 * w + x1) * 4 + c] + s[(y1 * w + x0) * 4 + c] + s[(y1 * w + x1) * 4 + c];
            o[(y * nw + x) * 4 + c] = (uint8_t)((sum + 2) / 4);
          }
      out.push_back(o);
      w = nw; h = nh;
    }
    return out;
  };
  auto le = mipChain(mcE, w0, h0), lf = mipChain(mcF, w0, h0);
  for (size_t i = 0; i < levels.size(); i++) {
    levels[i].insert(levels[i].end(), le[i].begin(), le[i].end());
    levels[i].insert(levels[i].end(), lf[i].begin(), lf[i].end());
  }
  rendererSkinTexture(w0, h0, 3, levels);
  m.ok = true;
  ragBuild();
  heelFind();
}

// A pose: per-clip time (seconds) and blend weight. Looping clips wrap (their last frame repeats the first),
// one-shot clips hold their last frame.
struct Pose { float t[AN_N]; float w[AN_N]; };

// add weight * (clip c's bone matrices at time t) into M (nb*12) and H (hand, 12)
static void accumClip(int c, float t, float wt, float* M, float* H) {
  const Model& m = gModel;
  const Clip& cl = m.clips[c];
  float fr = t * cl.fps, k;
  uint32_t f0, f1;
  if (cl.nf < 2) { f0 = f1 = 0; k = 0; }
  else if (cl.loop) {
    float len = (float)(cl.nf - 1);
    fr = fmodf(fr, len);
    if (fr < 0) fr += len;
    f0 = (uint32_t)fr; if (f0 >= cl.nf - 1) f0 = cl.nf - 2;
    f1 = f0 + 1; k = fr - f0;
  } else {
    fr = fr < 0 ? 0 : (fr > cl.nf - 1 ? (float)(cl.nf - 1) : fr);
    f0 = (uint32_t)fr; if (f0 >= cl.nf - 1) f0 = cl.nf - 2;
    f1 = f0 + 1; k = fr - f0;
  }
  float wa = wt * (1 - k), wb = wt * k;
  const float* a = &cl.mats[(size_t)f0 * m.nb * 12];
  const float* b = &cl.mats[(size_t)f1 * m.nb * 12];
  for (uint32_t i = 0; i < m.nb * 12; i++) M[i] += wa * a[i] + wb * b[i];
  for (int i = 0; i < 12; i++) H[i] += wa * cl.hands[f0 * 12 + i] + wb * cl.hands[f1 * 12 + i];
}

// skin the model for one player and append it to gSk. feet = floor point under the player, yaw = facing.
// tint/rim: rim glow colour and strength. squash scales height (crouching). Returns the right hand position.
// matcap = 0: diffuse + rim; 1 = enemy matcap (red), 2 = friendly matcap (orange).
static V3 gMdlOff = {-2, -4, 0};
static float gMdlW = 1.25f, gMdlH = 1.0f;
// world collision for ragdoll particles (set by game.h, which has the map): segment a->b, returns the stop point
static bool (*gRagCollide)(V3 a, V3 b, V3& hit, V3& n) = nullptr;static V3 drawModel(V3 feet, float yaw, const Pose& ps, const float* tint, float rim, float squash, int matcap = 0, Ragdoll* rd = nullptr) {
  Model& m = gModel;
  static std::vector<float> M;
  M.assign(m.nb * 12, 0.0f);
  float H[12] = {};
  float tw = 0;
  for (int a = 0; a < AN_N; a++) if (gClipOf[a] >= 0 && ps.w[a] > 0.001f) tw += ps.w[a];
  if (rd && !rd->fresh && rd->M0.size() == M.size()) {
    // a ragdoll: the pose is frozen the instant it died; no clip touches it after that (fingers, hands and the
    // bones' shapes would otherwise keep animating under the physics)
    M = rd->M0;
  } else {
    if (tw <= 0) accumClip(gClipOf[AN_IDLE], ps.t[AN_IDLE], 1, M.data(), H);
    else
      for (int a = 0; a < AN_N; a++)
        if (gClipOf[a] >= 0 && ps.w[a] > 0.001f) accumClip(gClipOf[a], ps.t[a], ps.w[a] / tw, M.data(), H);
    if (rd) rd->M0 = M;
  }
  float cy = cosf(yaw), sy = sinf(yaw);
  // F1 debug CHARACTER knobs: width (both horizontal axes, 125% by default) and height scale, then an offset in the
  // model's frame (forward, right, up). Visual only. Normals get the inverse scale.
  const float WIDE = gMdlW, TALL = gMdlH;
  auto place = [&](float x, float y, float z) {
    x = x * WIDE + gMdlOff.x; y = y * WIDE - gMdlOff.y; z = z * TALL + gMdlOff.z;
    return V3{feet.x + cy * x - sy * y, feet.y + sy * x + cy * y, feet.z + z * squash};
  };
  auto placeV = [&](V3 p) { return place(p.x, p.y, p.z); };
  auto unplace = [&](V3 w) {
    float dx = w.x - feet.x, dy = w.y - feet.y;
    float x = cy * dx + sy * dy, y = -sy * dx + cy * dy, z = (w.z - feet.z) / squash;
    return V3{(x - gMdlOff.x) / WIDE, (y + gMdlOff.y) / WIDE, (z - gMdlOff.z) / TALL};
  };
  // ---- ragdoll: simulate the rig's particles, then refit every bone ----
  // The simulation runs in the DRAWN shape's space (the model scaled by WIDE / WIDE / TALL, before the yaw and the
  // offset), so the body keeps its real proportions whichever way it lies: simulating in raw model space and
  // scaling afterwards stretched every limb that ended up horizontal. Each bone's fitted rotation is then carried
  // back into model space (M' = S^-1 (R S M + dc - R qc)), and the normals get their own matrix (R S^-1 M).
  static std::vector<float> NM;  // per bone: normal matrix while a ragdoll
  bool ragOn = rd && gRig.nCentres;
  const float SC[3] = {WIDE, WIDE, TALL};
  if (ragOn) {
    const RagRig& g = gRig;
    size_t np = g.bindPt.size();
    auto xf = [&](int b, V3 p) {
      const float* a = &M[(size_t)b * 12];
      return V3{a[0] * p.x + a[1] * p.y + a[2] * p.z + a[3], a[4] * p.x + a[5] * p.y + a[6] * p.z + a[7], a[8] * p.x + a[9] * p.y + a[10] * p.z + a[11]};
    };
    auto toS = [&](V3 p) { return V3{p.x * WIDE, p.y * WIDE, p.z * TALL}; };
    // scaled space <-> world (a ragdoll is never squashed)
    auto placeS = [&](V3 p) {
      float x = p.x + gMdlOff.x, y = p.y - gMdlOff.y, z = p.z + gMdlOff.z;
      return V3{feet.x + cy * x - sy * y, feet.y + sy * x + cy * y, feet.z + z};
    };
    auto unplaceS = [&](V3 w) {
      float dx = w.x - feet.x, dy = w.y - feet.y;
      return V3{cy * dx + sy * dy - gMdlOff.x, -sy * dx + cy * dy + gMdlOff.y, w.z - feet.z - gMdlOff.z};
    };
    static std::vector<V3> an, dp;
    an.resize(np); dp.resize(np);
    for (uint32_t b = 0; b < m.nb; b++) if (g.active[b] >= 0) an[g.active[b]] = toS(xf((int)b, g.bindPt[g.active[b]]));
    for (size_t j = 0; j < g.jointBones.size(); j++) {
      size_t pi = g.nCentres + j;
      an[pi] = toS((xf(g.jointBones[j].first, g.bindPt[pi]) + xf(g.jointBones[j].second, g.bindPt[pi])) * 0.5f);
    }
    for (size_t e = 0; e < g.extraBone.size(); e++) {
      size_t pi = g.nCentres + g.jointBones.size() + e;
      an[pi] = toS(xf(g.extraBone[e], g.bindPt[pi]));
    }
    if (rd->fresh || rd->x.size() != np) {
      rd->fresh = false;
      rd->x = an; rd->xp.resize(np);
      // topple: the higher a point, the harder it's thrown along the hit (backwards when there was no push); no
      // random per-point jiggle
      V3 hd = {rd->v0.x, rd->v0.y, 0};
      hd = len(hd) > 20 ? norm(hd) : V3{-1, 0, 0};
      for (size_t i = 0; i < np; i++) {
        float up = clampf(an[i].z / (56.0f * TALL), 0, 1.3f);
        V3 v = rd->v0 + hd * (170 * RAG_THROW * up);
        rd->xp[i] = an[i] - v * (1.0f / 240);
      }
      rd->acc = 0;
      rd->rest.resize(g.cons.size());
      for (size_t c = 0; c < g.cons.size(); c++) rd->rest[c] = len(an[g.cons[c].first] - an[g.cons[c].second]);
      // joint limits (cheap): the centres of two bones meeting at a joint may not come closer than 80% of how far
      // apart they were at death, so no limb folds flat onto its neighbour
      rd->bend.resize(g.jointBones.size());
      for (size_t j = 0; j < g.jointBones.size(); j++)
        rd->bend[j] = 0.8f * len(an[g.active[g.jointBones[j].first]] - an[g.active[g.jointBones[j].second]]);
    }
    std::vector<V3>& x = rd->x; std::vector<V3>& xp = rd->xp;
    // fixed 240 Hz steps (Verlet needs a steady step), as many as the frame time covers
    rd->acc = minf(rd->acc + clampf(rd->dt, 0, 0.05f), 0.05f);
    int SUB = 0;
    const float h = 1.0f / 240;
    while (rd->acc >= h) { rd->acc -= h; SUB++; }
    float pull = gRagPull / 100.0f * 0.1f;
    V3 nf = {cy, sy, 0}, nr = {-sy, cy, 0};  // world -> model rotation rows
    V3 meanA = {0, 0, 0};
    for (auto& p : an) meanA = meanA + p;
    meanA = meanA * (1.0f / np);
    // the torso's death-pose centre, for its frame each step
    V3 tA = {0, 0, 0};
    for (int i : g.torso) tA = tA + an[i];
    if (!g.torso.empty()) tA = tA * (1.0f / g.torso.size());
    for (int s = 0; s < SUB; s++) {
      for (size_t i = 0; i < np; i++) {
        V3 v = (x[i] - xp[i]) * 0.995f;
        xp[i] = x[i];
        x[i] = x[i] + v + V3{0, 0, -800 * h * h};
      }
      // the torso's frame now: its best-fit turn from the death pose applied to forward / side / up
      V3 Fn = g.F, Sn = g.S, Un = {0, 0, 1};
      if (g.torso.size() >= 3) {
        V3 tX = {0, 0, 0};
        for (int i : g.torso) tX = tX + x[i];
        tX = tX * (1.0f / g.torso.size());
        float A[9] = {}, R[9];
        for (int i : g.torso) {
          V3 q = an[i] - tA, d = x[i] - tX;
          float qq[3] = {q.x, q.y, q.z}, dd[3] = {d.x, d.y, d.z};
          for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) A[r * 3 + c] += dd[r] * qq[c];
        }
        ragRotation(A, R);
        auto mul = [&](V3 v) { return V3{R[0] * v.x + R[1] * v.y + R[2] * v.z, R[3] * v.x + R[4] * v.y + R[5] * v.z, R[6] * v.x + R[7] * v.y + R[8] * v.z}; };
        Fn = mul(Fn); Sn = mul(Sn); Un = mul(Un);
      }
      for (int it = 0; it < 10; it++) {
        if (it % 2 == 1) ragLimits(g, x, Fn, Sn, Un);
        for (size_t c = 0; c < g.cons.size(); c++) {
          V3& a = x[g.cons[c].first]; V3& b = x[g.cons[c].second];
          V3 d = b - a;
          float l = len(d);
          if (l < 1e-5f) continue;
          V3 corr = d * ((l - rd->rest[c]) / l * 0.5f);
          a = a + corr; b = b - corr;
        }
        for (size_t j = 0; j < g.jointBones.size(); j++) {
          V3& a = x[g.active[g.jointBones[j].first]]; V3& b = x[g.active[g.jointBones[j].second]];
          V3 d = b - a;
          float l = len(d);
          if (l < 1e-5f || l >= rd->bend[j]) continue;
          V3 corr = d * ((l - rd->bend[j]) / l * 0.5f);
          a = a + corr; b = b - corr;
        }
      }
      ragLimits(g, x, Fn, Sn, Un);  // the limits get the last word each step
      // muscle tone: a pull toward the shape it died in, turned to however the body lies now (best-fit rotation of
      // the whole pose), so it keeps limbs from folding but never holds the body up
      if (pull > 0) {
        V3 meanX = {0, 0, 0};
        for (auto& p : x) meanX = meanX + p;
        meanX = meanX * (1.0f / np);
        float A[9] = {}, Rg[9];
        for (size_t i = 0; i < np; i++) {
          V3 q = an[i] - meanA, d = x[i] - meanX;
          float qq[3] = {q.x, q.y, q.z}, dd[3] = {d.x, d.y, d.z};
          for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) A[r * 3 + c] += dd[r] * qq[c];
        }
        ragRotation(A, Rg);
        for (size_t i = 0; i < np; i++) {
          V3 q = an[i] - meanA;
          V3 t = meanX + V3{Rg[0] * q.x + Rg[1] * q.y + Rg[2] * q.z, Rg[3] * q.x + Rg[4] * q.y + Rg[5] * q.z, Rg[6] * q.x + Rg[7] * q.y + Rg[8] * q.z};
          x[i] = x[i] + (t - x[i]) * pull;
        }
      }
      if (gRagCollide)
        for (size_t i = 0; i < np; i++) {
          V3 hit, n;
          if (!gRagCollide(placeS(xp[i]), placeS(x[i]), hit, n)) continue;
          V3 moved = x[i] - xp[i];
          x[i] = unplaceS(hit + n * 0.25f);
          V3 nm = norm(V3{dot(nf, n), dot(nr, n), n.z});
          V3 vt = moved - nm * dot(moved, nm);
          xp[i] = x[i] - vt * 0.35f;  // friction: keep a little of the sliding
        }
    }
    for (size_t i = 0; i < np; i++) dp[i] = x[i];  // drawn: the simulation alone
    // the whole body's best-fit rotation: used for bones with too few points to say how they turned, and mixed a
    // little into every bone's fit so a limb's twist (which its points along one line can't tell) follows the body
    float Rb[9];
    {
      V3 qa = {0, 0, 0}, da = {0, 0, 0};
      for (size_t i = 0; i < np; i++) { qa = qa + an[i]; da = da + dp[i]; }
      qa = qa * (1.0f / np); da = da * (1.0f / np);
      float A[9] = {};
      for (size_t i = 0; i < np; i++) {
        V3 q = an[i] - qa, d = dp[i] - da;
        float qq[3] = {q.x, q.y, q.z}, dd[3] = {d.x, d.y, d.z};
        for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) A[r * 3 + c] += dd[r] * qq[c];
      }
      ragRotation(A, Rb);
    }
    // per active bone: best rotation taking its death-pose points onto the simulated ones
    static std::vector<float> G;  // per bone: 9 rotation + qc(3) + dc(3)
    G.assign((size_t)m.nb * 15, 0.0f);
    for (uint32_t b = 0; b < m.nb; b++) {
      if (g.active[b] < 0) continue;
      const std::vector<int>& P = g.pts[b];
      V3 qc = {0, 0, 0}, dc = {0, 0, 0};
      for (int i : P) { qc = qc + an[i]; dc = dc + dp[i]; }
      qc = qc * (1.0f / P.size()); dc = dc * (1.0f / P.size());
      float A[9] = {}, spread = 0;
      for (int i : P) {
        V3 q = an[i] - qc, d = dp[i] - dc;
        spread += dot(q, q);
        float qq[3] = {q.x, q.y, q.z}, dd[3] = {d.x, d.y, d.z};
        for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) A[r * 3 + c] += dd[r] * qq[c];
      }
      float* o = &G[(size_t)b * 15];
      if (P.size() < 2 || spread < 1e-3f) memcpy(o, Rb, sizeof Rb);
      else {
        for (int k = 0; k < 9; k++) A[k] += Rb[k] * spread * 0.1f;
        ragRotation(A, o);
      }
      o[9] = qc.x; o[10] = qc.y; o[11] = qc.z; o[12] = dc.x; o[13] = dc.y; o[14] = dc.z;
    }
    // back into model space: M' = S^-1 (R (S M) - R qc + dc); normals: R S^-1 M
    NM.assign((size_t)m.nb * 9, 0.0f);
    for (uint32_t b = 0; b < m.nb; b++) {
      const float* o = &G[(size_t)g.owner[b] * 15];
      float* a = &M[(size_t)b * 12];
      float sa[12];
      for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) sa[r * 4 + c] = a[r * 4 + c] * SC[r];  // S M
      float n[12];
      for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) n[r * 4 + c] = (o[r * 3] * sa[c] + o[r * 3 + 1] * sa[4 + c] + o[r * 3 + 2] * sa[8 + c]) / SC[r];
        float t0 = sa[3] - o[9], t1 = sa[7] - o[10], t2 = sa[11] - o[11];
        n[r * 4 + 3] = (o[r * 3] * t0 + o[r * 3 + 1] * t1 + o[r * 3 + 2] * t2 + o[12 + r]) / SC[r];
      }
      float* nm = &NM[(size_t)b * 9];
      for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++)
          nm[r * 3 + c] = o[r * 3] * a[c] / SC[0] + o[r * 3 + 1] * a[4 + c] / SC[1] + o[r * 3 + 2] * a[8 + c] / SC[2];
      memcpy(a, n, sizeof n);
    }
  }
  for (uint32_t i = 0; i < m.nv; i++) {
    const float* p = &m.pos[i * 3]; const float* nn = &m.nrm[i * 3];
    float px = 0, py = 0, pz = 0, nx = 0, ny = 0, nz = 0;
    for (int k = 0; k < 4; k++) {
      float wt = m.w[i * 4 + k];
      if (wt <= 0) continue;
      const float* a = &M[m.bi[i * 4 + k] * 12];
      px += wt * (a[0] * p[0] + a[1] * p[1] + a[2] * p[2] + a[3]);
      py += wt * (a[4] * p[0] + a[5] * p[1] + a[6] * p[2] + a[7]);
      pz += wt * (a[8] * p[0] + a[9] * p[1] + a[10] * p[2] + a[11]);
      if (ragOn) {
        const float* q = &NM[(size_t)m.bi[i * 4 + k] * 9];
        nx += wt * (q[0] * nn[0] + q[1] * nn[1] + q[2] * nn[2]);
        ny += wt * (q[3] * nn[0] + q[4] * nn[1] + q[5] * nn[2]);
        nz += wt * (q[6] * nn[0] + q[7] * nn[1] + q[8] * nn[2]);
      } else {
        nx += wt * (a[0] * nn[0] + a[1] * nn[1] + a[2] * nn[2]);
        ny += wt * (a[4] * nn[0] + a[5] * nn[1] + a[6] * nn[2]);
        nz += wt * (a[8] * nn[0] + a[9] * nn[1] + a[10] * nn[2]);
      }
    }
    m.sp[i] = place(px, py, pz);
    if (!ragOn) { nx /= WIDE; ny /= WIDE; nz /= TALL; }
    m.sn[i] = norm(V3{cy * nx - sy * ny, sy * nx + cy * ny, nz});
  }
  for (int f = 0; f < 2 && gHeelOK; f++) {
    V3 s = {0, 0, 0};
    for (uint32_t v : gHeelV[f]) s = s + m.sp[v];
    gHeel[f] = s * (1.0f / gHeelV[f].size());
  }
  float c[4] = {tint[0], tint[1], tint[2], matcap ? -(float)matcap : rim};  // negative alpha = matcap layer
  if (matcap) { c[0] = matcap == 1 ? gEnemyHue / 360.0f : 0; c[1] = c[2] = 0; }  // matcap: r = hue turn
  size_t base = gSk.size();
  gSk.resize(base + m.ni);
  for (uint32_t j = 0; j < m.ni; j++) {
    uint32_t v = m.idx[j];
    Vtx& o = gSk[base + j];
    o.p[0] = m.sp[v].x; o.p[1] = m.sp[v].y; o.p[2] = m.sp[v].z;
    o.n[0] = m.sn[v].x; o.n[1] = m.sn[v].y; o.n[2] = m.sn[v].z;
    memcpy(o.c, c, 16);
    o.uv[0] = m.uv[v * 2]; o.uv[1] = m.uv[v * 2 + 1];
  }
  return place(H[3], H[7], H[11]);
}
