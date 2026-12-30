// levels.h - the plates. A sheet is: middle, first axis, half size, second axis, half size, then what it turns around and how fast.
#pragma once
#include "sim.h"

#define FLAT(y, a, b) { {0,y,0}, {1,0,0}, a, {0,0,1}, b, {0,1,0}, 0 }
#define WALLX(x, a, b) { {x,0,0}, {0,0,1}, a, {0,1,0}, b, {0,1,0}, 0 }
#define WALLZ(z, a, b) { {0,0,z}, {1,0,0}, a, {0,1,0}, b, {0,1,0}, 0 }

static const Level LV[] = {
    { "FLAT THOUGHT", "IT CANNOT SEE\nTHROUGH A SHEET.\n\nEVERY SHEET HAS\nTWO SIDES.",
      1, { FLAT(0, 3.1f, 2.6f) }, 1, { { {0,0,0}, 0.60f, false } },
      3, { { 0, 2.4f, 1.7f }, { 0, -2.4f, 1.6f }, { 0, 0.2f, -2.1f } }, 0, 1, 0, 2.2f, 1.9f, 0.8f, 0.55f, 0.55f },
    { "CROSSED MINDS", "WALK INTO A SHEET\nAND YOU WALK\nUP IT.",
      2, { FLAT(0, 3.1f, 2.4f), WALLX(0, 2.4f, 2.6f) }, 1, { { {0,0,0}, 0.58f, false } },
      4, { { 0, 2.4f, 1.4f }, { 0, -2.4f, -1.4f }, { 1, 1.2f, 2.0f }, { 1, -1.2f, -2.0f } }, 0, 1, 1.4f, 1.6f, 1.8f, 0.8f, 0.60f, 0.42f },
    { "ATTENTION FIELD", "EIGHT ROOMS.\nIT CAN ONLY BE\nIN ONE OF THEM.",
      3, { FLAT(0, 3.0f, 2.6f), WALLX(0, 2.6f, 2.4f), WALLZ(0, 3.0f, 2.4f) }, 1, { { {0,0,0}, 0.54f, false } },
      5, { { 0, 2.3f, 1.7f }, { 0, -2.3f, -1.7f }, { 1, 1.7f, 1.6f }, { 2, -2.2f, 1.5f }, { 2, 2.2f, -1.5f } }, 0, 1, 1.7f, 1.7f, 2.0f, 0.8f, 0.62f, 0.38f },
    { "DOUBLE BLIND", "THE OUTER SHEETS\nHAVE BACKS TOO.",
      4, { FLAT(0, 3.2f, 1.9f), WALLX(-2.1f, 1.7f, 2.0f), WALLX(2.1f, 1.7f, 2.0f), WALLZ(0, 3.2f, 1.5f) }, 1, { { {0,0,0}, 0.68f, false } },
      5, { { 1, 1.0f, 1.4f }, { 2, -1.0f, 1.4f }, { 1, -1.0f, -1.4f }, { 2, 1.0f, -1.4f }, { 0, 0, 1.6f } }, 0, 1, 1.6f, 1.4f, 2.0f, 0.8f, 0.50f, 0.36f },
    { "REVOLVING DOOR", "THE TALL SHEET\nTURNS AND PUSHES\nYOU ALONG.",
      2, { FLAT(0, 2.8f, 2.8f), { {0,0,0}, {1,0,0}, 2.9f, {0,1,0}, 2.4f, {0,1,0}, 0.26f } }, 1, { { {0,0,0}, 0.62f, false } },
      5, { { 0, 2.2f, 2.2f }, { 0, -2.2f, 2.2f }, { 0, -2.2f, -2.2f }, { 1, 2.2f, 1.6f }, { 1, -2.2f, -1.6f } }, 0, 1, 0.8f, 2.2f, 2.0f, 0.8f, 0.60f, 0.45f },
    { "TWO-FACED", "IT HAS NO BACK\nOF THE HEAD.",
      3, { FLAT(0, 2.8f, 2.8f), WALLX(0, 2.8f, 2.4f), WALLZ(0, 2.8f, 2.4f) }, 1, { { {0,0,0}, 0.44f, true } },
      5, { { 0, 2.1f, -1.9f }, { 0, -2.1f, 1.9f }, { 1, -1.9f, 1.6f }, { 2, 1.9f, 1.6f }, { 2, -1.9f, -1.6f } }, 0, 1, 1.8f, 1.8f, 2.1f, 0.7f, 0.62f, 0.40f },
    { "SECOND OPINION", "THEY DO NOT AGREE\nON WHERE YOU ARE.\nBOTH ARE RIGHT.",
      3, { FLAT(0, 3.7f, 1.9f), WALLX(0, 1.9f, 2.0f), WALLZ(0, 3.7f, 1.7f) }, 2, { { {-2.05f,0,0}, 0.42f, false }, { {2.05f,0,0}, 0.42f, false } },
      5, { { 0, 0.5f, 1.5f }, { 0, -0.5f, -1.5f }, { 1, 1.2f, 1.5f }, { 1, -1.2f, -1.5f }, { 2, 3.45f, 1.3f } }, 0, 1, -0.6f, 1.5f, 2.1f, 0.7f, 0.35f, 0.42f },
    { "THE WHOLE DIAGRAM", "NOTHING HERE\nSTANDS STILL.",
      3, { { {0,0,0}, {1,0,0}, 2.8f, {0,0,1}, 2.6f, {0.3f,1,0.2f}, 0.20f }, { {0,0,0}, {0,0,1}, 2.6f, {0,1,0}, 2.5f, {0.3f,1,0.2f}, 0.20f }, { {0,0,0}, {1,0.0f,1}, 2.7f, {0,1,0}, 2.3f, {0.3f,1,0.2f}, 0.20f } }, 1, { { {0,0,0}, 0.68f, false } },
      6, { { 0, 2.3f, 0.8f }, { 0, -2.3f, -0.8f }, { 1, 1.8f, 1.8f }, { 1, -1.8f, -1.8f }, { 2, 2.0f, 1.5f }, { 2, -2.0f, -1.5f } }, 0, 1, 1.0f, 2.0f, 2.0f, 0.7f, 0.60f, 0.42f },
};
static const int NLV = sizeof LV / sizeof *LV;
