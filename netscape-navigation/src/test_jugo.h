// test_jugo.h - part of the self test: pictures of Jugo. He has no game yet. Word: jugo
#pragma once
#include "dragana.h"

static void jugoPng(const wchar_t* n, const std::vector<u32>& d, int w, int z) { const int h = (int)d.size() / w; std::vector<u32> o((size_t)w * z * h * z); for (int y = 0; y < h * z; y++) for (int x = 0; x < w * z; x++) o[(size_t)y * w * z + x] = d[(size_t)(y / z) * w + x / z]; writePng((std::wstring(L"test_results\\") + n + L".png").c_str(), o.data(), w * z, h * z); }
static void jugoTest() {
    using namespace jugo; double t0 = nowMs(); int used = 0; const Canvas t = titlePicture(); LOGT("Jugo: the title is painted in %.0f ms", nowMs() - t0); const std::vector<u32> d = toVga(t, 0, 256, &used); const std::set<u32> all(d.begin(), d.end()); check(used <= 256 && all.size() <= 256, "one palette is enough: " + num((int)all.size())); LOGT("Jugo: %d colors", (int)all.size()); jugoPng(L"jugo_title", d, t.w, 4);
    // the sheet: him, his faces, and what he collects
    Canvas s(400, 330, 1); s.dos = true; box(s, 0, 0, s.w, s.h, 0x5890A8); Pose stand; stand.elbow = { 380, 362 }; stand.hand = { 364, 296 }; Pose swig; swig.face = GULP; swig.drink = true; swig.elbow = { 392, 322 }; swig.hand = { 292, 205 }; swig.bottle = -2.10f; stick(s, dosJugo(stand, .40f), 2, 6); stick(s, dosJugo(swig, .40f), 172, 6);
    static const Look* F[] = { &SHOUT, &DRUNK, &SHOCK, &SULK }; for (int i = 0; i < 4; i++) stick(s, dosHead(*F[i], .17f), 342, 6 + i * 55); cevapi(s, 14, 312); rakija(s, 94, 312); marlburek(s, 144, 312); vegetic(s, 212, 312); for (int i = 0; i < 3; i++) stick(s, dosHead(GRIN, .11f), 276 + i * 40, 272); jugoPng(L"jugo_dos", toVga(s, 0, 256), s.w, 3);
    { const Canvas g = packSheet(); jugoPng(L"marlburek_packs", toVga(g, 0, 256), g.w, 2); }
    { const Canvas g = draganaSheet(); jugoPng(L"dragana", toVga(g, 0, 256), g.w, 2); }
    for (int k = 0; k < 2; k++) { const Canvas g = draganaSketches(k == 0); jugoPng(k ? L"dragana_faces" : L"dragana_sketches", toVga(g, 0, 256), g.w, 3); }
    LOGT("Jugo: %.0f ms for all his pictures", nowMs() - t0);
}
