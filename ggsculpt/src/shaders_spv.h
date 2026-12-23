// shaders_spv.h - the compiled shaders, baked into the exe. build.bat regenerates src\spv from shaders\.
#pragma once
#include <cstdint>
#define SHADER(n) static const uint32_t spv_##n[] =
SHADER(prep)
#include "spv/prep.comp.inc"
;
SHADER(fill)
#include "spv/fill.comp.inc"
;
SHADER(edit)
#include "spv/edit.comp.inc"
;
SHADER(commit)
#include "spv/commit.comp.inc"
;
SHADER(mip)
#include "spv/mip.comp.inc"
;
SHADER(pick)
#include "spv/pick.comp.inc"
;
SHADER(trace)
#include "spv/trace.comp.inc"
;
SHADER(denoise)
#include "spv/denoise.comp.inc"
;
SHADER(post)
#include "spv/post.comp.inc"
;
SHADER(ui_vert)
#include "spv/ui.vert.inc"
;
SHADER(ui_frag)
#include "spv/ui.frag.inc"
;
