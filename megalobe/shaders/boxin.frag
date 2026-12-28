#version 460
#extension GL_GOOGLE_include_directive : require
// for the few boxes the camera is inside of, or nearly: they are drawn from their back
#define INSIDE
#include "box.glsl"
