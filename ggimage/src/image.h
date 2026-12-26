// Reading image files (through Windows' own decoders) and listing the ones in a folder.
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
#include <windows.h>
#include <wincodec.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <future>
#include <map>
#include <memory>
#include <new>
#include <set>
#include <string>
#include <thread>
#include <vector>

template <class T> struct Com {
    T* p = nullptr;
    Com() {}
    Com(const Com&) = delete;
    Com& operator=(const Com&) = delete;
    ~Com() { if (p) p->Release(); }
    T* operator->() const { return p; }
    T** put() { if (p) { p->Release(); p = nullptr; } return &p; }
    explicit operator bool() const { return p != nullptr; }
};

struct Image {
    int w = 0, h = 0;
    bool opaque = true;
    std::unique_ptr<uint32_t[]> px;  // BGRA, premultiplied
    const uint32_t* row(int y) const { return px.get() + (size_t)y * w; }
};
typedef std::shared_ptr<Image> ImagePtr;

inline HRESULT makeFactory(Com<IWICImagingFactory>& f) {
    return CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(f.put()));
}

// EXIF orientation 1..8: how a camera held sideways says which way is up
inline int orientationOf(IWICBitmapFrameDecode* frame) {
    Com<IWICMetadataQueryReader> q;
    if (FAILED(frame->GetMetadataQueryReader(q.put()))) return 1;
    int result = 1;
    for (const wchar_t* path : {L"/app1/ifd/{ushort=274}", L"/ifd/{ushort=274}"}) {
        PROPVARIANT v;
        PropVariantInit(&v);
        if (SUCCEEDED(q->GetMetadataByName(path, &v)) && v.vt == VT_UI2 && v.uiVal >= 1 && v.uiVal <= 8) result = v.uiVal;
        PropVariantClear(&v);
        if (result != 1) break;
    }
    return result;
}

inline void orient(Image& im, int o) {
    if (o <= 1) return;
    bool swap = o >= 5;
    int w = im.w, h = im.h, W = swap ? h : w, H = swap ? w : h;
    std::unique_ptr<uint32_t[]> out(new uint32_t[(size_t)W * H]);
    for (int y = 0; y < H; y++) {
        uint32_t* d = out.get() + (size_t)y * W;
        for (int x = 0; x < W; x++) {
            int sx = x, sy = y;
            switch (o) {
            case 2: sx = w - 1 - x; break;
            case 3: sx = w - 1 - x; sy = h - 1 - y; break;
            case 4: sy = h - 1 - y; break;
            case 5: sx = y; sy = x; break;
            case 6: sx = y; sy = h - 1 - x; break;
            case 7: sx = w - 1 - y; sy = h - 1 - x; break;
            case 8: sx = w - 1 - y; sy = x; break;
            }
            d[x] = im.px[(size_t)sy * w + sx];
        }
    }
    im.px = std::move(out);
    im.w = W;
    im.h = H;
}

// null when the file can't be read as an image
inline ImagePtr loadImage(const std::wstring& path) {
    Com<IWICImagingFactory> factory;
    if (FAILED(makeFactory(factory))) return nullptr;
    Com<IWICBitmapDecoder> dec;
    if (FAILED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, dec.put()))) return nullptr;

    // icons hold several sizes: take the biggest. Everything else: the first frame
    UINT frames = 1, best = 0;
    GUID kind = {};
    dec->GetContainerFormat(&kind);
    if (IsEqualGUID(kind, GUID_ContainerFormatIco) && SUCCEEDED(dec->GetFrameCount(&frames))) {
        UINT bestW = 0;
        for (UINT i = 0; i < frames; i++) {
            Com<IWICBitmapFrameDecode> f;
            UINT w = 0, h = 0;
            if (SUCCEEDED(dec->GetFrame(i, f.put())) && SUCCEEDED(f->GetSize(&w, &h)) && w >= bestW) { bestW = w; best = i; }
        }
    }
    Com<IWICBitmapFrameDecode> frame;
    if (FAILED(dec->GetFrame(best, frame.put()))) return nullptr;
    Com<IWICBitmapSource> src;
    if (FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA, frame.p, src.put()))) return nullptr;
    UINT w = 0, h = 0;
    if (FAILED(src->GetSize(&w, &h)) || !w || !h || w > 400000 || h > 400000) return nullptr;

    try {
        ImagePtr im = std::make_shared<Image>();
        im->w = (int)w;
        im->h = (int)h;
        im->px.reset(new uint32_t[(size_t)w * h]);
        UINT chunk = (UINT)std::max<size_t>(1, ((size_t)1 << 30) / ((size_t)w * 4));
        for (UINT y = 0; y < h; y += chunk) {
            UINT n = std::min(chunk, h - y);
            WICRect r = {0, (INT)y, (INT)w, (INT)n};
            if (FAILED(src->CopyPixels(&r, w * 4, w * 4 * n, (BYTE*)(im->px.get() + (size_t)y * w)))) return nullptr;
        }
        uint32_t a = 0xff000000;
        for (size_t i = 0, n = (size_t)w * h; i < n; i++) a &= im->px[i];
        im->opaque = a == 0xff000000;
        orient(*im, orientationOf(frame.p));
        return im;
    } catch (const std::bad_alloc&) {
        return nullptr;
    }
}

// Every extension this PC has a decoder for, so formats added from the Store (HEIC, AVIF...) work too
inline std::set<std::wstring> imageExtensions() {
    std::set<std::wstring> out;
    Com<IWICImagingFactory> factory;
    Com<IEnumUnknown> list;
    if (FAILED(makeFactory(factory)) || FAILED(factory->CreateComponentEnumerator(WICDecoder, WICComponentEnumerateDefault, list.put()))) return out;
    for (;;) {
        Com<IUnknown> u;
        Com<IWICBitmapCodecInfo> info;
        ULONG got = 0;
        if (list->Next(1, u.put(), &got) != S_OK || !got) break;
        if (FAILED(u->QueryInterface(IID_PPV_ARGS(info.put())))) continue;
        UINT n = 0;
        if (FAILED(info->GetFileExtensions(0, nullptr, &n)) || !n) continue;
        std::vector<wchar_t> buf(n + 1);
        if (FAILED(info->GetFileExtensions(n, buf.data(), &n))) continue;
        std::wstring one;
        for (wchar_t c : buf) {
            if (c == L',' || !c) {
                if (!one.empty()) out.insert(one);
                one.clear();
                if (!c) break;
            } else if (c != L' ') one += (wchar_t)towlower(c);
        }
    }
    return out;
}

// In the order Explorer shows them: 2.png before 10.png
inline std::vector<std::wstring> listImages(const std::wstring& folder) {
    std::set<std::wstring> ext = imageExtensions();
    std::vector<std::wstring> names;
    std::wstring base = folder;
    if (!base.empty() && base.back() != L'\\') base += L'\\';
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((base + L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return names;
    do {
        if (fd.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN)) continue;
        std::wstring e = PathFindExtensionW(fd.cFileName);
        for (wchar_t& c : e) c = (wchar_t)towlower(c);
        if (ext.count(e)) names.push_back(fd.cFileName);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(names.begin(), names.end(), [](const std::wstring& a, const std::wstring& b) { return StrCmpLogicalW(a.c_str(), b.c_str()) < 0; });
    for (std::wstring& n : names) n = base + n;
    return names;
}

// Loads the neighbors of the current image in the background, so a click shows them at once
struct Loader {
    std::vector<std::wstring> files;
    std::map<int, std::shared_future<ImagePtr>> cache;

    void start(int i) {
        if (cache.count(i)) return;
        std::packaged_task<ImagePtr()> task([path = files[i]] {
            HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
            ImagePtr im = loadImage(path);
            if (SUCCEEDED(hr)) CoUninitialize();
            return im;
        });
        cache[i] = task.get_future().share();
        std::thread(std::move(task)).detach();
    }
    ImagePtr get(int i) {
        start(i);
        return cache[i].get();
    }
    void settle(int i, const Image& current) {
        int n = (int)files.size(), next = (i + 1) % n, prev = (i + n - 1) % n;
        for (auto it = cache.begin(); it != cache.end();)
            if (it->first != i && it->first != next && it->first != prev) it = cache.erase(it); else ++it;
        if ((int64_t)current.w * current.h > 100000000) return;  // giant images: don't hold three of them
        start(next);
        start(prev);
    }
};
