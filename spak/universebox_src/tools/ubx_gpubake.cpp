// ubx_gpubake: headless Vulkan compute baker (any OS with a Vulkan driver).
// Runs the same core as ubx_bake, compiled to SPIR-V, so outputs can be diffed:
//
//   ubx_gpubake [scene.ubx] [-o out.hdr|.exr] [-H height] [--layers MASK]
//               [--set key=value]... [--spv path/to/sky.comp.spv]
//   ubx_bake --compare cpu.hdr gpu.hdr
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "../viewer/vk_common.h"
#include "ubx/host/config.h"
#include "ubx/host/image.h"

using namespace ubx;

static std::string exe_dir(const char* argv0) {
    std::string s(argv0);
    size_t p = s.find_last_of("/\\");
    return p == std::string::npos ? std::string(".") : s.substr(0, p);
}

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    Config cfg;
    std::string out = "sky_gpu.hdr";
    std::string spvPath = exe_dir(argv[0]) + "/sky.comp.spv";
    int height = 1024;
    uint32_t layers = 31u;
    std::string err;
    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& a = args[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= args.size()) {
                std::fprintf(stderr, "missing value after %s\n", a.c_str());
                std::exit(2);
            }
            return args[++i];
        };
        if (a == "-o" || a == "--out") out = next();
        else if (a == "-H" || a == "--height") height = std::atoi(next().c_str());
        else if (a == "--layers") layers = uint32_t(std::strtoul(next().c_str(), nullptr, 0));
        else if (a == "--spv") spvPath = next();
        else if (a == "--set") {
            std::string kv = next();
            size_t eq = kv.find('=');
            if (eq == std::string::npos || !set_config_value(cfg, kv.substr(0, eq), kv.substr(eq + 1), err)) {
                std::fprintf(stderr, "--set %s: %s\n", kv.c_str(), err.empty() ? "expected key=value" : err.c_str());
                return 2;
            }
        } else if (!a.empty() && a[0] == '-') {
            std::fprintf(stderr, "unknown option %s\n", a.c_str());
            return 2;
        } else if (!load_config(a, cfg, err)) {
            std::fprintf(stderr, "%s\n", err.c_str());
            return 2;
        }
    }

    std::vector<uint32_t> spirv;
    if (!ubxvk::load_spirv(spvPath, spirv)) {
        std::fprintf(stderr, "cannot load SPIR-V from %s (use --spv)\n", spvPath.c_str());
        return 2;
    }

    ubxvk::Context ctx;
    ubxvk::create_context(ctx, {}, {}, nullptr, nullptr);
    std::printf("device: %s\n", ctx.props.deviceName);

    const uint32_t W = uint32_t(height) * 2, H = uint32_t(height);
    ubxvk::Buffer ubo = ubxvk::create_host_buffer(ctx, sizeof(UbxParams), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
    UbxParams P = pack_params(cfg, 3.14159265358979 / H);
    std::memcpy(ubo.mapped, &P, sizeof(P));
    ubxvk::Image display = ubxvk::create_image(ctx, 1, 1, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_STORAGE_BIT);
    ubxvk::Image bake = ubxvk::create_image(ctx, W, H, VK_FORMAT_R32G32B32A32_SFLOAT,
                                            VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    ubxvk::run_once(ctx, [&](VkCommandBuffer cb) {
        ubxvk::image_barrier(cb, display.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, 0,
                             VK_ACCESS_SHADER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                             VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
    });
    ubxvk::SkyPipeline sp = ubxvk::create_sky_pipeline(ctx, spirv);
    ubxvk::write_sky_descriptors(ctx, sp, ubo, display.view, bake.view);

    auto t0 = std::chrono::steady_clock::now();
    ImageF img = ubxvk::gpu_bake_equirect(ctx, sp, bake, layers);
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    int rc = 0;
    if (!write_image(out, img)) {
        std::fprintf(stderr, "failed to write %s\n", out.c_str());
        rc = 1;
    } else {
        std::printf("wrote %s (%ux%u) in %.2f s\n", out.c_str(), W, H, secs);
    }

    vkDeviceWaitIdle(ctx.device);
    ubxvk::destroy_sky_pipeline(ctx, sp);
    ubxvk::destroy_image(ctx, bake);
    ubxvk::destroy_image(ctx, display);
    ubxvk::destroy_buffer(ctx, ubo);
    ubxvk::destroy_context(ctx);
    return rc;
}
