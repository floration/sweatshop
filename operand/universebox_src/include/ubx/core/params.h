// Packed scene parameters shared by CPU and GPU.
//
// Only vec4/uvec4 members, so the C++ layout equals GLSL std140/std430 layout.
// The host fills this from a human-readable ubx::Config (see ubx/host/config.h);
// all derived quantities (bases, normalisations, grid sizes) are computed there
// so the per-pixel code stays branch-light.
//
// Units: lengths in metres for the planet/atmosphere, parsecs for the galaxy.
// Radiometry is photometric linear sRGB (see color.h).
#ifndef UBX_CORE_PARAMS_H
#define UBX_CORE_PARAMS_H
#include "lang.h"

UBX_NS_BEGIN

struct UbxParams {
    uvec4 seed;            // x: master seed, y: galaxy seed, z: star seed, w: dust seed

    // --- observer / planet (local frame: +Y up at observer, planet centre below) ---
    vec4 observer;         // x: altitude above ground (m), y: planet radius (m), z: atmosphere top radius (m), w: ground albedo
    vec4 sunDir;           // xyz: unit direction to the sun (local frame), w: sun angular radius (rad)
    vec4 sunIlluminance;   // rgb: illuminance at top of atmosphere (lux, linear sRGB), w: sun temperature (K)

    // --- atmosphere (per metre) ---
    vec4 rayleigh;         // rgb: scattering coeff, w: scale height
    vec4 mie;              // x: scattering, y: absorption, z: scale height, w: phase g
    vec4 ozone;            // rgb: absorption coeff at peak, w: layer centre altitude
    vec4 atmoMisc;         // x: ozone layer half-width (m), y: multiple-scattering strength, z: airglow (cd/m^2 at zenith), w: unused

    // --- galaxy (galactic frame, parsecs) ---
    vec4 galBasisX;        // rows of the local->galactic rotation (xyz), w unused
    vec4 galBasisY;
    vec4 galBasisZ;
    vec4 galObserver;      // xyz: observer galactocentric position (pc), w: max march distance (pc)
    vec4 galDisk;          // x: scale length, y: thin scale height, z: local thin-disk lum. density (Lsun/pc^3), w: thick/thin ratio
    vec4 galDisk2;         // x: thick-disk scale height, y: disk temperature (K), z: arm (young) temperature (K), w: disk truncation radius
    vec4 galBulge;         // x: scale radius, y: vertical flattening, z: central lum. density (Lsun/pc^3), w: bulge temperature (K)
    vec4 galArms;          // x: arm count, y: pitch angle (rad), z: arm contrast, w: arm width (fraction of inter-arm spacing)
    vec4 galArms2;         // x: arm phase (rad), y: young-population fraction in arms, z: H-alpha emission strength, w: unused
    vec4 galDust;          // x: scale length, y: scale height, z: local extinction A_V per pc, w: clumpiness [0..1]
    vec4 galDust2;         // x: clump feature size (pc), y: arm dust contrast, z: diffuse-light scale, w: unused

    // --- resolved stars ---
    vec4 stars;            // x: limiting magnitude, y: stars per sr brighter than mag 6.5 (sky average), z: magnitude slope, w: brightest magnitude
    vec4 stars2;           // x: cube grid cells per face edge, y: density-normalisation, z: galactic-plane concentration distance (pc), w: thin disk height for stars (pc)
    vec4 render;           // x: view-ray steps, y: light-ray steps, z: galaxy steps, w: PSF sigma (rad)
};

UBX_NS_END

#endif
