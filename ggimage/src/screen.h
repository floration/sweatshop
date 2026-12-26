// What the viewer and the two window systems tell each other. All numbers are real pixels of the screen.
#pragma once
#include "resample.h"

struct Point { int x = 0, y = 0; };
struct Size { int w = 0, h = 0; };
struct Rect {
    int l = 0, t = 0, r = 0, b = 0;
    int w() const { return r - l; }
    int h() const { return b - t; }
};
enum Button { LeftButton, MiddleButton, RightButton };

struct WindowEvents {
    virtual ~WindowEvents() {}
    virtual void paint(const Target& t) = 0;            // everything may have to be drawn again
    virtual void resized() = 0;                         // to client()
    virtual void moved(bool sizeToo) = 0;               // somebody moved it or dragged an edge
    virtual void refit() = 0;                           // free again after being maximized, or its frame is known only now
    virtual void press(Button b, Point p) = 0;          // p: from the corner of the picture area
    virtual void release(Button b, Point p) = 0;
    virtual void drag(Point p) = 0;
    virtual void wheel(int notches) = 0;
    virtual void cancel() = 0;                          // somebody else took the mouse
};
