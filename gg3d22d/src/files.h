// Files embedded in the exe. The ids match app.rc.
#pragma once
struct EmbeddedFile { const char* path; int id; const char* type; };
static const char JS[] = "text/javascript; charset=utf-8";
static const EmbeddedFile FILES[] = {
    {"/index.html", 100, "text/html; charset=utf-8"},
    {"/style.css", 101, "text/css; charset=utf-8"},
    {"/determination.ttf", 102, "font/ttf"},
    {"/minecraftia.ttf", 103, "font/ttf"},
    {"/w95font.otf", 104, "font/otf"},
    {"/ms_sans_serif.ttf", 105, "font/ttf"},
    {"/look.js", 119, JS},
    {"/palettes.js", 120, JS},
    {"/items.js", 121, JS},
    {"/lights.js", 122, JS},
    {"/post.js", 123, JS},
    {"/app.js", 110, JS},
    {"/state.js", 111, JS},
    {"/rig.js", 112, JS},
    {"/render.js", 113, JS},
    {"/viewmodel.js", 114, JS},
    {"/sample.js", 115, JS},
    {"/encode.js", 116, JS},
    {"/bake.js", 117, JS},
    {"/selftest.js", 118, JS},
    {"/vendor/three.module.min.js", 130, JS},
    {"/vendor/loaders/FBXLoader.js", 131, JS},
    {"/vendor/loaders/GLTFLoader.js", 132, JS},
    {"/vendor/libs/fflate.module.js", 133, JS},
    {"/vendor/curves/NURBSCurve.js", 134, JS},
    {"/vendor/curves/NURBSUtils.js", 135, JS},
    {"/vendor/utils/BufferGeometryUtils.js", 136, JS},
};
