// Made by tools/table.py, change it there: the camera the table was rendered with, and where things are.
#pragma once
static const float EYE[3] = {0.000000f, -10.006279f, 14.093639f}, CAMU[3] = {0.000000f, 0.829038f, 0.559193f}, CAMN[3] = {0.000000f, -0.559193f, 0.829038f}, FOC = 2261.0f;
static const float ROWY[4] = {2.400000f, 0.870000f, -0.870000f, -2.400000f}, CARDH = 1.400000f, STEP = 1.070f, LANE = 4.950f, PILEX = 6.350f, PILEY = -2.550f;      // on the table; a card is 1 wide
static const Box B_BOARD = {24, 150, 316, 372}, B_PHOTO = {46, 172, 118, 118}, B_BELL = {1668, 458, 190, 150}, B_SIGN = {1656, 622, 214, 50}, B_UNDO = {1656, 262, 214, 50}, B_AGAIN = {1656, 320, 214, 50}, B_STUCK = {1656, 378, 214, 50};
static const Box B_BEAD[8] = {{1650, 128, 52, 52}, {1708, 128, 52, 52}, {1766, 128, 52, 52}, {1824, 128, 52, 52}, {1650, 186, 52, 52}, {1708, 186, 52, 52}, {1766, 186, 52, 52}, {1824, 186, 52, 52}};
static const int FACEW = 240, FACEH = 336;
