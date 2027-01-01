// bones.h - skulls and bones lying around: lines somebody drew on a zone's map, either bones scattered along them or a trench dug along them and filled with skulls, and single ones.
// They are pictures like everything that moves (assets/bones.bin, tools/bones.py), taken from 16 sides and three heights. Nobody bumps into them. Included by worldfile.h.
#pragma once
enum { BK_BITS, BK_TRENCH, BK_N }; static const char* BK_NAME[BK_N] = { "loose bones", "skull trench" }; static const char* BK_WORD[BK_N] = { "scattered", "trench" };
struct BoneD { int kind = 0; std::vector<std::pair<float, float>> line; float wide = 5, deep = 0, many = 1.2f, skulls = .35f, age = .5f, size = 1; u32 seed = 1; };   // many: bones in a square meter. skulls: how much of them. age: 0 brown from the earth, 1 bleached. deep: how far down a trench goes
static BoneD usualBones(int kind) { BoneD b; b.kind = kind; if (kind == BK_TRENCH) { b.wide = 5; b.deep = 1.7f; b.many = 16; b.skulls = .8f; } return b; }
static const int BONE_KINDS = 10, BONE_PICS = 34; static const char* BONE_KIND[BONE_KINDS] = { "skull", "jaw", "arm, leg", "rib", "ribcage", "spine", "pelvis", "shoulder blade", "hand, foot", "heap" };   // in the order of the sheet
static const int BONE_AT[BONE_KINDS + 1] = { 0, 10, 12, 18, 20, 24, 26, 28, 29, 32, 34 };   // where each of them starts on it
static int boneKind(int pic) { int k = 0; while (k < BONE_KINDS - 1 && pic >= BONE_AT[k + 1]) k++; return k; }
struct Bone { vec3 pos; float yaw, size, age, light; int pic; };   // light: how deep down in the heap it lies, 1 on top
static float boneLen(const BoneD& b) { float L = 0; for (size_t i = 1; i < b.line.size(); i++) { const vec3 d = delta(V(b.line[i].first, 0, b.line[i].second), V(b.line[i - 1].first, 0, b.line[i - 1].second)); L += sqrtf(d.x * d.x + d.z * d.z); } return L; }
static float boneDist(const BoneD& b, float x, float z) {   // from there to the line somebody drew
    float best = 1e9f; const size_t n = b.line.size(); for (size_t i = 0; i < n; i++) { const vec3 a = delta(V(b.line[i].first, 0, b.line[i].second), V(x, 0, z)); const size_t j = i + 1 < n ? i + 1 : i; const vec3 d = delta(V(b.line[j].first, 0, b.line[j].second), V(b.line[i].first, 0, b.line[i].second)); const float q = d.x * d.x + d.z * d.z, t = q > .0001f ? clampf(-(a.x * d.x + a.z * d.z) / q, 0, 1) : 0, ex = a.x + d.x * t, ez = a.z + d.z * t; best = tmin(best, ex * ex + ez * ez); } return sqrtf(best); }
static float trenchWide(const BoneD& b) { return tmax(b.wide, CELL * 2.6f); }   // the ground can't do anything narrower in a big zone
static int boneCount(const BoneD& b) { const float w = b.kind == BK_TRENCH ? trenchWide(b) : b.wide; return (int)((boneLen(b) * w + w * w * .785f) * b.many * (b.kind == BK_TRENCH ? .7f : .6f)); }
