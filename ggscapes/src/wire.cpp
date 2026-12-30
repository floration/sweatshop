// wire.cpp - see wire.h
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <objbase.h>
#include <wincodec.h>
#include <wincrypt.h>
#include <winhttp.h>
#include <mutex>
#include <thread>
#include "wire.h"

namespace wire {
static SOCKET g_listen = INVALID_SOCKET;
static std::atomic<int> g_open{ 0 };
static const size_t MOST = 8u << 20; // bytes of a request

bool Conn::send(const std::string& d) {
    size_t at = 0;
    while (at < d.size()) {
        const int n = ::send((SOCKET)sock, d.data() + at, (int)(d.size() - at > 65536 ? 65536 : d.size() - at), 0);
        if (n <= 0) return false;
        at += n;
    }
    return true;
}
void Conn::reply(int code, const char* type, const std::string& body, const std::string& more) {
    const char* word = code == 200 ? "OK" : code == 202 ? "Accepted" : code == 400 ? "Bad Request" : code == 403 ? "Forbidden" : code == 404 ? "Not Found" : code == 405 ? "Method Not Allowed" : code == 413 ? "Payload Too Large" : code == 503 ? "Service Unavailable" : "Error";
    std::string h = "HTTP/1.1 " + std::to_string(code) + " " + word + "\r\nConnection: close\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nContent-Length: " + std::to_string(body.size()) + "\r\n";
    if (type && *type) h += std::string("Content-Type: ") + type + "\r\n";
    send(h + cors + more + "\r\n" + body);
}
bool Conn::stream() { return send("HTTP/1.1 200 OK\r\nConnection: close\r\nCache-Control: no-store\r\nContent-Type: text/event-stream\r\n" + cors + "\r\n"); }
bool Conn::gone() {
    fd_set r;
    FD_ZERO(&r);
    FD_SET((SOCKET)sock, &r);
    timeval none = { 0, 0 };
    if (select(0, &r, 0, 0, &none) <= 0) return false;
    char c;
    return recv((SOCKET)sock, &c, 1, MSG_PEEK) <= 0;
}

static std::string lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c += 32;
    return s;
}
static bool readOne(SOCKET k, Request& q, int& bad) {
    std::string d;
    char b[16384];
    size_t end;
    bad = 0;
    auto more = [&] {
        const int n = recv(k, b, sizeof b, 0);
        if (n > 0) d.append(b, n);
        return n > 0;
    };
    while ((end = d.find("\r\n\r\n")) == std::string::npos) {
        if (d.size() > 65536) return bad = 413, false;
        if (!more()) return false;
    }
    size_t at = d.find("\r\n");
    const std::string first = d.substr(0, at);
    const size_t s1 = first.find(' '), s2 = first.find(' ', s1 + 1);
    if (s1 == std::string::npos || s2 == std::string::npos) return bad = 400, false;
    q.method = first.substr(0, s1);
    q.path = first.substr(s1 + 1, s2 - s1 - 1);
    while (at < end) {
        const size_t a = at + 2, e = d.find("\r\n", a), c = d.find(':', a);
        if (c != std::string::npos && c < e) {
            size_t v = c + 1;
            while (v < e && d[v] == ' ') v++;
            q.head.push_back({ lower(d.substr(a, c - a)), d.substr(v, e - v) });
        }
        at = e;
    }
    d.erase(0, end + 4);
    if (lower(q.get("expect")) == "100-continue") {
        const char* go = "HTTP/1.1 100 Continue\r\n\r\n";
        ::send(k, go, (int)strlen(go), 0);
    }
    if (lower(q.get("transfer-encoding")).find("chunked") != std::string::npos) {
        for (;;) {
            size_t e;
            while ((e = d.find("\r\n")) == std::string::npos)
                if (d.size() > 1000 || !more()) return bad = 400, false;
            const size_t n = strtoul(d.c_str(), 0, 16);
            if (q.body.size() + n > MOST) return bad = 413, false;
            while (d.size() < e + 2 + n + 2)
                if (!more()) return false;
            if (!n) return true;
            q.body.append(d, e + 2, n);
            d.erase(0, e + 2 + n + 2);
        }
    }
    const unsigned long long n = strtoull(q.get("content-length").c_str(), 0, 10);
    if (n > MOST) return bad = 413, false;
    while (d.size() < n)
        if (!more()) return false;
    q.body = d.substr(0, (size_t)n);
    return true;
}
bool strange(const Request& q) {
    auto here = [](std::string h) {
        const size_t c = h.rfind(':');
        if (c != std::string::npos && h.find(']', c) == std::string::npos) h.resize(c);
        h = lower(h);
        return h == "127.0.0.1" || h == "localhost" || h == "[::1]";
    };
    if (!here(q.get("host"))) return true;
    const std::string o = q.get("origin");
    if (o.empty()) return false;
    const size_t s = o.find("://");
    return s == std::string::npos || !here(o.substr(s + 3));
}
int serve(int port, int tries, Handler h) {
    static bool up = false;
    if (!up) {
        WSADATA w;
        if (WSAStartup(MAKEWORD(2, 2), &w)) return 0;
        up = true;
    }
    unserve();
    SOCKET k = INVALID_SOCKET;
    int got = 0;
    for (int i = 0; i < tries && !got; i++) {
        k = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (k == INVALID_SOCKET) return 0;
        SetHandleInformation((HANDLE)k, HANDLE_FLAG_INHERIT, 0);
        BOOL yes = TRUE;
        setsockopt(k, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char*)&yes, sizeof yes);
        sockaddr_in a = {};
        a.sin_family = AF_INET;
        a.sin_port = htons((u_short)(port + i));
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // nobody else on the network can reach it
        if (!bind(k, (sockaddr*)&a, sizeof a) && !listen(k, 16)) got = port + i;
        else closesocket(k);
    }
    if (!got) return 0;
    g_listen = k;
    std::thread([k, h] {
        for (;;) {
            SOCKET c = accept(k, 0, 0);
            if (c == INVALID_SOCKET) {
                if (g_listen != k) return;
                Sleep(20);
                continue;
            }
            if (g_open >= 32) {
                closesocket(c);
                continue;
            }
            g_open++;
            std::thread([c, h] {
                DWORD ms = 30000;
                setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (const char*)&ms, sizeof ms);
                setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, (const char*)&ms, sizeof ms);
                BOOL yes = TRUE;
                setsockopt(c, IPPROTO_TCP, TCP_NODELAY, (const char*)&yes, sizeof yes);
                Request q;
                Conn o = { (unsigned long long)c };
                int bad = 0;
                const bool read = readOne(c, q, bad), page = read && !q.get("origin").empty() && !strange(q);
                if (page) // a web page served by this PC, like the one llama-server has
                    o.cors = "Access-Control-Allow-Origin: " + q.get("origin") + "\r\nVary: Origin\r\nAccess-Control-Expose-Headers: Mcp-Session-Id\r\n";
                if (page && q.method == "OPTIONS") { // its browser asks first
                    const std::string wants = q.get("access-control-request-headers");
                    o.reply(200, "", "", "Access-Control-Allow-Methods: GET, POST, DELETE, OPTIONS\r\nAccess-Control-Allow-Headers: " + (wants.empty() ? std::string("content-type") : wants) + "\r\nAccess-Control-Allow-Private-Network: true\r\nAccess-Control-Max-Age: 600\r\n");
                } else if (read) h(q, o);
                else if (bad) o.reply(bad, "text/plain", "that request could not be read\n");
                shutdown(c, SD_SEND);
                char b[512];
                DWORD brief = 300;
                setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (const char*)&brief, sizeof brief);
                while (recv(c, b, sizeof b, 0) > 0) {}
                closesocket(c);
                g_open--;
            }).detach();
        }
    }).detach();
    return got;
}
void unserve() {
    const SOCKET k = g_listen;
    g_listen = INVALID_SOCKET;
    if (k != INVALID_SOCKET) closesocket(k);
}

// ---- asking somebody else
void Call::cut() {
    stop = true;
    if (void* h = open.exchange(nullptr)) WinHttpCloseHandle((HINTERNET)h); // whatever waits on it comes back at once
}
static std::wstring wide(const std::string& s) {
    std::wstring w(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), 0, 0), 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], (int)w.size());
    return w;
}
int fetch(const char* method, const std::string& url, const std::string& headers, const std::string& body, std::function<void(const char*, size_t)> got, Call& call, std::string& why, int timeoutMs) {
    const std::wstring u = wide(url), hd = wide(headers);
    URL_COMPONENTS c = {};
    wchar_t host[256] = {}, path[2048] = {};
    c.dwStructSize = sizeof c;
    c.lpszHostName = host, c.dwHostNameLength = 256;
    c.lpszUrlPath = path, c.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(u.c_str(), 0, 0, &c) || (c.nScheme != INTERNET_SCHEME_HTTP && c.nScheme != INTERNET_SCHEME_HTTPS)) {
        why = "that is not an address: " + url;
        return 0;
    }
    HINTERNET s = WinHttpOpen(L"ggscapes", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, 0, 0, 0), n = s ? WinHttpConnect(s, host, c.nPort, 0) : 0;
    HINTERNET r = n ? WinHttpOpenRequest(n, wide(method).c_str(), path, 0, 0, 0, c.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : 0;
    int status = 0;
    if (r) {
        DWORD never = WINHTTP_OPTION_REDIRECT_POLICY_NEVER; // a key does not go anywhere but where it was meant to
        WinHttpSetOption(r, WINHTTP_OPTION_REDIRECT_POLICY, &never, sizeof never);
        WinHttpSetTimeouts(r, 8000, 8000, 60000, timeoutMs);
        call.open = r;
        DWORD code = 0, sz = sizeof code;
        if (!call.stop && WinHttpSendRequest(r, hd.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : hd.c_str(), (DWORD)-1, body.empty() ? 0 : (void*)body.data(), (DWORD)body.size(), (DWORD)body.size(), 0) && WinHttpReceiveResponse(r, 0) &&
            WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, 0, &code, &sz, 0)) {
            status = (int)code;
            wchar_t hw[4096] = {};
            DWORD hs = sizeof hw - 2;
            call.head.clear();
            if (WinHttpQueryHeaders(r, WINHTTP_QUERY_RAW_HEADERS_CRLF, 0, hw, &hs, 0))
                for (const wchar_t* p = hw; *p; p++) call.head += *p < 128 ? (char)*p : '?';
            char b[8192];
            for (;;) {
                DWORD k = 0;
                if (!WinHttpReadData(r, b, sizeof b, &k)) {
                    why = "the connection broke off";
                    status = 0;
                    break;
                }
                if (!k) break;
                got(b, k);
            }
        } else {
            const DWORD e = GetLastError();
            why = e == ERROR_WINHTTP_CANNOT_CONNECT ? "nobody answers at " + url + ". Is it running?" : e == ERROR_WINHTTP_NAME_NOT_RESOLVED ? "there is no such address: " + url : e == ERROR_WINHTTP_TIMEOUT ? "it took too long to answer" : e == ERROR_WINHTTP_SECURE_FAILURE ? "no safe connection to " + url : "could not reach " + url + " (" + std::to_string(e) + ")";
        }
        if (call.stop) why = "stopped", status = 0;
        if (HINTERNET h = (HINTERNET)call.open.exchange(nullptr)) WinHttpCloseHandle(h);
    } else
        why = "could not begin to connect";
    if (n) WinHttpCloseHandle(n);
    if (s) WinHttpCloseHandle(s);
    return status;
}

// ---- pictures and secrets
std::string jpeg(const unsigned char* rgb, int w, int h, float quality) {
    const HRESULT com = CoInitializeEx(0, COINIT_MULTITHREADED);
    IWICImagingFactory* f = 0;
    IStream* s = 0;
    IWICBitmapEncoder* e = 0;
    IWICBitmapFrameEncode* fr = 0;
    IPropertyBag2* bag = 0;
    std::string o;
    std::vector<unsigned char> bgr((size_t)w * h * 3);
    for (size_t i = 0; i < bgr.size(); i += 3) bgr[i] = rgb[i + 2], bgr[i + 1] = rgb[i + 1], bgr[i + 2] = rgb[i];
    WICPixelFormatGUID px = GUID_WICPixelFormat24bppBGR;
    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, __uuidof(IWICImagingFactory), (void**)&f)) && SUCCEEDED(CreateStreamOnHGlobal(0, TRUE, &s)) && SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatJpeg, 0, &e)) &&
        SUCCEEDED(e->Initialize(s, WICBitmapEncoderNoCache)) && SUCCEEDED(e->CreateNewFrame(&fr, &bag))) {
        PROPBAG2 name = {};
        VARIANT v = {};
        wchar_t q[] = L"ImageQuality";
        name.pstrName = q;
        v.vt = VT_R4;
        v.fltVal = quality;
        bag->Write(1, &name, &v);
        HGLOBAL g = 0;
        STATSTG st = {};
        if (SUCCEEDED(fr->Initialize(bag)) && SUCCEEDED(fr->SetSize(w, h)) && SUCCEEDED(fr->SetPixelFormat(&px)) && SUCCEEDED(fr->WritePixels(h, w * 3, (UINT)bgr.size(), bgr.data())) && SUCCEEDED(fr->Commit()) && SUCCEEDED(e->Commit()) &&
            SUCCEEDED(s->Stat(&st, STATFLAG_NONAME)) && SUCCEEDED(GetHGlobalFromStream(s, &g))) {
            if (const char* p = (const char*)GlobalLock(g)) o.assign(p, (size_t)st.cbSize.QuadPart), GlobalUnlock(g);
        }
    }
    IUnknown* all[] = { bag, fr, e, s, f };
    for (IUnknown* u : all)
        if (u) u->Release();
    if (SUCCEEDED(com)) CoUninitialize();
    return o;
}
std::string lock(const std::string& secret) {
    DATA_BLOB in = { (DWORD)secret.size(), (BYTE*)secret.data() }, out = {};
    std::string o;
    if (secret.empty() || !CryptProtectData(&in, L"ggscapes", 0, 0, 0, CRYPTPROTECT_UI_FORBIDDEN, &out)) return o;
    static const char* const H = "0123456789abcdef";
    for (DWORD i = 0; i < out.cbData; i++) o += H[out.pbData[i] >> 4], o += H[out.pbData[i] & 15];
    LocalFree(out.pbData);
    return o;
}
std::string unlock(const std::string& hex) {
    std::string d, o;
    for (size_t i = 0; i + 1 < hex.size(); i += 2) d += (char)strtoul(hex.substr(i, 2).c_str(), 0, 16);
    DATA_BLOB in = { (DWORD)d.size(), (BYTE*)d.data() }, out = {};
    if (d.empty() || !CryptUnprotectData(&in, 0, 0, 0, 0, CRYPTPROTECT_UI_FORBIDDEN, &out)) return o;
    o.assign((const char*)out.pbData, out.cbData);
    LocalFree(out.pbData);
    return o;
}
}
