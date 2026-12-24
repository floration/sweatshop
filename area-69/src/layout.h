// Written by tools/skin.py. Where everything is on the chassis, in pixels of the 960 x 540 window.
#pragma once
struct Box { int x, y, w, h; };
static const Box S_MAIN = {24, 40, 276, 64};
static const Box S_CURVE = {24, 190, 276, 40};
static const Box S_BANDS = {24, 310, 276, 15};
static const Box S_LIST = {24, 352, 276, 138};
static const Box S_FOOT = {24, 502, 172, 17};
static const Box S_VIEW = {326, 40, 312, 352};
static const Box S_NAME = {326, 404, 312, 36};
static const Box S_TEXT = {662, 40, 280, 446};
static const Box S_DECK = {358, 447, 248, 82};
enum { B_SCAN, B_CHAT, B_DATE, B_ME, B_SLEEP, B_HELP, B_ALBUM, B_ACT1, B_ACT2, B_MINI, B_FULL, B_CLOSE, B_PASS, B_BEAM, B_LIKE, B_COUNT };
static const Box BTN[B_COUNT] = {{24, 112, 52, 21}, {80, 112, 52, 21}, {136, 112, 52, 21}, {192, 112, 52, 21}, {248, 112, 52, 21}, {202, 500, 46, 21}, {254, 500, 46, 21}, {662, 498, 136, 23}, {806, 498, 136, 23}, {906, 7, 13, 11}, {923, 7, 13, 11}, {940, 7, 13, 11}, {369, 458, 58, 58}, {460, 467, 44, 44}, {537, 458, 58, 58}};
static const Box EQ_SLOT[5] = {{45, 240, 10, 62}, {100, 240, 10, 62}, {155, 240, 10, 62}, {210, 240, 10, 62}, {265, 240, 10, 62}};
static const Box H_VOL = {74, 150, 76, 6};
static const Box H_MUS = {212, 150, 76, 6};
static const Box PART_TV = {20, 550, 26, 13};
static const Box PART_TH = {60, 548, 13, 17};
