#version 450
layout(push_constant)uniform P{vec4 r,u,f,s;}p;layout(location=0)in vec3 d;layout(location=0)out vec4 o;layout(set=0,binding=0)uniform texture2DArray a;layout(set=0,binding=1)uniform texture2DArray b;layout(set=0,binding=2)uniform sampler s;
vec3 fc(vec3 v){vec3 a=abs(v);float m;vec2 q;float f;if(a.x>=a.y&&a.x>=a.z){m=a.x;f=v.x>0?0:1;q=vec2(v.x>0?-v.z:v.z,-v.y);}else if(a.y>=a.z){m=a.y;f=v.y>0?2:3;q=vec2(v.x,v.y>0?v.z:-v.z);}else{m=a.z;f=v.z>0?4:5;q=vec2(v.z>0?v.x:-v.x,-v.y);}return vec3(q/m*.5+.5,f);}
float h(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453);}
void main(){vec3 v=normalize(d);vec3 c=fc(v);vec4 n=textureLod(sampler2DArray(a,s),c,0);vec3 g=textureLod(sampler2DArray(b,s),c,0).rgb;vec3 x=n.rgb*p.s.x+g*n.a*p.s.y;float l=max(x.r,max(x.g,x.b));x*=(1-exp(-l*1.3))/max(l,1e-5);x=mix(vec3(.01),x,smoothstep(-.12,.015,v.z));o=vec4(max(x+(h(gl_FragCoord.xy)-.5)/255.*sqrt(max(x,.002)),0),1);}
