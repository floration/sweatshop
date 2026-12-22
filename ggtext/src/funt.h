// funt.h - the picture effects of the funt project (see funt.cpp)
#pragma once
#include <cstdint>
#include <vector>
namespace funt {
int count();
const char* name(int i);
const char* blurb(int i);
bool original(int i);                             // one of funt's own inventions, listed first there
void run(int i, unsigned long long seed, std::vector<uint32_t>& px, int& w, int& h);      // 0xAARRGGBB, top row first; one thread at a time
}
