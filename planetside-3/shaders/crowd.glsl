// the thousands who are not close by: the processor sends them once a tick, the card itself picks who is in the picture and how coarse
const uint CAP = 9216, KINDS = 42, LODS = 4; // as in render.h
struct Man {
    vec4 a, b; // place and turn at the last tick and at this one
    uint pose, tint, misc, spare;
};
struct Shown {
    vec4 p; // w: cosine of the turn
    float s;
    uint tint, misc, spare;
};
