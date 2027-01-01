// medals.h - what is counted about you, for ever, and the medals that come out of it. Every medal has three steps: bronze, silver, gold.
#pragma once
#include "base.h"

enum { N_KILL, N_DEATH, N_HEAD, N_POINT, N_BASE, N_REVIVE, N_WRECK, N_WIN, N_ASSIST, N_MEND, N_REPAIR, N_CUT, N_POWER, N_SUPPLY, N_STEAL, N_GIANT, N_PIECE, N_AIR, N_FAR, N_KNIFE, N_NADE, N_BUILT, N_SPOT, N_ORDER, N_RIDE, N_TAGS, N_BACK, N_STREAK, N_BATTLE, N_WAR, N_HOURS, N_GUNS, COUNTS };
struct Medal {
    const char *name, *text;
    int count, step[3]; // which number, and how much of it for bronze, silver and gold
};
static const int MEDALPAY[3] = { 250, 1000, 4000 };
static const Medal MEDAL[] = {
    { "STEADY HAND", "Take out %d enemies", N_KILL, { 50, 500, 5000 } },
    { "BETWEEN THE EYES", "Make %d head shots", N_HEAD, { 25, 250, 2000 } },
    { "GROUND TAKEN", "Turn %d control points", N_POINT, { 20, 200, 1000 } },
    { "FLAG BEARER", "Help take %d bases", N_BASE, { 5, 50, 300 } },
    { "NOT TODAY", "Bring %d people back", N_REVIVE, { 20, 200, 1500 } },
    { "WARM HANDS", "Heal %d times", N_MEND, { 50, 500, 4000 } },
    { "WRENCH", "Repair %d times", N_REPAIR, { 50, 500, 4000 } },
    { "SCRAP DEALER", "Destroy %d vehicles", N_WRECK, { 10, 100, 700 } },
    { "CLEAR SKY", "Shoot down %d aircraft", N_AIR, { 5, 50, 300 } },
    { "LIGHTS OUT", "Cut the power of %d bases", N_CUT, { 3, 30, 200 } },
    { "LIGHTS ON", "Repair the power of %d bases", N_POWER, { 3, 30, 200 } },
    { "THE LONG ROAD", "Bring supply to %d bases", N_SUPPLY, { 3, 30, 200 } },
    { "FINDERS KEEPERS", "Steal %d vehicles", N_STEAL, { 3, 25, 150 } },
    { "PIECE BY PIECE", "Destroy %d pieces of giants", N_PIECE, { 3, 25, 150 } },
    { "GIANT SLAYER", "Be there when %d giants fall", N_GIANT, { 1, 8, 40 } },
    { "FAR AWAY", "Take out %d from over 100 m", N_FAR, { 15, 150, 1000 } },
    { "CLOSE ENOUGH", "Take out %d with the rifle butt or the baton", N_KNIFE, { 10, 80, 500 } },
    { "RETURN TO SENDER", "Take out %d with grenades", N_NADE, { 15, 150, 1000 } },
    { "FOUR WALLS", "Build %d things", N_BUILT, { 25, 250, 1500 } },
    { "POINTING FINGER", "Mark %d enemies who then fall", N_SPOT, { 25, 250, 1500 } },
    { "WORD OF COMMAND", "Give %d orders that work out", N_ORDER, { 5, 50, 300 } },
    { "FULL HOUSE", "Drive %d people to the fight", N_RIDE, { 30, 300, 2000 } },
    { "NAME COLLECTOR", "Take the tags of %d commanders", N_TAGS, { 3, 25, 150 } },
    { "HELPING HAND", "Make %d assists", N_ASSIST, { 50, 500, 3000 } },
    { "STILL STANDING", "%d in a row without dying", N_STREAK, { 10, 20, 40 } },
    { "STILL HERE", "Fight %d battles to the end", N_BATTLE, { 3, 30, 200 } },
    { "WINNING SIDE", "Win %d battles", N_WIN, { 2, 20, 120 } },
    { "TO THE LAST", "Win %d whole wars", N_WAR, { 1, 3, 10 } },
    { "GUNSMITH", "Make %d guns as good as they get", N_GUNS, { 1, 6, 27 } },
};
static const int MEDALS = (int)(sizeof MEDAL / sizeof MEDAL[0]);
static void medalText(char* b, size_t size, int m, int want) { // what it takes, and right for one of something as well
    const char* t = MEDAL[m].text;
    if (want == 1) t = MEDAL[m].count == N_GIANT ? "Be there when %d giant falls" : MEDAL[m].count == N_WAR ? "Win %d whole war" : MEDAL[m].count == N_GUNS ? "Make %d gun as good as it gets" : t;
    snprintf(b, size, t, want);
}
static int medalStep(int m, const int* count) { // 0 none, 1 bronze, 2 silver, 3 gold
    int n = 0;
    while (n < 3 && count[MEDAL[m].count] >= MEDAL[m].step[n]) n++;
    return n;
}
