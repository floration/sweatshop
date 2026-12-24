// The pictures of the table: JPEGs in the exe. "name_a" is the alpha of "name".
#pragma once
static bool loadPics() {
  u32 N; const u8* d = resource(1, N); if (!d || N < 8 || memcmp(d, "A69J", 4)) return false; u32 cnt; memcpy(&cnt, d + 4, 4);
  for (u32 i = 0; i < cnt; i++) {
    const u8* e = d + 8 + 32 * i; char name[25] = {}; memcpy(name, e, 24); u32 at, len; memcpy(&at, e + 24, 4); memcpy(&len, e + 28, 4); if (at + len > N) return false; Pic p; if (!jpeg().open(d + at, len, p)) return false;
    std::string n = name; size_t l = n.size(); if (l > 2 && !n.compare(l - 2, 2, "_a")) { Pic& c = ART[n.substr(0, l - 2)]; if (c.px.size() != p.px.size()) return false; for (size_t k = 0; k < c.px.size(); k++) { u32 a = p.px[k] >> 8 & 255; a = a < 6 ? 0 : a > 249 ? 255 : a; c.px[k] = (c.px[k] & 0xFFFFFF) | a << 24; } } else ART[n] = std::move(p);
  }
  return cnt > 0;
}
