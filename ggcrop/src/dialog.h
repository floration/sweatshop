// The dialog that asks for files. Linux has its own in linux\dialog.h
#pragma once
#include "base.h"
#include <commdlg.h>
#include <shellapi.h>
#include <windowsx.h>

inline std::vector<std::wstring> askForVideos(HWND owner, std::wstring&) {
    std::vector<wchar_t> names(65536);
    OPENFILENAMEW o = { sizeof o };
    o.hwndOwner = owner;
    o.lpstrFile = names.data();
    o.nMaxFile = (DWORD)names.size();
    o.lpstrFilter = L"Video\0*.mp4;*.mov;*.m4v;*.mkv;*.webm\0All files\0*.*\0";
    o.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR | OFN_ALLOWMULTISELECT | OFN_EXPLORER;
    std::vector<std::wstring> paths;
    if (!GetOpenFileNameW(&o)) return paths;
    // one file: its path. Several: the folder, then the names
    std::wstring folder = names.data();
    for (const wchar_t* n = &names[folder.size() + 1]; *n; n += wcslen(n) + 1) paths.push_back(folder + (folder.back() == L'\\' ? L"" : L"\\") + n);
    if (paths.empty()) paths.push_back(folder);
    return paths;
}
