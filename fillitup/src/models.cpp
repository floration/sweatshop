// models.cpp - the sculpting, compiled apart from the rest and without optimizing the thousands of one-time calls.
#define TRIP_MODELS
#include "mesh.h"
#include "sim.h"
#ifdef _MSC_VER
#pragma optimize("", off)
#endif
#include "models.h"
void Models::build() { buildAll(); }
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
