// shelter.h - the shadow map of the weather: how far down rain and snow get (the balls of the steel hail each find out by themselves, hail.h) before something is in their way. Like a shadow map of the sun, only that it's looked at
// along the way things fall, so wind blows them in under the edge of a roof, and a slanted roof keeps off what's downwind of it.
// The ground is cut into squares of 20 cm. Everything that lands in the same square came down the same slanted line, so one look along that line is enough for all of it.
// Only squares that something falls on are worked out, and they're kept until the wind, the zone or how high up you are changes.
struct Shelter {
    static constexpr float CELL = .20f; enum { N = 512, MAPS = 5, RAIN = 0, SNOW = 1 };   // snow: four of them, as slow flakes are blown further than fast ones
    static float reach(const World& w) { return w.city() ? 9.0f : 30.0f; }   // how high up it starts. Between buildings that never end it has to be low, or wind would keep the streets dry
    struct Sq { int x, z; float y; u32 age; };
    struct Map { std::vector<Sq> sq; vec3 fall = V(0, 0, 0); float top = 0; u32 age = 1; const World* of = 0; u32 seed = 0; float size = 0; } map[MAPS];
    int left = 0, looked = 0, unknown = 0;   // how many looks are left in this frame; for the self-test: how many there were, and how many had to wait
    void forget() { for (auto& m : map) m.age++; }
    void frame(int looks) { left = looks; looked = unknown = 0; }
    void use(int k, const World& w, vec3 fall, float camY) {   // before asking about a kind of weather in this frame
        Map& m = map[k]; const float R = reach(w), up = m.top - camY; if (m.sq.empty()) m.sq.assign(N * N, Sq{ 0, 0, 0, 0 });
        if (m.of != &w || m.size != WORLD || len(m.fall - fall) > .01f || up < R * .75f || up > R * 1.4f) { m.age++; m.of = &w; m.size = WORLD; m.fall = fall; m.top = camY + R; } }
    bool open(int k, const World& w, vec3 p, float* at = 0) {   // does it get down to there. at: how high up it lands on that line, -1e9: nowhere, or not known yet
        if (at) *at = -1e9f; Map& m = map[k]; if (p.y >= m.top) return true; const float s = 1 / m.fall.y; const vec3 o = canon(V(p.x - m.fall.x * s * p.y, 0, p.z - m.fall.z * s * p.y)); const int x = (int)floorf(o.x / CELL), z = (int)floorf(o.z / CELL);   // where its line goes through height 0
        Sq& q = m.sq[(z & (N - 1)) * N + (x & (N - 1))]; if (q.age != m.age || q.x != x || q.z != z) { if (left <= 0) { unknown++; return false; } left--; looked++; q = { x, z, land(w, m, V((x + .5f) * CELL, 0, (z + .5f) * CELL)), m.age }; }
        if (at) *at = q.y; return p.y > q.y; }
    static float land(const World& w, const Map& m, vec3 o) {   // drops and flakes fit through a grating
        const float s = 1 / m.fall.y, low = m.top - reach(w) * 1.4f - 16; const vec3 a = canon(o + V(m.fall.x * s * m.top, m.top, m.fall.z * s * m.top)), d = m.fall * ((low - m.top) * s); const float t = w.trace(a, d, TR_BULLET, 0); return t <= 1 ? m.top + (low - m.top) * t : -1e9f; }
};
