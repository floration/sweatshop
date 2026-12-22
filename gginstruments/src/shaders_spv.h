// shaders_spv.h - the compiled shaders, written by build.bat into src\spv
#pragma once
#include <stdint.h>
#define SPV_(n, f) static const uint32_t spv_##n[] =
SPV_(scene_vert, 0)
#include "spv/scene.vert.inc"
;
SPV_(scene_frag, 0)
#include "spv/scene.frag.inc"
;
SPV_(shadow_vert, 0)
#include "spv/shadow.vert.inc"
;
SPV_(full_vert, 0)
#include "spv/full.vert.inc"
;
SPV_(bloom_frag, 0)
#include "spv/bloom.frag.inc"
;
SPV_(post_frag, 0)
#include "spv/post.frag.inc"
;
SPV_(ui_vert, 0)
#include "spv/ui.vert.inc"
;
SPV_(ui_frag, 0)
#include "spv/ui.frag.inc"
;
