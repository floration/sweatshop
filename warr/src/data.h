// data.h - eras, units, command cards and the famous battles. Everything the war is made of.
#pragma once
#include "base.h"

enum Era { E_STONE, E_BRONZE, E_CLASSICAL, E_MEDIEVAL, E_GUNPOWDER, E_GREATWAR, E_WW2, E_MODERN, E_FUTURE, NERAS };
struct EraInfo {
    const char* name; const char* when; const char* comms;   // how orders travel
    float courierSpeed, baseDelay; bool physical;            // physical couriers can be intercepted
    int tableStyle;                                          // 0 hide & pebbles, 1 parchment & carved blocks, 2 paper & painted blocks, 3 hologram
    const char* blurb;
};
static const EraInfo ERAS[NERAS] = {
    { "STONE AGE", "c. 10000 BC", "runners and drums", 7.0f, 1.5f, true, 0, "Tribes fight with clubs, fire-hardened spears and slings. Hounds run ahead and mammoths are ridden into the fray. Orders go by runner." },
    { "BRONZE AGE", "c. 1300 BC", "runners and horns", 8.0f, 1.2f, true, 1, "Bronze spears and shields, composite bows and the first war chariots: the fastest thing on any field." },
    { "CLASSICAL", "c. 300 BC", "mounted messengers", 12.0f, 1.0f, true, 1, "The phalanx and the legion. Heavy cavalry, war elephants, and torsion catapults that throw stones over the lines." },
    { "MEDIEVAL", "c. 1350", "riders and banners", 12.0f, 0.9f, true, 1, "Armoured knights, pike squares, longbows and crossbows. The trebuchet hurls boulders a long way." },
    { "GUNPOWDER", "c. 1810", "aides-de-camp on horseback", 14.0f, 0.8f, true, 2, "Lines of muskets, cuirassiers, rifled skirmishers and field cannon. Smoke hangs over everything." },
    { "GREAT WAR", "1916", "field telephones and runners", 16.0f, 2.0f, true, 2, "Machine guns and barbed wire. Artillery rules the field; the first tanks crawl over the craters and the first aeroplanes circle." },
    { "WORLD WAR", "1943", "radio", 0, 1.2f, false, 2, "Tank against tank, howitzers, bazookas, dive bombers and fighters. Orders go out over the radio." },
    { "MODERN", "2005", "encrypted datalink", 0, 0.5f, false, 2, "Main battle tanks with thermal sights, guided missiles, rocket artillery and attack helicopters." },
    { "FUTURE", "2150", "neural link", 0, 0.1f, false, 3, "Powered exosuits, hover tanks, walking mechs, drone swarms and railguns that fire from beyond the horizon." },
};

enum Cls { C_INF, C_PIKE, C_RANGED, C_CAV, C_SIEGE, C_ARMOR, C_AIR, C_HQ, NCLS };
static const char* CLS_NAME[NCLS] = { "INFANTRY", "SPEARS/PIKES", "MISSILE", "CAVALRY", "ARTILLERY", "ARMOUR", "AIR", "HEADQUARTERS" };
enum Model { M_HUMAN, M_HORSE, M_HOUND, M_MAMMOTH, M_ELEPHANT, M_CHARIOT, M_CATAPULT, M_TREBUCHET, M_CANNON, M_FIELDGUN, M_HOWITZER, M_AAGUN, M_MLRS, M_RAILGUN,
    M_TANK1, M_TANK2, M_MBT, M_IFV, M_HOVER, M_MECH, M_BIPLANE, M_PROP, M_STUKA, M_HELI, M_DRONE, M_COMMAND, NMODELS };
enum Helm { H_NONE, H_HAIR, H_FUR, H_BRONZE, H_CREST, H_GREAT, H_KETTLE, H_SHAKO, H_BICORNE, H_BRODIE, H_STAHL, H_MODERN, H_VISOR, H_CROWN, H_FEATHER };
enum Weap { W_NONE, W_CLUB, W_SPEAR, W_SLING, W_BOW, W_SWORD, W_AXE, W_PIKE, W_XBOW, W_MUSKET, W_RIFLE, W_MG, W_RPG, W_LASER, W_STAFF, W_LANCE, W_SMG, W_BANNER };
enum Shield { S_NONE, S_ROUND, S_TOWER, S_KITE, S_HIDE, S_PAVISE };
enum Proj { P_NONE, P_STONE, P_ARROW, P_BOLT, P_JAVELIN, P_BULLET, P_BALL, P_SHELL, P_ROCKET, P_LASER, P_PLASMA, P_BOULDER, P_BOMB, P_FIRE, P_RAIL };
enum Flags {
    F_SHIELD = 1, F_INDIRECT = 2, F_AA = 4, F_AAONLY = 8, F_CHARGE = 16, F_FEAR = 32, F_HOVER = 64, F_FIREMOVE = 128, F_LOOSE = 256, F_INSPIRE = 512,
    F_SUPPRESS = 1024, F_KAMIKAZE = 2048, F_HELI = 4096, F_VEHICLE = 8192, F_BEAST = 16384, F_SETUP = 32768, F_GUIDED = 65536, F_TRAMPLE = 131072
};

struct UnitDef {
    const char* name; const char* blurb; int era, cls, count, cost;
    float hp; int armor; float speed;
    float range, dmg; int ap; float rof, acc, splash; int proj, burst;
    float melee, reach; int bonusMask; float bonusMul;
    float sight, minRange; u32 flags;
    int model; vec3 col, trim; int helm, weap, shield; float size;
    UnitDef& stat(float h, int ar, float sp) { hp = h; armor = ar; speed = sp; return *this; }
    UnitDef& gun(float r, float d, int a, float rf, float ac, float spl, int pj, int bu = 1) { range = r; dmg = d; ap = a; rof = rf; acc = ac; splash = spl; proj = pj; burst = bu; return *this; }
    UnitDef& mel(float d, float rch, int a = -1) { melee = d; reach = rch; if (range <= 0) { ap = a < 0 ? 1 : a; } return *this; }
    UnitDef& vs(int mask, float mul) { bonusMask = mask; bonusMul = mul; return *this; }
    UnitDef& fl(u32 f) { flags |= f; return *this; }
    UnitDef& see(float s) { sight = s; return *this; }
    UnitDef& minr(float m) { minRange = m; return *this; }
    UnitDef& look(int m, u32 c, u32 t, int h, int w, int s, float sz = 1) { model = m; col = hex(c); trim = hex(t); helm = h; weap = w; shield = s; size = sz; return *this; }
    UnitDef& about(const char* b) { blurb = b; return *this; }
};
static std::vector<UnitDef> UNITS;
#define CB(c) (1 << (c))
static UnitDef& addUnit(int era, int cls, const char* name, int count, int cost) {
    UnitDef u; memset(&u, 0, sizeof u); u.era = era; u.cls = cls; u.name = name; u.count = count; u.cost = cost; u.hp = 10; u.speed = 3; u.reach = 1.4f; u.melee = 2; u.ap = 0; u.acc = 0.5f; u.rof = 1; u.burst = 1;
    u.sight = 55; u.bonusMul = 1; u.size = 1; u.blurb = ""; u.col = V(0.5f, 0.5f, 0.5f); u.trim = u.col; UNITS.push_back(u); return UNITS.back();
}
static int unitByName(const char* n) { for (size_t i = 0; i < UNITS.size(); i++) if (!strcmp(UNITS[i].name, n)) return (int)i; return -1; }

static void initUnits() {
    UNITS.clear(); UNITS.reserve(96);
    // ---- every era has a headquarters: the general and their guard. Lose it and the army falters.
    const char* hqn[NERAS] = { "CHIEFTAIN", "KING'S GUARD", "STRATEGOS", "LORD'S RETINUE", "MARSHAL'S STAFF", "BRIGADE HQ", "COMMAND POST", "COMMAND VEHICLE", "COMMAND NODE" };
    for (int e = 0; e < NERAS; e++) {
        UnitDef& u = addUnit(e, C_HQ, hqn[e], 6, 0); u.stat(16 + e * 4, e >= 7 ? 1 : 0, 3.2f).mel(4 + e, 1.4f).see(70).fl(F_INSPIRE).about("The general. Orders go out from here. If it falls, every regiment loses heart and orders travel slower.");
        static const int hh[NERAS] = { H_CROWN, H_CREST, H_CREST, H_CROWN, H_BICORNE, H_BRODIE, H_STAHL, H_MODERN, H_VISOR };
        static const int ww[NERAS] = { W_BANNER, W_BANNER, W_BANNER, W_BANNER, W_BANNER, W_BANNER, W_SMG, W_RIFLE, W_LASER };
        if (e >= 7) u.look(M_COMMAND, 0x5a6248, 0x30382a, H_MODERN, W_NONE, S_NONE, 1.0f).stat(220, 2, 5).gun(50, 6, 2, 2, 0.5f, 0, P_BULLET).fl(F_VEHICLE | F_FIREMOVE), u.count = 2;
        else u.look(M_HUMAN, 0xc8a040, 0x80202a, hh[e], ww[e], e < 4 ? S_ROUND : S_NONE);
        if (e >= 4 && e < 7) u.gun(30, 5, 2, 0.4f, 0.4f, 0, P_BULLET);
    }
    // ---- STONE AGE
    addUnit(E_STONE, C_INF, "CLUBMEN", 24, 60).stat(10, 0, 3.4f).mel(3, 1.4f, 0).look(M_HUMAN, 0x8a5a3a, 0x5a3a20, H_HAIR, W_CLUB, S_NONE).about("Hunters with heavy clubs. Cheap and many.");
    addUnit(E_STONE, C_PIKE, "SPEAR HUNTERS", 24, 70).stat(9, 0, 3.3f).mel(3, 2.2f, 1).vs(CB(C_CAV) | CB(C_ARMOR), 2.5f).look(M_HUMAN, 0x9a6a40, 0x6a4a2a, H_FUR, W_SPEAR, S_HIDE).about("Long fire-hardened spears. Deadly to hounds and mammoths.");
    addUnit(E_STONE, C_RANGED, "SLINGERS", 18, 70).stat(7, 0, 3.5f).gun(28, 2.2f, 0, 0.5f, 0.45f, 0, P_STONE).mel(1.5f, 1.2f).look(M_HUMAN, 0xa07850, 0x604028, H_HAIR, W_SLING, S_NONE).about("River stones whirled from slings. Weak, but they never stop.");
    addUnit(E_STONE, C_CAV, "WAR HOUNDS", 16, 80).stat(6, 0, 7.5f).mel(2.5f, 1.2f, 0).fl(F_CHARGE | F_BEAST).vs(CB(C_RANGED), 1.8f).look(M_HOUND, 0x6a5a4a, 0x3a3028, H_NONE, W_NONE, S_NONE).about("Half-wild dogs loosed on the enemy's flanks. Fast, savage against slingers.");
    addUnit(E_STONE, C_ARMOR, "MAMMOTH RIDERS", 3, 160).stat(170, 1, 3.8f).mel(14, 2.6f, 1).fl(F_FEAR | F_TRAMPLE | F_BEAST | F_CHARGE).vs(CB(C_INF) | CB(C_RANGED), 1.4f).look(M_MAMMOTH, 0x5a4030, 0x8a6a4a, H_FUR, W_SPEAR, S_NONE).about("Tamed mammoths with spearmen on their backs. They trample whole lines and terrify the rest.");
    addUnit(E_STONE, C_INF, "SHAMANS", 6, 60).stat(8, 0, 3.2f).mel(1.5f, 1.2f, 0).fl(F_INSPIRE).see(70).look(M_HUMAN, 0x605048, 0xd0c0a0, H_FEATHER, W_STAFF, S_NONE).about("Painted elders with drums and bone staffs. Nearby regiments hold their nerve.");
    // ---- BRONZE AGE
    addUnit(E_BRONZE, C_PIKE, "SPEARMEN", 24, 80).stat(11, 0, 3.0f).mel(3.5f, 2.2f, 1).vs(CB(C_CAV) | CB(C_ARMOR), 2.5f).fl(F_SHIELD).look(M_HUMAN, 0xd8c8a0, 0xb08030, H_BRONZE, W_SPEAR, S_ROUND).about("Bronze-tipped spears behind a wall of shields. Chariots break on them.");
    addUnit(E_BRONZE, C_INF, "AXEMEN", 24, 80).stat(12, 0, 3.2f).mel(4.5f, 1.4f, 1).vs(CB(C_PIKE), 1.4f).look(M_HUMAN, 0xc0a070, 0x9a6a30, H_BRONZE, W_AXE, S_NONE).about("Shock troops with bronze crescent axes. They chop into spear walls.");
    addUnit(E_BRONZE, C_RANGED, "COMPOSITE ARCHERS", 18, 90).stat(8, 0, 3.4f).gun(40, 3, 0, 0.5f, 0.5f, 0, P_ARROW).mel(1.5f, 1.2f).look(M_HUMAN, 0xe0d0b0, 0x806030, H_NONE, W_BOW, S_NONE).about("Bows of horn, wood and sinew that outrange everything else of the age.");
    addUnit(E_BRONZE, C_CAV, "WAR CHARIOTS", 8, 130).stat(36, 1, 8.5f).gun(32, 3, 0, 0.6f, 0.45f, 0, P_ARROW).mel(5, 1.8f, 1).fl(F_FIREMOVE | F_CHARGE | F_VEHICLE).vs(CB(C_RANGED) | CB(C_INF), 1.5f).look(M_CHARIOT, 0xb08040, 0xe0c060, H_BRONZE, W_BOW, S_NONE).about("Two horses, a driver and an archer. They shoot on the move and ride down the unwary.");
    addUnit(E_BRONZE, C_INF, "JAVELINEERS", 18, 75).stat(9, 0, 3.6f).gun(22, 4.5f, 1, 0.35f, 0.5f, 0, P_JAVELIN).mel(2.5f, 1.4f).fl(F_LOOSE).vs(CB(C_CAV), 1.5f).look(M_HUMAN, 0xd0b890, 0x8a5a2a, H_HAIR, W_SPEAR, S_ROUND).about("Light skirmishers with a bundle of throwing spears. Good against chariots.");
    // ---- CLASSICAL
    addUnit(E_CLASSICAL, C_PIKE, "HOPLITE PHALANX", 30, 115).stat(13, 1, 2.7f).mel(4, 2.6f, 1).vs(CB(C_CAV) | CB(C_ARMOR), 2.5f).fl(F_SHIELD).look(M_HUMAN, 0xc04030, 0xd8b050, H_CREST, W_SPEAR, S_ROUND).about("Bronze-armoured citizens shoulder to shoulder. Nearly unbreakable from the front.");
    addUnit(E_CLASSICAL, C_INF, "LEGIONARIES", 28, 115).stat(13, 1, 3.1f).gun(12, 6, 1, 0.1f, 0.5f, 0, P_JAVELIN).mel(5, 1.4f, 1).fl(F_SHIELD).look(M_HUMAN, 0xb02828, 0xc8a040, H_CREST, W_SWORD, S_TOWER).about("Throw pila, then close with the short sword behind big curved shields.");
    addUnit(E_CLASSICAL, C_RANGED, "ARCHERS", 20, 85).stat(8, 0, 3.4f).gun(40, 3, 0, 0.5f, 0.5f, 0, P_ARROW).mel(1.5f, 1.2f).look(M_HUMAN, 0x70905a, 0x4a3a2a, H_NONE, W_BOW, S_NONE).about("Massed bowmen. Arrows fall in sheets.");
    addUnit(E_CLASSICAL, C_CAV, "COMPANION CAVALRY", 14, 140).stat(22, 1, 9).mel(6, 1.8f, 1).fl(F_CHARGE).vs(CB(C_RANGED) | CB(C_SIEGE), 2.0f).look(M_HORSE, 0xa03030, 0xe0c060, H_CREST, W_LANCE, S_NONE).about("Heavy horsemen with long lances. The hammer that smashes a line pinned by the anvil.");
    addUnit(E_CLASSICAL, C_ARMOR, "WAR ELEPHANTS", 4, 180).stat(170, 2, 4.6f).mel(16, 2.8f, 2).fl(F_FEAR | F_TRAMPLE | F_BEAST | F_CHARGE).vs(CB(C_INF) | CB(C_CAV), 1.4f).look(M_ELEPHANT, 0x8a8a90, 0xc04030, H_NONE, W_SPEAR, S_NONE).about("Towers of muscle and tusk. Horses panic at the smell of them.");
    addUnit(E_CLASSICAL, C_SIEGE, "ONAGERS", 3, 130).stat(26, 0, 2.2f).gun(95, 16, 2, 0.16f, 0.55f, 3, P_BOULDER).minr(22).mel(1, 1.2f).fl(F_INDIRECT | F_VEHICLE | F_SETUP).look(M_CATAPULT, 0x8a6a40, 0x5a4028, H_NONE, W_NONE, S_NONE).about("Torsion catapults that lob stones over your own lines into theirs.");
    // ---- MEDIEVAL
    addUnit(E_MEDIEVAL, C_INF, "MEN-AT-ARMS", 24, 130).stat(16, 2, 2.9f).mel(6, 1.4f, 2).fl(F_SHIELD).look(M_HUMAN, 0x9aa0a8, 0x2a4a8a, H_KETTLE, W_SWORD, S_KITE).about("Professional soldiers in mail and plate. Arrows glance off them.");
    addUnit(E_MEDIEVAL, C_PIKE, "PIKEMEN", 28, 100).stat(12, 1, 2.8f).mel(4, 3.0f, 1).vs(CB(C_CAV) | CB(C_ARMOR), 3.0f).look(M_HUMAN, 0x8a7050, 0x3a5a3a, H_KETTLE, W_PIKE, S_NONE).about("Five-metre pikes in a hedgehog. Knights do not charge them twice.");
    addUnit(E_MEDIEVAL, C_RANGED, "LONGBOWMEN", 22, 110).stat(9, 0, 3.3f).gun(52, 4, 1, 0.45f, 0.5f, 0, P_ARROW).mel(2, 1.3f).look(M_HUMAN, 0x5a7040, 0xa08050, H_NONE, W_BOW, S_NONE).about("Yeomen who practised every Sunday. Long range and a fast rate of shot.");
    addUnit(E_MEDIEVAL, C_RANGED, "CROSSBOWMEN", 20, 110).stat(10, 1, 3.0f).gun(42, 7, 2, 0.2f, 0.65f, 0, P_BOLT).mel(2, 1.3f).fl(F_SHIELD).look(M_HUMAN, 0xa04040, 0xd0d0d0, H_KETTLE, W_XBOW, S_PAVISE).about("Steel bolts that punch through plate. Slow to reload behind their pavises.");
    addUnit(E_MEDIEVAL, C_CAV, "MOUNTED KNIGHTS", 14, 180).stat(30, 2, 8).mel(9, 2.0f, 2).fl(F_CHARGE).vs(CB(C_RANGED) | CB(C_INF) | CB(C_SIEGE), 1.6f).look(M_HORSE, 0xc8c8d0, 0xb02020, H_GREAT, W_LANCE, S_KITE).about("Armoured nobles on destriers. A charge into the flank ends battles.");
    addUnit(E_MEDIEVAL, C_SIEGE, "TREBUCHETS", 2, 140).stat(55, 0, 1.6f).gun(120, 26, 3, 0.09f, 0.5f, 4, P_BOULDER).minr(30).mel(1, 1.2f).fl(F_INDIRECT | F_VEHICLE | F_SETUP).look(M_TREBUCHET, 0x7a5a38, 0x4a3420, H_NONE, W_NONE, S_NONE).about("Counterweight siege engines. Slow, but a boulder from one flattens a file of men.");
    // ---- GUNPOWDER
    addUnit(E_GUNPOWDER, C_INF, "LINE INFANTRY", 30, 120).stat(10, 0, 3.0f).gun(32, 6, 2, 0.25f, 0.3f, 0, P_BULLET).mel(3.5f, 1.6f, 1).look(M_HUMAN, 0x2a3a8a, 0xe0e0e0, H_SHAKO, W_MUSKET, S_NONE).about("Smoothbore muskets fired by volley, then the bayonet.");
    addUnit(E_GUNPOWDER, C_INF, "GRENADIERS", 24, 145).stat(13, 0, 3.1f).gun(28, 7, 2, 0.25f, 0.35f, 0.8f, P_BULLET).mel(5, 1.6f, 1).vs(CB(C_INF), 1.25f).look(M_HUMAN, 0x1a2a6a, 0xc03030, H_BICORNE, W_MUSKET, S_NONE).about("The biggest, steadiest men of the army. They hold when others run.");
    addUnit(E_GUNPOWDER, C_RANGED, "RIFLEMEN", 14, 120).stat(9, 0, 3.6f).gun(52, 8, 2, 0.2f, 0.6f, 0, P_BULLET).mel(2, 1.3f).fl(F_LOOSE).see(70).vs(CB(C_SIEGE) | CB(C_HQ), 2.0f).look(M_HUMAN, 0x2a4a2a, 0x101010, H_SHAKO, W_RIFLE, S_NONE).about("Green-jacketed sharpshooters in loose order. They pick off officers and gunners.");
    addUnit(E_GUNPOWDER, C_CAV, "CUIRASSIERS", 16, 160).stat(26, 1, 9).mel(8, 1.8f, 2).fl(F_CHARGE).vs(CB(C_SIEGE) | CB(C_RANGED), 2.0f).look(M_HORSE, 0xd0d0d8, 0x1a2a6a, H_BRODIE, W_SWORD, S_NONE).about("Heavy cavalry in steel breastplates. Catch infantry out of square and they are gone.");
    addUnit(E_GUNPOWDER, C_CAV, "DRAGOONS", 16, 130).stat(18, 0, 8.5f).gun(26, 5, 2, 0.25f, 0.3f, 0, P_BULLET).mel(5, 1.8f, 1).fl(F_CHARGE).vs(CB(C_SIEGE), 1.6f).look(M_HORSE, 0x2a6a3a, 0xe0c040, H_KETTLE, W_MUSKET, S_NONE).about("Mounted infantry with carbines. Fast, flexible, and good at hunting guns.");
    addUnit(E_GUNPOWDER, C_SIEGE, "FIELD CANNON", 4, 150).stat(30, 0, 2.4f).gun(105, 18, 4, 0.18f, 0.55f, 2.5f, P_BALL).mel(1, 1.2f).fl(F_VEHICLE | F_SETUP).look(M_CANNON, 0x4a4a4a, 0x6a4a2a, H_NONE, W_NONE, S_NONE).about("Twelve-pounders firing roundshot that bounces through the ranks.");
    // ---- GREAT WAR
    addUnit(E_GREATWAR, C_INF, "RIFLEMEN '16", 26, 100).stat(10, 0, 3.0f).gun(48, 7, 2, 0.45f, 0.35f, 0, P_BULLET).mel(3, 1.6f, 1).look(M_HUMAN, 0x6a6a40, 0x4a4a30, H_BRODIE, W_RIFLE, S_NONE).about("Bolt-action rifles and bayonets. They go over the top when ordered.");
    addUnit(E_GREATWAR, C_RANGED, "MACHINE GUN TEAM", 6, 140).stat(10, 0, 2.2f).gun(58, 4, 2, 5, 0.14f, 0, P_BULLET).mel(1.5f, 1.3f).fl(F_SUPPRESS | F_SETUP | F_AA).vs(CB(C_INF) | CB(C_CAV) | CB(C_PIKE), 1.5f).look(M_HUMAN, 0x6a6a40, 0x303030, H_STAHL, W_MG, S_NONE).about("Six hundred rounds a minute. Cuts down advancing infantry and pins the rest.");
    addUnit(E_GREATWAR, C_INF, "STORMTROOPERS", 18, 135).stat(11, 0, 3.8f).gun(26, 6, 2, 0.8f, 0.35f, 1.2f, P_BULLET).mel(4, 1.4f, 1).fl(F_LOOSE).vs(CB(C_RANGED), 1.5f).look(M_HUMAN, 0x5a5a4a, 0x303030, H_STAHL, W_SMG, S_NONE).about("Infiltration troops with grenades and submachine guns. They rush strongpoints.");
    addUnit(E_GREATWAR, C_ARMOR, "LANDSHIPS", 3, 220).stat(200, 3, 2.2f).gun(42, 15, 4, 0.35f, 0.45f, 1.5f, P_SHELL).mel(6, 2.5f, 2).fl(F_VEHICLE | F_FIREMOVE | F_FEAR | F_TRAMPLE).look(M_TANK1, 0x6a6a50, 0x4a4a38, H_NONE, W_NONE, S_NONE).about("Rhomboid steel monsters. Bullets bounce off; they roll over wire and trench.");
    addUnit(E_GREATWAR, C_SIEGE, "HOWITZERS", 4, 170).stat(30, 0, 1.6f).gun(170, 22, 4, 0.12f, 0.5f, 4, P_SHELL).minr(30).mel(1, 1.2f).fl(F_INDIRECT | F_VEHICLE | F_SETUP).look(M_HOWITZER, 0x5a5a40, 0x3a3a28, H_NONE, W_NONE, S_NONE).about("Heavy guns far behind the lines. The great killer of this war.");
    addUnit(E_GREATWAR, C_AIR, "BIPLANES", 4, 150).stat(28, 0, 16).gun(22, 4, 2, 4, 0.25f, 0, P_BULLET).mel(0, 0).fl(F_AA | F_FIREMOVE).see(90).vs(CB(C_AIR), 1.5f).look(M_BIPLANE, 0xb09060, 0x8a2a2a, H_NONE, W_NONE, S_NONE).about("Canvas and wire. They spot for the guns and strafe the trenches.");
    // ---- WORLD WAR
    addUnit(E_WW2, C_INF, "INFANTRY SQUADS", 24, 100).stat(10, 0, 3.4f).gun(48, 7, 2, 0.6f, 0.4f, 0, P_BULLET).mel(3, 1.5f, 1).fl(F_LOOSE).look(M_HUMAN, 0x5a6a3a, 0x3a4228, H_STAHL, W_RIFLE, S_NONE).about("Riflemen with a light machine gun. The backbone of every army.");
    addUnit(E_WW2, C_INF, "BAZOOKA TEAMS", 8, 120).stat(10, 0, 3.4f).gun(32, 70, 5, 0.1f, 0.55f, 1, P_ROCKET).mel(2, 1.3f).fl(F_LOOSE).vs(CB(C_ARMOR), 1.6f).look(M_HUMAN, 0x5a6a3a, 0x303030, H_BRODIE, W_RPG, S_NONE).about("Shoulder-fired rockets. A tank's worst nightmare at close range.");
    addUnit(E_WW2, C_ARMOR, "MEDIUM TANKS", 4, 250).stat(240, 4, 5.2f).gun(78, 42, 5, 0.22f, 0.55f, 2, P_SHELL).mel(6, 2.5f, 3).fl(F_VEHICLE | F_FIREMOVE | F_FEAR).look(M_TANK2, 0x5a6040, 0x3a4028, H_NONE, W_NONE, S_NONE).about("Welded steel, a 75mm gun and a machine gun. Fast enough to break through.");
    addUnit(E_WW2, C_SIEGE, "FLAK GUNS", 3, 120).stat(34, 0, 2.4f).gun(70, 7, 3, 3, 0.3f, 0.5f, P_BULLET).mel(1, 1.2f).fl(F_AA | F_VEHICLE | F_SETUP).vs(CB(C_AIR), 3.0f).look(M_AAGUN, 0x5a6040, 0x3a3a3a, H_NONE, W_NONE, S_NONE).about("Rapid-fire anti-aircraft guns. Bombers think twice.");
    addUnit(E_WW2, C_SIEGE, "HOWITZER BATTERY", 4, 180).stat(34, 0, 2).gun(190, 28, 5, 0.12f, 0.5f, 5, P_SHELL).minr(30).mel(1, 1.2f).fl(F_INDIRECT | F_VEHICLE | F_SETUP).look(M_HOWITZER, 0x5a6040, 0x3a4028, H_NONE, W_NONE, S_NONE).about("105mm guns firing over the horizon.");
    addUnit(E_WW2, C_AIR, "DIVE BOMBERS", 3, 200).stat(40, 0, 18).gun(8, 60, 5, 0.12f, 0.6f, 5, P_BOMB).mel(0, 0).fl(F_FEAR).see(90).vs(CB(C_ARMOR) | CB(C_SIEGE), 1.4f).look(M_STUKA, 0x6a7060, 0xc0c020, H_NONE, W_NONE, S_NONE).about("Gull-winged bombers that scream down onto their target.");
    addUnit(E_WW2, C_AIR, "FIGHTERS", 4, 160).stat(36, 0, 22).gun(26, 8, 2, 4, 0.3f, 0, P_BULLET).mel(0, 0).fl(F_AA | F_FIREMOVE).see(90).vs(CB(C_AIR), 2.5f).look(M_PROP, 0x6a7a8a, 0xe0e0e0, H_NONE, W_NONE, S_NONE).about("Fast monoplanes. They clear the sky of bombers, then strafe.");
    // ---- MODERN
    addUnit(E_MODERN, C_INF, "MECHANISED INFANTRY", 20, 110).stat(12, 0, 4.2f).gun(58, 7, 2, 0.9f, 0.5f, 0, P_BULLET).mel(3, 1.5f, 1).fl(F_LOOSE).look(M_HUMAN, 0x7a7458, 0x4a4836, H_MODERN, W_RIFLE, S_NONE).about("Body armour, night vision, assault rifles and grenade launchers.");
    addUnit(E_MODERN, C_INF, "ATGM TEAMS", 6, 160).stat(12, 0, 3.6f).gun(115, 120, 6, 0.07f, 0.9f, 1.2f, P_ROCKET).mel(2, 1.3f).fl(F_LOOSE | F_GUIDED).vs(CB(C_ARMOR), 1.5f).look(M_HUMAN, 0x7a7458, 0x303030, H_MODERN, W_RPG, S_NONE).about("Wire-guided anti-tank missiles that fly over a kilometre and always find the tank.");
    addUnit(E_MODERN, C_ARMOR, "MAIN BATTLE TANKS", 4, 300).stat(420, 5, 7).gun(115, 90, 6, 0.16f, 0.85f, 2, P_SHELL).mel(8, 2.6f, 3).fl(F_VEHICLE | F_FIREMOVE | F_FEAR).see(75).look(M_MBT, 0x8a8460, 0x5a5640, H_NONE, W_NONE, S_NONE).about("Composite armour, a stabilised 120mm gun, thermal sights. Kings of the land battle.");
    addUnit(E_MODERN, C_ARMOR, "IFVS", 4, 200).stat(200, 3, 8.2f).gun(72, 12, 3, 2, 0.5f, 0.6f, P_BULLET).mel(4, 2.4f, 2).fl(F_VEHICLE | F_FIREMOVE | F_AA).vs(CB(C_INF) | CB(C_AIR), 1.5f).look(M_IFV, 0x8a8460, 0x5a5640, H_NONE, W_NONE, S_NONE).about("Infantry fighting vehicles with autocannon. They shred infantry and helicopters.");
    addUnit(E_MODERN, C_SIEGE, "ROCKET ARTILLERY", 2, 220).stat(80, 1, 6).gun(230, 30, 5, 0.05f, 0.45f, 6, P_ROCKET, 10).minr(40).mel(1, 1.2f).fl(F_INDIRECT | F_VEHICLE).look(M_MLRS, 0x8a8460, 0x5a5640, H_NONE, W_NONE, S_NONE).about("Twelve rockets in a ripple. Turns a grid square into a crater field.");
    addUnit(E_MODERN, C_AIR, "ATTACK HELICOPTERS", 3, 260).stat(120, 2, 14).gun(85, 70, 6, 0.18f, 0.8f, 1.5f, P_ROCKET).mel(0, 0).fl(F_HELI | F_FIREMOVE).see(95).vs(CB(C_ARMOR), 1.3f).look(M_HELI, 0x4a5040, 0x2a3028, H_NONE, W_NONE, S_NONE).about("Hover behind a ridge, pop up, and kill tanks with guided missiles.");
    addUnit(E_MODERN, C_RANGED, "STINGER TEAMS", 6, 120).stat(12, 0, 3.6f).gun(95, 90, 5, 0.1f, 0.8f, 1, P_ROCKET).mel(2, 1.3f).fl(F_AA | F_AAONLY | F_LOOSE | F_GUIDED).look(M_HUMAN, 0x7a7458, 0x8a8a3a, H_MODERN, W_RPG, S_NONE).about("Heat-seeking missiles. Only fire at aircraft, but rarely miss.");
    // ---- FUTURE
    addUnit(E_FUTURE, C_INF, "EXO TROOPERS", 16, 160).stat(30, 2, 5).gun(72, 14, 3, 0.7f, 0.75f, 0, P_LASER).mel(8, 1.6f, 3).fl(F_FIREMOVE | F_LOOSE).look(M_HUMAN, 0xd8dce0, 0x20c0e0, H_VISOR, W_LASER, S_NONE, 1.15f).about("Powered armour and pulse lasers. Each one is worth a squad.");
    addUnit(E_FUTURE, C_ARMOR, "HOVER TANKS", 4, 320).stat(480, 5, 11).gun(125, 110, 7, 0.14f, 0.9f, 2, P_RAIL).mel(8, 2.6f, 3).fl(F_VEHICLE | F_FIREMOVE | F_HOVER | F_FEAR).see(80).look(M_HOVER, 0xc8ccd0, 0x20a0e0, H_NONE, W_NONE, S_NONE).about("Antigravity tanks with coilguns. They skim over rivers and marsh.");
    addUnit(E_FUTURE, C_ARMOR, "BATTLE MECHS", 2, 380).stat(900, 6, 4.2f).gun(100, 60, 6, 0.3f, 0.7f, 4, P_PLASMA).mel(30, 3.5f, 6).fl(F_VEHICLE | F_FIREMOVE | F_FEAR | F_TRAMPLE).look(M_MECH, 0xb0b4b8, 0xe06020, H_NONE, W_NONE, S_NONE).about("Twelve-metre walkers with plasma cannon. Slow, and almost impossible to stop.");
    addUnit(E_FUTURE, C_AIR, "DRONE SWARM", 24, 180).stat(5, 0, 20).gun(3, 40, 5, 1, 0.8f, 2, P_FIRE).mel(0, 0).fl(F_KAMIKAZE).see(80).vs(CB(C_ARMOR) | CB(C_SIEGE), 1.5f).look(M_DRONE, 0x303438, 0xff3020, H_NONE, W_NONE, S_NONE).about("Two dozen loitering munitions. Each one dives into a target and explodes.");
    addUnit(E_FUTURE, C_SIEGE, "RAILGUN BATTERY", 2, 240).stat(120, 2, 3).gun(300, 60, 7, 0.08f, 0.6f, 5, P_RAIL).minr(40).mel(1, 1.2f).fl(F_INDIRECT | F_VEHICLE | F_SETUP).look(M_RAILGUN, 0xa0a4a8, 0x2060e0, H_NONE, W_NONE, S_NONE).about("Hypervelocity slugs from beyond visual range.");
    addUnit(E_FUTURE, C_RANGED, "POINT DEFENCE", 3, 140).stat(60, 2, 4).gun(110, 16, 4, 4, 0.6f, 0, P_LASER).mel(1, 1.2f).fl(F_AA | F_AAONLY | F_VEHICLE).look(M_AAGUN, 0xa0a4a8, 0x20e0a0, H_NONE, W_NONE, S_NONE).about("Laser turrets that burn drones and aircraft out of the sky.");
}
static int hqUnit(int era) { for (size_t i = 0; i < UNITS.size(); i++) if (UNITS[i].era == era && UNITS[i].cls == C_HQ) return (int)i; return 0; }

// ---------------------------------------------------------------- command cards: the general's own levers
enum CardFx { FX_RALLY, FX_BARRAGE, FX_RECON, FX_SMOKE };
struct CardDef { const char* name; int fx; int n; float dmg; int ap; float splash, radius, dur; int proj; const char* blurb; };
static const CardDef CARDS[NERAS][2] = {
    { { "WAR DRUMS", FX_RALLY, 0, 0, 0, 0, 0, 15, 0, "All regiments rally and fight harder for a while." }, { "BURNING BRUSH", FX_BARRAGE, 14, 7, 1, 3, 14, 6, P_FIRE, "Fire pots and burning brush rain on an area." } },
    { { "SIGNAL HORNS", FX_RALLY, 0, 0, 0, 0, 0, 15, 0, "All regiments rally and fight harder for a while." }, { "ARROW STORM", FX_BARRAGE, 50, 4, 0, 0.9f, 14, 5, P_ARROW, "Every bow in the army looses at one spot." } },
    { { "EAGLE STANDARD", FX_RALLY, 0, 0, 0, 0, 0, 15, 0, "All regiments rally and fight harder for a while." }, { "SCOUT RIDERS", FX_RECON, 0, 0, 0, 0, 55, 25, 0, "Riders reveal an area of the map." } },
    { { "ARROW STORM", FX_BARRAGE, 70, 4, 1, 0.9f, 16, 6, P_ARROW, "Every bow in the army looses at one spot." }, { "ROYAL BANNER", FX_RALLY, 0, 0, 0, 0, 0, 15, 0, "All regiments rally and fight harder for a while." } },
    { { "GRAND BATTERY", FX_BARRAGE, 18, 18, 4, 2.5f, 16, 6, P_BALL, "The massed guns fire on one area." }, { "OBSERVATION BALLOON", FX_RECON, 0, 0, 0, 0, 65, 30, 0, "A balloon reveals an area of the map." } },
    { { "CREEPING BARRAGE", FX_BARRAGE, 32, 24, 4, 4, 18, 9, P_SHELL, "The corps artillery saturates an area." }, { "SMOKE SCREEN", FX_SMOKE, 0, 0, 0, 0, 20, 35, 0, "Smoke blocks sight and spoils aim." } },
    { { "AIR STRIKE", FX_BARRAGE, 10, 60, 5, 6, 16, 4, P_BOMB, "A squadron of bombers hits an area." }, { "RECON FLIGHT", FX_RECON, 0, 0, 0, 0, 75, 30, 0, "A recon plane reveals an area of the map." } },
    { { "CRUISE MISSILE", FX_BARRAGE, 1, 320, 7, 13, 2, 1, P_ROCKET, "One missile, one very large crater." }, { "UAV OVERWATCH", FX_RECON, 0, 0, 0, 0, 85, 45, 0, "A drone reveals an area of the map for a long time." } },
    { { "ORBITAL LANCE", FX_BARRAGE, 6, 220, 8, 7, 12, 3, P_LASER, "A beam from orbit walks across an area." }, { "NANITE SMOKE", FX_SMOKE, 0, 0, 0, 0, 24, 40, 0, "A cloud of nanites blinds every sensor inside." } },
};

// ---------------------------------------------------------------- doctrine: the priorities you set, not the moves you make
enum Prio { PR_NEAREST, PR_INF, PR_CAV, PR_RANGED, PR_SIEGE, PR_ARMOR, PR_AIR, PR_WEAKEST, PR_HQ, NPRIO };
static const char* PRIO_NAME[NPRIO] = { "NEAREST", "INFANTRY", "CAVALRY", "MISSILE", "ARTILLERY", "ARMOUR", "AIRCRAFT", "WEAKEST", "THEIR GENERAL" };
static const char* AGGR_NAME[3] = { "CAUTIOUS", "BALANCED", "AGGRESSIVE" };
static const char* LIVES_NAME[3] = { "SPARE LIVES", "MEASURED", "AT ANY COST" };

// ---------------------------------------------------------------- famous battles
enum MapKind { MK_RANDOM, MK_PLAINS, MK_HILLS, MK_RIVER, MK_FOREST, MK_HIGHLANDS, MK_LAKES, NMK,
    MK_KADESH = 100, MK_MARATHON, MK_THERMOPYLAE, MK_GAUGAMELA, MK_CANNAE, MK_HASTINGS, MK_AGINCOURT, MK_WATERLOO, MK_SOMME, MK_KURSK, MK_EASTING, MK_OLYMPUS };
static const char* MK_NAME[NMK] = { "RANDOM", "OPEN PLAINS", "ROLLING HILLS", "RIVER CROSSING", "DEEP FOREST", "HIGHLANDS", "LAKELANDS" };
enum Biome { B_TEMPERATE, B_ARID, B_WINTER, B_AUTUMN, B_STEPPE, B_MUD, B_MARS, NBIOMES };
static const char* BIOME_NAME[NBIOMES] = { "TEMPERATE", "ARID", "WINTER", "AUTUMN", "STEPPE", "MUD", "MARTIAN" };

struct HistArmy { const char* unit; int n; };
struct HistBattle {
    const char* name; const char* year; const char* place; const char* sideName[2]; int era[2]; int map, biome; u32 seed;
    HistArmy army[2][8]; float budgetNote; int holdSide; float holdTime; const char* story; const char* outcome;
};
static const HistBattle HIST[] = {
    { "KADESH", "1274 BC", "On the Orontes, Syria", { "EGYPT", "HATTI" }, { E_BRONZE, E_BRONZE }, MK_KADESH, B_ARID, 1274,
      { { {"SPEARMEN",3},{"COMPOSITE ARCHERS",3},{"WAR CHARIOTS",3},{"JAVELINEERS",1},{0,0} }, { {"SPEARMEN",3},{"AXEMEN",2},{"WAR CHARIOTS",5},{0,0} } }, 0, -1, 0,
      "Ramesses II marches on Kadesh. Hittite spies told him the enemy was far away; in truth Muwatalli's chariots wait beyond the river. The largest chariot battle ever fought.",
      "Historically a bloody draw: Ramesses survived the ambush, and both kings claimed victory. The first peace treaty in recorded history followed." },
    { "MARATHON", "490 BC", "The plain of Marathon, Attica", { "ATHENS", "PERSIA" }, { E_CLASSICAL, E_BRONZE }, MK_MARATHON, B_ARID, 490,
      { { {"HOPLITE PHALANX",5},{"JAVELINEERS",1},{0,0} }, { {"COMPOSITE ARCHERS",4},{"SPEARMEN",4},{"AXEMEN",2},{"WAR CHARIOTS",1},{0,0} } }, 0, -1, 0,
      "Darius has landed on the coast of Attica. Miltiades thins his centre, strengthens his wings and orders the phalanx to run the last stretch under the arrows.",
      "Historically an Athenian victory. The wings closed on the Persian centre and drove it into the marsh and the sea." },
    { "THERMOPYLAE", "480 BC", "The Hot Gates, Greece", { "HELLENIC LEAGUE", "PERSIA" }, { E_CLASSICAL, E_BRONZE }, MK_THERMOPYLAE, B_ARID, 480,
      { { {"HOPLITE PHALANX",4},{"JAVELINEERS",1},{0,0} }, { {"SPEARMEN",6},{"COMPOSITE ARCHERS",4},{"AXEMEN",4},{"JAVELINEERS",2},{0,0} } }, 0, 0, 480,
      "Between the mountain and the sea the pass is barely wide enough for a cart. Leonidas must hold it while the Greek fleet fights at Artemisium. Hold the pass for eight minutes.",
      "Historically the Greeks held for two days, until a traitor showed the Persians a path around. The three hundred died to cover the retreat." },
    { "GAUGAMELA", "331 BC", "Plain near Arbela, Mesopotamia", { "MACEDON", "PERSIA" }, { E_CLASSICAL, E_CLASSICAL }, MK_GAUGAMELA, B_STEPPE, 331,
      { { {"HOPLITE PHALANX",4},{"COMPANION CAVALRY",3},{"ARCHERS",1},{"JAVELINEERS",1},{0,0} }, { {"HOPLITE PHALANX",2},{"ARCHERS",3},{"WAR CHARIOTS",3},{"WAR ELEPHANTS",1},{"COMPANION CAVALRY",3},{0,0} } }, 0, -1, 0,
      "Darius III has levelled the plain for his scythed chariots. Alexander, outnumbered, slides to the right to open a gap, then leads the Companions straight at the Great King.",
      "Historically a decisive Macedonian victory. Darius fled, and the Persian Empire fell." },
    { "CANNAE", "216 BC", "Apulia, Italy", { "CARTHAGE", "ROME" }, { E_CLASSICAL, E_CLASSICAL }, MK_CANNAE, B_TEMPERATE, 216,
      { { {"LEGIONARIES",2},{"HOPLITE PHALANX",2},{"COMPANION CAVALRY",3},{"ARCHERS",1},{"JAVELINEERS",1},{0,0} }, { {"LEGIONARIES",8},{"COMPANION CAVALRY",2},{"ARCHERS",1},{0,0} } }, 0, -1, 0,
      "Eight Roman legions advance in a deep block. Hannibal bows his centre forward and puts his African veterans on the wings. Let them push in, then close the bag.",
      "Historically the classic double envelopment: the Roman army was surrounded and destroyed in an afternoon." },
    { "HASTINGS", "1066", "Senlac Hill, England", { "NORMANDY", "ENGLAND" }, { E_MEDIEVAL, E_MEDIEVAL }, MK_HASTINGS, B_AUTUMN, 1066,
      { { {"MOUNTED KNIGHTS",3},{"MEN-AT-ARMS",3},{"CROSSBOWMEN",2},{"LONGBOWMEN",1},{0,0} }, { {"MEN-AT-ARMS",3},{"PIKEMEN",4},{"JAVELINEERS",1},{0,0} } }, 0, -1, 0,
      "Harold's housecarls hold the ridge in a shield wall. William's knights cannot break it from the front. Perhaps a feigned retreat will draw them down the hill.",
      "Historically a Norman victory late in the day, after Harold was killed. The shield wall broke when parts of it chased fleeing Normans downhill." },
    { "AGINCOURT", "1415", "Between the woods of Agincourt and Tramecourt", { "ENGLAND", "FRANCE" }, { E_MEDIEVAL, E_MEDIEVAL }, MK_AGINCOURT, B_AUTUMN, 1415,
      { { {"LONGBOWMEN",5},{"MEN-AT-ARMS",2},{"PIKEMEN",1},{0,0} }, { {"MOUNTED KNIGHTS",4},{"MEN-AT-ARMS",5},{"CROSSBOWMEN",2},{0,0} } }, 0, -1, 0,
      "Henry's sick and hungry army is trapped. Between two woods lies a ploughed field turned to mud by rain. The French nobility must cross it under the longbows.",
      "Historically a crushing English victory. French knights floundered in the mud under the arrows and were cut down." },
    { "WATERLOO", "1815", "Mont-Saint-Jean, Belgium", { "COALITION", "FRANCE" }, { E_GUNPOWDER, E_GUNPOWDER }, MK_WATERLOO, B_TEMPERATE, 1815,
      { { {"LINE INFANTRY",5},{"RIFLEMEN",1},{"CUIRASSIERS",1},{"DRAGOONS",1},{"FIELD CANNON",2},{0,0} }, { {"LINE INFANTRY",4},{"GRENADIERS",2},{"CUIRASSIERS",3},{"FIELD CANNON",3},{0,0} } }, 0, 0, 600,
      "Wellington holds the ridge with the farms of Hougoumont and La Haye Sainte in front. Napoleon must break him before the Prussians arrive. Hold for ten minutes and Blucher comes.",
      "Historically a Coalition victory. The Guard was repulsed in the evening, the Prussians struck the French flank, and Napoleon's last army dissolved." },
    { "THE SOMME", "1916", "Flers-Courcelette, Picardy", { "BRITISH EMPIRE", "GERMAN EMPIRE" }, { E_GREATWAR, E_GREATWAR }, MK_SOMME, B_MUD, 1916,
      { { {"RIFLEMEN '16",6},{"LANDSHIPS",2},{"HOWITZERS",2},{"BIPLANES",1},{0,0} }, { {"RIFLEMEN '16",3},{"MACHINE GUN TEAM",4},{"HOWITZERS",2},{"STORMTROOPERS",1},{0,0} } }, 0, -1, 0,
      "September 1916: the first tanks in history crawl forward behind a creeping barrage. Behind the wire, machine guns wait in deep dugouts.",
      "Historically a limited British gain: Flers was taken, a few tanks broke through, but the front barely moved. The Somme cost over a million casualties." },
    { "KURSK", "1943", "Prokhorovka, USSR", { "GERMANY", "SOVIET UNION" }, { E_WW2, E_WW2 }, MK_KURSK, B_STEPPE, 1943,
      { { {"MEDIUM TANKS",5},{"INFANTRY SQUADS",3},{"DIVE BOMBERS",1},{"HOWITZER BATTERY",1},{0,0} }, { {"INFANTRY SQUADS",4},{"BAZOOKA TEAMS",3},{"MEDIUM TANKS",4},{"FLAK GUNS",1},{"HOWITZER BATTERY",1},{0,0} } }, 0, -1, 0,
      "Operation Citadel. German panzers attack into the deepest defence ever built: minefields, anti-tank guns and dug-in infantry across the steppe.",
      "Historically a Soviet strategic victory. The offensive ground to a halt and the initiative in the East passed for good to the Red Army." },
    { "73 EASTING", "1991", "Southern Iraq", { "COALITION", "IRAQ" }, { E_MODERN, E_MODERN }, MK_EASTING, B_ARID, 1991,
      { { {"MAIN BATTLE TANKS",3},{"IFVS",2},{"ATTACK HELICOPTERS",1},{"ROCKET ARTILLERY",1},{"MECHANISED INFANTRY",1},{0,0} }, { {"MAIN BATTLE TANKS",4},{"MECHANISED INFANTRY",4},{"ATGM TEAMS",2},{"STINGER TEAMS",1},{0,0} } }, 0, -1, 0,
      "A sandstorm hides the battlefield. Thermal sights against dug-in armour along an unmarked line in the desert.",
      "Historically a lopsided Coalition victory: thermal sights let tanks fire through the storm before they could be seen." },
    { "OLYMPUS MONS", "2187", "Tharsis plateau, Mars (speculative)", { "EARTH FEDERATION", "MARS COLLECTIVE" }, { E_FUTURE, E_FUTURE }, MK_OLYMPUS, B_MARS, 2187,
      { { {"EXO TROOPERS",3},{"HOVER TANKS",2},{"BATTLE MECHS",1},{"DRONE SWARM",1},{"RAILGUN BATTERY",1},{0,0} }, { {"EXO TROOPERS",3},{"HOVER TANKS",2},{"POINT DEFENCE",1},{"BATTLE MECHS",1},{"DRONE SWARM",1},{0,0} } }, 0, -1, 0,
      "Not history yet. The colony has declared independence; Earth sends an expeditionary force up the slopes of the tallest volcano in the solar system.",
      "No one knows how this one ends." },
};
static const int NHIST = sizeof(HIST) / sizeof(HIST[0]);
