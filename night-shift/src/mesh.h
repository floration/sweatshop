// mesh.h - one point of a model. ki says what it is made of (see mold.h), me is the number of a window, c.a how solid a flat mark is.
#pragma once
#include "base.h"
struct MV { vec3 p, n; u32 c; u8 ro, me, ki, em; i16 uv[2]; u8 bn[4]; };   // bn[3]: 9 = painted in its own color, 0 = takes the color it is placed with
