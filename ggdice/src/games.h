// games.h - ready-made games: which dice, which table, and what a roll means by that game's rules
#pragma once
#include "model.h"

enum { G_CHECK, G_ADV, G_DIS, G_BLESS, G_ATTACK, G_ABILITY, G_FIREBALL, G_MISSILE, G_POTION, G_DEATH, G_PERCENT,
       G_CTHULHU, G_VAMPIRE, G_SHADOWRUN, G_BLADES, G_APOCALYPSE, G_FATE, G_SAVAGE, G_ALIEN, G_WARHAMMER,
       G_YAHTZEE, G_FARKLE, G_POKER, G_LIAR, G_CRAPS, G_BACKGAMMON, G_MONOPOLY, G_CATAN, G_RISK, G_TOKYO, G_LCR, G_STORY, GAMES };
static const char* GAME_GROUP[3] = { "Dungeons & Dragons", "Other roleplaying", "Board and dice games" };
struct GameDice { int shape, count, look; };
struct Game { const char *key, *name; int group; bool pool, bonus; std::vector<GameDice> d; int light, table; u32 col; const char *props, *help; };   // pool: any number of these dice will do. props: T tower, C cup, Y tray, c candle. key goes into saved files, never change one
static const Game g_game[GAMES] = {
    { "check", "D20 check", 0, 0, 1, { {D20,1,1} }, 1, 1, 0x5A3A24, "c", "Skill checks, saves and attacks. Set your modifier here." },
    { "advantage", "Advantage", 0, 0, 1, { {D20,2,12} }, 0, 1, 0x6A4A30, "c", "Two D20, the higher one counts." },
    { "disadvantage", "Disadvantage", 0, 0, 1, { {D20,2,11} }, 5, 1, 0x3A2418, "c", "Two D20, the lower one counts." },
    { "bless", "Blessed check", 0, 0, 1, { {D20,1,13}, {D4,1,15} }, 1, 1, 0x5A3A24, "c", "A D20 with a D4 on top, for Bless or Guidance." },
    { "attack", "Longsword", 0, 0, 1, { {D20,1,19}, {D8,1,16} }, 0, 1, 0x4A3020, "", "D20 to hit and D8 damage in one throw. The modifier goes on both." },
    { "ability", "Ability score", 0, 0, 0, { {D6,4,0} }, 1, 1, 0x5A3A24, "Tc", "Four D6 without the lowest. Six throws make a hero." },
    { "fireball", "Fireball", 0, 0, 0, { {D6,8,11} }, 5, 6, 0x5A5048, "", "Eight D6 of fire. Half of it if they save." },
    { "missile", "Magic missile", 0, 0, 0, { {D4,3,14} }, 3, 3, 0x0C0A18, "", "Three darts that never miss, a D4 plus 1 each." },
    { "potion", "Healing potion", 0, 0, 0, { {D4,2,16} }, 1, 1, 0x5A3A24, "Cc", "Two D4 plus 2 hit points." },
    { "death", "Death save", 0, 0, 0, { {D20,1,23} }, 0, 2, 0x30303A, "c", "10 or more is a success. It keeps count until three of either." },
    { "percent", "Percentile", 0, 0, 0, { {D100,1,6}, {D10,1,6} }, 0, 4, 0x4A2418, "", "Tens and ones, for loot and wild magic. 00 and 0 is 100." },
    { "cthulhu", "Call of Cthulhu", 1, 0, 0, { {D100,1,17}, {D10,1,17} }, 5, 1, 0x2A1A12, "c", "Roll under your skill. It tells you what skill makes it hard or extreme." },
    { "vampire", "Vampire", 1, 1, 0, { {D10,5,23}, {D10,2,16} }, 0, 2, 0x4A1420, "", "6 or more is a success, two tens are a critical. Red dice are hunger. Add or remove dice freely." },
    { "shadowrun", "Shadowrun", 1, 1, 0, { {D6,10,20} }, 2, 3, 0x0C0A10, "", "5 and 6 are hits, too many ones a glitch. Add or remove dice freely." },
    { "blades", "Blades", 1, 1, 0, { {D6,3,19} }, 0, 4, 0x3A221C, "", "Blades in the Dark: the highest die decides. Add or remove dice freely." },
    { "apocalypse", "Apocalypse World", 1, 0, 1, { {D6,2,4} }, 1, 5, 0x6A5A48, "", "Two D6 plus your stat. 10 hits hard, 7 hits at a price." },
    { "fate", "Fate", 1, 0, 1, { {D6,4,2} }, 0, 1, 0x4A3828, "", "Plus, minus and blank, added to your skill and read off the ladder." },
    { "savage", "Savage Worlds", 1, 0, 1, { {D8,1,15}, {D6,1,16} }, 1, 1, 0x6A4A2C, "", "Your trait die or the red wild die, whichever is better. 4 is a success." },
    { "alien", "Alien", 1, 1, 0, { {D6,5,23}, {D6,2,15} }, 2, 5, 0x30343C, "", "A 6 is a success. A 1 on a yellow stress die means panic. Add or remove dice freely." },
    { "warhammer", "Warhammer", 1, 1, 0, { {D6,10,22} }, 0, 6, 0x5A5A4C, "", "A fistful of D6, counted for every target number. Add or remove dice freely." },
    { "yahtzee", "Yahtzee", 2, 0, 0, { {D6,5,13} }, 0, 0, 0x7A1828, "C", "Reads the best box for the five dice you see." },
    { "farkle", "Farkle", 2, 1, 0, { {D6,6,22} }, 1, 1, 0x5A3A24, "C", "Ones, fives and sets score. Take scored dice off the table and throw the rest." },
    { "poker", "Poker dice", 2, 0, 0, { {D6,5,13} }, 0, 0, 0x0E5A38, "C", "Nine to ace on every die, read as a poker hand." },
    { "liar", "Liar's dice", 2, 1, 0, { {D6,5,22} }, 5, 1, 0x3A2418, "Cc", "Your best honest bid, with ones as wild. Lying is up to you." },
    { "craps", "Craps", 2, 0, 0, { {D6,2,16} }, 0, 0, 0x0E5A38, "", "Remembers the point between throws." },
    { "backgammon", "Backgammon", 2, 0, 0, { {D6,2,13} }, 1, 4, 0x4A2418, "C", "Two dice to move with. Doubles count four times." },
    { "monopoly", "Monopoly", 2, 0, 0, { {D6,2,13} }, 4, 0, 0xA8D8B8, "", "Counts doubles in a row. The third one sends you to jail." },
    { "catan", "Catan", 2, 0, 0, { {D6,1,15}, {D6,1,16} }, 1, 1, 0x7A5230, "", "Watch out for the 7." },
    { "risk", "Risk", 2, 1, 0, { {D6,3,16}, {D6,2,13} }, 0, 2, 0x3A4048, "", "Red attacks, white defends. Take dice away for smaller armies." },
    { "tokyo", "King of Tokyo", 2, 0, 0, { {D6,6,20} }, 2, 3, 0x0C0A10, "", "Points, claws, hearts and energy, already counted." },
    { "lcr", "Left Center Right", 2, 1, 0, { {D6,3,9} }, 0, 0, 0x203A6A, "", "Where your chips go. With fewer than three chips, take dice away." },
    { "story", "Story dice", 2, 0, 0, { {D6,9,3} }, 4, 1, 0x7A5A3C, "", "Nine pictures. Tell a story with all of them." } };
static int gameIndex(const std::string& k) { for (int i = 0; i < GAMES; i++) if (k == g_game[i].key) return i; return -1; }
static const char* gameKey(int i) { return i >= 0 && i < GAMES ? g_game[i].key : ""; }

static SetDef makeGame(int id, const DieDef* mine = nullptr, const SceneDef* room = nullptr) {   // mine, room: keep somebody's own dice look and table
    const Game& g = g_game[id]; SetDef s; s.game = id;
    for (size_t k = 0; k < g.d.size(); k++) for (int i = 0; i < g.d[k].count; i++) { const Preset& p = g_presets[g.d[k].look]; DieDef d = newDie(g.d[k].shape); d.look = p.k; d.font = p.font; if (mine && !k) { d.look = mine->look; d.font = mine->font; d.bold = mine->bold; } if (g.group == 0) for (auto& f : d.face) f.kind = FK_NUMBER; s.d.push_back(d); }
    auto text = [](FaceArt& f, const char* t) { f.kind = FK_TEXT; f.text = t; }; auto sym = [](FaceArt& f, int k) { f.kind = FK_SYMBOL; f.sym = k; };
    for (int i = 0; i < (int)s.d.size(); i++) for (int f = 0; f < (int)s.d[i].face.size(); f++) { FaceArt& a = s.d[i].face[f]; int n = numOf(s.d[i], f);
        if (id == G_FATE) { if (n < 3) text(a, "-"); else if (n < 5) a.kind = FK_BLANK; else text(a, "+"); }
        if (id == G_POKER) { static const char* P[6] = { "9", "10", "J", "Q", "K", "A" }; text(a, P[n - 1]); }
        if (id == G_TOKYO) { a.kind = FK_NUMBER; if (n > 3) sym(a, n == 4 ? 22 : n == 5 ? 2 : 7); }
        if (id == G_LCR) { if (n < 4) sym(a, 11); else text(a, n == 4 ? "L" : n == 5 ? "C" : "R"); }
        if (id == G_STORY) sym(a, (i * 7 + n * 4) % 24); }
    if (room) { s.s = *room; return s; } s.s.lighting(g.light); s.s.table = g.table; s.s.col = g.col;
    for (const char* p = g.props; *p; p++) { if (*p == 'T') s.s.prop.push_back(newProp(PR_TOWER)); if (*p == 'C') s.s.prop.push_back(newProp(PR_CUP)); if (*p == 'Y') s.s.prop.push_back(newProp(PR_TRAY)); if (*p == 'c') { LampDef l = newLamp(LK_CANDLE); l.x = -5.5f; l.z = -5; s.s.lamp.push_back(l); } }   /* the candle stands behind the dice, never in front */ return s;
}
static bool gameFits(const SetDef& s) {   // are the dice this game needs still on the table
    if (s.game < 0 || s.game >= GAMES || s.d.empty()) return false; const Game& g = g_game[s.game]; if (g.pool) { for (auto& d : s.d) if (plainOf(d.shape) != g.d[0].shape) return false; return true; }   /* whatever style they come in */
    size_t k = 0; for (auto& q : g.d) for (int i = 0; i < q.count; i++, k++) if (k >= s.d.size() || plainOf(s.d[k].shape) != q.shape) return false; return k == s.d.size();
}

struct Reading { bool sum = false; int total = 0; std::string big, note; std::vector<u8> out; };   // sum: total means something. out: dice that did not count
// up: the side on top of every die. state: what the game remembers from throw to throw (the point, doubles, death saves)
static Reading readGame(const SetDef& s, const std::vector<int>& up, int bonus, int& state) {
    Reading r; int id = s.game, n = (int)s.d.size(), all = 0, c[7] = {}; const Game& G = g_game[id]; std::vector<int> v(n); r.out.assign(n, 0); auto S = [](int k) { return std::to_string(k); }; auto sg = [](int k) { return (k < 0 ? "" : "+") + std::to_string(k); }; auto many = [&](int k, const char* w, const char* p = nullptr) { return S(k) + " " + (k == 1 ? std::string(w) : p ? std::string(p) : std::string(w) + "s"); };
    for (int i = 0; i < n; i++) { v[i] = numOf(s.d[i], up[i]); if (s.d[i].shape == D100) v[i] *= 10; all += v[i]; if (plainOf(s.d[i].shape) == D6) c[v[i]]++; } auto sum = [&](int t) { r.sum = true; r.total = t; }; auto special = [&](int i) { return G.d.size() > 1 && s.d[i].look.c[K_A] == g_presets[G.d[1].look].k.c[K_A]; };
    static const char* W[13] = { "No", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine", "Ten", "Eleven", "Twelve" }; int most = 0, face = 0, pairs = 0, trips = 0, kinds = 0; for (int f = 1; f < 7; f++) { if (c[f] >= most) { most = c[f]; face = f; } pairs += c[f] == 2; trips += c[f] == 3; kinds += c[f] > 0; }
    auto d20 = [&](int i, int extra, std::string what) { sum(v[i] + extra + bonus); if (v[i] == 20) r.big = "Natural 20!"; else if (v[i] == 1) r.big = "Natural 1"; if (!r.big.empty()) r.note = "Total " + S(r.total); else if (extra || bonus) r.note = S(v[i]) + (extra ? " +" + S(extra) : "") + (bonus ? " " + sg(bonus) : ""); if (!what.empty()) r.note += (r.note.empty() ? "" : ", ") + what; };
    switch (id) {
    case G_CHECK: d20(0, 0, ""); break;
    case G_ADV: case G_DIS: { int k = (id == G_ADV ? v[1] > v[0] : v[1] < v[0]) ? 1 : 0; r.out[1 - k] = 1; d20(k, 0, "the other one shows " + S(v[1 - k])); break; }
    case G_BLESS: d20(0, v[1], ""); break;
    case G_ATTACK: if (v[0] == 20) { r.big = "Critical hit!"; r.note = S(v[1] + bonus) + " damage, throw the D8 once more and add it"; } else if (v[0] == 1) { r.big = "Missed"; r.note = "Natural 1"; r.out[1] = 1; } else r.big = S(v[0] + bonus) + " to hit, " + S(std::max(0, v[1] + bonus)) + " damage"; break;
    case G_ABILITY: { int k = 0; for (int i = 1; i < n; i++) if (v[i] < v[k]) k = i; r.out[k] = 1; sum(all - v[k]); r.note = "Modifier " + sg(r.total / 2 - 5); break; }
    case G_FIREBALL: sum(all); r.big = S(all) + " fire damage"; r.note = S(all / 2) + " if they save"; break;
    case G_MISSILE: sum(all + 3); r.big = S(all + 3) + " force damage"; r.note = "Darts of " + S(v[0] + 1) + ", " + S(v[1] + 1) + " and " + S(v[2] + 1); break;
    case G_POTION: sum(all + 2); r.big = S(all + 2) + " hit points back"; r.note = S(v[0]) + " +" + S(v[1]) + " +2"; break;
    case G_DEATH: { int ok = state / 10, no = state % 10; if (v[0] == 20) { r.big = "Back on your feet!"; r.note = "Natural 20, you regain 1 hit point"; state = 0; break; } if (v[0] >= 10) ok++; else no += v[0] == 1 ? 2 : 1; r.big = ok >= 3 ? "Stable" : no >= 3 ? "Dead" : v[0] >= 10 ? "Success" : v[0] == 1 ? "Two failures at once" : "Failure"; r.note = many(std::min(ok, 3), "success", "successes") + ", " + many(std::min(no, 3), "failure"); state = ok >= 3 || no >= 3 ? 0 : ok * 10 + no; break; }
    case G_PERCENT: sum(all ? all : 100); r.big = S(r.total); break;
    case G_CTHULHU: { int t = all ? all : 100; sum(t); r.big = t == 1 ? "Critical success!" : t == 100 ? "Fumble!" : S(t); if (t > 95 && t < 100) r.note = "A fumble if your skill is below 50"; else if (t > 1 && t <= 95) { r.note = "Regular from skill " + S(t); if (t * 2 < 100) r.note += ", hard from " + S(t * 2); if (t * 5 < 100) r.note += ", extreme from " + S(t * 5); } break; }
    case G_VAMPIRE: { int k = 0, tens = 0, h10 = 0, h1 = 0; for (int i = 0; i < n; i++) { int q = v[i] ? v[i] : 10; if (q >= 6) k++; else r.out[i] = 1; tens += q == 10; if (special(i)) { h10 += q == 10; h1 += q == 1; } } k += tens / 2 * 2; r.big = k ? many(k, "success", "successes") : "Failure"; if (tens > 1) r.note = h10 ? "Messy critical" : "Critical"; else if (h1) r.note = k ? "Bestial failure if that is not enough" : "Bestial failure"; break; }
    case G_SHADOWRUN: { int k = c[5] + c[6]; for (int i = 0; i < n; i++) r.out[i] = v[i] < 5; r.big = many(k, "hit"); if (c[1] * 2 > n) r.note = k ? "And a glitch" : "Critical glitch!"; break; }
    case G_BLADES: { int hi = 0; for (int i = 0; i < n; i++) if (v[i] > v[hi]) hi = i; for (int i = 0; i < n; i++) r.out[i] = i != hi && !(v[i] == 6); r.big = c[6] > 1 ? "Critical!" : v[hi] == 6 ? "Full success" : v[hi] > 3 ? "Partial success" : "It goes badly"; r.note = "Highest die " + S(v[hi]); break; }
    case G_APOCALYPSE: { int t = all + bonus; sum(t); r.big = t >= 10 ? "Strong hit, " : t >= 7 ? "Weak hit, " : "Miss, "; r.big += S(t); break; }
    case G_FATE: { int t = 0; for (int i = 0; i < n; i++) { t += v[i] > 4 ? 1 : v[i] < 3 ? -1 : 0; r.out[i] = v[i] == 3 || v[i] == 4; } int q = t + bonus; static const char* L[13] = { "Catastrophic", "Horrifying", "Terrible", "Poor", "Mediocre", "Average", "Fair", "Good", "Great", "Superb", "Fantastic", "Epic", "Legendary" }; sum(q); r.big = (q ? sg(q) : "0") + std::string(q > 8 ? " Beyond legendary" : q < -4 ? " Beyond catastrophic" : std::string(" ") + L[q + 4]); if (bonus) r.note = "Dice " + (t ? sg(t) : "0") + ", skill " + sg(bonus); break; }
    case G_SAVAGE: { int k = v[1] > v[0] ? 1 : 0, t = v[k] + bonus; r.out[1 - k] = 1; sum(t); int up_ = (t - 4) / 4; if (v[0] == 1 && v[1] == 1) { r.big = "Critical failure!"; r.note = "Snake eyes"; r.out[1] = 0; break; } r.big = t < 4 ? "Failure, " + S(t) : t < 8 ? "Success, " + S(t) : "Success, " + many(up_, "raise"); bool a = v[0] == 8, b = v[1] == 6; if (a || b) r.note = std::string("Ace! Throw the ") + (a && b ? "dice" : a ? "D8" : "D6") + " again and add " + (a && b ? "them" : "it"); break; }
    case G_ALIEN: { int p = 0; for (int i = 0; i < n; i++) { p += special(i) && v[i] == 1; r.out[i] = v[i] != 6 && !(special(i) && v[i] == 1); } r.big = c[6] ? many(c[6], "success", "successes") : "Failure"; if (p) r.note = "Panic! Make a panic roll"; break; }
    case G_WARHAMMER: { int t = 0; std::string q; for (int f = 6; f > 1; f--) { t += c[f]; q = S(f) + (f < 6 ? "+: " : ": ") + S(t) + (q.empty() ? "" : "   ") + q; if (f == 4) r.big = S(t) + " of " + S(n) + " on 4+"; } r.note = q; break; }
    case G_YAHTZEE: { int run = 0, best = 0; for (int f = 1; f < 7; f++) { run = c[f] ? run + 1 : 0; best = std::max(best, run); } int p = most == 5 ? 50 : best == 5 ? 40 : most == 3 && pairs ? 25 : best == 4 ? 30 : all; if (most == 3 && pairs) best = 0; r.big = most == 5 ? "Yahtzee!" : best == 5 ? "Large straight" : best == 4 ? "Small straight" : most == 4 ? "Four of a kind" : most == 3 && pairs ? "Full house" : most == 3 ? "Three of a kind" : "Chance"; sum(p); r.note = S(p) + " points"; break; }
    case G_FARKLE: { int p = 0; if (n == 6 && kinds == 6) { p = 1500; r.note = "A straight"; } else if (n == 6 && trips == 2) { p = 2500; r.note = "Two triplets"; } else if (n == 6 && (pairs == 3 || (most == 4 && pairs == 1))) { p = 1500; r.note = "Three pairs"; if (most == 4) r.note = "Four of a kind and a pair"; } else { bool use[7] = {}; for (int f = 1; f < 7; f++) { int k = c[f]; if (k > 2) { p += k >= 6 ? 3000 : k == 5 ? 2000 : k == 4 ? 1000 : f == 1 ? 300 : f * 100; use[f] = true; } else if (f == 1 || f == 5) { p += k * (f == 1 ? 100 : 50); use[f] = k > 0; } } int k = 0; for (int i = 0; i < n; i++) { r.out[i] = !use[v[i]]; k += use[v[i]]; } if (p) r.note = k == n ? "Hot dice! Throw them all again" : many(n - k, "die", "dice") + " left to throw"; } if (p && r.note[0] != 'H' && r.note.find("left") == std::string::npos) r.note += ", hot dice"; sum(p); r.big = p ? S(p) + " points" : "Farkle!"; if (!p) r.note = "Nothing scores"; break; }
    case G_POKER: { static const char* P[7] = { "", "nines", "tens", "jacks", "queens", "kings", "aces" }; bool st = kinds == 5 && (!c[1] || !c[6]); int p2 = 0; for (int f = 1; f < 7; f++) if (c[f] == 2 && f != face) p2 = f; int hi = 0; for (int f = 1; f < 7; f++) if (c[f]) hi = f; if (most > 1) for (int i = 0; i < n; i++) r.out[i] = c[v[i]] < 2; r.big = most == 5 ? "Five of a kind" : most == 4 ? "Four of a kind" : most == 3 && pairs ? "Full house" : st ? "Straight" : most == 3 ? "Three of a kind" : pairs == 2 ? "Two pairs" : pairs ? "One pair" : "Nothing"; r.note = most > 1 ? std::string(P[face]) + (p2 ? std::string(most == 3 ? " full of " : " and ") + P[p2] : "") : st ? (hi == 6 ? "Up to the ace" : "Up to the king") : "Ace high"; r.note[0] = (char)toupper(r.note[0]); break; }
    case G_LIAR: { int k = 0, f = 6; for (int q = 2; q < 7; q++) if (c[q] + c[1] >= k) { k = c[q] + c[1]; f = q; } for (int i = 0; i < n; i++) r.out[i] = v[i] != f && v[i] != 1; r.big = std::string(W[std::min(k, 12)]) + " " + S(f) + (k == 1 ? "" : "s"); r.note = c[1] ? "Counting " + many(c[1], "wild one") : "No wild ones"; break; }
    case G_CRAPS: { sum(all); if (!state) { bool win = all == 7 || all == 11, lose = all < 4 || all == 12; r.big = win ? "Natural " + S(all) + ", you win" : lose ? "Craps, " + S(all) : "The point is " + S(all); if (!win && !lose) { state = all; r.note = "Throw it again before a 7"; } } else if (all == state) { r.big = "You made the point!"; r.note = "Another " + S(all); state = 0; } else if (all == 7) { r.big = "Seven out"; r.note = "The point was " + S(state); state = 0; } else { r.big = S(all); r.note = "The point is still " + S(state); } break; }
    case G_BACKGAMMON: r.big = v[0] == v[1] ? "Double " + S(v[0]) : S(std::max(v[0], v[1])) + " and " + S(std::min(v[0], v[1])); if (v[0] == v[1]) r.note = "Move " + S(v[0]) + " four times"; break;
    case G_MONOPOLY: sum(all); if (v[0] != v[1]) { state = 0; r.big = "Move " + S(all); } else if (++state >= 3) { state = 0; r.big = "Go to jail"; r.note = "Three doubles in a row"; } else { r.big = "Move " + S(all); r.note = state == 1 ? "Doubles, throw again" : "Doubles twice, throw again carefully"; } break;
    case G_CATAN: sum(all); r.big = all == 7 ? "The robber!" : S(all); r.note = all == 7 ? "More than seven cards? Drop half" : all == 6 || all == 8 ? "One of the red numbers" : ""; break;
    case G_RISK: { std::vector<int> a, d; for (int i = 0; i < n; i++) (special(i) ? d : a).push_back(v[i]); if (a.empty() || d.empty()) { r.big = a.empty() ? "Nobody attacks" : "Nobody defends"; r.note = "It takes red and white dice"; break; } std::sort(a.rbegin(), a.rend()); std::sort(d.rbegin(), d.rend()); int la = 0, ld = 0; for (size_t i = 0; i < std::min(a.size(), d.size()) && i < 2; i++) (a[i] > d[i] ? ld : la)++; r.big = !la ? "Attack succeeds" : !ld ? "Defense holds" : "One lost each"; r.note = !la ? "Defender loses " + S(ld) : !ld ? "Attacker loses " + S(la) : ""; break; }
    case G_TOKYO: { int p = 0; for (int f = 1; f < 4; f++) if (c[f] > 2) p += f + c[f] - 3; for (int i = 0; i < n; i++) r.out[i] = v[i] < 4 && c[v[i]] < 3; std::string t; auto add = [&](int k, const char* w, const char* m) { if (k) t += (t.empty() ? "" : ", ") + many(k, w, m); }; add(p, "point", "points"); add(c[4], "claw", "claws"); add(c[5], "heart", "hearts"); add(c[6], "energy", "energy"); r.big = t.empty() ? "Nothing at all" : t; break; }
    case G_LCR: { std::string t; auto add = [&](int k, const char* w) { if (k) t += (t.empty() ? "" : ", ") + S(k) + " " + w; }; add(c[4], "left"); add(c[5], "center"); add(c[6], "right"); r.big = t.empty() ? "Keep them all" : t; for (int i = 0; i < n; i++) r.out[i] = v[i] < 4; break; }
    case G_STORY: r.big = "Once upon a time"; for (int i = 0; i < n; i++) r.note += (i ? ", " : "") + faceName(s.d[i], up[i]); break;
    }
    return r;
}
