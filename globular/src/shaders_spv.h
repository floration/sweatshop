// SPIR-V for the shaders, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's glslc is
// installed; without it the committed .inc files are used as they are.
#pragma once
#include <stdint.h>
static const uint32_t spv_shape_vert[] =
#include "spv/shape.vert.inc"
;
static const uint32_t spv_shape_frag[] =
#include "spv/shape.frag.inc"
;
static const uint32_t spv_blob_frag[] =
#include "spv/blob.frag.inc"
;
static const uint32_t spv_post_vert[] =
#include "spv/post.vert.inc"
;
static const uint32_t spv_post_frag[] =
#include "spv/post.frag.inc"
;
