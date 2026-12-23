// assets.h - things made of pieces. Every object in the catalog can be turned into one, taken apart and changed; a list of pieces
// can also start from nothing. The same list is what gets scattered over a land or put down by hand.
#pragma once
#include "gen_hangtown.h"
#include "grow.h"
#include <map>
#include <mutex>

struct Piece {
    int mesh;
    vec3 p;                 // where, meters from the foot of the thing
    float yaw, pitch, roll; // degrees
    vec3 s, tint;
    int mat;
    float tex, seed;
    int copies; // how many, one after the other
    vec3 step;  // from each copy to the next
    float turn; // and how far each one goes round the middle, degrees
    int mirror; // 1: and the same again on the other side
};
static Piece newPiece(int mesh) {
    Piece q = { mesh, V(0, 0, 0), 0, 0, 0, V(1, 1, 1), V(.80f, .76f, .70f), MAT_MODEL, 0, 1, 1, V(0, 0, 0), 0, 0 };
    return q;
}
struct Asset {
    std::string name, from; // from: what it was made out of
    std::vector<Piece> pieces;
    std::vector<vec3> lamps;
    float reach() const {
        float r = .1f;
        for (const Piece& q : pieces) {
            float m = lib().m[q.mesh].reach * tmax(q.s.x, tmax(q.s.y, q.s.z)) + len(V(q.p.x, 0, q.p.z)) + (q.copies - 1) * len(V(q.step.x, 0, q.step.z));
            r = tmax(r, m);
        }
        return r;
    }
};
typedef std::shared_ptr<const Asset> AssetP;

static Xf turnXf(vec3 t, float yaw, float pitch, float roll) {
    Part p;
    memset((void*)&p, 0, sizeof p);
    p.p = t;
    p.yaw = yaw;
    p.pitch = pitch;
    p.roll = roll;
    p.s = V(1, 1, 1);
    return partXf(p);
}
static void anglesOf(const Xf& m, float& yaw, float& pitch, float& roll) {
    vec3 f = -m.z;
    pitch = asinf(clampf(f.y, -1, 1));
    yaw = fabsf(f.y) > .99999f ? atan2f(m.x.z, m.x.x) : atan2f(f.x, -f.z);
    Xf b = xfLook(V(0, 0, 0), yaw, pitch);
    roll = atan2f(dot(m.x, b.y), dot(m.x, b.x));
}
// Put one down: at is a frame without scale, k the size.
static void stamp(const Asset& a, const Xf& at, float k, vec3 tint, float seed, TileData& o, bool owners = false) {
    const float D = PI / 180;
    float r = a.reach() * k;
    for (size_t i = 0; i < a.pieces.size(); i++) {
        const Piece& q = a.pieces[i];
        Xf own = turnXf(q.p, q.yaw * D, q.pitch * D, q.roll * D);
        for (int c = 0; c < tmax(1, q.copies); c++)
            for (int side = 0; side <= (q.mirror ? 1 : 0); side++) {
                Xf m = own;
                m.t += q.step * (float)c;
                if (q.turn != 0 && c) m = mul(turnXf(V(0, 0, 0), q.turn * D * c, 0, 0), m);
                vec3 s = q.s;
                if (side) { // seen in a mirror that stands across the x axis
                    m.x = V(m.x.x, -m.x.y, -m.x.z);
                    m.y.x = -m.y.x;
                    m.z.x = -m.z.x;
                    m.t.x = -m.t.x;
                    if (lib().m[q.mesh].name != "block") s.x = -s.x;
                }
                m.t = m.t * k;
                m = mul(at, m);
                Part p;
                memset((void*)&p, 0, sizeof p);
                p.mesh = (u16)q.mesh;
                p.mat = (u8)q.mat;
                p.p = m.t;
                anglesOf(m, p.yaw, p.pitch, p.roll);
                p.s = s * k;
                p.tint = V(q.tint.x * tint.x, q.tint.y * tint.y, q.tint.z * tint.z);
                p.bound = lib().m[q.mesh].reach * tmax(fabsf(p.s.x), tmax(fabsf(p.s.y), fabsf(p.s.z)));
                p.seed = q.seed + (q.mat == MAT_WALL || q.mat == MAT_WATER ? seed : 0) + c;
                p.tex = q.tex;
                p.ax = at.t.x;
                p.az = at.t.z;
                p.ar = r;
                const std::string& nm = lib().m[q.mesh].name;
                grow::Made mast;
                if (!nm.compare(0, 9, "grow:mast") && grow::parse(nm, mast)) // its warning lights
                    for (int b = 0; b < (int)mast.v[grow::MA_LIGHTS]; b++) {
                        vec3 l = grow::mastLight(mast, b);
                        o.beacons.push_back(mul(m, V(l.x * p.s.x, l.y * p.s.y, l.z * p.s.z)));
                    }
                o.parts.push_back(p);
                if (owners) o.owner.push_back((int)i);
            }
    }
    for (vec3 l : a.lamps) o.lamps.push_back(mul(at, l * k));
}
static void makeAsset(const Asset& a, bool hang, TileData& o) { // by itself, for the catalog
    o.reset();
    o.hang = hang;
    o.base = hang ? hangtown::CEIL : 0;
    Xf at = xfIdent();
    at.t = V(256, o.base, 256);
    if (hang) {
        at.y = -at.y;
        at.z = -at.z;
    }
    stamp(a, at, 1, V(1, 1, 1), 0, o, true);
}
static Asset assetFrom(const TileData& t, const Xf& at, const std::string& name) { // take parts apart again, as seen from a frame
    Asset a;
    a.name = name;
    const float D = 180 / PI;
    auto in = [&](vec3 v) { return V(dot(v, at.x), dot(v, at.y), dot(v, at.z)); };
    for (Part p : t.parts) {
        Piece q = newPiece(p.mesh);
        q.s = p.s;
        p.s = V(1, 1, 1);
        Xf m = partXf(p), k = { in(m.x), in(m.y), in(m.z), in(m.t - at.t) };
        anglesOf(k, q.yaw, q.pitch, q.roll);
        q.yaw *= D;
        q.pitch *= D;
        q.roll *= D;
        q.p = k.t;
        q.tint = p.tint;
        q.mat = p.mat;
        q.tex = p.tex;
        q.seed = p.seed;
        a.pieces.push_back(q);
    }
    for (vec3 l : t.lamps) a.lamps.push_back(in(l - at.t));
    return a;
}
static Xf standAt(vec3 p, float yaw, bool hang) { // a frame on the ground: up is away from it
    Xf m = turnXf(p, yaw, 0, 0);
    if (hang) {
        m.y = -m.y;
        m.z = -m.z;
    }
    return m;
}
static Asset assetFromObject(int id, u32 seed, const float* v) {
    TileData t;
    hangtown::makeObject(id, seed, v, false, t);
    Asset a = assetFrom(t, standAt(V(256, 0, 256), 0, false), hangtown::object(id).name);
    a.from = std::string("object:") + a.name;
    return a;
}

static std::string assetText(const Asset& a);
// Whatever was grown in it comes out as another one of its kind. 0 is the thing itself.
static AssetP variantOf(const AssetP& a, int variant) {
    static std::mutex mx;
    static std::map<std::string, AssetP> made;
    bool any = false;
    if (a && variant)
        for (const Piece& q : a->pieces) any = any || lib().m[q.mesh].grown;
    if (!any) return a;
    std::string key = std::to_string(variant) + assetText(*a);
    std::lock_guard<std::mutex> k(mx);
    AssetP& o = made[key];
    if (o) return o;
    auto b = std::make_shared<Asset>(*a);
    for (Piece& q : b->pieces) {
        grow::Made g;
        if (!grow::parse(lib().m[q.mesh].name, g)) continue;
        g.seed += variant * 101;
        q.mesh = grow::meshOf(g);
    }
    if (made.size() > 400) made.clear();
    return made[key] = b;
}

// "mesh:birch", "grown:oak", "object:house", or "asset:something of yours" which has to be handed over with the world that uses it
static AssetP assetFor(const std::string& what, const std::vector<AssetP>* own, int variant) {
    static std::mutex mx;
    static std::map<std::string, AssetP> made;
    size_t c = what.find(':');
    std::string kind = what.substr(0, c), name = c == std::string::npos ? "" : what.substr(c + 1);
    if (kind == "asset") {
        if (own)
            for (const AssetP& a : *own)
                if (a->name == name) return variantOf(a, variant);
        return AssetP();
    }
    std::string key = what + "/" + std::to_string(variant);
    std::lock_guard<std::mutex> k(mx);
    auto it = made.find(key);
    if (it != made.end()) return it->second;
    auto a = std::make_shared<Asset>();
    if (kind == "mesh") {
        int m = plants::meshOf(name);
        if (m < 0) return AssetP();
        a->name = name;
        for (const plants::Info& i : plants::INFO)
            if (name == i.mesh) a->name = i.name;
        a->from = what;
        Piece q = newPiece(m);
        q.tint = V(1, 1, 1);
        if (name == "stone" || name == "boulder" || name == "slab_rock") q.tint = V(.56f, .52f, .48f), q.tex = 1.6f;
        if (name == "rock_a" || name == "rock_b") { // these hang down from their thick end: turned over, 12 m tall
            q.mat = MAT_ROCK;
            q.tint = V(.56f, .47f, .43f);
            q.s = V(3, 12, 3);
            q.roll = 180;
            q.p.y = -.5f;
        }
        if (!name.compare(0, 5, "shape") || name == "block") q.tint = V(.80f, .76f, .70f), q.p.y = .5f;
        a->pieces.push_back(q);
    } else if (kind == "grown") {
        const grow::Preset* p = grow::preset(name);
        if (!p) return AssetP();
        a->name = name;
        a->from = what;
        Piece q = newPiece(grow::meshOf(grow::madeOf(*p, 7 + variant * 101)));
        q.tint = V(1, 1, 1);
        a->pieces.push_back(q);
    } else if (kind == "object") {
        int id = -1;
        for (int i = 0; i < hangtown::O_COUNT; i++)
            if (name == hangtown::object(i).name) id = i;
        if (id < 0) return AssetP();
        *a = assetFromObject(id, 7 + variant * 31, hangtown::object(id).def);
    } else
        return AssetP();
    made[key] = a;
    return a;
}

// ---- as text. One line for the name, one for each piece, one for each lamp
static std::string assetText(const Asset& a) {
    std::string o = "asset=" + a.name + "\n";
    char b[1600];
    for (const Piece& q : a.pieces) {
        snprintf(b, sizeof b, "piece=%s %d %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %d %.9g %.9g %.9g %.9g %d\n", lib().m[q.mesh].name.c_str(), q.mat, q.p.x, q.p.y, q.p.z, q.yaw, q.pitch, q.roll, q.s.x, q.s.y,
                 q.s.z, q.tint.x, q.tint.y, q.tint.z, q.tex, q.seed, q.copies, q.step.x, q.step.y, q.step.z, q.turn, q.mirror);
        o += b;
    }
    for (vec3 l : a.lamps) {
        snprintf(b, sizeof b, "light=%.9g %.9g %.9g\n", l.x, l.y, l.z);
        o += b;
    }
    return o;
}
static bool assetLine(Asset& a, const std::string& k, const std::string& v) {
    if (k == "piece") {
        char nm[1024];
        Piece q = newPiece(0);
        if (sscanf(v.c_str(), "%1023s %d %f %f %f %f %f %f %f %f %f %f %f %f %f %f %d %f %f %f %f %d", nm, &q.mat, &q.p.x, &q.p.y, &q.p.z, &q.yaw, &q.pitch, &q.roll, &q.s.x, &q.s.y, &q.s.z, &q.tint.x, &q.tint.y, &q.tint.z, &q.tex, &q.seed,
                   &q.copies, &q.step.x, &q.step.y, &q.step.z, &q.turn, &q.mirror) != 22) return false;
        q.mesh = plants::meshOf(nm);
        q.copies = tmax(1, tmin(q.copies, 200));
        q.mat = tmax(0, tmin(q.mat, 6));
        if (q.mesh < 0) return true; // a model that is no longer there: leave it out
        a.pieces.push_back(q);
        return true;
    }
    if (k == "light") {
        vec3 l;
        if (sscanf(v.c_str(), "%f %f %f", &l.x, &l.y, &l.z) != 3) return false;
        a.lamps.push_back(l);
        return true;
    }
    return false;
}
