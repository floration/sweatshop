// crt_daylight.h - what the clock does to the light in the room around the television. No Vulkan in here.
//
// The room has a window up right and a lamp up left. DAY says what comes through the window at some hours, and everything between two
// rows is mixed. The numbers are relative to the evening at 19:42, when the lamp is on and the window is a cool gray. The sliders
// "Lamp" and "Window" multiply all of this. The light of the screen itself is always added on top.
#pragma once
static float g_crtHour = 19.7f;                            // 0..24, set by the desktop

struct DayRow {
    float hour;
    float sky, skyColor[3];                                // light of the window on things
    float pane, paneColor[3];                              // the window itself, as it is mirrored in the glass
    float shade, soft;                                     // how much of that light throws shadows, and how soft they are
};
static const DayRow DAY[] = {
    //  hour    light  its color               pane   its color               shade  soft
    {  0.0f,   0.45f, { .46f, .63f, 1.0f },    .14f, { .34f, .50f, 1.0f },    .7f,   .22f },   // the moon
    {  4.6f,   0.45f, { .46f, .63f, 1.0f },    .14f, { .34f, .50f, 1.0f },    .7f,   .22f },
    {  6.0f,   1.7f,  { .60f, .72f, 1.0f },    .8f,  { .48f, .62f, 1.0f },    .6f,   .34f },   // first light is blue
    {  7.2f,   5.0f,  { 1.0f, .76f, .60f },   1.8f,  { 1.0f, .70f, .52f },    .8f,   .26f },   // sunrise
    {  9.0f,   8.5f,  { 1.0f, .96f, .90f },   3.2f,  { .90f, .95f, 1.0f },    .9f,   .28f },
    { 13.0f,  11.0f,  { .97f, .99f, 1.0f },   4.0f,  { .88f, .95f, 1.0f },    .9f,   .32f },   // noon
    { 16.0f,   9.0f,  { 1.0f, .93f, .80f },   3.4f,  { 1.0f, .95f, .86f },    .9f,   .26f },
    { 17.8f,   8.0f,  { 1.0f, .60f, .28f },   3.0f,  { 1.0f, .62f, .30f },   1.0f,   .16f },   // the sun is low and comes straight in
    { 18.8f,   2.6f,  { 1.0f, .50f, .36f },   1.6f,  { 1.0f, .44f, .30f },    .8f,   .26f },   // sunset
    { 19.7f,   1.0f,  { .72f, .84f, 1.0f },   1.0f,  { .72f, .84f, 1.0f },    .0f,   .30f },   // what the television was built in
    { 21.0f,   0.6f,  { .52f, .68f, 1.0f },    .30f, { .40f, .56f, 1.0f },    .4f,   .26f },
    { 22.5f,   0.45f, { .46f, .63f, 1.0f },    .14f, { .34f, .50f, 1.0f },    .7f,   .22f },
    { 24.0f,   0.45f, { .46f, .63f, 1.0f },    .14f, { .34f, .50f, 1.0f },    .7f,   .22f },
};
static const float LAMP_ON = 18.6f, LAMP_OFF = 1.5f;       // somebody goes to bed at half past one and leaves the computer on

struct Daylight { float lamp, sky[3], pane[3], air[3], shade, soft; };   // air: what the walls send back, from everywhere
static Daylight dayAt(float hour) {
    hour = clampv(hour, 0.f, 24.f);
    int i = 0;
    while (i < (int)(sizeof DAY / sizeof *DAY) - 2 && hour >= DAY[i + 1].hour) i++;
    const DayRow &a = DAY[i], &b = DAY[i + 1];
    const float t = sat((hour - a.hour) / (b.hour - a.hour));
    auto mix_ = [&](float x, float y) { return x + (y - x) * t; };
    Daylight d;
    d.lamp = hour >= LAMP_ON || hour < LAMP_OFF ? 1.f : 0.f;
    const float sky = mix_(a.sky, b.sky), pane = mix_(a.pane, b.pane);
    for (int k = 0; k < 3; k++) {
        const float c = mix_(a.skyColor[k], b.skyColor[k]);
        d.sky[k] = sky * c;
        d.pane[k] = pane * mix_(a.paneColor[k], b.paneColor[k]);
        d.air[k] = sqrtf(sky) * (.45f + .55f * c);
    }
    d.shade = mix_(a.shade, b.shade); d.soft = mix_(a.soft, b.soft);
    return d;
}
// The light moves in steps of three minutes, so the baked pictures are not made again in every frame
static Daylight dayNow() { return dayAt(floorf(g_crtHour * 20 + .01f) / 20); }

// Changes whenever a baked setting or the light of the day does
static u64 crtBakeKey() {
    u64 key = tvBakeKey() ^ (powerLed(crtClock()) ? 0 : 0x5bd1e995);
    const Daylight d = dayNow();
    u32 bits[sizeof d / 4];
    memcpy(bits, &d, sizeof d);
    for (u32 b : bits) key = (key ^ b) * 1099511628211ull;
    return key;
}
