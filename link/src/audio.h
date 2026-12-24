#pragma once
// Pulse and noise blips, synthesised into in-memory WAVs at start and played with PlaySound (one at a time).
enum { SFX_SWORD, SFX_HIT, SFX_HURT, SFX_KILL, SFX_TEXT, SFX_PAGE, SFX_DOOR, SFX_CUT, SFX_HEART, SFX_RUBY, SFX_FALL, SFX_SPLASH, SFX_BONK, SFX_HOP, SFX_DASH, SFX_DEAD, SFX_CLICK, SFX_SAVE, SFX_PLANK, SFX_EQUIP, SFX_HOVER, SFX_SHOOT, SFX_WIN, SFX_N };
static std::vector<u8> g_snd[SFX_N];
static bool g_audioOn = false, g_mute = false;
struct Note { float f0, f1; int ms; float duty; float vol; };   // f0 slides to f1; duty 0 is noise
static void synth(int id, std::initializer_list<Note> notes) {
    const int rate = 22050; std::vector<short> s; u32 lfsr = 0x7FFF; float ph = 0;
    for (auto& n : notes) {
        int len = rate * n.ms / 1000; float hold = 1;
        for (int i = 0; i < len; i++) {
            float t = i / (float)len, f = n.f0 + (n.f1 - n.f0) * t, env = tmin(1.f, (len - i) / (rate * .02f)) * (1 - t * .6f); ph += f / rate;
            float v; if (n.duty > 0) v = fmodf(ph, 1.f) < n.duty ? 1.f : -1.f; else { if (ph >= 1) { ph -= floorf(ph); u32 b = (lfsr ^ lfsr >> 1) & 1; lfsr = lfsr >> 1 | b << 14; hold = lfsr & 1 ? 1.f : -1.f; } v = hold; }
            v = floorf(v * env * 7.5f) / 7.5f;   // 4-bit steps
            s.push_back((short)(v * n.vol * 9000));
        }
    }
    std::vector<u8>& w = g_snd[id]; w.clear(); u32 bytes = (u32)s.size() * 2;
    auto u32le = [&](u32 v) { for (int i = 0; i < 4; i++) w.push_back(v >> (8 * i) & 255); }; auto u16le = [&](u32 v) { w.push_back(v & 255); w.push_back(v >> 8 & 255); };
    w.insert(w.end(), { 'R', 'I', 'F', 'F' }); u32le(36 + bytes); w.insert(w.end(), { 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ' }); u32le(16); u16le(1); u16le(1); u32le(rate); u32le(rate * 2); u16le(2); u16le(16); w.insert(w.end(), { 'd', 'a', 't', 'a' }); u32le(bytes);
    for (short v : s) u16le((u16)v);
}
static void initAudio() {
    synth(SFX_SWORD, { { 9000, 4000, 90, 0, .5f } }); synth(SFX_HIT, { { 600, 200, 60, .5f, .6f }, { 3000, 1200, 60, 0, .5f } }); synth(SFX_HURT, { { 900, 300, 70, .25f, .6f }, { 700, 200, 90, .25f, .5f } });
    synth(SFX_KILL, { { 5000, 900, 160, 0, .7f }, { 300, 80, 90, .5f, .4f } }); synth(SFX_TEXT, { { 740, 740, 16, .25f, .25f } }); synth(SFX_PAGE, { { 520, 780, 40, .5f, .4f } }); synth(SFX_DOOR, { { 400, 400, 60, 0, .5f }, { 240, 240, 90, 0, .5f } });
    synth(SFX_CUT, { { 7000, 2500, 70, 0, .5f }, { 5000, 1500, 60, 0, .3f } }); synth(SFX_HEART, { { 880, 880, 50, .5f, .4f }, { 1320, 1320, 90, .5f, .4f } }); synth(SFX_RUBY, { { 1568, 1568, 40, .25f, .4f }, { 2093, 2093, 100, .25f, .4f } });
    synth(SFX_FALL, { { 1200, 120, 500, .5f, .4f } }); synth(SFX_SPLASH, { { 2500, 7000, 80, 0, .5f }, { 6000, 1500, 140, 0, .4f } }); synth(SFX_BONK, { { 160, 60, 140, .5f, .8f } }); synth(SFX_HOP, { { 300, 800, 110, .5f, .4f } });
    synth(SFX_DASH, { { 1500, 1500, 24, 0, .3f } }); synth(SFX_DEAD, { { 660, 640, 150, .5f, .5f }, { 520, 500, 150, .5f, .5f }, { 390, 370, 150, .5f, .5f }, { 260, 100, 500, .5f, .5f } }); synth(SFX_CLICK, { { 1400, 1400, 12, .25f, .2f } }); synth(SFX_SAVE, { { 660, 660, 50, .5f, .4f }, { 990, 990, 90, .5f, .4f } });
    synth(SFX_PLANK, { { 220, 150, 28, .5f, .5f }, { 330, 240, 34, .5f, .4f } }); synth(SFX_EQUIP, { { 780, 780, 30, .5f, .4f }, { 1170, 1170, 60, .25f, .4f } });
    // the screen closing, then a fanfare as the words drop in
    synth(SFX_WIN, { { 300, 900, 500, .5f, .3f }, { 523, 523, 110, .5f, .5f }, { 523, 523, 110, .25f, .5f }, { 523, 523, 110, .5f, .5f }, { 659, 659, 330, .5f, .5f }, { 587, 587, 160, .25f, .5f }, { 659, 659, 160, .25f, .5f }, { 784, 784, 330, .5f, .5f }, { 698, 698, 110, .25f, .5f }, { 784, 784, 110, .25f, .5f }, { 880, 880, 110, .25f, .5f }, { 1047, 1047, 1100, .5f, .55f } });
    synth(SFX_SHOOT, { { 760, 300, 55, .5f, .4f }, { 300, 420, 25, .5f, .2f } });
    synth(SFX_HOVER, { { 1500, 6000, 70, 0, .3f }, { 520, 1040, 90, .25f, .35f }, { 1040, 1170, 110, .25f, .25f } });
    g_audioOn = true;
}
static void sfx(int id) { if (g_audioOn && !g_mute && id >= 0 && id < SFX_N) PlaySoundA((LPCSTR)g_snd[id].data(), 0, SND_MEMORY | SND_ASYNC | SND_NODEFAULT); }
