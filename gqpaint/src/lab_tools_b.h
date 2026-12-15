#pragma once
// Lab tools, set B. See lab.h for the LabTool / LabCtx API and the pixel helpers.
static const LabTool LAB_TOOLS_B[] = {
    { "Placeholder B", "", "O8,8,5,m", LK_CLICK, 0, nullptr, [](LabCtx& c) { lpaintDot(c.x, c.y, c.r, 1.f); }, nullptr, nullptr, 20 },
};
