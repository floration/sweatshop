// paint.h - the materials cupboard: pigments, paint types, supports, tools, lamps.
// Optical data is per micrometre of solid pigment in 8 bands centred on 419 456 494 531 569 606 644 681 nm.
// The curves were fitted by hand to the published look of each pigment (masstone and tint), not measured from samples.
#pragma once
#include "base.h"

struct Pigment { const char* name; const char* code; float K[8]; float s, n; float size, dens; float stain, drier, fill; };
// s: scattering strength; n: refractive index; size: grain diameter um; dens: g/cm3; fill: how much of it a tube holds
// Files store pigments by their place in this list, so new ones go at the end. The first 16 are always at hand; the rest take
// extra graphics memory, which is only asked for once one of them is used.
// From 32 on they are the ones that are more than a color: metal flakes, pearl, and four that glow under ultraviolet.
static const int NPIG = 40, NBASE = 16;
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
    { "Mars Black", "PBk11", { 3.4f, 3.3f, 3.2f, 3.1f, 2.95f, 2.8f, 2.7f, 2.65f }, 2.0f, 2.40f, 0.5f, 5.0f, .40f, 1.0f, 0.9f },
    { "Silver", "metal", { .016f, .014f, .013f, .012f, .012f, .012f, .012f, .012f }, 6.0f, 2.70f, 3.0f, 2.7f, .20f, 0.8f, 0.9f },
    { "Gold", "metal", { 1.7f, 1.6f, .85f, .19f, .060f, .018f, .009f, .006f }, 6.0f, 2.70f, 3.0f, 6.0f, .20f, 0.8f, 0.9f },
    { "Copper", "metal", { .95f, .80f, .68f, .55f, .30f, .050f, .014f, .008f }, 6.0f, 2.70f, 3.0f, 6.5f, .20f, 0.8f, 0.9f },
    { "Pearl", "mica", { .003f, .003f, .002f, .002f, .002f, .002f, .002f, .002f }, 1.4f, 2.10f, 4.0f, 3.2f, .10f, 0.8f, 0.8f },
    { "Neon Pink", "UV", { .15f, .22f, .9f, 1.6f, 1.2f, .03f, .003f, .003f }, 4.0f, 1.75f, 2.0f, 1.3f, .30f, 0.8f, 1.0f },
    { "Neon Yellow", "UV", { 1.6f, 1.2f, .12f, .003f, .003f, .008f, .015f, .02f }, 4.0f, 1.75f, 2.0f, 1.3f, .30f, 0.8f, 1.0f },
    { "Neon Blue", "UV", { .06f, .03f, .06f, .16f, .30f, .40f, .40f, .35f }, 3.5f, 1.75f, 2.0f, 1.3f, .30f, 0.8f, 1.0f },
    { "Glow Green", "UV", { .10f, .05f, .01f, .006f, .012f, .03f, .035f, .035f }, 2.4f, 1.85f, 4.0f, 3.6f, .10f, 0.8f, 1.0f } };
// The way the tubes are laid out on the bench: eight to a row, light to dark and round the color wheel
static const int SHELF[NPIG] = { 0, 1, 17, 16, 3, 2, 18, 4,   19, 5, 20, 30, 6, 7, 21, 23,   22, 10, 11, 26, 12, 24, 25, 13,   14, 27, 28, 8, 9, 29, 31, 15,   32, 33, 34, 35, 36, 37, 38, 39 };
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

// cap: how many um of water it can hold. kind: see supportH in common.glsl, and behind the point how flecked it is (up to .45).
// R: how much light it returns in 8 bands, violet to red. Paintings know their surface by its number, so new ones go at the end.
struct Support { const char* name; float cap, soak, pin, relief, kind, pitch, oilCap, wick; float R[8]; const char* note; };
static const Support SUPPORT[] = {
    { "Cotton duck, primed", 14, .05f, 230, 62, 0, 4.6f, 3, .02f, { .82f, .90f, .91f, .92f, .92f, .92f, .92f, .92f }, "Chunky weave, acrylic primer. Dry brush catches the threads." },
    { "Portrait linen, primed", 8, .03f, 230, 26, 0, 3.1f, 2, .02f, { .82f, .90f, .91f, .92f, .92f, .92f, .92f, .92f }, "Fine tight weave for detail." },
    { "Raw linen", 70, .9f, 120, 60, 0, 3.8f, 30, .25f, { .22f, .28f, .34f, .40f, .46f, .50f, .53f, .55f }, "Bare thirsty flax. Drinks oil and leaves paint matte." },
    { "Chalk gesso panel", 60, .6f, 160, 5, 2, 9, 22, .10f, { .80f, .88f, .91f, .92f, .93f, .93f, .93f, .93f }, "Smooth wood and rabbit-skin gesso, the tempera ground." },
    { "Cold press paper", 90, .22f, 210, 62, 1, 9, 30, .22f, { .80f, .87f, .90f, .91f, .92f, .93f, .93f, .93f }, "Watercolor paper with a pebbly tooth." },
    { "Rough paper", 100, .2f, 220, 120, 1, 14, 30, .22f, { .80f, .87f, .90f, .91f, .92f, .93f, .93f, .93f }, "Deep pits. Granulating pigment pools in them." },
    { "Hot press paper", 70, .15f, 220, 9, 1, 6, 25, .15f, { .80f, .87f, .90f, .91f, .92f, .93f, .93f, .93f }, "Ironed flat. Hard edges and backruns." },
    { "Xuan rice paper", 60, 2.0f, 45, 14, 3, 6, 40, 3.0f, { .76f, .83f, .87f, .89f, .90f, .91f, .91f, .91f }, "No sizing at all. Ink feathers along the fibers." },
    { "Marbling bath", 0, 0, 200, 0, 2, 9, 0, 0, { .50f, .58f, .63f, .65f, .64f, .62f, .60f, .58f }, "Thickened water. Drop paint, swirl it, then lay paper on it." },
    // canvas
    { "Fine cotton, primed", 12, .04f, 230, 34, 0, 3.5f, 3, .02f, { .84f, .91f, .92f, .93f, .93f, .93f, .93f, .93f }, "Light, even weave in bright white. Between the duck and the linen." },
    { "Heavy duck, primed", 18, .06f, 225, 98, 0, 6.8f, 4, .03f, { .74f, .84f, .87f, .89f, .90f, .91f, .91f, .91f }, "Thick threads, warm white. Made for big stiff brushes." },
    { "Canvas board", 16, .06f, 225, 42, 0, 4.1f, 4, .02f, { .78f, .84f, .85f, .85f, .85f, .85f, .85f, .85f }, "Cotton glued on card, a flat and slightly gray white. For studies." },
    { "Raw cotton duck", 80, 1.3f, 100, 66, .14f, 4.8f, 32, .45f, { .47f, .57f, .64f, .69f, .73f, .76f, .77f, .78f }, "Unprimed, cream, with bits of seed in it. Thin paint stains it and spreads." },
    { "Clear primed linen", 10, .04f, 225, 34, .08f, 3.6f, 3, .02f, { .25f, .31f, .38f, .44f, .50f, .54f, .57f, .59f }, "The color of flax, under a clear size. Paint stays on top." },
    { "Burlap", 95, 1.0f, 130, 175, .16f, 10.5f, 36, .35f, { .13f, .17f, .23f, .30f, .37f, .42f, .45f, .48f }, "Jute sacking, about the coarsest there is. Takes a lot of paint to fill." },
    { "Light gray canvas", 14, .05f, 230, 56, 0, 4.4f, 3, .02f, { .52f, .57f, .58f, .58f, .57f, .57f, .57f, .57f }, "Primed in a light cool gray. Easier to judge lights on than white." },
    { "Mid gray canvas", 14, .05f, 230, 56, 0, 4.4f, 3, .02f, { .20f, .21f, .21f, .21f, .21f, .21f, .21f, .21f }, "Neutral middle gray: lights and darks both show from the first stroke." },
    { "Umber toned canvas", 14, .05f, 230, 40, 0, 3.8f, 3, .02f, { .08f, .10f, .13f, .18f, .24f, .28f, .31f, .33f }, "A warm brown ground, as the old masters liked it. Build up the lights." },
    { "Black canvas", 14, .05f, 230, 56, 0, 4.4f, 3, .02f, { .032f, .032f, .031f, .031f, .031f, .031f, .031f, .032f }, "Primed black. Only opaque paint shows up." },
    // paper, white and cream
    { "Bristol, plate finish", 40, .08f, 225, 3, 1, 4, 18, .08f, { .86f, .92f, .93f, .93f, .93f, .93f, .93f, .93f }, "Bright white and polished smooth. For pen, ink and fine pencil." },
    { "Cartridge paper", 65, .45f, 170, 17, 1, 3.8f, 28, .35f, { .73f, .82f, .86f, .88f, .89f, .90f, .90f, .90f }, "Everyday drawing paper: fine tooth, a little off white. Buckles under washes." },
    { "Cream drawing paper", 70, .35f, 180, 28, 1, 5, 28, .3f, { .58f, .69f, .76f, .81f, .84f, .86f, .87f, .87f }, "Warm cream with a medium tooth, for charcoal and chalk." },
    { "Extra rough paper", 115, .22f, 220, 165, 1, 20, 34, .24f, { .75f, .83f, .87f, .89f, .90f, .91f, .91f, .91f }, "Handmade, natural white, with craters. A dry brush barely touches it." },
    { "Etching paper", 120, 1.3f, 95, 24, 1, 7, 36, 1.1f, { .72f, .80f, .84f, .87f, .88f, .89f, .89f, .89f }, "Thick soft cotton, hardly sized. Drinks washes and softens every edge." },
    { "Laid paper, ivory", 65, .4f, 175, 22, 4, 5.4f, 28, .3f, { .64f, .74f, .80f, .84f, .86f, .87f, .88f, .88f }, "The fine lines of the paper mould show through charcoal and chalk." },
    { "Mulberry paper", 60, 1.6f, 60, 24, 3.18f, 6, 38, 2.2f, { .60f, .70f, .76f, .80f, .83f, .85f, .85f, .85f }, "Long strands of bark in a soft cream sheet. Ink runs along them." },
    // paper, toned and special
    { "Recycled paper", 70, .7f, 140, 20, 1.26f, 4.5f, 30, .6f, { .50f, .56f, .59f, .61f, .62f, .62f, .62f, .62f }, "Grayish white, full of flecks." },
    { "Light gray paper", 70, .3f, 190, 24, 1.04f, 5, 28, .28f, { .47f, .51f, .52f, .52f, .52f, .51f, .51f, .51f }, "Cool pale gray, medium tooth." },
    { "Warm gray paper", 70, .3f, 190, 34, 1.08f, 6, 28, .28f, { .25f, .29f, .31f, .33f, .35f, .36f, .37f, .37f }, "Stone gray, a coarser tooth. White chalk and black charcoal both sing on it." },
    { "Dark gray paper", 70, .3f, 190, 30, 1.05f, 5.5f, 28, .28f, { .085f, .09f, .09f, .09f, .09f, .09f, .09f, .09f }, "Slate gray, for pastel and light pencils." },
    { "Laid paper, gray", 65, .4f, 175, 26, 4.10f, 5.4f, 28, .3f, { .33f, .37f, .39f, .40f, .40f, .40f, .39f, .39f }, "Ribbed pastel paper with a few fibers in it." },
    { "Toned tan paper", 70, .35f, 185, 20, 1.12f, 4.5f, 28, .3f, { .24f, .31f, .38f, .45f, .51f, .55f, .57f, .58f }, "Sketchbook tan with small fibers. Draw the darks, then add the lights." },
    { "Black paper", 65, .3f, 190, 22, 1.03f, 5, 26, .28f, { .030f, .030f, .029f, .029f, .029f, .030f, .030f, .031f }, "For gouache, chalk, metallics and glowing colors." },
    { "Sanded paper, buff", 22, .25f, 200, 26, 6, 3, 12, .06f, { .40f, .50f, .58f, .64f, .69f, .72f, .73f, .74f }, "Fine grit that files pastel off the stick and holds many layers." },
    { "Sanded paper, gray", 22, .25f, 200, 44, 6, 3, 12, .06f, { .19f, .20f, .20f, .20f, .20f, .20f, .20f, .20f }, "Coarser grit. It eats soft pastel and wears brushes out." },
    { "Newsprint", 45, 1.5f, 80, 9, 1.18f, 4, 30, 1.2f, { .36f, .46f, .53f, .58f, .61f, .63f, .64f, .65f }, "Thin, cheap, gray and thirsty. For warm-ups in charcoal." },
    { "Kraft paper", 45, .4f, 160, 9, 4.16f, 2.8f, 24, .3f, { .12f, .17f, .24f, .32f, .39f, .44f, .47f, .49f }, "Brown wrapping paper with faint ribs. White gouache glows on it." },
    // board
    { "Corrugated cardboard", 60, .8f, 130, 55, 5.22f, 32, 34, .6f, { .15f, .20f, .27f, .35f, .42f, .47f, .50f, .52f }, "A shipping box, flutes and all. Wet paint sinks in and dries matte." },
    { "White cardboard", 50, .6f, 150, 28, 5.05f, 24, 30, .4f, { .68f, .75f, .77f, .78f, .78f, .78f, .78f, .78f }, "A bleached face over fine flutes, slightly gray." },
    { "Gray chipboard", 80, 1.1f, 105, 14, 1.36f, 5, 36, .8f, { .22f, .25f, .27f, .28f, .29f, .30f, .30f, .30f }, "The back of a sketch pad: pressed waste paper, dull and very thirsty." },
    { "Mat board, off white", 70, .5f, 160, 12, 1, 5, 30, .35f, { .66f, .74f, .78f, .80f, .82f, .83f, .83f, .83f }, "Thick, stiff and finely textured, in a soft bone white." },
    { "Raw hardboard", 26, .25f, 190, 5, 2.20f, 7, 18, .12f, { .055f, .075f, .10f, .15f, .21f, .26f, .29f, .32f }, "Smooth dark brown pressed wood. Unprimed, so oil sinks in." },
    { "Birch plywood", 40, .45f, 170, 22, 7, 9, 26, .2f, { .34f, .43f, .52f, .60f, .66f, .70f, .72f, .74f }, "Bare pale wood. The grain shows through anything thin." } };
static const int NSUPPORT = sizeof SUPPORT / sizeof *SUPPORT, BATH = 8;
// the order in which they are offered
struct Rack { const char* name; int n, s[13]; };
static const Rack RACK[] = { { "Canvas", 13, { 9, 0, 10, 11, 1, 2, 12, 13, 14, 15, 16, 17, 18 } }, { "Paper, white and cream", 11, { 19, 6, 20, 21, 4, 5, 22, 23, 24, 7, 25 } },
    { "Paper, toned and special", 11, { 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36 } }, { "Board", 7, { 3, 40, 39, 37, 38, 41, 42 } }, { "Bath", 1, { BATH } } };
static const Support PALETTE = { "Glass", 0, 0, 260, 0, 2, 9, 0, 0, { .56f, .58f, .59f, .60f, .60f, .60f, .60f, .60f }, "" };

struct Tool { const char* name; float aspect, stiff, hair, contrast, tip, belly, film, scoop, mix, mm; const char* note; };
// Same order as in shape.glsl. Up to T_STIPPLER they have hairs, up to T_FINGER they carry paint, from T_SPRAY on they never touch.
enum { T_ROUND, T_FLAT, T_FILBERT, T_FAN, T_RIGGER, T_MOP, T_ANGLED, T_HAKE, T_STIPPLER, T_KNIFE, T_COMB, T_SQUEEGEE, T_ROLLER, T_SPONGE, T_FINGER, T_RAG, T_PASTEL, T_SPRAY, T_DRYER, T_TUBE, T_AIRBRUSH, T_SPATTER,
    // these are handled by craft.comp and warp.comp
    T_PENCIL, T_CHARCOAL, T_CRAYON, T_OILSTICK, T_NIB, T_MASK, T_TAPE, T_STENCIL, T_PEEL, T_SALT, T_ALCOHOL, T_POUR, T_SAND, T_SCRAPER, T_SOLVENT, T_VARNISH, T_LEAF, T_PASTE, T_WAX, T_HEAT, T_STAMP, T_PRESS, T_PRINT, T_FOLD, T_STYLUS,
    // back to stroke.comp. New ones go at the end, because saved paintings know the tools by number.
    T_CAN,
    // a brush of one hair. The shaders take it for a rigger.
    T_HAIR, NTOOL };
static const Tool TOOL[NTOOL] = {
    { "Round", 1, .25f, 2.0f, .30f, 220, 4000, 85, .45f, .35f, 6, "Sable, soft and pointed. Line width follows pressure." },
    { "Flat", .28f, .85f, 2.6f, .85f, 300, 3600, 135, .8f, .6f, 16, "Stiff hog bristles that leave furrows and drag wet paint." },
    { "Filbert", .36f, .6f, 2.2f, .55f, 280, 3200, 110, .65f, .5f, 14, "Rounded flat. Soft ends to each stroke." },
    { "Fan", .2f, .5f, 2.4f, .8f, 90, 250, 34, .6f, .55f, 24, "Splayed thin hairs for blending and grass. Click to tap with it: every tuft leaves a leaf." },
    { "Rigger", 1, .2f, 1.6f, .15f, 250, 12000, 70, .4f, .3f, 2, "Long and thin, holds enough for one long line." },
    { "Mop", 1, .08f, 3.0f, .15f, 260, 4200, 150, .35f, .22f, 22, "Very soft squirrel, a flood of water in one go." },
    { "Angled", .26f, .6f, 2.2f, .5f, 260, 3000, 105, .6f, .45f, 12, "Hairs cut on a slant. Light: a fine line from the long corner. Hard: the full width." },
    { "Hake", .15f, .1f, 2.4f, .45f, 220, 2600, 110, .35f, .2f, 38, "Wide, soft goat hair for skies, big washes and blending." },
    { "Stippler", 1, .92f, 3.2f, .9f, 170, 800, 70, .5f, .4f, 16, "Short, dense and cut flat. Dab with it for foliage and broken color." },
    { "Knife", .16f, 1, 3.0f, 0, 1400, 2600, 420, .95f, .18f, 18, "Palette knife. Spread slabs, press lines with the edge, scrape back, or pat and pull up peaks." },
    { "Comb", .10f, 1, 1.0f, 0, 30000, 0, 24, 1, .02f, 20, "Scratches through wet paint to what is under it. The handle end draws one line and piles the paint up beside it." },
    { "Squeegee", .10f, 1, 3.0f, 0, 900, 1800, 95, .9f, .3f, 42, "A long rubber blade. Drags wet paint into wide, streaked veils." },
    { "Roller", .34f, .35f, 4.0f, .55f, 130, 900, 48, .3f, .15f, 34, "Foam roller: an even coat with a fine orange-peel stipple." },
    { "Sponge", 1, .4f, 7.0f, 1.0f, 260, 1500, 70, .5f, .3f, 24, "Blotchy, broken texture." },
    { "Finger", 1, .3f, 8.0f, .1f, 60, 0, 22, .5f, .55f, 13, "Smudges wet paint and pastel. Stays dirty until you rinse it." },
    { "Rag", 1, .5f, 4, 0, 0, 0, 0, 1, 0, 20, "Lifts whatever is still wet, or re-wetted. Dusts off pastel. The eraser takes pencil and charcoal off, the kneaded one lightens them." },
    { "Pastel", 1, 1, 1, 0, 0, 0, 0, 0, 0, 9, "A dry stick of the chosen color. Catches on the tooth of the surface. Smudge it, or wet it." },
    { "Mist", 1, 0, 1, 0, 0, 0, 0, 0, 0, 40, "Spray bottle: droplets of water, or turpentine when using oil." },
    { "Dryer", 1, 0, 1, 0, 0, 0, 0, 0, 0, 50, "Hair dryer. Drives off water. Oil barely notices." },
    { "Tube", 1, 0, 1, 0, 0, 0, 0, 0, 0, 7, "Squeezes a fat bead of paint straight on the surface." },
    { "Airbrush", 1, 0, 1, 0, 0, 0, 0, 0, 0, 18, "A soft cone of fine mist. Never touches the surface." },
    { "Spatter", 1, 0, 1, 0, 0, 0, 0, 0, 0, 44, "Paint flicked off a toothbrush: specks and a few big drops." },
#define CRAFT(name, aspect, mm, note) { name, aspect, 1, 1, 0, 0, 0, 0, 0, 0, mm, note }
    CRAFT("Pencil", 1, 1, "Tones build up with every pass. Hard ones pressed firmly dent the paper. Tilt a pen to shade with the side."),
    CRAFT("Charcoal", 1, 5, "Streaky, soft and dusty. Smudge it with a finger, or lift it with an eraser."),
    CRAFT("Crayon", 1, 4, "Wax. Watercolor and ink bead off wherever it touched."),
    CRAFT("Oil pastel", 1, 8, "Buttery oil and wax. Smears under a finger, thins with turps, turns water away."),
    CRAFT("Dip pen", 1, 1.4f, "A steel nib. It opens with pressure and runs dry after a line or two: R dips it."),
    CRAFT("Mask fluid", 1, 3, "Liquid latex. Paint right over it, then take it off with Peel."),
    CRAFT("Tape", 1, 16, "Drag from one end to the other. Runny paint can creep under it on a rough surface."),
    CRAFT("Stencil", 1, 49, "Click to lay it down, drag to turn it. Paint through the holes, then peel it off."),
    CRAFT("Peel", 1, 14, "Pulls off tape, stencils and masking fluid, with all the paint on them."),
    CRAFT("Salt", 1, 30, "Sprinkle on a wash while it is wet and wait. Each grain makes a pale star. The Rag brushes it off."),
    CRAFT("Alcohol", 1, 7, "Drops of rubbing alcohol chase a wet wash away and leave pale rings. On the bath it clears a hole."),
    CRAFT("Pour", 1, 22, "Runny acrylic from a cup. Pick several tubes, hold the button, then tilt the canvas."),
    CRAFT("Sandpaper", 1, 22, "Wears dry paint down from the high spots, back to the coats beneath it."),
    CRAFT("Scraper", .22f, 6, "A blade that cuts dry paint away in one go. Press harder to go deeper. Pushes wet paint aside."),
    CRAFT("Solvent", 1, 14, "Strong solvent on a swab. Takes varnish off first, then the paint."),
    CRAFT("Varnish", 1, 38, "For dry paint. Gloss deepens the darks, matte takes the shine away."),
    CRAFT("Metal leaf", 1, 30, "Sticks only to something tacky: brush on oil or medium first."),
    CRAFT("Paste", 1, 16, "Thick acrylic body: clear gel, white modeling paste, or paste with sand."),
    CRAFT("Hot wax", 1, 14, "Encaustic: pigment in molten beeswax. Solid in seconds. Melt it again with the heat gun."),
    CRAFT("Heat gun", 1, 26, "Melts wax so that coats fuse and run. Dries water too."),
    CRAFT("Stamp", 1, 34, "Inked with the picked color. Click to press, drag to turn it."),
    CRAFT("Press", 1, 49, "Presses a texture into wet paint and lifts some off. On a wash it stays until the wash has set."),
    CRAFT("Print glass", 1, 49, "Paint on the glass palette, then click here: the glass is printed on the sheet, mirrored."),
    CRAFT("Fold", 1, 49, "Folds the sheet in the middle while the paint is wet. Click anywhere on it."),
    CRAFT("Needle", 1, 5, "Drags floating or poured paint into swirls. The Comb does it with many teeth."),
    CRAFT("Spray can", 1, 20, "Enamel from a can, in the picked color. Hold still or go slowly and it piles up, sags and drips. Smaller size: closer to the canvas."),
    { "Single hair", 1, .3f, 1.6f, .15f, 250, 12000, 70, .4f, .3f, .2f, "A brush with one bristle. For eyelashes, whiskers, threads and fine cracks. Size is how thick the hair is." } };
// The caps of the spray can: width of the cone in mm, and um of paint a second in its middle at that width. The shapes are in stroke.comp.
struct Cap { float mm, rate; const char* note; };
enum { CAP_SKINNY, CAP_STANDARD, CAP_FAT, CAP_NEEDLE, CAP_SLIT, CAP_DIRTY, NCAP };
static const Cap CAP[NCAP] = {
    { 8, 720, "Thin, clean lines with a crisp edge." }, { 20, 330, "The one that comes on the can: a soft, even line." }, { 42, 260, "A flood of paint for wide fills. Drips the moment you linger." },
    { 2.5f, 2100, "A hair-thin jet that spits a little. For details and outlines." }, { 32, 760, "A flat slit: thick one way, thin the other. Angle turns it." }, { 30, 330, "Half clogged. It spits blobs and specks." } };
static bool holdsPaint(int t) { return t < T_RAG || t == T_HAIR; }
static bool dips(int t) { return holdsPaint(t) && t != T_COMB && t != T_FINGER; }
static bool crafty(int t) { return t >= T_PENCIL && t < T_CAN; }
// the number the shaders know a tool by
static int kin(int t) { return t == T_HAIR ? T_RIGGER : t; }
// pressed on once, when the button is let go
static bool oneShot(int t) { return t == T_TAPE || t == T_STENCIL || (t >= T_STAMP && t <= T_FOLD); }
// tools that do nothing while they are held still
static bool idleHeld(int t) { return t == T_FLAT || t == T_ANGLED || t == T_HAKE || (t >= T_KNIFE && t <= T_ROLLER) || t == T_PASTEL || (crafty(t) && t != T_POUR && t != T_HEAT); }
// The kinds some tools come in
struct Kinds { int tool, n; const char* name[6]; };
enum { K_SPREAD, K_EDGE, K_SCRAPE, K_PAT }; // how the knife is held
enum { K_STROKE, K_TAP }; // how a brush is used
#define BRUSHED(t) { t, 2, { "Stroke", "Tap" } }
static const Kinds KIND[] = { BRUSHED(T_ROUND), BRUSHED(T_FLAT), BRUSHED(T_FILBERT), BRUSHED(T_FAN), BRUSHED(T_RIGGER), BRUSHED(T_MOP), BRUSHED(T_ANGLED), BRUSHED(T_HAKE), BRUSHED(T_STIPPLER), BRUSHED(T_HAIR), { T_KNIFE, 4, { "Spread", "Edge", "Scrape", "Pat" } }, { T_COMB, 2, { "Comb", "Handle end" } }, { T_RAG, 3, { "Rag", "Eraser", "Kneaded" } }, { T_PENCIL, 4, { "HB", "2B", "6B", "Colored" } }, { T_CHARCOAL, 3, { "Willow", "Pressed", "White" } }, { T_CRAYON, 2, { "Clear wax", "Colored" } }, { T_STENCIL, 4, { "Dots", "Star", "Leaf", "Lattice" } }, { T_SALT, 2, { "Fine", "Coarse" } }, { T_ALCOHOL, 2, { "Drops", "Spray" } }, { T_POUR, 2, { "In layers", "Mixed" } }, { T_SAND, 2, { "Fine", "Coarse" } }, { T_VARNISH, 3, { "Gloss", "Satin", "Matte" } }, { T_LEAF, 3, { "Gold", "Silver", "Copper" } }, { T_PASTE, 3, { "Gel", "Paste", "Sand" } }, { T_STAMP, 4, { "Leaf", "Fern", "Star", "Ring" } }, { T_PRESS, 4, { "Plastic wrap", "Bubble wrap", "Crumpled", "Cloth" } }, { T_FOLD, 2, { "Left on right", "Top on bottom" } }, { T_CAN, NCAP, { "Skinny cap", "Standard cap", "Fat cap", "Needle cap", "Calligraphy", "Splatter cap" } } };
static const Kinds* kinds(int t) { for (const Kinds& k : KIND) if (k.tool == t) return &k; return 0; }
// How the tools are sorted on the bench
struct Drawer { const char* name; int n; int t[20]; };
static const int NDRAWER = 6;
static const Drawer DRAWER[NDRAWER] = { { "Paint", 20, { T_ROUND, T_FLAT, T_FILBERT, T_FAN, T_RIGGER, T_HAIR, T_MOP, T_ANGLED, T_HAKE, T_STIPPLER, T_KNIFE, T_COMB, T_SQUEEGEE, T_ROLLER, T_SPONGE, T_FINGER, T_TUBE, T_AIRBRUSH, T_CAN, T_SPATTER } },
    { "Draw", 7, { T_PENCIL, T_CHARCOAL, T_PASTEL, T_OILSTICK, T_CRAYON, T_NIB, T_RAG } }, { "Mask", 4, { T_TAPE, T_MASK, T_STENCIL, T_PEEL } }, { "Wet", 6, { T_POUR, T_STYLUS, T_SALT, T_ALCOHOL, T_SPRAY, T_DRYER } }, { "Surface", 8, { T_SAND, T_SCRAPER, T_SOLVENT, T_VARNISH, T_LEAF, T_PASTE, T_WAX, T_HEAT } }, { "Press", 4, { T_STAMP, T_PRESS, T_PRINT, T_FOLD } } };
static int drawerOf(int t) { for (int d = 0; d < NDRAWER; d++) for (int i = 0; i < DRAWER[d].n; i++) if (DRAWER[d].t[i] == t) return d; return 0; }

// ---- color -------------------------------------------------------------------------------------------------------
static float gaussLobe(float x, float a, float mu, float s1, float s2) { float t = (x - mu) / (x < mu ? s1 : s2); return a * expf(-0.5f * t * t); }
// CIE 1931 observer, Wyman/Sloan/Shirley fit
static void cmf(float l, float o[3]) {
    o[0] = gaussLobe(l, 1.056f, 599.8f, 37.9f, 31.0f) + gaussLobe(l, 0.362f, 442.0f, 16.0f, 26.7f) + gaussLobe(l, -0.065f, 501.1f, 20.4f, 26.2f);
    o[1] = gaussLobe(l, 0.821f, 568.8f, 46.9f, 40.5f) + gaussLobe(l, 0.286f, 530.9f, 16.3f, 31.1f);
    o[2] = gaussLobe(l, 1.217f, 437.0f, 11.8f, 36.0f) + gaussLobe(l, 0.681f, 459.0f, 26.0f, 13.8f);
}
static const int NLAMP = 5, BLACKLIGHT = 4;
static const char* LAMP[NLAMP] = { "Daylight D65", "North window", "Tungsten bulb", "Cool LED", "Black light" };
static const float LAMPUV[NLAMP] = { .22f, .28f, .02f, .02f, 1.5f }; // how much ultraviolet comes with it
static float planck(float l, float T) { float m = l * 1e-9f; return 1e-13f / (powf(m, 5) * 1e20f) / (expf(1.4388e-2f / (m * T)) - 1); }
static float lampSPD(int k, float l) {
    static const float D65[16] = { 82.8f, 93.4f, 104.9f, 117.8f, 115.9f, 109.4f, 104.8f, 104.4f, 100, 95.8f, 90, 87.7f, 83.7f, 80.2f, 78.3f, 71.6f };
    if (k == 0) { float f = clampv((l - 400) / 20, 0.0f, 14.999f); int i = (int)f; return lerpf(D65[i], D65[i + 1], f - i); }
    if (k == 1) return planck(l, 9500);
    if (k == 2) return planck(l, 2856);
    return gaussLobe(l, 1.0f, 452, 9, 12) + gaussLobe(l, 0.62f, 555, 45, 62);
}
static float g_W[3][8]; static bool g_dark = false;
static void setLamp(int k) {
    // a black light gives next to nothing the eye can see, only some deep violet
    g_dark = k == BLACKLIGHT; if (g_dark) { static const float V[8] = { 1, .45f, .06f, .03f, .02f, .02f, .02f, .02f }; for (int b = 0; b < 8; b++) { g_W[0][b] = .034f * V[b]; g_W[1][b] = .010f * V[b]; g_W[2][b] = .115f * V[b]; } return; }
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
static float scatters(int i, float nm) { float m = PIG[i].n / nm; m *= m; float L = (m - 1) / (m + 2); return PIG[i].s * (L * L + .004f); }
// A film that absorbs Ks in each band and scatters sc in all. k2: how much of the light inside its top bounces back in; lift: what a
// rough top throws back besides.
static RGB filmColor(const float (&Ks)[8], float sc, float ground, float k2, float lift = 0) {
    static const float LAM[8] = { 1.146f, 1.098f, 1.055f, 1.018f, .983f, .953f, .924f, .899f }; RGB o = {}; const float (*W)[8] = g_dark ? g_WD65 : g_W; // swatches stay readable in the dark
    for (int b = 0; b < 8; b++) {
        float K = Ks[b], S = sc * LAM[b];
        float q =sqrtf(K * (K + 2 * S)), c = q < 1e-3f ? 1 : q / tanhf(tmin(q, 12.0f)), R = clampv((S - ground * (S + K) + ground * c) / (S + K - ground * S + c), 0.0f, 1.0f);
        R = .96f * (1 - k2) * R / (1 - k2 * R) + lift; o.r += R * W[0][b]; o.g += R * W[1][b]; o.b += R * W[2][b];
    }
    return o;
}
static RGB paintColor(const float (&um)[NPIG], float nm, float ground, bool glossy = true) {
    float sc = 0, K[8] = {}; for (int i = 0; i < NPIG; i++) { if (um[i] <= 0) continue; sc += um[i] * scatters(i, nm); for (int b = 0; b < 8; b++) K[b] += um[i] * PIG[i].K[b]; } RGB o = filmColor(K, sc, ground, glossy ? .52f : 0);
    // the glowing ones give back some of the daylight's ultraviolet
    static const float GLOW[4][3] = { { 1, .10f, .32f }, { .55f, 1, .06f }, { .07f, .30f, 1 }, { .12f, 1, .40f } }; for (int i = 0; i < 4; i++) if (um[36 + i] > 0) { float f = .22f * (1 - expf(-um[36 + i] / 3)); o.r += f * GLOW[i][0]; o.g += f * GLOW[i][1]; o.b += f * GLOW[i][2]; }
    return o;
}
