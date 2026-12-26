// clock.h - the time in DoorWays 97. It runs with the clock of the real computer, but can be set to something else, and only in here:
// the real clock is never touched. Everything that wants to know the time asks osTime().
#pragma once
static std::atomic<int> g_clockShift{ 0 };                 // seconds this clock is ahead of the real one, 0..86399. In doorways97.sav
static int g_clockFixed = -1;                              // the self test stops the real clock at this second of the day

static void osTime(SYSTEMTIME* s) {
    GetLocalTime(s);
    const int real = g_clockFixed >= 0 ? g_clockFixed : s->wHour * 3600 + s->wMinute * 60 + s->wSecond, now = (real + g_clockShift) % 86400;
    s->wHour = (WORD)(now / 3600); s->wMinute = (WORD)(now / 60 % 60); s->wSecond = (WORD)(now % 60);
}
static int osSeconds() { SYSTEMTIME s; osTime(&s); return s.wHour * 3600 + s.wMinute * 60 + s.wSecond; }
static int dayWrap(int s) { return (s % 86400 + 86400) % 86400; }
static void osSetTime(int second) { g_clockShift = dayWrap(g_clockShift + second - osSeconds()); }

// The screen savers come from ../ggeocities and ask Windows. Their clocks show the time of this computer, too
#define GetLocalTime osTime
