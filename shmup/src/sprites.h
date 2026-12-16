// sprites.h - every piece of pixel art in the game, drawn by hand as text. One character is one pixel; the palette
// below says what colour each letter is ('.' is see-through). Built into the texture atlas at startup.
#pragma once
static u32 palCol(char c) {
    switch (c) {
    case 'k': return 0xff120c0a; case 'w': return 0xfff6f2ea; case 'h': return 0xff24476f; case 'H': return 0xff386ba0;
    case 's': return 0xff8cb8ed; case 'S': return 0xff6185bf; case 'r': return 0xff2026cc; case 'R': return 0xff10147f;
    case 'b': return 0xff9e6140; case 'B': return 0xff663826; case 'y': return 0xff40d2ff; case 'Y': return 0xff1a85bf;
    case 'g': return 0xff489e5a; case 'G': return 0xff28602e; case 'l': return 0xff4d80b8; case 'L': return 0xff294d7a;
    case 'n': return 0xff140f14; case 'e': return 0xff998c8c; case 'E': return 0xff615252; case 'p': return 0xffb24d8c;
    case 'P': return 0xff732652; case 'o': return 0xff268cff; case 'c': return 0xffffefa0; case 'C': return 0xffcc9a4d;
    case 'f': return 0xff80f2ff; case 'm': return 0xffc7e0eb; case 'M': return 0xff8ca6b3; case 'v': return 0xff333847;
    case 'V': return 0xff526173; case 'q': return 0xff998cf2; case 'd': return 0xff1a1f8c;
    }
    return 0;
}
// colours are 0xAABBGGRR (the atlas is RGBA bytes in memory)

enum SprId { SP_PLAYER, SP_BANDIT, SP_VULTURE, SP_TUMBLE, SP_CACTUS, SP_SKULL, SP_ROCK, SP_GHOST, SP_IMP, SP_KATE, SP_PADRE, SP_DIABLO,
             SP_POWER, SP_COIN, SP_DYNAMITE, SP_WAGON, SP_LIFE, SP_BOMBICON, SP_COUNT };

static const char* SPR_PLAYER[] = {
    "................",
    ".....kkkkkk.....",
    "....kHHHHHHk....",
    "..kkhHHyyHHhkk..",
    ".khhhhhhhhhhhhk.",
    "..kkkhhhhhhkkk..",
    "....kssSSssk....",
    "...krrrrrrrrk...",
    "..kslrrrrrrlsk..",
    "..kslkbbbbklsk..",
    "..kkkkbbbbkkkk..",
    ".....kbBBbk.....",
    ".....kbkkbk.....",
    ".....kLk.kLk....",
    ".....kkk.kkk....",
    "................", 0 };
static const char* SPR_BANDIT[] = {
    "................",
    ".....kkkkkk.....",
    "....knnEEnnk....",
    "..kknnnnnnnnkk..",
    ".knnnnnnnnnnnnk.",
    "..kkkkkkkkkkkk..",
    "....ksnssnsk....",
    "....krrrrrrk....",
    "...krRrrrrRrk...",
    "..kllkrrrrkllk..",
    "..kslkLLLLklsk..",
    "..kk.kLyyLk.kk..",
    ".....kBBBBk.....",
    ".....kBkkBk.....",
    ".....kkk.kkk....",
    "................", 0 };
static const char* SPR_VULTURE[] = {
    "................",
    "kk............kk",
    "kVk..........kVk",
    ".kVkk..kk..kkVk.",
    ".kvVVkkmmkkVVvk.",
    "..kvvVvmmvVvvk..",
    "...kvvvvvvvvk...",
    "....kkvvvvkk....",
    "......kvvk......",
    ".....kvkkvk.....",
    ".....kk..kk.....",
    "................", 0 };
static const char* SPR_TUMBLE[] = {
    "...kkkkkk...",
    "..kLlLLlLk..",
    ".kLlkLlkLlk.",
    "kLlLLkLLlLLk",
    "kLkLlLlkLlLk",
    "kllLkLLLkLlk",
    "kLkLLlLkLLlk",
    "kLlkLLkLlkLk",
    "kLLlLkLlLLlk",
    ".kLlkLlLkLk.",
    "..kLLlLlLk..",
    "...kkkkkk...", 0 };
static const char* SPR_CACTUS[] = {
    ".....kkk....",
    "....kgggk...",
    "....kgGgk...",
    ".kk.kgggk...",
    "kggkkgGgk.kk",
    "kgGkkgggkkgk",
    "kgggggGgggGk",
    ".kkkkgggkkk.",
    "....kgGgk...",
    "....kgggk...",
    "....kgGgk...",
    "...kkgggkk..",
    "..kLLLLLLLk.",
    "...kkkkkkk..", 0 };
static const char* SPR_SKULL[] = {
    "kk........kk",
    "kmk.kkkk.kmk",
    ".kmkmmmmkmk.",
    "..kmnmmnmk..",
    "..kmmmmmmk..",
    "...kmMMmk...",
    "...kmnnmk...",
    "....kkkk....", 0 };
static const char* SPR_ROCK[] = {
    "...kkkk...",
    ".kkeeeEkk.",
    "keeeeeEEEk",
    "keEeeeeEEk",
    "kEEeeEEEEk",
    ".kEEEEEEk.",
    "..kkkkkk..", 0 };
static const char* SPR_GHOST[] = {
    "....kkkkkk....",
    "...kCCCCCCk...",
    ".kkCCCCCCCCkk.",
    "kCCCCCCCCCCCCk",
    ".kkkkkkkkkkkk.",
    "..kcccccccck..",
    "..kcnccccnck..",
    "..kcnccccnck..",
    "..kcccccccck..",
    "..kccckkccck..",
    "..kcccccccck..",
    "..kcccccccck..",
    "..kcckcckcck..",
    "...kk.kk.kk...", 0 };
static const char* SPR_IMP[] = {
    "..kk......kk..",
    "..krk....krk..",
    "...krkkkkrk...",
    "...krrrrrrk...",
    "..krrfrrfrrk..",
    "..krrnrrnrrk..",
    "..krrrrrrrrk..",
    "...krrkkrrk...",
    "..kkkrrrrkkk..",
    ".kRkRRRRRRkRk.",
    ".kk.kRRRRk.kk.",
    "....kRkkRk....",
    "....kk..kk....", 0 };
static const char* SPR_KATE[] = {
    ".......kkkkkk.......",
    "......kHHHHHHk......",
    ".....kHHHyyHHHk.....",
    "..kkkhHHHHHHHHhkkk..",
    ".khhhhhhhhhhhhhhhhk.",
    "..kkkkkkkkkkkkkkkk..",
    "....kossssssssok....",
    "....kossnssnssok....",
    "....kossssssssok....",
    "...kooSssrrssSook...",
    "...koo.kSSSSk.ook...",
    "..kook.krrrrk.kook..",
    ".kllllkrrRRrrkllllk.",
    "kssllLkrRrrRrkLllssk",
    "ks.kLLkrrrrrrkLLk.sk",
    "kek.kLkkyyyykkLk.kek",
    "kEEk.kbbbbbbbbk.kEEk",
    ".kk..kbbbbbbbbk..kk.",
    ".....kbbbBBbbbk.....",
    ".....kbbbkkbbbk.....",
    ".....kbbk..kbbk.....",
    ".....kLLk..kLLk.....",
    "....kLLLk..kLLLk....",
    "....kkkkk..kkkkk....", 0 };
static const char* SPR_PADRE[] = {
    "......kkkkkkkk......",
    "......knnnnnnk......",
    "......knnnnnnk......",
    "......knnnnnnk......",
    "......kPPPPPPk......",
    "...kkkknnnnnnkkkk...",
    "..knnnnnnnnnnnnnnk..",
    "...kkkkmmmmmmkkkk...",
    ".....kmnnmmnnmk.....",
    ".....kmmmmMmmmk.....",
    ".....kmmMMMMmmk.....",
    ".....kmwnwnwnmk.....",
    "......kmmmmmmk......",
    "...kkkknnwwnnkkkk...",
    "..knnnnnnwwnnnnnnk..",
    ".knnnnnnnrrnnnnnnnk.",
    "kmmknnnnnnnnnnnnkmmk",
    "kyyk.knnnnnnnnk.kyyk",
    "kffk.knnnnnnnnk.kffk",
    ".kk..knnnnnnnnk..kk.",
    ".....knnnnnnnnk.....",
    "....knnnnnnnnnnk....",
    "...knnnnnnnnnnnnk...",
    "...kkkkkkkkkkkkkk...", 0 };
static const char* SPR_DIABLO[] = {
    "..kk............kk..",
    "..kmk..........kmk..",
    "...kmk.kkkkkk.kmk...",
    "....kmknnnnnnkmk....",
    ".....kknnnnnnkk.....",
    ".....knnRRRRnnk.....",
    ".kkkkknnnnnnnnkkkkk.",
    "knnnnnnnnnnnnnnnnnnk",
    ".kkkkkkkkkkkkkkkkkk.",
    ".....krrrrrrrrk.....",
    ".....krfrrrrfrk.....",
    ".....krRfrrfRrk.....",
    ".....krrrrrrrrk.....",
    ".....krnwnwnwrk.....",
    "......krrnnrrk......",
    "...kkkkkknnkkkkkk...",
    "..knnnnnkyyknnnnnk..",
    ".knnrnnnnyynnnnrnnk.",
    "krrknnnnnnnnnnnnkrrk",
    "keekknnnnnnnnnnkkeek",
    ".kk..knnnnnnnnk..kk.",
    ".....knnnkknnnk.....",
    "....knnnk..knnnk....",
    "....kkkkk..kkkkk....", 0 };
static const char* SPR_POWER[] = {
    "kkkkkkkkkk",
    "krrrrrrrrk",
    "krwwwwrrrk",
    "krwrrrwrrk",
    "krwrrrwrrk",
    "krwwwwrrrk",
    "krwrrrrrrk",
    "krwrrrrrrk",
    "kRRRRRRRRk",
    "kkkkkkkkkk", 0 };
static const char* SPR_COIN[] = {
    "..kkkkkk..",
    ".kyyyyyyk.",
    "kyyYYYYyyk",
    "kyYyyyyYyk",
    "kyYyffyYyk",
    "kyYyffyYyk",
    "kyYyyyyYyk",
    "kyyYYYYyyk",
    ".kyyyyyyk.",
    "..kkkkkk..", 0 };
static const char* SPR_DYNAMITE[] = {
    ".......kf.",
    "......kk..",
    "..kkkkk...",
    ".krrrrrk..",
    ".kwwwwwk..",
    ".krrrrrk..",
    ".krrrrrk..",
    ".kwwwwwk..",
    ".krrrrrk..",
    "..kkkkk...", 0 };
static const char* SPR_WAGON[] = {
    "....kkkkkkkkkkkk....",
    "..kkmmmmmmmmmmmmkk..",
    ".kmmmmMmmmmmMmmmmmk.",
    "kmmmMmmmmmmmmmMmmmmk",
    "kmMmmmmmmmmmmmmmMmmk",
    "kkkkkkkkkkkkkkkkkkkk",
    "kkkk.kbbbbbbbbk.kkkk",
    "kEEk.kbBbbbbBbk.kEEk",
    "kEEk.kbbbbbbbbk.kEEk",
    "kkkk.kbBbbbbBbk.kkkk",
    ".....kbbbbbbbbk.....",
    "kkkk.kbBbbbbBbk.kkkk",
    "kEEk.kbbbbbbbbk.kEEk",
    "kEEk.kbBbbbbBbk.kEEk",
    "kkkk.kkkkkkkkkk.kkkk",
    "........kLLk........",
    "........kLLk........", 0 };
static const char* SPR_LIFE[] = {   // a sheriff's star for the lives counter
    "....k....",
    "...kyk...",
    "kkkkykkkk",
    "kyyyYyyyk",
    ".kyyYyyk.",
    "..kyyyk..",
    ".kyykyyk.",
    ".kykkkyk.",
    ".kk...kk.", 0 };
static const char* SPR_BOMBICON[] = {   // a stick of dynamite for the bomb counter
    "......kf.",
    ".....kk..",
    "kkkkkkk..",
    "krwrrwrk.",
    "krwrrwrk.",
    "krwrrwrk.",
    "kkkkkkkk.", 0 };
static const char** SPR_SRC[SP_COUNT] = { SPR_PLAYER, SPR_BANDIT, SPR_VULTURE, SPR_TUMBLE, SPR_CACTUS, SPR_SKULL, SPR_ROCK, SPR_GHOST, SPR_IMP,
    SPR_KATE, SPR_PADRE, SPR_DIABLO, SPR_POWER, SPR_COIN, SPR_DYNAMITE, SPR_WAGON, SPR_LIFE, SPR_BOMBICON };
