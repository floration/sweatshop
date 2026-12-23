// photo.glsl - the camera of the capture screen. The picture is made in windows: the preview is one, a file is many side by side.
// Everything with a size is a share of the width of the whole picture, so the preview and a file of any size agree.
layout(std140, binding = 24) uniform Photo {
    vec4 cu[256]; // tone curves for red, green and blue
    vec4 eye;     // where the lens is, in units from the middle of the canvas; w: 0 for a flat scan
    vec4 ax;      // the way right, and the tangent of half the width
    vec4 ay;      // the way down, and the tangent of half the height
    vec4 az;      // the way it looks, and how much straight lines bend
    vec4 foc;     // blur, distance in focus, most blur there can be, blur in the corners
    vec4 fram;    // flat scan: middle, half width, half height
    vec4 opt;     // color fringes, dark corners, glow, grain
    vec4 dev;     // exposure, sharpness, local contrast, smoothing
    vec4 wb;      // gain of red, green, blue, and saturation
    vec4 rad;     // radius of sharpness, local contrast, smoothing; 1: nothing but canvas is in the picture
    vec4 wr[7];   // wear and accidents: 26 dials (see wear.glsl and scene.h), which arrangement of them, and whether any is on
} ph;
layout(push_constant) uniform PC { vec4 win; vec4 b; } pc; // first pixel of the window, size of the whole picture | margin of the window
const float GOLD = 2.39996323;
vec2 spiral(int i, int n) { float a = float(i) * GOLD; return sqrt((float(i) + 0.5) / float(n)) * vec2(cos(a), sin(a)); }
// spreads n looks over a disc of so many pixels: which smaller copy has pixels about as far apart
float copyFor(float r, int n) { return max(log2(r * 1.8 / sqrt(float(n))), 0.0); }
