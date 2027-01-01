// items.h - everything that can be picked up, the grids it is kept in, and what can be made out of what. No drawing in here.
// The order is the one of the pictures (tools/icons.py), the weapons first, so an item's number is also its picture's.
#pragma once
#include "sprites.h"

enum Item_ { I_9MM = W_N, I_MAG, I_RIFLE, I_GREN, I_ROCKET, I_SLUG, I_MEDKIT, I_BANDAGE, I_PAIN, I_ANTISEPTIC, I_SYRINGE, I_ANTIBIO,
    I_SCRAP, I_SHEET, I_BAR, I_PIPE, I_STRING, I_TAPE, I_RAG, I_NAILS, I_GEAR, I_SPRING, I_CAN, I_BOTTLE, I_LEATHER, I_POWDER, I_CIRCUIT, I_WIRE, I_BATTERY, I_MOTOR, I_LENS, I_RADIO, I_CAPACITOR,
    I_TSHIRT, I_SHIRT, I_JACKET, I_KEVLAR, I_PLATES, I_PANTS, I_SOCKS, I_BOOTS, I_SNEAKERS, I_GLOVES, I_BEANIE, I_GASMASK, I_HELMET, I_SKULL, I_SKULL2, I_DOGSKULL,
    I_GOLDRING, I_SILVERRING, I_SKULLRING, I_CHAIN, I_DOGTAGS, I_WATCH, I_TEETH, I_SKULLCHAIN, I_TOOTH, I_HAILSUIT, I_RAILSHIELD,
    I_556, I_PSUPP, I_SSUPP, I_THERMO, I_ACIDSUIT, I_NVG, I_IDRED, I_IDYELLOW, I_IDGREEN, I_IDBLUE, I_N, PIC_GLOCKS = I_N, PIC_MPS, PIC_THERMAL, PIC_N };   // the last three are only pictures: guns with something on them
static_assert(sizeof ICONS / sizeof *ICONS == PIC_N, "tools/icons.py and items.h don't agree on what there is");
enum { MOD_QUIET = 1, MOD_THERMO = 2 };                                  // what is on a gun: a suppressor, the thermo scope
// where a thing is worn, and the places for it on you: a weapon place also takes the number of its key
enum { WT_NONE, WT_HEAD, WT_NECK, WT_BODY, WT_SHIRT, WT_HANDS, WT_WRIST, WT_RING, WT_LEGS, WT_SOCKS, WT_FEET, WT_LONG, WT_SHORT };
enum { EQ_W1, EQ_W2, EQ_W3, EQ_W4, EQ_HEAD, EQ_NECK, EQ_BODY, EQ_SHIRT, EQ_HANDS, EQ_WRIST, EQ_RING1, EQ_RING2, EQ_LEGS, EQ_SOCKS, EQ_FEET, EQ_N, HANDS_N = 4 };
static const int EQ_TAKES[EQ_N] = { WT_LONG, WT_LONG, WT_SHORT, WT_SHORT, WT_HEAD, WT_NECK, WT_BODY, WT_SHIRT, WT_HANDS, WT_WRIST, WT_RING, WT_RING, WT_LEGS, WT_SOCKS, WT_FEET };
static const char* EQ_NAME[EQ_N] = { "1", "2", "3", "4", "head", "neck", "body", "shirt", "hands", "wrist", "ring", "ring", "legs", "socks", "feet" };
struct ItemDef { const char* name; int stack, worn, armor, heal, lies, liesN, pocket, pocketN; };   // armor: percent less damage while worn, heal: health it gives back. lies, pocket: how likely it lies around or is in a dead man's pockets, compared to everything else, and up to how many at once (from the lists at the bottom)
static const ItemDef ITEM0[I_N] = {   // the normal ones. ITEM is what's being played with, after the editor has had its say
    { "knife", 1, 0, 0, 0 }, { "glock 19", 1, 0, 0, 0 }, { "mossberg 590", 1, 0, 0, 0 }, { "mp5", 1, 0, 0, 0 }, { "m24", 1, 0, 0, 0 }, { "colt 723", 1, 0, 0, 0 }, { "grenade launcher", 1, 0, 0, 0 }, { "rocket launcher", 1, 0, 0, 0 }, { "rail gun", 1, 0, 0, 0 },
    { "9 mm rounds", 60, 0, 0, 0 }, { "12 gauge shells", 24, 0, 0, 0 }, { "rifle rounds", 20, 0, 0, 0 }, { "40 mm grenades", 4, 0, 0, 0 }, { "rocket", 1, 0, 0, 0 }, { "rail slugs", 8, 0, 0, 0 },
    { "medkit", 1, 0, 0, 60 }, { "bandage", 5, 0, 0, 20 }, { "painkillers", 3, 0, 0, 15 }, { "antiseptic", 1, 0, 0, 10 }, { "syringe", 2, 0, 0, 40 }, { "antibiotics", 3, 0, 0, 15 },
    { "scrap metal", 5, 0, 0, 0 }, { "sheet metal", 1, 0, 0, 0 }, { "metal bars", 3, 0, 0, 0 }, { "pipe", 1, 0, 0, 0 }, { "string", 5, 0, 0, 0 }, { "duct tape", 3, 0, 0, 0 }, { "rags", 5, 0, 0, 0 }, { "nails", 5, 0, 0, 0 }, { "gear", 5, 0, 0, 0 }, { "spring", 5, 0, 0, 0 }, { "tin can", 3, 0, 0, 0 }, { "bottle", 1, 0, 0, 0 }, { "leather", 5, 0, 0, 0 }, { "gunpowder", 5, 0, 0, 0 },
    { "circuit board", 3, 0, 0, 0 }, { "copper wire", 5, 0, 0, 0 }, { "batteries", 4, 0, 0, 0 }, { "motor", 2, 0, 0, 0 }, { "lens", 2, 0, 0, 0 }, { "radio", 1, 0, 0, 0 }, { "capacitors", 5, 0, 0, 0 },
    { "t-shirt", 1, WT_SHIRT, 1, 0 }, { "shirt", 1, WT_SHIRT, 2, 0 }, { "leather jacket", 1, WT_BODY, 8, 0 }, { "kevlar vest", 1, WT_BODY, 22, 0 }, { "scrap armor", 1, WT_BODY, 16, 0 }, { "pants", 1, WT_LEGS, 4, 0 }, { "socks", 1, WT_SOCKS, 1, 0 }, { "boots", 1, WT_FEET, 4, 0 }, { "sneakers", 1, WT_FEET, 2, 0 }, { "gloves", 1, WT_HANDS, 2, 0 }, { "beanie", 1, WT_HEAD, 1, 0 }, { "gas mask", 1, WT_HEAD, 5, 0 }, { "helmet", 1, WT_HEAD, 12, 0 },
    { "skull", 1, 0, 0, 0 }, { "cracked skull", 1, 0, 0, 0 }, { "dog skull", 1, 0, 0, 0 },
    { "gold ring", 1, WT_RING, 0, 0 }, { "silver ring", 1, WT_RING, 0, 0 }, { "skull ring", 1, WT_RING, 0, 0 }, { "gold chain", 1, WT_NECK, 0, 0 }, { "dog tags", 1, WT_NECK, 0, 0 }, { "watch", 1, WT_WRIST, 0, 0 }, { "tooth necklace", 1, WT_NECK, 0, 0 }, { "skull necklace", 1, WT_NECK, 0, 0 }, { "gold tooth", 5, 0, 0, 0 }, { "hail suit", 1, WT_BODY, 10, 0 }, { "rail shield", 1, WT_BODY, 14, 0 },
    { "5.56 rounds", 60, 0, 0, 0 }, { "pistol suppressor", 1, 0, 0, 0 }, { "mp5 suppressor", 1, 0, 0, 0 }, { "thermo scope", 1, 0, 0, 0 }, { "acid suit", 1, WT_BODY, 6, 0 }, { "night vision goggles", 1, WT_HEAD, 2, 0 },
    { "red id card", 1, 0, 0, 0 }, { "yellow id card", 1, 0, 0, 0 }, { "green id card", 1, 0, 0, 0 }, { "blue id card", 1, 0, 0, 0 } };   // in the order of the locks (LOCK_NAME in worldfile.h)
static int cardOf(int lock) { return I_IDRED + lock - 1; }
static ItemDef ITEM[I_N];
static const int AMMO[W_N] = { -1, I_9MM, I_MAG, I_9MM, I_RIFLE, I_556, I_GREN, I_ROCKET, I_SLUG };   // what goes into which gun
static int modOf(int att) { return att == I_PSUPP || att == I_SSUPP ? MOD_QUIET : att == I_THERMO ? MOD_THERMO : 0; }
static int takesOn(int gun) { return gun == W_PISTOL ? I_PSUPP : gun == W_SMG ? I_SSUPP : gun == W_RIFLE ? I_THERMO : -1; }   // the one thing that can be put on it

struct Stack { int id = -1, n = 0, mag = 0, mods = 0; float life = 1; bool locked = false; bool gun() const { return id >= 0 && id < W_N; } int pic() const { return !mods ? id : id == W_PISTOL ? PIC_GLOCKS : id == W_SMG ? PIC_MPS : id == W_RIFLE ? PIC_THERMAL : id; } /* mods: MOD_, what's on it. life: how much is left of an acid suit */ int w() const { return ICONS[id].w; } int h() const { return ICONS[id].h; } };   // mag: rounds in the gun. locked: to a dead man's hand
static Stack thing(int id, int n = 1, int mag = 0, bool locked = false) { Stack s; s.id = id; s.n = n; s.mag = mag; s.locked = locked; return s; }
static bool fitsPlace(int eq, const Stack& s) { const int t = EQ_TAKES[eq]; if (s.gun() && s.id > W_COLT) return false; if (t == WT_LONG) return s.gun(); if (t == WT_SHORT) return s.gun() && s.w() <= 2;   /* what the big ones carry isn't for you */ return !s.gun() && ITEM[s.id].worn == t; }

struct Grid {
    struct Cell { Stack s; int x, y; }; int w = 0, h = 0; std::vector<Cell> in;
    int at(int x, int y) const { for (int i = 0; i < (int)in.size(); i++) if (x >= in[i].x && y >= in[i].y && x < in[i].x + in[i].s.w() && y < in[i].y + in[i].s.h()) return i; return -1; }
    // what lies under a w x h rectangle: -1 nothing, -2 more than one thing or the edge, otherwise that one thing
    int under(int x, int y, int iw, int ih) const { if (x < 0 || y < 0 || x + iw > w || y + ih > h) return -2; int k = -1; for (int i = 0; i < (int)in.size(); i++) if (x < in[i].x + in[i].s.w() && in[i].x < x + iw && y < in[i].y + in[i].s.h() && in[i].y < y + ih) { if (k >= 0) return -2; k = i; } return k; }
    bool space(const Stack& s, int& x, int& y) const { for (y = 0; y + s.h() <= h; y++) for (x = 0; x + s.w() <= w; x++) if (under(x, y, s.w(), s.h()) == -1) return true; return false; }
    bool add(Stack& s) {   // onto the others of its kind first, then into the first gap. false: some of it is left over in s
        if (s.id < 0) return true; const int most = ITEM[s.id].stack; if (most > 1) for (auto& c : in) if (c.s.id == s.id) { int k = tmin(s.n, most - c.s.n); if (k > 0) { c.s.n += k; s.n -= k; } if (s.n <= 0) { s = Stack(); return true; } }
        int x, y; while (space(s, x, y)) { Stack p = s; p.n = tmin(s.n, most); in.push_back({ p, x, y }); s.n -= p.n; if (s.n <= 0) { s = Stack(); return true; } } return false; }
    int count(int id) const { int n = 0; for (auto& c : in) if (c.s.id == id) n += c.s.n; return n; }
    int use(int id, int n) { int got = 0; for (size_t i = in.size(); i-- > 0 && got < n;) if (in[i].s.id == id) { int k = tmin(n - got, in[i].s.n); got += k; in[i].s.n -= k; if (!in[i].s.n) in.erase(in.begin() + i); } return got; }
};

// ------------------------------------------------------------------ one thing put on another
struct Recipe { int a, b, out, n; int keep; };   // keep: this one of the two is only the tool and stays
static const Recipe RECIPE0[] = {
    { I_RAG, I_ANTISEPTIC, I_BANDAGE, 2, -1 }, { I_RAG, I_TAPE, I_BANDAGE, 1, -1 }, { I_BANDAGE, I_ANTISEPTIC, I_MEDKIT, 1, -1 }, { I_TSHIRT, W_KNIFE, I_RAG, 2, W_KNIFE }, { I_SHIRT, W_KNIFE, I_RAG, 3, W_KNIFE }, { I_SOCKS, W_KNIFE, I_RAG, 1, W_KNIFE },
    { I_SHEET, I_STRING, I_PLATES, 1, -1 }, { I_SHEET, I_LEATHER, I_PLATES, 1, -1 }, { I_SCRAP, I_POWDER, I_9MM, 15, -1 }, { I_NAILS, I_POWDER, I_MAG, 6, -1 }, { I_BAR, I_POWDER, I_RIFLE, 5, -1 }, { I_SHEET, I_POWDER, I_556, 10, -1 }, { I_CAPACITOR, I_WIRE, I_BATTERY, 1, -1 },
    { I_SKULL, I_STRING, I_SKULLCHAIN, 1, -1 }, { I_SKULL2, I_STRING, I_SKULLCHAIN, 1, -1 }, { I_DOGSKULL, I_STRING, I_TEETH, 1, -1 }, { I_TOOTH, I_STRING, I_TEETH, 1, -1 } };
static std::vector<Recipe> RECIPE;
static const Recipe* recipeOf(int a, int b) { for (auto& r : RECIPE) if ((r.a == a && r.b == b) || (r.a == b && r.b == a)) return &r; return 0; }
static bool loads(const Stack& gun, const Stack& ammo) { return gun.gun() && !gun.locked && gun.mag < WPN[gun.id].mag && ammo.id == AMMO[gun.id]; }
static bool fitsOn(const Stack& gun, const Stack& att) { return gun.gun() && !gun.locked && att.id >= W_N && takesOn(gun.id) == att.id && !(gun.mods & modOf(att.id)); }   // a suppressor or a scope that goes on this gun
static bool canCombine(const Stack& a, const Stack& b) {   // is there anything to be had from putting these two together
    if (a.id < 0 || b.id < 0 || a.locked || b.locked) return false; if (loads(a, b) || loads(b, a) || fitsOn(a, b) || fitsOn(b, a)) return true; if (a.id == b.id) return ITEM[a.id].stack > 1 && b.n < ITEM[b.id].stack && a.n < ITEM[a.id].stack; return recipeOf(a.id, b.id) != 0; }

// ------------------------------------------------------------------ what lies around
struct Chance { int id, most, weight; };   // most: up to that many at once
static const Chance JUNK[] = { { I_SCRAP, 3, 10 }, { I_SHEET, 1, 4 }, { I_BAR, 2, 5 }, { I_PIPE, 1, 4 }, { I_STRING, 2, 7 }, { I_TAPE, 1, 5 }, { I_RAG, 2, 7 }, { I_NAILS, 3, 6 }, { I_GEAR, 2, 5 }, { I_SPRING, 2, 5 }, { I_CAN, 2, 6 }, { I_BOTTLE, 1, 5 }, { I_LEATHER, 2, 4 }, { I_POWDER, 1, 5 }, { I_CIRCUIT, 1, 5 }, { I_WIRE, 2, 6 }, { I_BATTERY, 2, 6 }, { I_MOTOR, 1, 3 }, { I_LENS, 1, 3 }, { I_RADIO, 1, 2 }, { I_CAPACITOR, 3, 4 },
    { I_TSHIRT, 1, 3 }, { I_SHIRT, 1, 2 }, { I_JACKET, 1, 1 }, { I_PANTS, 1, 2 }, { I_SOCKS, 1, 3 }, { I_SNEAKERS, 1, 2 }, { I_BEANIE, 1, 2 }, { I_BANDAGE, 1, 3 }, { I_PAIN, 1, 3 }, { I_ANTISEPTIC, 1, 3 }, { I_ANTIBIO, 1, 2 }, { I_SKULL, 1, 3 }, { I_SKULL2, 1, 3 }, { I_DOGSKULL, 1, 3 }, { I_WATCH, 1, 1 }, { I_SILVERRING, 1, 1 }, { I_PSUPP, 1, 1 } };
static const Chance POCKET[] = { { I_BANDAGE, 2, 8 }, { I_PAIN, 1, 5 }, { I_ANTISEPTIC, 1, 3 }, { I_SYRINGE, 1, 3 }, { I_ANTIBIO, 1, 3 }, { I_DOGTAGS, 1, 7 }, { I_WATCH, 1, 3 }, { I_GOLDRING, 1, 2 }, { I_SILVERRING, 1, 2 }, { I_SKULLRING, 1, 1 }, { I_CHAIN, 1, 1 }, { I_TOOTH, 1, 2 }, { I_TEETH, 1, 1 }, { I_SKULLCHAIN, 1, 1 },
    { I_BOOTS, 1, 3 }, { I_GLOVES, 1, 3 }, { I_SOCKS, 1, 3 }, { I_PANTS, 1, 2 }, { I_JACKET, 1, 2 }, { I_KEVLAR, 1, 1 }, { I_HELMET, 1, 2 }, { I_GASMASK, 1, 2 }, { I_BEANIE, 1, 2 }, { I_STRING, 1, 2 }, { I_TAPE, 1, 3 }, { I_BATTERY, 2, 3 }, { I_POWDER, 1, 3 }, { I_CIRCUIT, 1, 2 }, { I_RADIO, 1, 1 }, { I_LEATHER, 1, 2 }, { I_SCRAP, 2, 2 }, { I_SKULL, 1, 1 }, { I_PSUPP, 1, 2 }, { I_SSUPP, 1, 1 }, { I_NVG, 1, 1 } };
static std::vector<ItemDef> defaultItems() { std::vector<ItemDef> v(ITEM0, ITEM0 + I_N); for (auto& d : v) d.liesN = d.pocketN = 1; for (auto& c : JUNK) { v[c.id].lies = c.weight; v[c.id].liesN = c.most; } for (auto& c : POCKET) { v[c.id].pocket = c.weight; v[c.id].pocketN = c.most; } return v; }
static Stack pickOne(bool pocket, u32& r) {   // one random thing off the ground, or out of a pocket. Nothing at all if everything's chance is 0
    int all = 0; for (auto& d : ITEM) all += pocket ? d.pocket : d.lies; if (all <= 0) return Stack(); int k = (int)(rnd32(r) % (u32)all); for (int i = 0; i < I_N; i++) if ((k -= pocket ? ITEM[i].pocket : ITEM[i].lies) < 0) return thing(i, 1 + (int)(rnd32(r) % (u32)tmax(1, pocket ? ITEM[i].pocketN : ITEM[i].liesN)), i < W_N ? WPN[i].mag : 0); return Stack(); }
static const Stack ROOM_MEDS[5] = { thing(I_MEDKIT), thing(I_BANDAGE, 2), thing(I_SYRINGE), thing(I_PAIN, 2), thing(I_MEDKIT) };
