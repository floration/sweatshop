// helper.h - what the desktop tells its helper. The helper himself is Binny, in binny.h.
#pragma once
#include "games.h"
// what: "start", "online", "offline", "page" (detail = address), "404", "keep", "download", "game", "virus", "mail", "chat", "letter", "end", "poke", "trash" (detail = what was thrown away)
static void helperEvent(const char* what, const str& detail);
static bool helperHit(int x, int y);    // is this spot his? then the windows do not get the mouse
static void helperDraw(double now, bool own);
static void trashDraw(int layer);        // what he has thrown up: 0 lies behind him, 1 flies in front of him. See sick.h
