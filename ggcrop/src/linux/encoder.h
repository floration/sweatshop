// Writes pictures and sound into an mp4, H.264 and AAC, with the ffmpeg that is installed.
#pragma once
#include "../cut.h"
#include "decode.h"

struct Encoder {
    DWORD video = 1, sound = 2;
    const wchar_t* err = L"ffmpeg did not start.";

    bool open(const std::wstring& path, const Plan& p, const Color& color, int soundHz) {
        std::string h264 = encoderName();
        if (h264.empty()) { err = L"This ffmpeg has no H.264 encoder."; return false; }
        auto rate = [](double v) { return std::to_string((int64_t)v); };
        std::vector<std::string> args = { ffmpeg(), "-v", "error", "-nostdin", "-y", "-probesize", "32", "-analyzeduration", "0", "-f", "matroska", "-i", "pipe:0", "-map", "0",
            "-c:v", h264, "-b:v", rate((double)p.rate), "-maxrate", rate(p.rate * 2.), "-bufsize", rate(p.rate * 4.), "-g", rate(std::max(1., p.fps * 4)), "-profile:v", "high",
            everyFrame(), "passthrough", "-enc_time_base:v", "1:90000" };
        if (h264 == "libx264") args.insert(args.end(), { "-bf", "2", "-preset", "medium" });
        if (soundHz) args.insert(args.end(), { "-c:a", "aac", "-b:a", rate(p.soundRate) });
        args.insert(args.end(), { "-f", "mp4", pathOf(path.c_str()) });
        if (!ff.start(args, Process::In)) return false;
        fcntl(ff.in, F_SETPIPE_SZ, 1 << 20);

        MkvPipe::Entry v, a;
        v.codec = "V_UNCOMPRESSED";
        v.pixels = "NV12";
        v.w = p.w;
        v.h = p.h;
        v.color = &color;
        v.frameNs = llround(1e9 / p.fps);
        a.video = false;
        a.codec = "A_PCM/INT/LIT";
        a.rate = soundHz;
        a.channels = 2;
        a.bits = 16;
        std::vector<MkvPipe::Entry> tracks = { v };
        if (soundHz) tracks.push_back(a);
        mkv.begin(10000, tracks);
        return flush();
    }
    // fill(pointer) writes the picture or the sound. Times are in 100 ns
    template <class F> bool send(DWORD stream, size_t bytes, int64_t time, int64_t dur, F fill) {
        int64_t start = (time + 50) / 100, end = (time + dur + 50) / 100;
        return fill(mkv.block((int)stream, start, std::max<int64_t>(1, end - start), bytes, true)) && flush();
    }
    bool finish() { return ff.wait() == 0; }

private:
    Process ff;
    MkvPipe mkv;

    bool flush() {
        bool ok = ff.writeAll(mkv.o.b.data(), mkv.o.b.size());
        mkv.o.b.clear();
        return ok;
    }
    // some distributions leave x264 out
    static std::string encoderName() {
        static std::mutex mu;
        static std::string found;
        std::lock_guard<std::mutex> l(mu);
        if (!found.empty()) return found;
        std::string all = outputOf({ ffmpeg(), "-hide_banner", "-encoders" });
        for (const char* name : { "libx264", "libopenh264" }) if (all.find(std::string(" ") + name + " ") != std::string::npos) return found = name;
        return "";
    }
};
