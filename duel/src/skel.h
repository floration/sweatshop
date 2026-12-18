// The F4 skeleton panel's data: goochie's human skeleton (uploads\skeleton_mixamo_model.glb, a Sketchfab model on a
// Mixamo rig, baked in as RCDATA 110) read straight from the GLB (a small JSON reader, then the binary chunk):
// its 66 joints with their rest transforms, and its skinned bone mesh.
//
// Fitting it to the player model: Heraklios is a Mixamo character too, so every joint is matched by name (the GLB's
// "mixamorig:LeftForeArm_010" is the model skeleton's "LeftForeArm"). A similarity transform (rotation from both rigs'
// up / side axes, then a least-squares scale and offset over every matched joint) takes the skeleton into the model's
// space. Then, parents first, each matched joint is moved onto its model joint, and is turned and uniformly scaled so
// its main child lands on that child's model joint (Hips -> Spine, Spine2 -> Neck, a hand -> its middle finger, else
// the only child). That is the AUTO FIT. On top of it every joint has goochie's own adjustments (F4): a position
// offset in the model's frame, a rotation in the joint's own axes and a scale per axis, saved in duel.cfg.
//
// The panel draws everything in software into the 2D pass: the model in its bind pose, then the skeleton mesh
// (painter-sorted), then the bones and joints as lines and dots, so the skeleton is always on top. There are three
// orthographic views (front, side and top).
#pragma once

// ---- a small JSON reader ------------------------------------------------------------------------------------------
struct JV {
  enum T { NUL, NUM, STR, ARR, OBJ, BOOL } t = NUL;
  double n = 0;
  std::string s;
  std::vector<JV> a;
  std::vector<std::pair<std::string, JV>> o;
  const JV* get(const char* k) const { for (auto& p : o) if (p.first == k) return &p.second; return nullptr; }
  double num(const char* k, double d) const { const JV* v = get(k); return v && v->t == NUM ? v->n : d; }
};
static void jWs(const char*& p, const char* e) { while (p < e && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++; }
static bool jStr(const char*& p, const char* e, std::string& out) {
  if (p >= e || *p != '"') return false;
  p++;
  while (p < e && *p != '"') {
    if (*p == '\\' && p + 1 < e) {
      p++;
      char c = *p;
      if (c == 'n') out += '\n'; else if (c == 't') out += '\t';
      else if (c == 'u') { out += '?'; p += 4; if (p >= e) return false; }
      else out += c;
      p++;
    } else out += *p++;
  }
  if (p >= e) return false;
  p++;
  return true;
}
static bool jVal(const char*& p, const char* e, JV& v, int depth) {
  if (depth > 64) return false;
  jWs(p, e);
  if (p >= e) return false;
  if (*p == '{') {
    v.t = JV::OBJ; p++;
    jWs(p, e);
    if (p < e && *p == '}') { p++; return true; }
    for (;;) {
      jWs(p, e);
      std::string k;
      if (!jStr(p, e, k)) return false;
      jWs(p, e);
      if (p >= e || *p != ':') return false;
      p++;
      v.o.push_back({k, JV()});
      if (!jVal(p, e, v.o.back().second, depth + 1)) return false;
      jWs(p, e);
      if (p < e && *p == ',') { p++; continue; }
      if (p < e && *p == '}') { p++; return true; }
      return false;
    }
  }
  if (*p == '[') {
    v.t = JV::ARR; p++;
    jWs(p, e);
    if (p < e && *p == ']') { p++; return true; }
    for (;;) {
      v.a.push_back(JV());
      if (!jVal(p, e, v.a.back(), depth + 1)) return false;
      jWs(p, e);
      if (p < e && *p == ',') { p++; continue; }
      if (p < e && *p == ']') { p++; return true; }
      return false;
    }
  }
  if (*p == '"') { v.t = JV::STR; return jStr(p, e, v.s); }
  if (*p == 't' || *p == 'f') { v.t = JV::BOOL; v.n = *p == 't'; while (p < e && isalpha((unsigned char)*p)) p++; return true; }
  if (*p == 'n') { v.t = JV::NUL; while (p < e && isalpha((unsigned char)*p)) p++; return true; }
  char buf[64]; int k = 0;
  while (p < e && k < 63 && (isdigit((unsigned char)*p) || *p == '-' || *p == '+' || *p == '.' || *p == 'e' || *p == 'E')) buf[k++] = *p++;
  if (!k) return false;
  buf[k] = 0;
  v.t = JV::NUM; v.n = strtod(buf, nullptr);
  return true;
}

// ---- 3x4 matrices (row-major, rotation/scale | translation) and 3x3 rotations ---------------------------------------
struct M34 { float m[12]; };
static M34 m34I() { return M34{{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}}; }
static M34 m34Mul(const M34& a, const M34& b) {
  M34 r;
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 4; j++) {
      float s = j == 3 ? a.m[i * 4 + 3] : 0;
      for (int k = 0; k < 3; k++) s += a.m[i * 4 + k] * b.m[k * 4 + j];
      r.m[i * 4 + j] = s;
    }
  return r;
}
static V3 m34P(const M34& a, V3 p) {
  return {a.m[0] * p.x + a.m[1] * p.y + a.m[2] * p.z + a.m[3], a.m[4] * p.x + a.m[5] * p.y + a.m[6] * p.z + a.m[7],
          a.m[8] * p.x + a.m[9] * p.y + a.m[10] * p.z + a.m[11]};
}
static V3 m34D(const M34& a, V3 p) {
  return {a.m[0] * p.x + a.m[1] * p.y + a.m[2] * p.z, a.m[4] * p.x + a.m[5] * p.y + a.m[6] * p.z, a.m[8] * p.x + a.m[9] * p.y + a.m[10] * p.z};
}
static V3 m34T(const M34& a) { return {a.m[3], a.m[7], a.m[11]}; }
static void mul3(const float* a, const float* b, float* r) {
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++) r[i * 3 + j] = a[i * 3] * b[j] + a[i * 3 + 1] * b[3 + j] + a[i * 3 + 2] * b[6 + j];
}
static void ident3(float* r) { for (int i = 0; i < 9; i++) r[i] = i % 4 == 0 ? 1.0f : 0.0f; }
static void transp3(const float* a, float* r) { for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r[i * 3 + j] = a[j * 3 + i]; }
static void quatM(const float* q, float* r) {
  float x = q[0], y = q[1], z = q[2], w = q[3];
  float l = sqrtf(x * x + y * y + z * z + w * w);
  if (l < 1e-8f) { ident3(r); return; }
  x /= l; y /= l; z /= l; w /= l;
  r[0] = 1 - 2 * (y * y + z * z); r[1] = 2 * (x * y - z * w);     r[2] = 2 * (x * z + y * w);
  r[3] = 2 * (x * y + z * w);     r[4] = 1 - 2 * (x * x + z * z); r[5] = 2 * (y * z - x * w);
  r[6] = 2 * (x * z - y * w);     r[7] = 2 * (y * z + x * w);     r[8] = 1 - 2 * (x * x + y * y);
}
// degrees about x, then y, then z (the joint's own axes)
static void eulerM(V3 deg, float* r) {
  float a = deg.x * PI / 180, b = deg.y * PI / 180, c = deg.z * PI / 180;
  float X[9] = {1, 0, 0, 0, cosf(a), -sinf(a), 0, sinf(a), cosf(a)};
  float Y[9] = {cosf(b), 0, sinf(b), 0, 1, 0, -sinf(b), 0, cosf(b)};
  float Z[9] = {cosf(c), -sinf(c), 0, sinf(c), cosf(c), 0, 0, 0, 1};
  float t[9]; mul3(X, Y, t); mul3(t, Z, r);
}
// the rotation taking unit a onto unit b
static void fromTo3(V3 a, V3 b, float* r) {
  V3 v = cross(a, b);
  float c = dot(a, b);
  if (c < -0.9999f) {
    V3 ax = fabsf(a.x) < 0.9f ? norm(cross(a, V3{1, 0, 0})) : norm(cross(a, V3{0, 1, 0}));
    float q[4] = {ax.x, ax.y, ax.z, 0};
    quatM(q, r);
    return;
  }
  float k = 1.0f / (1.0f + c);
  float K[9] = {0, -v.z, v.y, v.z, 0, -v.x, -v.y, v.x, 0}, K2[9];
  mul3(K, K, K2);
  for (int i = 0; i < 9; i++) r[i] = (i % 4 == 0 ? 1.0f : 0.0f) + K[i] + K2[i] * k;
}
// the rotation part of a matrix's linear part (Gram-Schmidt on its columns)
static void rotOf(const M34& a, float* r) {
  V3 c0 = {a.m[0], a.m[4], a.m[8]}, c1 = {a.m[1], a.m[5], a.m[9]};
  c0 = norm(c0);
  c1 = norm(c1 - c0 * dot(c1, c0));
  V3 c2 = cross(c0, c1);
  r[0] = c0.x; r[1] = c1.x; r[2] = c2.x;
  r[3] = c0.y; r[4] = c1.y; r[5] = c2.y;
  r[6] = c0.z; r[7] = c1.z; r[8] = c2.z;
}

// ---- the skeleton -------------------------------------------------------------------------------------------------
struct SkJ {
  char key[32];         // the Mixamo bone name, prefix and Sketchfab's _NN suffix dropped
  int parent = -1;      // joint index
  int match = -1;       // the model skeleton's bone (gSkel) of the same name (none for the feet: see skFitFeet)
  int aim = -1;         // that bone even for the feet: where the shin above aims
  int skinB = 0;        // the model skin bone it rides on in game (its own, or the nearest skinned one above)
  int prim = -1;        // the child the auto fit aims this joint at
  V3 t = {0, 0, 0}, s = {1, 1, 1};
  float q[4] = {0, 0, 0, 1};
  M34 pg = m34I();      // the parent's rest transform when the parent is not a joint
  M34 ibm = m34I();     // inverse bind matrix
  float fitR[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
  float fitS = 1;
  V3 fitDp = {0, 0, 0};
  V3 dp = {0, 0, 0}, rot = {0, 0, 0}, scl = {1, 1, 1};  // goochie's adjustments (F4); dp in the model's frame
  M34 W = m34I();       // current transform in model space
};
static std::vector<SkJ> gSkJ;
static std::vector<int> gSkOrder;  // parents before children
static std::vector<V3> gSkMP, gSkMN, gSkSP, gSkSN;  // skeleton mesh: bind positions / normals, skinned
static std::vector<float> gSkMW;
static std::vector<uint16_t> gSkMB;
static std::vector<uint32_t> gSkMI;
static M34 gSkFit = m34I();
static bool gSkOK = false;
static int gSkMatched = 0;
static float gSkFitScale = 1;
static V3 gSkAx[3] = {{1, 0, 0}, {0, 0, 1}, {0, 1, 0}};  // the model's frame: [0] its left, [1] up, [2] forward
static std::string gSkErr;
// adjustments read from duel.cfg before the skeleton is loaded
static std::vector<std::pair<std::string, std::string>> gSkPending;

static int skFind(const char* key) { for (size_t i = 0; i < gSkJ.size(); i++) if (!strcmp(gSkJ[i].key, key)) return (int)i; return -1; }
static int skModelBone(const char* key) { for (size_t i = 0; i < gSkel.size(); i++) if (!strcmp(gSkel[i].name, key)) return (int)i; return -1; }

static bool skLoadGlb(const uint8_t* d, size_t n) {
  gSkJ.clear(); gSkMP.clear(); gSkMN.clear(); gSkMW.clear(); gSkMB.clear(); gSkMI.clear();
  if (n < 20 || memcmp(d, "glTF", 4)) { gSkErr = "not a GLB"; return false; }
  uint32_t jl, jt; memcpy(&jl, d + 12, 4); memcpy(&jt, d + 16, 4);
  if (jt != 0x4E4F534Au || 20 + (size_t)jl > n) { gSkErr = "no JSON chunk"; return false; }
  const char* js = (const char*)d + 20;
  const uint8_t* bin = nullptr; size_t binN = 0;
  size_t at = 20 + jl;
  if (at + 8 <= n) {
    uint32_t bl, bt; memcpy(&bl, d + at, 4); memcpy(&bt, d + at + 4, 4);
    if (bt == 0x004E4942u && at + 8 + bl <= n) { bin = d + at + 8; binN = bl; }
  }
  if (!bin) { gSkErr = "no BIN chunk"; return false; }
  JV root;
  const char* p = js;
  if (!jVal(p, js + jl, root, 0) || root.t != JV::OBJ) { gSkErr = "bad JSON"; return false; }
  const JV* nodes = root.get("nodes");
  const JV* skins = root.get("skins");
  const JV* accs = root.get("accessors");
  const JV* bvs = root.get("bufferViews");
  if (!nodes || !skins || !accs || !bvs || skins->a.empty()) { gSkErr = "no skin"; return false; }
  // accessor -> floats (any component type)
  auto acc = [&](int ai, int& comps, std::vector<float>& out) -> bool {
    if (ai < 0 || ai >= (int)accs->a.size()) return false;
    const JV& A = accs->a[ai];
    int bv = (int)A.num("bufferView", -1), ct = (int)A.num("componentType", 0), cnt = (int)A.num("count", 0);
    const JV* ty = A.get("type");
    if (bv < 0 || bv >= (int)bvs->a.size() || !ty) return false;
    comps = ty->s == "SCALAR" ? 1 : ty->s == "VEC2" ? 2 : ty->s == "VEC3" ? 3 : ty->s == "VEC4" ? 4 : ty->s == "MAT4" ? 16 : 0;
    int cs = ct == 5126 || ct == 5125 ? 4 : ct == 5123 || ct == 5122 ? 2 : ct == 5121 || ct == 5120 ? 1 : 0;
    if (!comps || !cs) return false;
    const JV& B = bvs->a[bv];
    size_t off = (size_t)B.num("byteOffset", 0) + (size_t)A.num("byteOffset", 0);
    size_t stride = (size_t)B.num("byteStride", 0);
    if (!stride) stride = (size_t)comps * cs;
    if (cnt <= 0 || off + stride * (cnt - 1) + (size_t)comps * cs > binN) return false;
    out.resize((size_t)cnt * comps);
    for (int i = 0; i < cnt; i++)
      for (int c = 0; c < comps; c++) {
        const uint8_t* q = bin + off + stride * i + (size_t)c * cs;
        float v = 0;
        if (ct == 5126) memcpy(&v, q, 4);
        else if (ct == 5125) { uint32_t u; memcpy(&u, q, 4); v = (float)u; }
        else if (ct == 5123) { uint16_t u; memcpy(&u, q, 2); v = u; }
        else if (ct == 5122) { int16_t u; memcpy(&u, q, 2); v = u; }
        else if (ct == 5121) v = *q;
        else v = (float)(int8_t)*q;
        out[(size_t)i * comps + c] = v;
      }
    return true;
  };
  auto colMajor = [](const float* c) { M34 r; for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) r.m[i * 4 + j] = c[j * 4 + i]; return r; };
  // the node tree: local and global rest transforms
  int NN = (int)nodes->a.size();
  std::vector<int> parent(NN, -1);
  std::vector<M34> local(NN, m34I()), glob(NN, m34I());
  std::vector<bool> done(NN, false);
  for (int i = 0; i < NN; i++) {
    const JV& N = nodes->a[i];
    if (const JV* ch = N.get("children"))
      for (auto& c : ch->a) if (c.n >= 0 && c.n < NN) parent[(int)c.n] = i;
    if (const JV* mt = N.get("matrix")) {
      if (mt->a.size() == 16) { float c[16]; for (int k = 0; k < 16; k++) c[k] = (float)mt->a[k].n; local[i] = colMajor(c); }
    } else {
      V3 t = {0, 0, 0}, s = {1, 1, 1}; float q[4] = {0, 0, 0, 1};
      if (const JV* v = N.get("translation")) if (v->a.size() == 3) t = {(float)v->a[0].n, (float)v->a[1].n, (float)v->a[2].n};
      if (const JV* v = N.get("scale")) if (v->a.size() == 3) s = {(float)v->a[0].n, (float)v->a[1].n, (float)v->a[2].n};
      if (const JV* v = N.get("rotation")) if (v->a.size() == 4) for (int k = 0; k < 4; k++) q[k] = (float)v->a[k].n;
      float R[9]; quatM(q, R);
      M34& L = local[i];
      for (int r = 0; r < 3; r++) { L.m[r * 4] = R[r * 3] * s.x; L.m[r * 4 + 1] = R[r * 3 + 1] * s.y; L.m[r * 4 + 2] = R[r * 3 + 2] * s.z; }
      L.m[3] = t.x; L.m[7] = t.y; L.m[11] = t.z;
    }
  }
  for (int pass = 0; pass < NN; pass++) {
    bool more = false;
    for (int i = 0; i < NN; i++) {
      if (done[i]) continue;
      if (parent[i] < 0) { glob[i] = local[i]; done[i] = true; }
      else if (done[parent[i]]) { glob[i] = m34Mul(glob[parent[i]], local[i]); done[i] = true; }
      else more = true;
    }
    if (!more) break;
  }
  // the joints
  const JV& S = skins->a[0];
  const JV* jl2 = S.get("joints");
  if (!jl2 || jl2->a.empty()) { gSkErr = "skin has no joints"; return false; }
  int NJ = (int)jl2->a.size();
  std::vector<int> jointOf(NN, -1), nodeOf(NJ);
  for (int j = 0; j < NJ; j++) { int nd = (int)jl2->a[j].n; if (nd < 0 || nd >= NN) return false; nodeOf[j] = nd; jointOf[nd] = j; }
  std::vector<float> ibm; int ic = 0;
  bool haveIbm = acc((int)S.num("inverseBindMatrices", -1), ic, ibm) && ic == 16 && ibm.size() >= (size_t)NJ * 16;
  gSkJ.resize(NJ);
  for (int j = 0; j < NJ; j++) {
    SkJ& J = gSkJ[j];
    const JV& N = nodes->a[nodeOf[j]];
    std::string nm = N.get("name") ? N.get("name")->s : "joint";
    size_t c = nm.rfind(':');
    if (c != std::string::npos) nm = nm.substr(c + 1);
    size_t u = nm.rfind('_');
    if (u != std::string::npos && u + 1 < nm.size() && nm.find_first_not_of("0123456789", u + 1) == std::string::npos) nm = nm.substr(0, u);
    snprintf(J.key, sizeof J.key, "%s", nm.c_str());
    int pn = parent[nodeOf[j]];
    J.parent = pn >= 0 ? jointOf[pn] : -1;
    if (J.parent < 0 && pn >= 0) J.pg = glob[pn];
    if (const JV* v = N.get("translation")) if (v->a.size() == 3) J.t = {(float)v->a[0].n, (float)v->a[1].n, (float)v->a[2].n};
    if (const JV* v = N.get("scale")) if (v->a.size() == 3) J.s = {(float)v->a[0].n, (float)v->a[1].n, (float)v->a[2].n};
    if (const JV* v = N.get("rotation")) if (v->a.size() == 4) for (int k = 0; k < 4; k++) J.q[k] = (float)v->a[k].n;
    if (haveIbm) J.ibm = colMajor(&ibm[(size_t)j * 16]);
  }
  // parents before children
  gSkOrder.clear();
  std::vector<bool> put(NJ, false);
  for (int pass = 0; pass < NJ && (int)gSkOrder.size() < NJ; pass++)
    for (int j = 0; j < NJ; j++)
      if (!put[j] && (gSkJ[j].parent < 0 || put[gSkJ[j].parent])) { put[j] = true; gSkOrder.push_back(j); }
  // the bone mesh (the first mesh that uses this skin)
  const JV* meshes = root.get("meshes");
  int meshI = -1;
  for (int i = 0; i < NN && meshI < 0; i++) {
    const JV& N = nodes->a[i];
    if (N.get("mesh") && (int)N.num("skin", -1) == 0) meshI = (int)N.num("mesh", -1);
  }
  if (meshes && meshI >= 0 && meshI < (int)meshes->a.size()) {
    const JV* prs = meshes->a[meshI].get("primitives");
    if (prs && !prs->a.empty()) {
      const JV& pr = prs->a[0];
      const JV* at2 = pr.get("attributes");
      std::vector<float> P, Nr, Jn, Wt, I;
      int cp = 0, cn = 0, cj = 0, cw = 0, ci = 0;
      if (at2 && acc((int)at2->num("POSITION", -1), cp, P) && cp == 3 && acc((int)at2->num("JOINTS_0", -1), cj, Jn) && cj == 4 &&
          acc((int)at2->num("WEIGHTS_0", -1), cw, Wt) && cw == 4 && acc((int)pr.num("indices", -1), ci, I) && ci == 1) {
        size_t nv = P.size() / 3;
        bool hasN = acc((int)at2->num("NORMAL", -1), cn, Nr) && cn == 3 && Nr.size() == P.size();
        if (Jn.size() / 4 == nv && Wt.size() / 4 == nv) {
          gSkMP.resize(nv); gSkMN.resize(nv); gSkMW.resize(nv * 4); gSkMB.resize(nv * 4);
          for (size_t i = 0; i < nv; i++) {
            gSkMP[i] = {P[i * 3], P[i * 3 + 1], P[i * 3 + 2]};
            gSkMN[i] = hasN ? V3{Nr[i * 3], Nr[i * 3 + 1], Nr[i * 3 + 2]} : V3{0, 1, 0};
            for (int k = 0; k < 4; k++) {
              int b = (int)Jn[i * 4 + k];
              gSkMB[i * 4 + k] = (uint16_t)(b >= 0 && b < NJ ? b : 0);
              gSkMW[i * 4 + k] = b >= 0 && b < NJ ? Wt[i * 4 + k] : 0;
            }
          }
          for (float x : I) if (x >= 0 && x < nv) gSkMI.push_back((uint32_t)x);
          gSkMI.resize(gSkMI.size() / 3 * 3);
        }
      }
    }
  }
  gSkSP.resize(gSkMP.size()); gSkSN.resize(gSkMP.size());
  return true;
}

// every joint's transform in model space; fit = work out the auto fit on the way (the adjustments left out)
static void skPose(bool fit) {
  auto build = [&](SkJ& J, const M34& P, bool user) {
    float R0[9], R1[9], E[9], R[9];
    quatM(J.q, R0);
    mul3(R0, J.fitR, R1);
    if (user) { eulerM(J.rot, E); mul3(R1, E, R); } else memcpy(R, R1, sizeof R);
    V3 sc = {J.s.x * J.fitS, J.s.y * J.fitS, J.s.z * J.fitS};
    if (user) { sc.x *= J.scl.x; sc.y *= J.scl.y; sc.z *= J.scl.z; }
    M34 L;
    for (int r = 0; r < 3; r++) { L.m[r * 4] = R[r * 3] * sc.x; L.m[r * 4 + 1] = R[r * 3 + 1] * sc.y; L.m[r * 4 + 2] = R[r * 3 + 2] * sc.z; }
    L.m[3] = J.t.x; L.m[7] = J.t.y; L.m[11] = J.t.z;
    J.W = m34Mul(P, L);
    // (dp is in the model's frame: X its left, Y up, Z forward)
    V3 o = J.fitDp + (user ? gSkAx[0] * J.dp.x + gSkAx[1] * J.dp.y + gSkAx[2] * J.dp.z : V3{0, 0, 0});
    J.W.m[3] += o.x; J.W.m[7] += o.y; J.W.m[11] += o.z;
  };
  for (int j : gSkOrder) {
    SkJ& J = gSkJ[j];
    M34 P = J.parent >= 0 ? gSkJ[J.parent].W : m34Mul(gSkFit, J.pg);
    if (!fit) { build(J, P, true); continue; }
    ident3(J.fitR); J.fitS = 1; J.fitDp = {0, 0, 0};
    build(J, P, false);
    if (J.match < 0) continue;
    V3 tg = gSkel[J.match].head;
    J.fitDp = tg - m34T(J.W);
    build(J, P, false);
    if (J.prim < 0 || gSkJ[J.prim].aim < 0) continue;
    V3 d0 = m34P(J.W, gSkJ[J.prim].t) - tg, d1 = gSkel[gSkJ[J.prim].aim].head - tg;
    // (a child sitting nearly on its joint, like the GLB's middle finger root on the wrist, says nothing about the
    // bone's direction or length: such a joint is only moved)
    if (len(d0) < 1e-5f || len(d1) < 1e-5f || len(d1) / len(d0) > 3 || len(d1) / len(d0) < 0.33f) continue;
    float Rw[9], RwT[9], Q[9], t1[9];
    rotOf(J.W, Rw); transp3(Rw, RwT);
    fromTo3(norm(d0), norm(d1), Q);
    mul3(RwT, Q, t1); mul3(t1, Rw, J.fitR);
    J.fitS = len(d1) / len(d0);
    build(J, P, false);
  }
}
// the bone mesh skinned onto the current joints
static void skSkin() {
  static std::vector<M34> K;
  K.resize(gSkJ.size());
  for (size_t j = 0; j < gSkJ.size(); j++) K[j] = m34Mul(gSkJ[j].W, gSkJ[j].ibm);
  for (size_t i = 0; i < gSkMP.size(); i++) {
    V3 p = {0, 0, 0}, nn = {0, 0, 0};
    float tw = 0;
    for (int k = 0; k < 4; k++) {
      float w = gSkMW[i * 4 + k];
      if (w <= 0) continue;
      const M34& M = K[gSkMB[i * 4 + k]];
      p += m34P(M, gSkMP[i]) * w; nn += m34D(M, gSkMN[i]) * w; tw += w;
    }
    gSkSP[i] = tw > 0 ? p * (1.0f / tw) : m34P(gSkFit, gSkMP[i]);
    gSkSN[i] = norm(nn);
  }
}
// goochie's own tuning, shipped as each joint's default adjustment (RESET BONE / RESET ALL come back to these)
struct SkDef { const char* key; V3 dp, rot, scl; };
static const SkDef SK_DEFS[] = {
    {"Head", {0, -0.75f, 0.75f}, {-5, 0, 0}, {0.9f, 0.9f, 0.9f}},
};
static void skDefault(SkJ& J) {
  J.dp = {0, 0, 0}; J.rot = {0, 0, 0}; J.scl = {1, 1, 1};
  for (auto& d : SK_DEFS) if (!strcmp(d.key, J.key)) { J.dp = d.dp; J.rot = d.rot; J.scl = d.scl; }
}
static void skAdjFromStr(SkJ& J, const char* v) {
  float f[9] = {0, 0, 0, 0, 0, 0, 100, 100, 100};
  sscanf(v, "%f,%f,%f,%f,%f,%f,%f,%f,%f", &f[0], &f[1], &f[2], &f[3], &f[4], &f[5], &f[6], &f[7], &f[8]);
  J.dp = {clampf(f[0], -200, 200), clampf(f[1], -200, 200), clampf(f[2], -200, 200)};
  J.rot = {clampf(f[3], -180, 180), clampf(f[4], -180, 180), clampf(f[5], -180, 180)};
  J.scl = {clampf(f[6], 1, 1000) / 100, clampf(f[7], 1, 1000) / 100, clampf(f[8], 1, 1000) / 100};
}
// differs from its default (only those are saved)
static bool skAdjusted(const SkJ& J) {
  SkJ d = J; skDefault(d);
  auto ne = [](V3 a, V3 b) { return fabsf(a.x - b.x) > 1e-4f || fabsf(a.y - b.y) > 1e-4f || fabsf(a.z - b.z) > 1e-4f; };
  return ne(J.dp, d.dp) || ne(J.rot, d.rot) || ne(J.scl, d.scl);
}
// duel.cfg: "sk_<bone> px,py,pz,rx,ry,rz,sx%,sy%,sz%" for every adjusted joint
static void skCfgSet(const char* key, const char* v) {
  int j = skFind(key);
  if (j >= 0) skAdjFromStr(gSkJ[j], v);
  else if (!gSkOK) gSkPending.push_back({key, v});
}
static void skCfgSave(FILE* f) {
  for (auto& J : gSkJ)
    if (skAdjusted(J))
      fprintf(f, "sk_%s %g,%g,%g,%g,%g,%g,%g,%g,%g\n", J.key, J.dp.x, J.dp.y, J.dp.z, J.rot.x, J.rot.y, J.rot.z, roundf(J.scl.x * 100),
              roundf(J.scl.y * 100), roundf(J.scl.z * 100));
  if (!gSkOK) for (auto& p : gSkPending) fprintf(f, "sk_%s %s\n", p.first.c_str(), p.second.c_str());
}

// The skeleton's feet (the GLB's own Foot / ToeBase / Toe_End and the bone mesh on them) fitted inside the model's
// shoes. The shin already ends on the model's ankle. Then, per side, the shoe is the model's vertices weighted
// mostly to its foot / toe bones. The skeleton foot is turned about the ankle so its heel-to-toe line runs along the
// shoe's (the shoe's toe tip at the height of the skeleton's toe tip). It's scaled to 82% of the shoe's length and
// set on the middle of the shoe, a little above its sole. It's then shrunk 4% at a time until every vertex of the
// bone mesh is inside the shoe's box.
static float gSkFootK[2] = {1, 1};
static void skFitFeet() {
  const Model& m = gModel;
  if (!m.nv || gSkMP.empty()) return;
  const V3 S = gSkAx[0], U = gSkAx[1], F = gSkAx[2];
  for (int side = 0; side < 2; side++) {
    const char* pre = side ? "Right" : "Left";
    char k1[32], k2[32], k3[32];
    snprintf(k1, 32, "%sFoot", pre); snprintf(k2, 32, "%sToeBase", pre); snprintf(k3, 32, "%sToe_End", pre);
    int jf = skFind(k1), je = skFind(k3), jt = skFind(k2);
    if (jf < 0 || je < 0) continue;
    // the shoe: model vertices weighted at least half to the model's foot / toe bones (else: low on that side)
    bool skin[256] = {};
    for (const char* k : {k1, k2, k3}) { int b = skModelBone(k); if (b >= 0 && gSkel[b].skin >= 0 && gSkel[b].skin < 256) skin[gSkel[b].skin] = true; }
    V3 ank = m34T(gSkJ[jf].W);
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    int nShoe = 0;
    for (int pass = 0; pass < 2 && !nShoe; pass++)
      for (uint32_t i = 0; i < m.nv; i++) {
        V3 p = {m.pos[i * 3], m.pos[i * 3 + 1], m.pos[i * 3 + 2]};
        bool in;
        if (pass == 0) { float w = 0; for (int k = 0; k < 4; k++) if (skin[m.bi[i * 4 + k]]) w += m.w[i * 4 + k]; in = w >= 0.5f; }
        else in = dot(p - ank, U) < 0 && fabsf(dot(p - ank, S)) < 6;
        if (!in) continue;
        float c[3] = {dot(p, S), dot(p, U), dot(p, F)};
        for (int a = 0; a < 3; a++) { lo[a] = minf(lo[a], c[a]); hi[a] = maxf(hi[a], c[a]); }
        nShoe++;
      }
    if (nShoe < 8) continue;
    hi[1] = minf(hi[1], dot(ank, U));  // (the shoe's box stops at the ankle)
    // the bone mesh's foot vertices: mostly on this foot's joints
    std::vector<uint32_t> fv;
    for (size_t i = 0; i < gSkMP.size(); i++) {
      float w = 0;
      for (int k = 0; k < 4; k++) { int b = gSkMB[i * 4 + k]; if (b == jf || b == je || b == jt) w += gSkMW[i * 4 + k]; }
      if (w >= 0.5f) fv.push_back((uint32_t)i);
    }
    if (fv.empty()) continue;
    // turn: heel-to-toe along the shoe
    SkJ& J = gSkJ[jf];
    V3 toe0 = m34T(gSkJ[je].W);
    float toeH = maxf(lo[1] + 0.15f * (hi[1] - lo[1]), dot(toe0, U));
    toeH = minf(toeH, lo[1] + 0.35f * (hi[1] - lo[1]));
    V3 toeT = S * (0.5f * (lo[0] + hi[0])) + U * toeH + F * hi[2];
    V3 d0 = toe0 - ank, d1 = toeT - ank;
    if (len(d0) < 1e-4f || len(d1) < 1e-4f) continue;
    float Rw[9], RwT[9], Q[9], t1[9];
    rotOf(J.W, Rw); transp3(Rw, RwT);
    fromTo3(norm(d0), norm(d1), Q);
    mul3(RwT, Q, t1); mul3(t1, Rw, J.fitR);
    J.fitS = 1;
    skPose(false); skSkin();
    // scale to the shoe's length, then centre and shrink until it fits
    auto ext = [&](float* a, float* b) {
      for (int k = 0; k < 3; k++) { a[k] = 1e9f; b[k] = -1e9f; }
      for (uint32_t i : fv) {
        V3 p = gSkSP[i];
        float c[3] = {dot(p, S), dot(p, U), dot(p, F)};
        for (int k = 0; k < 3; k++) { a[k] = minf(a[k], c[k]); b[k] = maxf(b[k], c[k]); }
      }
    };
    float a[3], b[3];
    ext(a, b);
    float k = (b[2] - a[2]) > 1e-3f ? 0.82f * (hi[2] - lo[2]) / (b[2] - a[2]) : 1;
    const float mg = 0.3f;
    for (int it = 0; it < 40; it++) {
      J.fitS = k;
      skPose(false); skSkin();
      ext(a, b);
      V3 sh = S * (0.5f * (lo[0] + hi[0]) - 0.5f * (a[0] + b[0])) + F * (0.5f * (lo[2] + hi[2]) - 0.5f * (a[2] + b[2])) +
              U * (lo[1] + mg * 2 - a[1]);
      J.fitDp = J.fitDp + sh;
      skPose(false); skSkin();
      ext(a, b);
      bool fits = a[0] >= lo[0] - 0.05f && b[0] <= hi[0] + 0.05f && a[2] >= lo[2] - 0.05f && b[2] <= hi[2] + 0.05f &&
                  a[1] >= lo[1] - 0.05f && b[1] <= hi[1] + 1.0f;
      if (fits) break;
      k *= 0.96f;
    }
    gSkFootK[side] = J.fitS;
  }
  skPose(false); skSkin();
}
static void skelInit() {
  gSkOK = false;
  const uint8_t* d; size_t n;
  if (!loadResource(110, d, n)) { gSkErr = "resource 110 missing"; return; }
  if (!skLoadGlb(d, n)) return;
  // match the model skeleton by name; the main child of each joint
  gSkMatched = 0;
  // (the feet, Foot down to Toe_End, are left unmatched: the model has no real toes, so they're fitted into the
  // shoes instead, skFitFeet)
  for (auto& J : gSkJ) {
    J.aim = skModelBone(J.key);
    bool foot = strstr(J.key, "Foot") || strstr(J.key, "Toe");
    J.match = foot ? -1 : J.aim;
    if (J.match >= 0) gSkMatched++;
  }
  for (size_t j = 0; j < gSkJ.size(); j++) {
    int only = -1, kids = 0, pref = -1;
    for (size_t c = 0; c < gSkJ.size(); c++) {
      if (gSkJ[c].parent != (int)j) continue;
      kids++; only = (int)c;
      const char* k = gSkJ[c].key;
      if (!strcmp(k, "Spine") || !strcmp(k, "Neck") || strstr(k, "HandMiddle1")) pref = (int)c;
    }
    gSkJ[j].prim = kids == 1 ? only : pref;
  }
  // the rest pose in the GLB's own space, then the similarity transform into the model's
  gSkFit = m34I();
  skPose(false);
  int hips = skFind("Hips"), neck = skFind("Neck"), la = skFind("LeftArm"), ra = skFind("RightArm");
  int mh = skModelBone("Hips"), mn = skModelBone("Neck"), mla = skModelBone("LeftArm"), mra = skModelBone("RightArm");
  if (mla >= 0 && mra >= 0) {
    V3 side = gSkel[mla].head - gSkel[mra].head;
    side.z = 0;
    if (len(side) > 1e-4f) { gSkAx[0] = norm(side); gSkAx[1] = {0, 0, 1}; gSkAx[2] = cross(gSkAx[0], gSkAx[1]); }
  }
  if (hips >= 0 && neck >= 0 && la >= 0 && ra >= 0 && mh >= 0 && mn >= 0 && mla >= 0 && mra >= 0) {
    auto frame = [](V3 hipP, V3 neckP, V3 lP, V3 rP, float* F) {
      V3 up = norm(neckP - hipP), sd = lP - rP;
      sd = norm(sd - up * dot(sd, up));
      V3 fw = cross(sd, up);
      F[0] = sd.x; F[1] = up.x; F[2] = fw.x;
      F[3] = sd.y; F[4] = up.y; F[5] = fw.y;
      F[6] = sd.z; F[7] = up.z; F[8] = fw.z;
    };
    float Fg[9], Fm[9], FgT[9], R[9];
    frame(m34T(gSkJ[hips].W), m34T(gSkJ[neck].W), m34T(gSkJ[la].W), m34T(gSkJ[ra].W), Fg);
    frame(gSkel[mh].head, gSkel[mn].head, gSkel[mla].head, gSkel[mra].head, Fm);
    transp3(Fg, FgT); mul3(Fm, FgT, R);
    V3 cg = {0, 0, 0}, cm = {0, 0, 0};
    int k = 0;
    for (auto& J : gSkJ) if (J.match >= 0) { cg += m34T(J.W); cm += gSkel[J.match].head; k++; }
    cg = cg * (1.0f / k); cm = cm * (1.0f / k);
    float num = 0, den = 0;
    for (auto& J : gSkJ) {
      if (J.match < 0) continue;
      V3 g = m34T(J.W) - cg, rg = {R[0] * g.x + R[1] * g.y + R[2] * g.z, R[3] * g.x + R[4] * g.y + R[5] * g.z, R[6] * g.x + R[7] * g.y + R[8] * g.z};
      num += dot(gSkel[J.match].head - cm, rg); den += dot(g, g);
    }
    float s = den > 1e-8f ? num / den : 1;
    gSkFitScale = s;
    V3 rc = {R[0] * cg.x + R[1] * cg.y + R[2] * cg.z, R[3] * cg.x + R[4] * cg.y + R[5] * cg.z, R[6] * cg.x + R[7] * cg.y + R[8] * cg.z};
    V3 t = cm - rc * s;
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) gSkFit.m[r * 4 + c] = R[r * 3 + c] * s;
    gSkFit.m[3] = t.x; gSkFit.m[7] = t.y; gSkFit.m[11] = t.z;
    skPose(true);
    skFitFeet();
  } else gSkErr = "the model skeleton lacks Hips / Neck / arms: no auto fit";
  gSkOK = true;
  for (int j : gSkOrder) {
    SkJ& J = gSkJ[j];
    int b = J.aim;
    while (b >= 0 && gSkel[b].skin < 0) b = gSkel[b].parent;
    J.skinB = b >= 0 ? gSkel[b].skin : (J.parent >= 0 ? gSkJ[J.parent].skinB : 0);
  }
  for (auto& J : gSkJ) skDefault(J);
  for (auto& p : gSkPending) { int j = skFind(p.first.c_str()); if (j >= 0) skAdjFromStr(gSkJ[j], p.second.c_str()); }
  gSkPending.clear();
  skPose(false);
  skSkin();
}

// ---- in game: the laser's electrocution ----------------------------------------------------------------------------
// While a player is being lasered (game.h gZapUntil) the body flickers: it alternates every SKELETON FLICKER rendered
// frames (goochie: frames, not a rate) between the body and the skeleton (as fitted in F4), posed by the same animation
// (each joint rides on its model bone's matrix from the drawModel call just made), glowing white or electric blue,
// shaded toward the camera so the bones keep their shape, with a few blue sparks jumping off it.
static bool gZapForce = false;  // (-shot: always the skeleton frame)
// F3 SKELETON FLICKER (cfg "zap_frames"): how many rendered frames each state (body / skeleton) holds
static int gZapFrames = 2;
static const int ZAP_FRAMES_MIN = 1, ZAP_FRAMES_MAX = 30;
static uint32_t zapStep() { return gFrameNo / (uint32_t)std::max(1, gZapFrames); }
// the skeleton mesh posed like the last drawModel call, in world space (per vertex position P and normal N)
static bool skelPoseWorld(std::vector<V3>& P, std::vector<V3>& N) {
  if (!gSkOK || gSkMI.empty() || gLastM.size() != (size_t)gModel.nb * 12) return false;
  static std::vector<M34> K;
  K.resize(gSkJ.size());
  for (size_t j = 0; j < gSkJ.size(); j++) {
    M34 S;
    int b = gSkJ[j].skinB < (int)gModel.nb ? gSkJ[j].skinB : 0;
    memcpy(S.m, &gLastM[(size_t)b * 12], 48);
    K[j] = m34Mul(S, m34Mul(gSkJ[j].W, gSkJ[j].ibm));
  }
  const float WIDE = gMdlW, TALL = gMdlH, cy = cosf(gLastYaw), sy = sinf(gLastYaw);
  P.resize(gSkMP.size()); N.resize(gSkMP.size());
  for (size_t i = 0; i < gSkMP.size(); i++) {
    V3 p = {0, 0, 0}, nn = {0, 0, 0};
    float tw = 0;
    for (int k = 0; k < 4; k++) {
      float w = gSkMW[i * 4 + k];
      if (w <= 0) continue;
      p += m34P(K[gSkMB[i * 4 + k]], gSkMP[i]) * w; nn += m34D(K[gSkMB[i * 4 + k]], gSkMN[i]) * w; tw += w;
    }
    if (tw > 0) p = p * (1.0f / tw);
    float x = p.x * WIDE + gMdlOff.x, y = p.y * WIDE - gMdlOff.y, z = p.z * TALL + gMdlOff.z;
    P[i] = {gLastFeet.x + cy * x - sy * y, gLastFeet.y + sy * x + cy * y, gLastFeet.z + z * gLastSquash};
    V3 n2 = {nn.x / WIDE, nn.y / WIDE, nn.z / TALL};
    N[i] = norm(V3{cy * n2.x - sy * n2.y, sy * n2.x + cy * n2.y, n2.z});
  }
  return true;
}
static bool skelZapDraw(float t, int pi) {
  (void)t; (void)pi;
  uint32_t step = zapStep();
  if ((step & 1) && !gZapForce) return false;
  static std::vector<V3> P, N;
  if (!skelPoseWorld(P, N)) return false;
  // goochie: always white (no blue frames)
  const float base[3] = {1.0f, 1.0f, 1.0f};
  for (uint32_t idx : gSkMI) {
    V3 p = P[idx], n = N[idx];
    float k = 0.4f + 0.6f * fabsf(dot(n, norm(gCamPos - p)));
    float c[4] = {base[0] * k, base[1] * k, base[2] * k, 1};
    pv(gTop, p, n, c, MAT_EMIT, 0);  // drawn over everything (vk.h), never hidden by the body or walls
  }
  for (int s = 0; s < 2; s++) {
    V3 at = P[rndu() % P.size()];
    part(PT_SPARK, at, {frand2() * 120, frand2() * 120, frand() * 160}, 0.25f, 1.2f, 0.55f, 0.85f, 1.0f);
  }
  return true;
}

// ---- on death: the skeleton bursts ---------------------------------------------------------------------------------
// goochie: the skeleton isn't dissolved with the body on death; its bones explode everywhere and leave blood trails.
// At the moment of death the fitted skeleton is posed like the body's last frame and broken into one piece per joint
// (each triangle goes to its vertex's strongest joint). Each piece flies out from the body's middle on top of the
// body's own velocity, spinning, under gravity, bouncing off the world (traced) until it settles, dropping a blood
// splat every few units it travels. The bones stay where they land until the player respawns.
struct BonePiece { std::vector<V3> lp, ln; V3 c, c0, vel, axis, lastDrop; float ang, spin, rad, age, hidT; bool rest; int bounces = 0; };
// goochie (round 2): thrown upward harder, more violent, along the killing blow (game.h gDeathDir), and the bones
// are no longer cleared on respawn: every death adds a burst, and each bone lingers until it's out of your view
// (off screen or behind a wall for a moment), only then it's despawned. Never while you can see it. They're
// client-side only (like the skeleton), so nobody else has to agree on them. A hard cap (BONE_MAX_BURSTS) drops
// the oldest burst only if bones somehow pile up past it in plain sight.
struct BoneBurst {
  bool on = false; std::vector<BonePiece> pc;
  bool grouped = false; float holdT = 0, gAge = 0; V3 gPos, gPos0, gVel;  // (the shaft kill's rigid hold)
};
static std::vector<BoneBurst> gBursts;
static const int BONE_MAX_BURSTS = 24;
static const float BONE_MIN_LIFE = 10.0f;  // seconds a bone always stays, seen or not
// the chance a joint stays stuck to its parent when the skeleton bursts, by the (Mixamo) bone name
static float boneStickChance(const char* k) {
  auto has = [&](const char* s) { return strstr(k, s) != nullptr; };
  if (has("Thumb") || has("Index") || has("Middle") || has("Ring") || has("Pinky") || has("Toe") || has("End") ||
      has("HeadTop")) return 0.95f;                          // finger / toe bones stay on the hand / foot
  if (has("Hand") || has("Foot")) return 0.55f;               // wrist, ankle
  if (has("ForeArm") || (has("Leg") && !has("UpLeg"))) return 0.5f;  // elbow, knee
  if (has("Head")) return 0.45f;                              // skull on the neck
  if (has("Neck") || has("Spine")) return 0.5f;               // the spine's links
  if (has("Arm")) return 0.35f;                               // upper arm off the shoulder
  if (has("Shoulder") || has("UpLeg")) return 0.25f;          // a whole arm / leg off the torso
  return 0.4f;
}
static void boneBurstStart(int pi, V3 vel0) {
  gBursts.emplace_back();
  BoneBurst& B = gBursts.back();
  V3 hit = (pi >= 0 && pi < 2) ? gDeathDir[pi] : V3{0, 0, 0};
  bool shaftKill = pi >= 0 && pi < 2 && gDeathAt[pi] == AT_LASER;
  static std::vector<V3> P, N;
  if (!skelPoseWorld(P, N)) { gBursts.pop_back(); return; }
  V3 mid = {0, 0, 0};
  for (const V3& p : P) mid += p;
  mid = mid * (1.0f / P.size());
  // goochie: on every gib some bones stay stuck together: each joint rolls whether it keeps hold of its parent
  // (boneStickChance), and every joined run of bones flies as ONE rigid piece that never breaks apart, not even
  // when it hits the world. Fingers / toes / end bones nearly always stay on; the spine and the neck and the
  // limbs' joints sometimes; the shoulders and hips rarely, so whole limbs, a skull on a spine or a hand with its
  // forearm come off as clumps.
  int nj = (int)gSkJ.size();
  std::vector<int> root(nj);
  for (int j = 0; j < nj; j++) {
    int p = gSkJ[j].parent;
    root[j] = (p >= 0 && p < j && frand() < boneStickChance(gSkJ[j].key)) ? root[p] : j;
  }
  // (joints are stored parent-first, so root[p] is already final; a parent listed later just doesn't join)
  std::vector<int> pieceOf(gSkJ.size(), -1);
  for (size_t t = 0; t + 2 < gSkMI.size(); t += 3) {
    uint32_t i0 = gSkMI[t];
    int j = gSkMB[i0 * 4];
    float bw = gSkMW[i0 * 4];
    for (int k = 1; k < 4; k++) if (gSkMW[i0 * 4 + k] > bw) { bw = gSkMW[i0 * 4 + k]; j = gSkMB[i0 * 4 + k]; }
    if (j < 0 || j >= (int)pieceOf.size()) j = 0;
    j = root[j];
    if (pieceOf[j] < 0) { pieceOf[j] = (int)B.pc.size(); B.pc.push_back({}); }
    BonePiece& q = B.pc[pieceOf[j]];
    for (int k = 0; k < 3; k++) { q.lp.push_back(P[gSkMI[t + k]]); q.ln.push_back(N[gSkMI[t + k]]); }
  }
  for (BonePiece& q : B.pc) {
    V3 c = {0, 0, 0};
    for (const V3& p : q.lp) c += p;
    c = c * (1.0f / q.lp.size());
    for (V3& p : q.lp) p = p - c;
    q.c = q.lastDrop = c;
    q.rad = 0;
    for (const V3& p : q.lp) q.rad = maxf(q.rad, len(p));
    V3 out = c - mid;
    out = norm(V3{out.x, out.y, out.z * 0.5f} + V3{frand2(), frand2(), frand2()} * 0.7f);
    // the blast outward, the killing blow's push (most of it), a big upward throw, and the body's own velocity
    q.vel = vel0 * 0.8f + out * (420 + frand() * 560) + hit * (500 + frand() * 600) + V3{0, 0, 520 + frand() * 520};
    // goochie: a shaft kill doesn't burst the bones apart: every bone keeps the player's own speed and direction
    // of movement at death (before the killing tick's knockback) plus one shared throw along the killing blow
    // (killer -> victim, SHAFT_BONE_THROW), the very same for every bone, no spin; gravity takes them from there
    const float SHAFT_BONE_THROW = 450;
    q.axis = norm(V3{frand2(), frand2(), frand2()} + V3{0, 0, 0.01f});
    q.ang = 0; q.spin = frand2() * 30; q.rest = false; q.age = 0; q.hidT = 0;
    q.spin *= clampf(12.0f / maxf(q.rad, 1.0f), 0.25f, 1.0f);  // (a big clump tumbles slower than a lone bone)
    // (plus a small shared lift, so a skeleton killed standing doesn't scrape its feet on the floor and come apart
    //  at once during the hold)
    if (shaftKill) { q.vel = gDeathVel[pi] + hit * SHAFT_BONE_THROW + V3{0, 0, 220}; q.spin = 0; }
  }
  // goochie: a shaft kill's skeleton holds together for F3 SHAFT BONES HOLD MS (250 by default): the whole thing
  // flies as one rigid piece (one shared position and velocity, traced from the body's middle), every bone keeping
  // its offset, and only then do the bones go their own ways (or as soon as the group hits something)
  if (shaftKill && !B.pc.empty() && gBoneHoldMs > 0) {
    B.grouped = true; B.holdT = gBoneHoldMs / 1000.0f; B.gAge = 0;
    B.gPos = B.gPos0 = mid; B.gVel = B.pc[0].vel;
    for (BonePiece& q : B.pc) q.c0 = q.c;
  }
  B.on = !B.pc.empty();
  if (!B.on) gBursts.pop_back();
  if ((int)gBursts.size() > BONE_MAX_BURSTS) gBursts.erase(gBursts.begin());
}
// is a bone (centre c, radius r) in your view: inside the view cone and not behind a wall (centre or top visible)
static bool boneInView(V3 c, float r) {
  V3 d = c - gCamPos;
  float z = dot(d, gCamF);
  if (z < -r) return false;
  float zz = maxf(z, 1.0f), slack = r * 1.5f + 4;
  if (fabsf(dot(d, gCamR)) > zz * gFpTx + slack || fabsf(dot(d, gCamU)) > zz * gFpTy + slack) return false;
  if (traceLine(gCamPos, c, -1, false).frac >= 0.999f) return true;
  return traceLine(gCamPos, c + V3{0, 0, r + 2}, -1, false).frac >= 0.999f;
}
// every frame, once: flies, bleeds, draws and (out of view only) despawns all the bones
static void boneBurstsDraw(float dt) {
  const float GRAV = 800, BOUNCE = 0.45f, FRICTION = 0.7f, DROP_EVERY = 7, HIDE_GRACE = 0.3f;
  for (size_t bi = 0; bi < gBursts.size();) {
    BoneBurst& B = gBursts[bi];
    for (size_t qi = 0; qi < B.pc.size();) {
      BonePiece& q = B.pc[qi];
      q.age += dt;
      if (boneInView(q.c, q.rad)) q.hidT = 0; else q.hidT += dt;
      // gone only after it's been out of view for a moment (and had time to leave the burst)
      // goochie: every bone lingers at least BONE_MIN_LIFE before the out-of-view despawn may take it
      if (q.hidT > HIDE_GRACE && q.age > BONE_MIN_LIFE) { B.pc[qi] = B.pc.back(); B.pc.pop_back(); continue; }
      qi++;
    }
    if (B.pc.empty()) { gBursts.erase(gBursts.begin() + bi); continue; }
    bi++;
  }
  for (BoneBurst& B : gBursts) {
  if (B.grouped && dt > 0) {
    // the rigid hold: one shared velocity under gravity, every bone at its own offset from the start; any bone
    // that would hit the world this step (or the hold running out) lets them all go, each with the shared velocity
    B.gAge += dt;
    V3 v = B.gVel; v.z -= GRAV * dt;
    V3 disp = B.gPos + v * dt - B.gPos0;
    bool hitAny = B.gAge >= B.holdT;
    for (BonePiece& q : B.pc) {
      if (hitAny) break;
      if (traceLine(q.c, q.c0 + disp, -1, false).frac < 1) hitAny = true;
    }
    if (!hitAny) {
      B.gVel = v; B.gPos = B.gPos + v * dt;
      for (BonePiece& q : B.pc) {
        q.c = q.c0 + disp;
        if (len(q.c - q.lastDrop) > DROP_EVERY) {
          bloodPart(PT_BLOOD, q.c, q.vel * 0.08f + V3{frand2(), frand2(), frand2()} * 25, 0.5f + frand() * 0.4f, 0.15f, 1.0f);
          q.lastDrop = q.c;
        }
      }
    } else {
      B.grouped = false;
      for (BonePiece& q : B.pc) q.vel = B.gVel;
    }
  }
  for (BonePiece& q : B.pc) {
    if (!q.rest && dt > 0 && !B.grouped) {
      q.vel.z -= GRAV * dt;
      V3 np = q.c + q.vel * dt;
      // goochie: a clump (bones stuck together) is one rigid body that tumbles, loses speed and spin on every
      // bounce and comes to a halt. It's traced from its middle AND from its leading point (the vertex furthest
      // along its motion, as it's turned right now), whichever hits first, so a long limb's end hits the floor
      // instead of sinking into it.
      V3 lead = {0, 0, 0};
      {
        float ca = cosf(q.ang), sa = sinf(q.ang), best = 0;
        V3 a = q.axis, vd = len(q.vel) > 1 ? norm(q.vel) : V3{0, 0, -1};
        for (const V3& v : q.lp) {
          V3 r = v * ca + cross(a, v) * sa + a * (dot(a, v) * (1 - ca));
          float d = dot(r, vd);
          if (d > best) { best = d; lead = r; }
        }
      }
      Tr tr = traceLine(q.c, np, -1, false);
      bool viaLead = false;
      if (len(lead) > 0.5f) {
        Tr t2 = traceLine(q.c + lead, np + lead, -1, false);
        if (t2.frac < tr.frac) { tr = t2; viaLead = true; }
      }
      if (tr.frac < 1) {
        V3 n = tr.n;
        V3 hitP = tr.end;
        q.c = (viaLead ? tr.end - lead : tr.end) + n * 0.5f;
        float vn = dot(q.vel, n);
        V3 vt = q.vel - n * vn;
        q.vel = vt * FRICTION - n * (vn * BOUNCE);
        // the hit knocks it into a fresh tumble (more for a harder hit) on top of what's left of its old spin
        float hard = fabsf(vn);
        q.spin = q.spin * 0.55f + frand2() * minf(hard, 500.0f) * 0.02f;
        q.bounces++;
        // blood on every bounce: a splash thrown off the surface, randomly over the half sphere facing away from it
        if (hard > 40) {
          int cnt = std::min(16, 4 + (int)(hard / 60));
          for (int i = 0; i < cnt; i++) {
            V3 d = norm(V3{frand2(), frand2(), frand2()} + V3{0, 0, 0.001f});
            if (dot(d, n) < 0) d = d - n * (2 * dot(d, n));
            float sp = 60 + frand() * (40 + minf(hard, 600.0f) * 0.5f);
            bloodPart(PT_BLOOD, hitP + n * 1.0f, d * sp, 0.4f + frand() * 0.4f, 0.2f, 1.1f);
          }
        }
        // settled: slow enough on something floor-like, or it has bounced around plenty
        if (n.z > 0.6f && (len(q.vel) < 50 || q.bounces > 10)) { q.rest = true; q.vel = {}; q.spin = 0; }
      } else q.c = np;
      q.ang += q.spin * dt;
      // the blood trail: a splat every few units travelled
      if (!q.rest && len(q.c - q.lastDrop) > DROP_EVERY) {
        bloodPart(PT_BLOOD, q.c, q.vel * 0.08f + V3{frand2(), frand2(), frand2()} * 25, 0.5f + frand() * 0.4f, 0.15f, 1.0f);
        q.lastDrop = q.c;
      }
    }
    float ca = cosf(q.ang), sa = sinf(q.ang);
    V3 a = q.axis;
    auto rot = [&](V3 v) { return v * ca + cross(a, v) * sa + a * (dot(a, v) * (1 - ca)); };
    for (size_t i = 0; i < q.lp.size(); i++) {
      V3 p = q.c + rot(q.lp[i]), n = rot(q.ln[i]);
      float k = 0.4f + 0.6f * fabsf(dot(n, norm(gCamPos - p)));
      float col[4] = {k, k, k, 1};
      pv(gW, p, n, col, MAT_EMIT, 0);
    }
  }
  }
}

// goochie's cartoon shock outline: while lasered (skeleton frames or not) the body is ringed by a jagged white
// zig-zag line. The silhouette comes from the skinned body (gSk from..to) as seen from the camera: the farthest
// vertex from the body's middle in each of 48 directions, padded out a little, then every segment broken into a
// zig-zag whose kinks jump to new random spots on every flicker step (F3 SKELETON FLICKER). Opaque white, unlit.
static void zapOutline(size_t from, size_t to, float t, int pi) {
  if (to <= from + 9) return;
  V3 c = {0, 0, 0};
  int nv = 0;
  for (size_t i = from; i < to; i += 3) { c += V3{gSk[i].p[0], gSk[i].p[1], gSk[i].p[2]}; nv++; }
  c = c * (1.0f / nv);
  V3 dir = c - gCamPos;
  float dist = len(dir);
  if (dist < 1) return;
  dir = dir * (1.0f / dist);
  V3 rt = cross(dir, V3{0, 0, 1});
  if (len(rt) < 1e-3f) rt = {1, 0, 0};
  rt = norm(rt);
  V3 up = cross(rt, dir);
  const int NB = 48;
  float r[NB];
  for (int b = 0; b < NB; b++) r[b] = -1;
  for (size_t i = from; i < to; i++) {
    V3 d = V3{gSk[i].p[0], gSk[i].p[1], gSk[i].p[2]} - c;
    float x = dot(d, rt), y = dot(d, up), rr = sqrtf(x * x + y * y);
    int b = (int)floorf((atan2f(y, x) / (2 * PI) + 0.5f) * NB) % NB;
    if (b < 0) b += NB;
    if (rr > r[b]) r[b] = rr;
  }
  // empty directions borrow from their neighbours; then a light smoothing so single fingers don't spike
  for (int pass = 0; pass < NB; pass++) {
    bool any = false;
    for (int b = 0; b < NB; b++)
      if (r[b] < 0) {
        float a = r[(b + NB - 1) % NB], z = r[(b + 1) % NB];
        if (a >= 0 || z >= 0) r[b] = a >= 0 && z >= 0 ? (a + z) * 0.5f : maxf(a, z);
        else any = true;
      }
    if (!any) break;
  }
  float sm[NB];
  for (int b = 0; b < NB; b++) sm[b] = maxf(r[b], (r[(b + NB - 1) % NB] + r[b] * 2 + r[(b + 1) % NB]) * 0.25f);
  (void)t;
  uint32_t s = zapStep() * 747796405u + (uint32_t)(pi + 1) * 2891336453u;
  auto rnd = [&]() { s = s * 1664525u + 1013904223u; return (s >> 8) * (1.0f / 16777216.0f); };
  // goochie: two separate zig-zag outlines, an inner and an outer one, both reshaped (new random kinks) every time
  // the skeleton flicker switches (zapStep). Each is a closed loop of big cartoon kinks, alternately out and in,
  // each at a jittered angle.
  // F3 CHARACTER ZIGZAG knobs (base.h): ring count, kinks (first ring; +8 per further ring), violence, thickness,
  // gap from the body, spacing between rings. Defaults give the old {22 kinks, pad 3, amp 4} / {30, 9, 6} pair.
  struct Ring { int nk; float pad, amp; };
  const int NR = std::max(0, std::min(6, gZapRings));
  if (NR == 0) return;
  Ring RINGS[6];
  for (int ri = 0; ri < NR; ri++)
    RINGS[ri] = {std::max(4, gZapKinks + 8 * ri), gZapGap + gZapSpacing * ri, (4.0f + 2.0f * ri) * gZapViolence};
  float jit = minf(0.95f, 0.6f * gZapViolence);
  // F3 ZIGZAG LINE / FILL: a palette colour, or PLAYER (your colour) / ENEMY (the enemy's), the defaults
  auto palCol = [pi](int i) -> const float* {
    if (i == ZAP_PAL_SHAFT) return P[pi == 0 ? 1 : 0].col;  // (the beam's colour: the shooter's)
    if (i == ZAP_PAL_PLAYER) return P[0].col;
    if (i == ZAP_PAL_ENEMY) return P[1].col;
    return ZAP_PAL[std::max(0, std::min(ZAP_NPAL - 1, i))].c;
  };
  const float* white = palCol(gZapLineCol);
  // goochie: filled black, behind the players but over the world (gZapBg, see vk.h): each ring's inside is a black
  // fan from the body's middle, all fills first, then the white lines on top
  static std::vector<V3> ringPts[6];
  const float* fc = palCol(gZapFillCol);
  const float black[4] = {fc[0], fc[1], fc[2], 1};
  V3 nrm = norm(gCamPos - c);
  for (int ri = 0; ri < NR; ri++) {
    const Ring& R = RINGS[ri];
    std::vector<V3>& pts = ringPts[ri];
    if (gZapAlgo == 1) {
      // F3 ZIGZAG SPIKES = BY ANGLE (OLD): kinks evenly by angle around the body's middle, pushed out radially
      float a0 = rnd() * 2 * PI / R.nk;
      pts.clear();
      for (int k = 0; k < R.nk; k++) {
        float a = a0 + (k + (rnd() - 0.5f) * jit) * 2 * PI / R.nk;
        float fb = (a / (2 * PI) + 0.5f) * NB;
        fb = fmodf(fb, (float)NB); if (fb < 0) fb += NB;
        int b0 = (int)fb % NB, b1 = (b0 + 1) % NB;
        float base = sm[b0] + (sm[b1] - sm[b0]) * (fb - floorf(fb));
        float rr = maxf(1.0f, base + R.pad + ((k & 1) ? -R.amp * 0.6f : R.amp) * (0.4f + 0.6f * rnd()));
        pts.push_back(c + rt * (cosf(a) * rr) + up * (sinf(a) * rr));
      }
      pts.push_back(pts[0]);
      pts.push_back(pts[1]);
      continue;
    }
    // goochie: spiky everywhere. The kinks used to be spaced evenly by angle around the body's middle, so where the
    // outline is far from it (the legs) they came out wide and blunt. Now the padded silhouette is traced as a
    // closed 2D curve (in the camera plane) and the kinks are spaced evenly along its length, each pushed along
    // the curve's own outward normal.
    const int NS = 192;
    float cx[NS + 1], cyy[NS + 1], cl[NS + 1];
    for (int i = 0; i < NS; i++) {
      float fb = (float)i * NB / NS;
      int b0 = (int)fb % NB, b1 = (b0 + 1) % NB;
      float base = maxf(1.0f, sm[b0] + (sm[b1] - sm[b0]) * (fb - floorf(fb)) + R.pad);
      float a = (fb / NB - 0.5f) * 2 * PI;
      cx[i] = cosf(a) * base; cyy[i] = sinf(a) * base;
    }
    cx[NS] = cx[0]; cyy[NS] = cyy[0];
    cl[0] = 0;
    for (int i = 0; i < NS; i++) cl[i + 1] = cl[i] + sqrtf((cx[i + 1] - cx[i]) * (cx[i + 1] - cx[i]) + (cyy[i + 1] - cyy[i]) * (cyy[i + 1] - cyy[i]));
    float L = cl[NS];
    pts.clear();
    if (L < 1) continue;
    float s0 = rnd() * L / R.nk;
    int seg = 0;
    for (int k = 0; k < R.nk; k++) {
      float sv = fmodf(s0 + (k + (rnd() - 0.5f) * jit) * L / R.nk + L, L);
      seg = 0;
      while (seg < NS - 1 && cl[seg + 1] < sv) seg++;
      float f = (sv - cl[seg]) / maxf(1e-4f, cl[seg + 1] - cl[seg]);
      float px = cx[seg] + (cx[seg + 1] - cx[seg]) * f, py = cyy[seg] + (cyy[seg + 1] - cyy[seg]) * f;
      float tx = cx[seg + 1] - cx[seg], ty = cyy[seg + 1] - cyy[seg], tl = sqrtf(tx * tx + ty * ty);
      float nx = tl > 1e-4f ? ty / tl : px, ny = tl > 1e-4f ? -tx / tl : py;
      if (nx * px + ny * py < 0) { nx = -nx; ny = -ny; }  // (outward: away from the middle)
      float off = ((k & 1) ? -R.amp * 0.6f : R.amp) * (0.4f + 0.6f * rnd());
      px += nx * off; py += ny * off;
      pts.push_back(c + rt * px + up * py);
    }
    pts.push_back(pts[0]);
    pts.push_back(pts[1]);  // (one past the start so the closing corner is joined)
  }
  for (int ri = 0; ri < NR && gZapFillCol != ZAP_PAL_NONE; ri++) {  // (FILL NONE: no fill)
    const std::vector<V3>& pts = ringPts[ri];
    for (size_t k = 0; k + 2 < pts.size(); k++) {
      pv(gZapBg, c, nrm, black, MAT_EMIT, 0); pv(gZapBg, pts[k], nrm, black, MAT_EMIT, 0); pv(gZapBg, pts[k + 1], nrm, black, MAT_EMIT, 0);
    }
  }
  // goochie: the lines look like the shaft's beam (game.h laserBeam): each segment broken into a few more points
  // that crackle (re-jittered every frame, like the bolt), drawn as a wide glow in the line colour with a thin
  // white-hot core, glow-blended (gZapFx, right after the fill, still behind the players). THICKNESS scales both.
  // (goochie, later: that beam look is now the LINE colour SHAFT, the default; any other colour is a plain solid
  //  line lying exactly on the path, no crackle)
  if (gZapLineCol == ZAP_PAL_NONE) return;  // (LINE NONE: no line)
  // F3 ZIGZAG LINE PATH: EVERY RING (a line on each ring) or FILL EDGE: one line around the outside of the whole
  // fill. The fill is fans from the middle, so along any ray from the middle it reaches the farthest ring edge the
  // ray crosses: the edge is traced at every ring corner's angle (so tips stay sharp) plus 256 even angles.
  static std::vector<std::vector<V3>> paths;
  paths.clear();
  if (gZapPath == 1) {
    struct P2 { float x, y; };
    static std::vector<P2> ed;  // edges as pairs
    static std::vector<float> angs;
    ed.clear(); angs.clear();
    for (int ri = 0; ri < NR; ri++) {
      const std::vector<V3>& pts = ringPts[ri];
      for (size_t k = 0; k + 2 < pts.size(); k++) {
        V3 a = pts[k] - c, b = pts[k + 1] - c;
        ed.push_back({dot(a, rt), dot(a, up)}); ed.push_back({dot(b, rt), dot(b, up)});
        angs.push_back(atan2f(dot(a, up), dot(a, rt)));
      }
    }
    for (int i = 0; i < 256; i++) angs.push_back(-PI + i * (2 * PI / 256));
    std::sort(angs.begin(), angs.end());
    paths.emplace_back();
    std::vector<V3>& out = paths.back();
    for (float th : angs) {
      float dx = cosf(th), dy = sinf(th), best = -1;
      for (size_t e = 0; e + 1 < ed.size(); e += 2) {
        float ex = ed[e + 1].x - ed[e].x, ey = ed[e + 1].y - ed[e].y;
        float den = dx * ey - dy * ex;
        if (fabsf(den) < 1e-6f) continue;
        float s = (ed[e].x * ey - ed[e].y * ex) / den;    // distance along the ray
        float t = (ed[e].x * dy - ed[e].y * dx) / den;    // position along the edge
        if (t >= -1e-4f && t <= 1.0001f && s > best) best = s;
      }
      if (best > 0) out.push_back(c + rt * (dx * best) + up * (dy * best));
    }
    if (out.size() < 3) return;
    out.push_back(out[0]);
    out.push_back(out[1]);
  } else {
    for (int ri = 0; ri < NR; ri++) if (ringPts[ri].size() >= 3) paths.push_back(ringPts[ri]);
  }
  if (gZapLineCol != ZAP_PAL_SHAFT) {
    float w = maxf(0.6f, dist * 0.0015f) * gZapThick;
    for (auto& pts : paths) ribbonSolid(pts.data(), (int)pts.size(), w, white, 0, &gZapBg);
    return;
  }
  // SHAFT: the beam (game.h laserBeam): each segment broken into a few more points that crackle (re-jittered every
  // frame, like the bolt), a wide glow in the shooter's colour with a thin white-hot core, glow-blended (gZapFx,
  // right after the fill, still behind the players). THICKNESS scales both.
  static std::vector<V3> crack;
  float glow[4] = {white[0], white[1], white[2], 1.3f}, core[4] = {1, 1, 1, 1.0f};
  for (auto& pts : paths) {
    crack.clear();
    size_t n = pts.size() - 1;  // (the last point repeats pts[1]: walk to it so the loop's corner joins)
    int sub = gZapPath == 1 ? 1 : 3;  // (the fill edge is already finely sampled)
    for (size_t k = 0; k < n; k++) {
      crack.push_back(pts[k]);
      for (int s = 1; s < sub; s++) {
        V3 p = pts[k] + (pts[k + 1] - pts[k]) * ((float)s / sub);
        crack.push_back(p + (rt * frand2() + up * frand2()) * (1.6f * gZapViolence));
      }
    }
    crack.push_back(pts[n]);
    ribbon(gZapFx, crack.data(), (int)crack.size(), 4.0f * gZapThick, 4.0f * gZapThick, glow, glow, true);
    ribbon(gZapFx, crack.data(), (int)crack.size(), 1.0f * gZapThick, 1.0f * gZapThick, core, core, true);
  }
}

// ---- drawing (2D, software) ---------------------------------------------------------------------------------------
struct SkView { float x, y, w, h; V3 right, up, dir, c; float sc; };
static inline void skProj(const SkView& v, V3 p, float& sx, float& sy, float& d) {
  V3 q = p - v.c;
  sx = v.x + v.w * 0.5f + dot(q, v.right) * v.sc;
  sy = v.y + v.h * 0.5f - dot(q, v.up) * v.sc;
  d = dot(q, v.dir);
}
struct SkPt { float x, y, c[4]; };
// a convex polygon clipped to the view's rectangle, laid down as a fan
static void skPoly(const SkView& v, const SkPt* in, int n) {
  SkPt a[16], b[16];
  int na = n;
  for (int i = 0; i < n; i++) a[i] = in[i];
  for (int e = 0; e < 4 && na; e++) {
    auto inside = [&](const SkPt& p) {
      return e == 0 ? p.x >= v.x : e == 1 ? p.x <= v.x + v.w : e == 2 ? p.y >= v.y : p.y <= v.y + v.h;
    };
    auto cut = [&](const SkPt& p, const SkPt& q) {
      float t = e == 0 ? (v.x - p.x) / (q.x - p.x) : e == 1 ? (v.x + v.w - p.x) / (q.x - p.x) : e == 2 ? (v.y - p.y) / (q.y - p.y) : (v.y + v.h - p.y) / (q.y - p.y);
      SkPt r;
      r.x = p.x + (q.x - p.x) * t; r.y = p.y + (q.y - p.y) * t;
      for (int k = 0; k < 4; k++) r.c[k] = p.c[k] + (q.c[k] - p.c[k]) * t;
      return r;
    };
    int nb = 0;
    for (int i = 0; i < na && nb < 14; i++) {
      const SkPt& p = a[i]; const SkPt& q = a[(i + 1) % na];
      bool ip = inside(p), iq = inside(q);
      if (ip) b[nb++] = p;
      if (ip != iq) b[nb++] = cut(p, q);
    }
    na = nb;
    for (int i = 0; i < nb; i++) a[i] = b[i];
  }
  V3 nrm = {0, 0, 1};
  for (int i = 1; i + 1 < na; i++) {
    pv(gUi, {a[0].x, a[0].y, 0}, nrm, a[0].c, -1, -1);
    pv(gUi, {a[i].x, a[i].y, 0}, nrm, a[i].c, -1, -1);
    pv(gUi, {a[i + 1].x, a[i + 1].y, 0}, nrm, a[i + 1].c, -1, -1);
  }
}
static void skLine(const SkView& v, float x0, float y0, float x1, float y1, float th, const float* c) {
  float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy);
  if (l < 1e-3f) return;
  float nx = -dy / l * th * 0.5f, ny = dx / l * th * 0.5f;
  SkPt q[4] = {{x0 + nx, y0 + ny, {c[0], c[1], c[2], c[3]}}, {x1 + nx, y1 + ny, {c[0], c[1], c[2], c[3]}},
               {x1 - nx, y1 - ny, {c[0], c[1], c[2], c[3]}}, {x0 - nx, y0 - ny, {c[0], c[1], c[2], c[3]}}};
  skPoly(v, q, 4);
}
static void skDot(const SkView& v, float x, float y, float r, const float* c) {
  SkPt q[4] = {{x - r, y - r, {c[0], c[1], c[2], c[3]}}, {x + r, y - r, {c[0], c[1], c[2], c[3]}},
               {x + r, y + r, {c[0], c[1], c[2], c[3]}}, {x - r, y + r, {c[0], c[1], c[2], c[3]}}};
  skPoly(v, q, 4);
}
struct SkTri { float d; SkPt p[3]; };
static size_t gSkVtxBudget = 330000;  // (the frame's vertex buffer holds 400k)
static void skTris(const SkView& v, std::vector<SkTri>& tris) {
  std::sort(tris.begin(), tris.end(), [](const SkTri& a, const SkTri& b) { return a.d > b.d; });
  for (auto& t : tris) {
    if (gUi.size() > gSkVtxBudget) break;
    skPoly(v, t.p, 3);
  }
}
// one view: the model (0 solid, 1 ghost, 2 off), the bone mesh (if mesh), every bone and joint; sel = selected joint
static void skDrawView(const SkView& v, int sel, int modelMode, bool mesh, float u) {
  static std::vector<SkTri> tris;
  auto addTri = [&](V3 a, V3 b, V3 c, V3 na, V3 nb, V3 nc, const float* ca, const float* cb, const float* cc, float alpha) {
    V3 nf = na + nb + nc;
    if (dot(nf, v.dir) > 0.05f * len(nf)) return;  // facing away
    SkTri t;
    float d0, d1, d2;
    skProj(v, a, t.p[0].x, t.p[0].y, d0); skProj(v, b, t.p[1].x, t.p[1].y, d1); skProj(v, c, t.p[2].x, t.p[2].y, d2);
    float x0 = minf(t.p[0].x, minf(t.p[1].x, t.p[2].x)), x1 = maxf(t.p[0].x, maxf(t.p[1].x, t.p[2].x));
    float y0 = minf(t.p[0].y, minf(t.p[1].y, t.p[2].y)), y1 = maxf(t.p[0].y, maxf(t.p[1].y, t.p[2].y));
    if (x1 < v.x || x0 > v.x + v.w || y1 < v.y || y0 > v.y + v.h) return;
    t.d = (d0 + d1 + d2) * (1.0f / 3);
    const V3 ns[3] = {na, nb, nc};
    const float* cs[3] = {ca, cb, cc};
    for (int k = 0; k < 3; k++) {
      float sh = 0.32f + 0.68f * maxf(0, -dot(norm(ns[k]), v.dir));
      for (int ch = 0; ch < 3; ch++) t.p[k].c[ch] = cs[k][ch] * sh;
      t.p[k].c[3] = alpha;
    }
    tris.push_back(t);
  };
  // the player model, bind pose
  const Model& m = gModel;
  if (modelMode != 2 && m.nv) {
    tris.clear();
    static const float clay[3] = {0.62f, 0.5f, 0.44f};
    for (uint32_t i = 0; i + 2 < m.ni; i += 3) {
      uint32_t ia = m.idx[i], ib = m.idx[i + 1], ic = m.idx[i + 2];
      auto P = [&](uint32_t k) { return V3{m.pos[k * 3], m.pos[k * 3 + 1], m.pos[k * 3 + 2]}; };
      auto N = [&](uint32_t k) { return V3{m.nrm[k * 3], m.nrm[k * 3 + 1], m.nrm[k * 3 + 2]}; };
      addTri(P(ia), P(ib), P(ic), N(ia), N(ib), N(ic), clay, clay, clay, modelMode == 1 ? 0.35f : 1.0f);
    }
    skTris(v, tris);
  }
  // the bone mesh over it (sorted among itself only), the selected joint's part tinted
  if (mesh && !gSkMI.empty()) {
    tris.clear();
    static std::vector<float> col;
    col.resize(gSkSP.size() * 3);
    for (size_t i = 0; i < gSkSP.size(); i++) {
      float w = 0;
      for (int k = 0; k < 4; k++) if (gSkMB[i * 4 + k] == sel) w += gSkMW[i * 4 + k];
      col[i * 3] = 0.93f + (1.0f - 0.93f) * w; col[i * 3 + 1] = 0.9f + (0.55f - 0.9f) * w; col[i * 3 + 2] = 0.8f + (0.15f - 0.8f) * w;
    }
    for (size_t i = 0; i + 2 < gSkMI.size(); i += 3) {
      uint32_t a = gSkMI[i], b = gSkMI[i + 1], c = gSkMI[i + 2];
      addTri(gSkSP[a], gSkSP[b], gSkSP[c], gSkSN[a], gSkSN[b], gSkSN[c], &col[a * 3], &col[b * 3], &col[c * 3], 1.0f);
    }
    skTris(v, tris);
  }
  // bones and joints (always on top)
  const float cBone[4] = {0.25f, 0.85f, 1.0f, 0.9f}, cSel[4] = {1.0f, 0.55f, 0.15f, 1}, cJoint[4] = {0.9f, 0.95f, 1.0f, 1};
  const float cTarget[4] = {1.0f, 0.15f, 0.2f, 1};
  for (size_t j = 0; j < gSkJ.size(); j++) {
    int p = gSkJ[j].parent;
    if (p < 0 || gSkJ[p].parent < 0) continue;  // (not from the GLB's root joint)
    float x0, y0, x1, y1, d;
    skProj(v, m34T(gSkJ[p].W), x0, y0, d); skProj(v, m34T(gSkJ[j].W), x1, y1, d);
    skLine(v, x0, y0, x1, y1, maxf(1, u * 0.75f), ((int)j == sel || p == sel) ? cSel : cBone);
  }
  for (size_t j = 0; j < gSkJ.size(); j++) {
    if (gSkJ[j].parent < 0) continue;
    float x, y, d;
    skProj(v, m34T(gSkJ[j].W), x, y, d);
    skDot(v, x, y, (int)j == sel ? 2.5f * u : 1.25f * u, (int)j == sel ? cSel : cJoint);
  }
  // where the selected joint's model bone is
  if (sel >= 0 && sel < (int)gSkJ.size() && gSkJ[sel].match >= 0) {
    float x, y, d;
    skProj(v, gSkel[gSkJ[sel].match].head, x, y, d);
    skLine(v, x - 4 * u, y, x + 4 * u, y, maxf(1, u * 0.75f), cTarget);
    skLine(v, x, y - 4 * u, x, y + 4 * u, maxf(1, u * 0.75f), cTarget);
  }
}
// the joint nearest a screen point (within r pixels), or -1
static int skPick(const SkView& v, float mx, float my, float r) {
  int best = -1; float bd = r * r;
  for (size_t j = 0; j < gSkJ.size(); j++) {
    if (gSkJ[j].parent < 0) continue;
    float x, y, d;
    skProj(v, m34T(gSkJ[j].W), x, y, d);
    float dd = (x - mx) * (x - mx) + (y - my) * (y - my);
    if (dd < bd) { bd = dd; best = (int)j; }
  }
  return best;
}
