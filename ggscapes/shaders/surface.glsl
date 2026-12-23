// The flat sheet rolled onto a shape. Same maths as Surface::at in src/scape.h: angles survive, only the scale changes.
struct At { vec3 p, x, n, z; float s; };
At surfaceAt(vec2 q) {
    At o = At(vec3(q.x,0,q.y), vec3(1,0,0), vec3(0,1,0), vec3(0,0,1), 1.0);
    if (v.surf.x < 0.0) return o;
    float rho = v.surf.z, side = v.surf.y, a = q.x/rho, ca = cos(a), sa = sin(a), span = rho*2.0*PI;
    if (v.surf.x < 0.5) {
        o.p = vec3(rho*sa, rho*ca*side, q.y - span*0.5);
        o.n = vec3(sa*side, ca, 0);
        o.x = vec3(ca, -sa*side, 0);
    } else if (v.surf.x < 1.5) {
        float ph = 2.0*atan(exp((q.y - span*0.5)/rho)) - PI*0.5;
        if (q.y <= 0.001) ph = -PI*0.5;
        if (q.y >= span - 0.001*rho) ph = PI*0.5;
        float cp = cos(ph), sp = sin(ph);
        o.p = vec3(cp*sa, cp*ca*side, sp)*rho;
        o.n = o.p*(side/rho);
        o.x = vec3(ca, -sa*side, 0);
        o.z = vec3(-sp*sa, -sp*ca*side, cp);
        o.s = max(cp, 0.02);
    } else {
        float r = rho*0.70710678, e = q.y/rho, th = -2.0*atan(sin(e*0.5)*2.41421356, cos(e*0.5)), ct = cos(th), st = sin(th), w = rho + r*ct;
        o.p = vec3(w*sa, r*st, w*ca);
        o.n = vec3(ct*sa, st, ct*ca);
        o.x = vec3(ca, 0, -sa);
        o.z = vec3(st*sa, -ct, st*ca);
        o.s = w/rho;
    }
    return o;
}
vec3 bend(vec3 p, inout vec3 n) {
    if (v.surf.x < 0.0) return p;
    At a = surfaceAt(p.xz);
    n = a.x*n.x + a.n*n.y + a.z*n.z;
    return a.p + a.n*((p.y - v.surf.w)*a.s);
}
