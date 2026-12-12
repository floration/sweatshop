// tune.h - every number worth tweaking, in one registry. Each TUNE() is a plain global float the game reads directly,
// registered with a tab, a label, its default and a slider range. The settings screen (TAB, anywhere) edits them
// live; they're saved to skiibal_tune.cfg next to the exe and loaded at start.
#pragma once
#include "base.h"

struct Tune { const char* tab; const char* name; float* v; float def, lo, hi; bool integer, world; };
static std::vector<Tune>& tunes() { static std::vector<Tune> v; return v; }
struct TuneReg { TuneReg(const char* tab, const char* name, float* p, float def, float lo, float hi, bool integer, bool world) { *p = def; Tune t = { tab, name, p, def, lo, hi, integer, world }; tunes().push_back(t); } };
#define TUNE(var, tab, name, def, lo, hi) static float var = def; static TuneReg var##_reg(tab, name, &var, def, lo, hi, false, false);
#define TUNEI(var, tab, name, def, lo, hi) static float var = def; static TuneReg var##_reg(tab, name, &var, def, lo, hi, true, false);
#define TUNEW(var, tab, name, def, lo, hi) static float var = def; static TuneReg var##_reg(tab, name, &var, def, lo, hi, false, true);   // reshapes the mountain
static const char* TUNE_TABS[] = { "SKIING", "CAMERA", "WEAPONS", "ENEMIES", "GORE+FX", "MOUNTAIN", "MUSIC", "SCORING" };
static const int TUNE_NTABS = 8;

// ---- skiing
TUNE(T_GRAV, "SKIING", "gravity", 9.8f, 2, 30)
TUNE(T_MAXSPD, "SKIING", "max speed (m/s, x3.6 = km/h)", 62, 10, 200)
TUNE(T_DRAG, "SKIING", "air drag", 0.0023f, 0, 0.012f)
TUNE(T_TUCKDRAG, "SKIING", "drag cut when tucked", 0.0010f, 0, 0.006f)
TUNE(T_FRICT, "SKIING", "snow friction", 0.3f, 0, 4)
TUNE(T_BRAKE, "SKIING", "brake strength", 6.5f, 0, 25)
TUNE(T_TURN, "SKIING", "turn rate", 2.7f, 0.3f, 8)
TUNE(T_TURNLOSS, "SKIING", "turn rate lost per m/s", 0.014f, 0, 0.06f)
TUNE(T_GRIP, "SKIING", "edge grip", 8.5f, 0.5f, 40)
TUNE(T_CARVEKEEP, "SKIING", "speed kept through a carve", 0.8f, 0, 1)
TUNE(T_SKATESPD, "SKIING", "skate (tuck) up to m/s", 17, 0, 50)
TUNE(T_SKATEACC, "SKIING", "skate acceleration", 8, 0, 40)
TUNE(T_JUMP, "SKIING", "jump power", 6.6f, 0, 25)
TUNE(T_JUMPBUF, "SKIING", "jump buffer (s)", 0.14f, 0, 0.6f)
TUNE(T_COYOTE, "SKIING", "coyote time (s)", 0.11f, 0, 0.6f)
TUNE(T_SPIN, "SKIING", "air spin rate", 8, 1, 25)
TUNE(T_FLIP, "SKIING", "air flip rate", 7, 1, 25)
TUNE(T_AIRRESP, "SKIING", "air rotation snappiness", 24, 1, 80)
TUNE(T_AIRDRAG, "SKIING", "drag in the air", 0.0016f, 0, 0.01f)
TUNE(T_LANDYAW, "SKIING", "landing: sideways tolerance (rad)", 1.1f, 0.1f, 1.6f)
TUNE(T_LANDFLIP, "SKIING", "landing: flip tolerance (rad)", 1.0f, 0.1f, 3.1f)
TUNE(T_LANDHURT, "SKIING", "landing impact that hurts", 15, 3, 80)
TUNE(T_CRASHT, "SKIING", "wipeout recovery (s)", 1.0f, 0.1f, 5)
TUNE(T_SMASHSPD, "SKIING", "tree: speed to smash through", 9, 0, 80)
TUNE(T_SMASHKEEP, "SKIING", "tree: speed kept smashing it", 0.72f, 0, 1)
TUNE(T_SMASHDMG, "SKIING", "tree: smash damage", 10, 0, 100)
TUNE(T_RUSH, "SKIING", "score boost strength", 1, 0, 6)
TUNE(T_RUSHCAP, "SKIING", "score boost stops at m/s", 58, 0, 200)
TUNE(T_HP, "SKIING", "max health", 100, 5, 1000)
TUNE(T_REGEN, "SKIING", "health regen /s", 5, 0, 100)
// ---- camera & feel
TUNE(T_FOV, "CAMERA", "field of view", 80, 50, 130)
TUNE(T_FOVSPD, "CAMERA", "fov widening per m/s", 0.65f, 0, 3)
TUNE(T_FOVSPDMAX, "CAMERA", "fov widening max", 24, 0, 70)
TUNE(T_FOVKICK, "CAMERA", "fov punch on boost", 1.8f, 0, 8)
TUNE(T_FOVKICKMAX, "CAMERA", "fov punch max", 16, 0, 50)
TUNE(T_EYE, "CAMERA", "eye height", 1.62f, 0.4f, 4)
TUNE(T_SHAKE, "CAMERA", "screen shake", 1, 0, 4)
TUNE(T_RUMBLE, "CAMERA", "speed rumble", 1, 0, 6)
TUNE(T_HITSTOP, "CAMERA", "hitstop (freeze on kills)", 1, 0, 4)
TUNE(T_LINES, "CAMERA", "speed lines", 1, 0, 4)
TUNE(T_SMEAR, "CAMERA", "speed blur", 1, 0, 4)
TUNE(T_FLASH, "CAMERA", "white/red flashes", 1, 0, 4)
TUNE(T_VIGNETTE, "CAMERA", "vignette", 1, 0, 3)
TUNE(T_VIEWKICK, "CAMERA", "landing camera dip", 1, 0, 5)
// ---- weapons
TUNEI(T_RIFLEMAG, "WEAPONS", "rifle: rounds", 5, 1, 100)
TUNE(T_RIFLEBOLT, "WEAPONS", "rifle: bolt time (s)", 0.36f, 0.02f, 3)
TUNE(T_RIFLERELOAD, "WEAPONS", "rifle: reload (s)", 1.1f, 0, 6)
TUNEI(T_RIFLEPIERCE, "WEAPONS", "rifle: goes through people (0/1)", 1, 0, 1)
TUNEI(T_AKMAG, "WEAPONS", "minigun: belt", 300, 1, 2000)
TUNE(T_AKRATE, "WEAPONS", "minigun: time between shots", 0.034f, 0.008f, 0.3f)
TUNE(T_MGSPIN, "WEAPONS", "minigun: spin-up time (s)", 0.3f, 0, 2)
TUNE(T_AKRELOAD, "WEAPONS", "minigun: reload (s)", 1.8f, 0, 6)
TUNE(T_AKBODY, "WEAPONS", "minigun: body damage (1 = a man)", 0.6f, 0, 5)
TUNE(T_AKHEAD, "WEAPONS", "minigun: head damage", 3, 0, 10)
TUNE(T_AKSPREAD, "WEAPONS", "minigun: hip spread", 0.02f, 0, 0.25f)
TUNE(T_AKADS, "WEAPONS", "minigun: aimed spread", 0.008f, 0, 0.1f)
TUNE(T_AKCLIMB, "WEAPONS", "minigun: muzzle climb", 0.0015f, 0, 0.06f)
TUNEI(T_MGPIERCE, "WEAPONS", "minigun: goes through people (0/1)", 1, 0, 1)
TUNEI(T_RPGMAG, "WEAPONS", "RPG: rockets per reload", 1, 1, 50)
TUNE(T_RPGRELOAD, "WEAPONS", "RPG: reload (s)", 1.15f, 0, 6)
TUNE(T_RPGSPD, "WEAPONS", "RPG: rocket speed", 70, 5, 400)
TUNE(T_RPGRAD, "WEAPONS", "RPG: kill radius", 7.5f, 0.5f, 50)
TUNE(T_RPGFIRE, "WEAPONS", "RPG: set-alight radius", 11, 0, 70)
TUNE(T_RPGTREES, "WEAPONS", "RPG: tree-felling radius", 6.5f, 0, 50)
TUNE(T_RPGFUSE, "WEAPONS", "RPG: proximity fuse", 2.2f, 0, 15)
TUNE(T_RPGPUSH, "WEAPONS", "RPG: blast push on you", 19, 0, 120)
TUNE(T_RPGSELF, "WEAPONS", "RPG: blast damage to you", 14, 0, 200)
TUNE(T_FLRANGE, "WEAPONS", "flamer: range", 18, 2, 80)
TUNE(T_FLCONE, "WEAPONS", "flamer: stream narrowness", 0.93f, 0.5f, 0.999f)
TUNE(T_FLHEAT, "WEAPONS", "flamer: heat per second", 0.27f, 0, 2)
TUNE(T_FLCOOL, "WEAPONS", "flamer: cooling per second", 0.55f, 0, 4)
TUNE(T_BURN, "WEAPONS", "burning man: seconds to pop", 1.15f, 0.05f, 6)
TUNE(T_BURNSPREAD, "WEAPONS", "burning man: spread radius", 2.6f, 0, 15)
TUNE(T_AXET, "WEAPONS", "chainsaw: rev-up time (s)", 0.15f, 0, 2)
TUNE(T_AXEREACH, "WEAPONS", "chainsaw: reach", 4.4f, 1, 20)
TUNE(T_AXELUNGE, "WEAPONS", "chainsaw: lunge speed", 10, 0, 40)
TUNE(T_AXELUNGER, "WEAPONS", "chainsaw: lunge range", 14, 0, 50)
TUNE(T_AKTREE, "WEAPONS", "minigun: damage to trees (1 = down)", 0.08f, 0, 1)
TUNE(T_AXETREE, "WEAPONS", "chainsaw: tree cut per second", 2.2f, 0, 20)
TUNE(T_RIFLETREE, "WEAPONS", "rifle: damage to trees", 1, 0, 1)
// ---- enemies
TUNEI(T_ENMAX, "ENEMIES", "max at once", 14, 0, 80)
TUNE(T_ENBASE, "ENEMIES", "how many at the start", 3, 0, 40)
TUNE(T_ENPERKM, "ENEMIES", "extra per km", 3.5f, 0, 30)
TUNE(T_ENSPAWN, "ENEMIES", "spawn interval (s)", 4, 0.1f, 20)
TUNE(T_ENHP, "ENEMIES", "skier/boarder health", 1, 0.05f, 10)
TUNE(T_LOBHP, "ENEMIES", "lobber health", 1.7f, 0.05f, 10)
TUNE(T_ENSPEED, "ENEMIES", "top speed x", 1, 0.2f, 3)
TUNE(T_ENCATCH, "ENEMIES", "how much faster than you they may go", 14, 0, 60)
TUNE(T_ENACC, "ENEMIES", "acceleration", 13, 1, 60)
TUNE(T_ENTHROW, "ENEMIES", "throw rate x", 1, 0, 5)
TUNE(T_ENAIM, "ENEMIES", "throw inaccuracy x", 1, 0, 5)
TUNE(T_BALLDMG, "ENEMIES", "snowball damage", 12, 0, 100)
TUNE(T_LOBDMG, "ENEMIES", "lobber snowball damage", 17, 0, 100)
TUNE(T_BALLG, "ENEMIES", "snowball gravity", 7, 0, 30)
TUNE(T_TIMBER, "ENEMIES", "chance a tree kills them", 0.35f, 0, 1)
// ---- gore & effects
TUNE(T_BLOOD, "GORE+FX", "blood spray amount", 2, 0, 8)
TUNE(T_GIBS, "GORE+FX", "chunks/bones per body", 2, 0, 8)
TUNE(T_DECALS, "GORE+FX", "blood on the snow", 2, 0, 8)
TUNE(T_GOREPOW, "GORE+FX", "gore launch force", 1, 0, 5)
TUNE(T_GIBLIFE, "GORE+FX", "chunks last (s)", 5, 0.5f, 60)
TUNEI(T_GIBMAX, "GORE+FX", "max chunks", 900, 20, 4000)
TUNEI(T_PARTMAX, "GORE+FX", "max particles", 8000, 200, 30000)
TUNE(T_SPECIAL, "GORE+FX", "special kill slow-mo (s)", 0.7f, 0, 3)
TUNE(T_EXPLFX, "GORE+FX", "explosion size (fx)", 1, 0, 6)
TUNE(T_SMOKE, "GORE+FX", "smoke amount", 1, 0, 6)
TUNE(T_FIREFX, "GORE+FX", "flame amount", 1, 0, 6)
TUNE(T_SNOWFX, "GORE+FX", "snow spray amount", 1, 0, 6)
TUNEI(T_FLAKES, "GORE+FX", "snowfall flakes", 260, 0, 2000)
// ---- the mountain (changing these rebuilds the terrain)
TUNEW(T_SLOPE, "MOUNTAIN", "steepness", 0.30f, 0, 1.2f)
TUNEW(T_PATHA1, "MOUNTAIN", "path: big bends size (m)", 62, 0, 300)
TUNEW(T_PATHW1, "MOUNTAIN", "path: big bends length", 250, 40, 1500)
TUNEW(T_PATHA2, "MOUNTAIN", "path: S-bends size (m)", 34, 0, 200)
TUNEW(T_PATHW2, "MOUNTAIN", "path: S-bends length", 104, 20, 800)
TUNEW(T_PATHA3, "MOUNTAIN", "path: wiggles size (m)", 13, 0, 100)
TUNEW(T_PATHW3, "MOUNTAIN", "path: wiggles length", 52, 10, 400)
TUNEW(T_RUNW, "MOUNTAIN", "run width (trees start)", 17, 3, 80)
TUNEW(T_FORESTEDGE, "MOUNTAIN", "forest edge softness", 19, 1, 80)
TUNEW(T_TREES, "MOUNTAIN", "forest density", 0.88f, 0, 1)
TUNEW(T_VALLEY, "MOUNTAIN", "valley wall steepness", 0.0026f, 0, 0.02f)
TUNEW(T_KICKERS, "MOUNTAIN", "kicker chance", 0.88f, 0, 1)
TUNEW(T_KICKH, "MOUNTAIN", "kicker size x", 1, 0.2f, 4)
TUNEW(T_MOGUL, "MOUNTAIN", "mogul height", 0.55f, 0, 3)
TUNEW(T_ROLL, "MOUNTAIN", "rolling bumps", 7, 0, 40)
TUNE(T_FOG, "MOUNTAIN", "fog x", 1, 0, 5)
TUNE(T_VIEWR, "MOUNTAIN", "draw distance", 205, 60, 320)
// ---- music & sound
TUNE(T_MASTER, "MUSIC", "master volume", 0.8f, 0, 1.5f)
TUNE(T_MUSVOL, "MUSIC", "music volume", 0.7f, 0, 1.5f)
TUNE(T_SFXVOL, "MUSIC", "sound effects volume", 1, 0, 2)
TUNE(T_WINDVOL, "MUSIC", "wind + ski noise", 1, 0, 3)
TUNE(T_MUSBASE, "MUSIC", "excitement: base", 0.12f, 0, 1)
TUNE(T_MUSSPEED, "MUSIC", "excitement from speed", 0.55f, 0, 2)
TUNE(T_MUSSPEEDREF, "MUSIC", "speed for full excitement (m/s)", 45, 5, 150)
TUNE(T_MUSSCORE, "MUSIC", "excitement from score/combo", 0.4f, 0, 2)
TUNE(T_MUSENEMY, "MUSIC", "excitement per enemy near", 0.06f, 0, 0.5f)
TUNE(T_MUSTEMPO, "MUSIC", "tempo push when excited", 0.10f, 0, 0.6f)
TUNE(T_MUSTHREAT, "MUSIC", "intensity growth with distance", 1, 0, 4)
TUNE(T_MUSREACT, "MUSIC", "how fast music reacts", 1, 0.1f, 10)
// ---- scoring
TUNE(T_COMBOT, "SCORING", "combo timer (s)", 3.2f, 0.3f, 20)
TUNE(T_PTS, "SCORING", "points x", 1, 0, 10)
TUNE(T_KILLPTS, "SCORING", "kill points", 100, 0, 2000)
TUNE(T_HEADPTS, "SCORING", "headshot points", 250, 0, 5000)
TUNE(T_TRICKPTS, "SCORING", "trick points x", 1, 0, 10)
TUNE(T_CLOSEPTS, "SCORING", "close call points", 40, 0, 1000)

static bool g_tuneWorldDirty = false;
static void saveTunes() {
    FILE* f = fopen("skiibal_tune.cfg", "w"); if (!f) return;
    for (auto& t : tunes()) if (*t.v != t.def) fprintf(f, "%s %.6g\n", t.name, *t.v);
    fclose(f);
}
static void loadTunes() {
    FILE* f = fopen("skiibal_tune.cfg", "r"); if (!f) return; char line[256];
    while (fgets(line, sizeof line, f)) {
        char* sp = strrchr(line, ' '); if (!sp) continue; *sp = 0; float v = (float)atof(sp + 1);
        for (auto& t : tunes()) if (!strcmp(t.name, line)) { *t.v = clampf(v, t.lo, t.hi); if (t.integer) *t.v = floorf(*t.v + 0.5f); }
    }
    fclose(f);
}
