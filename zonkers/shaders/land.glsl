layout(std430,set=0,binding=2) readonly buffer Land { vec4 H[]; };   // height, distance to road, town, forest
const int HN = 256;
vec4 at(ivec2 c) { c &= HN-1; return H[c.y*HN + c.x]; }
vec4 landAt(vec2 p) {   // the same two triangles per cell the mesh and the collision use
    vec2 g = p/2.0; ivec2 i = ivec2(floor(g)); vec2 f = g - vec2(i); vec4 b = at(i+ivec2(1,0)), c = at(i+ivec2(0,1));
    if (f.x + f.y <= 1.0) { vec4 a = at(i); return a + (b-a)*f.x + (c-a)*f.y; }
    vec4 d = at(i+ivec2(1,1)); return d + (c-d)*(1.0-f.x) + (b-d)*(1.0-f.y);
}
