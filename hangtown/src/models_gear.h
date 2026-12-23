// models_gear.h - what you carry. Metres, barrel along -z, the hand on the grip at (0, -.07, .03).
// Muzzles, grips and where the left hand rests are used by Scene::hands: move them there too if they move here.
#pragma once

inline void ModelBuilder::gear() {
    const vec3 cream = V(.86f, .82f, .74f), shade = V(.66f, .62f, .55f), orange = V(.90f, .45f, .22f), dark = V(.17f, .18f, .20f),
               black = V(.055f, .055f, .065f), steel = V(.46f, .48f, .51f), teal = V(.30f, .42f, .46f), sea = V(.36f, .50f, .54f),
               wood = V(.52f, .33f, .22f), grain = V(.42f, .26f, .17f), brass = V(.80f, .60f, .28f), glowing = V(1, .50f, .25f);
    auto grip = [&](float z, vec3 c, vec3 c2) { // slanted, with a swell for the palm and grooves for the fingers
        use(c);
        slab({ { z - .024f, .004f },
               { z + .030f, .004f },
               { z + .034f, -.030f },
               { z + .058f, -.125f },
               { z + .050f, -.138f },
               { z + .008f, -.138f },
               { z + .002f, -.120f },
               { z - .012f, -.050f } },
             -.019f, .019f, .006f);
        use(c2);
        for (int k = 0; k < 4; k++) {
            float y = -.040f - k * .020f, q = z - .012f + (-.040f - y) * .19f;
            box(-.0205f, y - .005f, q + .006f, .0205f, y + .005f, q + .030f);
        }
    };
    auto trigger = [&](float z, float y, float L) { // guard and trigger
        use(dark);
        tube({ V(0, y, z - L), V(0, y - .034f, z - L + .010f), V(0, y - .040f, z - L * .5f), V(0, y - .034f, z - .004f) }, .0045f,
             .0045f, 4);
        use(steel);
        tube({ V(0, y, z - L * .45f), V(0, y - .014f, z - L * .52f), V(0, y - .028f, z - L * .40f) }, .0045f, .003f, 4);
    };

    begin(M_RIFLE);
    use(cream); // receiver
    slab({ { .105f, -.010f },
           { .110f, .040f },
           { .090f, .060f },
           { -.300f, .060f },
           { -.335f, .046f },
           { -.340f, .004f },
           { -.300f, -.014f } },
         -.026f, .026f, .006f);
    use(orange);
    for (int s = -1; s <= 1; s += 2) {
        slab({ { .060f, .010f }, { .072f, .024f }, { -.180f, .024f }, { -.194f, .010f } }, s > 0 ? .0255f : -.0275f,
             s > 0 ? .0275f : -.0255f, .0005f);
        use(shade);
        slab({ { -.215f, .000f }, { -.215f, .046f }, { -.300f, .046f }, { -.318f, .034f }, { -.318f, .004f } },
             s > 0 ? .025f : -.028f, s > 0 ? .028f : -.025f, .001f);
        use(steel);
        bolt(V(s * .026f, -.002f, .090f), V((float)s, 0, 0), .005f);
        bolt(V(s * .026f, -.002f, -.105f), V((float)s, 0, 0), .005f);
        bolt(V(s * .028f, .025f, -.300f), V((float)s, 0, 0), .005f);
        use(orange);
    }
    use(black); // ejection port with the bolt showing
    box(.0255f, .030f, -.110f, .0272f, .050f, -.030f);
    use(steel);
    box(.0265f, .033f, -.098f, .0285f, .047f, -.045f);
    cyl(V(.026f, .040f, -.020f), V(.046f, .043f, -.016f), .005f, .006f, 6);
    use(dark); // top rail
    box(-.012f, .058f, -.500f, .012f, .066f, .080f);
    for (int k = 0; k < 14; k++) box(-.013f, .066f, -.490f + k * .041f, .013f, .071f, -.468f + k * .041f);
    use(cream); // hand guard, eight-sided, with slots
    lathe(V(0, .028f, -.335f), V(0, 0, -1),
          { { 0, .022f }, { .004f, .034f }, { .170f, .031f }, { .182f, .022f }, { .182f, .012f } }, 8, PI / 8);
    use(black);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 4; k++)
            slab({ { -.362f - k * .036f, .019f },
                   { -.368f - k * .036f, .038f },
                   { -.386f - k * .036f, .038f },
                   { -.380f - k * .036f, .019f } },
                 s > 0 ? .0270f : -.0318f, s > 0 ? .0318f : -.0270f, 0);
    use(dark); // underslung grip
    slab({ { -.395f, -.002f }, { -.470f, -.002f }, { -.462f, -.020f }, { -.405f, -.020f } }, -.014f, .014f, .003f);
    use(steel); // barrel and brake
    lathe(V(0, .028f, -.50f), V(0, 0, -1), { { 0, .013f }, { .100f, .012f } }, 8);
    use(dark);
    lathe(V(0, .028f, -.595f), V(0, 0, -1),
          { { 0, .014f },
            { .006f, .021f },
            { .034f, .021f },
            { .038f, .016f },
            { .048f, .016f },
            { .052f, .022f },
            { .072f, .022f },
            { .076f, .016f },
            { .086f, .016f },
            { .090f, .022f },
            { .125f, .020f },
            { .125f, .009f },
            { .095f, .009f },
            { .095f, 0 } },
          8);
    use(cream); // stock: cheek rest over an open frame
    slab({ { .100f, .046f }, { .110f, .006f }, { .200f, .004f }, { .322f, -.006f }, { .325f, .040f }, { .240f, .050f } }, -.019f,
         .019f, .006f);
    slab({ { .285f, .010f }, { .325f, .010f }, { .325f, -.110f }, { .300f, -.110f }, { .286f, -.080f } }, -.019f, .019f, .005f);
    slab({ { .108f, -.012f }, { .108f, .010f }, { .300f, -.072f }, { .300f, -.100f } }, -.013f, .013f, .004f);
    use(orange);
    box(-.0195f, .012f, .240f, .0195f, .022f, .284f);
    use(dark);
    slab({ { .322f, .046f }, { .342f, .036f }, { .344f, -.104f }, { .322f, -.114f } }, -.022f, .022f, .006f);
    for (int k = 0; k < 5; k++) box(-.018f, -.086f + k * .025f, .342f, .018f, -.078f + k * .025f, .347f);
    grip(.018f, dark, black);
    trigger(-.004f, -.010f, .070f);
    use(shade); // magazine well, and a curved magazine with a window
    slab({ { -.075f, -.006f }, { -.150f, -.006f }, { -.158f, -.034f }, { -.082f, -.034f } }, -.022f, .022f, .004f);
    use(teal);
    slab({ { -.082f, -.030f }, { -.148f, -.030f }, { -.158f, -.100f }, { -.092f, -.104f } }, -.016f, .016f, .004f);
    slab({ { -.092f, -.102f }, { -.158f, -.098f }, { -.180f, -.176f }, { -.116f, -.190f } }, -.016f, .016f, .004f);
    use(orange);
    slab({ { -.112f, -.186f }, { -.184f, -.172f }, { -.187f, -.182f }, { -.115f, -.198f } }, -.019f, .019f, .003f);
    use(brass);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 4; k++)
            box(s * .0162f - .001f, -.060f - k * .026f, -.128f - k * .006f, s * .0162f + .001f, -.048f - k * .026f,
                -.102f - k * .006f);
    use(dark); // sight: a hood round a dot
    box(-.020f, .066f, -.052f, .020f, .076f, .012f);
    for (int s = -1; s <= 1; s += 2)
        slab({ { -.048f, .074f }, { -.040f, .116f }, { .002f, .116f }, { .008f, .074f } }, s > 0 ? .016f : -.021f,
             s > 0 ? .021f : -.016f, .001f);
    slab({ { -.040f, .112f }, { -.036f, .119f }, { -.002f, .119f }, { .002f, .112f } }, -.021f, .021f, .001f);
    use(steel);
    cyl(V(.020f, .080f, -.020f), V(.028f, .080f, -.020f), .008f, .008f, 7);
    use(dark); // front post in its ears
    slab({ { -.485f, .068f }, { -.478f, .092f }, { -.470f, .092f }, { -.462f, .068f } }, -.0025f, .0025f, 0);
    for (int s = -1; s <= 1; s += 2)
        slab({ { -.485f, .068f }, { -.480f, .096f }, { -.468f, .096f }, { -.462f, .068f } }, s > 0 ? .010f : -.013f,
             s > 0 ? .013f : -.010f, 0);
    on(glowing);
    box(-.0025f, .090f, -.045f, .0025f, .095f, -.043f);
    box(-.0025f, .092f, -.4775f, .0025f, .095f, -.4705f);
    off();
    end(M_RIFLE);

    begin(M_REVOLVER);
    use(cream); // the frame, above and below the cylinder
    slab({ { .062f, -.022f }, { .088f, .010f }, { .076f, .050f }, { .040f, .062f }, { .018f, .062f }, { .018f, -.026f } }, -.017f,
         .017f, .005f);
    slab({ { .020f, .052f }, { .020f, .064f }, { -.120f, .064f }, { -.120f, .052f } }, -.011f, .011f, .002f);
    slab({ { .020f, -.028f }, { .020f, -.040f }, { -.110f, -.036f }, { -.124f, -.026f } }, -.012f, .012f, .003f);
    slab({ { -.106f, .064f }, { -.106f, -.034f }, { -.142f, -.012f }, { -.142f, .060f } }, -.017f, .017f, .005f);
    use(steel); // barrel, the rod under it, and a vented rib on top
    lathe(V(0, .030f, -.136f), V(0, 0, -1),
          { { 0, .020f },
            { .230f, .0175f },
            { .234f, .021f },
            { .262f, .021f },
            { .266f, .018f },
            { .266f, .009f },
            { .240f, .009f },
            { .240f, 0 } },
          10);
    use(cream);
    slab({ { -.140f, .014f }, { -.140f, -.012f }, { -.300f, -.002f }, { -.330f, .014f } }, -.009f, .009f, .003f);
    use(steel);
    cyl(V(0, .002f, -.300f), V(0, .002f, -.345f), .005f, .005f, 6);
    box(-.007f, .058f, -.396f, .007f, .065f, -.130f);
    use(black);
    for (int k = 0; k < 5; k++) box(-.0076f, .050f, -.360f + k * .042f, .0076f, .058f, -.336f + k * .042f);
    use(sea); // cylinder with flutes
    lathe(V(0, .018f, .016f), V(0, 0, -1),
          { { 0, 0 }, { 0, .037f }, { .004f, .041f }, { .100f, .041f }, { .112f, .034f }, { .112f, 0 } }, 12);
    for (int k = 0; k < 6; k++) {
        float a = 2 * PI * k / 6 + PI / 6, b = 2 * PI * k / 6;
        vec3 o = V(cosf(a), sinf(a), 0), t = V(-o.y, o.x, 0), c = V(0, .018f, 0), z = V(0, 0, 1);
        use(teal);
        vec3 h[8] = { c + o * .034f - t * .007f + z * -.099f,  c + o * .034f + t * .007f + z * -.099f,
                      c + o * .034f + t * .007f + z * -.040f,  c + o * .034f - t * .007f + z * -.040f,
                      c + o * .0418f - t * .006f + z * -.099f, c + o * .0418f + t * .006f + z * -.099f,
                      c + o * .0418f + t * .003f + z * -.034f, c + o * .0418f - t * .003f + z * -.034f };
        hex(h);
        vec3 q = c + V(cosf(b), sinf(b), 0) * .025f;
        use(black);
        lathe(q + z * -.0965f, V(0, 0, -1), { { 0, .009f }, { .0005f, .009f }, { .0005f, 0 } }, 6);
        use(brass); // the six rounds, seen from behind
        lathe(q + z * .016f, z, { { 0, .0095f }, { .003f, .0095f }, { .003f, .004f }, { .0022f, 0 } }, 7);
    }
    use(steel); // hammer
    slab({ { .056f, .040f }, { .060f, .074f }, { .092f, .092f }, { .096f, .084f }, { .078f, .064f }, { .080f, .040f } }, -.006f,
         .006f, .002f);
    for (int k = 0; k < 3; k++) box(-.0065f, .080f + k * .004f, .080f + k * .006f, .0065f, .083f + k * .004f, .084f + k * .006f);
    use(dark); // rear sight
    box(-.012f, .064f, .020f, -.004f, .074f, .032f);
    box(.004f, .064f, .020f, .012f, .074f, .032f);
    use(wood);
    slab({ { .046f, -.010f },
           { .092f, .004f },
           { .104f, -.020f },
           { .110f, -.060f },
           { .142f, -.140f },
           { .132f, -.158f },
           { .092f, -.160f },
           { .078f, -.140f },
           { .066f, -.070f },
           { .050f, -.034f } },
         -.021f, .021f, .007f);
    use(grain);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 3; k++)
            box(s * .021f - .0008f, -.070f - k * .022f, .078f + k * .008f, s * .021f + .0008f, -.064f - k * .022f,
                .108f + k * .008f);
    use(brass);
    for (int s = -1; s <= 1; s += 2)
        lathe(V(s * .0205f, -.044f, .084f), V((float)s, 0, 0), { { 0, .010f }, { .002f, .008f }, { .002f, 0 } }, 8);
    slab({ { .090f, -.156f }, { .134f, -.154f }, { .132f, -.164f }, { .092f, -.166f } }, -.018f, .018f, .003f);
    trigger(.050f, -.032f, .066f);
    on(glowing);
    slab({ { -.392f, .064f }, { -.384f, .080f }, { -.376f, .080f }, { -.366f, .064f } }, -.003f, .003f, 0);
    off();
    end(M_REVOLVER);

    begin(M_SHOTGUN); // two barrels over a pump
    for (int s = -1; s <= 1; s += 2) {
        use(steel);
        lathe(V(s * .0175f, .040f, -.030f), V(0, 0, -1), { { 0, .018f }, { .655f, .0165f } }, 9);
        use(orange);
        lathe(V(s * .0175f, .040f, -.672f), V(0, 0, -1),
              { { 0, .0165f },
                { .004f, .0205f },
                { .052f, .0200f },
                { .056f, .017f },
                { .056f, .013f },
                { .020f, .012f },
                { .020f, 0 } },
              9);
        use(dark);
        lathe(V(s * .0175f, .040f, -.500f), V(0, 0, -1), { { 0, .017f }, { 0, .0205f }, { .016f, .0205f }, { .016f, .017f } }, 9);
    }
    use(dark); // rib and bead
    box(-.006f, .053f, -.715f, .006f, .060f, -.03f);
    for (int k = 0; k < 12; k++) box(-.0065f, .060f, -.690f + k * .054f, .0065f, .062f, -.665f + k * .054f);
    use(steel); // the tube the pump rides on
    lathe(V(0, .010f, -.030f), V(0, 0, -1), { { 0, .013f }, { .520f, .013f }, { .522f, .016f }, { .545f, .015f }, { .548f, 0 } },
          8);
    use(wood);
    lathe(V(0, .012f, -.290f), V(0, 0, -1), { { 0, .020f }, { .006f, .031f }, { .190f, .031f }, { .202f, .022f } }, 8, PI / 8);
    use(grain);
    for (int k = 0; k < 7; k++)
        lathe(V(0, .012f, -.312f - k * .024f), V(0, 0, -1),
              { { 0, .030f }, { .002f, .0335f }, { .008f, .0335f }, { .010f, .030f } }, 8, PI / 8);
    use(cream); // receiver
    slab({ { .118f, -.018f },
           { .134f, .022f },
           { .108f, .060f },
           { .070f, .070f },
           { -.036f, .068f },
           { -.044f, .056f },
           { -.044f, -.012f },
           { -.030f, -.024f } },
         -.031f, .031f, .007f);
    use(orange);
    for (int s = -1; s <= 1; s += 2) {
        slab({ { .096f, -.004f }, { .104f, .006f }, { -.030f, .006f }, { -.030f, -.004f } }, s > 0 ? .0305f : -.0325f,
             s > 0 ? .0325f : -.0305f, .0005f);
        use(steel);
        bolt(V(s * .031f, -.012f, .100f), V((float)s, 0, 0), .005f);
        bolt(V(s * .031f, .050f, -.026f), V((float)s, 0, 0), .005f);
        use(orange);
    }
    use(black);
    box(.0305f, .020f, -.020f, .0322f, .048f, .060f);
    use(steel);
    box(.0315f, .024f, -.012f, .0335f, .044f, .040f);
    use(dark); // spare shells on the side you can see
    box(-.0345f, .014f, -.026f, -.0305f, .026f, .088f);
    for (int k = 0; k < 5; k++) {
        float z = -.014f + k * .022f;
        use(orange);
        lathe(V(-.042f, -.002f, z), V(0, 1, 0), { { 0, 0 }, { 0, .0085f }, { .042f, .0085f } }, 7);
        use(brass);
        lathe(V(-.042f, .040f, z), V(0, 1, 0),
              { { 0, .0090f }, { .013f, .0092f }, { .014f, .0100f }, { .017f, .0100f }, { .017f, .003f }, { .0155f, 0 } }, 7);
    }
    use(wood); // stock
    slab({ { .108f, .052f }, { .112f, -.014f }, { .170f, -.034f }, { .366f, -.110f }, { .372f, .022f }, { .230f, .034f } },
         -.023f, .023f, .009f);
    use(grain);
    for (int s = -1; s <= 1; s += 2) {
        slab({ { .190f, .010f }, { .330f, .000f }, { .330f, -.006f }, { .190f, .003f } }, s > 0 ? .0225f : -.0235f,
             s > 0 ? .0235f : -.0225f, 0);
        slab({ { .190f, -.012f }, { .330f, -.032f }, { .330f, -.038f }, { .190f, -.018f } }, s > 0 ? .0225f : -.0235f,
             s > 0 ? .0235f : -.0225f, 0);
    }
    use(dark);
    slab({ { .364f, .026f }, { .386f, .018f }, { .386f, -.106f }, { .362f, -.114f } }, -.025f, .025f, .007f);
    use(brass);
    slab({ { .356f, .025f }, { .364f, .025f }, { .362f, -.112f }, { .354f, -.110f } }, -.0245f, .0245f, .002f);
    grip(.040f, wood, grain);
    trigger(.030f, -.020f, .074f);
    on(glowing);
    lathe(V(0, .060f, -.702f), V(0, 1, 0), { { 0, .004f }, { .006f, .004f }, { .008f, 0 } }, 6);
    box(-.005f, .069f, .020f, .005f, .0735f, .052f);
    off();
    end(M_SHOTGUN);

    begin(M_LAUNCHER);
    use(sea);
    lathe(V(0, .05f, .30f), V(0, 0, -1), { { 0, .072f }, { .80f, .072f } }, 14);
    use(cream); // flared ends, hollow
    lathe(V(0, .05f, -.440f), V(0, 0, -1),
          { { 0, .072f },
            { .008f, .084f },
            { .050f, .084f },
            { .056f, .078f },
            { .090f, .080f },
            { .130f, .090f },
            { .134f, .088f },
            { .130f, .070f },
            { .060f, .062f } },
          14);
    lathe(V(0, .05f, .270f), V(0, 0, 1),
          { { 0, .072f },
            { .008f, .082f },
            { .040f, .082f },
            { .046f, .076f },
            { .080f, .080f },
            { .150f, .104f },
            { .154f, .100f },
            { .150f, .090f },
            { .080f, .060f } },
          14);
    use(black);
    lathe(V(0, .05f, -.500f), V(0, 0, -1), { { 0, .063f }, { 0, 0 } }, 14);
    lathe(V(0, .05f, .350f), V(0, 0, 1), { { 0, .061f }, { 0, 0 } }, 14);
    use(orange); // bands, and the clamps that hold everything on
    lathe(V(0, .05f, -.165f), V(0, 0, -1), { { 0, .072f }, { .003f, .079f }, { .047f, .079f }, { .050f, .072f } }, 14);
    lathe(V(0, .05f, .175f), V(0, 0, -1), { { 0, .072f }, { .003f, .079f }, { .047f, .079f }, { .050f, .072f } }, 14);
    use(dark);
    for (int k = 0; k < 5; k++)
        lathe(V(0, .05f, -.250f - k * .036f), V(0, 0, -1),
              { { 0, .071f }, { .004f, .0765f }, { .014f, .0765f }, { .018f, .071f } }, 14);
    for (int s = -1; s <= 1; s += 2) {
        use(cream); // rails down both sides
        slab({ { .250f, .040f }, { .250f, .060f }, { -.150f, .060f }, { -.150f, .040f } }, s > 0 ? .070f : -.080f,
             s > 0 ? .080f : -.070f, .003f);
        use(orange);
        for (int k = 0; k < 5; k++)
            slab({ { .060f - k * .036f, .043f },
                   { .046f - k * .036f, .057f },
                   { .032f - k * .036f, .057f },
                   { .046f - k * .036f, .043f } },
                 s > 0 ? .0795f : -.0805f, s > 0 ? .0805f : -.0795f, 0);
        use(steel);
        bolt(V(s * .079f, .05f, -.190f), V((float)s, 0, 0), .008f);
        bolt(V(s * .079f, .05f, .150f), V((float)s, 0, 0), .008f);
    }
    use(dark); // carrying handle
    tube({ V(0, .115f, .130f), V(0, .165f, .110f), V(0, .170f, -.040f), V(0, .115f, -.070f) }, .010f, .010f, 6);
    use(dark); // sight box, on the side you look past
    slab({ { -.010f, .060f }, { -.004f, .128f }, { -.180f, .134f }, { -.214f, .116f }, { -.214f, .066f } }, -.132f, -.074f,
         .006f);
    use(cream);
    slab({ { -.206f, .066f }, { -.206f, .124f }, { -.236f, .132f }, { -.236f, .058f } }, -.136f, -.070f, .004f);
    use(steel);
    cyl(V(-.103f, .130f, -.090f), V(-.103f, .142f, -.090f), .012f, .012f, 8);
    use(teal);
    box(-.128f, .066f, -.239f, -.078f, .124f, -.2355f);
    use(black);
    box(-.127f, .066f, -.0055f, -.079f, .122f, -.0025f);
    use(dark); // hoses
    tube({ V(.060f, .000f, -.120f), V(.078f, -.030f, -.040f), V(.074f, -.020f, .080f), V(.056f, .004f, .140f) }, .008f, .008f, 5);
    grip(.018f, dark, black);
    trigger(-.004f, -.014f, .070f);
    use(dark);
    slab({ { -.205f, -.016f },
           { -.265f, -.016f },
           { -.262f, -.050f },
           { -.268f, -.120f },
           { -.255f, -.132f },
           { -.222f, -.132f },
           { -.214f, -.120f } },
         -.018f, .018f, .006f);
    use(black);
    for (int k = 0; k < 4; k++) box(-.0195f, -.056f - k * .018f, -.262f, .0195f, -.048f - k * .018f, -.216f);
    on(glowing);
    hoop(V(-.103f, .094f, -.002f), V(0, 0, 1), .014f, .0012f, 8, 3);
    box(-.1045f, .076f, -.0025f, -.1015f, .112f, -.0010f);
    box(-.121f, .0925f, -.0025f, -.085f, .0955f, -.0010f);
    off();
    end(M_LAUNCHER);

    begin(M_MISSILE);
    use(cream);
    lathe(V(0, 0, .30f), V(0, 0, -1), { { 0, .085f }, { .03f, .10f }, { .56f, .10f }, { .60f, .094f } }, 12);
    use(orange);
    lathe(V(0, 0, -.30f), V(0, 0, -1), { { 0, .094f }, { .05f, .088f }, { .12f, .068f }, { .19f, .034f }, { .22f, 0 } }, 12);
    use(dark);
    for (int k = 0; k < 2; k++)
        lathe(V(0, 0, .05f - k * .28f), V(0, 0, -1), { { 0, .098f }, { .004f, .105f }, { .026f, .105f }, { .03f, .098f } }, 12);
    lathe(V(0, 0, .28f), V(0, 0, 1), { { 0, .085f }, { .05f, .060f }, { .09f, .078f }, { .09f, .060f }, { .04f, .045f } }, 10);
    for (int k = 0; k < 4; k++) {
        float a = 2 * PI * k / 4 + PI / 4;
        vec3 o = V(cosf(a), sinf(a), 0), w = cross(o, V(0, 0, 1)), z = V(0, 0, 1);
        use(teal);
        fin3(o * .09f + z * .02f, o * .30f + z * .40f, o * .09f + z * .30f, w, .010f);
        use(orange);
        fin3(o * .09f + z * -.22f, o * .17f + z * -.10f, o * .09f + z * -.13f, w, .007f);
        use(steel);
        bolt(o * .100f + z * .18f, o, .012f);
    }
    on(V(1, .80f, .45f));
    lathe(V(0, 0, .32f), V(0, 0, 1), { { 0, .045f }, { .05f, .055f }, { .11f, .025f }, { .13f, 0 } }, 9);
    off();
    end(M_MISSILE);

    begin(M_SHIELD); // a curved plate, held by a bar behind it. faces -z, so what you see is its back
    {
        const int N = 10;
        auto at = [&](float a, float out) { return V(sinf(a) * (.42f + out), 0, -cosf(a) * (.42f + out) + .34f); };
        auto top = [](float a) { return .30f - .10f * a * a; };
        auto low = [](float a) { return -.36f + .28f * a * a; };
        auto patch = [&](float a0, float a1, float y00, float y01, float y10, float y11, float in, float out) { // a bent block
            vec3 i0 = at(a0, in), i1 = at(a1, in), o0 = at(a0, out), o1 = at(a1, out);
            vec3 h[8] = { o0 + V(0, y00, 0), o1 + V(0, y10, 0), i1 + V(0, y10, 0), i0 + V(0, y00, 0),
                          o0 + V(0, y01, 0), o1 + V(0, y11, 0), i1 + V(0, y11, 0), i0 + V(0, y01, 0) };
            hex(h);
        };
        for (int i = 0; i < N; i++) {
            float a0 = lerpf(-.62f, .62f, i / (float)N), a1 = lerpf(-.62f, .62f, (i + 1) / (float)N);
            bool rim = i == 0 || i == N - 1;
            use(rim ? orange : (i & 1) ? cream : V(.80f, .77f, .70f));
            patch(a0, a1, low(a0), top(a0), low(a1), top(a1), -.020f, 0);
            use(orange); // rims, top and bottom
            patch(a0, a1, top(a0) - .004f, top(a0) + .020f, top(a1) - .004f, top(a1) + .020f, -.030f, .010f);
            patch(a0, a1, low(a0) - .018f, low(a0) + .004f, low(a1) - .018f, low(a1) + .004f, -.030f, .010f);
            if (!rim) {
                use(shade); // armour bands across the front, padding across the back
                patch(a0, a1, .150f, .185f, .150f, .185f, 0, .010f);
                patch(a0, a1, -.215f, -.180f, -.215f, -.180f, 0, .010f);
                use(teal);
                patch(a0 + .008f, a1 - .008f, .020f, .100f, .020f, .100f, -.032f, -.018f);
                patch(a0 + .008f, a1 - .008f, -.180f, -.100f, -.180f, -.100f, -.032f, -.018f);
                use(steel);
                vec3 p = at((a0 + a1) * .5f, -.020f), n = V(-p.x, 0, .34f - p.z);
                bolt(p + V(0, top(a0) - .040f, 0), n, .007f);
                bolt(p + V(0, low(a0) + .040f, 0), n, .007f);
                bolt(at((a0 + a1) * .5f, .010f) + V(0, .1675f, 0), -n, .007f);
            }
        }
        use(dark); // uprights and the bar you hold
        for (int s = -1; s <= 1; s += 2) {
            patch(s * .30f - .035f, s * .30f + .035f, -.270f, .230f, -.270f, .230f, -.040f, -.020f);
            use(orange);
            patch(s * .30f - .022f, s * .30f + .022f, .115f, .135f, .115f, .135f, -.046f, -.036f);
            use(dark);
        }
        tube({ V(0, .080f, -.052f), V(0, .080f, .012f), V(0, .055f, .022f), V(0, -.135f, .022f), V(0, -.160f, .012f),
               V(0, -.160f, -.052f) },
             .011f, .011f, 7);
        use(wood);
        lathe(V(0, -.120f, .022f), V(0, 1, 0),
              { { 0, .012f }, { .004f, .018f }, { .070f, .020f }, { .136f, .018f }, { .140f, .012f } }, 8);
        use(orange); // an arrow on the front: this way
        for (int s = -1; s <= 1; s += 2) {
            vec3 a = at(0, .003f), b = at(s * .30f, .003f);
            quad(a + V(0, .080f, 0), b + V(0, -.040f, 0), b + V(0, -.100f, 0), a + V(0, .020f, 0), V(0, 0, -1));
            quad(a + V(0, -.020f, 0), b + V(0, -.140f, 0), b + V(0, -.170f, 0), a + V(0, -.050f, 0), V(0, 0, -1));
        }
        on(V(1, .72f, .30f));
        patch(-.12f, .12f, .150f, .163f, .150f, .163f, -.026f, -.019f);
        for (int s = -1; s <= 1; s += 2) patch(s * .44f - .02f, s * .44f + .02f, .200f, .240f, .200f, .240f, .009f, .013f);
        off();
    }
    end(M_SHIELD);

    begin(M_ARM); // a glove closed round something, a strap, and a sleeve with folds in it
    use(wood);
    slab({ { .050f, -.040f }, { .054f, .030f }, { -.020f, .034f }, { -.050f, .024f }, { -.052f, -.036f }, { -.010f, -.044f } },
         -.034f, .030f, .009f);
    for (int k = 0; k < 4; k++) { // fingers
        float y = .020f - k * .0175f, q = k == 0 ? .004f : k == 3 ? -.004f : 0;
        use(k & 1 ? wood : V(.56f, .36f, .24f));
        slab({ { -.044f, y - .0078f },
               { -.044f, y + .0078f },
               { -.070f - q, y + .0074f },
               { -.077f - q, y },
               { -.070f - q, y - .0074f } },
             -.036f, .024f, .004f);
        slab({ { -.030f, y - .0070f }, { -.030f, y + .0070f }, { -.068f - q, y + .0070f }, { -.068f - q, y - .0070f } }, .018f,
             .034f, .004f);
    }
    use(V(.56f, .36f, .24f)); // thumb
    tube({ V(-.030f, .026f, .020f), V(-.040f, .036f, -.015f), V(-.034f, .032f, -.048f) }, .012f, .009f, 6);
    use(grain); // knuckle guard, wrist strap and buckle
    slab({ { -.036f, .030f }, { -.030f, .042f }, { .010f, .042f }, { .016f, .032f } }, -.026f, .022f, .004f);
    lathe(V(0, -.005f, .044f), V(0, -.02f, 1), { { 0, .036f }, { .004f, .045f }, { .026f, .046f }, { .030f, .038f } }, 9);
    use(brass);
    box(-.014f, .036f, .050f, .014f, .046f, .070f);
    use(V(.40f, .58f, .62f)); // sleeve
    lathe(V(0, -.005f, .066f), V(0, -.02f, 1),
          { { 0, .036f },
            { .006f, .048f },
            { .040f, .052f },
            { .060f, .049f },
            { .105f, .058f },
            { .125f, .054f },
            { .180f, .065f },
            { .200f, .061f },
            { .355f, .078f } },
          9);
    use(V(.90f, .56f, .24f));
    lathe(V(0, -.005f, .068f), V(0, -.02f, 1), { { .006f, .046f }, { .008f, .0525f }, { .030f, .0545f }, { .032f, .050f } }, 9);
    use(V(.32f, .48f, .52f));
    slab({ { .215f, .044f }, { .215f, .060f }, { .300f, .066f }, { .300f, .048f } }, -.030f, .030f, .003f);
    end(M_ARM);

    begin(M_HOOK); // on the left wrist: a drum of rope, a barrel, and the claw itself
    use(V(.80f, .76f, .68f));
    slab({ { .200f, .030f }, { .205f, .062f }, { .170f, .078f }, { .010f, .082f }, { -.020f, .070f }, { -.020f, .032f } }, -.030f,
         .030f, .007f);
    use(orange);
    slab({ { .180f, .078f }, { .150f, .084f }, { .110f, .084f }, { .110f, .078f } }, -.010f, .010f, .001f);
    use(sea);
    for (int s = -1; s <= 1; s += 2)
        lathe(V(s * .030f, .055f, .130f), V((float)s, 0, 0),
              { { 0, .046f }, { .010f, .046f }, { .013f, .040f }, { .013f, .012f }, { .018f, .010f }, { .018f, 0 } }, 12);
    use(V(.90f, .62f, .28f)); // rope on the drum, showing through the top
    for (int k = 0; k < 6; k++) hoop(V(-.024f + k * .0096f, .055f, .130f), V(1, 0, 0), .040f, .0052f, 12, 4);
    use(steel);
    for (int s = -1; s <= 1; s += 2)
        lathe(V(s * .022f, .034f, .060f), V(0, 0, -1),
              { { 0, 0 }, { 0, .010f }, { .050f, .010f }, { .058f, .005f }, { .066f, .005f } }, 7);
    use(V(.90f, .56f, .24f));
    lathe(V(0, .070f, -.015f), V(0, 0, -1),
          { { 0, .033f },
            { .012f, .034f },
            { .016f, .028f },
            { .070f, .024f },
            { .074f, .028f },
            { .088f, .027f },
            { .088f, .016f },
            { .070f, .015f } },
          9);
    use(V(.75f, .75f, .72f));
    lathe(V(0, .070f, -.080f), V(0, 0, -1), { { 0, .010f }, { .050f, .012f }, { .056f, .008f }, { .070f, 0 } }, 7);
    for (int k = 0; k < 3; k++) {
        float a = 2 * PI * k / 3 + PI / 2;
        vec3 o = V(cosf(a), sinf(a), 0), c = V(0, .070f, 0), z = V(0, 0, 1), w = cross(o, z);
        tube({ c + o * .010f + z * -.112f, c + o * .040f + z * -.126f, c + o * .046f + z * -.150f }, .0065f, .0055f, 5);
        fin3(c + o * .050f + z * -.144f, c + o * .016f + z * -.190f, c + o * .036f + z * -.148f, w, .0045f);
    }
    end(M_HOOK);
}
