// fakesteam.cpp - a stand-in for steam_api64.dll, only for the self test (build.bat makes it in obj\fakesteam). It has the functions the
// real one has, with the same names and arguments as in steam_api_flat.h, and remembers what it was told. Like the real one it says
// no for a moment, until it "has the stats", and to every name it does not know. It is never shipped.
#include <cstring>
#include <map>
#include <string>
#define API extern "C" __declspec(dllexport)

static std::map<std::string, bool> g_ach; static std::map<std::string, int> g_stat, g_kept; static int g_calls = 0, g_stores = 0, g_hints = 0; static bool g_up = false; static int g_self;
static bool ready() { return g_up && g_calls >= 5; }

API bool SteamAPI_RestartAppIfNecessary(unsigned) { return false; }
API int SteamAPI_InitFlat(char (*msg)[1024]) { if (msg) (*msg)[0] = 0; g_up = true; return 0; }
API void SteamAPI_Shutdown() { g_up = false; }
API void SteamAPI_RunCallbacks() { g_calls++; }
API void* SteamAPI_SteamUserStats_v013() { return g_up ? &g_self : nullptr; }
API bool SteamAPI_ISteamUserStats_SetAchievement(void* s, const char* n) { if (s != &g_self || !ready() || !g_ach.count(n)) return false; g_ach[n] = true; return true; }
API bool SteamAPI_ISteamUserStats_GetAchievement(void* s, const char* n, bool* got) { if (s != &g_self || !ready() || !g_ach.count(n)) return false; *got = g_ach[n]; return true; }
API bool SteamAPI_ISteamUserStats_SetStatInt32(void* s, const char* n, int v) { if (s != &g_self || !ready() || strncmp(n, "STAT_", 5)) return false; g_stat[n] = v; return true; }
API bool SteamAPI_ISteamUserStats_StoreStats(void* s) { if (s != &g_self || !ready()) return false; g_stores++; g_kept = g_stat; for (auto& a : g_ach) g_kept[a.first] = a.second; return true; }
API bool SteamAPI_ISteamUserStats_IndicateAchievementProgress(void* s, const char*, unsigned n, unsigned of) { if (s != &g_self || !ready() || n >= of) return false; g_hints++; return true; }

// for the test
API void fake_know(const char* n, bool had) { g_ach[n] = had; }
API int fake_kept(const char* n) { return g_kept.count(n) ? g_kept[n] : -1; }
API int fake_count(int what) { return what == 0 ? g_stores : what == 1 ? g_hints : g_up; }
