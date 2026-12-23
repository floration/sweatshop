#version 450
layout(set=0,binding=0) uniform sampler2D font;
layout(set=0,binding=1) uniform sampler2D thumbs;
layout(location=0) in vec3 uv;
layout(location=1) in vec4 c;
layout(location=0) out vec4 o;
// uv.z: 0 plain, 1 text, 2 a picture from the thumbnail sheet, 3 a line with soft edges (uv.x across, uv.y its half width)
void main() {
    float a = c.a;
    vec3 k = c.rgb;
    if (uv.z > 2.5) a *= clamp(uv.y + 0.5 - abs(uv.x), 0.0, 1.0);
    else if (uv.z > 1.5) k *= textureLod(thumbs, uv.xy, 0.0).rgb;
    else if (uv.z > 0.5) a *= textureLod(font, uv.xy, 0.0).r;
    o = vec4(k*a, a);
}
