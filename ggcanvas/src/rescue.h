// rescue.h - with no undo and hours of work on the easel, a crash or a power cut should not cost the painting. While there are
// unsaved changes, a copy is kept next to the program and thrown away once the painting is saved or left on purpose. If the program
// ends in any other way the copy is still there at the next start, and is offered.
#pragma once
#include "app.h"

struct Rescue {
    App& a; std::string dir; int slot = -1; HANDLE lock = INVALID_HANDLE_VALUE; bool have = false; double since = 0, idle = 0, cost = 0; int seedAt = -1; double clockAt = 0; Rescue(App& x) : a(x) {}
    std::string file(int k) const { char b[40]; snprintf(b, 40, "\\unsaved_%d.ggcanvas", k); return dir + b; }
    static bool exists(const std::string& p) { return GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
    // Every running copy of the program holds a lock on a number of its own. One with a painting left behind is taken first.
    bool take(int k) { char b[40]; snprintf(b, 40, "\\unsaved_%d.lock", k); lock = CreateFileA((dir + b).c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_HIDDEN | FILE_FLAG_DELETE_ON_CLOSE, 0); if (lock == INVALID_HANDLE_VALUE) return false; slot = k; return true; }
    // True when a painting was left behind
    bool start(const char* d, double now) { dir = d; since = idle = now; CreateDirectoryA(d, 0); for (int k = 0; k < 8; k++) if (exists(file(k)) && take(k)) { have = true; return true; } for (int k = 0; k < 8; k++) if (!exists(file(k)) && take(k)) return false; return false; }
    // When the copy left behind was made
    std::string when() const { WIN32_FILE_ATTRIBUTE_DATA d; FILETIME l; SYSTEMTIME s; char b[80] = "earlier"; if (GetFileAttributesExA(file(slot).c_str(), GetFileExInfoStandard, &d) && FileTimeToLocalFileTime(&d.ftLastWriteTime, &l) && FileTimeToSystemTime(&l, &s)) snprintf(b, 80, "%04d-%02d-%02d, %02d:%02d", s.wYear, s.wMonth, s.wDay, s.wHour, s.wMinute); return b; }
    bool bring() { if (!a.open(file(slot).c_str())) return false; a.modified = true; seedAt = a.seed; clockAt = a.studio; return true; }
    // Not wanted now: it stays in the folder under a name of its own, for File Open. Nothing is ever thrown away unasked.
    std::string aside() { SYSTEMTIME t; GetLocalTime(&t); char b[80]; snprintf(b, 80, "\\left_behind_%04d%02d%02d_%02d%02d%02d.ggcanvas", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond); have = !MoveFileA(file(slot).c_str(), (dir + b).c_str()); return b + 1; }
    bool keep() { if (slot < 0) return false; const double t = nowSec(); const bool m = a.modified, ok = a.save(file(slot).c_str()); a.modified = m; cost = nowSec() - t; if (ok) { have = true; seedAt = a.seed; clockAt = a.studio; } return ok; }
    void drop() { if (have && slot >= 0) DeleteFileA(file(slot).c_str()); have = false; }
    // Every two minutes, or less often when a copy takes long, so that it never costs more than a hundredth of the time. It waits for
    // a pause between strokes, and only happens when something was painted or time has passed. True when a copy was made.
    bool tick(double now) {
        if (slot < 0) return false; if (!a.modified) { drop(); since = now; seedAt = a.seed; clockAt = a.studio; return false; } if (a.st.on || !a.ops.empty() || a.skip > 0) { idle = now; return false; }
        if (now - since < clampv(cost * 100, 120.0, 1200.0) || now - idle < 1.5 || (seedAt == a.seed && fabs(a.studio - clockAt) < 600)) return false; keep(); since = nowSec() > now ? nowSec() : now; return true;
    }
    void done() { drop(); if (lock != INVALID_HANDLE_VALUE) CloseHandle(lock); lock = INVALID_HANDLE_VALUE; slot = -1; }
};
