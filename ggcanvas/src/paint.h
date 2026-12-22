// paint.h - the materials cupboard: pigments, paint types, supports, tools, lamps.
// Optical data is per micrometre of solid pigment in 8 bands centred on 419 456 494 531 569 606 644 681 nm.
// The curves were fitted by hand to the published look of each pigment (masstone and tint), not measured from samples.
#pragma once
#include "base.h"

struct Pigment { const char* name; const char* code; float K[8]; float s, n; float size, dens; float stain, drier, fill; };
// s: scattering strength; n: refractive index; size: grain diameter um; dens: g/cm3; fill: how much of it a tube holds
// Files store pigments by their place in this list, so new ones go at the end. The first 16 are always at hand; the rest take
// extra graphics memory, which is only asked for once one of them is used.
static const int NPIG = 32, NBASE = 16;
static const Pigment PIG[NPIG] = {
    { "Titanium White", "PW6", { .022f, .0011f, .0005f, .0004f, .0004f, .0004f, .0004f, .0004f }, 4.4f, 2.70f, 0.3f, 4.2f, .25f, 0.7f, 1.0f },
    { "Zinc White", "PW4", { .004f, .0004f, .0003f, .0002f, .0002f, .0002f, .0002f, .0002f }, 3.2f, 2.00f, 0.3f, 5.6f, .20f, 0.8f, 1.0f },
    { "Cadmium Yellow", "PY35", { 2.2f, 2.0f, .7f, .013f, .003f, .002f, .0015f, .0015f }, 2.8f, 2.40f, 0.6f, 4.8f, .30f, 0.7f, 1.0f },
    { "Hansa Yellow", "PY74", { 2.8f, 2.4f, .5f, .006f, .001f, .0006f, .0005f, .0005f }, 4.5f, 1.75f, 0.3f, 1.5f, .60f, 0.8f, 0.7f },
    { "Yellow Ochre", "PY43", { 1.1f, .8f, .44f, .17f, .05f, .033f, .028f, .023f }, 3.2f, 2.20f, 1.5f, 3.5f, .20f, 1.2f, 1.0f },
    { "Cadmium Red", "PR108", { 4.0f, 4.0f, 4.0f, 3.5f, 1.7f, .060f, .006f, .003f }, 2.6f, 2.60f, 0.7f, 4.9f, .30f, 0.7f, 1.0f },
    { "Alizarin Crimson", "PR83", { 1.2f, 1.0f, 1.8f, 2.6f, 2.2f, .3f, .035f, .01f }, 0.8f, 1.65f, 0.4f, 1.6f, .85f, 0.5f, 0.6f },
    { "Quinacridone Rose", "PV19", { .8f, .5f, 1.2f, 3.5f, 3.6f, .22f, .02f, .008f }, 1.8f, 1.70f, 0.2f, 1.5f, .80f, 0.8f, 0.5f },
    { "Burnt Sienna", "PBr7", { 1.15f, 1.0f, .9f, .67f, .29f, .12f, .08f, .068f }, 1.5f, 2.50f, 2.2f, 3.6f, .20f, 1.4f, 1.0f },
    { "Burnt Umber", "PBr7", { 1.3f, 1.25f, 1.15f, 1.0f, .74f, .49f, .36f, .29f }, 1.9f, 2.20f, 2.8f, 3.6f, .25f, 2.5f, 1.0f },
    { "Ultramarine", "PB29", { .05f, .03f, .15f, .65f, 1.3f, 1.35f, .6f, .12f }, 4.0f, 1.50f, 3.0f, 2.35f, .10f, 0.8f, 1.0f },
    { "Cobalt Blue", "PB28", { .05f, .02f, .10f, .5f, 1.0f, 1.1f, .75f, .15f }, 3.5f, 1.74f, 2.8f, 4.0f, .10f, 2.0f, 1.0f },
    { "Phthalo Blue", "PB15", { .6f, .15f, .35f, 1.6f, 5.5f, 9.0f, 9.5f, 8.5f }, 2.0f, 1.60f, 0.1f, 1.6f, .95f, 0.9f, 0.3f },
    { "Phthalo Green", "PG7", { 3.0f, 1.6f, .35f, .3f, 1.8f, 6.5f, 8.5f, 7.0f }, 2.0f, 1.60f, 0.1f, 2.0f, .95f, 0.9f, 0.3f },
    { "Viridian", "PG18", { 1.0f, .55f, .12f, .12f, .5f, 1.0f, .9f, .55f }, 0.9f, 1.90f, 4.0f, 3.4f, .10f, 0.9f, 1.0f },
    { "Ivory Black", "PBk9", { 3.2f, 3.0f, 2.9f, 2.8f, 2.7f, 2.6f, 2.55f, 2.5f }, 0.8f, 1.70f, 3.0f, 2.3f, .30f, 0.5f, 0.8f },
    { "Nickel Yellow", "PY53", { 1.3f, .55f, .15f, .015f, .008f, .007f, .006f, .006f }, 3.2f, 2.40f, 0.8f, 4.5f, .20f, 0.8f, 1.0f },
    { "Naples Yellow", "PBr24", { .55f, .32f, .19f, .09f, .035f, .018f, .014f, .012f }, 3.2f, 2.40f, 0.9f, 4.4f, .20f, 0.8f, 1.0f },
    { "Indian Yellow", "PY150", { 2.6f, 2.2f, 1.5f, .35f, .035f, .006f, .003f, .002f }, 0.6f, 1.65f, 0.2f, 1.6f, .75f, 0.8f, 0.6f },
    { "Cadmium Orange", "PO20", { 3.4f, 3.4f, 3.0f, 1.2f, .09f, .008f, .004f, .003f }, 2.7f, 2.50f, 0.7f, 4.8f, .30f, 0.7f, 1.0f },
    { "Pyrrole Red", "PR254", { 2.6f, 2.2f, 3.4f, 4.2f, 3.0f, .10f, .008f, .004f }, 4.0f, 1.85f, 0.3f, 1.6f, .60f, 0.8f, 0.6f },
    { "Quinacridone Magenta", "PR122", { .55f, .28f, 1.1f, 3.4f, 3.3f, .55f, .03f, .01f }, 1.8f, 1.70f, 0.2f, 1.5f, .80f, 0.8f, 0.5f },
    { "Dioxazine Violet", "PV23", { 1.3f, .7f, 2.6f, 6.5f, 8.0f, 7.0f, 2.6f, .45f }, 1.5f, 1.65f, 0.1f, 1.5f, .90f, 0.8f, 0.3f },
    { "Cobalt Violet", "PV14", { .06f, .10f, .35f, .75f, .70f, .25f, .06f, .03f }, 2.4f, 1.75f, 5.0f, 3.8f, .05f, 1.8f, 1.0f },
    { "Cerulean Blue", "PB35", { .16f, .05f, .04f, .12f, .42f, .75f, .60f, .35f }, 3.0f, 1.84f, 2.8f, 4.2f, .10f, 1.6f, 1.0f },
    { "Cobalt Turquoise", "PG50", { .30f, .12f, .035f, .06f, .35f, .70f, .80f, .60f }, 3.0f, 1.90f, 2.0f, 4.5f, .10f, 1.6f, 1.0f },
    { "Prussian Blue", "PB27", { .9f, .35f, .7f, 1.8f, 4.0f, 6.5f, 8.0f, 8.0f }, 0.9f, 1.56f, 0.1f, 1.8f, .85f, 1.6f, 0.4f },
    { "Chromium Oxide", "PG17", { 1.5f, 1.3f, .7f, .28f, .42f, 1.0f, 1.1f, .9f }, 3.0f, 2.50f, 0.8f, 5.2f, .20f, 0.9f, 1.0f },
    { "Green Gold", "PY129", { 2.6f, 2.3f, 1.5f, .28f, .13f, .25f, .40f, .35f }, 0.7f, 1.65f, 0.2f, 1.6f, .75f, 0.9f, 0.6f },
    { "Raw Umber", "PBr7", { 1.2f, 1.1f, .95f, .75f, .55f, .46f, .42f, .40f }, 1.6f, 2.20f, 2.5f, 3.4f, .25f, 2.3f, 1.0f },
    { "Venetian Red", "PR101", { 2.2f, 2.1f, 1.9f, 1.5f, .62f, .16f, .10f, .09f }, 3.0f, 2.70f, 0.8f, 5.0f, .25f, 1.2f, 1.0f },
    { "Mars Black", "PBk11", { 3.4f, 3.3f, 3.2f, 3.1f, 2.95f, 2.8f, 2.7f, 2.65f }, 2.0f, 2.40f, 0.5f, 5.0f, .40f, 1.0f, 0.9f } };
// The way the tubes are laid out on the bench: eight to a row, light to dark and round the color wheel
static const int SHELF[NPIG] = { 0, 1, 17, 16, 3, 2, 18, 4,   19, 5, 20, 30, 6, 7, 21, 23,   22, 10, 11, 26, 12, 24, 25, 13,   14, 27, 28, 8, 9, 29, 31, 15 };
// Stokes: v = 2/9 (rho_p - rho_w) g r^2 / mu, in um/s
static float settleSpeed(const Pigment& p) { float r = p.size * 0.5e-6f; return 2.0f / 9.0f * (p.dens - 1) * 1000 * 9.81f * r * r / 0.001f * 1e6f; }

// What comes out of the tube, by volume
struct Mix { float pig, water, solv, oil, poly, gum; };
struct PaintType { const char* name; Mix tube, medium; bool turps; float thin; const char* thinner; const char* mediumName; const char* note; };
enum { OIL, ACRYLIC, WATERCOLOR, GOUACHE, INK, TEMPERA, NTYPE };
static const PaintType TYPE[NTYPE] = {
    { "Oil", { .36f, 0, 0, .64f, 0, 0 }, { 0, 0, 0, 1, 0, 0 }, true, 0, "Turpentine", "Linseed oil", "Stays open for days. Cures by taking up oxygen." },
    { "Acrylic", { .15f, .50f, 0, 0, .35f, 0 }, { 0, .55f, 0, 0, .45f, 0 }, false, .10f, "Water", "Acrylic medium", "Dries in minutes to waterproof plastic, a bit darker." },
    { "Watercolor", { .25f, .40f, 0, 0, 0, .35f }, { 0, .7f, 0, 0, 0, .3f }, false, .88f, "Water", "Gum arabic", "Runs, blooms, settles in the paper. Lifts again when wet." },
    { "Gouache", { .35f, .50f, 0, 0, 0, .15f }, { 0, .7f, 0, 0, 0, .3f }, false, .20f, "Water", "Gum arabic", "Little binder, so air gets in: matte, chalky, opaque." },
    { "India Ink", { .06f, .90f, 0, 0, .04f, 0 }, { 0, .8f, 0, 0, .2f, 0 }, false, 0, "Water", "Shellac", "Thin as water, feathers in paper, waterproof once dry." },
    { "Egg Tempera", { .34f, .54f, 0, .0f, .12f, 0 }, { 0, .65f, 0, 0, .35f, 0 }, false, .35f, "Water", "Egg yolk", "Dries in moments, thin and satin. Built up in hatching." } };

struct Support { const char* name; float cap, soak, pin, relief, kind, pitch, oilCap, wick; float R[8]; const char* note; };
static const Support SUPPORT[] = {
    { "Cotton duck, primed", 14, .05f, 230, 62, 0, 4.6f, 3, .02f, { .82f, .90f, .91f, .92f, .92f, .92f, .92f, .92f }, "Chunky weave, acrylic primer. Dry brush catches the threads." },
    { "Portrait linen, primed", 8, .03f, 230, 26, 0, 3.1f, 2, .02f, { .82f, .90f, .91f, .92f, .92f, .92f, .92f, .92f }, "Fine tight weave for detail." },
    { "Raw linen", 70, .9f, 120, 60, 0, 3.8f, 30, .25f, { .22f, .28f, .34f, .40f, .46f, .50f, .53f, .55f }, "Bare thirsty flax. Drinks oil and leaves paint matte." },
    { "Chalk gesso panel", 60, .6f, 160, 5, 2, 9, 22, .10f, { .80f, .88f, .91f, .92f, .93f, .93f, .93f, .93f }, "Smooth wood and rabbit-skin gesso, the tempera ground." },
    { "Cold press paper", 90, .22f, 210, 62, 1, 9, 30, .22f, { .80f, .87f, .90f, .91f, .92f, .93f, .93f, .93f }, "Watercolor paper with a pebbly tooth." },
    { "Rough paper", 100, .2f, 220, 120, 1, 14, 30, .22f, { .80f, .87f, .90f, .91f, .92f, .93f, .93f, .93f }, "Deep pits. Granulating pigment pools in them." },
    { "Hot press paper", 70, .15f, 220, 9, 1, 6, 25, .15f, { .80f, .87f, .90f, .91f, .92f, .93f, .93f, .93f }, "Ironed flat. Hard edges and backruns." },
    { "Xuan rice paper", 60, 2.0f, 45, 14, 3, 6, 40, 3.0f, { .76f, .83f, .87f, .89f, .90f, .91f, .91f, .91f }, "No sizing at all. Ink feathers along the fibers." } };
static const int NSUPPORT = 8;
static const Support PALETTE = { "Glass", 0, 0, 260, 0, 2, 9, 0, 0, { .56f, .58f, .59f, .60f, .60f, .60f, .60f, .60f }, "" };

struct Tool { const char* name; float aspect, stiff, hair, contrast, tip, belly, film, scoop, mix, mm; const char* note; };
// Same order as in shape.glsl. Up to T_STIPPLER they have hairs, up to T_FINGER they carry paint, from T_SPRAY on they never touch.
enum { T_ROUND, T_FLAT, T_FILBERT, T_FAN, T_RIGGER, T_MOP, T_ANGLED, T_HAKE, T_STIPPLER, T_KNIFE, T_COMB, T_SQUEEGEE, T_ROLLER, T_SPONGE, T_FINGER, T_RAG, T_PASTEL, T_SPRAY, T_DRYER, T_TUBE, T_AIRBRUSH, T_SPATTER, NTOOL };
static const Tool TOOL[NTOOL] = {
    { "Round", 1, .25f, 2.0f, .30f, 220, 4000, 85, .45f, .35f, 6, "Sable, soft and pointed. Line width follows pressure." },
    { "Flat", .28f, .85f, 2.6f, .85f, 300, 3600, 135, .8f, .6f, 16, "Stiff hog bristles that leave furrows and drag wet paint." },
    { "Filbert", .36f, .6f, 2.2f, .55f, 280, 3200, 110, .65f, .5f, 14, "Rounded flat. Soft ends to each stroke." },
    { "Fan", .2f, .5f, 2.4f, .8f, 90, 250, 34, .6f, .55f, 24, "Splayed thin hairs for blending and grass." },
    { "Rigger", 1, .2f, 1.6f, .15f, 250, 12000, 70, .4f, .3f, 2, "Long and thin, holds enough for one long line." },
    { "Mop", 1, .08f, 3.0f, .15f, 260, 4200, 150, .35f, .22f, 22, "Very soft squirrel, a flood of water in one go." },
    { "Angled", .26f, .6f, 2.2f, .5f, 260, 3000, 105, .6f, .45f, 12, "Hairs cut on a slant. Light: a fine line from the long corner. Hard: the full width." },
    { "Hake", .15f, .1f, 2.4f, .45f, 220, 2600, 110, .35f, .2f, 38, "Wide, soft goat hair for skies, big washes and blending." },
    { "Stippler", 1, .92f, 3.2f, .9f, 170, 800, 70, .5f, .4f, 16, "Short, dense and cut flat. Dab with it for foliage and broken color." },
    { "Knife", .16f, 1, 3.0f, 0, 1400, 2600, 420, .95f, .18f, 18, "Steel palette knife. Lays thick flat slabs and scrapes back." },
    { "Comb", .10f, 1, 1.0f, 0, 30000, 0, 24, 1, .02f, 20, "Teeth that scratch lines through wet paint, down to what is under it. Carries no paint." },
    { "Squeegee", .10f, 1, 3.0f, 0, 900, 1800, 95, .9f, .3f, 42, "A long rubber blade. Drags wet paint into wide, streaked veils." },
    { "Roller", .34f, .35f, 4.0f, .55f, 130, 900, 48, .3f, .15f, 34, "Foam roller: an even coat with a fine orange-peel stipple." },
    { "Sponge", 1, .4f, 7.0f, 1.0f, 260, 1500, 70, .5f, .3f, 24, "Blotchy, broken texture." },
    { "Finger", 1, .3f, 8.0f, .1f, 60, 0, 22, .5f, .55f, 13, "Smudges wet paint and pastel. Stays dirty until you rinse it." },
    { "Rag", 1, .5f, 4, 0, 0, 0, 0, 1, 0, 20, "Lifts whatever is still wet, or re-wetted. Dusts off pastel." },
    { "Pastel", 1, 1, 1, 0, 0, 0, 0, 0, 0, 9, "A dry stick of the chosen color. Catches on the tooth of the surface. Smudge it, or wet it." },
    { "Mist", 1, 0, 1, 0, 0, 0, 0, 0, 0, 40, "Spray bottle: droplets of water, or turpentine when using oil." },
    { "Dryer", 1, 0, 1, 0, 0, 0, 0, 0, 0, 50, "Hair dryer. Drives off water. Oil barely notices." },
    { "Tube", 1, 0, 1, 0, 0, 0, 0, 0, 0, 7, "Squeezes a fat bead of paint straight on the surface." },
    { "Airbrush", 1, 0, 1, 0, 0, 0, 0, 0, 0, 18, "A soft cone of fine mist. Never touches the surface." },
    { "Spatter", 1, 0, 1, 0, 0, 0, 0, 0, 0, 44, "Paint flicked off a toothbrush: specks and a few big drops." } };
static bool dips(int t) { return t < T_RAG && t != T_COMB && t != T_FINGER; }
// tools that do nothing while they are held still
static bool idleHeld(int t) { return t == T_FLAT || t == T_ANGLED || t == T_HAKE || (t >= T_KNIFE && t <= T_ROLLER) || t == T_PASTEL; }

// ---- color -------------------------------------------------------------------------------------------------------
static float gaussLobe(float x, float a, float mu, float s1, float s2) { float t = (x - mu) / (x < mu ? s1 : s2); return a * expf(-0.5f * t * t); }
// CIE 1931 observer, Wyman/Sloan/Shirley fit
static void cmf(float l, float o[3]) {
    o[0] = gaussLobe(l, 1.056f, 599.8f, 37.9f, 31.0f) + gaussLobe(l, 0.362f, 442.0f, 16.0f, 26.7f) + gaussLobe(l, -0.065f, 501.1f, 20.4f, 26.2f);
    o[1] = gaussLobe(l, 0.821f, 568.8f, 46.9f, 40.5f) + gaussLobe(l, 0.286f, 530.9f, 16.3f, 31.1f);
    o[2] = gaussLobe(l, 1.217f, 437.0f, 11.8f, 36.0f) + gaussLobe(l, 0.681f, 459.0f, 26.0f, 13.8f);
}
static const char* LAMP[4] = { "Daylight D65", "North window", "Tungsten bulb", "Cool LED" };
static float planck(float l, float T) { float m = l * 1e-9f; return 1e-13f / (powf(m, 5) * 1e20f) / (expf(1.4388e-2f / (m * T)) - 1); }
static float lampSPD(int k, float l) {
    static const float D65[16] = { 82.8f, 93.4f, 104.9f, 117.8f, 115.9f, 109.4f, 104.8f, 104.4f, 100, 95.8f, 90, 87.7f, 83.7f, 80.2f, 78.3f, 71.6f };
    if (k == 0) { float f = clampv((l - 400) / 20, 0.0f, 14.999f); int i = (int)f; return lerpf(D65[i], D65[i + 1], f - i); }
    if (k == 1) return planck(l, 9500);
    if (k == 2) return planck(l, 2856);
    return gaussLobe(l, 1.0f, 452, 9, 12) + gaussLobe(l, 0.62f, 555, 45, 62);
}
static float g_W[3][8];
static void setLamp(int k) {
    float X[3][8] = {}, w[3] = {};
    for (float l = 390; l <= 710; l += 2) {
        float c[3]; cmf(l, c); float s = lampSPD(k, l), f = clampv((l - 418.75f) / 37.5f, 0.0f, 7.0f); int i = tmin(6, (int)f); f -= i;
        for (int j = 0; j < 3; j++) { X[j][i] += c[j] * s * (1 - f); X[j][i + 1] += c[j] * s * f; w[j] += c[j] * s; }
    }
    // the eye adapts to the lamp, though not all the way: about four fifths, done in Bradford cone space
    static const float Br[3][3] = { { .8951f, .2664f, -.1614f }, { -.7502f, 1.7135f, .0367f }, { .0389f, -.0685f, 1.0296f } }, Bi[3][3] = { { .9869929f, -.1470543f, .1599627f }, { .4323053f, .5183603f, .0492912f }, { -.0085287f, .0400428f, .9684867f } };
    static const float M[3][3] = { { 3.2404542f, -1.5371385f, -.4985314f }, { -.9692660f, 1.8760108f, .0415560f }, { .0556434f, -.2040259f, 1.0572252f } }; const float D[3] = { .95047f, 1, 1.08883f };
    float ls[3], ld[3], y = w[1]; for (int i = 0; i < 3; i++) { ls[i] = ld[i] = 0; for (int j = 0; j < 3; j++) { ls[i] += Br[i][j] * w[j] / y; ld[i] += Br[i][j] * D[j]; } }
    float keep = k == 0 ? 0.0f : 0.2f;
    for (int b = 0; b < 8; b++) {
        float c[3], x[3], v[3] = { X[0][b] / y, X[1][b] / y, X[2][b] / y };
        for (int i = 0; i < 3; i++) { c[i] = Br[i][0] * v[0] + Br[i][1] * v[1] + Br[i][2] * v[2]; c[i] *= lerpf(ld[i] / ls[i], 1, keep); }
        for (int i = 0; i < 3; i++) x[i] = Bi[i][0] * c[0] + Bi[i][1] * c[1] + Bi[i][2] * c[2];
        for (int i = 0; i < 3; i++) g_W[i][b] = M[i][0] * x[0] + M[i][1] * x[1] + M[i][2] * x[2];
    }
}
static float g_WD65[3][8];
struct RGB { float r, g, b; };
static u32 packRGB(RGB c) { auto e = [](float v) { v = clampv(v, 0.0f, 1.0f); v = v < .0031308f ? v * 12.92f : 1.055f * powf(v, 1 / 2.4f) - .055f; return (u32)(v * 255 + .5f); }; return e(c.r) | e(c.g) << 8 | e(c.b) << 16 | 0xff000000u; }
// The same Kubelka-Munk the shaders run, for swatches: um of each pigment in a binder of index nm over a flat white or black
static RGB paintColor(const float (&um)[NPIG], float nm, float ground, bool glossy = true) {
    static const float LAM[8] = { 1.146f, 1.098f, 1.055f, 1.018f, .983f, .953f, .924f, .899f }; float sc = 0; RGB o = {};
    for (int i = 0; i < NPIG; i++) { if (um[i] <= 0) continue; float m = PIG[i].n / nm; m *= m; float L = (m - 1) / (m + 2); sc += um[i] * PIG[i].s * (L * L + .004f); }
    for (int b = 0; b < 8; b++) {
        float K = 0, S = sc * LAM[b]; for (int i = 0; i < NPIG; i++) K += um[i] * PIG[i].K[b];
        float q = sqrtf(K * (K + 2 * S)), c = q < 1e-3f ? 1 : q / tanhf(tmin(q, 12.0f)), R = clampv((S - ground * (S + K) + ground * c) / (S + K - ground * S + c), 0.0f, 1.0f), k2 = glossy ? .52f : 0;
        R = .96f * (1 - k2) * R / (1 - k2 * R); o.r += R * g_W[0][b]; o.g += R * g_W[1][b]; o.b += R * g_W[2][b];
    }
    return o;
}
