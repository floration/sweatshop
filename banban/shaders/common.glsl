// Shared by the 3D shaders. Every nested board is lit in its own space, so the same grid lookup works at every depth.
struct Inst { vec4 w[3]; vec4 l[3]; vec4 tint; vec4 misc; };   // rows: world from mesh, board from mesh. misc: board, own box, a, b
struct Lev { vec4 light; vec4 haze; uvec4 info; vec4 par[3]; uvec4 walls; };   // light.w theme; info: n, first box, boxes, parent+1 with this board's own box in the parent above bit 16; par: parent from board
layout(set = 0, binding = 0, std430) readonly buffer IB { Inst inst[]; };
layout(set = 0, binding = 1, std430) readonly buffer LB { Lev lev[]; };
layout(set = 0, binding = 2, std430) readonly buffer BB { vec4 box[]; };
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 p; vec4 q; } pc;   // cam.w time
