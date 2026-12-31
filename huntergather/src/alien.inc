// alien.inc - included inside struct Game: the visitor. Whoever has taken a few pictures with the telescope sees something green jump around between the stars. After a
// picture of it the saucer lands on the green in the new quarter, and Ollo stays there on vacation. For finds, never for money, he turns the good tools into his kind of tools.
enum { AL_NONE, AL_SEEN /* the picture was taken, it is on its way */, AL_HERE }; enum { UP_NET, UP_ROD, UP_SHOVEL, UP_PICK, UP_CAM, UP_DET, UP_BIKE, UPS };
struct UpDef { const char *name, *line, *from, *why; int tool, wing, want, icon; };
static const UpDef& up(int u) {
    static const UpDef U[UPS] = {
        { "Pull Net", "Bugs come to the net. It reaches six meters, so nothing hears you.", "wide net", "Plants stand still all day and nobody thanks them. I would like to thank five.", T_NET, W_PLANTS, 5, IC_ANET },
        { "Calling Rod", "Fish come from far away, do not nibble, and hold on for a long time.", "strong rod", "Bugs! Six legs, and they still never arrive anywhere. Five, please.", T_ROD, W_BUGS, 5, IC_AROD },
        { "Twin Shovel", "One dig on a cross, two finds. I cannot explain it without a third hand.", "good shovel", "You sell rocks here. At home they are the government. Bring me five.", T_SHOVEL, W_ROCKS, 5, IC_ASHOVEL },
        { "Humming Pickaxe", "One hit and any rock opens. Ask the rock first, if you have time.", "steel pickaxe", "Five fossils. I think I went to school with one of them.", T_PICK, W_FOSSILS, 5, IC_APICK },
        { "Noon Camera", "It brings its own light. Every photo counts as taken at the right time.", "zoom camera", "Old pots and coins, five of them. My mother collects things with holes.", T_CAM, W_ARTIFACTS, 5, IC_ACAM },
        { "Seeing Detector", "Shows a light over everything that is buried, from far away.", "metal detector", "I would like five things from the sea. I came all this way and did not pack a towel.", T_DET, W_SEA, 5, IC_ADET },
        { "Hover Disc", "Faster than the bicycle, and it does not mind mud. Please do not look down.", "bicycle", "Five oddities. Nobody here knows what they are for. I do, and I will not tell.", -1, W_ODD, 5, IC_HOVER },
    }; return U[u];
}
static constexpr float JOB_MIN = 240, HOP = 30, SAUCER = 10.0f, SMALL = 0.80f /* how big he is */, HOVER_SPEED = 10.4f; static const int PADS = 4, OLLO = 24;
int alState = AL_NONE, ufoStars = 0, alJob = -1 /* what he works on */, alSel = 0, alGiven[UPS] = {}, alLine = 0, upShown = 0, pull = -1 /* the bug on its way into the pull net */, ufoHop0 = 0; float alLeft = 0 /* game minutes until it is ready */, alOut = 0; bool hover = false, alMet = false, ufoTold = false, beamMap = false, alienSet = false;
Folk ollo = {}; std::string olloSays; vec3 ufoAt = {}, campAt = {}, padAt[PADS] = {}; int mUfo = 0, mUfoLegs = 0, mUfoCamp = 0, mUfoPad = 0, mHover = 0;

void alienInit() {
    const Pt& q = P->pt("ufo"); ufoAt = V(q.x, P->ground(q.x, q.z), q.z); for (int i = 0; i < 12; i++) { const float a = i * PI / 6; ufoAt.y = tmax(ufoAt.y, P->ground(q.x + 1.7f * cosf(a), q.z + 1.7f * sinf(a)) - 0.02f); } campAt = V(q.x + 1.9f, 0, q.z - 3.5f); campAt.y = P->ground(campAt.x, campAt.z); for (int i = 0; i < PADS; i++) { padAt[i] = V(q.x + 3.75f + i * 1.02f, 0, q.z + (i & 1 ? 0.16f : -0.12f)); padAt[i].y = P->ground(padAt[i].x, padAt[i].z); }
    mUfo = P->model("ufo"); mUfoLegs = P->model("ufolegs"); mUfoCamp = P->model("ufocamp"); mUfoPad = P->model("ufopad"); mHover = P->model("hover"); alienSet = true;
}
void clearAlien() { alState = AL_NONE; ufoStars = 0; alJob = pull = -1; alSel = alLine = 0; memset(alGiven, 0, sizeof alGiven); alLeft = alOut = 0; hover = alMet = ufoTold = beamMap = false; ollo = Folk(); ollo.who = OLLO; }
void allAlien() { alState = AL_HERE; alMet = true; ufoStars = 3; alJob = -1; for (int u = 0; u < UPS; u++) { alGiven[u] = up(u).want; if (up(u).tool >= 0) lvl[up(u).tool] = upTop(u); } hover = ride[RIDE_BIKE] = true; olloHome(); }

// ------------------------------------------------------------------ up in the sky. It hangs still for a while and then jumps somewhere else
bool ufoUp() const { return alState == AL_NONE && scopeLvl > 0 && skyCount() >= 3; }
int hopNow() const { return (int)floorf(time / HOP); }
float hopAz(int n) const { return PI + ((dice(n * 17 + 5) >> 7 & 1023) / 1023.0f - 0.5f) * 1.3f; }
float hopAlt(int n) const { return 0.62f + 0.36f * ((dice(n * 29 + 11) >> 7 & 1023) / 1023.0f); }
vec3 ufoDir() const { const int n = hopNow(); const float s = time - n * HOP, k = smooth(0, 0.8f, s); return lookTo(lerpf(hopAz(n - 1) + 0.0006f * HOP, hopAz(n), k) + 0.0006f * s, lerpf(hopAlt(n - 1), hopAlt(n), k)); }
bool takeUfo(int stars) {      // called when the shutter closes. False: it was gone before that
    if (hopNow() != ufoHop0) { toast("It jumped away. Try again", IC_UFO); play(S_NO); return false; } ufoStars = tmax(ufoStars, stars); if (alState == AL_NONE) { alState = AL_SEEN; alOut = 0; play(S_UFO, 0.6f, 1.3f); toast("It stopped. I think it saw you, too", IC_UFO); } saveWait = tmin(saveWait, 1.0f); return true;
}

// ------------------------------------------------------------------ the landing. Any button skips it
void startLanding() { setAct(A_SAUCER); biking = false; speed = 0; fade = 1; play(S_UFO, 0.9f); }
void endLanding() { if (alState != AL_HERE) { alState = AL_HERE; housesLit(); olloHome(); ollo.wait = 9; } if (dist2(pos, ufoAt) < 4.8f) { const vec3 d = pos - ufoAt; const float l = hypotf(d.x, d.z); pos = ufoAt + (l > 0.1f ? V(d.x / l, 0, d.z / l) : V(0, 0, 1)) * 4.9f; pos.y = footing(pos.x, pos.z, P->ground(pos.x, pos.z) + 0.3f); } setAct(A_NONE); fade = 1; look = pos; cdNow = cd; toast("Something landed in the north of town", IC_UFO); save(); }
vec3 saucerAt(float t) const {
    const vec3 H = ufoAt + V(0, 6.0f, 0); if (t < 3) { const float k = 1 - powf(1 - t / 3, 3); return mix(ufoAt + V(-46, 30, -30), H, k) + V(0, 2.4f * sinf(k * PI), 9 * sinf(k * PI)); }
    if (t < 4.6f) { const float s = (t - 3) / 1.6f; return H + V(0.9f * sinf(s * 2 * PI) * (1 - s), 0.25f * sinf(s * 4 * PI) * (1 - s), 0); } return mix(H, ufoAt, smooth(4.6f, 7.0f, t));
}
void updateLanding(const In& in, float dt) {
    auto past = [&](float t) { return at >= t && at - dt < t; }; if (past(2.6f)) play(S_UFO, 0.6f, 0.8f); if (past(4.5f)) play(S_UFO, 0.8f, 0.6f); if (past(6.95f)) { play(S_PLACE); play(S_DIG, 0.7f, 0.8f); for (int i = 0; i < 10; i++) { const float a = i * PI / 5; puff(ufoAt + V(2.2f * cosf(a), 0.1f, 2.2f * sinf(a)), V(0.80f, 0.86f, 0.62f), 3, 1.4f, 7); } } if (past(8.0f)) { play(S_ZAP); for (int k = 0; k < 3; k++) play(S_TALK, 0.5f, rnd(1.4f, 1.8f)); }
    if (at > SAUCER || (at > 0.7f && (in.act || in.use || in.esc || in.back))) endLanding();
}
void landingCam() { const vec3 s = saucerAt(at); camP = ufoAt + V(10.6f, 2.6f, 5.6f); camP.y = tmax(camP.y, P->ground(camP.x, camP.z) + 1.2f); const vec3 to = mix(ufoAt + V(0, 1.7f, 0), s + V(0, 0.8f, 0), 0.92f * smooth(7.2f, 5.2f, at)); aimAt(to); look = to; lens = 0.36f; focusNow = tmax(4.0f, dot(mix(ufoAt, ufoAt + V(3.75f, 0, 1.25f), smooth(7.7f, 8.4f, at)) - camP, ff)); }

// ------------------------------------------------------------------ living here
void olloHome() { ollo = Folk(); ollo.who = OLLO; ollo.p = ufoAt + V(3.75f, 0, 1.25f); ollo.p.y = P->ground(ollo.p.x, ollo.p.z); ollo.yaw = PI / 2; ollo.wait = 3; ollo.dir = 1; }
bool nearUfo(vec3 p) const { if (!alienSet) return false; if (dist2(p, ufoAt) < 5.0f || dist2(p, campAt) < 2.2f) return true; for (const vec3& q : padAt) if (dist2(p, q) < 1.1f) return true; return false; }
void pushAlien(vec3& p, float rad, int pl) const {
    if (alState != AL_HERE || pl != P_TOWN || !alienSet) return; auto round_ = [&](float x, float z, float r) { const float dx = p.x - x, dz = p.z - z, R = r + rad, d = hypotf(dx, dz); if (d < R && d > 0.001f) { p.x = x + dx / d * R; p.z = z + dz / d * R; } };
    round_(ufoAt.x, ufoAt.z, 2.15f); round_(ufoAt.x + 2.45f, ufoAt.z, 0.50f); round_(campAt.x, campAt.z, 0.20f); const Mat C = campMat(); const vec3 a = mPt(C, V(0.95f, 0, 0)), b = mPt(C, V(-0.62f, 0, 0)); round_(a.x, a.z, 0.46f); round_(b.x, b.z, 0.30f);
}
Mat campMat() const { return mT(campAt) * mY(0.75f); }
void updateAlien(float dt) {
    if (alState == AL_SEEN && alienSet) { const bool can = started && !trial && !inside && isIsle(pos) == P_TOWN && menu == M_NONE && act == A_NONE && !fadeTo; alOut = can ? alOut + dt : 0; if (alOut > 2.2f) startLanding(); return; }
    if (alState != AL_HERE) return; Folk& f = ollo; f.say = tmax(0.0f, f.say - dt); if (inside || isIsle(pos) != P_TOWN) return; if (dist2(f.p, pos) < 2.4f && f.wait < 1) f.wait = 1; if (f.wait > 0) { f.wait -= dt; f.speed = damp(f.speed, 0, 10, dt); if (f.say > 0 || dist2(f.p, pos) < 3.4f) f.yaw = dampAngle(f.yaw, angOf(pos - f.p), 6, dt); return; }
    static const float W[6][2] = { { 3.75f, 1.25f }, { 5.6f, 1.9f }, { 6.9f, 1.3f }, { 4.4f, 3.2f }, { 2.0f, 4.0f }, { 3.6f, 2.2f } }; const vec3 to = ufoAt + V(W[f.at][0], 0, W[f.at][1]); if (dist2(f.p, to) < 0.35f || f.stuck > 2) { f.stuck = 0; f.at = rndi(6); f.wait = rnd(2, 9); return; } const float ph = f.phase; strideTo(f, to, 0.85f, false, dt); f.phase = ph + f.speed / SMALL * dt * PI / stepLength(f.speed / SMALL);
}
void alienAdvance(float minutes) {      // time passes, also while one sleeps
    if (ufoUp() && started && !trial && canLook(clock)) { if (!ufoTold) { ufoTold = true; toast("Odd lights over the town tonight. Look through the telescope", IC_SCOPE); } } else if (!darkAt(clock)) ufoTold = false;
    if (alJob >= 0 && alLeft > 0 && (alLeft -= minutes) <= 0) { alLeft = 0; toast("Ollo has something for you", up(alJob).icon); play(S_ZAP, 0.6f); saveWait = tmin(saveWait, 1.0f); }
}

// ------------------------------------------------------------------ what he makes
static int upTop(int u) { return u == UP_DET ? 2 : 3; }
bool upOwned(int u) const { return u == UP_BIKE ? hover : lvl[up(u).tool] >= upTop(u); }
bool upBase(int u) const { return u == UP_BIKE ? ride[RIDE_BIKE] : lvl[up(u).tool] == upTop(u) - 1; }      // one has the tool it is made from
int upCount() const { int n = 0; for (int u = 0; u < UPS; u++) n += upOwned(u); return n; }
bool upReady() const { return alJob >= 0 && alLeft <= 0; }
bool alienTool(int t) const { return t != T_DART && t > 0 && lvl[t] >= (t == T_DET ? 2 : 3); }
int litNow(int item) const { return lvl[T_CAM] >= 3 || goodLight(item); }      // the noon camera is always right
bool beams() const { return alState == AL_HERE && upCount() > 0; }      // after the first one he also lets one use the beam of the saucer
bool alienGive(int slot) {
    const int u = alSel; if (slot < 0 || slot >= (int)bag.size() || alState != AL_HERE) return false; if (upOwned(u) || !upBase(u) || alJob >= 0) { olloSays = alJob >= 0 ? "One thing at a time. I only have these two hands with me." : upOwned(u) ? "You have that one. A second one would only talk to the first." : std::string("I need your ") + up(u).from + " for that. Buy it at the stall, I like the stripes."; play(S_NO); return false; }
    const int it = bag[slot]; if (it == CRUST) { play(S_NO); toast(UNKNOWN_CRUST, CRUST); return false; } if (wingOf(it) != up(u).wing) { play(S_NO); toast((std::string("He wants something for the wing: ") + WING[up(u).wing].name).c_str(), it); return false; } bag.erase(bag.begin() + slot); if (!have(it)) qual[it] = 0; const int more = up(u).want - ++alGiven[u]; play(S_PLACE); play(S_YES);
    if (more > 0) { static const char* T[3] = { "Thank you. It is smaller than in the brochure.", "Oh, this one is warm. Is it supposed to be warm?", "Beautiful. I will declare it at customs." }; olloSays = T[(more + u) % 3]; } else { alJob = u; alLeft = JOB_MIN; olloSays = std::string("That is all. Keep your ") + up(u).from + " for now, I only need to look at it very hard. Come back in four hours."; play(S_ZAP, 0.7f); } saveWait = tmin(saveWait, 1.0f); return true;
}
void collectUp() {
    if (!upReady()) return; const int u = alJob; alJob = -1; alGiven[u] = up(u).want; upShown = u; if (u == UP_BIKE) { hover = true; biking = !inside; } else { lvl[up(u).tool] = upTop(u); tool = up(u).tool; } setAct(A_GIFT); speed = 0; play(S_NEW); play(S_ZAP, 0.6f); puff(pos + V(0, 1.0f, 0), V(0.55f, 1.0f, 0.70f), 24, 1.8f, 6); for (int k = 0; k < 4; k++) play(S_TALK, 0.5f, rnd(1.4f, 1.8f)); ollo.say = 9; ollo.wait = 9; olloSays = upCount() == 1 ? "There. And since you are nice: ask me for the beam. It takes you anywhere you have been before." : "There. It hums a little. That is how you know it likes you."; save();
}
void talkOllo() {
    static const char* L[8] = { "I came for the photos. You were the only one who waved.", "Your sun is lovely. Ours has a queue.", "I have been to eleven planets. This is the only one with a potato on display.", "I tried the pond. It is very wet, all the way down.", "The baker gave me bread. I am wearing it now, under the hat.", "People ask if I come in peace. I come in sandals.", "I sent home a picture of a goose. They have evacuated two cities.", "I am leaving on Sunday. Which one is up to me." };
    turnTo(ollo.p); ollo.wait = tmax(ollo.wait, 4.0f); for (int k = 0; k < 4; k++) play(S_TALK, 0.6f, rnd(1.4f, 1.85f)); if (upReady()) { collectUp(); return; } if (!alMet) { alMet = true; olloSays = "Hello. You took my picture, and I was not ready. I am Ollo, I am on vacation. Your tools are very old. May I?"; saveWait = tmin(saveWait, 1.0f); } else if (alJob >= 0) olloSays = "Nearly. It is thinking about it."; else olloSays = L[alLine++ % 8]; for (int u = 0; u < UPS; u++) if (upBase(u) && !upBase(alSel)) alSel = u; menu = M_ALIEN;
}
template<class F> void alienOffers(F offer) const { const int pl = isIsle(pos); if (pl == P_TOWN && alState == AL_HERE) offer(G_ALIEN, 0, ollo.p, 1.6f, 1.75f, 0.25f, upReady() ? std::string("Take it: ") + up(alJob).name : alMet ? std::string("Talk to Ollo") : std::string("Talk to the visitor")); if (pl != P_TOWN && via == RIDE_UFO) offer(G_TRIP, RIDE_UFO, getIn(RIDE_UFO, pl), 1.9f, 1.4f, 0, "Beam back to town"); }
bool alienGoal(std::string& s, vec3* where, int* icon) const {
    if (ufoUp() && canLook(clock)) { if (!inside) { const Pt& d = P->pt("door"); *where = V(d.x, d.y + 2.6f, d.z); *icon = IC_SCOPE; } s = "Something odd is in the sky tonight. Look through the telescope"; return true; } if (alState == AL_SEEN) { s = inside ? "It is coming down. Go outside and look" : "Something is coming down over the town"; return true; } if (alState != AL_HERE || (alMet && !upReady())) return false;
    if (!inside) { *where = ollo.p + V(0, 2.5f, 0); *icon = alMet ? up(alJob).icon : IC_UFO; } s = alMet ? "Ollo has something for you" : "Somebody landed on the green in the north of town. Say hello"; return true;
}
int beamTo(int i) const { return i != isIsle(pos) && i != P_CAVE && (seen >> i & 1) && (i != P_REEF || ride[RIDE_DIVE]) ? (int)RIDE_UFO : -1; }

// ------------------------------------------------------------------ drawing. Everything of his is drawn with fade 42: whatever is painted in his green shines by itself
static void column(FrameDesc& f, vec3 p, float h, float size, float k) { const int n = tmax(3, (int)(h / (size * 0.55f))); for (int i = 0; i < n && f.glints.size() < 156; i++) { Glint g = {}; g.p = p + V(0, h * (i + 0.5f) / n, 0); g.size = size; g.r = 0.36f; g.g = 1.0f; g.b = 0.60f; g.k = k * (1 - 0.75f * i / n); g.frame = 4; f.glints.push_back(g); } }
void drawAlien(FrameDesc& f, int pl, float pulse) const {
    if (!alienSet) return; auto& d = f.draws; if (alienTool(T_DET) && detecting()) for (const Buried& b : buried) if (b.pl == pl && dist2(b.p, pos) < 34) column(f, b.p, 3.2f, 0.30f, 0.42f + 0.12f * sinf(time * 4 + b.p.x));
    if (via == RIDE_UFO && pl > P_TOWN) { const vec3 p = getIn(RIDE_UFO, pl); d.push_back({ mUfoPad, mT(p + V(0, 0.01f, 0)), 0, 0, 0, 42 }); if (act != A_LEAVE) column(f, p, 2.6f, 0.42f, 0.22f + 0.06f * sinf(time * 3)); } if (act == A_LEAVE && tripBy == RIDE_UFO) column(f, V(pos.x, P->ground(pos.x, pos.z), pos.z), 7.0f, 0.95f, 0.55f * smooth(0, 0.5f, at));
    if (pl > P_ISLE || (alState != AL_HERE && act != A_SAUCER)) return; const bool lands = act == A_SAUCER; const float t = lands ? at : 99, leg = smooth(4.9f, 6.6f, t), camp = smooth(7.6f, 8.4f, t); const vec3 s = lands ? saucerAt(t) : ufoAt; const float roll = lands ? 0.34f * smooth(3.2f, 2.0f, t) * smooth(0, 0.4f, t) + 0.09f * sinf(t * 5) * smooth(7.0f, 5.5f, t) : 0;
    const Mat U = mT(s) * mZ(-roll) * mY(PI / 2); d.push_back({ mUfo, U * (lands && t < 6.9f ? mY(t * 1.2f) : mT(0, 0, 0)), 0, 0, 0, 43 }); /* 43: like 42, and the peephole opens in it */ if (leg > 0.02f) { Mat G = U; if (lands) { G.t = G.t + V(0, 0.75f * (1 - leg), 0); G.y = G.y * leg; } d.push_back({ mUfoLegs, G, 0, 0, 0, 42 }); }
    if (lands && t > 3.2f && t < 8.6f) column(f, V(ufoAt.x, ufoAt.y, ufoAt.z), tmax(0.8f, s.y - ufoAt.y + 0.6f), 1.5f, 0.42f * smooth(3.2f, 4.2f, t) * smooth(8.6f, 7.4f, t)); if (camp > 0.02f) d.push_back({ mUfoCamp, campMat() * mS(camp), 0, 0, 0, 42 }); for (int i = 0; i < PADS; i++) { const float k = smooth(7.2f + i * 0.2f, 7.7f + i * 0.2f, t); if (k > 0.02f) d.push_back({ mUfoPad, mT(padAt[i] + V(0, 0.01f, 0)) * mY(i * 0.8f) * mS(k), 0, 0, 0, 42 }); }
    if (t < 7.9f) return; Folk o = ollo; if (lands) { o = Folk(); o.p = ufoAt + V(3.75f, 0, 1.25f); o.p.y = P->ground(o.p.x, o.p.z); o.yaw = 1.05f; column(f, o.p, 2.4f, 0.6f, 0.6f * smooth(9.0f, 8.0f, t)); } Pose p = walking(o.phase, o.speed / SMALL); p.openR = true; if (o.speed < 0.3f) { const float b = 0.03f * sinf(time * 1.7f); p.nod = b; p.elR = 0.42f + b; p.elL = 0.42f - b; if (!lands && dist2(o.p, pos) < 8) p.look = clampf(wrapAngle(angOf(pos - o.p) - o.yaw), -0.7f, 0.7f); }
    const float wave = lands ? smooth(8.3f, 8.6f, t) : ollo.say > 0 && !alMet ? 1.0f : 0.0f; if (wave > 0) { p.shR = lerpf(p.shR, 2.45f, wave); p.elR = lerpf(p.elR, 0.50f + 0.28f * sinf(time * 9), wave); p.inR = -0.35f * wave; } people.draw(d, OLLO, mT(o.p) * mY(o.yaw) * mS(SMALL * (lands ? smooth(7.9f, 8.25f, t) : 1.0f)), p, target.kind == G_ALIEN ? pulse * 0.3f : 0);
}
Mat discMat() const { return mT(V(pos.x, wading() ? tmax(pos.y, SWAMP_Y) : pos.y, pos.z) + V(0, 0.13f + 0.025f * sinf(time * 2.6f), 0)) * mY(yaw) * mX(0.11f * smooth(1, 8, speed)); }
Pose surfing() const { Pose p; const float k = smooth(0.5f, 7, speed), b = 0.03f * sinf(time * 2.6f); p.hipR = 0.24f + 0.10f * k; p.hipL = 0.24f + 0.10f * k; p.kneeR = p.kneeL = 0.48f + 0.20f * k + b; p.ankR = p.hipR - p.kneeR; p.ankL = p.hipL - p.kneeL; p.lean = 0.10f + 0.12f * k; p.shR = p.shL = 0.20f + 0.10f * b - 0.25f * k; p.elR = p.elL = 0.45f; p.out = 0.42f + 0.10f * k; p.openR = true; return p; }

// ------------------------------------------------------------------ on the screen
void alienUi() { if (inside || isIsle(pos) != P_TOWN || alState != AL_HERE || act == A_PHOTO || act == A_SAUCER) return; if (ollo.say > 0) { bubble(ollo.p - V(0, 0.25f, 0), olloSays.c_str(), ollo.say); return; } const float a = menu == M_NONE ? smooth(7.5f, 5.0f, dist2(ollo.p, pos)) : 0; float x, y; if (a > 0.02f && project(ollo.p + V(0, 1.85f, 0), x, y)) { ui.over(alMet ? "Ollo" : "?", x, y - 16, 19, 0.5f, a); ui.over("visitor", x, y, 14, 0.5f, a); } }
void landingHud() { const float k = 62 * smooth(0, 0.6f, at); ui.box(-2, -2, scrW + 4, k + 2, 0, col(0x0a151c)); ui.box(-2, 720 - k, scrW + 4, k + 2, 0, col(0x0a151c)); }
void giftHud() { const UpDef& U = up(upShown); const float w = 620, x = scrW / 2 - w / 2, k = smooth(0.05f, 0.3f, at), y = 720 - 188 + (1 - k) * 40; ui.panel(x, y, w, 146, 24, k); ui.icon(U.icon, x + 20, y + 18, 110, k); ui.text(U.name, x + 146, y + 46, 27, col(INK, k), 0, 0.04f); ui.para(U.line, x + 146, y + 78, w - 176, 17, col(INK2, k)); ui.box(x + 24, y - 16, 112, 32, 16, col(GREENB, k), 4); ui.text("From Ollo", x + 80, y + 5.5f, 16, col(0xffffff, k), 0.5f, 0.04f); }
void alienMenu() {
    const float w = 1010, h = 616, x = scrW / 2 - w / 2, y = 360 - h / 2; char b[140]; ui.panel(x, y, w, h, 28); ui.icon(IC_OLLO, x + 24, y + 12, 58); ui.text("Ollo", x + 92, y + 50, 28, col(INK), 0, 0.04f); ui.text("on vacation", x + 164, y + 49, 17, col(INK2)); if (closer(x + w - 58, y + 18)) return;
    ui.box(x + 24, y + 78, w - 48, 78, 20, col(0xe4f6ea)); ui.para(olloSays.c_str(), x + 46, y + 108, w - 92, 19, col(INK)); const float ly = y + 170, lh = 60;
    for (int u = 0; u < UPS; u++) {
        const UpDef& U = up(u); const float cy_ = ly + u * lh; const bool own = upOwned(u), base = upBase(u); if (ui.zone(1900 + u, x + 24, cy_, 410, lh - 6)) { alSel = u; play(S_MOVE); } ui.box(x + 24, cy_, 410, lh - 6, 17, col(own ? 0xe4f3e8 : 0xffffff)); ui.box(x + 24, cy_, 410, lh - 6, 17, col(alSel == u ? GREENB : SOFT), 5); ui.icon(U.icon, x + 34, cy_ + 3, 48, own || base ? 1.0f : 0.4f); ui.text(U.name, x + 94, cy_ + 24, 18, col(own || base ? INK : INK2), 0, 0.03f);
        if (own) snprintf(b, sizeof b, "Yours"); else if (alJob == u) { if (alLeft > 0) snprintf(b, sizeof b, "He is working on it, %d %s to go", (int)ceilf(alLeft / 60), alLeft > 60 ? "hours" : "hour"); else snprintf(b, sizeof b, "Ready"); } else if (!base) snprintf(b, sizeof b, "Needs the %s first", U.from); else snprintf(b, sizeof b, "Has %d of %d for it", alGiven[u], U.want);
        ui.text(b, x + 94, cy_ + 44, 14.5f, col(own || alJob == u ? GREENB : INK2)); if (ui.on(1900 + u)) ui.frame(x + 24, cy_, 410, lh - 6, 17);
    }
    const UpDef& U = up(alSel); const float rx = x + 462, rw = w - 490; ui.icon(U.icon, rx, ly, 118); ui.text(U.name, rx + 134, ly + 30, 24, col(INK), 0, 0.04f); ui.para(U.line, rx + 134, ly + 58, rw - 134, 17, col(INK2)); const bool open_ = !upOwned(alSel) && upBase(alSel) && alJob < 0;
    if (open_) { const int n = ui.para(U.why, rx, ly + 146, rw, 17, col(INK)); (void)n; ui.box(rx, ly + 192, 16, 16, 8, col(WING[U.wing].color)); snprintf(b, sizeof b, "%d of %d: %s", alGiven[alSel], U.want, WING[U.wing].name); ui.text(b, rx + 26, ly + 206, 18, col(INK), 0, 0.03f); for (int i = 0; i < U.want; i++) ui.box(rx + rw - (U.want - i) * 24, ly + 192, 16, 16, 8, col(i < alGiven[alSel] ? GREENB : SOFT)); }
    else ui.para(upOwned(alSel) ? "You have this one already." : alJob == alSel ? "He turns it over, holds it to his ear, and nods." : alJob >= 0 ? "He is busy with something else." : (std::string("He makes it out of your ") + U.from + ". The stall sells one.").c_str(), rx, ly + 146, rw, 17, col(INK));
    const float s = 57; for (int i = 0; i < BAG; i++) { const float cx = rx + (i % 8) * (s + 8), cy_ = ly + 222 + (i / 8) * (s + 8); const bool in_ = i < (int)bag.size(), fit = in_ && open_ && bag[i] != CRUST && wingOf(bag[i]) == U.wing; const bool pick = in_ && ui.zone(100 + i, cx, cy_, s, s); cell(in_ ? 100 + i : -1, in_ ? bag[i] : -1, cx, cy_, s, in_ && onShow(bag[i]), in_ && !fit ? 0.3f : 1.0f); if (in_) stateDot(i, cx, cy_, s); if (pick) { alienGive(i); break; } }
    const int it = focusItem(); ui.text(it >= 0 ? ITEM[it].name : open_ ? "Pick a find to give it to him. A check: the museum has one" : "", rx, ly + 372, it >= 0 ? 17.0f : 15.0f, col(it >= 0 ? INK : INK2)); if (ui.button(1920, beams() ? "Use the beam" : "The beam comes with the first tool", rx, ly + 386, rw, 44, SKYB, beams(), 17)) { if (beams()) { beamMap = true; menu = M_MAP; play(S_YES); } else play(S_NO); }
}
