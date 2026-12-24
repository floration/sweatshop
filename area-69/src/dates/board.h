// Made by tools/table.py, change it there: the camera the table was rendered with, and where things are.
#pragma once
static const float EYE[3] = {0.000000f, -10.006279f, 14.093639f}, CAMU[3] = {0.000000f, 0.829038f, 0.559193f}, CAMN[3] = {0.000000f, -0.559193f, 0.829038f}, FOC = 2261.0f;
static const float ROWY[4] = {2.400000f, 0.870000f, -0.870000f, -2.400000f}, CARDH = 1.400000f, STEP = 1.070f, LANE = 4.950f, PILEX = 6.000f, PILEY = -2.600f;      // on the table; a card is 1 wide
static const Box B_BOARD = {24, 150, 316, 372}, B_PHOTO = {46, 172, 118, 118}, B_BELL = {1668, 458, 190, 150}, B_SIGN = {1656, 622, 214, 50}, B_UNDO = {1656, 262, 214, 50}, B_AGAIN = {1656, 320, 214, 50}, B_STUCK = {1656, 378, 214, 50};
static const int NBEAD = 15; static const Box B_BEAD[NBEAD] = {{1650, 122, 42, 42}, {1695, 122, 42, 42}, {1740, 122, 42, 42}, {1785, 122, 42, 42}, {1830, 122, 42, 42}, {1650, 167, 42, 42}, {1695, 167, 42, 42}, {1740, 167, 42, 42}, {1785, 167, 42, 42}, {1830, 167, 42, 42}, {1650, 212, 42, 42}, {1695, 212, 42, 42}, {1740, 212, 42, 42}, {1785, 212, 42, 42}, {1830, 212, 42, 42}};
static const int FACEW = 240, FACEH = 336;
