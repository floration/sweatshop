#pragma once
// Tiny square-wave blips, synthesised into in-memory WAVs and played with PlaySound.
static std::vector<u8> g_snd[SFX_N];
static bool g_mute = false, g_audioOn = false;

static void makeWav(std::vector<u8>& w, const std::vector<short>& s) {
    const int rate = 22050; u32 dataBytes = (u32)s.size() * 2;
    auto u32le = [&](u32 v) { for (int i = 0; i < 4; i++) w.push_back(v >> (8 * i) & 255); };
    auto u16le = [&](u16 v) { w.push_back(v & 255); w.push_back(v >> 8); };
    w.insert(w.end(), { 'R', 'I', 'F', 'F' }); u32le(36 + dataBytes); w.insert(w.end(), { 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ' });
    u32le(16); u16le(1); u16le(1); u32le(rate); u32le(rate * 2); u16le(2); u16le(16);
    w.insert(w.end(), { 'd', 'a', 't', 'a' }); u32le(dataBytes);
    for (short v : s) u16le((u16)v);
}
// notes: list of (frequency, milliseconds); 0 Hz is a rest
static void synth(int id, std::initializer_list<std::pair<float, int>> notes, float vol = 0.18f, float duty = 0.5f) {
    const int rate = 22050; std::vector<short> s;
    for (auto& n : notes) {
        int len = rate * n.second / 1000;
        for (int i = 0; i < len; i++) {
            float env = tmin(1.f, (len - i) / (rate * 0.01f)) * tmin(1.f, i / (rate * 0.002f));
            float v = 0;
            if (n.first > 0) { float ph = fmodf(i * n.first / rate, 1.f); v = ph < duty ? 1.f : -1.f; }
            s.push_back((short)(v * env * vol * 32767));
        }
    }
    makeWav(g_snd[id], s);
}
static void initAudio() {
    synth(SFX_CLICK, { { 1400, 14 } }, 0.08f, 0.25f);
    synth(SFX_START, { { 520, 40 }, { 780, 60 } }, 0.10f);
    synth(SFX_DONE, { { 660, 50 }, { 880, 50 }, { 1320, 90 } }, 0.10f);
    synth(SFX_COIN, { { 1760, 30 }, { 2350, 70 } }, 0.08f, 0.25f);
    synth(SFX_LEVEL, { { 523, 70 }, { 659, 70 }, { 784, 70 }, { 1046, 160 } }, 0.10f);
    synth(SFX_STEP, { { 220, 18 }, { 0, 30 }, { 180, 18 } }, 0.08f, 0.3f);
    synth(SFX_ERR, { { 160, 90 } }, 0.10f);
    g_audioOn = true;
}
static void sfx(int id) {
    if (!g_audioOn || g_mute || id < 0 || id >= SFX_N || g_snd[id].empty()) return;
    PlaySoundA((LPCSTR)g_snd[id].data(), 0, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}
