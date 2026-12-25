// test_sound.h - part of the self test: the mixer must not click, and the loudspeakers must never run dry.
// Nothing can be heard: the part with the real sound card runs muted.
#pragma once

static float worstJump(int frames_) {                        // the largest step from one sample to the next
    static float last = 0; float b[960], most = 0;
    for (; frames_ > 0; frames_ -= 480) { mixAudio(b, 480); for (int i = 0; i < 480; i++) { most = std::max(most, fabsf(b[i * 2] - last)); last = b[i * 2]; } }
    return most;
}
static void soundTest() {
    g_quiet = false; g_vol = .6f; worstJump(SR);             // the volume comes up
    // low, soft waves have no steps of their own, so every step is a click the mixer has made
    for (int i = 0; i < VOICES; i++) sfx(110, 110, 3, .01f, WV_SINE); const float play = worstJump(SR / 7);
    for (int i = 0; i < 60; i++) sfx(110, 110, 3, .01f, WV_SINE); const float steal = worstJump(SR / 9);
    hush(); const float cut = worstJump(SR / 2);
    LOGT("steps between samples: %.4f while %d waves play, %.4f when 60 are pushed out, %.4f when all are cut off", play, VOICES, steal, cut);
    check(play > .001f && steal < play * 2 && cut < play * 2, "the mixer clicks");
    for (int i = 0; i < 1000; i++) sfx(440, 440, .01f, .01f, WV_SINE);
    worstJump(SR / 10); int on = 0; for (auto& v : g_vo) on += v.on; check(!on, "too many sounds at once do no harm");
    double t = nowMs(); g_tune = 1997; for (int i = 0; i < 40; i++) sfx(300, 900, 9, .01f, WV_FM); worstJump(SR * 5); t = nowMs() - t; g_tune = 0; hush(); worstJump(SR);
    LOGT("5 s of music and 40 sounds are mixed in %.0f ms", t); check(t < 1500, "slow: the mixer");
    // the real sound card, while everything else on this computer has work to do
    g_mute = true; worstJump(SR / 4); std::atomic<bool> quit{ false }; std::vector<std::thread> load;
    for (int i = 0; i < 10; i++) load.emplace_back([&] { volatile float x = 1; while (!quit) x = sinf(x) + 1; });
    auto run = [&](const char* name, auto play_) {
        AOUT.dry = AOUT.close = AOUT.wakes = AOUT.lead = 0; AOUT.stop = false; bool ok = false; std::thread th([&] { CoInitializeEx(nullptr, COINIT_MULTITHREADED); audioUrgent(); ok = play_(); CoUninitialize(); });
        for (int i = 0; i < 40; i++) { for (int k = 0; k < 5; k++) sfx(500, 700, .2f, .05f, WV_FM); Sleep(100); }
        AOUT.stop = true; th.join();
        LOGT("%s: %s, woken %d times in 4 s, %d gaps, %d close calls, %.0f ms lie ready", name, ok ? "plays" : "does not open", AOUT.wakes.load(), AOUT.dry.load(), AOUT.close.load(), AOUT.lead.load() * 1000. / SR);
        return ok;
    };
    const bool was = run("WASAPI", [] { return playWasapi(); }); check(!was || (AOUT.wakes > 100 && AOUT.dry == 0), "the sound has gaps");
    run("waveOut, 4 buffers as before", [] { return playWaveOut(4); });
    run("waveOut, 8 buffers", [] { return playWaveOut(8); });
    quit = true; for (auto& l : load) l.join();
    hush(); worstJump(SR / 4); g_mute = false; AOUT.stop = false; g_quiet = true;
}
