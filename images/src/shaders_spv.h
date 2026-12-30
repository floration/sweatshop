// SPIR-V for every shader, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK is installed.
#pragma once
#include <stdint.h>
static const uint32_t spv_mesh_vert[] =
#include "spv/mesh.vert.inc"
;
static const uint32_t spv_mesh_frag[] =
#include "spv/mesh.frag.inc"
;
static const uint32_t spv_sheet_vert[] =
#include "spv/sheet.vert.inc"
;
static const uint32_t spv_sheet_frag[] =
#include "spv/sheet.frag.inc"
;
static const uint32_t spv_table_vert[] =
#include "spv/table.vert.inc"
;
static const uint32_t spv_table_frag[] =
#include "spv/table.frag.inc"
;
static const uint32_t spv_pulp_vert[] =
#include "spv/pulp.vert.inc"
;
static const uint32_t spv_pulp_frag[] =
#include "spv/pulp.frag.inc"
;
static const uint32_t spv_ink_vert[] =
#include "spv/ink.vert.inc"
;
static const uint32_t spv_ink_frag[] =
#include "spv/ink.frag.inc"
;
