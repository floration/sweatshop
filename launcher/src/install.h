// The one exe is also its own installer: started from anywhere, it puts itself in a folder on the desktop, makes the
// shortcuts, and carries on from there. Everything it keeps is in that folder too.
#pragma once
#include "base.h"

static WStr userDir(int id) { wchar_t b[MAX_PATH] = L""; return SHGetFolderPathW(0, id | CSIDL_FLAG_CREATE, 0, 0, b) == S_OK ? WStr(b) : L""; }
static bool installedIn(const WStr& d) { return exists(d + L"\\settings.txt") && exists(d + L"\\Sweatshop.exe"); }
static bool shortcut(const WStr& at, const WStr& exe) {
  IShellLinkW* l = 0; IPersistFile* f = 0; if (at.empty() || CoCreateInstance(CLSID_ShellLink, 0, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&l) != S_OK) return false;
  l->SetPath(exe.c_str()); l->SetWorkingDirectory(dirOf(exe).c_str()); l->SetIconLocation(exe.c_str(), 0); l->SetDescription(L"Gets, updates and runs all the games");
  bool ok = l->QueryInterface(IID_IPersistFile, (void**)&f) == S_OK && f->Save(at.c_str(), TRUE) == S_OK; if (f) f->Release(); l->Release(); return ok;
}
// True when a copy in the desktop folder has taken over and this one should end.
static bool install() {
  if (GetEnvironmentVariableW(L"SWEATSHOP_HOME", 0, 0)) return false;
  WStr me = exePath(), here = dirOf(me); if (installedIn(here)) { g_home = here; return false; }
  WStr desk = userDir(CSIDL_DESKTOPDIRECTORY); if (desk.empty()) return false;
  WStr to = desk + L"\\Sweatshop"; if (exists(to) && !exists(to + L"\\Sweatshop.exe")) to = desk + L"\\Sweatshop Launcher";      // that name belongs to something else, a clone of the repo for one
  WStr exe = to + L"\\Sweatshop.exe"; Str d, old; if (!readFile(me, d)) return false; makeDirs(to);
  if (!(readFile(exe, old) && old == d) && !writeFile(exe, d)) {      // a running one can't be written over, but it can be renamed
    MoveFileExW(exe.c_str(), (exe + L".old").c_str(), MOVEFILE_REPLACE_EXISTING); if (!writeFile(exe, d)) return false; }
  if (!exists(to + L"\\settings.txt")) {      // first time: bring along what earlier versions kept in AppData
    WStr was = userDir(CSIDL_LOCAL_APPDATA) + L"\\Sweatshop"; for (const wchar_t* n : {L"\\games", L"\\notes", L"\\cache", L"\\settings.txt"}) if (exists(was + n) && !exists(to + n)) MoveFileExW((was + n).c_str(), (to + n).c_str(), MOVEFILE_COPY_ALLOWED);
    if (!exists(to + L"\\settings.txt") && !writeFile(to + L"\\settings.txt", "")) return false; }
  shortcut(desk + L"\\Sweatshop.lnk", exe); WStr menu = userDir(CSIDL_PROGRAMS); if (!menu.empty()) shortcut(menu + L"\\Sweatshop.lnk", exe);
  AllowSetForegroundWindow(ASFW_ANY); return (INT_PTR)ShellExecuteW(0, L"open", exe.c_str(), 0, to.c_str(), SW_SHOWNORMAL) > 32;
}
