// shaders_spv.h - the compiled shaders of the sculpting mode. build.bat regenerates src\spv\sculpt from shaders\sculpt.
#pragma once
#include <cstdint>
#define SHADER(n) static const uint32_t spv_##n[] =
SHADER(prep)
#include "../spv/sculpt/prep.comp.inc"
;
SHADER(fill)
#include "../spv/sculpt/fill.comp.inc"
;
SHADER(edit)
#include "../spv/sculpt/edit.comp.inc"
;
SHADER(commit)
#include "../spv/sculpt/commit.comp.inc"
;
SHADER(mip)
#include "../spv/sculpt/mip.comp.inc"
;
SHADER(pick)
#include "../spv/sculpt/pick.comp.inc"
;
SHADER(trace)
#include "../spv/sculpt/trace.comp.inc"
;
SHADER(denoise)
#include "../spv/sculpt/denoise.comp.inc"
;
SHADER(post)
#include "../spv/sculpt/post.comp.inc"
;
// the corners of the interface are the same as in the painting mode
SHADER(ui_vert)
#include "../spv/ui.vert.inc"
;
SHADER(ui_frag)
#include "../spv/sculpt/ui.frag.inc"
;
