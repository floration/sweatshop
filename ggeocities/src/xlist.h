// xlist.h - the list of the table modes (see xtable.h) and the dice they share. Included by gen.h after the icons, whose drawings they borrow.
#pragma once
#include "xmode.h"
#ifdef _MSC_VER
#pragma optimize("s", on)   // layouts made of rectangles and words: small code is fast enough, and the exe has to stay under 20 MB
#endif
#include "phone.h"
#include "keygen.h"
#include "ansi.h"
#include "teletext.h"
#include "cursors.h"
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
#include "emerge.h"
#include "emerge2.h"
#ifdef _MSC_VER
#pragma optimize("s", on)
#endif
#include "logos.h"
#include "pieces.h"
#include "doodles.h"
#include "homepage.h"
#include "skins.h"
#include "boxes.h"
#include "flyers.h"
#include "tvident.h"
#include "ads.h"
#include "themes.h"
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
#include "userpic.h"
#include "ascii.h"
#include "bgtile.h"
#include "wallpaper.h"
#ifdef _MSC_VER
#pragma optimize("s", on)
#endif
#include "more.h"
#include "albums.h"
#include "games.h"
#include "maps.h"
#include "cards.h"
#include "errors.h"
#include "labels.h"
#include "magazines.h"
#include "tattoos.h"
#include "receipts.h"
#ifdef _MSC_VER
#pragma optimize("", on)
#endif

static const XMode& xmode(int m) { static const XMode V[] = { phoneMode(), keygenMode(), ansiMode(), teletextMode(), cursorMode(), emergeMode(), logoMode(), homeMode(), skinMode(), boxMode(), flyerMode(), tvMode(), adMode(), themeMode(), picMode(), asciiMode(), tileMode(), wallMode(), albumMode(), gameMode(), mapMode(), cardMode(), errorMode(), labelMode(), magazineMode(), tattooMode(), receiptMode() }; static_assert(cnt(V) == NMODE - 6, "a table mode is missing"); return V[clampv(m - 6, 0, cnt(V) - 1)]; }

static Px thingPx(int id, int n, float t) {   // the picture of an icon without any of its options, in the sixteen colors of Windows
    Recipe q; q[R_KIND] = KD_I_THING; q[R_OBJ] = clampv(id, 0, NIOBJ - 1); q[R_ERA] = ER_EGA; q[R_IMOVE] = t < 0 ? IM_STILL : IM_GLINT; q[R_SEED] = 7; IcPaint p(q, n, t < 0 ? 0 : t); p.object(q[R_OBJ], 0, 0, 32); Px o(n, n);
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const IcInk& c = p.cv[(size_t)y * n + x]; if (c.on) o.set(x, y, (x + y) & 1 ? c.b : c.a); } return o;
}

static void rollXField(Recipe& r, int f, const RollOpts& o, Rng& g) {
    const XMode& m = xOf(r[R_KIND]); const int n = std::max(1, fieldCount(r, f)); if (o.mode >= 6) for (int i = 0; i < 5; i++) if (m.sel[i] == f && o.xs[i] > 0 && o.xs[i] <= n) { r[f] = o.xs[i] - 1; return; }
    if (f == R_OBJ) { if (m.gf != R_OBJ && m.roll(r, f, g)) return; RollOpts q; if (m.gf == R_OBJ && o.xg.size() == q.things.size()) q.things = o.xg; r[f] = icThing(q, g); return; }
    if (f == m.gf && (int)o.xg.size() >= n) { std::vector<int> v; for (int i = 0; i < n; i++) if (o.xg[i]) v.push_back(i); if (!v.empty() && (int)v.size() < n) { for (int i = 0; i < 40; i++) { if (!m.roll(r, f, g)) break; if (r[f] >= 0 && r[f] < n && o.xg[r[f]]) return; } r[f] = any(v, g); return; } }
    if (!m.roll(r, f, g)) r[f] = g.i(n); r[f] = clampv(r[f], 0, n - 1); if (f == R_MOTIF && n == NMOTIF) r[f] = tidyMotif(r[f], (u32)g.i(1 << 24)); if (f == R_LOOK && n == F_COUNT && r[f] == F_CLIP) r[f] = inkLook((u32)g.i(1 << 24));
}
static Frames xFrames(const Recipe& r, int& W, int& H, int nf) {
    const XMode& m = xOf(r[R_KIND]); const Size z = m.size(r); W = z.w; H = z.h; Frames o = m.frames(r, m.moves(r) ? nf : 1); bool same = true; for (size_t i = 1; i < o.size() && same; i++) same = o[i] == o[0]; if (same && o.size() > 1) o.resize(1); return o;
}
