// The way to the speakers: a pipe into pacat (PulseAudio and PipeWire) or aplay (ALSA).
#pragma once
#include "process.h"

struct SoundOut {
    int n = 0;                          // stereo samples in one piece, 20 ms

    bool open(int hz) {
        rate = hz;
        n = hz / 50;
        std::string r = std::to_string(hz), pacat = findProgram("pacat"), aplay = findProgram("aplay");
        std::vector<std::string> args = { pacat, "--playback", "--raw", "--format=s16le", "--channels=2", "--rate=" + r, "--latency-msec=100", "--client-name=ggcrop" };
        if (pacat.empty()) args = { aplay, "-q", "-t", "raw", "-f", "S16_LE", "-c", "2", "-r", r, "-B", "100000" };
        if (args[0].empty() || !player.start(args, Process::In)) return false;
        player.dontWait();
        fcntl(player.in, F_SETPIPE_SZ, 8192);
        capacity = fcntl(player.in, F_GETPIPE_SZ);
        if (capacity <= 0) capacity = 65536;
        return true;
    }
    // where the next piece goes, 0 = the pipe is still full
    int16_t* room() {
        push();
        if (player.in < 0 || done < piece.size()) return 0;
        piece.resize((size_t)n * 2);
        done = 0;
        return piece.data();
    }
    void send() {
        if (!sent) start = nanoseconds() + 100000000;       // it takes about that long to come out
        sent += n;
        push();
    }
    // Samples that came out so far. Nobody tells, so it is the clock, set back when it is ahead of what was taken from us
    int64_t heard() {
        if (!sent) return player.in < 0 ? (nanoseconds() - start) * rate / 1000000000 : 0;
        int64_t byClock = at + (nanoseconds() - start) * rate / 1000000000;
        if (player.in < 0) return std::max<int64_t>(0, byClock);
        int waiting = 0;                // bytes nobody has taken out of the pipe yet
        if (ioctl(player.in, FIONREAD, &waiting) || waiting < 0 || waiting > capacity) waiting = capacity;
        int64_t taken = sent - (int64_t)(piece.size() - done) / 2 - waiting / 4;
        if (byClock > taken) { at = byClock = taken - rate / 10; start = nanoseconds(); }
        return std::max<int64_t>(0, byClock);
    }
    void wait() { usleep(5000); }

private:
    Process player;
    int rate = 0, capacity = 0;
    int64_t sent = 0, start = nanoseconds(), at = 0;
    std::vector<int16_t> piece;
    size_t done = 0;                    // how much of it is in the pipe

    void push() {
        while (player.in >= 0 && done < piece.size()) {
            ssize_t k = write(player.in, (const char*)(piece.data() + done), (piece.size() - done) * 2);
            if (k < 0 && errno == EINTR) continue;
            if (k < 0 && errno == EAGAIN) return;
            if (k <= 0) { player.close(player.in); return; }
            done += k / 2;              // pipes take whole samples, our pieces are even
        }
    }
};
