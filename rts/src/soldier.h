// soldier.h - the soldiers are murk's drowned infantry (cowl, blank visor plate, two lamps for eyes, rags), rebuilt
// from the same boxes and tapers as murk/src/meshes.h and posed with the same rig as murk's poseSoldier. Each action
// (idle, run, fire, prone fire, die, explode) is baked at startup for 8 directions into small sprites by a tiny
// 4x supersampled rasterizer, so in game they are plain sprite animations locked to 8 facings.
#pragma once

struct SV { float x, y, z; };
static inline SV S3(float x, float y, float z) { return {x, y, z}; }
static inline SV operator+(SV a, SV b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline SV operator-(SV a, SV b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline SV operator-(SV a) { return {-a.x, -a.y, -a.z}; }
static inline SV operator*(SV a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static inline float sdot(SV a, SV b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline SV scross(SV a, SV b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static inline float slen(SV a) { return sqrtf(sdot(a, a)); }
static inline SV snorm(SV a) { float l = slen(a); return l > 1e-7f ? a * (1 / l) : a; }
static inline SV smix(SV a, SV b, float t) { return a + (b - a) * t; }
static inline SV srotAxis(SV v, SV k, float a) { float c = cosf(a), s = sinf(a); return v * c + scross(k, v) * s + k * (sdot(k, v) * (1 - c)); }
static inline float sclamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

struct SX { SV x, y, z, t; };
static inline SV smul(const SX& m, SV v) { return m.t + m.x * v.x + m.y * v.y + m.z * v.z; }
static inline SV srot(const SX& m, SV v) { return m.x * v.x + m.y * v.y + m.z * v.z; }
static inline SX sident(SV t) { return {S3(1, 0, 0), S3(0, 1, 0), S3(0, 0, 1), t}; }

// ---------------------------------------------------------------- meshes ----------------------------------------------------------------
struct STri { SV a, b, c, n, col; bool glow; };
enum { SM_PELVIS, SM_TORSO, SM_CLOAK, SM_HEAD, SM_UARM, SM_LARM, SM_THIGH, SM_SHIN, SM_RIFLE, SM_PISTOL, SM_SKULL, SM_BONE, SM_COUNT };
static std::vector<STri> g_smesh[2][SM_COUNT];

struct SMB {
  std::vector<STri>* out = nullptr; SV col = {.2f, .2f, .2f}; bool glow = false; u32 r = 1234567;
  void mat(float R, float G, float B) { col = S3(R, G, B); }
  void matv(SV c, float s = 1) { col = c * s; }
  void gun(float R, float G, float B) { col = S3(fminf(1, R * 2.4f), fminf(1, G * 2.4f), fminf(1, B * 2.4f)); }  // murk's guns are lit by a torch; here they sit in daylight
  float rr(float a, float b) { r = r * 1664525u + 1013904223u; return a + (b - a) * ((r >> 8) / 16777216.0f); }
  void tri(SV a, SV b, SV c, SV o) { SV n = snorm(scross(b - a, c - a)); if (sdot(n, o) < 0) n = -n; out->push_back({a, b, c, n, col, glow}); }
  void quad(SV a, SV b, SV c, SV d, SV o) { tri(a, b, c, o); tri(a, c, d, o); }
  void hex(const SV* p) {
    SV m = S3(0, 0, 0);
    for (int i = 0; i < 8; i++) m = m + p[i] * 0.125f;
    static const int f[6][4] = {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}};
    for (int i = 0; i < 6; i++) { SV c = (p[f[i][0]] + p[f[i][1]] + p[f[i][2]] + p[f[i][3]]) * 0.25f; quad(p[f[i][0]], p[f[i][1]], p[f[i][2]], p[f[i][3]], c - m); }
  }
  void box(float x0, float y0, float z0, float x1, float y1, float z1) {
    SV p[8] = {S3(x0, y0, z0), S3(x1, y0, z0), S3(x1, y0, z1), S3(x0, y0, z1), S3(x0, y1, z0), S3(x1, y1, z0), S3(x1, y1, z1), S3(x0, y1, z1)};
    hex(p);
  }
  void taper(SV a, float ax, float az, SV b, float bx, float bz) {
    SV p[8] = {a + S3(-ax, 0, -az), a + S3(ax, 0, -az), a + S3(ax, 0, az), a + S3(-ax, 0, az), b + S3(-bx, 0, -bz), b + S3(bx, 0, -bz), b + S3(bx, 0, bz), b + S3(-bx, 0, bz)};
    hex(p);
  }
  void cyl(SV a, SV b, float ra, float rb, int n, bool caps = true) {
    SV d = snorm(b - a), u = snorm(scross(fabsf(d.y) < 0.9f ? S3(0, 1, 0) : S3(1, 0, 0), d)), w = scross(d, u);
    for (int i = 0; i < n; i++) {
      float t0 = 6.2831853f * i / n, t1 = 6.2831853f * (i + 1) / n;
      SV o0 = u * cosf(t0) + w * sinf(t0), o1 = u * cosf(t1) + w * sinf(t1);
      quad(a + o0 * ra, a + o1 * ra, b + o1 * rb, b + o0 * rb, o0 + o1);
      if (caps) { tri(a, a + o0 * ra, a + o1 * ra, -d); tri(b, b + o0 * rb, b + o1 * rb, d); }
    }
  }
  void begin(int team, int m) { out = &g_smesh[team][m]; out->clear(); glow = false; }
};

static void buildSoldierMeshes(int team) {
  // murk's palette is lit by fog and a torch; brightened here for daylight, with the cloth in the team colour
  const SV cloth = team ? S3(.82f, .22f, .17f) : S3(.22f, .42f, .88f);
  const SV plate = S3(.70f, .71f, .68f), strap = S3(.50f, .37f, .24f), dark = S3(.20f, .20f, .23f);
  const SV eye = team ? S3(1, .30f, .14f) : S3(.60f, .95f, 1);
  SMB b;
  b.begin(team, SM_PELVIS);
  b.matv(cloth); b.taper(S3(0, -.10f, 0), .13f, .10f, S3(0, .10f, 0), .17f, .115f);
  b.matv(strap); b.box(-.185f, .045f, -.13f, .185f, .105f, .13f);
  b.mat(plate.x * .8f, plate.y * .75f, plate.z * .6f);
  b.box(-.17f, -.06f, -.175f, -.06f, .06f, -.12f); b.box(.05f, -.05f, -.17f, .15f, .06f, -.12f); b.box(.17f, -.10f, -.06f, .235f, .05f, .07f); b.box(-.225f, -.07f, -.05f, -.17f, .05f, .08f);
  b.begin(team, SM_TORSO);
  b.matv(cloth); b.taper(S3(0, 0, 0), .155f, .105f, S3(0, .30f, 0), .205f, .135f); b.taper(S3(0, .30f, 0), .205f, .135f, S3(0, .50f, .01f), .13f, .10f);
  b.matv(plate); b.taper(S3(0, .12f, -.125f), .12f, .035f, S3(0, .41f, -.135f), .155f, .03f); b.taper(S3(0, .10f, .13f), .13f, .05f, S3(0, .42f, .145f), .15f, .045f);
  b.matv(strap); b.box(-.135f, .07f, -.195f, -.045f, .19f, -.15f); b.box(-.035f, .07f, -.195f, .045f, .19f, -.15f); b.box(.055f, .07f, -.195f, .135f, .19f, -.15f);
  b.matv(plate, .95f); b.taper(S3(-.235f, .30f, 0), .075f, .10f, S3(-.205f, .47f, 0), .055f, .075f); b.taper(S3(.235f, .30f, 0), .075f, .10f, S3(.205f, .47f, 0), .055f, .075f);
  b.matv(cloth, .85f); b.taper(S3(0, .43f, 0), .155f, .135f, S3(0, .56f, .01f), .105f, .105f);
  b.matv(dark); b.cyl(S3(-.09f, .14f, .215f), S3(-.09f, .40f, .215f), .05f, .05f, 6); b.cyl(S3(.09f, .14f, .215f), S3(.09f, .40f, .215f), .05f, .05f, 6);
  b.begin(team, SM_HEAD);
  b.matv(cloth, .9f);
  b.taper(S3(0, -.02f, .02f), .115f, .115f, S3(0, .15f, .02f), .128f, .135f); b.taper(S3(0, .15f, .02f), .128f, .135f, S3(0, .265f, .045f), .062f, .075f);
  { SV a = S3(-.128f, .155f, -.115f), c2 = S3(.128f, .155f, -.115f), c = S3(0, .262f, -.145f); b.tri(a, c2, c, S3(0, 1, -.4f)); b.tri(a, c, S3(-.062f, .265f, -.03f), S3(-1, 1, 0)); b.tri(c2, c, S3(.062f, .265f, -.03f), S3(1, 1, 0)); }
  b.matv(plate, 1.05f); b.taper(S3(0, -.01f, -.105f), .055f, .03f, S3(0, .10f, -.125f), .088f, .03f); b.taper(S3(0, .10f, -.125f), .088f, .03f, S3(0, .20f, -.11f), .08f, .03f);
  b.matv(dark); b.cyl(S3(.045f, .035f, -.13f), S3(.075f, .005f, -.205f), .036f, .040f, 6);
  for (int s = -1; s <= 1; s += 2) {
    b.matv(dark); b.cyl(S3(s * .040f, .118f, -.145f), S3(s * .041f, .118f, -.168f), .030f, .031f, 6);
    b.glow = true; b.matv(eye); b.cyl(S3(s * .041f, .118f, -.160f), S3(s * .041f, .118f, -.172f), .023f, .019f, 6); b.glow = false;
  }
  b.begin(team, SM_UARM); b.matv(cloth); b.taper(S3(0, -.28f, 0), .045f, .05f, S3(0, .03f, 0), .062f, .065f);
  b.begin(team, SM_LARM);
  b.matv(plate, .9f); b.taper(S3(0, -.23f, 0), .042f, .045f, S3(0, .02f, 0), .055f, .058f);
  b.matv(dark, 1.3f); b.taper(S3(0, -.34f, -.005f), .032f, .045f, S3(0, -.23f, 0), .04f, .045f);
  b.begin(team, SM_THIGH); b.matv(cloth, .95f); b.taper(S3(0, -.43f, 0), .066f, .072f, S3(0, .05f, 0), .092f, .10f); b.matv(plate); b.taper(S3(0, -.30f, -.085f), .05f, .02f, S3(0, -.08f, -.10f), .065f, .02f);
  b.begin(team, SM_SHIN);
  b.matv(plate, .9f); b.taper(S3(0, -.06f, -.065f), .062f, .04f, S3(0, .06f, -.07f), .05f, .03f);
  b.matv(cloth, .8f); b.taper(S3(0, -.38f, 0), .055f, .06f, S3(0, .02f, 0), .065f, .07f);
  b.mat(dark.x * 1.1f, dark.y * 1.05f, dark.z); b.taper(S3(0, -.46f, -.045f), .06f, .135f, S3(0, -.35f, -.01f), .058f, .08f);
  b.begin(team, SM_CLOAK); b.r = 77;  // ragged strips hanging off the shoulders
  for (int i = 0; i < 15; i++) {
    float a = -2.1f + 4.2f * i / 14.0f, x = sinf(a) * .22f, z = cosf(a) * .17f + .03f, L = b.rr(.45f, .85f) * (fabsf(a) < 1.3f ? 1.0f : .55f), w = b.rr(.03f, .055f), sh = b.rr(.65f, 1.15f);
    b.matv(smix(cloth, S3(.40f, .40f, .34f), .3f), sh * .85f);
    SV t = S3(x * .55f, .50f, z * .6f), o = S3(sinf(a), .2f, cosf(a)), s = S3(cosf(a), 0, -sinf(a)) * w, m = S3(x * 1.25f, .50f - L * .45f, z * 1.35f), e = S3(x * b.rr(1.1f, 1.5f), .50f - L, z * b.rr(1.3f, 1.7f));
    b.quad(t - s, t + s, m + s * 1.2f, m - s * 1.2f, o); b.tri(m - s * 1.2f, m + s * 1.2f, e, o);
  }
  {
    const SV bone = S3(.78f, .74f, .64f), gore = S3(.55f, .06f, .05f);
    b.begin(team, SM_SKULL); b.matv(bone);
    b.taper(S3(0, -.02f, .01f), .085f, .095f, S3(0, .09f, .015f), .105f, .115f); b.taper(S3(0, .09f, .015f), .105f, .115f, S3(0, .17f, .03f), .06f, .07f);
    b.taper(S3(0, -.10f, -.06f), .05f, .03f, S3(0, -.02f, -.07f), .075f, .035f);
    b.mat(.08f, .06f, .06f); for (int s = -1; s <= 1; s += 2) b.box(s * .045f - .022f, .015f, -.105f, s * .045f + .022f, .055f, -.085f);
    b.matv(gore); b.taper(S3(0, -.12f, .02f), .04f, .04f, S3(0, -.06f, .03f), .06f, .06f);
    b.begin(team, SM_BONE); b.matv(bone); b.cyl(S3(0, -.16f, 0), S3(0, .16f, 0), .018f, .016f, 5);
    b.box(-.04f, .14f, -.03f, .04f, .2f, .03f); b.box(-.035f, -.2f, -.03f, .035f, -.14f, .03f);
    b.matv(gore); b.box(-.025f, .03f, -.025f, .025f, .09f, .025f);
  }
  // weapons: origin at the grip, muzzle toward -z
  b.begin(team, SM_RIFLE);
  b.gun(.115f, .118f, .12f); b.box(-.024f, -.015f, -.30f, .024f, .065f, .16f);
  b.gun(.16f, .135f, .10f); b.taper(S3(0, -.15f, .02f), .018f, .026f, S3(0, -.01f, -.01f), .02f, .03f);
  b.gun(.15f, .13f, .10f); { SV p[8] = {S3(-.02f, -.085f, .16f), S3(.02f, -.085f, .16f), S3(.02f, -.13f, .43f), S3(-.02f, -.13f, .43f), S3(-.02f, .05f, .16f), S3(.02f, .05f, .16f), S3(.02f, .04f, .43f), S3(-.02f, .04f, .43f)}; b.hex(p); }
  b.gun(.06f, .06f, .062f); b.box(-.022f, -.135f, .43f, .022f, .05f, .455f); b.box(-.017f, -.11f, -.20f, .017f, -.015f, -.10f);
  b.gun(.19f, .19f, .185f); b.box(-.027f, -.005f, -.62f, .027f, .058f, -.30f);
  b.gun(.13f, .13f, .135f); b.cyl(S3(0, .03f, -.62f), S3(0, .03f, -.98f), .013f, .012f, 6); b.cyl(S3(0, .03f, -.95f), S3(0, .03f, -1.07f), .024f, .024f, 6);
  b.gun(.10f, .105f, .105f); b.box(-.03f, .085f, -.20f, .03f, .155f, .03f); b.cyl(S3(0, .12f, -.20f), S3(0, .12f, -.30f), .036f, .044f, 8);
  b.begin(team, SM_PISTOL);
  b.gun(.15f, .15f, .155f); b.box(-.013f, .005f, -.075f, .013f, .058f, .035f);
  b.gun(.17f, .17f, .175f); b.cyl(S3(0, .045f, -.075f), S3(0, .045f, -.195f), .012f, .012f, 8); b.box(-.009f, .022f, -.19f, .009f, .036f, -.075f);
  b.gun(.13f, .13f, .135f); b.cyl(S3(0, .033f, -.068f), S3(0, .033f, -.002f), .031f, .031f, 6);
  { SV p[8] = {S3(-.016f, -.115f, .03f), S3(.016f, -.115f, .03f), S3(.016f, -.115f, .085f), S3(-.016f, -.115f, .085f), S3(-.014f, .008f, -.005f), S3(.014f, .008f, -.005f), S3(.014f, .008f, .04f), S3(-.014f, .008f, .04f)}; b.gun(.20f, .12f, .065f); b.hex(p); }
}

// ---------------------------------------------------------------- posing ----------------------------------------------------------------
enum { ACT_IDLE, ACT_RUN, ACT_FIRE, ACT_PRONE, ACT_DIE, ACT_EXPLODE, ACT_COUNT };
static const int ACT_FRAMES[ACT_COUNT] = {2, 6, 2, 2, 6, 6};
static const int ACT_MAXF = 6;

struct SPart { int m; SX x; };
struct SPose { SPart p[18]; int n = 0; SV muzzle; bool flash = false; void add(int m, const SX& x) { if (n < 18) { p[n].m = m; p[n].x = x; n++; } } };

static SV sbend(SV a, SV& c, float l1, float l2, SV pole) {
  SV d = c - a; float L = slen(d), mx = (l1 + l2) * 0.999f; SV u = snorm(d);
  if (L > mx) { c = a + u * mx; L = mx; }
  L = fmaxf(L, fabsf(l1 - l2) + .01f);
  float x = (l1 * l1 - l2 * l2 + L * L) / (2 * L), h = sqrtf(fmaxf(0.0f, l1 * l1 - x * x));
  SV p = snorm(pole - u * sdot(pole, u));
  return a + u * x + p * h;
}
static SX slimb(SV a, SV b, SV front) { SX m; m.y = snorm(a - b); m.x = snorm(scross(m.y, -front)); m.z = scross(m.x, m.y); m.t = a; return m; }

// Poses in murk's space: x right, y up, facing -z, feet at the origin, metres.
static void poseSoldier(int act, int fr, bool rifle, bool cloak, SPose& o) {
  o.n = 0; o.flash = false;
  const float PI_ = 3.14159265f;
  bool runA = act == ACT_RUN;
  float prone = act == ACT_PRONE ? 1.0f : 0.0f;
  static const float FALL[6] = {.12f, .38f, .66f, .9f, 1, 1};
  float fall = act == ACT_DIE ? FALL[fr] : 0.0f;
  float kick = ((act == ACT_FIRE || act == ACT_PRONE) && fr == 1) ? 1.0f : 0.0f;
  float phase = runA ? fr * 2 * PI_ / 6 : 0, sp = runA ? 6.0f : 0, run = runA ? 1.0f : 0;
  float stride = runA ? .46f : 0, bob = runA ? fabsf(sinf(phase)) * .035f : 0;
  SV vl = S3(0, 0, -1);
  SV pel = smix(S3(0, .92f, .02f), S3(0, .15f, .74f), prone); pel.y += bob * (1 - prone);
  SV up = snorm(smix(S3(0, 1, -.10f - run * .25f), S3(0, .20f, -1), prone));
  if (fall > 0) up = snorm(smix(up, S3(.12f, 1, .10f), fall));
  float tw = -.45f * (1 - fall) * (rifle ? 1.0f : .15f) * (1 - prone * .7f);
  SX T; T.y = up; { SV tx = S3(cosf(tw), 0, sinf(tw)); T.x = snorm(tx - up * sdot(tx, up)); } T.z = scross(T.x, T.y); T.t = pel + up * .06f;
  SX P = T; P.t = pel; P.x = S3(1, 0, 0); P.z = snorm(scross(P.x, P.y)); P.x = scross(P.y, P.z);
  o.add(SM_PELVIS, P); o.add(SM_TORSO, T); if (cloak) o.add(SM_CLOAK, T);
  SX H = sident(smul(T, S3(0, .54f, 0)));
  if (act == ACT_IDLE && fr == 1) { H.x = srotAxis(H.x, S3(0, 1, 0), .4f); H.z = srotAxis(H.z, S3(0, 1, 0), .4f); }
  if (fall > 0) { SX h2 = T; h2.t = H.t; h2.x = srotAxis(T.x, T.y, .6f * fall); h2.z = srotAxis(T.z, T.y, .6f * fall); H = h2; }
  o.add(SM_HEAD, H);
  for (int k = 0; k < 2; k++) {
    float sd = k ? 1.0f : -1.0f, ph = phase + k * PI_;
    SV hip = smul(P, S3(sd * .095f, -.04f, 0));
    SV ft = S3(sd * .12f, .03f, .02f) + vl * (cosf(ph) * stride) + S3(0, fmaxf(0.0f, -sinf(ph)) * (.10f + run * .22f) * fminf(1.0f, sp * .6f), 0);
    SV pn = S3(sd * .17f, .07f, 1.55f);
    ft = smix(ft, pn, prone);
    if (fall > 0) ft = smix(ft, S3(sd * .2f, .05f, sd * .12f), fall);
    SV pole = smix(S3(sd * .15f, .1f, -1), S3(sd * .6f, -.4f, -.3f), prone);
    SV kn = sbend(hip, ft, .43f, .44f, pole);
    SV ff = snorm(smix(S3(0, 0, -1), S3(sd * .3f, -1, 0), prone));
    o.add(SM_THIGH, slimb(hip, kn, ff)); o.add(SM_SHIN, slimb(kn, ft, ff));
  }
  SV look = S3(0, 0, -1);
  SX G = sident(S3(0, 0, 0));
  SV sh = H.t + G.x * .085f - S3(0, .045f, 0);
  float down = run * .75f + (act == ACT_IDLE ? .3f : 0);
  SV gp = rifle ? sh + look * (.27f - .07f * kick) - G.y * .06f : H.t + look * (.50f - .08f * kick) + G.x * .03f + G.y * .05f;
  if (down > 0) {
    SV ax = G.x; G.y = srotAxis(G.y, ax, -down); G.z = srotAxis(G.z, ax, -down); gp = gp - S3(0, .22f * down, 0);
    if (rifle && run > 0) { SV a2 = S3(0, 1, 0); float q = run * .7f; G.x = srotAxis(G.x, a2, q); G.y = srotAxis(G.y, a2, q); G.z = srotAxis(G.z, a2, q); }
  }
  G.t = gp;
  if (fall > 0) { G.t = S3(.42f, .55f * (1 - fall) + .06f, -.12f); G.x = S3(0, -1, 0) * fall + S3(1, 0, 0) * (1 - fall); G.x = snorm(G.x); G.y = snorm(scross(S3(0, 0, 1), G.x)); G.z = scross(G.x, G.y); }
  o.muzzle = smul(G, rifle ? S3(0, .03f, -1.08f) : S3(0, .04f, -.19f));
  o.flash = kick > 0;
  o.add(rifle ? SM_RIFLE : SM_PISTOL, G);
  for (int k = 0; k < 2; k++) {
    float sd = k ? 1.0f : -1.0f;
    SV a = smul(T, S3(sd * .215f, .42f, 0)), h;
    if (fall > 0) h = smul(T, S3(sd * .48f, .05f + .25f * k, -.12f));
    else if (rifle) h = smul(G, k ? S3(0, -.07f, .03f) : S3(-.01f, -.035f, -.27f));
    else h = smul(G, k ? S3(.01f, -.07f, .05f) : S3(-.025f, -.075f, .045f));
    SV e = sbend(a, h, .28f, .30f, S3(sd * .7f, -1, .25f));
    o.add(SM_UARM, slimb(a, e, look)); o.add(SM_LARM, slimb(e, h, look));
  }
  if (fall > 0) {  // the whole man tips over backwards about his heels and comes to rest on his back
    SV ax = S3(1, 0, 0); float an = PI_ * .5f * fall, lift = .13f * fall;
    for (int i = 0; i < o.n; i++) {
      SX& m = o.p[i].x;
      m.x = srotAxis(m.x, ax, an); m.y = srotAxis(m.y, ax, an); m.z = srotAxis(m.z, ax, an); m.t = srotAxis(m.t, ax, an); m.t.y += lift;
    }
    o.muzzle = srotAxis(o.muzzle, ax, an);
  }
}

// Explode: the standing man flies apart. Each piece gets a throw and a spin, then lies where it lands.
static void poseExplode(int fr, bool rifle, bool cloak, u32 seed, SPose& o, SV* blood, int& nb) {
  static const float TT[6] = {.05f, .18f, .34f, .52f, .74f, 1.0f};
  float t = TT[fr];
  SPose b; poseSoldier(ACT_FIRE, 0, rifle, cloak, b);
  o.n = 0; o.flash = false;
  SMB r; r.r = seed;
  SV cen = S3(0, 1.0f, 0);
  auto fly = [&](int m, SX x) {
    SV h = S3(x.t.x + r.rr(-.5f, .5f), 0, x.t.z + r.rr(-.5f, .5f)); h = snorm(h);
    SV v = h * r.rr(.6f, 1.6f) + S3(0, r.rr(1.0f, 2.6f), 0);
    SV ax = snorm(S3(r.rr(-1, 1), r.rr(-1, 1), r.rr(-1, 1)));
    float w = r.rr(6, 14);
    float y0 = x.t.y, vy = v.y, tl = (vy + sqrtf(vy * vy + 2 * 9.8f * fmaxf(0.0f, y0 - .06f))) / 9.8f;  // when it lands
    float tt = fminf(t, tl), an = w * tt;
    SX q = x;
    q.x = srotAxis(x.x, ax, an); q.y = srotAxis(x.y, ax, an); q.z = srotAxis(x.z, ax, an);
    q.t = x.t + S3(v.x, 0, v.z) * tt; q.t.y = fmaxf(.06f, y0 + vy * tt - 4.9f * tt * tt);
    o.add(m, q);
  };
  for (int i = 0; i < b.n; i++) {
    int m = b.p[i].m;
    if (m == SM_CLOAK) continue;
    if (m == SM_HEAD) { fly(SM_SKULL, b.p[i].x); continue; }
    fly(m, b.p[i].x);
  }
  fly(SM_BONE, sident(cen)); fly(SM_BONE, sident(cen + S3(0, .3f, 0)));
  nb = 0;
  if (fr < 4) {
    SMB q; q.r = seed * 7 + 3;
    for (int i = 0; i < 14; i++) {
      SV v = S3(q.rr(-2.4f, 2.4f), q.rr(.5f, 3.5f), q.rr(-2.4f, 2.4f));
      SV p = cen + v * (t * 1.3f); p.y -= 4.9f * t * t; if (p.y < .02f) p.y = .02f;
      blood[nb++] = p;
    }
  }
}

// ---------------------------------------------------------------- baking ----------------------------------------------------------------
static const int BW = 64, BH = 56, BFX = 32, BFY = 40, BSS = 4, BSW = BW * BSS, BSH = BH * BSS;
static float g_bz[BSW * BSH]; static u32 g_bc[BSW * BSH]; static u8 g_bg[BSW * BSH];
struct USpr { Spr s; int ox, oy; };
static USpr g_usp[2][3][ACT_COUNT][8][ACT_MAXF];
static float g_sK = 0.236f;          // cells per metre for the trooper, solved so he stands 16 px tall
static const float TYPE_SCALE[3] = {1.0f, 1.12f, 0.95f};
static int g_sprH[3], g_sprW[3];
static float g_muzzleZ[3][2], g_muzzleF[3][2];

static void rasterTri(float x0, float y0, float z0, float x1, float y1, float z1, float x2, float y2, float z2, u32 c, bool glow) {
  float area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
  if (fabsf(area) < 1e-6f) return;
  int minx = (int)floorf(fminf(x0, fminf(x1, x2))), maxx = (int)ceilf(fmaxf(x0, fmaxf(x1, x2)));
  int miny = (int)floorf(fminf(y0, fminf(y1, y2))), maxy = (int)ceilf(fmaxf(y0, fmaxf(y1, y2)));
  if (minx < 0) minx = 0;
  if (miny < 0) miny = 0;
  if (maxx > BSW - 1) maxx = BSW - 1;
  if (maxy > BSH - 1) maxy = BSH - 1;
  float ia = 1 / area;
  for (int y = miny; y <= maxy; y++)
    for (int x = minx; x <= maxx; x++) {
      float px = x + .5f, py = y + .5f;
      float w0 = ((x1 - px) * (y2 - py) - (x2 - px) * (y1 - py)) * ia;
      float w1 = ((x2 - px) * (y0 - py) - (x0 - px) * (y2 - py)) * ia;
      float w2 = 1 - w0 - w1;
      if (w0 < 0 || w1 < 0 || w2 < 0) continue;
      float z = w0 * z0 + w1 * z1 + w2 * z2;
      int i = y * BSW + x;
      if (z <= g_bz[i]) continue;
      g_bz[i] = z; g_bc[i] = c; g_bg[i] = glow;
    }
}

// Renders a pose into a BW x BH sprite (feet at BFX,BFY) facing direction dir (0..7, 45 degree steps in map space).
static void bakePose(const SPose& o, int team, float K, int dir, std::vector<u32>& px, const SV* blood, int nb) {
  for (int i = 0; i < BSW * BSH; i++) { g_bz[i] = -1e9f; g_bc[i] = 0; g_bg[i] = 0; }
  float th = dir * 0.785398f;
  float fx = cosf(th), fy = sinf(th), rx = fy, ry = -fx;  // forward and right on the map (z up)
  SV L = snorm(S3(-0.55f, -0.25f, 0.8f));
  auto toW = [&](SV p, float& wx, float& wy, float& wz) {
    float fw = -p.z, rt = p.x;
    wx = (fx * fw + rx * rt) * K; wy = (fy * fw + ry * rt) * K; wz = p.y * K;
  };
  for (int pi = 0; pi < o.n; pi++) {
    const SX& X = o.p[pi].x;
    for (const STri& t : g_smesh[team][o.p[pi].m]) {
      SV q[3] = {smul(X, t.a), smul(X, t.b), smul(X, t.c)};
      float sx[3], sy[3], sz[3];
      for (int k = 0; k < 3; k++) {
        float wx, wy, wz; toW(q[k], wx, wy, wz);
        sx[k] = (BFX + (wx - wy) * 32) * BSS; sy[k] = (BFY + (wx + wy) * 16 - wz * 32) * BSS; sz[k] = wx + wy + wz;
      }
      SV n = srot(X, t.n);
      float nx = fx * -n.z + rx * n.x, ny = fy * -n.z + ry * n.x, nz = n.y;
      float sh = t.glow ? 1.0f : 0.62f + 0.62f * fmaxf(0.0f, nx * L.x + ny * L.y + nz * L.z);
      u32 c = rgba((int)fminf(255, t.col.x * sh * 255), (int)fminf(255, t.col.y * sh * 255), (int)fminf(255, t.col.z * sh * 255));
      rasterTri(sx[0], sy[0], sz[0], sx[1], sy[1], sz[1], sx[2], sy[2], sz[2], c, t.glow);
    }
  }
  // downsample: a pixel is solid when enough of it is covered; lamp eyes win any pixel they touch
  std::vector<u32> o2(BW * BH, 0);
  for (int y = 0; y < BH; y++)
    for (int x = 0; x < BW; x++) {
      int r = 0, g = 0, b = 0, k = 0, gl = 0; u32 glc = 0;
      for (int j = 0; j < BSS; j++)
        for (int i = 0; i < BSS; i++) {
          int s = (y * BSS + j) * BSW + x * BSS + i;
          if (g_bz[s] <= -1e8f) continue;
          u32 c = g_bc[s]; r += c & 255; g += c >> 8 & 255; b += c >> 16 & 255; k++;
          if (g_bg[s]) { gl++; glc = c; }
        }
      if (gl) o2[y * BW + x] = glc;
      else if (k * 16 >= BSS * BSS * 5) o2[y * BW + x] = rgba(r / k, g / k, b / k);
    }
  // blood droplets and muzzle flash, straight onto pixels
  auto proj = [&](SV p, int& ix, int& iy) {
    float wx, wy, wz; toW(p, wx, wy, wz);
    ix = (int)floorf(BFX + (wx - wy) * 32); iy = (int)floorf(BFY + (wx + wy) * 16 - wz * 32);
  };
  for (int i = 0; i < nb; i++) {
    int ix, iy; proj(blood[i], ix, iy);
    if (ix >= 0 && iy >= 0 && ix < BW && iy < BH) o2[iy * BW + ix] = rgba(150 + (i * 37) % 60, 12, 16);
  }
  if (o.flash) {
    int ix, iy; proj(o.muzzle, ix, iy);
    static const int D[5][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int k = 0; k < 5; k++) {
      int X = ix + D[k][0], Y = iy + D[k][1];
      if (X >= 0 && Y >= 0 && X < BW && Y < BH) o2[Y * BW + X] = k ? rgba(255, 196, 70) : rgba(255, 252, 215);
    }
  }
  // dark outline
  px = o2;
  for (int y = 0; y < BH; y++)
    for (int x = 0; x < BW; x++) {
      if (o2[y * BW + x] >> 24) continue;
      bool nb2 = (x > 0 && o2[y * BW + x - 1] >> 24) || (x < BW - 1 && o2[y * BW + x + 1] >> 24) || (y > 0 && o2[(y - 1) * BW + x] >> 24) || (y < BH - 1 && o2[(y + 1) * BW + x] >> 24);
      if (nb2) px[y * BW + x] = rgba(14, 12, 16);
    }
}

static bool spriteBox(const std::vector<u32>& px, int& x0, int& y0, int& x1, int& y1) {
  x0 = BW; y0 = BH; x1 = -1; y1 = -1;
  for (int y = 0; y < BH; y++)
    for (int x = 0; x < BW; x++)
      if (px[y * BW + x] >> 24) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
  return x1 >= 0;
}

static void makeSoldierSprites() {
  buildSoldierMeshes(0); buildSoldierMeshes(1);
  std::vector<u32> px;
  // solve the scale: the trooper, idle and facing the camera, stands 16 px tall including his outline
  for (int it = 0; it < 4; it++) {
    SPose o; poseSoldier(ACT_IDLE, 0, true, true, o);
    bakePose(o, 0, g_sK, 1, px, nullptr, 0);
    int x0, y0, x1, y1; spriteBox(px, x0, y0, x1, y1);
    int h = y1 - y0 + 1;
    if (h == 16) break;
    g_sK *= 14.0f / (float)(h - 2);
  }
  for (int type = 0; type < 3; type++) {
    bool rifle = type != UT_RUNNER, cloak = type != UT_RUNNER;
    float K = g_sK * TYPE_SCALE[type];
    for (int pr = 0; pr < 2; pr++) {
      SPose o; poseSoldier(pr ? ACT_PRONE : ACT_FIRE, 0, rifle, cloak, o);
      g_muzzleZ[type][pr] = o.muzzle.y * K; g_muzzleF[type][pr] = -o.muzzle.z * K;
    }
    for (int team = 0; team < 2; team++)
      for (int act = 0; act < ACT_COUNT; act++)
        for (int dir = 0; dir < 8; dir++)
          for (int fr = 0; fr < ACT_FRAMES[act]; fr++) {
            SPose o; SV blood[32]; int nb = 0;
            if (act == ACT_EXPLODE) poseExplode(fr, rifle, cloak, 9001 + type * 31 + dir * 7, o, blood, nb);
            else poseSoldier(act, fr, rifle, cloak, o);
            bakePose(o, team, K, dir, px, blood, nb);
            int x0, y0, x1, y1;
            USpr& u = g_usp[team][type][act][dir][fr];
            if (!spriteBox(px, x0, y0, x1, y1)) { x0 = y0 = 0; x1 = y1 = 0; }
            int w = x1 - x0 + 1, h = y1 - y0 + 1;
            std::vector<u32> cut((size_t)w * h);
            for (int y = 0; y < h; y++) memcpy(&cut[(size_t)y * w], &px[(size_t)(y0 + y) * BW + x0], (size_t)w * 4);
            u.s = atlasPut(cut.data(), w, h); u.ox = x0 - BFX; u.oy = y0 - BFY;
            if (act == ACT_IDLE && team == 0) { g_sprH[type] = std::max(g_sprH[type], h); g_sprW[type] = std::max(g_sprW[type], w); }
          }
  }
}
