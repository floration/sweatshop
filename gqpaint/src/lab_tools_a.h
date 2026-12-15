#pragma once
// Lab tools, set A. See lab.h for the LabTool / LabCtx API and the pixel helpers.

// example: a brush that smears the picture sideways in a sine wave
static void labWobbleStep(LabCtx& c) {
    ldisc(c.x, c.y, c.r, [&](int x, int y, float d) {
        float k = (1 - d) * c.str * 6.f, off = sinf(y * 0.35f + c.time * 3.f) * k;
        u32 s = lsample(x + .5f + off, y + .5f); lblend(x, y, s, 1.f);
    });
}
// example: click to stamp a ring of dots in your paint
static void labRingStep(LabCtx& c) {
    int n = 6 + c.variant * 6;
    for (int i = 0; i < n; i++) { float a = i * 6.2831853f / n; lpaintDot(c.x + cosf(a) * c.r, c.y + sinf(a) * c.r, 1.f + c.str * c.r * 0.15f, 1.f); }
}
static const LabTool LAB_TOOLS_A[] = {
    { "Wobble", "Drag to smear the picture sideways in a wave. Strength sets how far.", "l1,4,4,2,b l4,2,8,6,b l8,6,12,2,b l12,2,15,4,b l1,10,4,8,n l4,8,8,12,n l8,12,12,8,n l12,8,15,10,n", LK_BRUSH, 0, nullptr, labWobbleStep, nullptr, nullptr, 30 },
    { "Dot Ring", "Click to stamp a ring of dots in your paint, as wide as the size.", "o8,8,6,g O8,2,1,r O14,8,1,r O8,14,1,r O2,8,1,r O12,4,1,r O12,12,1,r O4,12,1,r O4,4,1,r", LK_CLICK, 0, nullptr, labRingStep, nullptr, "6 dots|12 dots|18 dots|24 dots", 40 },
};
