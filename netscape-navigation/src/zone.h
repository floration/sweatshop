// zone.h - the small sites that were typed by hand, one at a time: diaries, manifestos, shrines, sighting reports, bare folders, pages that
// have moved. No two are built the same way, so there is no layout here: every site says itself how it looks. They live in web\zone*.txt.
//
//   @@@ www.address.com | neighborhood | Title | owner      a new site. The neighborhoods are the rows of HOODS below
//   look bg=000018; fg=C8D0FF; link=80A0FF; tile=stars; ...    see ZoneLook for the keys. Everything has a default
//   *** page.html | Title                                   another page of it. What stands before the first one is the front page
//   *** _menu                                               this one stands in a column to the left of all the others, as a frame
//
// And then the page, one thing in each line. They are already in the voice of the person, voice.h stays out of it:
//   # heading    ## smaller one    | typed text or a drawing, every space counts    / a line of a poem    - bullet    > quote
//   + cell ; cell    : who ~ what they said in a chat    ? guest | what they wrote into the guestbook
//   = file.txt | date | size | words      a row of a bare folder. A page of that name can be written with ***, or else src\folders.h makes one up
//   [[box RRGGBB 300   [[cols   ||  (the next column)   ]]      boxes and columns
//   ! command words      a picture and other things, see zoneCommand() in zonepage.h
//   everything else is a paragraph, with <b> <i> <u> <big> <small> <blink> <c=RRGGBB> and {address|label}.
//   An address without a host is a page of the same site, {?|label} leads somewhere, {ME} is the player.
#pragma once
#include "web.h"

struct Hood { const char *key, *name, *icon, *line; };
static const Hood HOODS[] = {
    { "diaryrow", "Diary Row", "pencil", "Thin walls. Everybody writes at night." },
    { "lonelyhearts", "Lonely Hearts Avenue", "brokenheart", "Every porch light is on." },
    { "bedroomdoor", "Bedroom Door", "stopsign", "KEEP OUT. This means you, Kevin." },
    { "area52", "Area 52", "ufo", "The one next to the other one." },
    { "candlestreet", "Candle Street", "candle", "Bring an open mind and a coaster." },
    { "basement", "The Basement", "modem", "It hums down here. That is normal." },
    { "tomorrow", "Tomorrow", "robot", "Opens in the year 2000." },
    { "soapbox", "Soapbox Square", "microphone", "Everybody talks. One man listens. He is waiting for a bus." },
    { "loudstreet", "Loud Street", "guitar", "Please ring twice, we can not hear you." },
    { "paperalley", "Paper Alley", "newspaper", "Photocopied, stapled, yours." },
    { "rerun", "Rerun Plaza", "television", "You have seen this one." },
    { "deadend", "Dead End", "tombstone", "The street light at the end has never worked." },
    { "nightshift", "Night Shift", "moon", "Open from midnight until it gets light." },
};
static const int NHOOD = (int)(sizeof HOODS / sizeof *HOODS);

struct ZonePage { str file, title; std::vector<str> lines; };
struct ZoneLook {
    u32 bg = 0xFFFFFF, fg = 0x000000, link = 0x0000EE, box = 0xFFFFFFFF;   // box: the paper on top of the wallpaper; none given: straight on the wallpaper
    str tile, font = "times", cur, trend = "homepage 96", motif = "star";   // tile: a kind of background of ggeocities, "yes" for whatever the style has
    int size = 16, width = 0, side = 130, edge = 0; bool music = false;     // width: of the column in the middle, 0 is the whole window
};
struct ZoneSite { str url, hood, title, owner, b1, b2, line, words; ZoneLook look; std::vector<ZonePage> pages; const ZonePage* page(const str& f) const { for (auto& p : pages) if (p.file == f) return &p; return nullptr; } };

static void zoneLook(ZoneSite& z, const str& all) {
    ZoneLook& k = z.look;
    for (auto& q : split(all, ';')) {
        const size_t e = q.find('='); if (e == str::npos) continue; const str a = trim(q.substr(0, e)), v = trim(q.substr(e + 1)); auto hex_ = [&] { return (u32)strtoul(v.c_str(), 0, 16); };
        if (a == "bg") k.bg = hex_(); else if (a == "fg") k.fg = hex_(); else if (a == "link") k.link = hex_(); else if (a == "box") k.box = hex_(); else if (a == "tile") k.tile = v; else if (a == "font") k.font = v; else if (a == "cur") k.cur = v;
        else if (a == "trend") k.trend = v; else if (a == "motif") k.motif = v; else if (a == "size") k.size = atoi(v.c_str()); else if (a == "width") k.width = atoi(v.c_str()); else if (a == "side") k.side = atoi(v.c_str()); else if (a == "edge") k.edge = atoi(v.c_str()); else if (a == "music") k.music = v != "0";
        else if (a == "btn") { auto w = split(v, '/'); w.resize(2); z.b1 = upper(trim(w[0])); z.b2 = upper(trim(w[1])); } else if (a == "line") z.line = upper(v); else if (a == "words") z.words = v;
    }
}
static const std::vector<ZoneSite>& zoneSites() {
    static std::vector<ZoneSite> v; if (!v.empty()) return v; bool in = false;
    for (auto& l : split(webText(), '\n')) {
        if (l.compare(0, 4, "@@@ ") == 0) {
            auto q = cells(l.substr(4), '|'); q.resize(4); ZoneSite z; z.url = trim(q[0]); z.hood = trim(q[1]); z.title = trim(q[2]); z.owner = trim(q[3]); z.pages.push_back({ "", z.title, {} });
            const auto w = split(z.title, ' '); z.b1 = upper(z.title.substr(0, 14)); z.b2 = "ENTER"; z.line = upper(z.owner); v.push_back(z); in = true; continue;
        }
        if (l.compare(0, 4, "%%% ") == 0 || l.compare(0, 4, "~~~ ") == 0 || l.compare(0, 4, "=== ") == 0) in = false;
        if (!in) continue;
        ZoneSite& z = v.back();
        if (l.compare(0, 5, "look ") == 0 && z.pages.size() == 1 && z.pages[0].lines.empty()) { zoneLook(z, l.substr(5)); continue; }
        if (l.compare(0, 4, "*** ") == 0) { auto q = cells(l.substr(4), '|'); q.resize(2); z.pages.push_back({ trim(q[0]), trim(q[1]), {} }); if (z.pages.back().title.empty()) z.pages.back().title = z.title; continue; }
        if (!trim(l).empty()) z.pages.back().lines.push_back(l);
    }
    return v;
}
static const ZoneSite* zoneAt(const str& root) { static std::map<str, const ZoneSite*> m; if (m.empty()) for (auto& z : zoneSites()) m[z.url] = &z; auto it = m.find(root); return it == m.end() ? nullptr : it->second; }
static const ZoneSite& zonePick(Rng& g) { const auto& v = zoneSites(); return v[g.i((int)v.size())]; }
