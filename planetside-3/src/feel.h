// feel.h - how your gun feels: every number the testing range can change, and the presets to begin from.
// They count for you alone, never for the bots, in the range and in the war. "AS IT WAS" is the game before the range existed.
// "STANDARD" is what a new player gets: halfway between SNAPPY and SMOOTH, with a little luck while aiming so that the SPREAD
// upgrade has something to improve, as usbTypeF asked.
#pragma once
#include "base.h"

enum { F_DMG, F_RATE, F_HEAD, F_SPEED, F_AIM, F_READY, F_RELOAD, F_LUCK, F_HIP, F_CLIMB, F_SIDE, F_BACK, F_KICK, F_SHAKE, F_FLASH, F_SWAY, F_BOB, F_WALK, F_GRIP, F_SLIDE, F_VAULT, F_STAGGER, F_PITCH, F_BASS, F_ECHO, F_HITS, FEELS };
enum { FP_WAS, FP_SNAPPY, FP_WEIGHTY, FP_PUNCHY, FP_TACTICAL, FP_SMOOTH, FP_STANDARD, FPRESETS };
static const char* const FPNAME[FPRESETS] = { "AS IT WAS", "SNAPPY", "WEIGHTY", "PUNCHY", "TACTICAL", "SMOOTH", "STANDARD" };
struct Knob {
    const char *key, *name, *tip;
    float lo, hi;
    char unit; // x: times what the gun has, s: seconds, %: a share, n: a plain number
    float set[FPRESETS];
};
static const Knob KNOB[FEELS] = {
    { "damage", "DAMAGE", "Damage of every shot", .4f, 2.5f, 'x', { 1, 1, 1.15f, 1.1f, 1.6f, .9f, .95f } },
    { "rate", "FIRE RATE", "Shots a second", .5f, 1.6f, 'x', { 1, 1.1f, .85f, .95f, .9f, 1.1f, 1.1f } },
    { "head", "HEAD SHOTS", "Damage to the head", 1, 4, 'x', { 1.75f, 1.75f, 2, 2, 3, 1.5f, 1.65f } },
    { "speed", "BULLET SPEED", "Slow bullets make you lead a runner", .3f, 2.5f, 'x', { 1, 1.3f, .9f, 1.1f, 1.2f, 2, 1.65f } },
    { "aim", "AIM TIME", "Until the sight is up. Longer feels heavier", .04f, .6f, 's', { .10f, .13f, .28f, .18f, .24f, .12f, .125f } },
    { "ready", "RUN TO SHOT", "Out of a sprint until the gun can fire", 0, .6f, 's', { 0, .08f, .28f, .14f, .24f, .05f, .065f } },
    { "reload", "RELOAD TIME", "How long a reload takes", .5f, 1.8f, 'x', { 1, .85f, 1.2f, 1, 1.15f, .9f, .875f } },
    { "luck2", "LUCK, AIMING", "Random spread with the sight up. The SPREAD upgrade shrinks it", 0, 3, 'x', { 1, 0, 0, 0, 0, 0, .5f } },
    { "hip", "LUCK, HIP", "Random spread without aiming", 0, 3, 'x', { 1, .7f, 1.2f, .9f, 1.5f, .5f, .6f } },
    { "climb", "VIEW CLIMB", "How far a shot pushes your view up", 0, 4, 'x', { 1, .7f, 1.3f, .8f, 1.8f, .25f, .475f } },
    { "side", "VIEW SIDEWAYS", "How far your view wanders left and right", 0, 4, 'x', { 1, .5f, .9f, .7f, 1.4f, .2f, .35f } },
    { "back", "SETTLES BACK", "How much of the climb comes back by itself", 0, 1, '%', { .8f, .95f, .7f, .9f, .5f, 1, .975f } },
    { "kick", "GUN KICK", "How hard the gun itself jumps in your hands", 0, 4, 'x', { 1, 1.1f, 1.8f, 2.4f, 1.5f, .6f, .85f } },
    { "shake", "SCREEN SHAKE", "Shaking with every shot", 0, 3, 'x', { 1, .4f, 1.1f, 1.5f, .8f, 0, .2f } },
    { "flash", "MUZZLE FLASH", "Size of the fire at the muzzle", 0, 3, 'x', { 1, 1, 1.3f, 1.7f, .8f, .7f, .85f } },
    { "sway", "GUN LAG", "How far the gun trails behind your mouse", 0, 4, 'x', { 1, .7f, 2, 1.3f, 1.8f, .5f, .6f } },
    { "bob", "WALK BOB", "How much the gun moves with your steps", 0, 3, 'x', { 1, .7f, 1.6f, 1.2f, 1.4f, .5f, .6f } },
    { "walk", "MOVE SPEED", "Walking and running", .6f, 1.6f, 'x', { 1, 1.1f, .88f, 1, .85f, 1.1f, 1.1f } },
    { "grip", "QUICK FEET", "How fast you start and stop. Low has weight", 3, 30, 'n', { 13, 18, 6.5f, 11, 8, 20, 19 } },
    { "slide", "SLIDE LENGTH", "How far you slide when you crouch while running", .3f, 2.5f, 'x', { 1, 1, 1, 1, 1, 1, 1 } },
    { "vault", "CLIMB TIME", "How long it takes to get over a wall", .4f, 2, 'x', { 1, 1, 1, 1, 1, 1, 1 } },
    { "stagger", "STAGGER", "How hard a hit shoves them back", 0, 4, 'n', { 0, .6f, 1.5f, 2, 1, .3f, .45f } },
    { "pitch", "SHOT PITCH", "Lower sounds bigger", .6f, 1.5f, 'x', { 1, 1.08f, .84f, .92f, .96f, 1.12f, 1.1f } },
    { "bass", "SHOT BASS", "A deep thump under every shot", 0, 2, 'n', { 0, .3f, 1, 1.2f, .6f, .1f, .2f } },
    { "echo", "SHOT ECHO", "What comes back from the hills", 0, 3, 'x', { 1, .8f, 1.5f, 1.3f, 1.6f, .6f, .7f } },
    { "hits", "HIT SOUND", "Loudness of the click when you hit", 0, 2, 'x', { 1, 1.1f, 1, 1.4f, .6f, 1.2f, 1.15f } },
};
static void knobText(char* b, size_t n, int k, float v) {
    const char u = KNOB[k].unit;
    if (u == 'x') snprintf(b, n, "x%.2f", v);
    else if (u == 's') snprintf(b, n, "%.2f s", v);
    else if (u == '%') snprintf(b, n, "%.0f%%", v * 100);
    else snprintf(b, n, "%.1f", v);
}
// the testing range: walls to climb, in a row on the left. Each is made of blocks: middle (x across, y up, z along) and size
struct Block { float x, y, z, w, h, d; };
struct Hurdle {
    float far_, side;
    int n;
    Block b[4];
};
static const int HURDLES = 4;
static const Hurdle HURDLE[HURDLES] = {
    { 8, -12, 1, { { 0, 0, 0, 3.4f, 2.0f, .5f } } },                                                                                       // 1 m, to get over
    { 16, -12, 1, { { 0, .3f, 0, 3.4f, 2.6f, .4f } } },                                                                                     // 1.6 m
    { 24, -12, 4, { { 0, 0, 0, 3.4f, 2.0f, .4f }, { 0, 2.65f, 0, 3.4f, .7f, .4f }, { -1.25f, 1.65f, 0, .9f, 1.3f, .4f }, { 1.25f, 1.65f, 0, .9f, 1.3f, .4f } } }, // a window, its sill 1 m up
    { 33, -12, 1, { { 0, .55f, 0, 3.4f, 3.1f, 3.4f } } },                                                                                   // 2.1 m, to stand on
};
// who stands where
struct Stand {
    float far_, side, run; // run: walks this far to both sides, 0 stands still
    bool low;              // crouches now and then
    bool armed;            // shoots back when asked to
};
static const int STANDS = 18;
static const Stand STAND[STANDS] = {
    { 10, -3, 0, false, false }, { 10, 3, 0, false, false }, { 25, -6, 0, false, true }, { 25, 0, 0, false, false }, { 25, 6, 0, false, true },
    { 50, -8, 0, false, false }, { 50, 0, 0, false, true }, { 50, 8, 0, false, false }, { 100, -9, 0, false, false }, { 100, 0, 0, false, false }, { 100, 9, 0, false, false },
    { 200, -8, 0, false, false }, { 200, 8, 0, false, false }, { 17, 0, 7, false, true }, { 36, 0, 10, false, true }, { 70, 0, 12, false, false }, { 90, 0, 14, false, false }, { 31, 10, 0, true, true },
};
