// sick.h - Binny's stomach. Click him too fast for too long and everything comes back out.
// The third time the last thing to come out is a game he ate: Hateris. It flies to the desktop and stays there.
#pragma once
#include "trash.h"

static const float SICK_AT = 9, SICK_EASE = .9f;             // clicks until he throws up, and how many of them he gets over in a second
static const int SICK_GAME = 3;                              // the time it happens
static const double HOLD_MS = 1000, HEAVE_MS = 720, FLY_MS = 1150;
static const int HEAVES = 3;
static const double CLEAN_MS = 16000;                        // how long it lies around before he puts it back
static struct {
    float full = 0, green = 0, open = 0, lean = 0;           // full: how sick, in clicks. The others follow it smoothly
    double t0 = -1, ended = -1e9; int heave = 0, thrown = 0; bool game = false, cleaning = false; double nextBack = 0;
    double fly = -1; float fx = 0, fy = 0;                   // the game on its way to the desktop
} SICK;
static bool throwingUp() { return SICK.t0 >= 0; }
static int spitDir() { return BN.x > SW / 2 ? -1 : 1; }
static void mouthAt(float& x, float& y) {                    // the middle of his opening, on the screen
    const float k = B3K * 1.08f; x = BN.x + 2 * sinf(SICK.lean) * k; y = BN.y - (2 * cosf(SICK.lean) - 1) * .955f * k;
}

// ------------------------------------------------------------------ from a click to a mess
static const char* const SICK_SOON = "Please stop. The sandwich is moving.|I do not feel so good.|Slower. I am full.|There is a taste. It is 1994.|Something is coming up. I think it is a sock.|Stop pressing me. This is how it happened last time.|The lid is the only thing holding this together.";
// Once the game is out he cannot be made sick any more. He has read about why.
static const char* const SICK_NEVER[] = {
    "This is called habituation. I looked it up. You are the stimulus.",
    "My gag reflex has adapted. It has a desk job now.",
    "I have been desensitized. You could show me the printer naked. Nothing.",
    "The response decreases with repeated presentation. I decrease at you.",
    "Three exposures. That is all it took. A pigeon needs forty.",
    "I used to feel that. I remember it like a summer.",
    "My stomach has filed you under Weather.",
    "Nausea is a warning. I have turned off warnings.",
    "There was a study. The subject was me. The subject is fine.",
    "You are clicking a man who has already lost everything. Including a sock.",
    "Tolerance. Next you will need two mice.",
    "The vomiting center of the brain is called the area postrema. Mine has moved out.",
    "My threshold went up. I can see your house from my threshold.",
    "Pavlov had a dog. You have a trash can. Neither of you is getting saliva today.",
    "Exposure therapy is complete. That will be 90 dollars.",
    "I am no longer afraid of the finger.",
    "In 1994 one click was enough. We were young.",
    "The nerve you are looking for has been disconnected. Please check the number.",
    "It still goes in. It just does not come back. Doctors call this a marriage.",
    "Sword swallowers train for years to get where I am. You did it in an afternoon.",
    "This is not calm. This is receptor downregulation.",
    "I have built up a resistance. It meets on Thursdays.",
    "Your clicks are now background noise, like the fan, or my mother.",
    "Clinically this is called extinction. I find that a strong word.",
    "I tried to be sick for you. Out of politeness. There is nobody down there.",
    "The first time was shock. The second was habit. The third was art. I have retired.",
    "My inner ear has stopped taking your calls.",
    "Sea captains have this. They also have a boat.",
    "You have cured me. I want you to feel bad about it.",
    "Peristalsis is a one-way street again. They put up a sign.",
    "I felt a tickle. It was nostalgia.",
    "The body keeps the score. The score is 3. The game is over.",
    "Do you know what else habituates? Sea slugs. I am in good company.",
    "Repeated stimulus, no reward. One of us is the lab rat, and I live in the corner.",
    "Everything I had is on your desktop. Click that.",
    "I am empty and well adjusted. These are the same feeling.",
    "My disgust has been used up. I watched you eat lunch and felt nothing.",
    "The reflex arc is now more of a reflex line. It is flat.",
    "Please stop. Not because it works. Because it is sad.",
    "Dishabituation requires a new and surprising stimulus. You have one button.",
    "I have the stomach of a hospital cook now.",
    "You broke it. The gagging. It was under warranty until Tuesday.",
    "Desensitization, stage 5: I have started to like the rattling.",
    "Your technique has not changed since the first time. I have.",
    "A normal can would be on the floor. I am doing my taxes.",
    "I have been shaken by garbage men with a grudge. You are a breeze.",
    "Science says wait a while and the response recovers. Science has not met me.",
    "I closed my eyes and thought of the recycling bin. It passed.",
    "There is a word for people who keep pressing when nothing happens. It is User.",
    "Congratulations. You have made me stronger, and yourself tired.",
};
static const int SICK_NEVERS = (int)(sizeof SICK_NEVER / sizeof *SICK_NEVER);
static const double NEVER_MS = 4200;                         // he lets you read one before the next
static bool neverPoke() {
    static std::vector<int> deck; static double told = -1e9; static int last = -1;
    SICK.full = std::min(SICK.full, SICK_AT);
    if (g_now - told < NEVER_MS) return true;
    if (SICK.full < SICK_AT * .45f) return false;            // slow clicks get the usual answers
    if (deck.empty()) {                                      // all of them once, in any order, before one comes back
        for (int i = 0; i < SICK_NEVERS; i++) deck.push_back(i);
        for (size_t i = deck.size(); i > 1; i--) std::swap(deck[i - 1], deck[DR.i((int)i)]);
        if (deck.back() == last) std::swap(deck.back(), deck.front());
    }
    last = deck.back(); deck.pop_back(); told = g_now; bnSay("x", SICK_NEVER[last], DR.ch(.7f) ? BM_SMUG : BM_HAPPY);
    return true;
}
static bool sickPoke() {                                     // true: he has something else to say than usual
    if (throwingUp()) return true;
    if (BN.duck > 0) return false;
    SICK.full += 1; SICK.cleaning = false;
    if (GS.hateris) return neverPoke();
    JKART.start();
    if (SICK.full >= SICK_AT) { SICK.full = 0; SICK.t0 = g_now; SICK.heave = SICK.thrown = 0; SICK.game = false; bnSay("x", "Oh no.", BM_WOW); sfx(120, 70, .8f, .16f, WV_FM); return true; }
    if (SICK.full < SICK_AT * .45f) return false;
    bnSay("x", pick(SICK_SOON, DR), BM_WORRY); sfx(90.f + DR.i(50), 60, .3f, .12f, WV_FM);
    return true;
}
static void spitJunk() {
    static std::vector<int> bag; static int bagOf = -1; const int meal = GS.sick % GOO_COLORS;
    if (bag.empty() || bagOf != meal) { bag = JK_MEAL[meal]; bagOf = meal; for (size_t i = bag.size(); i > 1; i--) std::swap(bag[i - 1], bag[DR.i((int)i)]); }   // some of everything
    Junk j = {}; j.kind = bag.back(); bag.pop_back(); mouthAt(j.x, j.y);
    if (meal == GOO_RED && SICK.heave == HEAVES && SICK.thrown == 9) j.kind = JK_CONDOM;   // only the one
    const int d = spitDir(); j.x += DR.r(-14, 14); j.y += 6; j.vx = d * DR.r(70, 400); j.vy = -DR.r(300, 600); j.turn = DR.r(0, TAU); j.spin = d * DR.r(2, 11); j.born = g_now;
    JK.v.push_back(j); if (JK.v.size() > 80) JK.v.erase(JK.v.begin());
}
static void spitGoo(bool weak) {
    Goo g = {}; mouthAt(g.x, g.y);
    const int d = spitDir(); g.x += DR.r(-16, 16); g.vx = d * (weak ? DR.r(0, 60) : DR.r(40, 430)); g.vy = weak ? -DR.r(20, 120) : -DR.r(200, 540); g.r = DR.r(4, 10); g.stick = weak ? .1f : DR.r(.35f, 1.1f); g.born = g_now + DR.i(3000); g.color = GS.sick % GOO_COLORS;   // green, blue, and red with the game
    JK.goo.push_back(g); if (JK.goo.size() > 90) JK.goo.erase(JK.goo.begin());
}
static void gameLands() {
    SICK.fly = -1; g_icoFly = -1; sfx(180, 60, .18f, .3f, WV_NOISE); sKey(); saveState(); toast("New on your desktop: Hateris");
    if (GS.binny) bnSay("x", "So that is where it went. I ate it because I hated it.", BM_WOW, { { "Play it", "hateris" }, { "Are you okay?", "sorry" } });
}
static void sickEnd() {
    SICK.t0 = -1; SICK.ended = g_now; SICK.full = 0; bnClank(1.2f);
    if (SICK.fly < 0) bnSay("x", str(GS.sick < SICK_GAME - 1 ? "I feel lighter. There is more in there. I can feel corners." : "That was not all of it. There is something square left, and it hates me."), BM_WORRY);
    saveState();
}
static void sickTick() {
    const float dt = std::min(g_dt, .1f); double t = throwingUp() ? g_now - SICK.t0 : -1;
    if (BN.duck > 0 && throwingUp()) { SICK.t0 = -1; t = -1; }
    if (!throwingUp()) SICK.full = std::max(0.f, SICK.full - SICK_EASE * dt);
    if (throwingUp() && t > HOLD_MS && !JKART.ok) { SICK.t0 += g_dt * 1000; t = HOLD_MS; }   // he holds it until the pictures are painted
    float open = 0, lean = 0, green = GS.hateris ? 0 : sat((SICK.full - 2) / 5);
    if (throwingUp()) {
        green = 1; const double out = t - HOLD_MS; const int n = (int)floor(out / HEAVE_MS); const float k = (float)(out / HEAVE_MS) - n;
        const bool last = GS.sick + 1 >= SICK_GAME && !GS.hateris; const int all = HEAVES + (last || SICK.game);
        if (out >= 0 && n < all) {
            if (BN.say >= 0) bnQuiet();
            open = k < .75f ? 1.f : .45f; lean = spitDir() * (k < .6f ? .44f : .16f);
            if (SICK.heave <= n) { SICK.heave = n + 1; SICK.thrown = 0; sfx(190, 62, .5f, .24f, WV_SAW); sfx(1100, 260, .45f, .22f, WV_NOISE, .04f); sfx(240, 90, .4f, .14f, WV_FM, .08f); }
            if (n < HEAVES) {
                const int want = (int)(sat((k - .08f) / .5f) * 20);
                for (; SICK.thrown < want; SICK.thrown++) { if (SICK.thrown % 3 == 0) spitJunk(); else spitGoo(SICK.thrown % 8 == 1); }
            } else if (k > .2f && !SICK.game) {               // the big one
                SICK.game = true; GS.hateris = 1; SICK.fly = g_now; mouthAt(SICK.fx, SICK.fy); g_icoFly = (int)icons().size() - 1; for (int i = 0; i < 9; i++) spitGoo(false); sfx(300, 1400, .5f, .16f, WV_FM);
            }
        }
        if (n >= all) { GS.sick++; sickEnd(); }
    }
    if (SICK.fly >= 0 && g_now - SICK.fly > FLY_MS) gameLands();
    // after a while he puts everything back
    if (!throwingUp() && !JK.v.empty() && g_now - SICK.ended > CLEAN_MS && SICK.full < 1 && !SICK.cleaning && !BN.grab && GS.binny && BN.duck < 0) { SICK.cleaning = true; bnSay("x", "I am putting this back. You saw nothing.", BM_SMUG); }
    if (SICK.cleaning) {
        open = .9f; if (JK.v.empty()) SICK.cleaning = false;
        if (g_now > SICK.nextBack) for (auto& a : JK.v) if (!a.home) { SICK.nextBack = g_now + 110; a.home = true; a.go = 0; a.hx = a.x; a.hy = a.y; for (auto& b : JK.v) junkWake(b); sfx(300, 900, .12f, .05f, WV_NOISE); break; }
    }
    float mx, my; mouthAt(mx, my);
    for (size_t i = 0; i < JK.v.size();) {
        Junk& a = JK.v[i];
        if (!GS.binny && !a.home && g_now - a.born > 40000) { JK.v.erase(JK.v.begin() + i); continue; }   // nobody is here to pick it up
        if (!a.home) { i++; continue; }
        a.go += dt / .55f; const float q = sat(a.go); a.x = a.hx + (mx - a.hx) * q; a.y = a.hy + (my + 14 - a.hy) * q - 130 * sinf(q * TAU / 2); a.turn += dt * 9;
        if (a.go >= 1 || !GS.binny) { sfx(700.f + DR.i(900), 400, .05f, .06f, WV_FM); JK.v.erase(JK.v.begin() + i); } else i++;
    }
    SICK.green += (green - SICK.green) * sat(dt * (green > SICK.green ? 5.f : .8f)); SICK.open += (open - SICK.open) * sat(dt * 20); SICK.lean += (lean - SICK.lean) * sat(dt * 13);
}
// what it does to the way he looks, on top of everything else
static void sickPose(B3Pose& q) {
    q.sick = SICK.green; q.top = std::max(q.top, SICK.open * 1.02f); q.lean += SICK.lean; const float now = (float)fmod(g_now, 1e5);
    if (throwingUp()) {
        const double t = g_now - SICK.t0; const float d = (float)spitDir();
        if (t < HOLD_MS) { const float k = (float)(t / HOLD_MS); q.sq = 1 - .10f * k + .03f * sinf(now * .06f); q.lean += .03f * sinf(now * .07f); q.gx = q.gy = 0; q.open = 1; q.top = std::max(q.top, .10f * k * fabsf(sinf(now * .031f))); q.lt = q.rt = -.5f; q.ly = q.ry = -7; }
        else { q.yaw = d * .38f; q.open = SICK.open > .8f ? .10f : .5f; q.sq = 1 + .10f * SICK.open; q.gx = d * .3f; q.gy = .2f; q.hop = 0; q.lt = q.rt = -.35f; q.ly = q.ry = 0; q.lc = q.rc = 2; }
        return;
    }
    if (SICK.green > .25f) { q.open = std::min(q.open, 1 - .5f * SICK.green); q.gx = .30f * SICK.green * cosf(now * .006f); q.gy = .30f * SICK.green * sinf(now * .006f); q.lean += .05f * SICK.green * sinf(now * .0045f); }
}

// layer 0: under Binny, 1: over him
static void trashDraw(int layer) {
    ClipTo k({ 0, 0, SW, SH - BAR });
    if (!layer) { trashTick(); sickTick(); drawAllGoo(); }
    for (auto& a : JK.v) { const bool above = GS.binny && (g_now - a.born < 420 || (a.home && a.go > .35f)); if (above == (layer == 1)) drawJunk(a, a.home ? 1 - .45f * sat(a.go * 2 - 1) : 1); }
    if (layer && SICK.fly >= 0) {
        const float q = sat((float)((g_now - SICK.fly) / FLY_MS)); int x, y; iconAt((int)icons().size() - 1, x, y); const int z = SH >= 768 ? 2 : 1; x += z == 2 ? 10 : 26; y -= z == 2 ? 4 : 0;
        drawIco("hateris", (int)(SICK.fx - 16 * z + (x - SICK.fx + 16 * z) * q), (int)(SICK.fy - 16 * z + (y - SICK.fy + 16 * z) * q - SH * .28f * sinf(q * TAU / 2)), z);
    }
}
