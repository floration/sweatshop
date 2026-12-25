// shader.h - reads the .shader files of Quake 3, Warsow and Warfork and the .mtr files of Doom 3 and Quake 4, as far as an editor needs
// them: which picture to show, and whether a surface is see-through, two-sided, solid or not drawn at all
#pragma once
#include "skydef.h"

struct GShader { std::string name, file, ed, first, light, sky; bool glass = false, two = false, soft = false, nodraw = false, holes = false, has = false, isSky = false; u32 col = 0xFFFFFFFFu; float cloudH = 512; std::vector<SkyStage> st; };   // st: only kept for skies, sky: the start of the names of the six pictures far away. ed: qer_editorimage, first: picture of the first stage, holes: transparent pixels are cut out
static std::map<std::string, GShader> g_shaders;   // lower case, without an ending

static std::string shaderImage(const std::vector<std::string>& w, size_t from) {   // the picture in the rest of a line. Doom 3 can wrap it in functions
    std::string best; for (size_t i = from; i < w.size(); i++) { std::string c; for (char ch : w[i] + ",") { if (ch != '(' && ch != ')' && ch != ',') { c += ch; continue; } if (!c.empty() && c[0] != '$' && c[0] != '*' && c[0] != '-' && !(isdigit((u8)c[0]) && c.find('/') == std::string::npos)) { if (c.find('/') != std::string::npos || c.find('\\') != std::string::npos) return slashes(c); if (best.empty() && ch == ',' ) best = c; } c.clear(); } } return best;
}
static void parseShaders(const std::string& text, const std::string& file, bool doom) {
    Tok t(text, "{}"); while (t.next()) {
        if (t.is("{")) { t.skipBlock(); continue; } if (t.is("}")) continue; std::string name = t.s; if (doom) { std::string k = lower(name); if (k == "table" || k == "skin" || k == "particle" || k == "guide") { while (t.next() && !t.is("{")) {} t.skipBlock(); continue; } if (k == "material" && t.next()) name = t.s; } while (t.next() && !t.is("{")) if (t.nl) name = t.s; if (!t.is("{")) break;
        GShader s; s.name = slashes(name); s.file = file; int depth = 1, stage = 0; bool diffuse = false, stageDiffuse = false; std::vector<std::string> w; std::string stageImg; bool stageBlend = false, trans = false;
        auto line = [&]() {
            if (w.empty()) return; std::string k = lower(w[0]), a = w.size() > 1 ? lower(w[1]) : "", b = w.size() > 2 ? lower(w[2]) : "";
            if (depth == 1 && ((k == "surfaceparm" && a == "sky") || k == "skyparms" || k == "skyparms2")) s.isSky = true; if (depth == 1 && k == "skyparms" && w.size() > 2) { float h = (float)atof(w[2].c_str()); if (h > 0) s.cloudH = h; } if (depth == 2 && !s.st.empty()) { skyWord(s.st.back(), w); if (doom && k == "texgen" && (a == "skybox" || a == "wobblesky")) s.isSky = true; }
            if (depth == 1) {
                if (k == "qer_editorimage") s.ed = shaderImage(w, 1); else if (k == "qer_trans") trans = true; else if (k == "cull") s.two = a == "none" || a == "disable" || a == "twosided"; else if (k == "skyparms" && a != "-" && a != "full") s.sky = slashes(w[1]); else if (k == "q3map_lightimage") s.light = shaderImage(w, 1);
                else if (k == "surfaceparm") { if (a == "trans") trans = true; else if (a == "nodraw") s.nodraw = true; else if (a == "nonsolid" || a == "origin") s.soft = true; else if (a == "water" || a == "slime" || a == "lava" || a == "fog") { s.soft = true; if (a != "lava") s.glass = true; } }
                else if (k == "texture") s.first = shaderImage(w, 1); else if (k == "rgbgen" && a == "const" && w.size() > 4) { s.has = true; s.col = packRGBA((float)atof(w[2].c_str()), (float)atof(w[3].c_str()), (float)atof(w[4].c_str()), 1); }   // Cocaine Diesel's .cdmaterial has no stages
                else if (doom) { if (k == "diffusemap") { s.first = shaderImage(w, 1); diffuse = true; } else if (k == "twosided") s.two = true; else if (k == "translucent") s.glass = true; else if (k == "nonsolid" || k == "water") s.soft = true; else if (k == "nodraw") s.nodraw = true; }
            } else {
                if (k == "map" || k == "clampmap" || k == "animmap" || k == "animclampmap" || k == "material" || k == "diffusemap" || k == "videomap") { if (stageImg.empty()) stageImg = k == "material" && w.size() < 2 ? s.name : shaderImage(w, 1); }
                else if (k == "blendfunc" || k == "blend") { if (doom) { stageDiffuse = a == "diffusemap"; stageBlend = !stageDiffuse; } else stageBlend = !(a == "gl_one" && b == "gl_zero"); }
                else if (k == "alphafunc" || k == "alphatest") s.holes = true;
            } w.clear();
        };
        while (depth && t.next()) {
            if (t.is("{")) { line(); depth++; if (depth == 2) { stage++; s.st.push_back(SkyStage());stageImg.clear(); stageBlend = stageDiffuse = false; } continue; }
            if (t.is("}")) { line(); depth--; if (depth == 1 && !stageImg.empty()) { if (doom ? stageDiffuse && !diffuse : s.first.empty()) { s.first = stageImg; if (doom) diffuse = true; else if (stageBlend && stage == 1) s.glass = true; } else if (doom && s.first.empty()) s.first = stageImg; } continue; }
            if (t.nl) line(); w.push_back(t.s);
        }
        if (!s.isSky) s.st.clear(); if (trans && !s.holes) s.glass = true; if (s.nodraw) s.glass = true; g_shaders[lower(noExt(s.name))] = s;
    }
}
static std::string shaderPic(const GShader& s) {   // the file to show for it, or nothing
    std::string f; for (const std::string& n : { s.ed, s.name, s.first, s.light }) if (!(f = imgFind(n)).empty()) return f; if (!s.sky.empty()) for (const char* e : { "_ft", "_rt", "_bk", "_lf", "_up", "_px" }) if (!(f = imgFind(s.sky + e)).empty()) return f; if (s.isSky) return "sky:" + lower(noExt(s.name)); /* drawn by sky.h */ return "";
}
