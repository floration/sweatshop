// weak.h - the special spots: legs, wings, eyes, a cable, a canopy, whoever is driving. One table of where they are right now, so the light in
// the world (draw.h), the brackets on the screen (main.cpp) and the card that explains it the first time always agree. Everything
// marked is the same hot pink, and nothing else in the game is. Included by game.h, before the enemies' brains.
#pragma once

static const vec3 C_WEAK = { 1.0f, 0.20f, 0.62f };
struct Weak { vec3 p; float r; bool core; };   // core: a thing, not a person: it gets a hot light in the middle as well
static const int MAXWEAK = 6;

enum { LS_SLED, LS_HELI, LS_GROOM, LS_LIFTOP, LS_FACE, LS_DRAGON, LS_PLOW, LS_TWIN, LS_SHIELD, LS_SKATER, LS_GLIDER, LS_LIFTER, LS_FISHER, LS_SNOWMAN, LS_SANTA, LS_WORM, LS_GONDOLA, LS_GUNSLED, LS_BOB, LS_MOLE, LS_CHAMP, LS_N };
struct Lesson { const char *name, *how, *no; };   // no: what it says when a bullet does nothing
static const Lesson LESSONS[LS_N] = {
    { "SNOWMOBILE", "Pink marks the driver and the thrower. Hits there do more than double.", "" },
    { "HELICOPTER", "Pink marks the cockpit and the tail rotor. Hits there do more than double.", "" },
    { "PISTE BASHER", "Pink marks the cab and the one on the roof. Hits there do more than double.", "" },
    { "THE LIFT OPERATOR", "Bullets only hurt the pink joints in the legs. Shoot out three legs and the whole thing falls over.", "SHOOT THE LEGS" },
    { "THE MOUNTAIN ITSELF", "Only the eyes can be hurt. Shoot out both, from out here or from inside the mouth.", "SHOOT THE EYES" },
    { "THE ICE DRAGON", "Shoot out both wings, marked in pink, and it drops out of the sky. Then hit it anywhere.", "" },
    { "THE SNOWPLOW KING", "The blade stops bullets. Dodge a charge and the hood opens: shoot the pink engine, or land on it.", "THE BLADE STOPS THAT" },
    { "THE TWIN SLALOMERS", "Only the one marked in pink can be hurt, and they keep swapping.", "WRONG TWIN" },
    { "SHIELD SKIER", "The door stops bullets. Shoot the feet under it.", "SHOOT THE FEET" },
    { "FIGURE SKATER", "Bullets bounce off a spin. Shoot when the pink marker comes on.", "WAIT FOR THE SPIN TO END" },
    { "PARAGLIDER", "Shoot the pink spot on the canopy and it comes down.", "" },
    { "CHAIRLIFT GANG", "Shoot the pink clamp on the cable and the whole chair drops.", "" },
    { "ICE FISHER", "You're hooked. Shoot the line, marked in pink, before you're reeled in.", "" },
    { "LIVING SNOWMEN", "They throw their heads, and the heads are bombs. Shoot the pink one out of the air.", "" },
    { "SANTA", "Shoot the pink sack and ammo falls out. It fills up again after a moment.", "" },
    { "THE AVALANCHE WORM", "Bullets can't reach it under the snow. When it jumps out, shoot the pink head.", "WAIT TILL IT'S OUT" },
    { "ROGUE GONDOLA", "Pink marks the passengers. Hits there do more than double.", "" },
    { "SNOWBALL MACHINE GUN", "Pink marks the two towing it. Without them the gun runs away downhill.", "" },
    { "BOBSLEIGH TEAM", "Every one of the crew you shoot slows it down. Get all the pink ones.", "" },
    { "SNOW MOLE", "Bullets can't reach it under the snow. Move off the hump, then shoot it when it comes up.", "WAIT TILL IT'S UP" },
    { "THE OLD CHAMPION", "A ghost: bullets go straight through. Out-trick him with flips, grabs and rails.", "ONLY TRICKS WORK" } };

static int lessonOf(const Enemy& e) {
    switch (e.type) { case E_SLED: return LS_SLED; case E_HELI: return LS_HELI; case E_GROOM: return LS_GROOM; case F_LIFTOP: return LS_LIFTOP; case F_FACE: return e.st == 1 ? LS_FACE : -1; case F_DRAGON: return LS_DRAGON; case F_PLOW: return LS_PLOW; case F_TWIN: return LS_TWIN; case F_SHIELD: return LS_SHIELD;
    case F_SKATER: return LS_SKATER; case F_GLIDER: return e.st == 0 ? LS_GLIDER : -1; case F_LIFTER: return LS_LIFTER; case F_FISHER: return e.st == 1 ? LS_FISHER : -1; case F_SNOWMAN: return e.st ? LS_SNOWMAN : -1; case F_SANTA: return LS_SANTA; case F_WORM: return LS_WORM; case F_GONDOLA: return LS_GONDOLA;
    case F_GUNSLED: return e.st == 0 ? LS_GUNSLED : -1; case F_BOB: return LS_BOB; case F_MOLE: return LS_MOLE; case F_CHAMP: return LS_CHAMP; } return -1;
}
// where to shoot it at this moment. None: nowhere, just now (or anywhere will do)
static int weakSpots(const Enemy& e, Weak* w) {
    int n = 0; if (!e.alive) return 0; auto add = [&](vec3 p, float r, bool core = false) { if (n < MAXWEAK) { w[n].p = p; w[n].r = r; w[n].core = core; n++; } };
    switch (e.type) {
    case E_SLED: case E_HELI: case E_GROOM: case F_GONDOLA: { Sph s[MAXSPH]; const int m = rareShapes(e, s); for (int i = 0; i < m; i++) if (s[i].head) add(s[i].p, s[i].r, e.type == E_HELI); break; }
    case F_BOB: { const FootRig g = rareRig(e); for (int i = 0; i < (int)ceilf(e.hp); i++) add(rigAt(g, 0, 1.02f, 0.78f - 0.62f * i), 0.24f); break; }
    case F_LIFTOP: if (e.st != 2) { const FootRig g = rareRig(e); for (int i = 0; i < 4; i++) if (e.lg[i] > 0) { vec3 a, b, c; liftopLeg(e, g, i, a, b, c); add(b, 0.85f, true); } } break;
    case F_FACE: if (e.st == 1) { const bool in = P.pos.z > e.pos.z - 4; for (int i = 0; i < 2; i++) if (e.lg[i] > 0) add(faceEye(e, i, in), in ? 1.3f : 1.5f); } break;
    case F_DRAGON: { const FootRig g = rareRig(e); if (e.st != 2) for (int i = 0; i < 2; i++) if (e.lg[i] > 0) { const float q = i ? 1.0f : -1.0f, f = 0.9f * sinf(e.spin); add(rigAt(g, 3.1f * q, 0.55f + f * 1.05f, -0.1f), 1.0f, true); } break; }
    case F_PLOW: if (e.tb > 0) add(rigAt(rareRig(e), 0, 3.05f, -2.1f), 0.85f, true); break;
    case F_TWIN: if (e.st) { const EPose q = enemyPose(e); add(mix(q.hip, q.chest, 0.6f), 0.62f * enScale(e.type)); } break;
    case F_SKATER: if (e.st == 0) { const EPose q = enemyPose(e); add(mix(q.hip, q.chest, 0.6f), 0.55f); } break;
    case F_SHIELD: { const EPose q = enemyPose(e); add(mix(e.pos, q.hip, 0.45f), 0.36f); break; }
    case F_TOWER: { const EPose q = enemyPose(e); add(mix(q.hip, q.chest, 0.6f), 0.48f); break; }
    case F_GLIDER: if (e.st == 0) add(rigAt(rareRig(e), 0, 5.7f, 0), 0.85f, true); break;
    case F_LIFTER: if (e.lg[3] < 2) add(rigAt(rareRig(e), 0, 3.05f, 0), 0.42f, true); break;
    case F_FISHER: if (e.st == 1) add(mix(e.pos + V(0, 1.5f, 0), P.pos + V(0, 0.9f, 0), 0.45f), 0.28f, true); break;
    case F_SANTA: if (g_playT - e.lg[0] > 2.2f) add(rigAt(rareRig(e), 0, 2.05f, -1.35f), 0.80f); break;
    case F_WORM: { vec3 p; if (e.st == 2) for (int i = 0; i < 4; i++) if (wormAt(e, i, p)) { add(p, 1.15f); break; } break; }
    case F_MOLE: if (e.st == 2) add(rigAt(rareRig(e), 0, 0.85f, 0.1f), 0.55f); break; }
    return n;
}
static int weakSpot(const Prop& p, Weak* w) { if (p.kind != PR_HEAD || p.hit) return 0; w[0].p = propMid(p); w[0].r = 0.45f; w[0].core = false; return 1; }

// ---------------------------------------------------------------- the first time you meet one: a card, and the mountain holds its breath while you read
static u32 g_lessons = 0;                                                        // the ones you've had, ever (kept in the save)
static int g_lesUp = -1; static float g_lesT = 0, g_lesGap = 0, g_noT = 0; static u32 g_lesRun = 0;   // the one that's up, for how long; the ones new to you this run (their markers say SHOOT)
static void resetLessons() { g_lesUp = -1; g_lesT = g_lesGap = g_noT = 0; g_lesRun = 0; }
static const float LESSONLEN = 8;
static void lessonStart(int l) { g_lessons |= 1u << l; g_lesRun |= 1u << l; g_lesUp = l; g_lesT = 0; shoutHush(); g_bullet = tmax(g_bullet, 1.3f); g_au.ui(S_SPECIAL, 0.45f, 1.5f); LOG("lesson: %s", LESSONS[l].name); }
// a bullet that did nothing says why
static void weakNo(const Enemy& e) { const int l = lessonOf(e); if (l < 0 || !LESSONS[l].no[0] || g_attract || g_playT < g_noT) return; g_noT = g_playT + 2.5f; char b[64]; snprintf(b, sizeof b, "NO DAMAGE: %s", LESSONS[l].no); popup(b, C_WEAK, 1); }
