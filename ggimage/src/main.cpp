#include "app.h"

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);  // or Windows would blow images up
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE))) return 1;
    static App app;
    for (;;) {
        std::wstring folder = pickFolder();
        if (folder.empty()) return 0;
        app.loader.files = listImages(folder);
        app.loader.cache.clear();
        if (!app.loader.files.empty()) {
            if (!app.wnd && !app.create()) return 1;
            if (app.show(0, 1, false)) break;
        }
        MessageBoxW(nullptr, L"There are no images in that folder.", L"ggimage", MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND);
    }
    ShowWindow(app.wnd, SW_SHOWNORMAL);
    SetForegroundWindow(app.wnd);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) DispatchMessageW(&m);
    ExitProcess(0);  // don't wait for images still loading
}
