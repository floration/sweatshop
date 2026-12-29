// phystest.cpp - a console program that only throws stones. build.bat makes and runs it when obj\physics exists.
#include "throwtest.h"
void logf_(const char* fmt, ...) { va_list a; va_start(a, fmt); vprintf(fmt, a); va_end(a); putchar('\n'); fflush(stdout); }
void fatal(const char* fmt, ...) { va_list a; va_start(a, fmt); vprintf(fmt, a); va_end(a); exit(1); }
int main() { std::string what; if (FILE* f = fopen("obj/physics", "rb")) { char b[64] = {}; fread(b, 1, 63, f); fclose(f); what = b; } SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); g_pool.start(); LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a); throwTests(what); QueryPerformanceCounter(&b); LOG("%.1f s", (double)(b.QuadPart - a.QuadPart) / f.QuadPart); g_pool.stop(); return 0; }
