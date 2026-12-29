# UniverseBox

A procedural generator for physically based space environments at planetary scale and up. You give it a scene description, and it returns radiance in absolute photometric units (cd/m², linear Rec.709). That radiance can be baked to an HDRI/skybox or rendered live.

The core is **one set of headers that compiles as both C++17 and GLSL 4.50**. The CPU baker and the Vulkan compute shader execute the same source. The repo checks that they agree: on the reference scenes the relative RMS difference between the two bakes is below 2e-4.

## What milestone 1 models

| Layer | Model |
|---|---|
| Atmosphere | Rayleigh, Mie (Cornette-Shanks phase) and an ozone tent layer, integrated per segment as in Hillaire 2020 with a stable `(1-e^-x)/x`. Multiple scattering is an isotropic source term, and the green airglow layer sits near 95 km. Earth's shadow and the Belt of Venus emerge at twilight. |
| Sun | Blackbody colour from the Planckian locus (Kim et al.), illuminance at the top of the atmosphere, and a limb-darkened disk normalised to that illuminance. |
| Galaxy (diffuse light) | Ray-marched from the observer's real galactocentric position. Components are thin and thick exponential disks, an oblate bulge, logarithmic spiral arms with a young blue population and H-alpha, and clumpy log-normal dust with Cardelli reddening. The conversion is Lsun/pc² to cd/m², with no fudge factor. |
| Stars | Generated per cell on a galactic-frame cube map. Each cell draws a Poisson count from the observed N(<m) slope, concentrated toward the galactic plane. Magnitudes come from the inverse CDF and temperatures from the Hipparcos-like spectral mix. Each star is splatted with an energy-conserving PSF, so the illuminance per star is exact. |
| Ground | A Lambertian planet surface with sunlight passed through the atmosphere, plus an approximate skylight term. |

Reference values from the default scenes:
- Clear-sky horizon at a 25° sun: about 7,000 cd/m².
- Twilight zenith at −6°: about 0.8 cd/m².
- Milky Way band: 1 to 6 × 10⁻⁴ cd/m².

## Layout

```
include/ubx/core/   portable core (C++ and GLSL): lang shim, hash, noise, colour,
                    params, atmosphere, galaxy, stars, sky (entry point), tonemap
include/ubx/host/   C++-only: scene config + packing, image I/O (.hdr/.exr), CPU bakers
src/                host implementations (no dependencies)
tools/ubx_bake      CPU reference baker + image comparison
tools/ubx_gpubake   headless Vulkan compute baker (any OS with a Vulkan driver)
viewer/             Win32 + raw Vulkan viewer, shared Vulkan helpers, sky.comp
scenes/             example scene files
```

There are no dependencies except the Vulkan SDK, which only the GPU baker and the viewer use. The core and `ubx_bake` build with any C++17 compiler.

## Building on Windows

Prerequisites:
- Visual Studio 2022 with the "Desktop development with C++" workload.
- CMake 3.20 or newer.
- The [LunarG Vulkan SDK](https://vulkan.lunarg.com/). It provides the loader, the headers and `glslc`.

```
build.bat
build\Release\ubx_viewer.exe scenes\earth_night.ubx
```

To enable validation, set `UBX_VALIDATION=1`. The SDK provides the layer.

### Viewer controls

| Input | Action |
|---|---|
| Left-drag / wheel | Look around / field of view |
| Up, Down (Shift ×5) | Sun elevation |
| Left, Right | Sun azimuth |
| PgUp / PgDn | Altitude ×2 / ÷2, from the ground out to deep space |
| + / − , E | Manual exposure / toggle auto exposure |
| 1–5 | Toggle atmosphere, sun, galaxy, stars, ground |
| G | Next seed |
| R | Reload the scene file |
| [ / ] | Render resolution scale |
| V | Toggle vsync |
| F9 | GPU bake to `ubx_gpu_bake.hdr` and `.exr` |
| F10 | CPU bake of the same scene, then print the CPU vs GPU difference |

## Baking from the command line

```
ubx_bake scenes\earth_day.ubx -H 2048 -o day.exr              # 4096x2048 equirect, absolute units
ubx_bake scenes\deep_space.ubx --cube -H 1024 -o space.hdr     # six cube faces _px.._nz
ubx_bake scenes\earth_night.ubx --set seed=42 --set star_limiting_mag=11 -o night.hdr
ubx_gpubake scenes\earth_night.ubx -H 1024 -o night_gpu.hdr
ubx_bake --compare night.hdr night_gpu.hdr                     # CPU/GPU parity check
ubx_bake --dump                                                # every scene key with its default
```

Bakes stay linear and absolute. To match a camera, multiply by `1 / (1.2 · 2^EV100)`. The viewer's auto-exposure uses the standard K = 12.5 reflected-light calibration.

## Writing core code

Core code must stay in the shared C++/GLSL subset. The rules are listed at the top of `include/ubx/core/lang.h`:
- No swizzles beyond single components.
- No arrays, pointers or recursion.
- `UBX_FN` on every function.
- `UBX_CREF`, `UBX_OUT` and `UBX_INOUT` for parameters.

`UbxParams` holds only `vec4` and `uvec4` members, so its layout is identical on the CPU and on the GPU.

## Known limitations (milestone 1)

- Multiple scattering is an analytic approximation, not Hillaire's LUT. Zenith luminance is on the low side for a mid-height sun, around 1,000 cd/m² at 25°.
- Resolved-star density follows galactic latitude only. Dust does not yet dim individual stars.
- The planet surface is a flat-albedo sphere. Terrain, oceans and clouds come with the planet milestone.
- Nebulae, other galaxies, zodiacal light and the Moon are not in yet.
