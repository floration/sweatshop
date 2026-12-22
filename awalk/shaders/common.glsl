// common.glsl - the frame uniforms, the sky, fog, shadows and lights. Positions are camera-relative once out of the vertex shader.
layout(set = 0, binding = 0) uniform U {
    mat4 vp; mat4 sh[2];
    vec4 cam;      // xyz, time
    vec4 camR;     // w tan half fov x
    vec4 camU;     // w tan half fov y
    vec4 camF;
    vec4 sun;      // towards the light, w ambient
    vec4 sunCol;   // w shadow strength
    vec4 skyTop;   // w night
    vec4 horizon;  // w fog density
    vec4 ground;   // w camera is in a tunnel
    vec4 misc;     // region, clouds, wet, light count
    vec4 misc2;    // studio, snow, rain, -
    vec4 hlp;      // headlights: pos, w on
    vec4 hld;
    vec4 hlc;
    vec4 lp[24]; vec4 lc[24];
} u;
layout(set = 0, binding = 1) uniform sampler2DShadow shTex;
layout(set = 0, binding = 2) uniform sampler2D noiseTex;   // r smooth fbm, g grain, b cells, a fbm 2
layout(set = 0, binding = 3) uniform sampler2DArray cardTex;   // whole plants, cut out (bake.frag)
layout(set = 0, binding = 4) uniform sampler2DArray matTex;    // seamless surfaces, colour and height (bake.frag)
// the ones marked * are painted around mid grey and get their colour from whatever they are on
const float M_ASPH = 0.0, M_WEAR = 1.0, M_FLAG = 2.0, M_GRASS = 3.0, M_DRY = 4.0, M_SAND = 5.0, M_DIRT = 6.0, M_ROCK = 7.0, M_STRATA = 8.0, M_SNOW = 9.0, M_BARK = 10.0, M_PLANK = 11.0, M_SHINGLE = 12.0, M_CONC = 13.0, M_BRICK = 14.0, M_FIELD = 15.0, M_ASH = 16.0, M_LITTER = 17.0, M_FRONT = 18.0, M_STEEL = 22.0, M_CLOUD = 23.0;   // *: asph wear dirt rock strata bark plank shingle conc brick field ash steel

const float PI = 3.14159265;
float sat(float x) { return clamp(x, 0.0, 1.0); }

vec3 skyBase(vec3 d) {
    float h = max(d.y, 0.0);
    vec3 c = mix(u.horizon.rgb, u.skyTop.rgb, 1.0 - exp(-h * 3.4));
    float s = max(dot(d, u.sun.xyz), 0.0);
    c += u.sunCol.rgb * (pow(s, 6.0) * 0.035 + pow(s, 48.0) * 0.10) * (1.0 - 0.6 * u.misc.y);
    if (d.y < 0.0) c = mix(c, u.ground.rgb, smoothstep(0.0, -0.22, d.y));
    return c;
}

// the showroom: black room, long soft lamps overhead, a warm glow at the horizon
vec3 studio(vec3 d) {
    vec3 c = mix(vec3(0.075, 0.080, 0.095), vec3(0.20, 0.215, 0.26), exp(-abs(d.y) * 4.0));
    if (d.y > 0.02) {
        vec2 p = d.xz / d.y;
        float a = smoothstep(0.42, 0.34, abs(p.x - 0.9)) * smoothstep(3.2, 2.8, abs(p.y));
        float b = smoothstep(0.42, 0.34, abs(p.x + 0.9)) * smoothstep(3.2, 2.8, abs(p.y));
        c += vec3(2.7, 2.75, 2.9) * (a + b);
    }
    float az = atan(d.x, -d.z);
    c += vec3(1.5, 0.45, 0.12) * smoothstep(0.10, 0.0, abs(d.y - 0.16)) * smoothstep(0.5, 0.2, abs(abs(az) - 1.9));
    c += vec3(0.12, 0.42, 1.4) * smoothstep(0.10, 0.0, abs(d.y - 0.16)) * smoothstep(0.35, 0.1, abs(abs(az) - 0.6));
    return c;
}

vec3 fogged(vec3 c, vec3 rel) {
    if (u.misc2.x > 0.5) return c;
    float dist = length(rel); vec3 d = rel / max(dist, 1e-3);
    vec3 f = skyBase(vec3(d.x, max(d.y, 0.0) * 0.5 + 0.01, d.z));
    float hy = u.cam.y + rel.y; float k = u.horizon.w * mix(1.35, 0.7, sat(hy / 160.0));
    return mix(c, f, 1.0 - exp(-pow(dist * k, 1.35)));
}

float shadowAt(vec3 rel, vec3 n) {
    float d = length(rel); if (u.sunCol.w < 0.01) return 1.0;
    int c = 0; vec3 q = (u.sh[0] * vec4(rel + n * 0.05, 1.0)).xyz;
    if (max(abs(q.x), abs(q.y)) > 0.96) { c = 1; q = (u.sh[1] * vec4(rel + n * 0.35, 1.0)).xyz; if (max(abs(q.x), abs(q.y)) > 0.97) return 1.0; }
    vec2 uv = q.xy * 0.5 + 0.5; uv.x = (uv.x + float(c)) * 0.5;
    float s = 0.0; vec2 t = vec2(1.0 / 4096.0, 1.0 / 2048.0) * 1.1; float z = q.z - (c == 0 ? 0.00025 : 0.0009);
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) s += texture(shTex, vec3(uv + vec2(x, y) * t, z));
    s /= 9.0;
    float fade = c == 1 ? smoothstep(0.97, 0.8, max(abs(q.x), abs(q.y))) : 1.0;
    return mix(1.0, s, u.sunCol.w * fade);
}

// point lights and the player's headlights: diffuse in rgb, and a glossy lobe added to spec
vec3 localLights(vec3 rel, vec3 n, vec3 v, float gloss, inout vec3 spec) {
    vec3 sum = vec3(0.0); int c = int(u.misc.w);
    for (int i = 0; i < c; i++) {
        vec3 l = u.lp[i].xyz - rel; float d2 = dot(l, l), r = u.lp[i].w; if (d2 > r * r) continue;
        float d = sqrt(d2); l /= d; float at = 1.0 - d / r; at = at * at / (1.0 + d2 * 0.02);
        sum += u.lc[i].rgb * at * max(dot(n, l) * 0.8 + 0.2, 0.0);
        spec += u.lc[i].rgb * at * pow(max(dot(n, normalize(l + v)), 0.0), gloss) * 2.0;
    }
    if (u.hlp.w > 0.01) {
        vec3 l = u.hlp.xyz - rel; float d = length(l); l /= max(d, 1e-3); float ca = dot(-l, u.hld.xyz);
        float cone = smoothstep(0.80, 0.985, ca); float at = cone * u.hlp.w * 60.0 / (30.0 + d * 1.2 + d * d * 0.018);
        sum += u.hlc.rgb * at * max(dot(n, l) * 0.75 + 0.25, 0.0);
        spec += u.hlc.rgb * at * pow(max(dot(n, normalize(l + v)), 0.0), gloss) * 0.6;
    }
    return sum;
}
vec3 hemi(vec3 n) { return mix(u.ground.rgb * 0.75 + u.horizon.rgb * 0.12, mix(u.horizon.rgb, u.skyTop.rgb, 0.55), n.y * 0.5 + 0.5) * u.sun.w; }
