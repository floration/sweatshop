#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec2 wxz; layout(location=2) in vec3 nrm;
layout(location=0) out vec4 o;
#include "rooms.glsl"
void main() {   // like mesh.frag: every big function is called in one place only
    if ((!open() || max(abs(rel.x), abs(rel.z)) < WORLD*0.5) && mouth(vec3(wxz.x, v.cam.y + rel.y, wxz.y))) discard;
    vec3 n = normalize(nrm); float d = length(rel); const bool th = thermal(), dk = dark();
    int W = int(WORLD);   // every pattern repeats exactly once across the map, whichever size it is
    float big = vnoise(wxz/8.0, W/8, 1), med = vnoise(wxz, W, 2);
    ivec2 t = ivec2(floor(wxz*8.0)) & (W*8 - 1); float tex = mix(hash(ivec3(t, 3)), 0.5, smoothstep(6.0, 30.0, d));
    ivec2 t2 = ivec2(floor(wxz*2.0)) & (W*2 - 1); float tex2 = mix(hash(ivec3(t2, 5)), 0.5, smoothstep(15.0, 60.0, d));
    if (dk) {   // inside: the ground floor of a room made of something (there's no wind in there: the number says which), or poured concrete, damp in patches, so a flash skids across it
        vec3 N = n, c = vec3(0.0), sp; float wet = 0.0, gl = 0.0;
        if (!th) { const bool own = v.air.w < -0.5; built = true; N = n = vec3(0.0, 1.0, 0.0); vec3 wp = own ? vec3(wxz.x, 0.0, wxz.y) : v.cam.xyz + rel; float damp = 0.0;
            if (!own) { damp = smoothstep(0.54, 0.58, vnoise(wxz*0.55, 128, 67)*0.60 + rough(wxz*1.9, 170)*0.40); c = concrete(wp, n)*0.80; }
            c = roomSet(own ? int(0.5 - v.air.w) : 0, wp, N, c, wet); gl = mix(10.0, 46.0, wet); if (!own) { wet = damp; gl = mix(10.0, 90.0, wet); N = normalize(n + vec3(tex2 - 0.5, 0.0, tex - 0.5)*0.05*(1.0 - wet)); c *= 1.0 - 0.45*wet; }
            sp = own ? vec3(0.03 + 0.55*wet*wet) : vec3(0.05 + 0.75*wet); n = own ? N : n; }
        vec3 s_, li = darkLights(rel, N, gl, s_);
        if (th) { float T = 0.12 + 0.06*big + 0.05*med + 0.04*tex2 + 0.10*dot(n, vec3(-0.6,0.35,-0.72)); o = vec4(vec3(mix(T, 0.10, fogAmt(rel,1.0)) + li.r*0.15), 1); return; }
        o = vec4(mix(expose(c*(li*3.0 + daylight(n)*DIM) + s_*sp), vec3(0.0), fogAmt(rel, 1.0)), 1); return;
    }
    if (open()) { med = mix(med, 0.5, smoothstep(60.0, 260.0, d)); big = mix(big, 0.5, smoothstep(500.0, 1500.0, d)); }   // you see far here: what's smaller than a pixel would only flicker
    vec3 li = lamps(rel, n);
    if (th) { float T = 0.12 + 0.06*big + 0.05*med + 0.04*tex2 + 0.10*dot(n, vec3(-0.6,0.35,-0.72)); o = vec4(vec3(mix(T, 0.10, fogAmt(rel,1.0)) + li.r*0.15), 1); return; }
    float grass = smoothstep(0.30, 0.62, big*0.65 + med*0.35 + (n.y-0.9)*0.9);
    vec3 soil = vec3(0.105, 0.098, 0.088), turf = vec3(0.150, 0.158, 0.118);
    if (frost()) { float rock = smoothstep(0.80, 0.70, n.y) * 0.8 + smoothstep(0.62, 0.78, med*0.7 + big*0.3)*0.25; soil = vec3(0.17, 0.17, 0.18); turf = vec3(0.40, 0.42, 0.45); grass = 1.0 - rock; }   // snow, with dark rock showing where it's steep
    vec3 c = mix(soil, turf, grass) * (0.66 + 0.40*tex + 0.20*tex2 + 0.12*med);
    if (city()) { float r = med*0.30 + vnoise(wxz*4.0, W*4, 331)*0.34 + vnoise(wxz*16.0, W*16, 332)*0.22*near_(wxz, 0.06) + 0.11*(1.0 - near_(wxz, 0.06)) + big*0.14;   // streets: trampled, dirty snow, or wet asphalt
        c = frost() ? mix(vec3(0.400, 0.450, 0.478), vec3(0.185, 0.218, 0.237), 0.80*smoothstep(0.47, 0.62, r))*(0.80 + 0.20*tex + 0.12*tex2) : vec3(0.070, 0.073, 0.076)*(0.45 + 0.7*r + 0.35*tex + 0.2*tex2); }
    float wt = frost() ? 0.0 : wetAt(wxz), pud = 0.0, ring = 0.0;
    if (wt > 0.01) {   // rain: darker, and puddles in the flat places that drops keep falling into
        pud = wt*smoothstep(0.60, 0.67, vnoise(wxz*0.5, W/2, 333)*0.55 + med*0.30 + tex2*0.15)*smoothstep(0.960, 0.990, n.y); c *= (1.0 - 0.26*wt)*(1.0 - 0.60*pud);
        vec2 g = wxz*2.0; ivec2 ic = ivec2(floor(g)) & (W*2 - 1); float a = hash(ivec3(ic, 334)), t_ = fract(v.cam.w*1.7 + a*9.0); ring = (1.0 - smoothstep(0.03, 0.09, abs(length(fract(g) - 0.35 - 0.3*a) - t_*0.42)))*(1.0 - t_)*(1.0 - smoothstep(7.0, 14.0, d)); }
    c *= daylight(n)*v.day.rgb; c += c*li*5.0;
    if (wt > 0.01) { float fr = pow(1.0 - max(dot(n, -rel/d), 0.0), 3.0); c += (v.air.rgb*v.day.rgb*0.9 + li*0.25)*(wt*0.13*fr*(0.5 + tex) + pud*(0.10 + 0.55*fr + 0.22*ring)); }   // the light of the sky in it
    o = vec4(mix(c, skyCol(rel/d), fogAmt(rel, 1.0)), 1);
}
