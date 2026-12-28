// achieve_list.h - every achievement there is. To add one:
//   1. a line here,
//   2. achieve(ACH_NAME); in the game, where it happens. For something that is counted: achieveCount(ACH_NAME, how many so far);
//   3. build with the word achieve in obj\autotest. That writes steam\achievements.txt and steam\icons\ again, to be typed and
//      dropped into Steamworks. The names here, ACH_..., are the API names there. Never change one that players may already have.
#pragma once

// A(name, game, goal, badge, title, how)
//   game    the icon of the game it belongs to (icons98.h)
//   goal    0: it happens or it does not. Otherwise how many of something are needed
//   badge   a short word on its Steam icon, so that two of the same game can be told apart
#define ACHIEVEMENTS(A) \
    A(ACH_WL_FIRST_THROW, "leaders", 0, "1ST",  "Opening Statement",      "Win a game of World Leaders with your first throw.") \
    A(ACH_WL_THREE_WINS,  "leaders", 3, "x3",   "Third Term",             "Win 3 games of World Leaders in a row.") \
    A(ACH_ROOM_MINUTE,    "room",    0, "1 MIN", "Make Yourself at Home", "Spend 1 minute in the room.") \
    A(ACH_ROOM_HOUR,      "room",    0, "1 H",  "I Live Here Now",        "Spend 1 hour in the room.") \
    A(ACH_APPLE_17,       "apple",   0, "17",   "Slow Food",              "Finish a game of Apple Eater with 17 points.") \
    A(ACH_APPLE_153,      "apple",   0, "153",  "Fast Food",              "Finish a game of Apple Eater with 153 points.") \
    A(ACH_APPLE_49,       "apple",   0, "49",   "No Thank You, I'm Full", "Finish a game of Apple Eater with exactly 49 points.") \
    A(ACH_QL_WEEK,        "quarter", 0, "FRI",  "The Right Man",          "Work until the very end in After-Life.") \
    A(ACH_QL_PERFECT,     "quarter", 0, "100%", "This Has Never Happened", "Do every form of a day in After-Life without a mistake.") \
    A(ACH_QL_NAP,         "quarter", 0, "Zzz",  "Present",                "Sleep through a whole day in After-Life without touching a form.") \
    A(ACH_QL_SUIT,        "quarter", 0, "SUIT", "He Was Thin",            "See the man in the blue suit in After-Life. Clean glasses help.") \
    A(ACH_QL_SMALLPRINT,  "quarter", 0, "ZOOM", "The Small Print",        "Find all 8 things in After-Life that only the glass can show.") \
    A(ACH_HATERIS_ROW,   "hateris", 0, "1 ROW", "This Was Not Supposed to Happen", "Clear a row in Hateris.")

#define ACH_ENUM(id, game, goal, badge, title, how) id,
enum Ach { ACHIEVEMENTS(ACH_ENUM) ACH_COUNT };
#undef ACH_ENUM

struct AchRow { const char *id, *game; int goal; const char *badge, *title, *how; };
#define ACH_ROW(id, game, goal, badge, title, how) { #id, game, goal, badge, title, how },
static const AchRow ACH_ROWS[ACH_COUNT] = { ACHIEVEMENTS(ACH_ROW) };
#undef ACH_ROW

// The number of the game on Steam. 0 until there is one: then nothing asks Steam to restart the game
static const unsigned STEAM_APP_ID = 0;
