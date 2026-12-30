// looktest.h - "look": the picture before and after, every curve, each effect by itself, what each costs, and a walk with the smoothing on.
static void lookShot(const std::string& name) {
    shot(name.c_str(), false);
    for (int i = 0; i < 40; i++) A.r.grab(&A.f, A.ui.v, A.vpX, A.vpY, A.vpW, A.vpH, false, false); // the card has to wake up before its times mean anything
    LOG("  %s: shadows %.2f (all four maps: %.1f %.1f %.1f %.1f M triangles, %d things), scene %.2f, effects %.2f, all %.2f ms", name.c_str(), A.r.gpuMs[0], A.r.castIn[0] / 1e6, A.r.castIn[1] / 1e6, A.r.castIn[2] / 1e6, A.r.castIn[3] / 1e6, (int)A.f.cast.size(), A.r.gpuMs[1], A.r.gpuMs[2], A.r.gpuMs[4]);
}
static float lumOfShot() {
    const u8* p = A.r.grab(&A.f, A.ui.v, A.vpX, A.vpY, A.vpW, A.vpH, false);
    double s = 0;
    for (size_t i = 0; i < (size_t)A.W * A.H * 4; i += 4) s += p[i] * .3 + p[i + 1] * .59 + p[i + 2] * .11;
    return (float)(s / ((double)A.W * A.H));
}
static void standAt(float x, float z, float yaw, float pitch) {
    A.cam = Cam{ V(x, 20, z), yaw * PI / 180, pitch * PI / 180, 6, 0, 0 };
    A.airy = A.reframe = false, A.walkDt = 1, A.noteT = 0;
    settle();
    A.reframe = false, A.walkDt = 1;
}
static void lookTest(bool worlds_, bool curves, bool parts, bool move) {
    const Looks def = Looks::def();
    A.look = LOOK_SMOOTH;
    auto home = [&] {
        A.show(deepScene("the way home"));
        A.time = 30;
        settle();
    };
    if (worlds_) {
        home();
        static const struct {
            const char* name;
            float x, z, yaw, pitch;
        } AT[] = { { "meadow", 266, 404, -8, 9 }, { "house", 220, 326, -28, 4 }, { "shore", 168, 285, 42, 14 }, { "under", 226, 172, 36, 38 }, { "pond", 130, 408, 28, 6 }, { "ground", 256, 386, -4, -28 } };
        for (auto& q : AT)
            for (int on = 0; on < 2; on++) {
                A.lk = on ? def : Looks();
                standAt(q.x, q.z, q.yaw, q.pitch);
                lookShot(std::string("look_") + q.name + (on ? "_b" : "_a"));
            }
        for (int i = 0; i < 6; i++) { // other kinds of world: from above, a town, hanging, a cave, a ball, a thing by itself
            Scene s = firstScene();
            static const char* const N[6] = { "town", "hang", "blocks", "ball", "object", "flower" };
            if (i == 0) s.land = recipeOf(1, 1, 4242);
            if (i == 1) s.land = recipeOf(0, 1, 4242);
            if (i == 2) s.land = recipeOf(1, 6, 4242), s.lay.block = 2;
            if (i == 3) s.land = recipeOf(1, 6, 4242), s.lay.mode = LAY_SURFACE, s.lay.shape = SURF_SPHERE, s.lay.wraps = 1;
            if (i == 4) s.kind = 1, setObject(s, hangtown::O_CRANE);
            if (i == 5) s = deepScene("the last flower");
            A.lk = Looks();
            A.show(s);
            A.reframe = false;
            settle();
            for (int on = 0; on < 2; on++) {
                A.lk = on ? def : Looks();
                lookShot(std::string("look_") + N[i] + (on ? "_b" : "_a"));
            }
        }
    }
    if (curves) {
        home();
        standAt(168, 285, 42, 14);
        A.lk = def;
        float lo = 1e9f, hi = 0;
        for (int i = 0; i < CURVE_N; i++) {
            A.lk.curve = i;
            char n[40];
            snprintf(n, sizeof n, "look_curve%02d", i);
            shot(n, false);
            const float l = lumOfShot();
            LOG("  %s: brightness %.1f", CURVES[i], l);
            if (i) lo = tmin(lo, l), hi = tmax(hi, l);
        }
        CHECK(lo > 40 && hi / lo < 1.5f, "every curve is about as bright: %.0f to %.0f of 255", lo, hi);
    }
    if (parts) {
        home();
        for (int i = 0; i <= LK_N; i++) { // what each of them costs, by leaving it out
            if (i < LK_N && (i <= LK_RANGE || i == LK_SOFT || i == LK_AOSIZE)) continue;
            A.lk = def;
            if (i < LK_N) A.lk.v[i] = 0;
            standAt(168, 285, 42, 14);
            lookShot(std::string("look_no_") + (i < LK_N ? LOOK_KNOBS[i].key : "nothing"));
        }
        A.lk = def;
        A.lk.taa = false;
        lookShot("look_no_taa");
    }
    if (move) { // walking and turning: the last frame of a run beside the same view at rest
        home();
        A.lk = def;
        standAt(256, 386, -4, 2);
        A.panels = false;
        A.target();
        const Cam from = A.cam;
        float ms[5] = {}, cpu = 0;
        for (int i = 0; i < 40; i++) {
            A.cam = from;
            A.cam.p.z -= i * .023f;
            A.cam.yaw += i * .004f;
            A.time = 30 + i / 60.0f;
            A.walkDt = 1;
            const double t0 = now_();
            A.build(A.vpW / (float)A.vpH, A.r.view.h);
            if (i >= 24) cpu += (float)(now_() - t0) * 1000 / 16;
            A.r.grab(&A.f, A.ui.v, A.vpX, A.vpY, A.vpW, A.vpH, false, false);
            for (int k = 0; k < 5 && i >= 24; k++) ms[k] += A.r.gpuMs[k] / 16;
        }
        LOG("  walking, 16 frames: shadows %.2f, scene %.2f, effects %.2f, all %.2f ms; getting it ready %.2f ms", ms[0], ms[1], ms[2], ms[4], cpu);
        const u8* p = A.r.readback.p;
        std::vector<u8> rgb((size_t)A.W * A.H * 3), still;
        for (size_t i = 0; i < (size_t)A.W * A.H; i++)
            for (int c = 0; c < 3; c++) rgb[i * 3 + c] = p[i * 4 + c];
        savePng(g_dir + "test_results\\look_moving.png", A.W, A.H, 3, 8, rgb.data(), A.W * 3);
        p = A.r.grab(&A.f, A.ui.v, A.vpX, A.vpY, A.vpW, A.vpH, false);
        double e = 0;
        for (size_t i = 0; i < (size_t)A.W * A.H; i++)
            for (int c = 0; c < 3; c++) e += abs(rgb[i * 3 + c] - p[i * 4 + c]);
        e /= (double)A.W * A.H * 3;
        CHECK(e < 9, "moving it looks like standing still: %.1f of 255 apart", e);
        shot("look_still", false);
    }
    A.lk = def;
    A.curveList = true;
    if (worlds_) {
        A.show(firstScene());
        shot("look_panel", true);
        A.scrollR = A.pictureY - 12;
        shot("look_panel", true);
        A.scrollR = 0;
    }
    A.curveList = false;
    A.lk = Looks();
}
