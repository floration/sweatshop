// shaders_spv.h - the compiled shaders, embedded. build.bat regenerates src\spv\*.inc when glslc is around.
#pragma once
#include <stdint.h>
static const uint32_t spv_ui_vert[] =
#include "spv/ui.vert.inc"
;
static const uint32_t spv_ui_frag[] =
#include "spv/ui.frag.inc"
;
