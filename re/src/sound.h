// sound.h - a few synthesized one-shot sounds (the watchtower siren, its rifle shot), played with the Win32
// PlaySound from WAV images built in memory at start-up. One sound at a time, like a cheap SPU channel.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

struct Sfx {
    std::vector<u8> siren, shot; bool mute = false;
    static void wav(std::vector<u8>& o, const std::vector<float>& s, int rate) {
        auto w32 = [&](u32 v) { for (int i = 0; i < 4; i++) o.push_back((u8)(v >> (i * 8))); }; auto w16 = [&](u16 v) { o.push_back((u8)v); o.push_back((u8)(v >> 8)); };
        u32 n = (u32)s.size() * 2; o.clear(); o.insert(o.end(), { 'R', 'I', 'F', 'F' }); w32(36 + n); o.insert(o.end(), { 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ' }); w32(16); w16(1); w16(1); w32((u32)rate); w32((u32)rate * 2); w16(2); w16(16);
        o.insert(o.end(), { 'd', 'a', 't', 'a' }); w32(n); for (float v : s) w16((u16)(i16)tclamp((int)(v * 32000), -32767, 32767));
    }
    void build() {
        const int R = 22050; u32 seed = 0x5151u;
        // siren: a two-tone wail rising and falling twice, clipped like an old horn speaker, with a little hall echo
        { std::vector<float> s((size_t)(R * 1.9f)); float ph = 0;
          for (size_t i = 0; i < s.size(); i++) { float t = (float)i / R; float sw = .5f - .5f * cosf(t / .85f * 2 * PI); float f = 560 + 520 * sw; ph += f / R;
              float v = sinf(ph * 2 * PI) * 1.8f + .35f * sinf(ph * 4 * PI); v = tanhf(v); float env = smooth(0, .08f, t) * (1 - smooth(1.55f, 1.9f, t)); s[i] = v * env * .55f; }
          for (size_t i = (size_t)(R * .23f); i < s.size(); i++) s[i] += s[i - (size_t)(R * .23f)] * .3f; wav(siren, s, R); }
        // rifle shot from far off: a sharp crack, a low thump, then the report rolling back off the concrete
        { std::vector<float> s((size_t)(R * 1.6f)); float lp = 0;
          for (size_t i = 0; i < s.size(); i++) { float t = (float)i / R; float nz = rnd01(seed) * 2 - 1; lp += (nz - lp) * .35f;
              float crack = nz * expf(-t * 70), body = lp * expf(-t * 9) * 1.4f, thump = sinf(t * 2 * PI * (70 - 30 * t)) * expf(-t * 14) * .9f; s[i] = tanhf((crack + body + thump) * 1.3f) * .8f; }
          const float taps[3][2] = { { .11f, .45f }, { .27f, .3f }, { .52f, .18f } }; std::vector<float> d = s;
          for (auto& tp : taps) { size_t k = (size_t)(R * tp[0]); for (size_t i = k; i < s.size(); i++) s[i] += d[i - k] * tp[1]; } wav(shot, s, R); }
    }
    void play(const std::vector<u8>& w) const { if (mute || w.empty()) return; PlaySoundA((LPCSTR)w.data(), 0, SND_MEMORY | SND_ASYNC | SND_NODEFAULT); }
    void stop() const { if (!mute) PlaySoundA(0, 0, 0); }
};
static Sfx g_sfx;
