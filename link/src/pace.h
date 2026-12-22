#pragma once
// Holds the game at 60 frames a second whatever the monitor does: one step, one picture, then wait for the next 60th.
// A monitor slower than that shows fewer pictures, and the game takes two steps for some of them to keep its speed.
struct Pace {
    double next = -1; int calm = 0;   // when the next frame is due, and how many frames ago one was last late by a whole one
    // call when the wait is over; returns how many steps to take before drawing
    int steps(double now) {
        const double F = 1 / 60.; if (next < 0 || now - next > .1) { next = now + F; calm = 0; return 1; }
        double late = now - next; int n = 1; next += F; calm++;
        // a "60 Hz" monitor is often 59.94: it falls a frame behind every 16 seconds. Let that one go, a double step would show
        while (late >= F) { late -= F; next += F; if (calm < 300) n++; calm = 0; }
        return n;
    }
};
static double clockNow() { static LARGE_INTEGER f = {}; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart / (double)f.QuadPart; }
// sleeps most of the way and watches the clock for the last bit, as Sleep can be a millisecond or two late
static void paceWait(const Pace& p) { for (;;) { double left = p.next - clockNow(); if (p.next < 0 || left <= 0) return; if (left > .0025) Sleep(1); else YieldProcessor(); } }
