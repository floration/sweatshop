// hdr.h - is the monitor under this window in HDR mode, how bright is white on it, and how bright can it get. Only Windows' own DLLs.
#pragma once
#if __has_include(<dxgi1_6.h>)
#include <dxgi1_6.h>
#define HAVE_DXGI6
#endif
struct HdrInfo { bool on = false; float white = 200, peak = 600; };          // in nits
static HdrInfo hdrOf(HWND hwnd) {
    HdrInfo r; HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
#ifdef HAVE_DXGI6
    typedef HRESULT(WINAPI * Make)(REFIID, void**); HMODULE lib = LoadLibraryA("dxgi.dll"); Make make = lib ? (Make)(void*)GetProcAddress(lib, "CreateDXGIFactory1") : nullptr; IDXGIFactory1* fac = nullptr;
    if (!make || FAILED(make(__uuidof(IDXGIFactory1), (void**)&fac))) return r;
    IDXGIAdapter1* ad = nullptr; for (UINT a = 0; !r.on && fac->EnumAdapters1(a, &ad) == S_OK; a++) { IDXGIOutput* out = nullptr;
        for (UINT i = 0; ad->EnumOutputs(i, &out) == S_OK; i++) { IDXGIOutput6* o6 = nullptr; if (SUCCEEDED(out->QueryInterface(__uuidof(IDXGIOutput6), (void**)&o6))) { DXGI_OUTPUT_DESC1 d; if (SUCCEEDED(o6->GetDesc1(&d)) && d.Monitor == mon && d.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020) { r.on = true; if (d.MaxLuminance > 100) r.peak = d.MaxLuminance; } o6->Release(); } out->Release(); }
        ad->Release(); }
    fac->Release(); if (!r.on) return r;
    // Windows has a slider for how bright ordinary white is on an HDR monitor
    MONITORINFOEXW mi; mi.cbSize = sizeof mi; UINT32 np = 0, nm = 0; if (!GetMonitorInfoW(mon, &mi) || GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &np, &nm)) return r;
    std::vector<DISPLAYCONFIG_PATH_INFO> p(np); std::vector<DISPLAYCONFIG_MODE_INFO> m(nm); if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &np, p.data(), &nm, m.data(), nullptr)) return r;
    for (UINT32 i = 0; i < np; i++) { DISPLAYCONFIG_SOURCE_DEVICE_NAME s = {}; s.header = { DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME, sizeof s, p[i].sourceInfo.adapterId, p[i].sourceInfo.id }; if (DisplayConfigGetDeviceInfo(&s.header) || wcscmp(s.viewGdiDeviceName, mi.szDevice)) continue;
        DISPLAYCONFIG_SDR_WHITE_LEVEL w = {}; w.header = { DISPLAYCONFIG_DEVICE_INFO_GET_SDR_WHITE_LEVEL, sizeof w, p[i].targetInfo.adapterId, p[i].targetInfo.id }; if (!DisplayConfigGetDeviceInfo(&w.header) && w.SDRWhiteLevel >= 1000) r.white = w.SDRWhiteLevel * .08f; }
#endif
    r.peak = std::max(r.peak, r.white * 1.5f); return r;
}
