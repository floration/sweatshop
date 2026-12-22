// models.cpp - every model is sculpted here, compiled apart from the rest so the two build side by side.
// The sculpting is thousands of one-time calls into mesh.h. Optimizing the calls themselves took the compiler half a
// minute and gains nothing, so only the kit in mesh.h, which does the real work, is optimized.
#define CURIO_MODELS
#include "mesh.h"
#include "items.h"
#ifdef _MSC_VER
#pragma optimize("", off)
#endif
#include "models.h"
void Models::build() { buildAll(); }
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
