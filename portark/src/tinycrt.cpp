// Minimal startup code for the small MSVC build. The exe is linked with /NODEFAULTLIB against the
// Universal CRT that ships with Windows (ucrtbase.dll) and nothing else, so it needs no Visual C++
// runtime DLL and carries none of the static CRT. This file supplies the few things the static CRT
// normally would: the entry point, argv, C++ static constructors and a couple of compiler symbols.
// Only used by the MSVC build (build.bat); the g++ build uses MinGW's normal startup.
#ifdef _MSC_VER
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

extern "C" int _fltused = 0;

// C++ dynamic initialisers: the compiler puts pointers to them in .CRT$XCU, sorted between these.
typedef void(__cdecl *InitFn)(void);
#pragma section(".CRT$XCA", read)
#pragma section(".CRT$XCZ", read)
__declspec(allocate(".CRT$XCA")) static InitFn s_initBegin[] = {0};
__declspec(allocate(".CRT$XCZ")) static InitFn s_initEnd[] = {0};

// Destructors of statics are registered here; the process just exits, so there is nothing to run.
extern "C" int __cdecl atexit(void(__cdecl *)(void)) { return 0; }

int main(int argc, char **argv);

static char *s_argv[64];

static int split_args(char *s) {
    int n = 0;
    while (*s && n < 63) {
        while (*s == ' ' || *s == '\t') s++;
        if (!*s) break;
        char *out = s, *arg = s;
        bool quoted = false;
        while (*s && (quoted || (*s != ' ' && *s != '\t'))) {
            if (*s == '"') { quoted = !quoted; s++; continue; }
            *out++ = *s++;
        }
        if (*s) s++;
        *out = 0;
        s_argv[n++] = arg;
    }
    s_argv[n] = 0;
    return n;
}

extern "C" void __cdecl tiny_start() {
    for (InitFn *f = s_initBegin + 1; f < s_initEnd; f++)
        if (*f) (*f)();
    const char *cl = GetCommandLineA();
    static char buf[4096];
    lstrcpynA(buf, cl, sizeof buf);
    int argc = split_args(buf);
    int r = main(argc, s_argv);
    fflush(NULL);
    ExitProcess((UINT)r);
}
#endif
