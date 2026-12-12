// themes.h - the places the altar can hang. Colours go straight to the shaders; the sky/abyss shaders branch on the id.
#pragma once

enum ThemeId { TH_HELL, TH_FROST, TH_PLAGUE, TH_VOID, TH_STORM, NTHEME };
enum Weather { WX_EMBERS, WX_SNOW, WX_SPORES, WX_MOTES, WX_RAIN };
struct Theme {
    const char* name; const char* motto;
    float hor[3], top[3], pit[3], moon[3], under[3], accent[3], abyssLo[3], abyssHi[3], flame[3];
    float fog, lightning, drone; int weather;
};
static const Theme THEMES[NTHEME] = {
    { "the burning altar", "feed the pit.",
      { .26f, .035f, .04f }, { .018f, .008f, .03f }, { .55f, .12f, .03f }, { .62f, .66f, .92f }, { 1.0f, .36f, .09f }, { .9f, .06f, .03f }, { .07f, .008f, .01f }, { .95f, .32f, .06f }, { 1.0f, .55f, .12f },
      .018f, 1.0f, 1.0f, WX_EMBERS },
    { "frostbitten nave", "the cold keeps what it takes.",
      { .30f, .38f, .50f }, { .03f, .05f, .12f }, { .16f, .30f, .48f }, { .80f, .90f, 1.10f }, { .25f, .50f, .85f }, { .30f, .75f, 1.0f }, { .008f, .015f, .04f }, { .40f, .78f, 1.0f }, { .45f, .80f, 1.0f },
      .028f, 0.0f, .84f, WX_SNOW },
    { "the plague pit", "breathe deep.",
      { .20f, .26f, .05f }, { .025f, .045f, .015f }, { .22f, .45f, .04f }, { .70f, .80f, .45f }, { .45f, .90f, .12f }, { .55f, 1.0f, .12f }, { .015f, .04f, .008f }, { .45f, 1.0f, .12f }, { .60f, 1.0f, .20f },
      .030f, 0.3f, 1.12f, WX_SPORES },
    { "the hungering void", "it is watching.",
      { .10f, .025f, .18f }, { .008f, .0f, .025f }, { .18f, .04f, .32f }, { .70f, .55f, 1.0f }, { .55f, .22f, 1.0f }, { .80f, .30f, 1.0f }, { .004f, .0f, .015f }, { .60f, .30f, 1.0f }, { .85f, .40f, 1.0f },
      .012f, 0.0f, .75f, WX_MOTES },
    { "the drowned chapel", "the sea wants its due.",
      { .17f, .20f, .24f }, { .04f, .05f, .07f }, { .07f, .09f, .12f }, { .55f, .62f, .75f }, { .15f, .22f, .30f }, { 1.0f, .72f, .30f }, { .008f, .012f, .018f }, { .30f, .42f, .50f }, { 1.0f, .70f, .30f },
      .034f, 4.0f, .9f, WX_RAIN },
};
