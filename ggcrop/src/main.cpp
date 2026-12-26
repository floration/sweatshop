// ggcrop: open videos, put them in order, set the start and end frame of each, export them as one without re-encoding.
#include "app.h"

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    startWindows();
    static App app;
    if (!app.create(true)) return 1;

    int n = 0;
    LPWSTR* args = CommandLineToArgvW(GetCommandLineW(), &n);
    if (n > 1) app.open(std::vector<std::wstring>(args + 1, args + n));

    MSG m;
    while (GetMessageW(&m, 0, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return 0;
}
