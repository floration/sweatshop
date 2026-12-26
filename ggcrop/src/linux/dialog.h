// The dialog that asks for files: the desktop's own, through zenity (GNOME and most others) or kdialog (KDE).
#pragma once
#include "process.h"

inline std::vector<std::wstring> askForVideos(HWND owner, std::wstring& err) {
    std::string zenity = findProgram("zenity"), kdialog = findProgram("kdialog");
    const char* desktop = getenv("XDG_CURRENT_DESKTOP");
    bool kde = !kdialog.empty() && (zenity.empty() || (desktop && strstr(desktop, "KDE")));
    std::vector<std::wstring> paths;
    if (zenity.empty() && kdialog.empty()) { err = L"Picking files needs zenity or kdialog. Dropping them here always works."; return paths; }
    std::vector<std::string> args = { zenity, "--file-selection", "--multiple", "--separator=\n", "--title=Open videos", "--file-filter=Video | *.mp4 *.mov *.m4v *.mkv *.webm *.MP4 *.MOV *.M4V *.MKV *.WEBM", "--file-filter=All files | *" };
    if (kde) args = { kdialog, "--title", "Open videos", "--multiple", "--separate-output", "--getopenfilename", ".", "Video (*.mp4 *.mov *.m4v *.mkv *.webm);;All files (*)" };
    Process p;
    if (!p.start(args, Process::OutPipe)) return paths;
    p.dontWait();

    // the window goes on drawing, but takes no clicks until the dialog is closed
    std::string list;
    owner->input = false;
    for (bool open = true; open && !owner->quit;) {
        MSG m;
        while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
        pollfd f = { p.out, POLLIN, 0 };
        poll(&f, 1, 10);
        char b[4096];
        ssize_t n = f.revents ? read(p.out, b, sizeof b) : -1;
        if (n > 0) list.append(b, n);
        open = n != 0;
    }
    owner->input = true;
    for (size_t at = 0, end; at < list.size(); at = end + 1) {
        end = std::min(list.find('\n', at), list.size());
        if (list[at] == '/') paths.push_back(widen(list.substr(at, end - at)));
    }
    return paths;
}
