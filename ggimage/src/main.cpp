#include "app.h"

// folder: already known, otherwise the dialog asks
static int run(std::string folder) {
    App& app = *new App;    // never taken apart, images may still be loading at the end
    for (bool given = !folder.empty();; given = false) {
        if (!given) folder = pickFolder();
        if (folder.empty()) return 0;
        std::string problem = app.open(folder);
        if (problem.empty()) break;
        say(problem.c_str());
        if (given) return 1;
    }
    app.win.show();
    app.win.run();
    return 0;
}

#ifdef _WIN32
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);  // or Windows would blow images up
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE))) return 1;
    ExitProcess(run(""));
}
#else
int main(int argc, char** argv) {
    fflush(stdout);
    _exit(run(argc > 1 ? argv[1] : ""));
}
#endif
