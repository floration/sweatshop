// pack.cpp - a build step: squeezes assets\fonts\*.ttf into obj\fonts\*.z with the compressor that is part of Windows, so the exe stays small.
// A packed file is "GZF1", the unpacked size and the squeezed bytes; draw.h unpacks it when the program starts.
#define NOMINMAX
#include <windows.h>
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
    FindClose(s); if (n) printf("Packed %d fonts, %u KB down to %u KB\n", n, (unsigned)(a / 1024), (unsigned)(b / 1024)); return 0;
}
