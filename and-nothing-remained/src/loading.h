// loading.h - starting up: everything slow (unpacking the pictures, translating the shaders, making the sounds) happens in the background, while the
// window keeps answering Windows and shows how far it is. Without that Windows calls the game "not responding" after five seconds.
#pragma once
#include <atomic>
#include <algorithm>
#include <functional>
#include <thread>
#include <vector>
#include "base.h"
static std::atomic<int> g_loadPart{ 0 };   // how much of it is done, in the parts below
static const int LOAD_PIPE = 60, LOAD_PIPES = 9, LOAD_REST = 60;   // a shader, how many of them there are, and the sounds and the world. The rest are the poses of every picture
static int g_loadAll = 1; static double g_pumpGap, g_pumpLast;     // the longest the window has gone without looking at its messages, in ms
static double nowMs() { static LARGE_INTEGER f; LARGE_INTEGER t; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return t.QuadPart * 1000.0 / f.QuadPart; }
static void pumped() { const double t = nowMs(); if (g_pumpLast > 0 && t - g_pumpLast > g_pumpGap) g_pumpGap = t - g_pumpLast; g_pumpLast = t; }
// so many jobs at a time as the PC has cores, the big ones first. Every job of the pictures needs 40 MB to work in, all at once would be gigabytes
struct Jobs { struct J { size_t cost; std::function<void()> f; }; std::vector<J> all;
    void add(size_t cost, std::function<void()> f) { all.push_back({ cost, std::move(f) }); }
    void run() { std::stable_sort(all.begin(), all.end(), [](const J& a, const J& b) { return a.cost > b.cost; }); std::atomic<size_t> next{ 0 }; const size_t n = tmin(all.size(), (size_t)tmax(2u, tmin(24u, std::thread::hardware_concurrency()))); std::vector<std::thread> T;
        for (size_t i = 0; i < n; i++) T.emplace_back([&] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); for (size_t k; (k = next++) < all.size();) all[k].f(); }); for (auto& t : T) t.join(); } };
