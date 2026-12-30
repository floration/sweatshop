// story.inl - part of struct Game: thirteen jobs that are one story. What is said, what one is given and what one has to keep to is fixed;
// where it happens is looked up in the city that was built (lay), so every city can tell it.
enum StepKind { ST_GO, ST_RINGS, ST_HOLD, ST_FOLLOW, ST_CATCH, ST_STAY, ST_LOSE, ST_SPEED, ST_DOWN };
enum Who { W_INES, W_TOMAS, W_WREN, W_KITE, W_CROSS, W_PHAM, W_CLERK, W_KEEPER, WHOS };
static const char* whoName(int w) { static const char* const N[WHOS] = { "INES OKORO", "TOMAS VALE", "WREN ADEYEMI", "KITE", "HELENE CROSS", "MR PHAM", "CLERK", "BOOKKEEPER" }; return N[w]; }
static int whoLook(int w) { static const int L[WHOS] = { 1, 0, 1, 2, 3, 0, 1, 3 }; return L[w]; }
static u32 whoTint(int w) { static const u32 K[WHOS] = { 0xc88a2a, 0x3a6a78, 0x8a2f2a, 0x6a8a3a, 0x24262c, 0xe0dcd0, 0x4a5a8a, 0x5a4a40 }; return K[w]; }
struct Talk { int who; std::string s; };
struct Step { int kind = ST_GO; Spot at = Spot(); float secs = 0, R = 0; std::string what; std::vector<vec3> ring; bool car = false; int face = -1; std::vector<Talk> say; };
struct Plan { bool ok = false; vec3 p = { 0, 0, 0 }; Veh v; std::vector<Step> step; std::vector<Pose> lead; std::vector<Talk> end; };
struct Mission { const char* name; int who; const char* brief[4]; int mesh; u32 tint; const char* gear; u32 after; float hurt; const char* rule[2]; int own, upg; }; // after: which must be done before. hurt: how much damage is too much
static const int MISSIONS = 13;
enum { J_FIRST, J_NOODLES, J_PLUMB, J_SEVENTY, J_PASSENGER, J_DASH, J_BEHIND, J_GROUND, J_TRAIN, J_WINDOW, J_SOUND, J_PART, J_STORM };
static const Mission& mission(int m) {
    static const Mission M[MISSIONS] = {
        { "FIRST DAY", W_INES, { "YOU MUST BE THE NEW ONE. PLUMB COURIERS: TWO DESKS, ONE KETTLE.", "GET THIS PARCEL STAMPED DOWN THE STREET, THEN BRING IT UP TO", "THE MAN IT IS FOR. IN THROUGH A LIT DOOR, INTO AN ELEVATOR,", "AND TYPE HIS FLOOR." }, -1, 0, "YOUR OWN TWO FEET", 0, 9, { "ON FOOT. THREADS COUNT AS FEET", 0 }, -1, -1 },
        { "STILL HOT", W_PHAM, { "THREE BOWLS, THREE DOORS, AND MY DRIVER HAS JUST QUIT.", "TAKE THE HATCHBACK. SECOND GEAR STICKS AND THE HORN DOES NOT.", "NOBODY IN THE BOTTOMS PAYS FOR COLD NOODLES.", 0 }, M_BEATER, 0x8a7a50, "A TIRED HATCHBACK", 1u << J_FIRST, .5f, { "STAY WITH THE HATCHBACK", 0 }, 0, -1 },
        { "A PLUMB LINE", W_TOMAS, { "I LOOK AFTER THE DAMPERS THAT KEEP THE TOWERS QUIET. OVERHAND", "HOLDINGS SAYS THEY ARE FINE, AND THEN THEY TOOK MY KEYS.", "TAKE THIS LINE UP TO THE TERRACE AND HOLD IT STILL. A WEIGHT", "ON A STRING CANNOT BE PAID TO LIE." }, -1, 0, "A WEIGHT ON A STRING", 1u << J_NOODLES, 9, { "ON FOOT. THE GLASS LIFT GOES THERE", "HOLD STILL WHILE IT MEASURES" }, -1, 3 },
        { "ABOVE SEVENTY", W_WREN, { "THESE CELLS RUN TOMAS'S RECORDER. THEY ARE COOLED BY THE WIND", "AND BY NOTHING ELSE. BELOW SEVENTY THEY COOK, AND SO DO YOU.", "UP THE RAMP, ONTO THE INTERSTATE, NORTH. DO NOT BRAKE.", 0 }, M_SUPER, 0xe05010, "A SUPER CAR", 1u << J_PLUMB, .8f, { "FROM THE FIRST GATE ON, STAY ABOVE 70 MPH", 0 }, 2, -1 },
        { "THE PASSENGER", W_INES, { "HELENE CROSS RUNS OVERHAND. HER CHAUFFEUR IS ILL, AND SOMEHOW", "THE AGENCY CALLED US. WEAR THE HAT.", "DRIVE AS IF THERE WERE EGGS ON THE SEAT, AND LISTEN.", 0 }, M_LIMO, 0x15171b, "A LIMOUSINE, AND A HAT", 1u << J_PLUMB, .15f, { "HARDLY A SCRATCH", 0 }, -1, 1 },
        { "TIN ROW DASH", W_KITE, { "OVERHAND'S SCRAP GOES THROUGH TIN ROW. MY COUSINS KEPT THE", "DELIVERY NOTES, ONE ON EVERY CORNER. THE GUARDS START THEIR", "ROUND NOW. BE FASTER THAN THE GUARDS.", 0 }, M_BIKE, 0x18a048, "A HOVERBIKE. SPACE LEAPS OVER TRAFFIC", 1u << J_PLUMB, .9f, { "EVERY CORNER, IN ORDER", 0 }, 3, -1 },
        { "TWO BLOCKS BEHIND", W_TOMAS, { "THE NOTES SAY THE DAMPERS WERE TAKEN OUT AT NIGHT, IN PIECES.", "A BLACK FLYING CAR LEAVES HERE EVERY DAY WITH NO NUMBER ON IT.", "I WANT TO KNOW WHERE IT LANDS.", 0 }, M_HELI, 0xe8b030, "A HELICOPTER", 1u << J_SEVENTY | 1u << J_PASSENGER | 1u << J_DASH, .8f, { "NEVER FURTHER THAN 450 M", "NEVER CLOSER THAN 60 M" }, 1, -1 },
        { "OFF THE GROUND", W_KITE, { "YOU ARE ON A LIST. OVERHAND PAYS FOR THE SIDEWALKS, AND THE", "SIDEWALKS KNOW YOUR STEP BY NOW. SO DO NOT TAKE ANY.", "MY PEOPLE HUNG WHAT YOU NEED BETWEEN THE HOUSES. SWING.", 0 }, -1, 0, "YOUR THREADS", 1u << J_BEHIND, 9, { "AFTER THE FIRST RING: 8 SECONDS ON THE GROUND, IN ALL", "THREE RINGS IN A STACK, ANY OF THEM COUNTS" }, -1, 0 },
        { "THE BAG ON THE TRAIN", W_INES, { "OVERHAND'S BOOKKEEPER WANTS OUT. THE LEDGER IS ON THE TRAIN THAT", "RUNS ABOVE THE ROADS, IN A BAG, UNDER A SEAT. IT DOES NOT STOP", "FOR PEOPLE LIKE US. LOOK AT IT FROM THE SIDE, RIGHT MOUSE BUTTON.", 0 }, -1, 0, "YOUR THREADS", 1u << J_BEHIND, 9, { "CATCH THE TRAIN WITH A THREAD", "STAY ON IT UNTIL YOU HAVE THE BAG" }, -1, 2 },
        { "OUT THE WINDOW", W_WREN, { "THEY FOUND TOMAS. HE GOT OUT ONTO A ROOF AND LOCKED THE DOOR", "BEHIND HIM, WHICH IS LIKE HIM, BECAUSE NOW HE IS ON A ROOF.", "FETCH HIM. THEY WILL COME AFTER YOU. PUT A TOWER IN BETWEEN.", 0 }, M_FLYCAR, 0x1868d8, "A FLYING CAR", 1u << J_GROUND | 1u << J_TRAIN, .75f, { "LAND ON THE ROOF", "SHAKE THEM OFF: OUT OF SIGHT FOR 8 SECONDS" }, 4, -1 },
        { "FASTER THAN SOUND", W_TOMAS, { "IT IS WORSE THAN I THOUGHT. THE THREE OF THEM SWAY IN STEP, AND", "THE SKYPORT HANGS IN BETWEEN. I NEED ALL THREE MEASURED WITHIN", "ONE SWING. NOTHING BUT A JET IS THAT FAST. THEN BE LOUD: I WANT", "EVERY WINDOW IN THIS CITY TO LOOK UP." }, M_JET, 0xc8ccd0, "A JET", 1u << J_WINDOW, .9f, { "THROUGH THE RINGS AROUND ALL THREE TOWERS", "THEN BREAK THE SOUND BARRIER" }, 5, -1 },
        { "NINE TONS", W_WREN, { "ONE DAMPER VALVE, THE LAST THEY HAD NOT SOLD. KITE'S COUSINS", "LOADED IT. DO NOT ASK. IT WEIGHS NINE TONS AND IT BRUISES.", "TO THE FOOT OF STRADDLE CENTER. THE FORECAST IS BAD.", 0 }, M_TRUCK, 0x9c2f22, "A TRUCK THAT DOES NOT LIKE TO STOP", 1u << J_WINDOW, .35f, { "BRING IT IN ONE PIECE", 0 }, -1, -1 },
        { "THE STORM", W_TOMAS, { "THE WIND IS HERE. THE LIFTS ARE OFF AND THE SKYPORT IS CREAKING.", "THE VALVE IS IN. SOMEBODY HAS TO OPEN IT BY HAND, ON THE ROOF OF", "STRADDLE CENTER, FIVE KILOMETERS UP, WHILE IT SWINGS.", "I WOULD GO MYSELF, BUT I HAVE SEEN YOU DRIVE." }, M_FLYCAR, 0xc8301c, "A FLYING CAR, AND A WRENCH", 1u << J_SOUND | 1u << J_PART, .85f, { "LAND ON THE HIGHEST ROOF OF THE CITY", "HOLD THE VALVE UNTIL THE TOWER IS QUIET" }, 6, -1 },
    };
    return M[m];
}

// ---- how far one is
std::vector<Plan> plan; u32 planOf = 0; vec3 startP = { 0, 0, 0 };
u32 cleared = 0; float best[MISSIONS] = {};
int on = -1, at = 0, again = -1, card = -1, talk = -1, jv = -1, won = -1; // the job, how far, one that is done again, the one being offered, who one stands next to, its vehicle, the one just done
float left = 0, clock_ = 0, last_ = 0, prog = 0, slack = 0, quietT = 0, leadT = 0, wonT = 0, storm = 0; int ringAt = 0; std::string lost;
struct Check { Veh v; bool in; Mode mode; vec3 pos; float yaw, pitch, hp; int who; vec3 lean; } ck;
struct Chaser { vec3 p, v; float yaw; bool sees; }; std::vector<Chaser> chaser;
std::vector<Talk> radio; float radioT = 0; Spot aim = Spot(); bool aiming = false;

int doneJobs() const { int n = 0; for (int m = 0; m < MISSIONS; m++) n += cleared >> m & 1; return n; }
bool past(int m) const { return (cleared >> m & 1) || (m < (int)plan.size() && !plan[m].ok); } // a job for which a city has no place never blocks the way
bool unlocked(int m) const { for (int k = 0; k < MISSIONS; k++) if (mission(m).after >> k & 1 && !past(k)) return false; return m < (int)plan.size() && plan[m].ok; }
bool waits(int m) const { return on < 0 && unlocked(m) && (!(cleared >> m & 1) || again == m); }
const Step& now_() const { return plan[on].step[at]; }
bool inJob() const { return mode != FOOT && mode != RIDE && cur == jv && jv >= 0; }
bool barred() const { return on >= 0; } // one uses what the job gives, and nothing else
bool catching() const { return on < 0 || now_().kind == ST_CATCH || now_().kind == ST_STAY; }
float blow() const { return tmin(swayK * (1 + 1.8f * storm), tmax(swayK, 6.f)) * wind; }
static float talkTime(const Talk& a) { return 1.8f + .05f * a.s.size(); }
void tell(const std::vector<Talk>& l, bool cut = false) { if (cut) radio.clear(); if (radio.empty()) radioT = 0; for (const Talk& a : l) radio.push_back(a); }
Pose leadPose() const { return Sky::at(plan[on].lead, 8 + leadT); }
bool trainAt(vec3& p) const { const vec3 m = me(); float bd = 1e9f; sky.each(t, [&](const RideId& i, const Pose& q) { if (i.kind == R_TRAIN && len(q.p - m) < bd) bd = len(q.p - m), p = q.p; }); return bd < 1e8f; }
bool target(vec3& p) const { // where the job wants one to be
    if (on < 0) return false; const Step& s = now_(); if (s.kind == ST_GO || s.kind == ST_HOLD) { p = spotAt(s.at); return true; } if (s.kind == ST_RINGS) { p = s.ring[ringAt]; return true; } if (s.kind == ST_FOLLOW) { p = leadPose().p; return true; } if (s.kind == ST_CATCH || (s.kind == ST_STAY && mode != RIDE)) return trainAt(p); return false;
}

// ---- a place for everything
static bool curbside(vec3 p) { const float x = p.x - floorf(p.x / CELL) * CELL, z = p.z - floorf(p.z / CELL) * CELL; return tmin(tmin(x, CELL - x), tmin(z, CELL - z)) < 9.2f; }
bool streetSpot(vec3 near_, Spot& s, float least = 0) const { // a door on the sidewalk that a car gets to
    float bd = 1e9f; for (const Spot& o : C.spot) { if (o.kind || o.p.x < 0 || o.p.z < 0 || o.p.x > CITY_X || o.p.z > CITY_Z || !curbside(o.p)) continue; const float d = len(flat(o.p - near_)); if (d >= bd || d < least || blocked(o.p + V(0, .05f, 0))) continue; bd = d; s = o; } return bd < 1500;
}
bool beside(vec3 c, float r0, vec3& p) const { // where somebody can stand and wait
    for (float d = r0; d < r0 + 9; d += .7f) for (int k = 0; k < 16; k++) { const vec3 q = c + V(cosf(k * .3927f) * d, 0, sinf(k * .3927f) * d); const float y = C.floorAt(q.x, q.z, c.y + 1.2f, 2); if (y < -1e8f || (c.y < 1 && y < .2f)) continue; p = V(q.x, y, q.z); if (!blocked(p + V(0, .04f, 0), .5f)) return true; } return false;
}
bool curb(vec3 near_, int mesh, Veh& v, float sky_ = 0) const { // a parking place
    v.mesh = mesh; float bd = 1e9f; const int ci = ifloor(near_.x / CELL), cj = ifloor(near_.z / CELL); vec3 best_ = near_; float turn = 0;
    for (int j = tmax(1, cj - 7); j <= tmin(GZ - 2, cj + 7); j++) for (int i = tmax(1, ci - 7); i <= tmin(GX - 2, ci + 7); i++) for (int k = 0; k < 2; k++) {
        if (!C.open(k == 0, i, j)) continue; for (float a : { 26.f, 48.f, 70.f }) for (int s = 0; s < 2; s++) {
            const float u = s ? 4.7f : -4.7f; const vec3 q = k == 0 ? V(i * CELL + u, 0, j * CELL + a) : V(i * CELL + a, 0, j * CELL + u); const float d = len(flat(q - near_)), w = k == 0 ? (s ? 0 : PI) : (s ? PI / 2 : -PI / 2); if (d >= bd) continue; const float y = C.floorAt(q.x, q.z, 1.5f, 3); if (fabsf(y) > .1f || shell(v, q, w) || (sky_ > 0 && !C.clearAbove(q + V(0, 3, 0), sky_))) continue; v.yaw = w; if (v.wings() && hits(v, q, true)) continue; vec3 o; if (!beside(q, 2.6f, o)) continue; bd = d; best_ = q; turn = w; } }
    v.pos = best_; v.yaw = v.aimY = turn; return bd < 1e8f;
}
bool airfield(vec3 near_, int mesh, Veh& v) const { // open ground under a free sky: next to where air taxis stop
    std::vector<std::pair<float, int>> l; for (size_t i = 0; i < sky.stops.size(); i++) if (sky.stops[i].p.y < 2) l.push_back({ len(sky.stops[i].p - near_), (int)i }); std::sort(l.begin(), l.end()); v.mesh = mesh;
    for (auto& e : l) for (float d = 13; d < 40; d += 3) for (int k = 0; k < 12; k++) { const vec3 c = sky.stops[e.second].p, q = c + V(cosf(k * .5236f) * d, 0, sinf(k * .5236f) * d); const float y = C.floorAt(q.x, q.z, 1.5f, 3); if (y < -1e8f) continue; v.pos = V(q.x, y, q.z); v.yaw = v.aimY = yawOf(flat(c - q)); if (fits(v, v.pos) && C.clearAbove(v.pos + V(0, 5, 0), 400)) return true; }
    return false;
}
bool walkable(vec3 a, vec3 b, float near_, int most) const { // on one floor, in steps of half a meter, always the most promising one first
    std::vector<std::pair<float, u64>> q; std::vector<u64> seen_; auto key = [](int x, int z) { return (u64)(u32)(x + 100000) << 32 | (u32)(z + 100000); }; auto put = [&](int x, int z) { const u64 k = key(x, z); auto it = std::lower_bound(seen_.begin(), seen_.end(), k); if (it != seen_.end() && *it == k) return; seen_.insert(it, k); const float d = len(flat(a + V(x * .5f, 0, z * .5f) - b)); q.push_back({ -d - .3f * sqrtf((float)(x * x + z * z)) * .5f, k }); std::push_heap(q.begin(), q.end()); };
    a.y += .03f; put(0, 0); for (int n = 0; n < most && !q.empty(); n++) { std::pop_heap(q.begin(), q.end()); const u64 k = q.back().second; q.pop_back(); const int x = (int)(k >> 32) - 100000, z = (int)(u32)k - 100000; const vec3 p = a + V(x * .5f, 0, z * .5f); if (len(flat(p - b)) < near_) return true; for (int d = 0; d < 4; d++) { const int X = x + (d == 0) - (d == 1), Z = z + (d == 2) - (d == 3); const vec3 w = a + V(X * .5f, 0, Z * .5f); if (!blocked(w) && !blocked((p + w) * .5f)) put(X, Z); } } return false;
}
bool office(vec3 near_, Spot& s, u32& q) const { // somebody's floor in an ordinary house: from the door to the elevator to them, all of it tried
    std::vector<std::pair<float, int>> l; for (size_t i = 0; i < C.entry.size(); i++) { const int b = C.mass[C.entry[i].m].bld; if (b && !C.bld[b].size && C.bld[b].floors >= 14 && C.bld[b].floors <= 90) l.push_back({ len(flat(C.entry[i].p - near_)), (int)i }); } std::sort(l.begin(), l.end());
    for (size_t k = 0; k < l.size() && k < 40; k++) {
        const City::Entry& e = C.entry[l[k].second]; const int b = C.mass[e.m].bld; int m = 0, row = 0; if (!findFloor(e.m, (int)(C.bld[b].floors * (.45f + .4f * rnd01(q))), m, row) || !walkable(e.p, before(e.m, 0, 0), .8f, 30000)) continue; const vec3 a = before(m, row, 0);
        for (int w = 0; w < 24; w++) { const vec3 p = C.bankAt(m, 7 + (w % 5 - 2) * 7.f, 26 + (w / 5) * 6.f, row); if (blocked(p + V(0, .05f, 0), .5f) || C.indoors(p + V(0, .3f, 0)) != m || !walkable(a, p, .8f, 30000)) continue; s.p = p; s.bld = b; s.floor = (C.mass[m].y0 >> 4) + row + 1; s.kind = 3; s.m = m; return true; } }
    return false;
}
static float around(vec3 a, vec3 b) { return fabsf(a.x - b.x) + fabsf(a.z - b.z); }
static Step go(const Spot& s, const std::string& what, float secs, bool car, int face = -1) { Step o; o.at = s; o.what = what; o.secs = secs; o.car = car; o.face = face; return o; }
static Step doing(int kind, const std::string& what, float secs) { Step o; o.kind = kind; o.what = what; o.secs = secs; return o; }
static float byRoad(vec3 a, vec3 b, float v) { return floorf((25 + around(a, b) / v) / 5) * 5; }
bool ringRoom(vec3 p, float r) const { if (C.solidAt(p)) return false; for (int k = 0; k < 14; k++) { const float a = k * .8976f, e = (k % 3 - 1) * .7f; if (C.solidAt(p + V(cosf(a) * cosf(e), sinf(e), sinf(a) * cosf(e)) * r)) return false; } return true; }

static vec3 heart(int q) { const City::Quarter& a = City::quarterAt(q); return V((float)((a.i0 + a.i1) / 2) * CELL, 0, (float)((a.j0 + a.j1) / 2) * CELL); }
void lay() {
    plan.assign(MISSIONS, Plan()); planOf = C.made; if (C.bld.size() < 4) return; C.tick(t, 0); u32 q = C.seed * 131 + 17; const std::string big = "STRADDLE CENTER";
    float took[11] = {}; auto make = [&](int part) { Laps one; // each job by itself; the two that throw dice, one after the other
    if (part == 0) { Plan& P = plan[J_FIRST]; Spot a, b; bool ok = false; for (float d = 11; d < 30 && !ok; d += 1.5f) for (int k = 0; k < 5 && !ok; k++) { P.p = startP + dirFrom(-.1f + .12f * (k & 1 ? -(k + 1) / 2 : k / 2), 0) * d; P.p.y = .25f; ok = !blocked(P.p + V(0, .05f, 0), .5f) && fabsf(C.floorAt(P.p.x, P.p.z, 1.4f, 2) - .25f) < .1f; }
      if (ok && streetSpot(startP, a, 190) && office(a.p, b, q)) { P.ok = true;
        P.step.push_back(go(a, "GET THE PARCEL STAMPED", 0, false, W_CLERK)); P.step.back().say = { { W_INES, "IT IS NOT FAR. FOLLOW THE TEAL DIAMOND." }, { W_INES, "IF THE STREET IS TOO SLOW FOR YOU, LEFT MOUSE BUTTON, AND LOOK UP." } };
        P.step.push_back(go(b, "BRING IT UP TO TOMAS VALE", 420, false, W_TOMAS)); P.step.back().say = { { W_CLERK, "STAMPED. FLOOR " + std::to_string(b.floor) + ". HE NEVER COMES DOWN." } };
        P.end = { { W_TOMAS, "YOU CAME UP YOURSELF? THEY USUALLY LEAVE IT WITH THE DOORMAN." }, { W_TOMAS, "TELL INES I MAY HAVE WORK. THE KIND ONE DOES NOT WRITE DOWN." }, { W_INES, "GOOD. MR PHAM IN THE BOTTOMS NEEDS A DRIVER. BE NICE." } }; } }
    if (part == 1) { Plan& P = plan[J_NOODLES]; const vec3 m = heart(0); Spot s[3]; bool ok = City::there(0) && curb(m, M_BEATER, P.v) && beside(P.v.pos, 2.6f, P.p); static const float O[3][2] = { { -3.5f, -3.5f }, { 3, -1 }, { -1, 4.5f } }; for (int k = 0; k < 3; k++) ok = ok && streetSpot(m + V(O[k][0] * CELL, 0, O[k][1] * CELL), s[k]);
      if (ok) { P.ok = true; static const char* const W[3] = { "THE FIRST BOWL", "THE SECOND BOWL", "THE LAST BOWL" }; vec3 a = P.v.pos; for (int k = 0; k < 3; k++) P.step.push_back(go(s[k], W[k], byRoad(a, s[k].p, 11), true)), a = s[k].p;
        P.step[0].say = { { W_PHAM, "LEFT AT THE FIRE BARREL. NO, THE OTHER FIRE BARREL." } }; P.step[1].say = { { W_PHAM, "SHE SAYS IT IS STILL STEAMING. I AM CRYING A LITTLE." } }; P.step[2].say = { { W_PHAM, "YOUR FRIEND VALE ATE HERE YESTERDAY. HIS SOUP LEANED IN THE BOWL." }, { W_PHAM, "NOT THE TABLE. THE SOUP." } };
        P.end = { { W_PHAM, "ALL HOT. TAKE A CAR FROM THE YARD, I DO NOT ASK WHOSE." }, { W_TOMAS, "THIS IS VALE. I HAVE THAT WORK NOW. COME TO THE BIG TOWERS." } }; } }
    if (part == 2) { Plan& P = plan[J_PLUMB]; const Spot* s = 0; Way w, w0 = Way(); for (const Spot& o : C.spot) { if (o.kind != 1 || C.bld[o.bld].size != 3 || o.floor < 80 || o.floor > 500 || (s && s->floor <= o.floor) || blocked(o.p + V(0, .05f, 0), .4f)) continue; if (!way(o, V(o.p.x, .25f, o.p.z), w) || w.lift < 0 || C.lift[w.lift].stop[w.from] > 3 || fabsf(C.lift[w.lift].stop[w.to] - o.p.y) > 4) continue; s = &o; w0 = w; }
      Spot g; if (s && beside(w0.p, 7, P.p)) { P.ok = true; g.p = P.p; g.bld = 0; g.floor = 1; g.kind = 0; g.m = 0;
        P.step.push_back(go(*s, "TAKE THE LINE UP TO FLOOR " + std::to_string(s->floor), 0, false)); P.step.back().say = { { W_TOMAS, "THE GLASS LIFT, THE BLUE DIAMOND. IT IS A LONG WAY. ENJOY IT." } };
        Step h = doing(ST_HOLD, "HOLD THE LINE STILL", 0); h.at = *s; h.R = 9; h.secs = 25; h.say = { { W_TOMAS, "NOW LET IT HANG, AND DO NOT MOVE YOUR FEET." }, { W_TOMAS, "EVERY TOWER LEANS. THEY ARE BUILT TO. THE DAMPER PULLS IT BACK." }, { W_TOMAS, "THERE. DO YOU SEE HOW FAR? NOTHING IS PULLING." } }; P.step.push_back(h);
        P.step.push_back(go(g, "BRING THE LINE BACK DOWN", 0, false, W_TOMAS)); P.step.back().say = { { W_TOMAS, "COME DOWN. YOU HAVE A PARACHUTE, HAVE YOU NOT? SPACE, AND SPACE." } };
        P.end = { { W_TOMAS, "TWICE WHAT IT SHOULD BE. AND NINEFOLD ACROSS THE ROAD LEANS WITH IT." }, { W_INES, "THEN WE FIND OUT WHO IS GETTING RICH FROM THAT." }, { W_INES, "THREE JOBS CAME IN. TAKE THEM IN ANY ORDER." } }; } }
    if (part == 3) { Plan& P = plan[J_SEVENTY]; P.v.mesh = M_SUPER; int J = 0; for (int j : C.rampUp) if (!J || abs(j - GZ * 44 / 68) < abs(J - GZ * 44 / 68)) J = j; P.v.pos = V(HWY_X + 31, 0, J * CELL + 95.f); P.v.yaw = P.v.aimY = 0; if (J > 24 && !shell(P.v, P.v.pos, 0) && beside(P.v.pos, 2.6f, P.p)) { P.ok = true; Step s = doing(ST_RINGS, "NORTH ON THE INTERSTATE", 0); s.car = true; s.R = 15; for (float z = J * CELL - 190.f; z > 4 * CELL; z -= 400) s.ring.push_back(V(HWY_X + 14, DECK + 1.5f, z)); s.secs = floorf((float)(J * CELL - 4 * CELL) / 40) + 14;
        s.say = { { W_WREN, "RIGHT UP THE RAMP. ONCE YOU ARE THROUGH THE FIRST GATE, DO NOT LIFT." }, { W_WREN, "YES, IT GOES THROUGH THE BUILDING. EVERYBODY ASKS." } }; P.step.push_back(s); P.end = { { W_WREN, "THE CELLS ARE ALIVE. SO ARE YOU. KEEP THE CAR, I HAVE SEEN ENOUGH OF IT." }, { W_TOMAS, "THE RECORDER RUNS. EVERY SWING IS WRITTEN DOWN NOW." } }; } }
    if (part == 4) { Plan& P = plan[J_PASSENGER]; const vec3 m = V(heart(4).x - .5f * CELL, 0, (City::quarterAt(4).j0 + 3.f) * CELL); Spot a, b; const Bld* to = 0; for (const Bld& o : C.bld) if (o.size == 2 && (!to || fabsf(around(V(o.cx, 0, o.cz), m) - 2000) < fabsf(around(V(to->cx, 0, to->cz), m) - 2000))) to = &o;
      if (to && City::there(4) && curb(m, M_LIMO, P.v) && beside(P.v.pos, 3.2f, P.p) && streetSpot(m + V((float)CELL, 0, 5.f * CELL), a) && streetSpot(V(to->cx, 0, to->cz + to->hz + 10), b)) { P.ok = true;
        P.step.push_back(go(a, "PICK UP HELENE CROSS", byRoad(P.v.pos, a.p, 9), true, W_CROSS)); P.step.back().say = { { W_INES, "BLACK COAT, NO SMILE. SHE WILL NOT LOOK AT YOU, THAT IS NORMAL." } };
        P.step.push_back(go(b, "DRIVE HER TO " + Sky::upper(to->name), byRoad(a.p, b.p, 11), true)); P.step.back().say = { { W_CROSS, "DRIVE. AND CLOSE THE GLASS." }, { W_CROSS, "...NO, I AM IN THE CAR. THE DRIVER DOES NOT COUNT." }, { W_CROSS, "WE SOLD THE DAMPERS IN SPRING. NOBODY LOOKS UP THERE." }, { W_CROSS, "THE INSURANCE PAYS FOR A STORM. IT ONLY HAS TO BE A LARGE ONE." }, { W_CROSS, "AND SOMEBODY SHOULD TALK TO THE LITTLE ENGINEER." } };
        P.end = { { W_INES, "I HEARD ALL OF IT. MY TEA WENT COLD." }, { W_INES, "THE AGENCY SAYS FIVE STARS. THEY HAD A SPARE ENGINE FOR YOU." } }; } }
    if (part == 0) { Plan& P = plan[J_DASH]; const City::Quarter& a = City::quarterAt(1); const int si = (a.i0 + a.i1) / 2, sj = (a.j0 + a.j1) / 2; Step best_;
      for (int n = 0; n < 60 && City::there(1) && best_.ring.size() < 14; n++) { int i = si + (int)(rnd01(q) * 4.9f) - 2, j = sj + (int)(rnd01(q) * 6.9f) - 3, d = (int)(rnd01(q) * 3.99f); Step s = doing(ST_RINGS, "EVERY CORNER OF TIN ROW", 0); s.ring.push_back(V((float)i * CELL, 1.6f, (float)j * CELL)); std::vector<int> been(1, j * GX + i); int straight = 0;
          while (s.ring.size() < 15) { int o[8], c = 0; for (int k = 0; k < 4; k++) { if (k == ((d + 2) & 3) || (k == d && straight > 1)) continue; const int I = i + DX[k], J = j + DZ[k]; if (I < a.i0 || J < a.j0 || I > a.i1 || J > a.j1 || !T.open(i, j, k) || std::find(been.begin(), been.end(), J * GX + I) != been.end()) continue; o[c++] = k; if (k != d) o[c++] = k; } if (!c) break; const int k = o[tmin(c - 1, (int)(rnd01(q) * c))]; straight = k == d ? straight + 1 : 0; d = k; i += DX[k]; j += DZ[k]; been.push_back(j * GX + i); s.ring.push_back(V((float)i * CELL, 1.6f, (float)j * CELL)); } if (s.ring.size() > best_.ring.size()) best_ = s; }
      if (best_.ring.size() > 9 && curb(best_.ring[0], M_BIKE, P.v) && beside(P.v.pos, 2.6f, P.p)) { P.ok = true; best_.car = true; best_.R = 9; best_.secs = floorf((len(P.v.pos - best_.ring[0]) + 96.f * (best_.ring.size() - 1)) / 14) + 12; best_.say = { { W_KITE, "GO GO GO. SHIFT DOES NOTHING. SPACE DOES A LOT." } }; P.step.push_back(best_);
        P.end = { { W_KITE, "ALL OF THEM? MY COUSIN OWES ME A BATTERY." }, { W_KITE, "IT SAYS DAMPER, DAMPER, DAMPER. SOLD BY THE KILO." }, { W_KITE, "THE BIKE IS YOURS. IT WAS NOT MINE EITHER." } }; } }
    if (part == 5) { Plan& P = plan[J_BEHIND]; std::vector<std::pair<float, std::pair<int, int>>> l; for (size_t a = 0; a < sky.stops.size(); a++) for (size_t b = 0; b < sky.stops.size(); b++) { const vec3 A = sky.stops[a].p, B = sky.stops[b].p; if (a == b || A.y > 2 || B.y > 2 || B.x > CITY_X) continue; const float d = len(A - B); if (d < 2200 || d > 5200) continue; l.push_back({ fabsf(d - 3300) + (B.x < (I0 + DGX) * CELL ? 1500 : 0), { (int)a, (int)b } }); } std::sort(l.begin(), l.end());
      for (auto& e : l) { const vec3 A = sky.stops[e.second.first].p, B = sky.stops[e.second.second].p; if (!airfield(A, M_HELI, P.v) || len(P.v.pos - A) > 60 || !beside(P.v.pos, 4.5f, P.p) || !sky.route(A, B)) continue; P.lead = sky.own; sky.own.clear(); P.ok = true; Step s = doing(ST_FOLLOW, "FOLLOW THE BLACK FLYING CAR", 0); s.car = true;
        s.say = { { W_TOMAS, "THERE IT IS, UP THERE. IT WAITS FOR ITS CLEARANCE. GET IN THE AIR." }, { W_TOMAS, "KEEP TWO BLOCKS BEHIND IT. MIND THE TOWERS." }, { W_INES, "NO NUMBER, NO LIGHTS. SOMEBODY PAID EXTRA FOR THAT." } }; P.step.push_back(s); P.end = { { W_TOMAS, "IT IS GOING DOWN. " + sky.stops[e.second.second].name + ". A SCRAPYARD." }, { W_TOMAS, "MY DAMPERS, IN PIECES. FORTY YEARS OF KEEPING STILL." }, { W_INES, "THEY SAW THE HELICOPTER. KEEP IT, AND KEEP YOUR HEAD DOWN." } }; break; } }
    if (part == 6) { Plan& P = plan[J_GROUND]; for (int n = 0; n < DGX * DGZ && !P.ok; n++) { const int k = n % DGX, i = HC + 2 + (k & 1 ? -(k + 1) / 2 : k / 2), j = J0 + DGZ - 4 - n / DGX; if (i <= I0 || i >= I0 + DGX || abs(i - HC) < 3 || i == IW || i == IE || j - 11 < J0) continue; bool ok = true; for (int s = 0; s < 11 && ok; s++) ok = C.open(true, i, j - s); if (!ok) continue;
        Step s = doing(ST_RINGS, "RING TO RING, OFF THE GROUND", 170); s.R = 17; for (int r = 0; r < 8; r++) s.ring.push_back(V(i * CELL + (r & 1 ? 3.f : -3.f), 23 + 7 * sinf(r * 1.3f), (j + .4f) * CELL - 45 - 118 * r)); for (size_t r = 0; r < s.ring.size() && ok; r++) ok = !C.solidAt(s.ring[r]) && (!r || sky.clear(s.ring[r - 1], s.ring[r], 7, 4)); if (!ok) continue; int tall_ = 0; for (int s_ = 0; s_ < 11; s_++) for (int e = 0; e < 2; e++) { const float x = i * CELL + (e ? 24.f : -24.f), z = (j - s_ + .5f) * CELL; tall_ += C.top[tmin((int)City::HZ - 1, (int)(z / 8)) * City::HX + tmin((int)City::HX - 1, (int)(x / 8))] > 34; } if (tall_ < 14) continue;
        Spot g; if (!streetSpot(V(i * CELL + 8, 0, (j + .9f) * CELL), g) || len(flat(g.p - s.ring[0])) > 170) continue; P.p = g.p; s.say = { { W_KITE, "LEFT MOUSE BUTTON, LET GO, AGAIN. DO NOT LOOK AT YOUR SHOES." } }; P.step.push_back(s); P.ok = true; P.end = { { W_KITE, "NOT ONE STEP. WELL. HARDLY ONE." }, { W_KITE, "IN THE LAST RING WAS THE GUARDS' ROSTER. AND HERE, REAL SHOES." } }; } }
    if (part == 7) { Plan& P = plan[J_TRAIN]; Spot from_ = Spot(); for (int n = 0; n < 44 && !P.ok && RAILS; n++) { const float side = n & 1 ? -1.f : 1.f; const int k_ = n >> 1, i = HC + 5 + (k_ & 1 ? -(k_ + 1) / 2 : k_ / 2); if (i < 6 || i > GX - 6 || abs(i - HC) < 2 || i == IE || i == IW || !C.open(true, i, n & 1 ? JX - 1 : JX)) continue; Spot g; const vec3 m = V(i * CELL + 8, 0, JX * CELL + 85 * side); if (!streetSpot(m, g) || len(flat(g.p - m)) > 130) continue;
          for (float z = 44; z < 124 && !P.ok; z += 4) for (float x : { 8.3f, -8.3f, 7.3f, -7.3f }) { const vec3 e = V(i * CELL + x, .25f, JX * CELL + z * side); if (P.ok || blocked(e + V(0, .05f, 0), .5f) || fabsf(C.floorAt(e.x, e.z, 1.4f, 2) - .25f) > .1f) continue; bool ok = true; for (float o = -30; o < 31 && ok; o += 15) ok = sky.clear(e + V(0, 2.5f, 0), aloft(V(e.x + o, 62, JX * CELL), e), 1.6f, 1.5f); if (ok) { P.ok = true; P.p = g.p; from_ = Spot(); from_.p = e; from_.bld = from_.kind = from_.m = 0; from_.floor = 1; } } } // from where a thread gets to it
      if (P.ok) { P.step.push_back(go(from_, "TO THE PLACE WHERE THE TRAIN PASSES", 0, false)); P.step.back().say = { { W_INES, "THERE IS A PLACE FROM WHERE ONE SEES IT WELL. TEAL DIAMOND." } }; P.step.push_back(doing(ST_CATCH, "GET ONTO THE TRAIN", 300)); P.step.back().say = { { W_INES, "IT RUNS SIXTY METERS UP, ABOVE THE CROSS ROAD. WAIT FOR IT HERE." }, { W_INES, "WHEN THE DIAMOND TURNS BLUE, RIGHT MOUSE BUTTON." } };
        P.step.push_back(doing(ST_STAY, "LOOK UNDER EVERY SEAT", 40)); P.step.back().say = { { W_KEEPER, "DO NOT TURN ROUND. IT IS THE GREEN BAG." }, { W_KEEPER, "TWELVE YEARS I WROTE DOWN NUMBERS THAT WERE NOT TRUE." }, { W_KEEPER, "THE LAST PAGE HAS THE STORM ON IT. THEY PICKED A DATE." } };
        P.step.push_back(doing(ST_DOWN, "BACK TO THE STREET WITH IT", 0)); P.step.back().say = { { W_INES, "GOT IT? THEN SPACE, AND SPACE AGAIN." } }; P.end = { { W_INES, "THIS IS EVERYTHING. NAMES, WEIGHTS, PRICES." }, { W_INES, "TOMAS DOES NOT ANSWER. HE ALWAYS ANSWERS." } }; } }
    if (part == 8) { Plan& P = plan[J_WINDOW]; Veh u; u.mesh = M_FLYCAR; const Pad* to = 0; float bd = 1e9f; if (curb(V((HC + 3) * CELL, 0, (strad() + 8) * CELL), M_FLYCAR, P.v, 300) && beside(P.v.pos, 2.6f, P.p)) for (const Pad& o : C.pad) { if (C.bld[o.bld].size < 1 || C.bld[o.bld].size > 2 || o.p.y < 380 || o.p.y > 1900) continue; const float d = fabsf(len(flat(o.p - P.v.pos)) - 1100) + fabsf(o.p.y - 1000) * .4f; vec3 h; if (d < bd && fits(u, o.p + C.off(o.bld, o.p.y)) && beside(o.p, 4.5f, h)) bd = d, to = &o; }
      Spot b; if (to && City::there(0) && streetSpot(heart(0), b)) { Spot s; s.p = to->p; s.bld = to->bld; s.floor = (int)(to->p.y / 4); s.kind = 2; s.m = 0; P.ok = true; const float d = len(to->p - P.v.pos); std::string n = Sky::upper(C.bld[to->bld].name);
        P.step.push_back(go(s, "FETCH TOMAS FROM THE ROOF OF " + n, floorf((50 + d / 24) / 5) * 5, true, W_TOMAS)); P.step.back().say = { { W_WREN, "HOLD SPACE AND IT FLIES. SHIFT IF YOU ARE IN A HURRY, AND YOU ARE." }, { W_TOMAS, "THERE ARE THREE MEN BEHIND A DOOR AND IT IS NOT A GOOD DOOR." } };
        P.step.push_back(doing(ST_LOSE, "SHAKE THEM OFF", 0)); P.step.back().car = true; P.step.back().say = { { W_TOMAS, "GO! NO, NOT DOWN YET! GO!" }, { W_WREN, "THREE BLACK ONES. GET A TOWER BETWEEN YOU AND THEM." } };
        P.step.push_back(go(b, "BRING HIM TO THE BOTTOMS", 0, true)); P.step.back().say = { { W_WREN, "THEY LOST YOU. MR PHAM HAS A BACK ROOM." }, { W_TOMAS, "I AM NOT GOOD WITH HEIGHTS. NOBODY EVER ASKED." } }; P.end = { { W_WREN, "KEEP THE CAR. IT SUITS YOU, AND IT IS HOT." }, { W_TOMAS, "GIVE ME PAPER. ALL THREE TOWERS. I HAVE TO KNOW ABOUT ALL THREE." } }; } }
    if (part == 9) { Plan& P = plan[J_SOUND]; P.v.mesh = M_JET; P.v.pos = V(AIR_X + 330, .25f, JX * CELL - 580); P.v.yaw = P.v.aimY = 0; Step s = doing(ST_RINGS, "AROUND ALL THREE TOWERS", 0); s.car = true; s.R = 60; vec3 was = P.v.pos + V(0, 130, 0); float L = 0; const float hk = C.rc.fUltra / 1310.f; const bool room_ = TRIO && fits(P.v, P.v.pos) && beside(P.v.pos, 7, P.p); bool ok = false;
      for (int tr = 0; tr < 12 && room_ && !ok; tr++) { ok = true; was = P.v.pos + V(0, 130, 0); L = 0; s.ring.clear(); for (int u = 0, b; u < 3 && ok; u++) { static const int O[6][3] = { { 3, 1, 2 }, { 3, 2, 1 }, { 1, 3, 2 }, { 2, 3, 1 }, { 1, 2, 3 }, { 2, 1, 3 } }; b = O[tr % 6][u]; const float wide = tr < 6 ? 1.f : .7f, bend = tr < 6 ? .1f : -.3f; const Bld& w = C.bld[b]; const float R0 = hypotf(w.hx, w.hz) + 95; static const float YS[7] = { 1700, 2000, 2300, 2700, 900, 3200, 4000 }; std::vector<float> RS; for (float R = R0; R < R0 + 420; R += 45) RS.push_back(R); const int each_ = (int)RS.size() * 8, all_ = 7 * each_; std::atomic<int> first(all_); std::vector<std::vector<vec3>> found(all_);
          spread(all_, [&](int n) { if (n > first) return; const float y = YS[n / each_] * hk, R = RS[n % each_ / 8]; const int way_ = n % 8; { const float a0 = atan2f(was.x - w.cx, was.z - w.cz); std::vector<vec3> r; for (int k = 0; k < 4; k++) { const float a = a0 + (way_ & 1 ? -1 : 1) * (k * 1.2f + .2f + .3f * (way_ >> 1)); r.push_back(V(w.cx + sinf(a) * R, y, w.cz + cosf(a) * R)); } bool all = true; for (const vec3& p : r) all = all && ringRoom(p, 62); for (int k = 0; k < 4 && all; k++) all = sky.clear(k ? r[k - 1] : was, r[k], (k ? 45.f : u ? 60.f : 30.f) * wide, 12); if (all && u) all = dot(norm(was - s.ring[s.ring.size() - 2]), norm(r[0] - was)) > bend; if (all) all = dot(norm(r[0] - was), norm(r[1] - r[0])) > bend; if (all) { found[n] = r; for (int f = first; n < f && !first.compare_exchange_weak(f, n);) {} } } }); // the first way that is free, as if they had been tried in turn
          ok = first < all_; if (ok) for (const vec3& p : found[first]) L += len(p - was), was = p, s.ring.push_back(p); } }
      if (ok) { P.ok = true; s.secs = floorf((40 + L / 75) / 5) * 5; s.say = { { W_TOMAS, "SPACE STRAIGHT UP, THEN W. THE NOSE GOES WHERE YOU LOOK." }, { W_TOMAS, "THE SHELVES, STRADDLE CENTER, NINEFOLD. ALL THREE IN ONE SWING." } }; P.step.push_back(s); P.step.push_back(doing(ST_SPEED, "SHIFT. MACH 1", 120)); P.step.back().car = true; P.step.back().say = { { W_TOMAS, "I HAVE IT. NOW LET THEM HEAR YOU." } };
        P.end = { { W_TOMAS, "ALL THREE IN STEP. ONE LARGE STORM, AND THE SKYPORT TEARS." }, { W_CROSS, "WHO IS THIS? HOW DID YOU GET THIS NUMBER?" }, { W_INES, "PLUMB COURIERS, MS CROSS. WE DELIVER." } }; } }
    if (part == 10) { Plan& P = plan[J_PART]; Spot b; if (C.rc.ultra && curb(V((rcEast() ? I0 + DGX + 5.f : I0 + DGX - 2.f) * CELL, 0, (JX - 8.f) * CELL), M_TRUCK, P.v) && beside(P.v.pos, 3.4f, P.p) && streetSpot(V((HC + 3) * CELL, 0, (strad() + 5) * CELL + 8), b)) { P.ok = true; P.step.push_back(go(b, "THE VALVE TO THE FOOT OF " + big, byRoad(P.v.pos, b.p, 9) + 20, true, W_TOMAS)); P.step.back().say = { { W_WREN, "IT STARTS SLOWLY AND IT STOPS LATER. THINK AHEAD." }, { W_KITE, "IF ANYBODY ASKS, IT IS A STATUE." } };
        P.end = { { W_TOMAS, "LOOK AT HER. NOT A DENT. WELL, NOT MANY." }, { W_INES, "THE LEDGER IS WITH THE COURT. THEY OPEN ON MONDAY. THE STORM DOES NOT WAIT." } }; } }
    if (part == 10) { Plan& P = plan[J_STORM]; const Pad* top = 0; for (const Pad& o : C.pad) if (o.bld == 1 && (!top || o.p.y > top->p.y)) top = &o; if (!top) for (const Pad& o : C.pad) if (!top || o.p.y > top->p.y) top = &o;
      if (top && C.rc.ultra && curb(V((HC + 3) * CELL, 0, (strad() + 6) * CELL), M_FLYCAR, P.v, 900) && beside(P.v.pos, 2.6f, P.p)) { Spot s; s.p = top->p; s.bld = top->bld; s.floor = (int)(top->p.y / 4); s.kind = 2; s.m = 0; P.ok = true;
        P.step.push_back(go(s, "UP TO THE ROOF OF " + big, tmax(330.f, floorf(top->p.y * .063f / 5) * 5), true)); P.step.back().say = { { W_TOMAS, "KEEP AWAY FROM THE WALLS. THEY COME TOWARDS YOU." }, { W_INES, "THE SKYPORT IS EMPTY. I CALLED AND SAID THERE WAS A GAS LEAK." }, { W_INES, "IT IS THE FIRST LIE I EVER TOLD AT WORK." }, { W_CROSS, "COURIER. WHATEVER THEY PAY YOU, I PAY MORE." }, { W_WREN, "THEY PAY US IN NOODLES. HANG UP." }, { W_TOMAS, "WHEN YOU ARE ABOVE THE CLOUDS, YOU ARE HALF WAY." } };
        Step h = doing(ST_HOLD, "GET OUT AND HOLD THE VALVE", 40); h.at = s; if (!beside(s.p, 6, h.at.p)) h.at.p = s.p; h.R = 3; h.say = { { W_TOMAS, "THE RED WHEEL. TURN IT AND HOLD IT. DO NOT LOOK AT THE HORIZON." }, { W_TOMAS, "SHE IS FILLING. FEEL THAT? SHE PULLS BACK." }, { W_KITE, "THE WHOLE STREET IS STANDING OUTSIDE. WE ARE LOOKING UP." }, { W_TOMAS, "A LITTLE LONGER. A LITTLE LONGER." } }; P.step.push_back(h);
        P.step.push_back(doing(ST_DOWN, "SHE STANDS STILL. COME HOME", 0)); P.step.back().say = { { W_TOMAS, "...SHE STANDS STILL." }, { W_INES, "COME DOWN NOW. ALL FIVE KILOMETERS. WE PUT THE KETTLE ON." } };
        P.end = { { W_INES, "MONDAY. OVERHAND HOLDINGS HAS NO DIRECTOR ANY MORE." }, { W_TOMAS, "THEY GAVE ME MY KEYS BACK. AND NINEFOLD, AND THE SHELVES." }, { W_PHAM, "THE SOUP IS LEVEL." }, { W_WREN, "OVERHAND LEFT A BLACK JET IN HANGAR NINE. NOBODY WANTS IT BACK. H." }, { W_INES, "PLUMB COURIERS, GOOD MORNING. YES. HOW HIGH UP?" } }; } }
    took[part] = one.ms(); }; make(9); spread(11, [&](int part) { if (part != 9) make(part); }); // that one uses all the threads itself
    { std::string s; for (float ms : took) s += " " + std::to_string((int)ms); LOG("      jobs:%s", s.c_str()); }
    for (int m = 0; m < MISSIONS; m++) { Plan& P = plan[m]; P.v.tint = mission(m).tint; if (P.ok && mission(m).mesh >= 0) for (auto& c : T.parked) for (Parked& p : c) if (p.mesh >= 0 && len(p.pos - P.v.pos) < 9) p.mesh = -1; } C.tick(t, blow()); // it stands there from the start
}
int strad() const { return C.strad0; }
bool rcEast() const { return C.rc.deep[1] > 5; } // is there anything east of downtown?

// ---- taking one, failing, trying again
void land() { chute = web = zip = cling = webbed = false; room = 0; hail = -1; rid = snag = RideId(); trip = Trip(); vel = V(0, 0, 0); who = 0; lean = V(0, 0, 0); inLift = aboard = -1; stuck = 0; msgT = 0; }
void accept(int m) {
    card = -1; on = m; at = 0; clock_ = 0; lost.clear(); won = -1; jv = -1; radio.clear(); hp = 1; const Plan& P = plan[m];
    if (mission(m).mesh >= 0) { Veh v = P.v; v.tint = mission(m).tint; const float R = v.mesh == M_JET ? 16.f : 9.f; for (auto& c : T.parked) for (Parked& p : c) if (p.mesh >= 0 && len(p.pos - v.pos) < R) p.mesh = -1; for (Veh& o : veh) if (o.mesh >= 0 && len(o.pos - v.pos) < R) o.mesh = -1; jv = addVeh(v); }
    if (m == J_STORM) tod = 20.4f; ev.push_back(E_PICK); enter(true);
}
void enter(bool fresh) { // the step begins, or begins again
    const Step& s = now_(); left = s.secs; prog = slack = quietT = leadT = 0; ringAt = 0; chaser.clear();
    if (fresh) { ck.in = inJob(); ck.mode = mode; ck.v = jv >= 0 ? veh[jv] : Veh(); ck.pos = pos; ck.yaw = yaw; ck.pitch = pitch; ck.hp = hp; ck.who = who; ck.lean = lean; tell(s.say); }
    if (s.kind == ST_LOSE) for (int k = 0; k < 3; k++) { Chaser c = { me() + V(sinf(k * 2.1f + 1) * 330, 70 + 25.f * k, cosf(k * 2.1f + 1) * 330), V(0, 0, 0), 0, false }; for (int n = 0; n < 60 && C.solidAt(c.p); n++) c.p.y += 25; chaser.push_back(c); }
}
void retry() {
    lost.clear(); land(); if (jv >= 0) veh[jv] = ck.v; if (ck.in) { cur = jv; mode = ck.mode; camYaw = camPitch = 0; } else { mode = FOOT; cur = -1; } pos = ck.pos; yaw = ck.yaw; pitch = ck.pitch; hp = tmax(ck.hp, .5f + .5f * (1 - tmin(1.f, mission(on).hurt))); who = ck.who; lean = ck.lean; if (at == 0) hp = 1; blink = 1; radio.clear(); enter(false); ev.push_back(E_CALL);
}
void quitJob() { on = -1; jv = -1; lost.clear(); chaser.clear(); radio.clear(); card = -1; aiming = false; }
void lose(const std::string& why) { if (on < 0 || !lost.empty()) return; lost = why; radio.clear(); ev.push_back(E_LOST); }
void finish() {
    const int m = on; const Mission& M = mission(m); const std::vector<Talk> e = plan[m].end; const bool first_ = !(cleared >> m & 1); cleared |= 1u << m; last_ = clock_; if (best[m] <= 0 || clock_ < best[m]) best[m] = clock_; if (M.own >= 0) { owns[M.own] = true; last[ownFlies(M.own)] = M.own; if (jv >= 0 && veh[jv].mesh == ownMesh(M.own)) veh[jv].mine = M.own; } if (M.upg >= 0) up[M.upg] = 3;
    quitJob(); again = -1; won = m; wonT = 9; ev.push_back(E_WON); if (first_) tell(e);
}
void next() { if (at + 1 >= (int)plan[on].step.size()) { finish(); return; } at++; ev.push_back(E_PICK); enter(true); }
void visit(int m) { // straight to whoever gives it
    if (m >= (int)plan.size() || !unlocked(m)) return; quitJob(); land(); if (mode != FOOT && cur >= 0) { if (veh[cur].guest || !veh[cur].down) veh[cur].mesh = -1; } mode = FOOT; cur = -1; hp = 1; if (cleared >> m & 1) again = m;
    if (!beside(plan[m].p, 2.2f, pos)) pos = plan[m].p + V(0, .05f, 0); yaw = yawOf(plan[m].p - pos); pitch = 0; ground = true; blink = 1;
}
void startOver() { quitJob(); cleared = 0; again = -1; for (float& b : best) b = 0; for (bool& o : owns) o = false; for (int& u : up) u = 0; }

// ---- every moment of it
void chase(float dt) {
    const vec3 m = me(); bool any = false; float near_ = 1e9f; for (size_t k = 0; k < chaser.size(); k++) {
        Chaser& c = chaser[k]; const vec3 d = m + V(sinf(k * 2.1f) * 16, 8 + 5.f * k, cosf(k * 2.1f) * 16) - c.p; const float L = tmax(1.f, len(d)); vec3 want = d * (tmin(112.f, 24 + L * .8f) / L), h; const float sp = len(c.v); if (sp > 3 && C.ray(c.p, c.v * (1 / sp), tmax(40.f, sp * 1.1f), h)) want = want * .15f + UP * 62; c.v = mix(want, c.v, expf(-2.2f * dt)); const vec3 n = c.p + c.v * dt; if (C.solidAt(n)) c.v = V(0, 45, 0), c.p.y += 45 * dt; else c.p = n; if (len(flat(c.v)) > 4) c.yaw = c.yaw + wrapAngle(yawOf(c.v) - c.yaw) * tmin(1.f, 4 * dt);
        const vec3 s = m + V(0, 1, 0) - c.p; const float D = len(s); c.sees = D < 300 && !(D > 6 && C.ray(c.p, s * (1 / D), D - 4, h)); any |= c.sees; if (c.sees) near_ = tmin(near_, D); }
    slack = clampf(slack + (near_ < 120 ? dt / 9 : -dt / 10), 0, 1); quietT = any ? tmax(0.f, quietT - 2 * dt) : quietT + dt;
}
bool through(const Step& s) const { const vec3 d = me() + V(0, 1, 0) - s.ring[ringAt]; return on == J_GROUND ? len(flat(d)) < s.R && d.y > -s.R && d.y < STACK * 2 + s.R : len(d) < s.R; }
static constexpr float STACK = 32; // whoever swings goes up and down a lot: there are three rings above each other, and any of them will do
bool reached(const Step& s) const {
    if (s.car && !inJob()) return false; if (!s.car && mode != FOOT) return false; const vec3 d = me() - spotAt(s.at); const float R = mode == FOOT ? 3.5f : mode == DRIVE ? 11.5f : 15.f, sp = mode == FOOT ? 0 : len(veh[cur].vel); return len(flat(d)) < R && fabsf(d.y) < 3.5f && sp < 5 && (mode != FLY || veh[cur].down);
}
void run(float dt, const Input& in) {
    const Step s = now_(); const Mission& M = mission(on); clock_ += dt; const bool ride = inJob(); const float sp = mode == FOOT ? 0 : len(veh[cur].vel);
    if (jv >= 0 && veh[jv].mesh < 0) { lose("THERE IS NOTHING LEFT TO DRIVE"); return; } if (ride && 1 - hp > M.hurt) { lose(on == J_PASSENGER ? "SHE GOT OUT, AND SHE SLAMMED THE DOOR" : on == J_PART ? "THE VALVE IS BENT" : "TOO MUCH OF IT IS BROKEN"); return; }
    if (s.secs > 0 && s.kind != ST_HOLD && s.kind != ST_STAY) { left -= dt; if (left <= 0) { lose("TOO LATE"); return; } }
    switch (s.kind) {
    case ST_GO: if (reached(s)) next(); break;
    case ST_RINGS:
        if ((!s.car || ride) && through(s)) { ringAt++; ev.push_back(E_CALL); if (ringAt >= (int)s.ring.size()) { ringAt--; next(); return; } }
        if (on == J_SEVENTY && ringAt > 0) { slack = clampf(slack + (sp < 31.3f || !ride ? dt / 4 : -dt / 5), 0, 1); if (slack >= 1) lose("BELOW SEVENTY. THE CELLS COOKED"); }
        if (on == J_GROUND && ringAt > 0) { slack += (mode == FOOT && ground && pos.y < 2 ? dt / 8 : 0); if (slack >= 1) lose("THE SIDEWALK KNOWS WHERE YOU ARE"); } break;
    case ST_HOLD: { const vec3 d = pos - spotAt(s.at); if (mode == FOOT && ground && len(flat(d)) < s.R && fabsf(d.y) < 4 && !in.x && !in.z) prog += dt; if (prog >= s.secs) next(); break; }
    case ST_FOLLOW: { const float d = len(me() - leadPose().p); const bool off = ride && !veh[jv].down; if (leadT > 0 || (off && me().y > 60)) leadT += dt * .72f; if (leadT > 0) slack = clampf(slack + (d > 450 ? dt / 9 : d < 60 ? dt / 4 : -dt / 5), 0, 1); if (slack >= 1) { lose(d > 200 ? "IT IS GONE" : "THEY SAW YOU"); return; } if ((8 + leadT) * 2 >= plan[on].lead.size() - 18.f) next(); break; }
    case ST_CATCH: if (mode == RIDE && rid.kind == R_TRAIN) next(); break;
    case ST_STAY: if (mode == RIDE && rid.kind == R_TRAIN) prog += dt; if (prog >= s.secs) next(); break;
    case ST_LOSE: chase(dt); if (slack >= 1) lose("THEY HAVE YOU"); else if (quietT >= 8) next(); break;
    case ST_SPEED: if (ride && veh[jv].air >= 343) prog += dt; if (prog >= 2.5f) next(); break;
    case ST_DOWN: if (mode == FOOT && ground && pos.y < 3) next(); break;
    }
}
bool story(float dt, Input& in) { // false: the world stands still
    if (!radio.empty()) { if (radioT <= 0) ev.push_back(E_RADIO); radioT += dt; if (radioT > talkTime(radio[0])) radio.erase(radio.begin()), radioT = 0; } if (wonT > 0) wonT -= dt;
    { float want = 0; if (on == J_STORM) { const Step& s = now_(); want = s.kind == ST_HOLD ? 1 - prog / s.secs : s.kind == ST_DOWN ? 0.f : 1.f; } storm = toward(storm, want, dt * .10f); }
    talk = -1; aiming = false; if (on >= 0) {
        if (!lost.empty()) { if (in.use || in.enter) retry(); else if (in.drop || in.back) { quitJob(); land(); if (mode != FOOT && !veh[cur].down) { veh[cur].mesh = -1; mode = FOOT; cur = -1; const Spot* b = 0; for (const Spot& s : C.spot) if (!s.kind && (!b || len(flat(s.p - pos)) < len(flat(b->p - pos)))) b = &s; if (b) pos = b->p; if (blocked(pos)) unstick(); blink = 1; } } in = Input(); return false; }
        if (in.drop) { quitJob(); say("YOU LEFT THE JOB. IT WILL WAIT", 4); return true; }
        run(dt, in); if (on >= 0) { const Step& s = now_(); if (s.kind == ST_GO || s.kind == ST_HOLD) aim = s.at, aiming = true; } if (!lost.empty()) { in = Input(); return false; } return true; }
    if (card >= 0) { if (in.use || in.enter) accept(card); else if (in.back) card = -1; in = Input(); return true; }
    float bd = 1e9f; for (int m = 0; m < (int)plan.size(); m++) if (waits(m)) { const float d = len(plan[m].p - me()); if (d < bd) { bd = d; aim = Spot(); aim.p = plan[m].p; aim.bld = aim.kind = aim.m = 0; aim.floor = 1; aiming = true; if (d < 3.6f && mode == FOOT && !room && (d < 1 || dot(dirFrom(yaw, 0), norm(flat(plan[m].p - pos))) > .3f)) talk = m; } } return true;
}
