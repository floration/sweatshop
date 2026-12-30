// sculpt.h - all the painting side (../main.cpp) knows of the sculpting mode. The mode lives in a child window that covers the
// canvas while it is on, and has its own graphics device, so neither side can disturb what the other one was doing.
#pragma once
#include <windows.h>
#include <string>
#include <vector>

namespace sculpt {
    // Covers the window. The first time everything is made, which takes a moment. False, and why, when this computer cannot do it.
    // keep: called when the program has to end because of an error in here, so that the painting can be put aside.
    bool open(HWND parent, HINSTANCE hi, float uiSize, bool test, void (*keep)(), std::string& why);
    void hide();                          // back to the canvas. The piece stays as it is
    void fit();                           // the window has another size
    void focus();                         // keys go to the sculpting mode
    bool frame();                         // one turn of the main loop. False when the program should end
    bool wantsPaint();                    // the Paint button or F2 was pressed since the last time
    float uiSize();                       // size of the interface, which both modes share
    bool canLeave();                      // asks about changes that are not saved
    void quit();                          // stops whatever runs, the program is ending
    void openFile(const char* path);      // a .ggsculpt file, opened on the next turn
    std::string takePainting();           // a painting that was dropped on the piece
    bool started(); bool changed(); int complaints(); HWND window(); bool picture(const char* path); double volume(); // for the tests
    int test(HINSTANCE hi, const char* words); // the self-test of the mode itself (test.h). How many checks failed
}
// ---- for AI programs (../aitool.h). None of it may be called before the mode was open once.
struct AiTool; struct Js;
namespace sculpt {
    void takeHands();                     // fills in drive::hands[1], all but the turn
    void turn(float dt, bool show);       // one step while an AI works
    bool handBusy(); void letGo();        // is the user in the middle of something; and let go of whatever is held
    std::string message(double& when);    // the last thing the program said, and when
    const AiTool* tools(int& n); Js state(); Js names(); std::vector<std::string> examples(); // tools, names and examples also work before the mode was open
    std::string doing(float& part);       // what a long job is at, and how much of that is done
    std::vector<unsigned char> look(bool without, int rounds, int& w, int& h); // the picture on the screen, with or without the panels. RGB
}
