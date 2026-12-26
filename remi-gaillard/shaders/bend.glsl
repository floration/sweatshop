// the boot bends at the ball of the foot, between Z0 and Z0 + BW. b: how far the toes point up, in radians. The same sums as in src/feet.inc.
// The line YN high keeps its length: under it the sole stretches a little, over it the leather is squeezed into folds
const float BZ = 0.040, BW = 0.060, BY = -0.012;
vec3 bendPos(vec3 p, float b) {
    float s = p.z - BZ; if (abs(b) < 1e-3 || s <= 0.0) return p; float a = b * min(s / BW, 1.0), r = BW / b, h = p.y - BY, e = max(s - BW, 0.0);
    return vec3(p.x, BY + r * (1.0 - cos(a)) + h * cos(a) + e * sin(a), BZ + r * sin(a) - h * sin(a) + e * cos(a));
}
vec3 bendNrm(vec3 n, vec3 p, float b) {
    float s = p.z - BZ; if (abs(b) < 1e-3 || s <= 0.0) return n; float a = b * min(s / BW, 1.0); if (s < BW) n.z /= max(1.0 - (p.y - BY) * b / BW, 0.25);
    return normalize(vec3(n.x, n.y * cos(a) + n.z * sin(a), n.z * cos(a) - n.y * sin(a)));
}
