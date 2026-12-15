#pragma once
// Lab tools, set F. See lab.h for the LabTool / LabCtx API and the pixel helpers.
static const LabTool LAB_TOOLS_F[] = {
    { "Placeholder F", "", "O8,8,5,m", LK_CLICK, 0, nullptr, [](LabCtx& c) { lpaintDot(c.x, c.y, c.r, 1.f); }, nullptr, nullptr, 20 },
};
