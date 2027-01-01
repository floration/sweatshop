// eartest.inl - part of main.cpp, the "sound" check: is a sound where it should be? The ears look along -z, x is right
static int testEars() {
    static short b[Audio::N * 2];
    const vec3 none = V(0, 0, 0);
    int bad = 0;
    A.ok = true, A.volume = .8f, A.musicVol = 0, A.wind = 0, A.rain = 0;
    auto hush = [&]() {
        A.voices.clear(), A.squeeze = A.duck = 0;
        A.ears.p = A.ears.v = V(0, 0, 0), A.ears.r = V(1, 0, 0), A.ears.u = V(0, 1, 0), A.ears.f = V(0, 0, -1);
    };
    struct Got {
        float l, r, lag, high;
    };
    auto shot1 = [&](vec3 p, float wall) { // one rifle shot from there: how loud on each side, which ear is first, how much of it is bright
        hush(), A.at(S_R0, p, .5f, 1, none, 0);
        for (auto& v : A.voices) v.pos = 0, v.wall = v.wallTo = wall, v.s = &A.snd[S_R0][0];
        std::vector<float> l, r;
        for (int k = 0; k < 30; k++) {
            A.mixInto(b);
            for (int i = 0; i < Audio::N; i++) l.push_back(b[i * 2] / 32000.0f), r.push_back(b[i * 2 + 1] / 32000.0f);
        }
        Got g = {};
        Filter f;
        float sum = 0, best = -1;
        for (size_t i = 0; i < l.size(); i++) g.l += l[i] * l[i], g.r += r[i] * r[i], f.go(l[i] + r[i], 5000), g.high += f.hi * f.hi, sum += (l[i] + r[i]) * (l[i] + r[i]);
        for (int lag = -45; lag <= 45; lag++) {
            float c = 0;
            for (size_t i = 50; i + 50 < l.size(); i++) c += l[i] * r[i + lag];
            if (c > best) best = c, g.lag = lag / 44.1f;
        }
        g.l = 10 * log10f(g.l + 1e-9f), g.r = 10 * log10f(g.r + 1e-9f), g.high = 10 * log10f(g.high / tmax(sum, 1e-9f) + 1e-9f);
        return g;
    };
    static const struct {
        const char* n;
        vec3 p;
    } AT[7] = { { "ahead", { 0, 0, -10 } }, { "ahead right", { 7, 0, -7 } }, { "right", { 10, 0, 0 } }, { "behind", { 0, 0, 10 } }, { "left", { -10, 0, 0 } }, { "above", { 0, 10, 0 } }, { "below", { 0, -10, 0 } } };
    Got got[7];
    for (int i = 0; i < 7; i++) got[i] = shot1(AT[i].p, 0), LOG("ears %-12s left %6.1f dB, right %6.1f dB, left ear first by %5.2f ms, bright %5.1f dB", AT[i].n, got[i].l, got[i].r, got[i].lag, got[i].high);
    // the thump of a shot goes round a head, so the levels differ by little; the time between the ears is what tells the side
    if (!(got[2].r > got[2].l + 2 && got[2].lag < -.4f && got[4].l > got[4].r + 2 && got[4].lag > .4f)) LOG("EARS: left and right are wrong"), bad++;
    if (fabsf(got[0].high - got[3].high) < .5f || fabsf(got[5].high - got[6].high) < .5f) LOG("EARS: front and back, or above and below, sound alike"), bad++;
    const Got open = shot1(V(0, 0, -20), 0), shut = shot1(V(0, 0, -20), 1);
    LOG("ears behind a wall: %.1f dB quieter, %.1f dB less of it bright", open.l - shut.l, open.high - shut.high);
    if (shut.l > open.l - 2) LOG("EARS: a wall does nothing"), bad++;
    { // a sound on the right, and you turn round while it lasts
        hush(), A.at(S_BIGBOOM, V(20, 0, 0), .5f, 1, none, 0);
        float l[2] = {}, r[2] = {};
        for (int k = 0; k < 120; k++) {
            if (k == 60) A.ears.r = V(-1, 0, 0), A.ears.f = V(0, 0, 1);
            A.mixInto(b);
            for (int i = 0; i < Audio::N; i++) l[k / 60] += fabsf((float)b[i * 2]), r[k / 60] += fabsf((float)b[i * 2 + 1]);
        }
        LOG("ears turning round: right over left %.2f before, %.2f after", r[0] / l[0], r[1] / l[1]);
        if (!(r[0] > l[0] && r[1] < l[1])) LOG("EARS: it turned with your head"), bad++;
    }
    { // a full room: a near shot has to get in, and the time all of it takes
        auto fill = [&](float gain) {
            hush();
            for (int k = 0; k < Audio::ROOM; k++) {
                Audio::Voice v = {};
                v.s = &A.snd[S_WIN][0], v.rate = 1, v.vol = 1, v.id = S_WIN, v.p = V(cosf((float)k) * 30, (float)(k % 9), sinf((float)k) * 30), v.v = V(20, 0, 9), v.gain = gain;
                A.voices.push_back(v);
            }
        };
        fill(.1f);
        const u32 had = A.voiceNo;
        A.at(S_R1, V(3, 0, -3), .8f, 1, none, 0);
        if (A.voiceNo == had) LOG("EARS: a near shot was dropped"), bad++;
        fill(.1f);
        const double t = clockMs();
        for (int k = 0; k < 200; k++) A.mixInto(b);
        LOG("ears: %d moving sounds take %.3f ms of every 10", Audio::ROOM, (clockMs() - t) / 200);
    }
    { // what the walls do on a real map, and what asking costs
        W.make(MAP_1);
        int n = 0, half = 0, full = 0;
        const double t = clockMs();
        for (int i = 0; i < W.bases; i++)
            for (int k = 0; k < 300; k++) {
                const float a = k * 2.4f, e = k * 1.1f, d0 = 20 + k % 7 * 12.0f, d1 = 5 + k % 11 * 20.0f;
                vec3 ear = W.site[i].p + V(cosf(a) * d0, 0, sinf(a) * d0), p = ear + V(cosf(e) * d1, 0, sinf(e) * d1);
                ear.y = W.heightAt(ear.x, ear.z) + 1.6f, p.y = W.heightAt(p.x, p.z) + 1.2f;
                const float x = Audio::behind(W, ear, p);
                n++, half += x == .5f, full += x == 1;
            }
        LOG("ears on a map: %d%% open, %d%% over the top, %d%% shut off, %.1f us each", 100 * (n - half - full) / n, 100 * half / n, 100 * full / n, (clockMs() - t) * 1000 / n);
    }
    if (FILE* w = fopen("shots\\sound_3d.wav", "wb")) { // to listen to with headphones
        const int SECS = 18, bytes = SECS * 44100 * 4;
        struct { char a[4]; int b; char c[8]; int d; short e, f; int g, h; short i, j; char k[4]; int l; } head = { { 'R', 'I', 'F', 'F' }, bytes + 36, { 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ' }, 16, 1, 2, 44100, 44100 * 4, 4, 16, { 'd', 'a', 't', 'a' }, bytes };
        fwrite(&head, sizeof head, 1, w);
        hush();
        for (int k = 0; k < SECS * 100; k++) { // a rifle goes once around you, a gunship passes over your head, then a rifle, and a wall comes between
            const float t = k / 100.0f, a = t / 8 * 2 * PI;
            if (k < 800 && k % 25 == 0) A.at(S_R0, V(sinf(a) * 9, 0, -cosf(a) * 9), .8f, 1, none, 0);
            if (k >= 850 && k < 1450 && k % 33 == 0) A.at(S_FLY, V((t - 11.5f) * 32, 14, -6), 1.6f, .8f, V(32, 0, 0), 0);
            if (k >= 1500 && k % 25 == 0) {
                A.at(S_R0, V(8, 0, -12), .8f, 1, none, 0);
                if (k >= 1650 && !A.voices.empty()) A.voices.back().wall = A.voices.back().wallTo = 1;
            }
            A.mixInto(b), fwrite(b, sizeof b, 1, w);
        }
        fclose(w);
    }
    hush(), A.ok = false;
    return bad;
}
