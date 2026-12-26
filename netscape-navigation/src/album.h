// album.h - the pictures people put on their pages: digicam photos from ggeocities, and now and then a gif they only liked. Part of site.h.
//
// The caption comes first and orders its photo. In web\photos.txt there is one section for each subject the camera knows:
//   ~~~ photo beach
//   2/a finger/rain: The sandcastle, my thumb, the rain. ^ what a guest says about it
// Before the colon stand wishes: a number is the layout (see DgDef in geo\digidata.h), the rest are names of people, poses, clothes,
// times, weathers, landmarks, mishaps, date stamps or distances from the same files. A * wishes for nothing.
#pragma once

struct Shot { bool gif = false, tall = false; int kind = 0, motif = 0; str cap, reply, thing; Recipe r; };

static int camKindOf(const str& name) { for (int k = KD_CAM; k < KD_SMILE; k++) if (name == KD_NAMES[k]) return k; return -1; }
static bool camWish(Recipe& r, const str& w) {             // one word before the colon
    if (w == "*") return true;
    if (w.size() == 1 && isdigit((u8)w[0])) { r[R_LAYOUT] = w[0] - '0'; return r[R_LAYOUT] < (int)dgDef(r[R_KIND]).opts.size(); }
    auto look = [&](const char* const* names, int n, int field) { for (int i = 1; i < n; i++) if (w == names[i]) { r[field] = i; return true; } return false; };
    if (look(dg::GF_NAMES, dg::GF_COUNT, R_GOOF) || look(PEOPLE_NAMES, cnt(PEOPLE_NAMES), R_PEOPLE) || look(WHO_NAMES, cnt(WHO_NAMES), R_WHO)) return true;
    if (look(POSE_NAMES, PO_COUNT, R_POSE) || look(TIME_NAMES, DT_COUNT, R_TIME) || look(SKY_NAMES, SK_COUNT, R_SKYW)) return true;
    if (look(dg::WE_NAMES, dg::WE_COUNT, R_WEAR) || look(ZOOM_NAMES, cnt(ZOOM_NAMES), R_ZOOM) || look(dg::STAMP_NAMES, dg::STAMPS + 1, R_STAMP)) return true;
    for (int i = 0; i < dg::LM_COUNT; i++) if (w == dg::LAND_NAMES[i]) { r[R_LAND] = i; return true; }
    return false;
}
// "2/a finger: text" makes the wishes and leaves the text. False if there is a word nobody knows
static bool camOrder(Recipe& r, str& cap) {
    const size_t c = cap.find(": "); if (c == str::npos) return false; bool ok = true;
    for (auto& w : split(cap.substr(0, c), '/')) ok &= camWish(r, trim(w));
    cap = trim(cap.substr(c + 2)); return ok;
}

// ------------------------------------------------------------------ the camera of the house
struct Camera { int cam, stamp; };
static Camera cameraOf(const Site& s) {                    // everybody has one, and it is on every picture they take
    static const int HAD[] = { 0, 0, 0, 0, 1, 1, 1, 7, 7, 7, 10, 10, 11 }; Rng g(s.seed + 601);
    const int c = HAD[g.i(cnt(HAD))]; return { c, g.ch(.6f) ? 0 : 1 };
}
static Recipe camRecipe(const Site& s, int kind, u64 seed) {
    Rng g(seed); RollOpts o; o.year = 1; o.mishap = 1; Recipe r; r[R_KIND] = kind;
    for (int f : CAM_ORDER) if (f != R_KIND) rollCamField(r, f, o, g);
    const Camera c = cameraOf(s); r[R_CAM] = c.cam; r[R_STAMP] = c.stamp; r[R_YEAR] = 0;
    if (personOf(s).who && g.ch(.6f)) r[R_WHO] = personOf(s).who;
    if (g.ch(.12f)) r[R_GOOF] = 1 + g.i(dg::GF_COUNT - 1);
    r.text = upper(pick(s.T().words, g)); return r;
}
// how big: 0 a stamp, 1 small, 2 medium, 3 big, 4 as big as the page
static PicP camPic(Recipe r, bool tall, int size) {
    static const int WIDE[] = { 7, 0, 2, 3, 10 }, TALL[] = { 4, 4, 5, 6, 9 };
    r[R_SIZE] = (tall ? TALL : WIDE)[clampv(size, 0, 4)];
    for (int k = 0; k < R_N; k++) r[k] = clampv(r[k], 0, fieldCount(r, k) - 1);
    return POOL.get(r);
}
static PicP shotPicOf(const Shot& q, int size) {
    if (!q.gif) return camPic(q.r, q.tall, size);
    static const int PIC_[] = { 1, 0, 3, 5, 5 }, ICON_[] = { 0, 3, 9, 9, 9 }, SOLID_[] = { 0, 2, 6, 6, 6 };   // the sizes these kinds have, see kindSizes
    Recipe r = q.r; r[R_SIZE] = (q.kind == KD_PICTURE ? PIC_ : q.kind == KD_ICON ? ICON_ : SOLID_)[clampv(size, 0, 4)];
    return POOL.get(r);
}

// what a subject looks like through a camera. The rest take pictures of their lives and the subject is just outside the picture
static str topicCams(const str& topic) {
    static const std::map<str, const char*> M = {
        { "Pizza", "food" }, { "UFOs", "night street,sunset" }, { "Lawn Mowers", "backyard,flowers" }, { "Y2K", "computer,living room" }, { "Wolves", "mountains,snow day" }, { "Ska", "band" },
        { "Dolphins", "beach,boats" }, { "Toasters", "food" }, { "Vampires", "night street,halloween" }, { "Robots", "toys" }, { "Cats", "cat,cat" }, { "Trains", "toys" }, { "Conspiracies", "night street,plane window" },
        { "Cooking", "food,food" }, { "Fishing", "boats,mountains" }, { "Race Cars", "my car,my car" }, { "Wrestling", "backyard" }, { "Computers", "computer,computer" }, { "Clowns", "fairground,birthday" },
        { "Gardens", "flowers,flowers,backyard" }, { "Bigfoot", "mountains,accident" }, { "Cheese", "food" }, { "Skeletons", "halloween,museum" }, { "Keyboards", "computer" }, { "Submarines", "boats,beach" },
        { "Bees", "flowers" }, { "Knitting", "family sofa,living room" }, { "Dogs", "dog,dog,dog" }, { "Horses", "backyard,fairground" }, { "Soap Operas", "living room,family sofa" }, { "Boy Bands", "band,mirror" },
        { "Genealogy", "family sofa,wedding" }, { "Big Rigs", "road trip,road trip" }, { "Weather", "sunset,snow day" }, { "Line Dancing", "club,group photo" }, { "Volcanoes", "mountains" }, { "Dinosaurs", "museum,museum" },
        { "Birdwatching", "sunset,zoo" }, { "Road Signs", "road trip,city" }, { "Hot Sauce", "food,barbecue" }, { "Coffee", "food,computer" }, { "Karaoke", "band,house party" }, { "Accordions", "band,wedding" },
        { "Pirates", "boats,halloween" }, { "Knights", "museum,landmark" }, { "Ghosts", "accident,night street" }, { "Hair", "portrait,mirror,school photo" }, { "Carpets", "living room,toys" }, { "Goats", "zoo" },
        { "Parking", "my car,city" }, { "Camping", "mountains,road trip" }, { "Metal Detecting", "beach,for sale" }, { "Kites", "beach,sunset" }, { "Mini Golf", "road trip,fairground" }, { "Tattoos", "portrait,mirror" }, { "Postcards", "landmark,landmark,beach" } };
    auto it = M.find(topic); return it == M.end() ? "" : it->second;
}
// the gifs people keep because they liked them: motif, and how one says it
static const char* const LIKED = "frog=frog|duck=duck|skull=skull|toaster=toaster|snail=snail|penguin=penguin|flamingo=flamingo|donut=donut|candle=candle|volcano=volcano|lighthouse=lighthouse|cactus=cactus|lavalamp=lava lamp|discoball=disco ball|dolphin=dolphin|unicorn=unicorn|moai=stone head|teapotpour=teapot|hotairballoon=balloon|fishbowl=fish bowl|carousel=carousel|globe=globe|rocket=rocket|burger=hamburger|pineapple=pineapple|dragon=dragon|octopus=octopus|panda=panda|saturn=planet|bonsai=little tree|steamtrain=train|windmill=windmill|genielamp=magic lamp|treasurechest=treasure chest|marble_bust=marble man|jellyfish=jellyfish|trex=dinosaur|saxophone=saxophone|sailboat=boat|butterfly=butterfly|flame=fire|campfire=campfire|telescope=telescope|hourglass=hourglass|cow=cow|owl=owl|swan=swan|tornado=tornado";

// ------------------------------------------------------------------ the album of a site
static std::vector<Shot> albumOf(const Site& s) {
    static std::map<u64, std::vector<Shot>> all; auto it = all.find(s.seed); if (it != all.end()) return it->second;
    if (all.size() > 40) all.clear();
    auto& v = all[s.seed]; Rng g(s.seed + 602); const Person& who = personOf(s);
    std::vector<str> life = who.cams; for (auto& c : split(topicCams(s.T().name), ',')) if (!c.empty()) life.push_back(c), life.push_back(c);
    for (int i = 0; i < 2; i++) life.push_back(KD_NAMES[KD_CAM + g.i(KD_SMILE - KD_CAM)]);
    const int n = 8 + g.i(9), gifs = g.ch(.08f) ? n / 2 : g.ch(.82f) ? 1 + g.i(3) : 0;   // some people have more gifs than life
    std::vector<int> slot(n); for (int i = 0; i < n; i++) slot[i] = i < gifs; for (int i = n - 1; i > 0; i--) std::swap(slot[i], slot[g.i(i + 1)]);
    std::map<str, int> had; int nGif = 0, nAny = 0;
    for (int i = 0; i < n; i++) {
        Shot q; const u64 seed = s.seed * 977 + i;
        if (slot[i]) {
            const auto L = split(LIKED, '|'); const auto w = split(L[siteOrder(s.seed + 603, (int)L.size(), nGif)], '=');
            q.gif = true; q.thing = w[1]; q.motif = std::max(0, motifId(w[0])); q.kind = g.ch(.45f) ? KD_PICTURE : g.ch(.5f) ? KD_ICON3D : KD_ICON;
            Rng h(seed); Roll o; o.kind = q.kind; o.motif = o.motif2 = q.motif; o.own = o.plain = true; o.layout = q.kind == KD_PICTURE ? 0 : -1; o.trend = trendId("homepage 96"); q.r = rollPic(h, o)->r;
            const Row c = rowOn(s, "gif comments", nGif++); q.cap = swapAll(c.t, "{m}", q.thing); q.reply = swapAll(c.reply, "{m}", q.thing);
        } else {
            str subject; for (int k = 0; k < 12; k++) { subject = life[g.i((int)life.size())]; if (had[subject] < std::min(3, (int)rowsOf("photo " + subject).size())) break; }
            q.kind = camKindOf(subject); if (q.kind < 0) q.kind = KD_C_ACCIDENT, subject = KD_NAMES[KD_C_ACCIDENT];
            const bool any_ = g.ch(.2f) && nAny < 4; const Row c = any_ ? rowOn(s, "photo any", nAny++) : rowOn(s, "photo " + subject, had[subject]++);
            q.r = camRecipe(s, q.kind, seed); q.cap = c.t; q.reply = c.reply; camOrder(q.r, q.cap);
            q.tall = g.ch(q.kind == KD_C_PORTRAIT || q.kind == KD_C_SCHOOL || q.kind == KD_C_MIRROR ? .7f : .16f);
            if (q.kind == KD_C_SCHOOL) q.tall = q.r[R_LAYOUT] == 0;
        }
        v.push_back(q);
    }
    return v;
}
// one photo of a subject, with its caption, for the pages that need a picture between their lines
static Shot oneShot(const Site& s, const str& subject, int i, u64 salt) {
    Shot q; q.kind = std::max<int>(KD_CAM, camKindOf(subject)); const Row c = rowOn(s, "photo " + subject, i + (int)(salt % 5));
    q.r = camRecipe(s, q.kind, s.seed * 991 + salt + i); q.cap = c.t; camOrder(q.r, q.cap); q.tall = q.kind == KD_C_SCHOOL && q.r[R_LAYOUT] == 0; return q;
}
