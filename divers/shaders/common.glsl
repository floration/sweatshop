// shared by the world and sky shaders
layout(set = 0, binding = 0) uniform View {
    mat4 vp;
    vec4 cam;     // xyz eye, w time
    vec4 camR;    // xyz right, w tan(half fov x)
    vec4 camU;    // xyz up, w tan(half fov y)
    vec4 camF;    // xyz forward
    vec4 fogCol;  // rgb, w fog start
    vec4 misc;    // x fog end, y width, z height, w vertex snap on
    vec4 skyTop;  // rgb, w dither on
    vec4 skyHor;  // rgb, w night
    vec4 sun;     // xyz direction to the sun, w ambient
    vec4 sunCol;  // rgb
    vec4 cloud;   // x cloud altitude, y coverage, z he wears the tracking suit, w 1 at night
    vec4 shO;     // the diver's shadow: his picture as the light sees him. xyz its top left corner, w how dark, 0 for none
    vec4 shR;     // xyz to the right, one over the picture's width long, w which picture
    vec4 shD;     // xyz down, the same way, w how far the light gets before it hits the ground
    vec4 shL;     // xyz toward the light, w the canopy is out
    vec4 caC;     // the canopy: its middle
    vec4 caS;     // along its span, one over half of it long
    vec4 caF;     // along its chord, the same way
    vec4 mist;    // fog that thickens on the way down: x how thick at the bottom, y where that is, z the height it takes to thin out
    vec4 him;     // the light on the diver's picture. rgb, w how much of his color is left
} U;

// how much of it lies between the eye and p
float mistTo(vec3 p) {
    if (U.mist.x <= 0.0) return 0.0;
    float a = exp(-max(U.cam.y - U.mist.y, 0.0) / U.mist.z), b = exp(-max(p.y - U.mist.y, 0.0) / U.mist.z), dy = p.y - U.cam.y;
    float k = abs(dy) < 4.0 ? (a + b) * 0.5 : clamp(U.mist.z * (a - b) / dy, 0.0, 1.0);
    return 1.0 - exp(-U.mist.x * k * length(p - U.cam.xyz));
}

// the PS1 look: 4x4 ordered dither, then 5 bits a channel
vec3 psx(vec3 c, vec2 frag) {
    const float B[16] = float[16](0., 8., 2., 10., 12., 4., 14., 6., 3., 11., 1., 9., 15., 7., 13., 5.);
    ivec2 p = ivec2(frag) & 3;
    float d = U.skyTop.w > 0.5 ? (B[p.y * 4 + p.x] / 16.0 - 0.47) / 24.0 : 0.0;
    c = clamp(c + d, 0.0, 1.0);
    return floor(c * 31.0 + 0.5) / 31.0;
}
float bayer(vec2 frag) {
    const float B[16] = float[16](0., 8., 2., 10., 12., 4., 14., 6., 3., 11., 1., 9., 15., 7., 13., 5.);
    ivec2 p = ivec2(frag) & 3; return (B[p.y * 4 + p.x] + 0.5) / 16.0;
}
