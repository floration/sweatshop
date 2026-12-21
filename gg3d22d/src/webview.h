// Minimal WebView2 host without the SDK: declares just the COM interfaces used here (vtable order matters,
// so unused methods are kept as placeholders) and loads the installed runtime's own client DLL.
#pragma once
#include <windows.h>
#include <objbase.h>
#include <shlwapi.h>
#include <functional>
#include <string>

#define WV_SKIP(n) virtual HRESULT STDMETHODCALLTYPE skip##n() = 0;
struct WvSettings : IUnknown {
    WV_SKIP(1) WV_SKIP(2) WV_SKIP(3) WV_SKIP(4) WV_SKIP(5) WV_SKIP(6) WV_SKIP(7)
    virtual HRESULT STDMETHODCALLTYPE put_IsStatusBarEnabled(BOOL) = 0;
    WV_SKIP(8) WV_SKIP(9) WV_SKIP(10)
    virtual HRESULT STDMETHODCALLTYPE put_AreDefaultContextMenusEnabled(BOOL) = 0;
    WV_SKIP(11) WV_SKIP(12) WV_SKIP(13)
    virtual HRESULT STDMETHODCALLTYPE put_IsZoomControlEnabled(BOOL) = 0;
};
struct WvCore : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE get_Settings(WvSettings**) = 0;
    WV_SKIP(1)
    virtual HRESULT STDMETHODCALLTYPE Navigate(LPCWSTR) = 0;
    WV_SKIP(2) WV_SKIP(3) WV_SKIP(4) WV_SKIP(5) WV_SKIP(6) WV_SKIP(7) WV_SKIP(8) WV_SKIP(9) WV_SKIP(10) WV_SKIP(11) WV_SKIP(12)
    WV_SKIP(13) WV_SKIP(14) WV_SKIP(15) WV_SKIP(16) WV_SKIP(17) WV_SKIP(18) WV_SKIP(19) WV_SKIP(20) WV_SKIP(21) WV_SKIP(22)
    WV_SKIP(23) WV_SKIP(24) WV_SKIP(25)
    virtual HRESULT STDMETHODCALLTYPE CapturePreview(int format, IStream*, IUnknown* handler) = 0;
};
struct WvController : IUnknown {
    WV_SKIP(1)
    virtual HRESULT STDMETHODCALLTYPE put_IsVisible(BOOL) = 0;
    WV_SKIP(2)
    virtual HRESULT STDMETHODCALLTYPE put_Bounds(RECT) = 0;
    WV_SKIP(3) WV_SKIP(4) WV_SKIP(5) WV_SKIP(6) WV_SKIP(7)
    virtual HRESULT STDMETHODCALLTYPE MoveFocus(int) = 0;
    WV_SKIP(8) WV_SKIP(9) WV_SKIP(10) WV_SKIP(11) WV_SKIP(12) WV_SKIP(13) WV_SKIP(14) WV_SKIP(15) WV_SKIP(16) WV_SKIP(17)
    virtual HRESULT STDMETHODCALLTYPE NotifyParentWindowPositionChanged() = 0;
    virtual HRESULT STDMETHODCALLTYPE Close() = 0;
    virtual HRESULT STDMETHODCALLTYPE get_CoreWebView2(WvCore**) = 0;
};
struct WvEnvironment : IUnknown { virtual HRESULT STDMETHODCALLTYPE CreateController(HWND, IUnknown* handler) = 0; };
#undef WV_SKIP

static const GUID WV_IID_EnvDone = {0x4E8A3389, 0xC9D8, 0x4BD2, {0xB6, 0xB5, 0x12, 0x4F, 0xEE, 0x6C, 0xC1, 0x4D}};
static const GUID WV_IID_CtlDone = {0x6C4819F3, 0xC9B7, 0x4260, {0x81, 0x27, 0xC9, 0xF5, 0xBD, 0xE7, 0xF6, 0x8C}};
static const GUID WV_IID_CapDone = {0x697E05E9, 0x3D8F, 0x45FA, {0x96, 0xF4, 0x8F, 0xFE, 0x1E, 0xDE, 0xDA, 0xF5}};
static const GUID WV_IID_Options = {0x2FDE08A8, 0x1E9A, 0x4766, {0x8C, 0x05, 0x95, 0xA9, 0xCE, 0xB9, 0xD1, 0xC5}};

// Completion callback: QueryInterface, AddRef, Release, Invoke, laid out by hand.
template <class... A> struct WvCallback {
    struct Obj; struct Vt { HRESULT(STDMETHODCALLTYPE* qi)(Obj*, REFIID, void**); ULONG(STDMETHODCALLTYPE* add)(Obj*); ULONG(STDMETHODCALLTYPE* rel)(Obj*); HRESULT(STDMETHODCALLTYPE* inv)(Obj*, A...); };
    struct Obj { const Vt* vt; LONG refs; GUID iid; std::function<void(A...)> fn; };
    static HRESULT STDMETHODCALLTYPE qi(Obj* o, REFIID r, void** p) { if (r == o->iid || r == __uuidof(IUnknown)) { *p = o; add(o); return S_OK; } *p = nullptr; return E_NOINTERFACE; }
    static ULONG STDMETHODCALLTYPE add(Obj* o) { return InterlockedIncrement(&o->refs); }
    static ULONG STDMETHODCALLTYPE rel(Obj* o) { LONG n = InterlockedDecrement(&o->refs); if (!n) delete o; return n; }
    static HRESULT STDMETHODCALLTYPE inv(Obj* o, A... a) { o->fn(a...); return S_OK; }
    static IUnknown* make(const GUID& iid, std::function<void(A...)> f) { static const Vt vt = {qi, add, rel, inv}; return (IUnknown*)new Obj{&vt, 1, iid, std::move(f)}; }
};

struct WvOptions : IUnknown {
    LONG refs = 1; std::wstring args, version;
    static HRESULT dup(const std::wstring& s, LPWSTR* o) { return SHStrDupW(s.c_str(), o); }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID r, void** o) override { if (r == WV_IID_Options || r == __uuidof(IUnknown)) { *o = this; AddRef(); return S_OK; } *o = nullptr; return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs); }
    ULONG STDMETHODCALLTYPE Release() override { return InterlockedDecrement(&refs); } // lives as long as the app
    virtual HRESULT STDMETHODCALLTYPE get_AdditionalBrowserArguments(LPWSTR* o) { return dup(args, o); }
    virtual HRESULT STDMETHODCALLTYPE put_AdditionalBrowserArguments(LPCWSTR) { return S_OK; }
    virtual HRESULT STDMETHODCALLTYPE get_Language(LPWSTR* o) { return dup(L"", o); }
    virtual HRESULT STDMETHODCALLTYPE put_Language(LPCWSTR) { return S_OK; }
    virtual HRESULT STDMETHODCALLTYPE get_TargetCompatibleBrowserVersion(LPWSTR* o) { return dup(version, o); }
    virtual HRESULT STDMETHODCALLTYPE put_TargetCompatibleBrowserVersion(LPCWSTR) { return S_OK; }
    virtual HRESULT STDMETHODCALLTYPE get_AllowSingleSignOnUsingOSPrimaryAccount(BOOL* o) { *o = FALSE; return S_OK; }
    virtual HRESULT STDMETHODCALLTYPE put_AllowSingleSignOnUsingOSPrimaryAccount(BOOL) { return S_OK; }
};

struct WebView {
    WvController* ctl = nullptr; WvCore* core = nullptr; WvOptions opt; HWND wnd = nullptr;

    static std::wstring reg(HKEY root, const wchar_t* key, const wchar_t* name) {
        wchar_t b[MAX_PATH * 2]; DWORD n = sizeof b; HKEY k; std::wstring r;
        if (RegOpenKeyExW(root, key, 0, KEY_READ | KEY_WOW64_32KEY, &k)) return r;
        if (!RegGetValueW(k, nullptr, name, RRF_RT_REG_SZ, nullptr, b, &n)) r = b;
        RegCloseKey(k); return r;
    }
    // folder of the newest installed runtime, e.g. ...\EdgeWebView\Application\<version>
    static std::wstring runtime() {
        const wchar_t* id = L"{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}";
        for (HKEY root : {HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER}) {
            std::wstring base = L"SOFTWARE\\Microsoft\\EdgeUpdate\\";
            std::wstring p = reg(root, (base + L"ClientState\\" + id).c_str(), L"EBWebView");
            if (!p.empty() && PathIsDirectoryW(p.c_str())) return p;
            std::wstring loc = reg(root, (base + L"Clients\\" + id).c_str(), L"location"), ver = reg(root, (base + L"Clients\\" + id).c_str(), L"pv");
            p = loc + L"\\" + ver; if (!loc.empty() && !ver.empty() && PathIsDirectoryW(p.c_str())) return p;
        }
        return L"";
    }
    void open(HWND h, const std::wstring& profile, const std::wstring& url, std::function<void(const std::string&)> failed) {
        wnd = h;
        std::wstring dir = runtime(); if (dir.empty()) return failed("WebView2 runtime not found");
        HMODULE m = LoadLibraryExW((dir + L"\\EBWebView\\x64\\EmbeddedBrowserWebView.dll").c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        typedef HRESULT(STDMETHODCALLTYPE * Create)(bool, int, PCWSTR, IUnknown*, IUnknown*);
        Create create = m ? (Create)(void*)GetProcAddress(m, "CreateWebViewEnvironmentWithOptionsInternal") : nullptr;
        if (!create) return failed("WebView2 runtime could not be loaded");
        opt.version = dir.substr(dir.find_last_of(L'\\') + 1);
        // keep baking at full speed while the window is covered or minimized
        opt.args = L"--disable-features=CalculateNativeWinOcclusion --disable-background-timer-throttling --disable-renderer-backgrounding --disable-backgrounding-occluded-windows";
        IUnknown* cb = WvCallback<HRESULT, WvEnvironment*>::make(WV_IID_EnvDone, [=](HRESULT hr, WvEnvironment* env) {
            if (FAILED(hr) || !env) return failed("WebView2 environment failed, code " + std::to_string((unsigned long)hr));
            IUnknown* cb2 = WvCallback<HRESULT, WvController*>::make(WV_IID_CtlDone, [=](HRESULT hr2, WvController* c) {
                if (FAILED(hr2) || !c) return failed("WebView2 controller failed, code " + std::to_string((unsigned long)hr2));
                ctl = c; c->AddRef(); c->get_CoreWebView2(&core);
                if (!core) return failed("WebView2 gave no page object");
                WvSettings* s = nullptr; if (SUCCEEDED(core->get_Settings(&s)) && s) { s->put_IsStatusBarEnabled(FALSE); s->put_AreDefaultContextMenusEnabled(FALSE); s->put_IsZoomControlEnabled(FALSE); s->Release(); }
                resize(wnd); ctl->put_IsVisible(TRUE); core->Navigate(url.c_str());
            });
            HRESULT e = env->CreateController(wnd, cb2); cb2->Release();
            if (FAILED(e)) failed("WebView2 controller refused, code " + std::to_string((unsigned long)e));
        });
        HRESULT e = create(true, 0, profile.c_str(), &opt, cb); cb->Release();
        if (FAILED(e)) failed("WebView2 refused to start, code " + std::to_string((unsigned long)e));
    }
    void resize(HWND h) { if (ctl) { RECT r; GetClientRect(h, &r); ctl->put_Bounds(r); } }
    void moved() { if (ctl) ctl->NotifyParentWindowPositionChanged(); }
    void focus() { if (ctl) ctl->MoveFocus(0); }
    void close() { if (ctl) { ctl->Close(); ctl = nullptr; } }
    void capture(const std::wstring& path, std::function<void()> done) {
        IStream* st = nullptr;
        if (!core || FAILED(SHCreateStreamOnFileEx(path.c_str(), STGM_CREATE | STGM_WRITE, FILE_ATTRIBUTE_NORMAL, TRUE, nullptr, &st))) return done();
        IUnknown* cb = WvCallback<HRESULT>::make(WV_IID_CapDone, [=](HRESULT) { st->Commit(STGC_DEFAULT); st->Release(); done(); });
        HRESULT e = core->CapturePreview(0, st, cb); cb->Release();
        if (FAILED(e)) { st->Release(); done(); }
    }
};
