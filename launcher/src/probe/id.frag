#version 450
// Writes who drew this pixel: draw number, triangle, copy, depth. The 15 and the 240 are patched for each pipeline.
layout(location = 15) flat in int inst;
layout(push_constant) uniform P { layout(offset = 240) uint id; } pc;
layout(location = 0) out uvec4 o;
void main() { o = uvec4(pc.id, uint(gl_PrimitiveID), uint(inst), floatBitsToUint(gl_FragCoord.z)); }
