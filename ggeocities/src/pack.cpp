// pack.cpp - a build step: squeezes assets\fonts\*.ttf into obj\fonts\*.z with the compressor that is part of Windows, so the exe stays small.
// A packed file is "GZF1", the unpacked size and the squeezed bytes; draw.h unpacks it when the program starts.
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

typedef BOOL(WINAPI* MakeFn)(DWORD, void*, HANDLE*);
typedef BOOL(WINAPI* PackFn)(HANDLE, const void*, SIZE_T, void*, SIZE_T, SIZE_T*);
static bool stamp(const std::string& f, FILETIME& t) { WIN32_FILE_ATTRIBUTE_DATA d; if (!GetFileAttributesExA(f.c_str(), GetFileExInfoStandard, &d)) return false; t = d.ftLastWriteTime; return d.nFileSizeLow > 0; }
int main() {
    HMODULE cab = LoadLibraryA("cabinet.dll"); MakeFn make = (MakeFn)(void*)GetProcAddress(cab, "CreateCompressor"); PackFn pack = (PackFn)(void*)GetProcAddress(cab, "Compress"); HANDLE h = 0;
    if (!make || !pack || !make(5, 0, &h)) { printf("This Windows has no font compressor (Windows 8 or newer is needed to build)\n"); return 1; }   // 5 is LZMS
    CreateDirectoryA("obj\\fonts", 0); WIN32_FIND_DATAA fd; HANDLE s = FindFirstFileA("assets\\fonts\\*.ttf", &fd); if (s == INVALID_HANDLE_VALUE) { printf("No fonts in assets\\fonts\n"); return 1; } size_t a = 0, b = 0; int n = 0;
    do {
        std::string in = std::string("assets\\fonts\\") + fd.cFileName, out = std::string("obj\\fonts\\") + fd.cFileName; out = out.substr(0, out.size() - 4) + ".z"; FILETIME t0, t1; if (stamp(in, t0) && stamp(out, t1) && CompareFileTime(&t1, &t0) > 0) continue;
        FILE* f = fopen(in.c_str(), "rb"); if (!f) return 1; std::vector<unsigned char> d(fd.nFileSizeLow), z(d.size() + 65536); size_t got = fread(d.data(), 1, d.size(), f); fclose(f); SIZE_T zn = 0; if (got != d.size() || !pack(h, d.data(), d.size(), z.data(), z.size(), &zn)) { printf("Could not pack %s\n", in.c_str()); return 1; }
        f = fopen(out.c_str(), "wb"); if (!f) return 1; unsigned raw = (unsigned)d.size(); fwrite("GZF1", 1, 4, f); fwrite(&raw, 4, 1, f); fwrite(z.data(), 1, zn, f); if (fclose(f)) return 1; a += d.size(); b += zn; n++;
    } while (FindNextFileA(s, &fd));
    FindClose(s);
    // the FIGlet fonts in assets\figlet all go into one file, FIGLET.z: name, a zero, four bytes of size, the font; sorted by name
    std::vector<std::string> fl; s = FindFirstFileA("assets\\figlet\\*.flf", &fd); if (s != INVALID_HANDLE_VALUE) { do fl.push_back(fd.cFileName); while (FindNextFileA(s, &fd)); FindClose(s); } if (fl.empty()) { printf("No FIGlet fonts in assets\\figlet\n"); return 1; } std::sort(fl.begin(), fl.end(), [](const std::string& p, const std::string& q) { return _stricmp(p.c_str(), q.c_str()) < 0; });
    std::vector<unsigned char> d; for (auto& q : fl) { FILE* f = fopen(("assets\\figlet\\" + q).c_str(), "rb"); if (!f) return 1; std::vector<unsigned char> c; unsigned char bf[4096]; size_t k; while ((k = fread(bf, 1, sizeof bf, f)) > 0) c.insert(c.end(), bf, bf + k); fclose(f); const std::string nm = q.substr(0, q.size() - 4); d.insert(d.end(), nm.begin(), nm.end()); d.push_back(0); const unsigned z = (unsigned)c.size(); const unsigned char* zp = (const unsigned char*)&z; d.insert(d.end(), zp, zp + 4); d.insert(d.end(), c.begin(), c.end()); }
    { std::vector<unsigned char> z(d.size() + 65536); SIZE_T zn = 0; if (!pack(h, d.data(), d.size(), z.data(), z.size(), &zn)) { printf("Could not pack the FIGlet fonts\n"); return 1; } FILE* f = fopen("obj\\fonts\\FIGLET.z", "wb"); if (!f) return 1; const unsigned raw = (unsigned)d.size(); fwrite("GZF1", 1, 4, f); fwrite(&raw, 4, 1, f); fwrite(z.data(), 1, zn, f); if (fclose(f)) return 1; printf("Packed %d FIGlet fonts, %u KB down to %u KB\n", (int)fl.size(), raw / 1024, (unsigned)(zn / 1024)); }
    if (n) printf("Packed %d fonts, %u KB down to %u KB\n", n, (unsigned)(a / 1024), (unsigned)(b / 1024)); return 0;
}
