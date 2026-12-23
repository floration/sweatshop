#version 450
layout(push_constant)uniform P{vec4 r,u,f,s;}p;layout(location=0)out vec3 d;
void main(){vec2 v=vec2(gl_VertexIndex==1?3:-1,gl_VertexIndex==2?3:-1);gl_Position=vec4(v,0,1);d=p.f.xyz+p.r.xyz*v.x+p.u.xyz*v.y;}
