// Developer self test, an exe of its own. build.bat makes and runs it when obj\autotest exists. No visible window, no sound.
// The word in obj\autotest says what to do:
//   all      everything
//   cuts, join, fit, window     only that part
//   bench    how fast it is
//   icons    draws the .ico files again
#include "bench.h"
#include "icons.h"
#include "window.h"

static int selfTest(const std::string& part) {
    logFile = fopen("test_results\\test.log", "w");
    if (!logFile) return 2;
    auto wants = [&](const char* name) { return part == "all" || part == name; };

    ClipKind fragmented;
    fragmented.fragmented = true;
    check(makeClip(kClip), "made the clip");
    check(makeClip(kFrag, fragmented), "made the fragmented clip");
    {
        Movie m;
        if (openMovie(m, kClip) && m.sound >= 0) makeMkv(m, kMkv);
    }
    std::vector<const wchar_t*> real;
    for (auto p : { L"..\\general\\breakdance\\breakdance.mp4", L"..\\logo\\intro\\ggsoft-vhs.mp4", L"..\\murk\\test_results\\murk_gameplay.mp4", L"..\\duel\\shots\\duel_zap.mp4" })
        if (exists(p)) real.push_back(p);

    if (wants("cuts")) {
        pixelTest();
        for (auto p : { kClip, kFrag, kMkv }) cutTest(p, true);
        for (auto p : real) cutTest(p, false);
        Movie m;
        bool opened = openMovie(m, L"build.bat");
        check(!opened, "refuses a file that is no video: %ls", m.err.c_str());
    }
    if (wants("join") || wants("window")) joinTests();
    if (wants("fit")) fitTests();
    webPage();
    if (wants("window")) windowTest(real);
    DeleteFileW(kSmall);
    DeleteFileW(kTall);
    say(failures ? "%d FAILED" : "ALL OK", failures);
    fclose(logFile);
    return failures ? 1 : 0;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    startWindows();
    timeBeginPeriod(1);
    CreateDirectoryW(L"test_results", 0);
    char part[16] = "all";
    if (FILE* f = fopen("obj\\autotest", "r")) { if (fscanf(f, "%15s", part) != 1) strcpy(part, "all"); fclose(f); }
    if (!strcmp(part, "bench")) return bench();
    if (!strcmp(part, "icons")) return makeIcons();
    return selfTest(part);
}
