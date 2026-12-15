// catalog.h - gear, sites and sky targets. All numbers are in real units so the physics in sim.h works on them directly.
#pragma once
#include "base.h"

// Spectral bands the simulator tracks. Lines (H-alpha 656nm, [OIII] 501nm) are tracked apart from the continuum,
// because that is what lets narrowband filters beat light pollution and the Moon.
enum Band { BB, BG, BR, BHA, BO3, NB };
static const char* BAND_NAME[NB] = { "B", "G", "R", "H\xCE\xB1", "OIII" };
static const float BAND_NM[NB] = { 450, 550, 650, 656, 501 };
static const float F0 = 1.0e6f;            // photons/s/cm^2 from a magnitude-0 source within one band
static const float EXTINCTION[3] = { 0.28f, 0.17f, 0.11f }; // mag per airmass, B G R (blue scatters most: Rayleigh)

// ---------------------------------------------------------------- mounts
enum MountType { MT_TRIPOD, MT_BARNDOOR, MT_TRACKER, MT_ALTAZ, MT_EQ };
struct MountDef { const char* name; int price; int type; float payload, pe, period, guideRms; int diy; const char* blurb; };
static const MountDef MOUNTS[] = {
    { "Photo tripod", 0, MT_TRIPOD, 3.0f, 0, 1, 0, -1, "Holds still. The sky does not: stars drift at 15.04\"/s \xC3\x97 cos \xCE\xB4, so long exposures smear into arcs around the pole." },
    { "Barn-door tracker", 0, MT_BARNDOOR, 1.5f, 0, 1, 0, 0, "Two planks and a hinge pointed at the pole, opened by a threaded rod at 1 rpm. Cheap tracking. A straight rod opens at the wrong rate as the angle grows (tangent error)." },
    { "SkyNomad star tracker", 380, MT_TRACKER, 3.0f, 40, 600, 0, -1, "Motorised RA axis for cameras and small lenses. 40\" peak-to-peak periodic error from its worm gear. Cannot be guided." },
    { "GoTo alt-az mount", 260, MT_ALTAZ, 4.0f, 24, 400, 0, -1, "Finds and tracks anything, but moves in altitude and azimuth, so the field slowly rotates around the target during the night (field rotation)." },
    { "EQ-5 equatorial", 850, MT_EQ, 9.0f, 30, 480, 0.9f, -1, "German equatorial mount. Its axis is aligned to the pole, so one motor cancels Earth's spin. Guidable. 9 kg payload." },
    { "HEQ-6 equatorial", 1650, MT_EQ, 18.0f, 18, 479, 0.6f, -1, "Heavier, stiffer, finer worm gear. 18 kg payload, 18\" periodic error, guides to about 0.6\" RMS." },
    { "Strain-wave mount", 3900, MT_EQ, 15.0f, 14, 300, 0.35f, -1, "Harmonic drive: no counterweights, almost no backlash. Guides to 0.35\" RMS." },
};
static const int NMOUNT = sizeof(MOUNTS) / sizeof(MOUNTS[0]);

// ---------------------------------------------------------------- optics
enum OpticType { OT_LENS, OT_ACHRO, OT_ED, OT_APO, OT_NEWT, OT_SCT, OT_RC };
struct OpticDef {
    const char* name; int price; int type; float D, FL, obstruction, throughput, weight;
    float blur;      // on-axis aberration FWHM, arcsec
    float coma;      // extra radial smear at the corner of a 28mm-diagonal sensor, arcsec (fixed by a coma corrector)
    float curv;      // field-curvature blur at the corner, arcsec (fixed by a flattener)
    float ca;        // extra blue blur (chromatic aberration), arcsec
    float vignette;  // light lost at the sensor corner (fraction)
    float thermal;   // focus shift per degree C, mm
    bool spikes;     // spider vanes -> diffraction spikes
    const char* blurb;
};
static const OpticDef OPTICS[] = {
    { "Kit lens 50mm f/1.8", 0, OT_LENS, 27.8f, 50, 0, 0.9f, 0.2f, 14, 30, 0, 6, 0.45f, 0.0004f, false, "The lens that came with the camera. Fast, wide and soft wide open: coma turns corner stars into seagulls." },
    { "135mm f/2.8 telephoto", 190, OT_LENS, 48, 135, 0, 0.9f, 0.7f, 6, 10, 0, 3, 0.30f, 0.001f, false, "A used manual-focus telephoto. 2.7× the focal length of the kit lens, so 2.7× the image scale." },
    { "80mm f/5 achromat", 160, OT_ACHRO, 80, 400, 0, 0.88f, 2.5f, 2.2f, 0, 7, 9, 0.22f, 0.009f, false, "Two-element lens. Red and green focus together, blue does not: bright stars wear purple halos." },
    { "72mm f/6 ED doublet", 470, OT_ED, 72, 430, 0, 0.92f, 2.2f, 1.1f, 0, 6, 1.4f, 0.18f, 0.009f, false, "Extra-low-dispersion glass nearly kills the colour error. The classic first astrograph." },
    { "130mm f/5 Newtonian", 340, OT_NEWT, 130, 650, 0.30f, 0.80f, 5.5f, 0.9f, 16, 0, 0, 0.25f, 0.012f, true, "Mirrors have no colour error and are cheap per mm of aperture. Coma at the edges, spikes from the spider vanes." },
    { "200mm f/4 Newtonian", 760, OT_NEWT, 200, 800, 0.35f, 0.80f, 9.5f, 0.9f, 22, 0, 0, 0.30f, 0.014f, true, "Big fast light bucket. Heavy: needs a mount that can carry 9.5 kg plus camera." },
    { "107mm f/6.5 APO triplet", 1950, OT_APO, 107, 700, 0, 0.93f, 5.0f, 0.5f, 0, 5, 0.2f, 0.12f, 0.010f, false, "Three elements, two of them exotic glass. Colour-perfect. Needs a flattener for a flat field." },
    { "8\" Schmidt-Cassegrain", 1350, OT_SCT, 203, 2032, 0.34f, 0.78f, 6.5f, 0.8f, 3, 5, 0, 0.20f, 0.08f, false, "Folded optics: 2 m of focal length in a short tube. Tiny field, big image scale, punishing on tracking. Mirror shifts with temperature." },
    { "10\" Ritchey-Chrétien", 4600, OT_RC, 254, 2000, 0.45f, 0.80f, 13, 0.5f, 0, 3, 0, 0.15f, 0.03f, true, "Two hyperbolic mirrors: no coma, no colour. The galaxy-hunter's scope." },
};
static const int NOPTIC = sizeof(OPTICS) / sizeof(OPTICS[0]);

// ---------------------------------------------------------------- cameras
struct CameraDef {
    const char* name; int price; bool mono; float pix; int wPx, hPx; float qe[NB]; float rn, fw, d25; float cooled; float selfHeat;
    float hotFrac, ampGlow, weight; bool dslr; const char* blurb;
};
static const CameraDef CAMERAS[] = {
    { "Old DSLR", 0, false, 4.3f, 5184, 3456, { 0.38f, 0.45f, 0.40f, 0.42f, 0.44f }, 6.0f, 26000, 0.35f, 0, 5, 3e-4f, 0, 0.7f, true,
      "A 2012 crop-sensor DSLR. Colour (Bayer) sensor, uncooled, and its stock IR-cut filter blocks ~78% of hydrogen-alpha light." },
    { "Planetary cam 462C", 220, false, 2.9f, 1920, 1080, { 0.62f, 0.78f, 0.80f, 0.85f, 0.75f }, 1.6f, 11000, 0.40f, 0, 3, 1e-4f, 0.035f, 0.12f, false,
      "Tiny, sensitive colour sensor. Uncooled, with amplifier glow in the corner on long exposures." },
    { "Cooled OSC 533", 920, false, 3.76f, 3008, 3008, { 0.68f, 0.80f, 0.75f, 0.70f, 0.78f }, 1.5f, 50000, 0.10f, -10, 0, 3e-5f, 0, 0.6f, false,
      "Square colour sensor with a Peltier cooler that holds -10°C. Dark current all but vanishes; darks match every night." },
    { "Cooled OSC 2600", 1750, false, 3.76f, 6248, 4176, { 0.70f, 0.82f, 0.77f, 0.72f, 0.80f }, 1.4f, 51000, 0.08f, -10, 0, 3e-5f, 0, 0.7f, false,
      "APS-C cooled colour camera. Same pixels as the 533, four times the area." },
    { "Cooled Mono 2600", 2150, true, 3.76f, 6248, 4176, { 0.85f, 0.91f, 0.84f, 0.80f, 0.90f }, 1.4f, 51000, 0.08f, -10, 0, 3e-5f, 0, 0.7f, false,
      "No Bayer matrix: every pixel sees every photon that gets through the filter. Colour needs a filter wheel; narrowband is where it shines." },
};
static const int NCAMERA = sizeof(CAMERAS) / sizeof(CAMERAS[0]);

// ---------------------------------------------------------------- filters
struct FilterDef { const char* name; const char* shortName; int price; float cont[3]; float line[2]; float sky[3]; bool wheel; const char* blurb; };
static const FilterDef FILTERS[] = {
    { "No filter", "L", 0, { 1, 1, 1 }, { 1, 1 }, { 1, 1, 1 }, false, "Everything from 400 to 700 nm gets through: targets, stars, streetlights and moonlight alike." },
    { "Light-pollution (CLS)", "CLS", 120, { 0.75f, 0.50f, 0.70f }, { 0.95f, 0.95f }, { 0.45f, 0.30f, 0.35f }, false, "Notches out the sodium and mercury lines of streetlights. Helps a little; LED lighting is broadband and slips through." },
    { "Dual-band Hα/OIII", "DUO", 260, { 0.05f, 0.04f, 0.05f }, { 0.90f, 0.90f }, { 0.05f, 0.04f, 0.05f }, false, "Two 7nm windows on the nebula lines. Blocks ~95% of sky glow and moonlight. Useless on galaxies and star clusters (continuum light)." },
    { "Red", "R", 0, { 0, 0, 1 }, { 1, 0 }, { 0, 0, 1 }, true, "Red third of the spectrum (includes Hα). Part of the RGB wheel set." },
    { "Green", "G", 0, { 0, 1, 0 }, { 0, 0.5f }, { 0, 1, 0 }, true, "Green third of the spectrum. Part of the RGB wheel set." },
    { "Blue", "B", 0, { 1, 0, 0 }, { 0, 0.5f }, { 1, 0, 0 }, true, "Blue third of the spectrum. Part of the RGB wheel set." },
    { "Hα 7nm", "Hα", 230, { 0, 0, 0.05f }, { 0.92f, 0 }, { 0, 0, 0.05f }, true, "Only the red glow of ionised hydrogen. Images through city light and a full Moon. Mono camera recommended." },
    { "OIII 7nm", "OIII", 230, { 0.03f, 0.04f, 0 }, { 0, 0.92f }, { 0.03f, 0.04f, 0 }, true, "Doubly ionised oxygen, the teal of planetary nebulae and supernova shells." },
};
static const int NFILTER = sizeof(FILTERS) / sizeof(FILTERS[0]);

// ---------------------------------------------------------------- accessories (some are DIY projects)
enum Acc { ACC_BAHTINOV, ACC_GUIDER, ACC_COMA, ACC_FLATTENER, ACC_REDUCER, ACC_DEW, ACC_FLATPANEL, ACC_PELTIER, ACC_POLARCAM, ACC_AUTOFOCUS, ACC_WHEEL, ACC_ASTROMOD, NACC };
struct AccDef { const char* name; int price; int diy; const char* blurb; };
static const AccDef ACCS[NACC] = {
    { "Bahtinov mask", 0, 1, "A grating over the aperture. Its three diffraction spikes line up only at perfect focus, so you can see focus errors of a few microns." },
    { "Autoguider kit", 290, -1, "Small guide scope + camera. Watches a star every 2 s and nudges the mount: cancels periodic error and polar drift. Needs an equatorial mount." },
    { "Coma corrector", 180, -1, "Lens group for Newtonians that removes coma, so corner stars are round." },
    { "Field flattener", 220, -1, "Flattens the curved focal plane of refractors so corners are as sharp as the centre." },
    { "0.63× focal reducer", 230, -1, "For the SCT: shortens focal length to 0.63×, widening the field and making it 2.5× faster (f/10 → f/6.3)." },
    { "Dew heater", 0, 3, "Resistive strap around the objective keeps it above the dew point." },
    { "Flat panel", 0, 2, "Even light source for flat frames, which map vignetting and dust shadows so they can be divided out." },
    { "Peltier cooler box", 0, 4, "Thermo-electric cooler clamped to an uncooled camera. Lower sensor temperature = exponentially less dark current." },
    { "Polar alignment camera", 160, -1, "Plate-solves the pole region: polar alignment to under an arcminute instead of ~5' by eye." },
    { "Autofocuser", 0, 6, "Stepper motor on the focuser. Re-focuses automatically when the temperature drops." },
    { "Filter wheel + RGB set", 460, -1, "Five-slot wheel with red, green and blue filters, for colour with a mono camera." },
    { "Astro-modded DSLR", 0, 5, "The DSLR with its IR-cut filter removed: sees Hα." },
};

// ---------------------------------------------------------------- DIY projects (workbench)
struct DiyDef { const char* name; int parts; float pmin, pmax, pstep, pdef; const char* unit; const char* param; const char* blurb; };
static const DiyDef DIYS[] = {
    { "Barn-door tracker", 35, 150, 300, 0.5f, 200, "mm", "hinge to rod distance",
      "M6 threaded rod (1.0 mm pitch) turned at 1 rpm by a clock motor pushes the top plank open. Earth turns once per sidereal day (1436.07 min), so the plank must open 2π/1436.07 rad per minute." },
    { "Bahtinov mask", 6, 0.5f, 8, 0.1f, 1.5f, "mm", "slot width",
      "Cardboard and a craft knife. The slot spacing sets the diffraction angle; the rule of thumb is width ≈ focal length / 150 to / 200." },
    { "Flat panel", 25, 0, 8, 1, 1, "sheets", "diffuser sheets",
      "LED tracing pad behind printer-paper diffusers. Each sheet halves the unevenness but cuts the light by 30%. Flats want about half full well in 0.2-5 s." },
    { "Dew heater", 12, 4, 80, 1, 30, "Ω", "nichrome strap resistance",
      "Run from 12 V: power P = V²/R. Needs roughly 1 W per 25 mm of aperture to keep the glass above the dew point. Too much heat stirs the air in the tube." },
    { "Peltier cooler box", 45, 0.5f, 7, 0.1f, 2, "A", "TEC drive current",
      "A Peltier element pumps heat ∝ current, but its own resistance makes heat ∝ current². Past the optimum, more current means less cooling." },
    { "Astro-mod the DSLR", 20, 0, 2, 0.05f, 0.5f, "mm", "replacement clear glass",
      "Pull the IR-cut filter off the sensor so Hα gets through. Put back clear glass of the same thickness (1.0 mm) or the focus shifts by t(n-1)/n and lenses won't reach infinity." },
    { "Autofocuser", 30, 1, 20, 1, 3, ":1", "gear reduction",
      "Stepper motor on the focus knob. One microstep moves the focuser 40 µm / ratio. Steps must be well inside the critical focus zone, but a huge ratio is slow." },
};
static const int NDIY = sizeof(DIYS) / sizeof(DIYS[0]);

// ---------------------------------------------------------------- sites
struct SiteDef { const char* name; int bortle; float skyMag, seeing, lat; int cost; float dewSpread, temp, cloud, wind; bool pier; const char* blurb; };
static const SiteDef SITES[] = {
    { "Backyard, Lower Brackwater", 8, 18.3f, 2.9f, 41, 0, 5, 8, 0.38f, 2.0f, false, "Free. Orange sky from the car park next door. Light dome to the south-west." },
    { "Ridgeline Park", 6, 19.6f, 2.6f, 41, 15, 6, 6, 0.36f, 4.0f, false, "Twenty minutes out of town. Windy on the ridge." },
    { "Hollis Farm", 4, 20.9f, 2.4f, 41, 45, 2.5f, 4, 0.40f, 1.5f, false, "Dark, calm, and damp: the river fog makes dew a certainty." },
    { "Sawtooth Desert Camp", 2, 21.6f, 1.9f, 37, 140, 14, 2, 0.15f, 5.0f, false, "Three hours of driving. Bone-dry air, steady skies, gusty." },
    { "Mt. Cerrado Observatory", 1, 21.9f, 1.15f, 33, 420, 12, -2, 0.18f, 6.0f, true, "Rented pier at 2,400 m. Pristine sky and seeing; the dome blocks the wind." },
};
static const int NSITE = sizeof(SITES) / sizeof(SITES[0]);

// ---------------------------------------------------------------- targets
enum TargetKind { TK_MOON, TK_WIDE_ORION, TK_WIDE_CYGNUS, TK_GALAXY, TK_EMISSION, TK_PLANETARY, TK_GLOBULAR, TK_PLEIADES, TK_HORSEHEAD, TK_VEIL, TK_RING, TK_NAMERICA };
struct Companion { float dx, dy, r, q, pa, rel; int kind; };   // offsets in arcmin; kind 0 = elliptical blob, 1 = ha starburst
struct TargetDef {
    const char* id; const char* name; int kind; float ra, dec, majA, minA, pa; float sb; float col[NB];
    float mw; int tier; float arms, pitch; int ncomp; Companion comp[3]; float evalR, evalAng; const char* blurb;
};
static const TargetDef TARGETS[] = {
    { "MOON", "The Moon", TK_MOON, 0, 0, 31, 31, 0, 3.9f, { 0.9f, 1, 1.05f, 0, 0 }, 1, 0, 0, 0, 0, {}, 0.5f, 0.3f,
      "Mag -12. So bright that exposures are thousandths of a second. Its position and phase change every night." },
    { "ORI", "Orion (constellation)", TK_WIDE_ORION, 5.6f, -1.5f, 1200, 900, 0, 21.5f, { 1, 1, 1, 1, 0.2f }, 1.5f, 0, 0, 0, 0, {}, 0.12f, 2.6f,
      "The Hunter. Red Betelgeuse, blue Rigel, the belt, and the Orion Nebula as a pink smudge in the sword. A wide-lens target." },
    { "CYG", "Milky Way in Cygnus", TK_WIDE_CYGNUS, 20.35f, 39.5f, 1500, 1000, 0, 21.4f, { 0.9f, 1, 1.05f, 0.6f, 0.1f }, 4, 0, 0, 0, 0, {}, 0.05f, 0.5f,
      "The Northern Cross on the galactic plane, split by the dark dust of the Great Rift. Summer and autumn evenings." },
    { "M45", "Pleiades (M45)", TK_PLEIADES, 3.79f, 24.1f, 110, 110, 0, 21.3f, { 1.5f, 1, 0.6f, 0, 0 }, 1.2f, 0, 0, 0, 0, {}, 0.18f, 4.0f,
      "Hot blue stars drifting through a dust cloud that reflects their light. Brightest stars are mag 3." },
    { "M31", "Andromeda Galaxy (M31)", TK_GALAXY, 0.71f, 41.27f, 178, 63, 35, 17.6f, { 0.8f, 1, 1.12f, 0.15f, 0 }, 1.5f, 0, 0.25f, 0.3f, 2,
      { { 0.5f, -22, 4, 0.8f, 0, 0.55f, 0 }, { -17, 34, 9, 0.5f, 170, 0.08f, 0 } }, 0.55f, 0.0f,
      "Our neighbour: a trillion stars, 2.5 million light-years away, six full Moons wide. Its satellites M32 and M110 ride along." },
    { "M42", "Orion Nebula (M42)", TK_EMISSION, 5.59f, -5.39f, 65, 60, 0, 15.6f, { 0.35f, 0.4f, 0.5f, 3.0f, 1.4f }, 1.6f, 0, 0, 0, 1,
      { { 2, 12, 4, 1, 0, 0.35f, 1 } }, 0.45f, 3.6f,
      "A stellar nursery lit by the Trapezium stars. Its core is 100× brighter than its outer wisps: a dynamic-range test." },
    { "M13", "Hercules Cluster (M13)", TK_GLOBULAR, 16.69f, 36.46f, 20, 20, 0, 17.8f, { 0.85f, 1, 1.05f, 0, 0 }, 1.6f, 1, 0, 0, 0, {}, 0.35f, 1.0f,
      "Several hundred thousand old stars in a ball 145 light-years across. Resolving the core takes small stars: focus and tracking." },
    { "M27", "Dumbbell Nebula (M27)", TK_PLANETARY, 20.0f, 22.72f, 8, 5.6f, 30, 18.2f, { 0.2f, 0.4f, 0.3f, 1.6f, 2.2f }, 3, 1, 0, 0, 0, {}, 0.45f, 1.6f,
      "The cast-off shell of a dying star, glowing teal OIII and red Hα. Small: needs focal length." },
    { "M51", "Whirlpool Galaxy (M51)", TK_GALAXY, 13.5f, 47.2f, 11, 8, 165, 19.4f, { 0.95f, 1, 1.05f, 0.4f, 0 }, 1, 2, 1.0f, 0.42f, 1,
      { { 1.6f, 4.6f, 1.6f, 0.8f, 0, 0.6f, 0 } }, 0.6f, 0.5f,
      "A grand-design spiral being tugged by its companion NGC 5195. Faint and small: aperture, focal length and dark skies." },
    { "NGC7000", "North America Nebula", TK_NAMERICA, 20.98f, 44.3f, 120, 100, 0, 21.4f, { 0.15f, 0.2f, 0.3f, 1.8f, 0.25f }, 3.5f, 2, 0, 0, 0, {}, 0.4f, 2.2f,
      "Hydrogen gas shaped like a continent by a dust lane in front of it. Very faint in broadband, glorious through an Hα filter." },
    { "B33", "Horsehead Nebula (B33)", TK_HORSEHEAD, 5.68f, -2.46f, 60, 40, 0, 21.0f, { 0.12f, 0.15f, 0.3f, 1.8f, 0.1f }, 1.6f, 2, 0, 0, 0, {}, 0.3f, 0.1f,
      "A dark dust pillar silhouetted against the red glow of IC 434. Alnitak, the belt star, glares just above it." },
    { "M101", "Pinwheel Galaxy (M101)", TK_GALAXY, 14.05f, 54.35f, 28.8f, 26.9f, 0, 20.4f, { 1.0f, 1, 1.0f, 0.7f, 0 }, 1, 3, 1.0f, 0.5f, 0, {}, 0.55f, 1.0f,
      "Face-on, huge and very low surface brightness, spattered with pink star-forming regions. A long-integration target." },
    { "M57", "Ring Nebula (M57)", TK_RING, 18.89f, 33.03f, 1.4f, 1.0f, 60, 17.6f, { 0.1f, 0.3f, 0.2f, 1.5f, 2.5f }, 2.5f, 3, 0, 0, 0, {}, 0.6f, 0.0f,
      "A smoke ring 1.4 arcminutes across. Under one pixel per arcsecond it's a blob: needs long focal length and good seeing." },
    { "NGC6992", "Veil Nebula (east)", TK_VEIL, 20.94f, 31.7f, 80, 30, 20, 20.4f, { 0.1f, 0.2f, 0.3f, 1.8f, 1.6f }, 3.2f, 3, 0, 0, 0, {}, 0.1f, 0.0f,
      "Filaments of a supernova blast wave 10,000 years old: braided red hydrogen and teal oxygen." },
    { "M81", "Bode's Galaxy + M82", TK_GALAXY, 9.93f, 69.07f, 26.9f, 14.1f, 157, 18.8f, { 0.8f, 1, 1.1f, 0.15f, 0 }, 1, 3, 0.6f, 0.35f, 1,
      { { 3, 37, 11.2f, 0.25f, 65, 0.9f, 1 } }, 0.5f, 0.6f,
      "Graceful spiral M81 and, 37' north, starburst M82 blowing red hydrogen out of its core. A pair for a medium field." },
};
static const int NTARGET = sizeof(TARGETS) / sizeof(TARGETS[0]);

// bright named stars for the wide-field targets: ra (h), dec (deg), V mag, B-V colour index
struct NamedStar { float ra, dec, mag, bv; };
static const NamedStar ORION_STARS[] = {
    { 5.919f, 7.407f, 0.45f, 1.85f }, { 5.242f, -8.202f, 0.13f, -0.03f }, { 5.419f, 6.350f, 1.64f, -0.22f }, { 5.533f, -0.299f, 2.23f, -0.2f },
    { 5.604f, -1.202f, 1.69f, -0.18f }, { 5.679f, -1.943f, 1.77f, -0.2f }, { 5.796f, -9.670f, 2.09f, -0.17f }, { 5.585f, 9.934f, 3.39f, -0.16f },
    { 5.590f, -5.910f, 2.77f, -0.24f }, { 4.830f, 6.961f, 3.19f, 0.45f }, { 4.853f, 5.605f, 3.68f, 1.4f }, { 4.904f, 2.440f, 3.70f, -0.2f },
    { 4.840f, 8.900f, 4.35f, 0.0f }, { 4.910f, 10.15f, 4.60f, 0.1f }, { 6.126f, 14.77f, 4.4f, 0.3f }, { 5.408f, -2.397f, 3.36f, -0.2f },
    { 5.588f, -5.39f, 4.0f, -0.1f }, { 5.900f, 20.27f, 4.2f, 0.2f }, { 6.040f, 9.65f, 4.12f, 0.1f },
};
static const NamedStar CYGNUS_STARS[] = {
    { 20.690f, 45.28f, 1.25f, 0.09f }, { 20.370f, 40.26f, 2.23f, 0.67f }, { 20.770f, 33.97f, 2.48f, 1.03f }, { 19.749f, 45.13f, 2.87f, -0.03f },
    { 19.512f, 27.96f, 3.05f, 1.13f }, { 19.938f, 35.08f, 3.89f, 1.0f }, { 21.216f, 30.23f, 3.21f, 1.0f }, { 20.230f, 46.74f, 3.80f, 0.4f },
    { 19.285f, 53.37f, 3.77f, 1.1f }, { 21.300f, 39.39f, 4.0f, 0.0f }, { 20.950f, 41.17f, 3.9f, 0.0f }, { 18.616f, 38.78f, 0.03f, 0.0f },
    { 18.982f, 32.69f, 3.25f, -0.05f }, { 18.834f, 33.36f, 3.52f, 0.0f }, { 19.843f, 8.87f, 0.77f, 0.22f },
};
static const NamedStar PLEIADES_STARS[] = {
    { 3.791f, 24.105f, 2.87f, -0.09f }, { 3.819f, 24.053f, 3.63f, -0.07f }, { 3.763f, 24.367f, 3.70f, -0.11f }, { 3.774f, 24.113f, 3.87f, -0.04f },
    { 3.747f, 24.467f, 4.30f, -0.11f }, { 3.819f, 24.137f, 5.05f, -0.08f }, { 3.773f, 23.948f, 4.14f, -0.07f }, { 3.753f, 24.283f, 5.45f, -0.04f },
    { 3.761f, 24.554f, 5.65f, -0.05f }, { 3.733f, 23.900f, 6.4f, 0.1f }, { 3.810f, 24.400f, 6.6f, 0.2f },
};
