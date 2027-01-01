#version 450
#include "common.glsl"
layout(location = 0) in vec2 vUv; layout(location = 1) flat in uint vCard;
void main() { if (vCard == 1u && texture(tex, vec3(vUv.x, 1.0 - vUv.y, float(L_CARD))).a < 0.5 / (1.0 + 0.2 * max(textureQueryLod(tex, vUv).y, 0.0))) discard; }      // the smaller pictures of the leaves are blurred and would throw less and less shadow
