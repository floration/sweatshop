#version 450
// Sun shadow map: depth only, but open trusses cut holes so their shadows are lattices too.
layout(location = 0) in vec3 vW;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec4 vC;
layout(location = 3) in vec4 vP;
layout(location = 4) in vec3 vS;
layout(location = 5) in vec3 vLN;
void main() {
    if (int(vP.y + 0.5) == 10) {
        vec3 a = abs(vLN); vec2 uv = (a.x > a.y && a.x > a.z) ? vS.zy : (a.y > a.z ? vS.xz : vS.xy);
        vec2 q = uv / 0.5; vec2 cell = fract(q); float e = 0.13;
        bool frame = cell.x < e || cell.x > 1.0 - e || cell.y < e || cell.y > 1.0 - e;
        bool diag = abs(cell.x - (mod(floor(q.x) + floor(q.y), 2.0) < 1.0 ? cell.y : 1.0 - cell.y)) < e * 0.75;
        if (!frame && !diag) discard;
    }
}
