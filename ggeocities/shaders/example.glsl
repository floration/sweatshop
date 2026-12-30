//# module mine
// Your own nodes. Save this file while ggshaders runs and they are read again. All the rules are in NODES.txt.

float ripple(float d, float n) { return 0.5 + 0.5 * sin(d * n * 6.2831853); } // a helper, not a node

//# node my_rings | My rings | Mine | me
//# about Rings that wander outward. Change me!
//# use picture
//# in mask number 1
//# knob count Rings 1 60 12
//# knob speed Speed -5 5 1
//# color tint Color 1 0.6 0.2
vec4 my_rings(vec3 p, float mask, float count, float speed, vec3 tint) {
    float k = ripple(length(p.xy) - time * speed * 0.1, count) * mask;
    return vec4(tint * k, k);
}
