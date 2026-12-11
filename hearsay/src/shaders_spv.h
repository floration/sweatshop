// SPIR-V for every shader, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's glslc is
// installed; without it the committed .inc files are used as they are.
#pragma once
#include <stdint.h>
static const uint32_t spv_scene_vert[] =
#include "spv/scene.vert.inc"
;
static const uint32_t spv_scene_frag[] =
#include "spv/scene.frag.inc"
;
static const uint32_t spv_post_vert[] =
#include "spv/post.vert.inc"
;
static const uint32_t spv_echo_frag[] =
#include "spv/echo.frag.inc"
;
static const uint32_t spv_final_frag[] =
#include "spv/final.frag.inc"
;
static const uint32_t spv_ui_vert[] =
#include "spv/ui.vert.inc"
;
static const uint32_t spv_ui_frag[] =
#include "spv/ui.frag.inc"
;
