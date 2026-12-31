// gang.h - a few helpers that share out a long list of small jobs. run() returns when every job is done.
#pragma once
#include "base.h"
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

struct Gang {
    std::vector<std::thread> t;
    std::mutex mu;
    std::condition_variable cv;
    std::atomic<u32> turn{ 0 };
    std::atomic<int> at{ 0 }, busy{ 0 };
    std::atomic<bool> quit{ false };
    int n = 0, grain = 1;
    void* arg = 0;
    void (*fn)(void*, int, int) = 0;

    void work() {
        for (int a; (a = at.fetch_add(grain)) < n;) fn(arg, a, tmin(n, a + grain));
    }
    void loop() {
        u32 seen = 0;
        while (true) {
            for (int i = 0; i < 400 && turn.load() == seen; i++) std::this_thread::yield(); // the next list usually follows at once
            if (turn.load() == seen) {
                std::unique_lock<std::mutex> l(mu);
                cv.wait(l, [&] { return turn.load() != seen; });
            }
            seen = turn.load();
            if (quit) return;
            work();
            busy.fetch_sub(1);
        }
    }
    void open(int helpers) {
        for (int i = 0; i < helpers; i++) t.emplace_back([this] { loop(); });
    }
    void call() {
        {
            std::lock_guard<std::mutex> l(mu);
            turn++;
        }
        cv.notify_all();
    }
    template <class F> void run(int count, int step, F f) { // f(i) for every i below count, in no order
        if (count <= 0) return;
        if (t.empty() || count <= step) {
            for (int i = 0; i < count; i++) f(i);
            return;
        }
        n = count, grain = step, arg = &f;
        fn = [](void* p, int a, int b) {
            F& g = *(F*)p;
            for (int i = a; i < b; i++) g(i);
        };
        at = 0, busy = (int)t.size();
        call();
        work();
        while (busy.load() > 0) std::this_thread::yield();
    }
    ~Gang() {
        if (t.empty()) return;
        quit = true;
        call();
        for (std::thread& q : t) q.join();
    }
};
static Gang& gang() { // made at the first war
    static Gang g;
    if (g.t.empty()) g.open(tmin(9, tmax(1, (int)std::thread::hardware_concurrency() / 2 - 1)));
    return g;
}
