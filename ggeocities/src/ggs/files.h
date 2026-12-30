// files.h - files and folders, and pictures through the reader Windows brings along (WIC).
#pragma once
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <wincodec.h>
#include "base.h"

static std::string g_dir; // where the exe is, with a \ behind it
static std::wstring wide(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), 0, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}
static std::string utf8(const std::wstring& w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), 0, 0, 0, 0);
    std::string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, 0, 0);
    return s;
}
static bool readFile(const std::string& p, std::string& o) {
    FILE* f = _wfopen(wide(p).c_str(), L"rb");
    if (!f) return false;
    o.clear();
    char b[65536];
    for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) o.append(b, n);
    fclose(f);
    return true;
}
static bool writeFile(const std::string& p, const void* d, size_t n) {
    FILE* f = _wfopen(wide(p).c_str(), L"wb");
    if (!f) return false;
    bool ok = fwrite(d, 1, n, f) == n;
    return fclose(f) == 0 && ok;
}
static bool writeFile(const std::string& p, const std::string& s) { return writeFile(p, s.data(), s.size()); }
static bool there(const std::string& p) { return GetFileAttributesW(wide(p).c_str()) != INVALID_FILE_ATTRIBUTES; }
static void folder(const std::string& p) { CreateDirectoryW(wide(p).c_str(), 0); }
struct Found {
    std::string name;
    u64 when;
};
static std::vector<Found> list(const std::string& dir, const std::string& ending) {
    std::vector<Found> o;
    WIN32_FIND_DATAW d;
    HANDLE h = FindFirstFileW(wide(dir + "\\*" + ending).c_str(), &d);
    if (h == INVALID_HANDLE_VALUE) return o;
    do
        if (!(d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) o.push_back({ utf8(d.cFileName), (u64)d.ftLastWriteTime.dwHighDateTime << 32 | d.ftLastWriteTime.dwLowDateTime });
    while (FindNextFileW(h, &d));
    FindClose(h);
    return o;
}
static std::string fileName(const std::string& s) { // something Windows accepts as a name
    std::string o;
    for (char c : s) o += isalnum((u8)c) || c == '-' || c == '_' || c == ' ' ? c : '_';
    o = trim(o);
    return o.empty() ? "untitled" : o;
}
static std::string identName(const std::string& s) { // something C++ accepts as a name
    std::string o;
    for (char c : lower(s)) {
        if (isalnum((u8)c)) o += c;
        else if (!o.empty() && o.back() != '_') o += '_';
    }
    while (!o.empty() && o.back() == '_') o.pop_back();
    if (o.empty() || isdigit((u8)o[0])) o = "fx_" + o;
    return o;
}
static IWICImagingFactory* wic() {
    static IWICImagingFactory* f = 0;
    if (!f) {
        CoInitializeEx(0, COINIT_MULTITHREADED);
        CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f));
    }
    return f;
}
template <class T> static void letGo(T*& p) {
    if (p) p->Release();
    p = 0;
}
static bool loadPicture(const std::string& path, int& w, int& h, std::vector<u8>& rgba) { // colors times alpha
    IWICImagingFactory* f = wic();
    IWICBitmapDecoder* d = 0;
    IWICBitmapFrameDecode* fr = 0;
    IWICFormatConverter* c = 0;
    IWICBitmapScaler* s = 0;
    bool ok = false;
    if (f && SUCCEEDED(f->CreateDecoderFromFilename(wide(path).c_str(), 0, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)) && SUCCEEDED(d->GetFrame(0, &fr)) && SUCCEEDED(f->CreateFormatConverter(&c))) {
        UINT W = 0, H = 0;
        fr->GetSize(&W, &H);
        IWICBitmapSource* src = fr;
        if (tmax(W, H) > 4096 && SUCCEEDED(f->CreateBitmapScaler(&s))) {
            float k = 4096.0f / tmax(W, H);
            W = tmax(1, (int)(W * k));
            H = tmax(1, (int)(H * k));
            if (SUCCEEDED(s->Initialize(fr, W, H, WICBitmapInterpolationModeFant))) src = s;
        }
        if (W && H && SUCCEEDED(c->Initialize(src, GUID_WICPixelFormat32bppPRGBA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom))) {
            w = W;
            h = H;
            rgba.resize((size_t)W * H * 4);
            ok = SUCCEEDED(c->CopyPixels(0, W * 4, (UINT)rgba.size(), rgba.data()));
        }
    }
    letGo(s);
    letGo(c);
    letGo(fr);
    letGo(d);
    return ok;
}
static bool savePng(const std::string& path, int w, int h, const u8* rgba, bool alpha) { // colors not times alpha
    std::vector<u8> bgra((size_t)w * h * (alpha ? 4 : 3));
    int n = alpha ? 4 : 3;
    for (size_t i = 0; i < (size_t)w * h; i++) {
        bgra[i * n] = rgba[i * 4 + 2];
        bgra[i * n + 1] = rgba[i * 4 + 1];
        bgra[i * n + 2] = rgba[i * 4];
        if (alpha) bgra[i * n + 3] = rgba[i * 4 + 3];
    }
    IWICImagingFactory* f = wic();
    IWICStream* st = 0;
    IWICBitmapEncoder* e = 0;
    IWICBitmapFrameEncode* fr = 0;
    WICPixelFormatGUID pf = alpha ? GUID_WICPixelFormat32bppBGRA : GUID_WICPixelFormat24bppBGR;
    bool ok = f && SUCCEEDED(f->CreateStream(&st)) && SUCCEEDED(st->InitializeFromFilename(wide(path).c_str(), GENERIC_WRITE)) && SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatPng, 0, &e)) &&
              SUCCEEDED(e->Initialize(st, WICBitmapEncoderNoCache)) && SUCCEEDED(e->CreateNewFrame(&fr, 0)) && SUCCEEDED(fr->Initialize(0)) && SUCCEEDED(fr->SetSize(w, h)) && SUCCEEDED(fr->SetPixelFormat(&pf)) &&
              SUCCEEDED(fr->WritePixels(h, w * n, (UINT)bgra.size(), bgra.data())) && SUCCEEDED(fr->Commit()) && SUCCEEDED(e->Commit());
    letGo(fr);
    letGo(e);
    letGo(st);
    return ok;
}
