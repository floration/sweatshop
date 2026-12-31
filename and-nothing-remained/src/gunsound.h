// gunsound.h - part of struct Audio: the shots, and how every sound is kept.
// The model is the late 90s, Half-Life and the first Counter-Strike: mono, 22050 Hz, 8 bit, short, dry, driven into clipping, most of it between 700 and 3500 Hz.
// A shot is two things one after the other: the bang (a pressure wave of about a millisecond, a crack of noise, a body of noise that closes quickly, all of it
// squared off by the clipper) and then, separately and after the clipper, the metal of the gun going back and forward.
struct Bq {   // the usual second order filter
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0; float run(float x) { const float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; }
    static Bq peak(float f, float q, float db) { const float A = powf(10, db / 40), w = 2 * PI * f / RATE, a = sinf(w) / (2 * q), c = cosf(w), n = 1 / (1 + a / A); Bq r; r.b0 = (1 + a * A) * n; r.b1 = -2 * c * n; r.b2 = (1 - a * A) * n; r.a1 = r.b1; r.a2 = (1 - a / A) * n; return r; }
    static Bq high(float f, float q) { const float w = 2 * PI * f / RATE, a = sinf(w) / (2 * q), c = cosf(w), n = 1 / (1 + a); Bq r; r.b0 = r.b2 = (1 + c) * .5f * n; r.b1 = -(1 + c) * n; r.a1 = -2 * c * n; r.a2 = (1 - a) * n; return r; } };
struct GunTone { int id; float secs, T, blast, crack, dec1, dec2, share, fc0, fc1, m1, g1, m2, g2, thump, drive, echo, ck0, ck1, ck, ckF; };
// T: the pressure wave in ms. dec1, dec2, share: how fast the body dies, in s, and how much of it dies the slow way. fc0, fc1: where the body's highs close from and to. m1..g2: the two peaks in the middle, Hz and dB. ck0, ck1: when the metal hits, back and forward; ck: how loud, ckF: how high
static const GunTone* tones(int& n) {
    static const GunTone T_[] = {
        //              secs   T     blast crack dec1   dec2  share fc0    fc1    m1    g1  m2    g2  thump drive echo  ck0    ck1    ck    ckF
        { S_GLOCK,     .40f, .55f, 1.0f, 1.1f, .013f, .045f, .16f,  9000, 2300, 1450,  5, 3000,  5, .35f, 3.4f, .22f, .056f, .092f, .30f, 2500 },
        { S_MOSSBERG,  .62f, 1.1f, 1.5f,  .9f, .034f, .100f, .28f,  7000, 1300,  760,  5, 1900,  5, .75f, 5.0f, .30f, 0,     0,     0,    0 },
        { S_MP5,       .30f, .50f,  .9f,  .9f, .011f, .036f, .14f,  8000, 2100, 1250,  6, 2600,  4, .35f, 3.2f, .18f, .044f, .064f, .30f, 2100 },
        { S_M24,       .80f, .90f, 1.6f, 1.5f, .027f, .130f, .24f, 12000, 1700,  900,  4, 2700,  6, .60f, 5.5f, .34f, 0,     0,     0,    0 },
        { S_COLT,      .42f, .65f, 1.3f, 1.4f, .015f, .055f, .17f, 12000, 2400, 1100,  5, 3300,  6, .40f, 5.0f, .24f, .050f, .070f, .32f, 2900 },
        { S_GLOCKS,    .28f, .80f,  .20f, .25f, .011f, .030f, .15f, 4200, 1100,  900,  4, 2200,  3, .30f, 1.6f, .06f, .048f, .084f, .50f, 2500 },
        { S_MP5S,      .24f, .80f,  .18f, .25f, .010f, .026f, .12f, 3800, 1000,  800,  4, 2000,  3, .28f, 1.6f, .05f, .040f, .062f, .50f, 2100 } };
    n = sizeof T_ / sizeof T_[0]; return T_; }
void clack(std::vector<float>& s, float at, float gain, float f, float dec) {   // metal on metal: a tick of noise and a few tones that don't fit together
    const float R_[4] = { 1, 1.483f, 2.17f, 2.93f }, G_[4] = { .50f, .42f, .30f, .18f }; const size_t a = (size_t)(at * RATE); float lo = 0;
    for (size_t i = a; i < s.size(); i++) { const float t = (i - a) / (float)RATE; if (t * dec > 9) break; float x = n(); lo += (x - lo) * .22f; float v = (x - lo) * .9f * expf(-t * dec * 2.2f); for (int k = 0; k < 4; k++) v += sinf(2 * PI * f * R_[k] * t + k) * G_[k] * expf(-t * dec * (1 + .35f * k)); s[i] += v * gain * tmin(1.0f, t * 5000); } }
void slide(std::vector<float>& s, float from, float to, float gain, float tone) {   // something runs along its rail, with a rattle in it
    float a = 0, b = 0; for (size_t i = (size_t)(from * RATE), e = tmin((size_t)(to * RATE), s.size()), i0 = i; i < e; i++) { const float q = (i - i0) / (float)(e - i0), x = n(); a += (x - a) * tone; b += (a - b) * tone * .3f; s[i] += (a - b) * gain * sinf(PI * sqrtf(q)) * (.7f + .3f * sinf(i * 2 * PI * 170 / RATE)); } }
void level(std::vector<float>& s) { float pk = 1e-6f; for (float x : s) pk = tmax(pk, fabsf(x)); const size_t m = s.size(); for (size_t i = 0; i < m; i++) s[i] *= tmin(1.0f, (m - i) / 400.0f) / pk; }
void shotSound(const GunTone& g) {
    std::vector<float>& s = raw[g.id]; const size_t N_ = (size_t)(g.secs * RATE); s.assign(N_, 0); float lo = 0, lo2 = 0, cr = 0; double ph = 0;
    for (size_t i = 0; i < N_; i++) {
        const float t = i / (float)RATE, u = t * 1000 / g.T, x = n(); float v = u < 9 ? (1 - u) * expf(-u * .9f) * g.blast * 1.6f : 0;   // the pressure wave: over, then under, then gone
        cr += (x - cr) * .5f; v += (x - cr) * expf(-t / .0016f) * g.crack * 1.5f;                                          // the crack
        const float fc = g.fc1 + (g.fc0 - g.fc1) * expf(-t / (g.dec1 * .8f)), k = 1 - expf(-2 * PI * fc / RATE); lo += (x - lo) * k; lo2 += (lo - lo2) * k; v += lo2 * 1.9f * ((1 - g.share) * expf(-t / g.dec1) + g.share * expf(-t / g.dec2));   // the body
        ph += (105 + 150 * expf(-t / .012f)) / RATE; v += sinf((float)(2 * PI * fmod(ph, 1))) * expf(-t / (g.dec1 * 1.2f)) * g.thump; s[i] = v; }   // a knock under it, not a boom
    if (g.echo > 0) { const std::vector<float> dry = s; const float D_[3] = { .0113f, .0197f, .0318f }, E_[3] = { 1, .62f, .38f }; for (int k = 0; k < 3; k++) { const size_t d = (size_t)(D_[k] * RATE); float f = 0; for (size_t i = d; i < N_; i++) { f += (dry[i - d] - f) * (.45f - .1f * k); s[i] += f * g.echo * E_[k]; } } }   // the ground and the nearest wall. No room
    Bq h1 = Bq::high(95, .7f), h2 = Bq::high(70, .7f), p1 = Bq::peak(g.m1, .9f, g.g1), p2 = Bq::peak(g.m2, 1.0f, g.g2), mud = Bq::peak(300, .9f, -4); float pk = 1e-6f;
    for (float& x : s) { x = p2.run(p1.run(mud.run(h2.run(h1.run(x))))); pk = tmax(pk, fabsf(x)); }
    for (size_t i = 0; i < N_; i++) { const float t = i / (float)RATE; float x = s[i] / pk * g.drive * (1 + 1.1f * expf(-t / .003f)); x = tanhf(x) * 1.12f; s[i] = clampf(x, -.92f, .92f); }   // the first three milliseconds are pushed hardest: they come out square
    if (g.drive > 2) { const size_t gate = (size_t)(N_ * .55f); for (size_t i = gate; i < N_; i++) s[i] *= 1 - (i - gate) / (float)(N_ - gate); }
    if (g.ck > 0) { clack(s, g.ck0, g.ck, g.ckF, 210); clack(s, g.ck1, g.ck * .85f, g.ckF * .74f, 170); }
    level(s); }
void metal() {   // everything else guns do
    auto put = [&](int id, float secs, auto f) { raw[id].assign((size_t)(secs * RATE), 0); f(raw[id]); level(raw[id]); };
    put(S_BOLT, .60f, [&](std::vector<float>& s) { clack(s, 0, .7f, 2300, 150); slide(s, .10f, .19f, 1.2f, .45f); clack(s, .19f, 1.0f, 1500, 120); slide(s, .30f, .39f, 1.2f, .55f); clack(s, .39f, 1.1f, 1700, 130); clack(s, .48f, .8f, 2600, 170); });
    put(S_PUMP, .42f, [&](std::vector<float>& s) { slide(s, 0, .08f, 1.6f, .35f); clack(s, .075f, 1.1f, 980, 90); clack(s, .088f, .6f, 1900, 150); slide(s, .17f, .25f, 1.6f, .45f); clack(s, .25f, 1.3f, 1250, 95); clack(s, .262f, .6f, 2400, 160); });
    put(S_MAGOUT, .26f, [&](std::vector<float>& s) { clack(s, 0, .8f, 2400, 190); slide(s, .02f, .12f, .9f, .4f); clack(s, .12f, .5f, 900, 110); });
    put(S_MAGIN, .30f, [&](std::vector<float>& s) { slide(s, 0, .07f, .8f, .4f); clack(s, .07f, 1.0f, 820, 100); clack(s, .16f, .9f, 2100, 160); });
    put(S_DRY, .09f, [&](std::vector<float>& s) { clack(s, 0, 1.0f, 3100, 260); clack(s, .018f, .4f, 2200, 300); }); }
// ---- the way it was kept: fewer samples, fewer bits. The mixer doesn't smooth over the steps between them either, no more than theirs did
int srate = 22050, keptAs = -1;
void encode(int how) {   // KEEP_NAME in props.h: 22050 Hz 8 bit, 22050 Hz 16 bit, 11025 Hz 8 bit
    if (how == keptAs || raw[0].empty()) return; EnterCriticalSection(&cs); voices.clear(); keptAs = how; const int D = how == 2 ? 4 : 2, H = 8 * D; const float steps = how == 1 ? 32767.0f : 127.0f; srate = RATE / D;
    std::vector<float> h(H * 2 + 1); float sum = 0; for (int i = -H; i <= H; i++) { const float x = PI * i / D * .96f; h[i + H] = (i ? sinf(x) / x : 1) * (.5f + .5f * cosf(PI * i / (H + 1.0f))); sum += h[i + H]; }
    for (int id = 0; id < S_COUNT; id++) { const std::vector<float>& a = raw[id]; std::vector<float>& b = snd[id]; b.assign(a.size() / D, 0); float pk = 1e-6f; for (size_t i = 0; i < b.size(); i++) { float v = 0; for (int k = -H; k <= H; k++) { const long long q = (long long)(i * D) + k; if (q >= 0 && q < (long long)a.size()) v += a[(size_t)q] * h[k + H]; } b[i] = v / sum; pk = tmax(pk, fabsf(b[i])); } const float hot = (id >= S_GLOCK && id <= S_COLT && id != S_GLOCKS && id != S_MP5S) ? 1.45f : 1; for (float& x : b) x = floorf(clampf(x / pk * hot, -1, 1) * steps + .5f) / steps; }   /* the shots are recorded too loud, like theirs were: they clip once more */
    LeaveCriticalSection(&cs); }
