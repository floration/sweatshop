// Files, folders, dialogs, and the image decoders that come with Windows for the formats we don't read ourselves.
#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include "../base.h"
#include <windows.h>
#include <wincodec.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include <set>

const char kSlash = '\\';

// ---------------------------------------------------------------- text

// UTF-8 everywhere above this file. Half characters, which Windows allows in names, survive the way there and back
inline std::string narrow(const std::wstring& s) {
    std::string r;
    for (size_t i = 0; i < s.size(); i++) {
        uint32_t c = s[i];
        if (c >= 0xd800 && c < 0xdc00 && i + 1 < s.size() && s[i + 1] >= 0xdc00 && s[i + 1] < 0xe000) c = 0x10000 + ((c - 0xd800) << 10) + (s[++i] - 0xdc00);
        if (c < 0x80) r += (char)c;
        else if (c < 0x800) { r += (char)(0xc0 | c >> 6); r += (char)(0x80 | (c & 63)); }
        else if (c < 0x10000) { r += (char)(0xe0 | c >> 12); r += (char)(0x80 | (c >> 6 & 63)); r += (char)(0x80 | (c & 63)); }
        else { r += (char)(0xf0 | c >> 18); r += (char)(0x80 | (c >> 12 & 63)); r += (char)(0x80 | (c >> 6 & 63)); r += (char)(0x80 | (c & 63)); }
    }
    return r;
}
inline std::wstring widen(const std::string& s) {
    std::wstring r;
    for (size_t i = 0; i < s.size();) {
        uint8_t c = (uint8_t)s[i++];
        int more = c < 0x80 ? 0 : c < 0xe0 ? 1 : c < 0xf0 ? 2 : 3;
        uint32_t v = more ? c & (0x3f >> more) : c;
        while (more-- && i < s.size()) v = v << 6 | ((uint8_t)s[i++] & 63);
        if (v >= 0x10000) { v -= 0x10000; r += (wchar_t)(0xd800 + (v >> 10)); v = 0xdc00 + (v & 0x3ff); }
        r += (wchar_t)v;
    }
    return r;
}
// Windows only takes long paths written like this
inline std::wstring longPath(const std::string& path) {
    std::wstring w = widen(path);
    if (w.size() < 240 || w.compare(0, 4, L"\\\\?\\") == 0) return w;
    if (w.compare(0, 2, L"\\\\") == 0) return L"\\\\?\\UNC" + w.substr(1);
    return w.size() > 1 && w[1] == L':' ? L"\\\\?\\" + w : w;
}

// ---------------------------------------------------------------- files

inline bool readFile(const std::string& path, Buffer& b) {
    HANDLE h = CreateFileW(longPath(path).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size = {};
    bool ok = GetFileSizeEx(h, &size) && size.QuadPart < 1ll << 32 && b.make((size_t)size.QuadPart);
    for (size_t at = 0; ok && at < b.n;) {
        DWORD got = 0;
        ok = ReadFile(h, b.p.get() + at, (DWORD)std::min<size_t>(b.n - at, 1 << 28), &got, nullptr);
        if (ok && !got) b.n = at;       // it got shorter meanwhile
        at += got;
    }
    CloseHandle(h);
    return ok;
}
inline std::vector<std::string> listFiles(const std::string& folder) {
    std::vector<std::string> names;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileExW((longPath(folder) + L"*").c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE) return names;
    do if (!(fd.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN))) names.push_back(narrow(fd.cFileName));
    while (FindNextFileW(h, &fd));
    FindClose(h);
    return names;
}
inline void sortNames(std::vector<std::string>& names) {
    std::vector<std::pair<std::wstring, size_t>> w;
    for (size_t i = 0; i < names.size(); i++) w.push_back({widen(names[i]), i});
    std::sort(w.begin(), w.end(), [](const auto& a, const auto& b) { return StrCmpLogicalW(a.first.c_str(), b.first.c_str()) < 0; });
    std::vector<std::string> r;
    for (auto& p : w) r.push_back(std::move(names[p.second]));
    names = std::move(r);
}

// ---------------------------------------------------------------- Windows' decoders

template <class T> struct Com {
    T* p = nullptr;
    Com() {}
    Com(const Com&) = delete;
    Com& operator=(const Com&) = delete;
    ~Com() { if (p) p->Release(); }
    T* operator->() const { return p; }
    T** put() { if (p) { p->Release(); p = nullptr; } return &p; }
};
inline void startThread() {
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {}
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
}
inline HRESULT makeFactory(Com<IWICImagingFactory>& f) { return CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(f.put())); }

inline int systemOrientation(IWICBitmapFrameDecode* frame, const GUID& kind) {
    // others, HEIC for one, are turned already when they come out
    bool jpg = IsEqualGUID(kind, GUID_ContainerFormatJpeg);
    if (!jpg && !IsEqualGUID(kind, GUID_ContainerFormatTiff)) return 1;
    Com<IWICMetadataQueryReader> q;
    if (FAILED(frame->GetMetadataQueryReader(q.put()))) return 1;
    PROPVARIANT v;
    PropVariantInit(&v);
    int result = SUCCEEDED(q->GetMetadataByName(jpg ? L"/app1/ifd/{ushort=274}" : L"/ifd/{ushort=274}", &v)) && v.vt == VT_UI2 ? v.uiVal : 1;
    PropVariantClear(&v);
    return result;
}

inline ImagePtr systemDecode(Bytes f, const std::string&, const std::string&) {
    Com<IWICImagingFactory> factory;
    Com<IWICStream> stream;
    Com<IWICBitmapDecoder> dec;
    Com<IWICBitmapFrameDecode> frame;
    Com<IWICBitmapSource> src;
    if (f.n >> 32 || FAILED(makeFactory(factory)) || FAILED(factory->CreateStream(stream.put())) || FAILED(stream->InitializeFromMemory((BYTE*)f.p, (DWORD)f.n))) return nullptr;
    if (FAILED(factory->CreateDecoderFromStream(stream.p, nullptr, WICDecodeMetadataCacheOnDemand, dec.put())) || FAILED(dec->GetFrame(0, frame.put()))) return nullptr;
    if (FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA, frame.p, src.put()))) return nullptr;
    UINT w = 0, h = 0;
    if (FAILED(src->GetSize(&w, &h))) return nullptr;
    ImagePtr im = newImage(w, h);
    if (!im) return nullptr;
    UINT chunk = std::max(1u, (1u << 30) / (w * 4));
    for (UINT y = 0; y < h; y += chunk) {
        UINT n = std::min(chunk, h - y);
        WICRect r = {0, (INT)y, (INT)w, (INT)n};
        if (FAILED(src->CopyPixels(&r, w * 4, w * 4 * n, (BYTE*)im->row((int)y)))) return nullptr;
    }
    uint32_t a = 0xff000000;
    for (size_t i = 0, n = (size_t)im->pixels(); i < n; i++) a &= im->px[i];
    im->opaque = a == 0xff000000;
    GUID kind = {};
    dec->GetContainerFormat(&kind);
    orient(*im, systemOrientation(frame.p, kind));
    return im;
}

// Whether this PC has a decoder for it. HEIC, AVIF and others can be added from the Store
inline bool systemExtension(const std::string& e) {
    static const std::set<std::string> all = [] {
        std::set<std::string> out;
        Com<IWICImagingFactory> factory;
        Com<IEnumUnknown> list;
        if (FAILED(makeFactory(factory)) || FAILED(factory->CreateComponentEnumerator(WICDecoder, WICComponentEnumerateDefault, list.put()))) return out;
        for (;;) {
            Com<IUnknown> u;
            Com<IWICBitmapCodecInfo> info;
            ULONG got = 0;
            UINT n = 0;
            if (list->Next(1, u.put(), &got) != S_OK || !got) break;
            if (FAILED(u->QueryInterface(IID_PPV_ARGS(info.put()))) || FAILED(info->GetFileExtensions(0, nullptr, &n)) || !n) continue;
            std::vector<wchar_t> buf(n + 1);
            if (FAILED(info->GetFileExtensions(n, buf.data(), &n))) continue;
            std::string one;
            for (char c : narrow(buf.data()) + ",") {
                if (c == ',') { if (!one.empty()) out.insert(one); one.clear(); }
                else if (c != ' ') one += c >= 'A' && c <= 'Z' ? (char)(c + 32) : c;
            }
        }
        return out;
    }();
    return all.count(e) != 0;
}

// ---------------------------------------------------------------- dialogs

// Empty when cancelled
inline std::string pickFolder() {
    Com<IFileOpenDialog> dlg;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(dlg.put())))) return "";
    DWORD o = 0;
    dlg->GetOptions(&o);
    dlg->SetOptions(o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    dlg->SetTitle(L"Pick a folder with images");
    Com<IShellItem> item;
    PWSTR path = nullptr;
    if (dlg->Show(nullptr) != S_OK || FAILED(dlg->GetResult(item.put())) || FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) return "";
    std::string s = narrow(path);
    CoTaskMemFree(path);
    return s;
}
inline void say(const char* text) { MessageBoxW(nullptr, widen(text).c_str(), L"ggimage", MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND); }
