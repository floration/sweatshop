// steam.h - talks to Steam, when it is there. Nothing of the Steamworks SDK is needed to build this: steam_api64.dll is loaded while
// the game runs, if it lies next to the exe, and its plain C functions ("flat" in the SDK) are looked up by name. Without the file, or
// without Steam, on stays false and every call does nothing. This knows nothing about our achievements: achieve.h does.
#pragma once

struct SteamLink {
    bool on = false; str why = "steam_api64.dll is not there";   // why it is off

    // false: Steam starts the game once more by itself, and this one has to end
    bool start(const std::wstring& dir, unsigned app) {
        dll = LoadLibraryW((dir + L"\\steam_api64.dll").c_str()); if (!dll) return true;
        get(restart_, "SteamAPI_RestartAppIfNecessary"); if (app && restart_ && restart_(app)) return false;
        InitFlat init = nullptr; InitOld old = nullptr; get(init, "SteamAPI_InitFlat"); get(old, "SteamAPI_Init");
        char msg_[1024] = {}; const bool ok = init ? init(&msg_) == 0 : old && old();
        if (!ok) { why = msg_[0] ? str(msg_) : str("Steam is not running"); return true; }
        get(stop_, "SteamAPI_Shutdown"); get(callbacks_, "SteamAPI_RunCallbacks");
        for (const char* n : { "SteamAPI_SteamUserStats_v013", "SteamAPI_SteamUserStats_v012", "SteamAPI_SteamUserStats_v011" }) {   // one per age of the SDK
            Stats f = nullptr; get(f, n); if (f && (stats = f()) != nullptr) break;
        }
        get(set_, "SteamAPI_ISteamUserStats_SetAchievement"); get(got_, "SteamAPI_ISteamUserStats_GetAchievement");
        get(stat_, "SteamAPI_ISteamUserStats_SetStatInt32"); get(store_, "SteamAPI_ISteamUserStats_StoreStats");
        get(progress_, "SteamAPI_ISteamUserStats_IndicateAchievementProgress");
        if (!stats || !set_ || !got_ || !stat_ || !store_ || !callbacks_ || !stop_) { why = "this steam_api64.dll is too different"; if (stop_) stop_(); return true; }
        Ask ask = nullptr; get(ask, "SteamAPI_ISteamUserStats_RequestCurrentStats"); if (ask) ask(stats);   // older SDKs have to be asked first
        on = true; why.clear(); return true;
    }
    void stop() { if (on) stop_(); on = false; }
    void frame() { if (on) callbacks_(); }

    // All of these can say false for a moment, until Steam has fetched what it knows. Then they are to be asked again
    bool unlock(const char* id) { return on && set_(stats, id); }
    bool unlocked(const char* id, bool& got) { return on && got_(stats, id, &got); }
    bool stat(const char* id, int n) { return on && stat_(stats, id, n); }
    bool store() { return on && store_(stats); }
    void progress(const char* id, int n, int of) { if (on && progress_) progress_(stats, id, (unsigned)n, (unsigned)of); }

private:
    typedef int (__cdecl* InitFlat)(char (*)[1024]); typedef bool (__cdecl* InitOld)(); typedef bool (__cdecl* Restart)(unsigned);
    typedef void (__cdecl* Plain)(); typedef void* (__cdecl* Stats)(); typedef bool (__cdecl* Ask)(void*);
    typedef bool (__cdecl* Set)(void*, const char*); typedef bool (__cdecl* Got)(void*, const char*, bool*);
    typedef bool (__cdecl* Stat)(void*, const char*, int); typedef bool (__cdecl* Progress)(void*, const char*, unsigned, unsigned);
    HMODULE dll = nullptr; void* stats = nullptr; Restart restart_ = nullptr; Plain stop_ = nullptr, callbacks_ = nullptr;
    Set set_ = nullptr; Got got_ = nullptr; Stat stat_ = nullptr; Ask store_ = nullptr; Progress progress_ = nullptr;
    template <class F> void get(F& f, const char* name) { f = (F)(void*)GetProcAddress(dll, name); }
};
static SteamLink STEAM;
