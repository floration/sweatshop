// audio_out.h - brings the sound from mixAudio() to the loudspeakers without a gap.
// WASAPI wakes this thread whenever Windows has taken a piece, and it fills up to `lead` frames again.
// If that was ever a close call, the lead grows. waveOut is only there for a PC where WASAPI does not open.
#pragma once
#include <objbase.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <xmmintrin.h>

static const int LEAD_MS = 40, LEAD_MAX_MS = 150;            // how much sound lies ready: at the start, and at most
static struct { std::atomic<int> dry{ 0 }, close{ 0 }, wakes{ 0 }, lead{ 0 }; std::atomic<bool> stop{ false }; } AOUT;   // dry: gaps that could be heard

template <class T> struct Com { T* p = nullptr; ~Com() { if (p) p->Release(); } T* operator->() { return p; } T** operator&() { return &p; } };
static std::wstring defaultSpeaker(IMMDeviceEnumerator* all, IMMDevice** dev) {
    *dev = nullptr; if (FAILED(all->GetDefaultAudioEndpoint(eRender, eConsole, dev)) || !*dev) return L"";
    LPWSTR s = nullptr; std::wstring id; if (SUCCEEDED((*dev)->GetId(&s)) && s) { id = s; CoTaskMemFree(s); } return id;
}
// true: it played, and has to be opened again because the loudspeakers have changed
static bool playWasapi() {
    Com<IMMDeviceEnumerator> all; Com<IMMDevice> dev; Com<IAudioClient> client; Com<IAudioRenderClient> out;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&all))) return false;
    const std::wstring id = defaultSpeaker(all.p, &dev); if (!dev.p) return false;
    if (FAILED(dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)&client))) return false;
    WAVEFORMATEX wf = { WAVE_FORMAT_IEEE_FLOAT, 2, (DWORD)SR, (DWORD)SR * 8, 8, 32, 0 };
    const DWORD CONVERT = 0x80000000 | 0x08000000;           // AUTOCONVERTPCM, SRC_DEFAULT_QUALITY: any format the device likes
    if (FAILED(client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK | CONVERT, 2000000, 0, &wf, nullptr))) return false;
    UINT32 room = 0; REFERENCE_TIME per = 0; client->GetBufferSize(&room); client->GetDevicePeriod(&per, nullptr);
    if (!room || FAILED(client->GetService(__uuidof(IAudioRenderClient), (void**)&out))) return false;
    struct Event { HANDLE h = CreateEventW(nullptr, FALSE, FALSE, nullptr); ~Event() { CloseHandle(h); } } ev;
    if (FAILED(client->SetEventHandle(ev.h))) return false;
    const int period = std::max(1, (int)(per * SR / 10000000)), most = std::min((int)room, std::max(SR * LEAD_MAX_MS / 1000, period * 6));
    int lead = std::min(most, std::max(SR * LEAD_MS / 1000, period * 4)); AOUT.lead = lead;
    BYTE* b = nullptr; if (FAILED(out->GetBuffer(lead, &b))) return false;
    out->ReleaseBuffer(lead, AUDCLNT_BUFFERFLAGS_SILENT); if (FAILED(client->Start())) return false;
    for (int n = 1; !AOUT.stop; n++) {
        WaitForSingleObject(ev.h, 200);
        UINT32 left = 0; if (FAILED(client->GetCurrentPadding(&left))) return true;   // unplugged
        AOUT.wakes++;
        if ((int)left < period) { if (left) AOUT.close++; else AOUT.dry++; lead = std::min(most, lead + period); AOUT.lead = lead; }
        const int want = lead - (int)left;
        if (want > 0) { if (FAILED(out->GetBuffer(want, &b))) return true; mixAudio((float*)b, want); out->ReleaseBuffer(want, 0); }
        if (n % 128 == 0) { Com<IMMDevice> d; const std::wstring now = defaultSpeaker(all.p, &d); if (!now.empty() && now != id) { client->Stop(); return true; } }   // somebody chose other loudspeakers
    }
    client->Stop(); return true;
}
static bool playWaveOut(int count) {
    static const int LEN = 480, MOST = 16; count = std::min(count, MOST);
    static short buf[MOST][LEN * 2]; static float mix[LEN * 2]; WAVEHDR hd[MOST] = {};
    WAVEFORMATEX wf = { WAVE_FORMAT_PCM, 2, (DWORD)SR, (DWORD)SR * 4, 4, 16, 0 }; HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, nullptr); HWAVEOUT wo;
    if (waveOutOpen(&wo, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { CloseHandle(ev); return false; }
    auto fill = [&](int i) { mixAudio(mix, LEN); for (int k = 0; k < LEN * 2; k++) buf[i][k] = (short)(mix[k] * 32000); return waveOutWrite(wo, &hd[i], sizeof(WAVEHDR)) == MMSYSERR_NOERROR; };
    bool ok = true;
    for (int i = 0; i < count; i++) { hd[i].lpData = (LPSTR)buf[i]; hd[i].dwBufferLength = LEN * 4; waveOutPrepareHeader(wo, &hd[i], sizeof(WAVEHDR)); ok &= fill(i); }
    AOUT.lead = count * LEN;
    for (int next = 0; ok && !AOUT.stop;) {                  // always the oldest one first
        WaitForSingleObject(ev, 200); AOUT.wakes++; int done = 0;
        for (; done < count && ok && (hd[next].dwFlags & WHDR_DONE); done++, next = (next + 1) % count) ok = fill(next);
        if (done == count) AOUT.dry++;
    }
    waveOutReset(wo); for (int i = 0; i < count; i++) waveOutUnprepareHeader(wo, &hd[i], sizeof(WAVEHDR)); waveOutClose(wo); CloseHandle(ev); return true;
}
static void audioUrgent() {                                  // Windows has a queue for threads that must never be late
    _mm_setcsr(_mm_getcsr() | 0x8040);                       // and numbers too small to hear take no time
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    typedef HANDLE(WINAPI * Join)(LPCWSTR, LPDWORD); DWORD task = 0;
    if (HMODULE m = LoadLibraryW(L"avrt.dll")) if (auto join = (Join)(void*)GetProcAddress(m, "AvSetMmThreadCharacteristicsW")) join(L"Pro Audio", &task);
}
static DWORD WINAPI audioThread(LPVOID) {
    const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)); audioUrgent();
    while (!AOUT.stop) if (!playWasapi() && !playWaveOut(8)) Sleep(1000); else if (!AOUT.stop) Sleep(100);
    if (com) CoUninitialize();
    return 0;
}
static void audioInit() { InitializeCriticalSection(&g_acs); if (g_quiet) return; if (HANDLE h = CreateThread(0, 0, audioThread, 0, 0, 0)) CloseHandle(h); }
