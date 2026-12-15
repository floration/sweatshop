// game.h - career state: money, gear, commissions, nights out, the darkroom pipeline, save/load.
#pragma once
#include "process.h"
#include "canvas.h"
#include "audio.h"

enum TabId { TAB_OFFICE, TAB_SHOP, TAB_BENCH, TAB_RIG, TAB_OBSERVE, TAB_DARK, NTAB };
static const char* TAB_NAMES[NTAB] = { "OFFICE", "SHOP", "WORKBENCH", "RIG", "OBSERVE", "DARKROOM" };
static const float EXPOSURES[] = { 0.0005f, 0.001f, 0.002f, 0.005f, 0.01f, 0.02f, 0.05f, 0.1f, 0.25f, 0.5f, 1, 2, 4, 6, 8, 10, 15, 20, 30, 45, 60, 90, 120, 180, 240, 300, 420, 600 };
static const int NEXP = sizeof(EXPOSURES) / sizeof(EXPOSURES[0]);
static std::string expStr(float e) { if (e < 0.1f) return fmt("1/%.0fs", 1.0f / e); if (e < 1) return fmt("%.2gs", e); if (e < 60) return fmt("%.0fs", e); return fmt("%.0fm%s", floorf(e / 60), fmodf(e, 60) > 0 ? fmt("%02.0fs", fmodf(e, 60)).c_str() : ""); }
static std::string durStr(float s) { int m = (int)(s / 60); if (m < 60) return fmt("%dm", m); return fmt("%dh%02dm", m / 60, m % 60); }

struct Job {
    int target = 0; std::string client, text; float minSNR = 10, maxFWHM = 60, maxEcc = 0.6f, minFill = 0, minFit = 0.9f;
    bool color = false, narrow = false; int deadline = 0, pay = 0, tier = 0, state = 0, grade = 0; // state 0 board, 1 accepted, 2 delivered, 3 failed
};

enum ObsPhase { OP_PICK, OP_NIGHT, OP_RUN, OP_DONE };
enum NightTool { NT_PA, NT_FOCUS, NT_FRAME, NT_PLAN };
struct Plan { int expIdx = 18; int count = 60; bool untilDone = true; int filter = 0; int gain = 1; bool dither = true; int nDark = 20, nFlat = 25, nBias = 40; };

struct Night {
    int site = 0, target = 0; NightCond cond; float t = 0; int phase = OP_PICK; int tool = NT_PLAN;
    SimCtx ctx; Rig rig; float paX = 0, paY = 0; bool paDone = false; float focusPos = 0.5f, focusT = 0; bool focusDone = false;
    ProjectGeom g; int project = -1; bool newProject = true; Plan plan;
    int framesPlanned = 0, framesDone = 0, groupSize = 1, subsDone = 0; RNG rng{ 99 }; float accum = 0; bool paused = false; float lastAFTemp = 0;
    std::vector<std::string> events; std::vector<u32> lastImg, lastLoupe; int lastFrame = -1;
    std::vector<u32> preview; int pvW = 0, pvH = 0; bool previewDirty = true; float startT = 0;
    std::vector<float> fwHist, bgHist, trHist; bool calDone = false; std::string endReason;
};

struct Game {
    int money = 260, day = 296, rep = 0, jobsDone = 0; long long earned = 0; int nightsOut = 0;
    bool ownMount[NMOUNT] = {}, ownOptic[NOPTIC] = {}, ownCam[NCAMERA] = {}, ownFilter[NFILTER] = {}, ownAcc[NACC] = {};
    int mount = 0, optic = 0, camera = 0, filter = 0, gain = 1; bool accOn[NACC] = {};
    DiyState diy;
    std::vector<Job> jobs; std::vector<Project> projects; std::vector<std::string> log;
    Night night;
    int tab = TAB_OFFICE;
    // ui state
    int shopCat = 0, shopSel = 0, benchSel = 0, jobSel = 0, rigTarget = 4, pickTarget = 0, pickSite = 0; bool showIntro = true;
    int darkProj = -1, darkView = 0, darkSub = 0; StackSettings stS; StretchSettings strS; bool needStack = true, needRender = true;
    StackOut stack; ChanStats cs[3]; std::vector<u32> darkImg, darkLoupe; Report report; std::vector<int> darkFilters; bool haveReport = false;
    bool showPhysics = false; std::string hint, toast; float toastT = 0; float time = 0; int deliverSel = -1; std::string deliverMsg;
    Game() {
        ownMount[0] = ownOptic[0] = ownCam[0] = ownFilter[0] = true;
        memset(&diy, 0, sizeof diy);
        for (int i = 0; i < NDIY; i++) diy.param[i] = diy.bp[i] = DIYS[i].pdef;
    }
};

static void say(Game& g, const std::string& s) { g.toast = s; g.toastT = 4.0f; g.log.push_back(fmt("%s: %s", dateStr(g.day).c_str(), s.c_str())); if (g.log.size() > 60) g.log.erase(g.log.begin()); }

static bool accActive(const Game& g, int a) { return g.ownAcc[a] && g.accOn[a]; }
static Rig gameRig(const Game& g, int filter, int gain, float ambient) {
    bool acc[NACC]; for (int i = 0; i < NACC; i++) acc[i] = accActive(g, i);
    return buildRig(g.mount, g.optic, g.camera, filter, acc, gain, g.diy, ambient);
}
static int playerTier(const Game& g) { return g.rep < 12 ? 0 : g.rep < 35 ? 1 : g.rep < 75 ? 2 : 3; }
static const char* TIER_NAMES[] = { "Hobbyist", "Freelancer", "Professional", "Renowned" };

static float hoursUp(int target, int day, int site, float minAlt = 30) {
    float L = nightLenH(day) * 3600, up = 0;
    for (int i = 0; i < 48; i++) {
        float t = (i + 0.5f) / 48 * L; float ra, dec; targetRaDec(TARGETS[target], day, t, ra, dec);
        if (altitude(ra, dec, lstAt(day, t), SITES[site].lat) > minAlt) up += L / 48;
    }
    return up / 3600;
}

// ============================================================ commissions
static const char* CLIENTS[] = { "Brackwater Bakery", "Dale (wants it on a mug)", "Starlight Planetarium", "Hollis Primary School", "Nebula Records", "Ms. Okonkwo, retired physicist",
    "The Brackwater Echo", "Sky & Lens Magazine", "Cerrado Science Centre", "A wedding planner", "The tattoo parlour on 5th", "Calendar Co.", "Prof. Varga, university outreach",
    "An escape room", "The Lunar Society", "A sci-fi film crew", "Mr. Pemberton (anniversary gift)", "The Observatory Gift Shop" };
static const char* JOB_TEXT[] = { "for a poster", "for the cover", "for a lobby print", "for a calendar month", "for an album sleeve", "to frame for the hallway", "for a talk on Friday", "for a museum panel" };

static void genJobs(Game& g) {
    RNG r((u64)g.day * 2654435761u + 77);
    int tier = playerTier(g);
    int open = 0; for (auto& j : g.jobs) if (j.state == 0) open++;
    for (int tries = 0; tries < 60 && open < 4; tries++) {
        int t = r.i(NTARGET); const TargetDef& T = TARGETS[t];
        if (T.tier > tier + 1) continue;
        if (T.kind != TK_MOON && hoursUp(t, g.day, 0) < 2.0f) continue;
        if (T.kind == TK_MOON && moonIllum(g.day + 3) < 0.25f) continue;
        bool dup = false; for (auto& j : g.jobs) if (j.target == t && j.state <= 1) dup = true; if (dup) continue;
        Job j; j.target = t; j.tier = tmax(T.tier, tmin(tier, T.tier + 1));
        j.client = CLIENTS[r.i(sizeof(CLIENTS) / sizeof(CLIENTS[0]))]; j.text = JOB_TEXT[r.i(sizeof(JOB_TEXT) / sizeof(JOB_TEXT[0]))];
        float size = T.majA * 60;
        static const float snr[4] = { 8, 16, 26, 38 }, fwcap[4] = { 90, 12, 6, 4 }, fill[4] = { 0, 0.15f, 0.3f, 0.4f }; static const int pay[4] = { 90, 320, 800, 1900 };
        j.minSNR = roundf(snr[j.tier] * r.f(0.85f, 1.25f));
        j.maxFWHM = roundf(tmin(fwcap[j.tier], tmax(2.5f, size / 40.0f)) * 10) / 10;
        if (T.kind == TK_WIDE_ORION || T.kind == TK_WIDE_CYGNUS) j.maxFWHM = 90;
        j.maxEcc = j.tier == 0 ? 0.75f : j.tier == 1 ? 0.5f : 0.45f;
        j.minFill = fill[j.tier] * r.f(0.8f, 1.2f); if (T.kind == TK_WIDE_ORION || T.kind == TK_WIDE_CYGNUS) j.minFill = 0;
        j.minFit = 0.92f;
        j.color = j.tier >= 2 ? r.f() < 0.6f : r.f() < 0.25f;
        j.narrow = (T.col[BHA] > 1.2f && j.tier >= 2 && r.f() < 0.4f);
        if (j.narrow) j.color = false;
        j.deadline = g.day + 6 + r.i(10) + j.tier * 4;
        j.pay = (int)(pay[j.tier] * r.f(0.8f, 1.3f) * (j.color ? 1.15f : 1) * (j.narrow ? 1.2f : 1)) / 5 * 5;
        g.jobs.push_back(j); open++;
    }
}

static void nextDay(Game& g) {
    g.day++;
    for (auto& j : g.jobs) {
        if (j.state <= 1 && g.day > j.deadline) {
            if (j.state == 1) { g.rep = tmax(0, g.rep - 3); say(g, fmt("Missed the deadline for %s. Reputation -3.", j.client.c_str())); }
            j.state = 3;
        }
    }
    g.jobs.erase(std::remove_if(g.jobs.begin(), g.jobs.end(), [&](const Job& j) { return j.state >= 2 && j.deadline < g.day - 10; }), g.jobs.end());
    genJobs(g);
}

// ============================================================ nights
static void beginNight(Game& g, int site, int target) {
    Night& n = g.night;
    n = Night();
    n.site = site; n.target = target; n.cond = makeNight(g.day, site); n.t = 0; n.phase = OP_NIGHT; n.tool = NT_PLAN;
    n.rng = RNG((u64)g.day * 31337 + target * 7 + site);
    g.money -= SITES[site].cost; g.nightsOut++;
    n.plan.filter = g.filter; n.plan.gain = g.gain;
    n.rig = gameRig(g, n.plan.filter, n.plan.gain, n.cond.T0);
    // polar alignment starts rough (eyeballed at the pole)
    int mt = MOUNTS[g.mount].type;
    float e = mt == MT_TRIPOD || mt == MT_ALTAZ ? 0 : n.rng.f(25, 70);
    float a = n.rng.f() * 2 * PI; n.paX = cosf(a) * e; n.paY = sinf(a) * e; n.paDone = (mt == MT_TRIPOD || mt == MT_ALTAZ);
    n.focusPos = n.rng.f(-1, 1) * (OPTICS[g.optic].type == OT_LENS ? 0.08f : 0.6f) + (n.rng.f() < 0.5f ? 0.05f : -0.05f);
    n.focusT = n.cond.T0; n.focusDone = false;
    // existing project with the same optical train continues; framing is locked to it
    n.project = -1; n.newProject = true;
    for (int i = 0; i < (int)g.projects.size(); i++) {
        Project& P = g.projects[i];
        if (P.target == target && P.rig.optic == g.optic && P.rig.camera == g.camera && P.rig.acc[ACC_REDUCER] == n.rig.acc[ACC_REDUCER] && (int)P.frames.size() < MAXFRAMES - 4) { n.project = i; n.newProject = false; n.g = P.g; }
    }
    if (n.newProject) { n.g.fx = 0; n.g.fy = 0; n.g.loupeX = n.rig.W * 0.5f; n.g.loupeY = n.rig.H * 0.5f; }
    n.previewDirty = true;
    g.tab = TAB_OBSERVE;
    say(g, fmt("Arrived at %s. Seeing %.1f\", %.0f%% cloud.", SITES[site].name, n.cond.seeing, n.cond.cloud * 100));
}

static float nightDefocus(const Night& n, float t, int day) { return n.focusPos + n.rig.thermal * (nightTemp(n.cond, t, day) - n.focusT); }

static float paErr(const Night& n) { return sqrtf(n.paX * n.paX + n.paY * n.paY); }

// frame overhead: download + dither settle + autofocus
static float frameOverhead(const Rig& r, const Plan& p) { return (r.dslr ? 2.5f : 1.0f) + (p.dither && r.mtype == MT_EQ && r.acc[ACC_GUIDER] ? 8.0f : 0) + (r.mtype == MT_TRIPOD ? 3.0f : 0); }

static void startImaging(Game& g) {
    Night& n = g.night;
    n.rig = gameRig(g, n.plan.filter, n.plan.gain, n.cond.T0);
    SimCtx& S = n.ctx; S = SimCtx();
    S.rig = n.rig; S.target = n.target; S.site = n.site; S.day = g.day; S.cond = n.cond; S.g = n.g;
    // tracking parameters
    float pa = paErr(n); float dir = atan2f(n.paY, n.paX);
    float rate = 0.00436f * pa;   // arcsec/s of drift per arcmin of polar error
    S.driftX = rate * cosf(dir) * 0.6f; S.driftY = rate * sinf(dir);
    S.pePhase = n.rng.f() * 2 * PI;
    if (n.rig.mtype == MT_ALTAZ) {
        float az; float alt = targetAltAt(S, n.t, &az);
        S.altazRate = (float)(2 * PI / 86164.0) * cosf(deg2rad(SITES[n.site].lat)) * cosf(az) / tmax(0.15f, cosf(deg2rad(alt)));
    }
    S.focusPos = n.focusPos; S.focusT = n.focusT; S.trackStart = n.t;
    prepareCtx(S);
    // frame budget: groups of subs share one stored frame
    int exist = n.project >= 0 ? (int)g.projects[n.project].frames.size() : 0;
    float sub = EXPOSURES[n.plan.expIdx] + frameOverhead(n.rig, n.plan);
    int wanted = n.plan.untilDone ? (int)((nightLenH(g.day) * 3600 - n.t) / sub) : n.plan.count;
    wanted = tmax(1, wanted);
    int slots = tmax(4, tmin(24, MAXFRAMES - exist));
    n.groupSize = tmax(1, (int)ceilf((float)wanted / slots));
    n.framesPlanned = (int)ceilf((float)wanted / n.groupSize);
    n.framesDone = 0; n.subsDone = 0; n.startT = n.t; n.lastAFTemp = nightTemp(n.cond, n.t, g.day);
    if (n.project < 0) {
        Project P; P.target = n.target; P.rig = n.rig; P.g = n.g; P.W = n.rig.W; P.H = n.rig.H; P.C = n.rig.C; P.bortle = SITES[n.site].bortle;
        g.projects.push_back(P); n.project = (int)g.projects.size() - 1;
    }
    Project& P = g.projects[n.project];
    P.cals.push_back(NightCal()); P.calSite.push_back(n.site); P.nightDay.push_back(g.day);
    P.dithered |= n.plan.dither && n.rig.mtype == MT_EQ && n.rig.acc[ACC_GUIDER];
    float fovDeg = sqrtf(sq(n.rig.fovW) + sq(n.rig.fovH)) / 3600.0f;
    P.gradG = tmax(P.gradG, (0.02f + 0.20f * sq(SITES[n.site].bortle / 9.0f)) * clampf(fovDeg / 6.0f, 0.15f, 1.6f));
    P.bortle = tmin(P.bortle, SITES[n.site].bortle);
    n.phase = OP_RUN; n.paused = false; n.accum = 0; n.events.clear(); n.fwHist.clear(); n.bgHist.clear(); n.trHist.clear();
    n.events.push_back(fmt("%s  Imaging: %d × %s%s", fmt("%02.0f:%02.0f", floorf(clockHour(g.day, n.t)), fmodf(clockHour(g.day, n.t) * 60, 60)).c_str(), wanted, expStr(EXPOSURES[n.plan.expIdx]).c_str(), n.groupSize > 1 ? fmt(" (stored in groups of %d)", n.groupSize).c_str() : ""));
    g.darkProj = n.project; g.needStack = true;
    g_audio.ambience = SITES[n.site].bortle <= 4 ? 1.0f : 0.3f;
}

static std::string clockStr(int day, float t) { float h = clockHour(day, t); return fmt("%02d:%02d", (int)h, (int)(fmodf(h, 1) * 60)); }

// quick screen stretch for live frames
static void quickStretch(const float* img, int W, int H, int C, std::vector<u32>& out) {
    StackOut s; s.W = W; s.H = H; s.C = C; s.img.assign(img, img + C * W * H);
    StretchSettings ss; ss.linked = false; ss.strength = 0.2f; ChanStats cs[3]; computeStretch(s, ss, cs);
    renderStretched(img, W, H, C, cs, 1.2f, out);
}

static void finishNight(Game& g, const std::string& why) {
    Night& n = g.night;
    if (n.phase != OP_RUN) return;
    n.endReason = why;
    Project& P = g.projects[n.project];
    NightCal& cal = P.cals.back();
    bool panel = accActive(g, ACC_FLATPANEL) && g.diy.built[2];
    bool clearDawn = cloudTrans(n.cond, nightLenH(g.day) * 3600 - 300) > 0.8f;
    int nFlat = (panel || clearDawn) ? n.plan.nFlat : 0;
    if (n.framesDone > 0) makeCalibration(n.ctx, cal, EXPOSURES[n.plan.expIdx], n.plan.nDark, nFlat, n.plan.nBias, n.t, panel, n.rng);
    if (n.plan.nFlat > 0 && nFlat == 0) n.events.push_back("No flat panel and the dawn sky is cloudy: no flats tonight.");
    else if (n.plan.nFlat > 0 && !panel) n.events.push_back("Flats taken on the dawn sky (a bit uneven).");
    if (n.plan.nDark > 0) n.events.push_back(fmt("Darks shot at sensor %.1f°C (lights averaged %.1f°C).", cal.darkT, n.ctx.rig.sensorT + (CAMERAS[n.rig.camera].cooled < 0 ? 0 : (nightTemp(n.cond, (n.startT + n.t) * 0.5f, g.day) - n.cond.T0))));
    n.events.push_back(why);
    n.phase = OP_DONE; P.subsTotal += n.subsDone;
    if (n.framesDone == 0) { P.cals.pop_back(); P.calSite.pop_back(); P.nightDay.pop_back(); if (P.frames.empty()) { g.projects.erase(g.projects.begin() + n.project); g.darkProj = -1; } }
    g_audio.ambience = 0;
    sfx(SFX_DONE);
    nextDay(g);
    g.needStack = true;
}

// advance the capture by one stored frame
static void captureStep(Game& g) {
    Night& n = g.night; SimCtx& S = n.ctx; Project& P = g.projects[n.project];
    float L = nightLenH(g.day) * 3600;
    float e = EXPOSURES[n.plan.expIdx]; float ov = frameOverhead(n.rig, n.plan);
    if (n.framesDone >= n.framesPlanned) { finishNight(g, "Plan complete."); return; }
    float alt = targetAltAt(S, n.t);
    if (alt < 12) {
        // wait for it to rise if it will, else stop
        bool later = false; for (float t = n.t; t < L; t += 300) if (targetAltAt(S, t) > 15) { later = true; n.t = t; n.events.push_back(clockStr(g.day, n.t) + "  Target rose above 15°, resuming."); break; }
        if (!later) { finishNight(g, "Target set below the horizon (12°)."); return; }
    }
    if (n.t + n.groupSize * (e + ov) > L) { finishNight(g, "Dawn: astronomical twilight ends the night."); return; }
    // autofocus on temperature drop
    float T = nightTemp(n.cond, n.t, g.day);
    if (n.rig.afStep > 0 && fabsf(T - n.lastAFTemp) > 1.0f) {
        float cfz = cfzMM(n.rig.N);
        S.focusPos = n.rng.f(-0.5f, 0.5f) * tmax(n.rig.afStep, cfz * 0.1f); S.focusT = T; n.lastAFTemp = T;
        float cost = 60 + 25 * g.diy.bp[6]; n.t += cost;
        n.events.push_back(clockStr(g.day, n.t) + fmt("  Autofocus run (%.1f°C drop).", 1.0f));
    }
    Frame F; F.filter = n.plan.filter; F.night = (int)P.cals.size() - 1;
    bool dith = n.plan.dither && n.rig.mtype == MT_EQ && n.rig.acc[ACC_GUIDER];
    renderFrame(S, F, n.t, e, n.groupSize, n.rng, dith);
    n.t += n.groupSize * (e + ov);
    n.subsDone += n.groupSize; n.framesDone++;
    n.fwHist.push_back(F.fwhm); n.bgHist.push_back(F.bg); n.trHist.push_back(F.trans);
    if (F.sat) { n.events.push_back(clockStr(g.day, n.t) + "  Satellite crossed the field."); sfx(SFX_SAT, 0.7f); }
    if (F.plane) n.events.push_back(clockStr(g.day, n.t) + "  Aircraft lights in the frame.");
    if (F.trans < 0.6f && (n.trHist.size() < 2 || n.trHist[n.trHist.size() - 2] >= 0.6f)) n.events.push_back(clockStr(g.day, n.t) + "  Clouds rolling in.");
    if (F.dew > 0.2f && (n.events.empty() || n.events.back().find("Dew") == std::string::npos)) n.events.push_back(clockStr(g.day, n.t) + "  Dew is forming on the front glass!");
    if (n.events.size() > 40) n.events.erase(n.events.begin());
    quickStretch(F.d.data(), P.W, P.H, P.C, n.lastImg);
    quickStretch(F.L.data(), LOUPE, LOUPE, P.C, n.lastLoupe);
    P.frames.push_back(std::move(F));
    sfx(SFX_SHUTTER, 0.5f);
    g.needStack = true;
}

// ============================================================ grading
static int gradeJob(const Job& j, const Report& R, std::vector<std::string>& why, bool& pass) {
    pass = true; int score = 100;
    auto fail = [&](const std::string& s) { pass = false; why.push_back("✗ " + s); };
    if (R.snr < j.minSNR) { if (R.snr >= j.minSNR * 0.75f) { score -= 20; why.push_back(fmt("SNR %.1f is a bit under %.0f (-20)", R.snr, j.minSNR)); } else fail(fmt("Too noisy: SNR %.1f, needed %.0f", R.snr, j.minSNR)); }
    if (R.fwhm > j.maxFWHM) { if (R.fwhm <= j.maxFWHM * 1.25f) { score -= 15; why.push_back(fmt("Stars %.1f\" wide, wanted %.1f\" (-15)", R.fwhm, j.maxFWHM)); } else fail(fmt("Too soft: stars %.1f\" wide, needed under %.1f\"", R.fwhm, j.maxFWHM)); }
    if (R.ecc > j.maxEcc) { if (R.ecc <= j.maxEcc + 0.12f) { score -= 15; why.push_back(fmt("Stars slightly oval (e=%.2f) (-15)", R.ecc)); } else fail(fmt("Trailed stars (e=%.2f)", R.ecc)); }
    if (R.fit < j.minFit) { if (R.fit > 0.8f) { score -= 15; why.push_back("Target touches the frame edge (-15)"); } else fail(fmt("Target doesn't fit in the frame (%.0f%% inside)", R.fit * 100)); }
    if (R.fill < j.minFill) { if (R.fill > j.minFill * 0.7f) { score -= 12; why.push_back(fmt("Target a little small in frame (%.0f%% of width) (-12)", R.fill * 100)); } else fail(fmt("Target too small: %.0f%% of the frame, wanted %.0f%%", R.fill * 100, j.minFill * 100)); }
    if (j.color && !R.color) fail("Client wanted colour.");
    if (j.narrow && !R.narrow) fail("Client wanted the hydrogen-alpha detail (narrowband or Ha-sensitive camera).");
    for (auto& s : R.issues) { score -= 9; why.push_back("- " + s); }
    for (auto& s : R.notes) { score -= 3; why.push_back("· " + s); }
    return clampi(score, 0, 100);
}

static void deliver(Game& g, Job& j) {
    std::vector<std::string> why; bool pass;
    int score = gradeJob(j, g.report, why, pass);
    if (!pass) {
        g.deliverMsg = "Client declined:\n"; for (auto& s : why) g.deliverMsg += s + "\n";
        sfx(SFX_BUZZ); return;
    }
    float mult = clampf(0.4f + score / 100.0f * 0.9f, 0.5f, 1.3f);
    int pay = (int)(j.pay * mult);
    g.money += pay; g.earned += pay; j.state = 2; j.grade = score; g.jobsDone++;
    int dr = 2 + j.tier * 3 + (score >= 90 ? 2 : 0);
    g.rep += dr;
    g.deliverMsg = fmt("Delivered to %s.\nScore %d/100 → paid $%d (%.0f%% of $%d). Reputation +%d.\n", j.client.c_str(), score, pay, mult * 100, j.pay, dr);
    for (auto& s : why) g.deliverMsg += s + "\n";
    sfx(SFX_CASH);
    say(g, fmt("Paid $%d by %s.", pay, j.client.c_str()));
}

// ============================================================ darkroom
static void restack(Game& g) {
    g.needStack = false; g.needRender = true; g.haveReport = false;
    if (g.darkProj < 0 || g.darkProj >= (int)g.projects.size()) return;
    Project& P = g.projects[g.darkProj];
    if (P.frames.empty()) return;
    float best = 1e9f; for (auto& f : P.frames) if (!f.rejected) best = tmin(best, f.fwhm);
    std::vector<int> groups[NFILTER]; std::vector<int> all;
    for (int i = 0; i < (int)P.frames.size(); i++) if (frameAccepted(P, P.frames[i], g.stS, best)) { groups[P.frames[i].filter].push_back(i); all.push_back(i); }
    g.darkFilters.clear(); for (int f = 0; f < NFILTER; f++) if (!groups[f].empty()) g.darkFilters.push_back(f);
    if (P.C == 3) { stackFrames(P, all, g.stS, g.stack); }
    else {
        StackOut st[NFILTER];
        for (int f : g.darkFilters) stackFrames(P, groups[f], g.stS, st[f]);
        auto norm = [&](StackOut& s) {   // scale a channel so its background noise matches, for a balanced composite
            (void)s;
        };
        int N = P.W * P.H, LL = LOUPE * LOUPE;
        auto compose = [&](std::initializer_list<int> fs) {
            StackOut o; o.W = P.W; o.H = P.H; o.C = (int)fs.size(); o.img.resize(o.C * N); o.L.resize(o.C * LL);
            int c = 0; for (int f : fs) { std::copy(st[f].img.begin(), st[f].img.end(), o.img.begin() + c * N); std::copy(st[f].L.begin(), st[f].L.end(), o.L.begin() + c * LL); o.totalExp += st[f].totalExp; c++; }
            o.used = all; o.n = (int)all.size(); return o;
        };
        bool R = !groups[3].empty(), G = !groups[4].empty(), B = !groups[5].empty(), H = !groups[6].empty(), O = !groups[7].empty();
        if (R && G && B) g.stack = compose({ 3, 4, 5 });
        else if (H && O) g.stack = compose({ 6, 7, 7 });
        else {
            int bestF = g.darkFilters.empty() ? 0 : g.darkFilters[0]; float bestE = -1;
            for (int f : g.darkFilters) if (st[f].totalExp > bestE) { bestE = st[f].totalExp; bestF = f; }
            g.stack = st[bestF]; g.stack.used = all; g.stack.n = (int)all.size();
        }
        (void)norm;
    }
    if (g.stS.bgExtract) extractBackground(g.stack, P.g);
}
static void rerender(Game& g) {
    g.needRender = false;
    if (g.darkProj < 0 || g.darkProj >= (int)g.projects.size() || g.stack.img.empty()) return;
    Project& P = g.projects[g.darkProj];
    computeStretch(g.stack, g.strS, g.cs);
    renderStretched(g.stack.img.data(), g.stack.W, g.stack.H, g.stack.C, g.cs, g.strS.sat, g.darkImg);
    // loupe uses the same stretch
    renderStretched(g.stack.L.data(), LOUPE, LOUPE, g.stack.C, g.cs, g.strS.sat, g.darkLoupe);
    std::vector<int> fu = g.darkFilters;
    g.report = analyse(P, g.stack, g.stS, g.strS, g.cs, fu); g.haveReport = true;
}

// ============================================================ save / load
static std::string g_savePath = "operation-copulation.sav";
static void saveGame(const Game& g) {
    FILE* f = fopen(g_savePath.c_str(), "w"); if (!f) return;
    fprintf(f, "v 1\nmoney %d\nday %d\nrep %d\njobsdone %d\nearned %lld\nnights %d\n", g.money, g.day, g.rep, g.jobsDone, g.earned, g.nightsOut);
    fprintf(f, "equip %d %d %d %d %d\n", g.mount, g.optic, g.camera, g.filter, g.gain);
    fprintf(f, "own"); for (int i = 0; i < NMOUNT; i++) fprintf(f, " %d", g.ownMount[i]); for (int i = 0; i < NOPTIC; i++) fprintf(f, " %d", g.ownOptic[i]);
    for (int i = 0; i < NCAMERA; i++) fprintf(f, " %d", g.ownCam[i]); for (int i = 0; i < NFILTER; i++) fprintf(f, " %d", g.ownFilter[i]);
    for (int i = 0; i < NACC; i++) fprintf(f, " %d %d", g.ownAcc[i], g.accOn[i]); fprintf(f, "\n");
    fprintf(f, "diy"); for (int i = 0; i < NDIY; i++) fprintf(f, " %d %g %g %g", g.diy.built[i], g.diy.param[i], g.diy.quality[i], g.diy.bp[i]); fprintf(f, "\n");
    fprintf(f, "intro %d\n", g.showIntro);
    for (auto& j : g.jobs) {
        std::string c = j.client, t = j.text; for (auto& ch : c) if (ch == '|') ch = '/'; for (auto& ch : t) if (ch == '|') ch = '/';
        fprintf(f, "job %d %g %g %g %g %g %d %d %d %d %d %d %d|%s|%s\n", j.target, j.minSNR, j.maxFWHM, j.maxEcc, j.minFill, j.minFit, j.color, j.narrow, j.deadline, j.pay, j.tier, j.state, j.grade, c.c_str(), t.c_str());
    }
    fclose(f);
}
static bool loadGame(Game& g) {
    FILE* f = fopen(g_savePath.c_str(), "r"); if (!f) return false;
    char line[2048]; g.jobs.clear();
    while (fgets(line, sizeof line, f)) {
        char key[32] = {}; int off = 0; if (sscanf(line, "%31s %n", key, &off) < 1) continue; const char* p = line + off;
        std::string k = key;
        if (k == "money") sscanf(p, "%d", &g.money);
        else if (k == "day") sscanf(p, "%d", &g.day);
        else if (k == "rep") sscanf(p, "%d", &g.rep);
        else if (k == "jobsdone") sscanf(p, "%d", &g.jobsDone);
        else if (k == "earned") sscanf(p, "%lld", &g.earned);
        else if (k == "nights") sscanf(p, "%d", &g.nightsOut);
        else if (k == "intro") { int v; sscanf(p, "%d", &v); g.showIntro = v != 0; }
        else if (k == "equip") sscanf(p, "%d %d %d %d %d", &g.mount, &g.optic, &g.camera, &g.filter, &g.gain);
        else if (k == "own") {
            int v, n; const char* q = p;
            auto rd = [&](bool& b) { if (sscanf(q, "%d%n", &v, &n) == 1) { b = v != 0; q += n; } };
            for (int i = 0; i < NMOUNT; i++) rd(g.ownMount[i]); for (int i = 0; i < NOPTIC; i++) rd(g.ownOptic[i]);
            for (int i = 0; i < NCAMERA; i++) rd(g.ownCam[i]); for (int i = 0; i < NFILTER; i++) rd(g.ownFilter[i]);
            for (int i = 0; i < NACC; i++) { rd(g.ownAcc[i]); rd(g.accOn[i]); }
        } else if (k == "diy") {
            const char* q = p; int n;
            for (int i = 0; i < NDIY; i++) { int b; float a, c, e; if (sscanf(q, "%d %g %g %g%n", &b, &a, &c, &e, &n) == 4) { g.diy.built[i] = b != 0; g.diy.param[i] = a; g.diy.quality[i] = c; g.diy.bp[i] = e; q += n; } }
        } else if (k == "job") {
            Job j; int col, nar; int n = 0;
            if (sscanf(p, "%d %g %g %g %g %g %d %d %d %d %d %d %d%n", &j.target, &j.minSNR, &j.maxFWHM, &j.maxEcc, &j.minFill, &j.minFit, &col, &nar, &j.deadline, &j.pay, &j.tier, &j.state, &j.grade, &n) >= 13) {
                j.color = col != 0; j.narrow = nar != 0;
                const char* a = strchr(p + n, '|'); if (a) { const char* b = strchr(a + 1, '|'); if (b) { j.client.assign(a + 1, b); std::string t = b + 1; while (!t.empty() && (t.back() == '\n' || t.back() == '\r')) t.pop_back(); j.text = t; } }
                if (j.target >= 0 && j.target < NTARGET) g.jobs.push_back(j);
            }
        }
    }
    fclose(f);
    g.mount = clampi(g.mount, 0, NMOUNT - 1); g.optic = clampi(g.optic, 0, NOPTIC - 1); g.camera = clampi(g.camera, 0, NCAMERA - 1); g.filter = clampi(g.filter, 0, NFILTER - 1);
    return true;
}
