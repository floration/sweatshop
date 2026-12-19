// SPIR-V for the shaders, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's glslc is
// installed; without it the committed .inc files are used as they are.
#pragma once
#include <stdint.h>
#define SPV(name, file) static const uint32_t name[] =
SPV(spv_sky_vert, x)
#include "spv/sky.vert.inc"
;
SPV(spv_sky_frag, x)
#include "spv/sky.frag.inc"
;
SPV(spv_ground_vert, x)
#include "spv/ground.vert.inc"
;
SPV(spv_ground_frag, x)
#include "spv/ground.frag.inc"
;
SPV(spv_grass_vert, x)
#include "spv/grass.vert.inc"
;
SPV(spv_grass_frag, x)
#include "spv/grass.frag.inc"
;
SPV(spv_pill_vert, x)
#include "spv/pill.vert.inc"
;
SPV(spv_pill_frag, x)
#include "spv/pill.frag.inc"
;
SPV(spv_ui_vert, x)
#include "spv/ui.vert.inc"
;
SPV(spv_ui_frag, x)
#include "spv/ui.frag.inc"
;
SPV(spv_post_vert, x)
#include "spv/post.vert.inc"
;
SPV(spv_lens_frag, x)
#include "spv/lens.frag.inc"
;
SPV(spv_optics_frag, x)
#include "spv/optics.frag.inc"
;
SPV(spv_sensor_frag, x)
#include "spv/sensor.frag.inc"
;
SPV(spv_exposure_frag, x)
#include "spv/exposure.frag.inc"
;
SPV(spv_dip_frag, x)
#include "spv/dip.frag.inc"
;
SPV(spv_codec_frag, x)
#include "spv/codec.frag.inc"
;
SPV(spv_grade_frag, x)
#include "spv/grade.frag.inc"
;
SPV(spv_depth_resolve_frag, x)
#include "spv/depth_resolve.frag.inc"
;
SPV(spv_lens_depth_frag, x)
#include "spv/lens_depth.frag.inc"
;
SPV(spv_lens_velocity_frag, x)
#include "spv/lens_velocity.frag.inc"
;
SPV(spv_sky_transmittance_frag, x)
#include "spv/sky_transmittance.frag.inc"
;
SPV(spv_sky_multiscatter_frag, x)
#include "spv/sky_multiscatter.frag.inc"
;
SPV(spv_sky_view_frag, x)
#include "spv/sky_view.frag.inc"
;
SPV(spv_sky_ambient_frag, x)
#include "spv/sky_ambient.frag.inc"
;
SPV(spv_cloud_shadow_frag, x)
#include "spv/cloud_shadow.frag.inc"
;
SPV(spv_clouds_frag, x)
#include "spv/clouds.frag.inc"
;
SPV(spv_cloud_resolve_frag, x)
#include "spv/cloud_resolve.frag.inc"
;
SPV(spv_ibl_capture_frag, x)
#include "spv/ibl_capture.frag.inc"
;
SPV(spv_ibl_filter_frag, x)
#include "spv/ibl_filter.frag.inc"
;
SPV(spv_lens_sim_frag, x)
#include "spv/lens_sim.frag.inc"
;
SPV(spv_lens_dirt_frag, x)
#include "spv/lens_dirt.frag.inc"
;
SPV(spv_vol_shafts_frag, x)
#include "spv/vol_shafts.frag.inc"
;
SPV(spv_volumetrics_frag, x)
#include "spv/volumetrics.frag.inc"
;
SPV(spv_bloom_prefilter_frag, x)
#include "spv/bloom_prefilter.frag.inc"
;
SPV(spv_bloom_down_frag, x)
#include "spv/bloom_down.frag.inc"
;
SPV(spv_bloom_up_frag, x)
#include "spv/bloom_up.frag.inc"
;
SPV(spv_sharpen_frag, x)
#include "spv/sharpen.frag.inc"
;
SPV(spv_codec_encode_frag, x)
#include "spv/codec_encode.frag.inc"
;
SPV(spv_codec_dct_rows_frag, x)
#include "spv/codec_dct_rows.frag.inc"
;
SPV(spv_codec_dct_cols_frag, x)
#include "spv/codec_dct_cols.frag.inc"
;
SPV(spv_codec_idct_cols_frag, x)
#include "spv/codec_idct_cols.frag.inc"
;
SPV(spv_codec_idct_rows_frag, x)
#include "spv/codec_idct_rows.frag.inc"
;
SPV(spv_codec_decode_frag, x)
#include "spv/codec_decode.frag.inc"
;
SPV(spv_codec_view_frag, x)
#include "spv/codec_view.frag.inc"
;
SPV(spv_copy_frag, x)
#include "spv/copy.frag.inc"
;
SPV(spv_camera_stats_frag, x)
#include "spv/camera_stats.frag.inc"
;
SPV(spv_dof_coc_frag, x)
#include "spv/dof_coc.frag.inc"
;
SPV(spv_dof_blur_frag, x)
#include "spv/dof_blur.frag.inc"
;
SPV(spv_shutter_frag, x)
#include "spv/shutter.frag.inc"
;
SPV(spv_demosaic_frag, x)
#include "spv/demosaic.frag.inc"
;
SPV(spv_sensor_view_frag, x)
#include "spv/sensor_view.frag.inc"
;
SPV(spv_bufview_frag, x)
#include "spv/bufview.frag.inc"
;
SPV(spv_shadow_depth_frag, x)
#include "spv/shadow_depth.frag.inc"
;
SPV(spv_grass_shadow_frag, x)
#include "spv/grass_shadow.frag.inc"
;
SPV(spv_glass_frag, x)
#include "spv/glass.frag.inc"
;
SPV(spv_scene_hist_frag, x)
#include "spv/scene_hist.frag.inc"
;
SPV(spv_gi_frag, x)
#include "spv/gi.frag.inc"
;
SPV(spv_vol_light_frag, x)
#include "spv/vol_light.frag.inc"
;
SPV(spv_look_frag, x)
#include "spv/look.frag.inc"
;
SPV(spv_streak_frag, x)
#include "spv/streak.frag.inc"
;
SPV(spv_streak_apply_frag, x)
#include "spv/streak_apply.frag.inc"
;
SPV(spv_taa_frag, x)
#include "spv/taa.frag.inc"
;
SPV(spv_taa_sharpen_frag, x)
#include "spv/taa_sharpen.frag.inc"
;
SPV(spv_fxaa_frag, x)
#include "spv/fxaa.frag.inc"
;
#undef SPV
