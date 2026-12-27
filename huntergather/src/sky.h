// sky.h - what is up there: real stars with their real places, and the sixteen things the telescope can take pictures of.
// The town lies at 45 degrees north. A year has twelve days, so the sun goes once around the stars in that time and every season has its own sky.
#pragma once
#include "base.h"

// the order is the one of heaven() in shaders\heavens.glsl
enum { Q_MOON, Q_VENUS, Q_MARS, Q_JUPITER, Q_SATURN, Q_COMET, Q_PLEIADES, Q_ORION, Q_HORSE, Q_CRAB, Q_ANDROMEDA, Q_WHIRLPOOL, Q_RING, Q_HERCULES, Q_LAGOON, Q_GREAT, THINGS, Q_UFO = THINGS /* not in the log: it is only there until somebody takes its picture, see alien.inc */, SKY_ALL };
struct Thing { const char *name, *line; float ra, dec, r; bool big; };      // ra in hours, dec and radius in degrees (planets are far bigger than real ones). big: too faint for the small telescope
static const Thing THING[SKY_ALL] = {
    { "Moon", "Everybody has seen it. Few people have seen it twice as big as a dinner table.", 0, 0, 0.90f, false }, { "Venus", "The brightest one. It has phases like the moon, and terrible weather.", 0, 0, 0.32f, false }, { "Mars", "Rusty, with ice on both ends.", 0, 0, 0.32f, false }, { "Jupiter", "The red spot is a storm that has been going on for longer than this museum.", 0, 0, 0.42f, false },
    { "Saturn", "Yes, the ring is really there. Everybody checks the lens the first time.", 0, 0, 0.42f, false }, { "Small Comet", "A dirty snowball on its way past. It moves a little every night.", 0, 0, 0.90f, false }, { "Pleiades", "Seven sisters. Most people count six, and then start arguing.", 3.79f, 24.1f, 1.0f, false }, { "Orion Nebula", "The fuzzy star in Orion's sword is a cloud where new suns are made.", 5.59f, -5.4f, 0.80f, false },
    { "Horsehead Nebula", "Dust, standing in front of a red curtain. Right below Orion's belt.", 5.683f, -2.46f, 0.42f, true }, { "Crab Nebula", "A star blew up here in 1054. People could see it at noon.", 5.575f, 22.0f, 0.22f, true }, { "Andromeda Galaxy", "The furthest thing one can see without a telescope. It is coming closer, but there is time.", 0.712f, 41.3f, 1.30f, false }, { "Whirlpool Galaxy", "A big spiral, pulling at a small one. Under the handle of the Dipper.", 13.5f, 47.2f, 0.21f, true },
    { "Ring Nebula", "The last breath of an old star. Look between the two lower stars of Lyra.", 18.893f, 33.0f, 0.17f, true }, { "Hercules Cluster", "Three hundred thousand old suns in a ball.", 16.695f, 36.5f, 0.32f, false }, { "Lagoon Nebula", "Above the spout of the Teapot. Only in summer, and never high.", 18.06f, -24.4f, 0.70f, false }, { "Great Comet", "One night in every season. Then it is gone.", 0, 0, 5.0f, false },
    { "Something green", "It was looking back.", 0, 0, 0.85f, false },
};
// a constellation: its stars (ra, dec, brightness: small is bright, 9 is a star that belongs to a neighbor), and which ones are joined by a line
struct Constellation { const char* name; int n; float s[12][3]; const char* links; };
static const Constellation CONST_[] = {
    { "Orion", 8, { { 5.919f, 7.41f, .5f }, { 5.418f, 6.35f, 1.6f }, { 5.533f, -.30f, 2.2f }, { 5.604f, -1.20f, 1.7f }, { 5.679f, -1.94f, 1.8f }, { 5.796f, -9.67f, 2.1f }, { 5.242f, -8.20f, .1f }, { 5.585f, 9.93f, 3.4f } }, "01041223344526567071" },
    { "Big Dipper", 7, { { 11.062f, 61.75f, 1.8f }, { 11.031f, 56.38f, 2.4f }, { 11.897f, 53.69f, 2.4f }, { 12.257f, 57.03f, 3.3f }, { 12.900f, 55.96f, 1.8f }, { 13.399f, 54.93f, 2.2f }, { 13.792f, 49.31f, 1.9f } }, "01122330344556" },
    { "Little Dipper", 7, { { 2.530f, 89.26f, 2.0f }, { 17.537f, 86.59f, 4.3f }, { 16.766f, 82.04f, 4.2f }, { 15.734f, 77.79f, 4.3f }, { 14.845f, 74.16f, 2.1f }, { 15.345f, 71.83f, 3.0f }, { 16.292f, 75.76f, 4.6f } }, "01122334455663" },
    { "Cassiopeia", 5, { { .153f, 59.15f, 2.3f }, { .675f, 56.54f, 2.2f }, { .945f, 60.72f, 2.2f }, { 1.430f, 60.24f, 2.7f }, { 1.907f, 63.67f, 3.4f } }, "01122334" },
    { "Swan", 5, { { 20.690f, 45.28f, 1.3f }, { 20.370f, 40.26f, 2.2f }, { 20.770f, 33.97f, 2.5f }, { 19.750f, 45.13f, 2.9f }, { 19.512f, 27.96f, 3.1f } }, "01121314" },
    { "Lyra", 5, { { 18.616f, 38.78f, 0 }, { 18.835f, 33.36f, 3.5f }, { 18.982f, 32.69f, 3.3f }, { 18.746f, 37.60f, 4.3f }, { 18.908f, 36.90f, 4.3f } }, "0331122443" },
    { "Eagle", 5, { { 19.846f, 8.87f, .8f }, { 19.771f, 10.61f, 2.7f }, { 19.922f, 6.41f, 3.7f }, { 19.090f, 13.86f, 3.0f }, { 20.188f, -.82f, 3.2f } }, "10021324" },
    { "Lion", 9, { { 10.139f, 11.97f, 1.4f }, { 10.333f, 19.84f, 2.0f }, { 11.818f, 14.57f, 2.1f }, { 11.235f, 20.52f, 2.6f }, { 11.237f, 15.43f, 3.3f }, { 10.122f, 16.76f, 3.5f }, { 10.278f, 23.42f, 3.4f }, { 9.879f, 26.01f, 3.9f }, { 9.764f, 23.77f, 3.0f } }, "055113322440166778" },
    { "Twins", 7, { { 7.577f, 31.89f, 1.6f }, { 7.755f, 28.03f, 1.1f }, { 6.629f, 16.40f, 1.9f }, { 6.732f, 25.13f, 3.0f }, { 6.383f, 22.51f, 2.9f }, { 7.335f, 21.98f, 3.5f }, { 7.068f, 20.57f, 4.0f } }, "010334155662" },
    { "Bull", 7, { { 4.599f, 16.51f, .9f }, { 5.438f, 28.61f, 1.7f }, { 5.627f, 21.14f, 3.0f }, { 4.330f, 15.63f, 3.6f }, { 4.011f, 12.49f, 3.5f }, { 4.477f, 19.18f, 3.5f }, { 3.79f, 24.1f, 9 } }, "0203345351" },
    { "Scorpion", 7, { { 16.490f, -26.43f, 1.0f }, { 16.091f, -19.81f, 2.6f }, { 16.006f, -22.62f, 2.3f }, { 15.981f, -26.11f, 2.9f }, { 16.598f, -28.22f, 2.8f }, { 16.836f, -34.29f, 2.3f }, { 17.560f, -37.10f, 1.6f } }, "122320044556" },
    { "Teapot", 8, { { 18.403f, -34.38f, 1.8f }, { 18.350f, -29.83f, 2.7f }, { 18.466f, -25.42f, 2.8f }, { 18.921f, -26.30f, 2.1f }, { 19.043f, -29.88f, 2.6f }, { 18.761f, -26.99f, 3.2f }, { 19.116f, -27.67f, 3.3f }, { 18.097f, -30.42f, 3.0f } }, "011225533664454071" },
    { "Pegasus", 6, { { 23.079f, 15.21f, 2.5f }, { 23.063f, 28.08f, 2.4f }, { .220f, 15.18f, 2.8f }, { .140f, 29.09f, 2.1f }, { 22.691f, 10.83f, 3.4f }, { 21.736f, 9.88f, 2.4f } }, "0113322004" "45" },
    { "Andromeda", 5, { { .140f, 29.09f, 9 }, { .655f, 30.86f, 3.3f }, { 1.162f, 35.62f, 2.1f }, { 2.065f, 42.33f, 2.1f }, { .946f, 38.50f, 3.9f } }, "01122324" },
    { "Herdsman", 6, { { 14.261f, 19.18f, 0 }, { 14.750f, 27.07f, 2.4f }, { 15.258f, 33.31f, 3.5f }, { 15.032f, 40.39f, 3.5f }, { 14.535f, 38.31f, 3.0f }, { 14.530f, 30.37f, 3.6f } }, "011223344550" },
    { "Big Dog", 5, { { 6.752f, -16.72f, -1.4f }, { 6.378f, -17.96f, 2.0f }, { 7.140f, -26.39f, 1.8f }, { 6.977f, -28.97f, 1.5f }, { 7.402f, -29.30f, 2.4f } }, "01022324" },
    { "Little Dog", 2, { { 7.655f, 5.22f, .4f }, { 7.453f, 8.29f, 2.9f } }, "01" },
    { "Maiden", 4, { { 13.420f, -11.16f, 1.0f }, { 12.694f, -1.45f, 2.7f }, { 13.036f, 10.96f, 2.8f }, { 12.332f, -.67f, 3.9f } }, "011213" },
    { "Hercules", 6, { { 16.688f, 31.60f, 2.8f }, { 16.715f, 38.92f, 3.5f }, { 17.005f, 30.93f, 3.9f }, { 17.251f, 36.81f, 3.2f }, { 16.504f, 21.49f, 2.8f }, { 17.244f, 14.39f, 3.1f } }, "01133220" "0425" },
    { "Perseus", 6, { { 3.405f, 49.86f, 1.8f }, { 3.136f, 40.96f, 2.1f }, { 3.715f, 47.79f, 3.0f }, { 3.964f, 40.01f, 2.9f }, { 3.080f, 53.51f, 2.9f }, { 3.902f, 31.88f, 2.9f } }, "0401022335" },
    { "Charioteer", 5, { { 5.278f, 46.00f, .1f }, { 5.992f, 44.95f, 1.9f }, { 5.995f, 37.21f, 2.6f }, { 4.950f, 33.17f, 2.7f }, { 5.438f, 28.61f, 9 } }, "0112244330" },
    { "Crown", 4, { { 15.578f, 26.71f, 2.2f }, { 15.464f, 29.11f, 3.7f }, { 15.713f, 26.30f, 3.8f }, { 15.960f, 26.88f, 4.1f } }, "100223" },
    { "Cepheus", 5, { { 21.310f, 62.59f, 2.5f }, { 21.478f, 70.56f, 3.2f }, { 23.656f, 77.63f, 3.2f }, { 22.828f, 66.20f, 3.5f }, { 22.181f, 58.20f, 3.4f } }, "0112233440" },
    { "", 4, { { 12.934f, 38.32f, 2.9f }, { 17.943f, 51.49f, 2.2f }, { 17.507f, 52.30f, 2.8f }, { 22.961f, -29.62f, 1.2f } }, "" },
};
static inline bool reddish(float ra) { for (float r : { 5.919f, 4.599f, 16.490f, 14.261f, 7.755f }) if (fabsf(ra - r) < 0.0005f) return true; return false; }

static const float LAT = 45 * PI / 180, YEAR = 12 * 1440.0f;
static inline float around(double h) { h = fmod(h, 24); return (float)(h < 0 ? h + 24 : h); }
static inline float sunAt(double clock) { return around(clock / YEAR * 24); }
static inline float starTime(double clock) { return around(clock / YEAR * 24 + 12 + clock / 60); }      // which hour of the sky stands in the south
// east, north, up
static inline vec3 toSky(float ra, float dec, double clock) { const float H = (starTime(clock) - ra) * PI / 12, d = dec * PI / 180; return V(-cosf(d) * sinf(H), cosf(LAT) * sinf(d) - sinf(LAT) * cosf(d) * cosf(H), sinf(LAT) * sinf(d) + cosf(LAT) * cosf(d) * cosf(H)); }
static inline void fromSky(vec3 v, double clock, float& ra, float& dec) { dec = asinf(clampf(sinf(LAT) * v.z + cosf(LAT) * v.y, -1, 1)) * 180 / PI; const float H = atan2f(-v.x, cosf(LAT) * v.z - sinf(LAT) * v.y); ra = around(starTime(clock) - H * 12 / PI); }
static inline vec3 lookTo(float az, float alt) { return V(sinf(az) * cosf(alt), cosf(az) * cosf(alt), sinf(alt)); }
static inline float onPath(float ra) { return 23.4f * sinf(ra * PI / 12); }      // the way the sun, the moon and the planets go
static inline void thingAt(int i, double clock, float& ra, float& dec) {
    const float sun = sunAt(clock), yr = (float)(clock / YEAR); ra = THING[i].ra; dec = THING[i].dec; const int d = (int)floor((clock - 720) / 1440);
    switch (i) { case Q_MOON: ra = around(sun + 12 + ((d % 3 + 3) % 3 - 1) * 1.5f); dec = onPath(ra) * 0.95f; break; case Q_VENUS: ra = around(sun + (sun < 6 ? 3.2f : -3.2f)); dec = onPath(ra) + 2; break; case Q_MARS: ra = around(8 + yr * 12.76f); dec = onPath(ra) + 1; break; case Q_JUPITER: ra = around(5 + yr * 2.02f); dec = onPath(ra); break; case Q_SATURN: ra = around(19 + yr * 0.82f); dec = onPath(ra) + 1; break;
    case Q_COMET: ra = around(20 + yr * 9); dec = 50 + 8 * sinf(yr * 5); break; case Q_GREAT: ra = around(sun + 12); dec = 38; break; default: break; }
}
