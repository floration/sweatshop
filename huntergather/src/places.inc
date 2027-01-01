// places.inc - included inside struct Game: getting around. The bicycle, the truck, the motorboat, the seaplane, the diving gear and the map.
bool ride[RIDES] = {}, biking = false; int via = -1 /* what one came here with, -1 at home or with the rowboat */, seen = 1 /* places one has been to, one bit each */, tripTo = 0, tripBy = 0; float pedal = 0;
int mRide[RIDES + 1] = {}, mWheel = 0, mCrank = 0, mPedal = 0, mProp = 0, mHelmet = 0, mTank = 0;
void placesInit() { mRide[RIDE_BIKE] = P->model("bicycle"); mRide[RIDE_TRUCK] = P->model("truck"); mRide[RIDE_MOTOR] = P->model("motorboat"); mRide[RIDE_PLANE] = P->model("plane"); mRide[RIDE_PUNT] = P->model("swampboat"); mWheel = P->model("bikewheel"); mCrank = P->model("bikecrank"); mPedal = P->model("bikepedal"); mProp = P->model("prop"); mHelmet = P->model("helmet"); mTank = P->model("airtank"); wildInit(); }
void clearPlaces() { for (bool& b : ride) b = false; biking = false; via = -1; seen = 1; clearWild(); }
bool diving() const { return !inside && isIsle(pos) == P_REEF; }
bool winterIn(int pl) const { return pl == P_SNOW || ((pl == P_TOWN || pl == P_CITY) && seas[3] > 0.5f); }

// ------------------------------------------------------------------ where the vehicles stand
// Everything one owns waits in town; anywhere else there is only the one that brought the player
bool parked(int r, int pl) const { if (r == RIDE_UFO) return via == r && pl != P_TOWN; if (r == RIDE_PUNT) return pl == P_TOWN || (pl == P_SWAMP && via == r); return (r == RIDE_TRUCK || r == RIDE_MOTOR || r == RIDE_PLANE) && ride[r] && (pl == P_TOWN || via == r) && ridePt(r, pl); }
const Pt* ridePt(int r, int pl) const { return P->ptOf(r == RIDE_TRUCK ? "truck" : r == RIDE_MOTOR ? "moor" : r == RIDE_PUNT ? "punt" : "plane", pl); }
float rideYaw(int r, int pl) const { return r == RIDE_TRUCK ? ridePt(r, pl)->w : r == RIDE_PUNT ? 0.0f : pl == P_TOWN ? PI / 2 : pl == P_ISLE ? -PI / 2 : 0.0f; }
Mat rideMat(int r, int pl) const {
    if (r == RIDE_UFO) return mT(pos + V(0, 1.1f * at * at, 0)) * mY(yaw + 2.2f * at * at);      // no vehicle at all, only a beam
    const Pt& q = *ridePt(r, pl); const float a = rideYaw(r, pl); vec3 p = V(q.x, r == RIDE_TRUCK ? P->ground(q.x, q.z) : pl == P_REEF ? q.y : r == RIDE_PLANE ? -0.47f : -0.35f, q.z); float up = 0; if (act == A_LEAVE && tripBy == r) { p += dirOf(a) * ((r == RIDE_PLANE ? 3.2f : 1.7f) * at * at); up = r == RIDE_MOTOR ? 0.10f : r == RIDE_PUNT ? 0.04f * smooth(0, 1.2f, at) : 0; }
    Mat M = mT(p) * mY(a); if (r != RIDE_TRUCK) M = M * mT(0, 0.025f * sinf(time * 1.6f + r), 0) * mZ(0.018f * sinf(time * 1.1f + r)) * mX(-up + 0.014f * sinf(time * 1.3f)); return M;
}
// where one stands to get in: the boats and the plane are reached from the pier
vec3 getIn(int r, int pl) const { if (r == RIDE_UFO) { const Pt& s = *P->ptOf("spawn", pl); return V(s.x, pl == P_REEF ? P->ground(s.x, s.z) : s.y, s.z); } if (r == RIDE_PUNT && pl == P_TOWN) { const Pt& d = *P->ptOf("puntdock", 0); return V(d.x, d.y, d.z); } if (r != RIDE_TRUCK && pl <= P_ISLE) { const Pt& d = P->pt(pl ? "dock2" : "dock1"); return V(d.x, d.y, d.z); } if (r != RIDE_TRUCK && pl != P_REEF) { const Pt& s = *P->ptOf("spawn", pl); return V(s.x, s.y, s.z); } const Pt& q = *ridePt(r, pl); return V(q.x, P->ground(q.x, q.z), q.z); }
bool nearRide(vec3 p, float r) const { const int pl = placeOf(p); const Pt* q = P->ptOf("truck", pl); return q && hypotf(q->x - p.x, q->z - p.z) < r + 0.6f; }      // nothing grows where the truck stands, bought or not
void pushRides(vec3& p, float rad, int pl) const {
    if (!parked(RIDE_TRUCK, pl)) return; const Pt& q = *ridePt(RIDE_TRUCK, pl); const Model& m = P->models[mRide[RIDE_TRUCK]]; const float hx = m.hi[0] + rad, hz = tmax(m.hi[2], -m.lo[2]) + rad, dx = p.x - q.x, dz = p.z - q.z; if (fabsf(dx) >= hx || fabsf(dz) >= hz) return; if (hx - fabsf(dx) < hz - fabsf(dz)) p.x = q.x + (dx < 0 ? -hx : hx); else p.z = q.z + (dz < 0 ? -hz : hz);
}
// the vehicle that can bring one there from here, -1 if none can
int wayTo(int to) const { const int here = isIsle(pos); if (to == here || (to == P_REEF && !ride[RIDE_DIVE])) return -1; for (int r : { RIDE_TRUCK, RIDE_MOTOR, RIDE_PLANE }) if (parked(r, here) && (PLACE[to].by >> r & 1) && (PLACE[here].by >> r & 1)) return r; return -1; }
template<class F> void rideOffers(F offer) const {
    const int here = isIsle(pos); const char* T[RIDES + 1] = { "", "Get into the truck", "Take the motorboat", "", "Fly somewhere", here == P_SWAMP ? "Take the boat home" : "Take the boat to the swamp" }; if (diving()) T[RIDE_MOTOR] = "Swim up to the motorboat";
    for (int r : { RIDE_MOTOR, RIDE_PLANE, RIDE_TRUCK, RIDE_PUNT }) if (parked(r, here)) { offer(G_TRIP, r, getIn(r, here), r == RIDE_TRUCK ? 3.7f : 2.4f, r == RIDE_TRUCK ? 2.4f : 1.4f, r == RIDE_PLANE ? -0.2f : 0.0f, T[r]); }
}
void startTrip(int to, int with = -1) { const int r = with >= 0 ? with : wayTo(to); if (r < 0) { play(S_NO); toast(PLACE[to].needs); return; } tripTo = to; tripBy = r; menu = M_NONE; biking = false; setAct(A_LEAVE); if (r == RIDE_UFO) { speed = 0; play(S_UFO, 0.9f, 1.2f); play(S_ZAP, 0.5f); return; } play(S_ENGINE, 0.8f, r == RIDE_PLANE ? 1.35f : r == RIDE_MOTOR ? 1.1f : r == RIDE_PUNT ? 1.5f : 0.85f); }
void takePunt() { startTrip(isIsle(pos) == P_SWAMP ? P_TOWN : P_SWAMP, RIDE_PUNT); }      // it has only one way to go, so no map
void updateTrip() { if (at > 1.7f && !fadeTo) fadeTo = 200 + tripTo; }
void arrive(int to) {      // called by go() while the picture is dark
    const int from = isIsle(pos); inside = false; room = 0; side = 0; bgSide = bgRow = false; via = to == P_TOWN ? -1 : tripBy; const Pt* s = to == P_TOWN && tripBy == RIDE_TRUCK ? P->ptOf("road", 0) : to == P_TOWN && tripBy == RIDE_PUNT ? P->ptOf("puntdock", 0) : P->ptOf("spawn", to); pos = V(s->x, s->y, s->z); if (via == RIDE_TRUCK || (to == P_TOWN && tripBy == RIDE_TRUCK) || to == P_REEF) pos.y = P->ground(pos.x, pos.z); pos.y = footing(pos.x, pos.z, pos.y + 0.3f); yaw = s->w; act = A_NONE; at = 0; cy = wrapAngle(yaw + PI); look = pos; cdNow = cd; const bool first = !(seen >> to & 1); seen |= 1 << to; arrivedAt = time; firstTime = first; if (to == P_DESERT) arriveDesert();
    if (tripBy == RIDE_UFO && to == P_TOWN) { pos = ufoAt + V(4.9f, 0, 0.7f); pos.y = footing(pos.x, pos.z, P->ground(pos.x, pos.z) + 0.3f); yaw = PI / 2; cy = wrapAngle(yaw + PI); look = pos; }      // the beam ends in front of the ramp
    for (auto& b : bugs) if (!b.fixed) placeBug(b); for (auto& f : fish) { f.gone = true; placeFish(f, true); } updateAir(0, true); if (from != to) wildArrive(to); saveWait = tmin(saveWait, 1.0f);
}
float arrivedAt = -99; bool firstTime = false;

// ------------------------------------------------------------------ the bicycle: folds up and comes along
void toggleBike() { if (!ride[RIDE_BIKE] || inside || diving() || act != A_NONE) { if (ride[RIDE_BIKE] && inside) toast("Not in the museum"); return; } biking = !biking; if (hover && biking) play(S_UFO, 0.3f, 1.8f); else play(biking ? S_CLINK : S_MOVE, 0.5f, 1.2f); }
static constexpr float BIKE = 0.76f, BIKE_SPEED = 7.4f, LEG_A = 0.27f, LEG_B = 0.315f, ARM_A = 0.21f, ARM_B = 0.29f;
// two bones from the joint to a point z ahead and y below it. The knee goes forward, the elbow backward
static void bend(float z, float y, float a, float b, float sign, float& first, float& second) { const float D = clampf(hypotf(z, y), fabsf(a - b) + 0.01f, a + b - 0.003f), at_ = atan2f(z, y), c = acosf(clampf((a * a + D * D - b * b) / (2 * a * D), -1, 1)); first = at_ + sign * c; second = PI - acosf(clampf((a * a + b * b - D * D) / (2 * a * b), -1, 1)); }
// the hips are z ahead of the middle of the bicycle and y above the ground
static vec3 saddle() { return V(0, 0.88f * BIKE, -0.27f * BIKE); }
Pose cycling() const {
    Pose p; p.down = 0; p.lean = 0.20f; p.out = 0.02f; p.fistL = true; p.nod = -0.05f; const vec3 h = saddle(); for (int k = 0; k < 2; k++) { const float r = k ? -0.17f : 0.17f, z = (-0.10f + r * sinf(pedal)) * BIKE - h.z, y = h.y - (0.29f + r * cosf(pedal)) * BIKE - 0.012f; bend(z, y, LEG_A, LEG_B, 1, k ? p.hipL : p.hipR, k ? p.kneeL : p.kneeR); }
    const float sy = h.y - 0.585f + 0.56f + 0.50f * cosf(p.lean), sz = h.z + 0.50f * sinf(p.lean), gy = 0.93f * BIKE, gz = 0.15f * BIKE; float s, e; bend(gz - sz, sy - gy, ARM_A, ARM_B, -1, s, e); p.shR = p.shL = s + p.lean; p.elR = p.elL = e; return p;
}
void drawBike(std::vector<DrawCmd>& d) const {      // one turn of the pedals is 2.4 turns of the wheels
    const Mat B = mT(pos) * mY(yaw) * mS(BIKE); const vec3 b = V(0, 0.29f, -0.10f); auto put = [&](int m, const Mat& M) { d.push_back({ m, M, 0, 0, 0, 0 }); }; put(mRide[RIDE_BIKE], B); for (float z : { -0.52f, 0.56f }) put(mWheel, B * mT(0, 0.34f, z) * mX(pedal * 2.4f)); put(mCrank, B * mT(b) * mX(pedal));
    for (int k = 0; k < 2; k++) { const float r = k ? -0.17f : 0.17f; put(mPedal, B * mT(b + V(k ? 0.11f : -0.11f, r * cosf(pedal), r * sinf(pedal)))); }
}

// ------------------------------------------------------------------ drawing
void drawRides(std::vector<DrawCmd>& d) const {
    const int here = isIsle(pos); for (int r : { RIDE_TRUCK, RIDE_MOTOR, RIDE_PLANE, RIDE_PUNT }) if (parked(r, here)) { const Mat M = rideMat(r, here); const float glow = target.kind == G_TRIP && target.i == r ? 0.06f + 0.04f * sinf(time * 6) : 0; d.push_back({ mRide[r], M, glow, 0, 0, 0 }); if (r == RIDE_PLANE) d.push_back({ mProp, M * mT(0, 1.45f, 2.82f) * mZ(act == A_LEAVE && tripBy == r ? 14 * at + 16 * at * at : 0.4f), 0, 0, 0, 0 }); }
}
bool drawTraveler(std::vector<DrawCmd>& d) const {      // while it sets off one sits in it, and only the boat is open
    if (act != A_LEAVE) return false; if (tripBy == RIDE_UFO) { Pose h; h.out = 0.55f; h.openR = true; h.hipR = 0.10f; h.kneeR = 0.30f; h.hipL = -0.05f; h.kneeL = 0.22f; h.ankR = h.ankL = 0.5f; h.nod = -0.25f; people.draw(d, 0, rideMat(RIDE_UFO, isIsle(pos)), h); } if (tripBy == RIDE_PUNT) { Pose h; h.down = 0.215f; h.hipR = h.hipL = 1.42f; h.kneeR = h.kneeL = 1.02f; h.shR = h.shL = 0.42f; h.elR = h.elL = 0.62f; h.out = 0.06f; h.fistL = true; h.lean = -0.04f * smooth(0, 0.8f, at); people.draw(d, 0, rideMat(RIDE_PUNT, isIsle(pos)) * mT(0, 0.08f, -0.64f), h); } if (tripBy == RIDE_MOTOR) { Pose h; h.down = 0.215f; h.hipR = h.hipL = 1.42f; h.kneeR = h.kneeL = 1.02f; h.shR = h.shL = 0.95f; h.elR = h.elL = 0.35f; h.inR = 0.30f; h.inL = 0.10f; h.out = 0.03f; h.fistL = true; h.lean = -0.06f * smooth(0, 0.8f, at); people.draw(d, 0, rideMat(RIDE_MOTOR, isIsle(pos)) * mT(0.30f, 0.12f, -0.22f), h); } return true;
}
void drawGear(std::vector<DrawCmd>& d, const Mat& base, const Pose& p) const { Mat T; People::arms(base, p, 0, 0, &T); d.push_back({ mHelmet, T * mT(0, 1.22f, 0) * mY(p.look - p.twist) * mX(p.nod - p.lean * 0.6f) * mT(0, 0.20f, 0) * mS(1.12f), 0, 0, 0, 0 }); d.push_back({ mTank, T * mT(0, 0.74f, -0.17f), 0, 0, 0, 0 }); }

// ------------------------------------------------------------------ the map
void mapMenu() {
    const float w = 900, h = 676, x = scrW / 2 - w / 2, y = 360 - h / 2; ui.panel(x, y, w, h, 28); ui.icon(IC_MAP, x + 24, y + 14, 50); ui.text("Where to?", x + 84, y + 50, 28, col(INK), 0, 0.04f); if (closer(x + w - 58, y + 18)) return; const int here = isIsle(pos);
    for (int i = 0; i < PLACES; i++) {
        const float cx = x + 32 + (i % 2) * 424, cy_ = y + 82 + (i / 2) * 116; const int r = beamMap ? beamTo(i) : wayTo(i); const bool at_ = i == here, can = r >= 0; if (ui.zone(1300 + i, cx, cy_, 412, 106)) { if (can) { startTrip(i, r); return; } play(S_NO); toast(at_ ? "You are already here" : needText(i).c_str()); }
        ui.box(cx, cy_, 412, 106, 18, col(can ? 0xffffff : 0xeaf1f4)); ui.box(cx, cy_, 412, 106, 18, col(SOFT), 5); ui.box(cx + 16, cy_ + 18, 70, 70, 35, col(PLACE[i].color, can || at_ ? 1.0f : 0.45f)); ui.icon(at_ ? IC_HAND : beamMap ? (int)IC_UFO : can ? RIDE_ICON[r] : i == P_REEF ? IC_HELMET : i == P_CAVE ? IC_TOOL + 6 : PLACE[i].by & BY_TRUCK ? IC_TRUCK : PLACE[i].by & BY_MOTOR ? IC_MOTOR : IC_PLANE, cx + 24, cy_ + 26, 54, can || at_ ? 1.0f : 0.5f);
        ui.text(PLACE[i].name, cx + 102, cy_ + 34, 20, col(can || at_ ? INK : INK2), 0, 0.04f); const int n = ui.para(PLACE[i].line, cx + 102, cy_ + 57, 296, 14.5f, col(INK2)); const std::string s = at_ ? "You are here" : !can ? needText(i) : !(seen >> i & 1) ? "New" : wishIn(i); if (!s.empty()) ui.text(s.c_str(), cx + 102, cy_ + 59 + n * 19, 14.5f, col(at_ || can ? GREENB : REDB), 0, 0.04f); if (ui.on(1300 + i)) ui.frame(cx, cy_, 412, 106, 18);
    }
}
std::string needText(int i) const {      // why one cannot go there from here
    if (beamMap) return i == P_CAVE ? "The beam does not go through rock" : !(seen >> i & 1) ? "He only finds places you have been to" : "Needs the diving gear"; if (i == P_CAVE) return favorDone(1) ? PLACE[i].needs : "Shut. Talk to the miner behind the quarry"; if (i == P_ISLE && boat && !ride[RIDE_MOTOR] && !ride[RIDE_PLANE]) return "Row there from the long pier"; if (i == P_REEF && ride[RIDE_MOTOR] != ride[RIDE_DIVE]) return ride[RIDE_MOTOR] ? "Needs the diving gear" : "Needs the motorboat"; bool own = false; for (int r = 0; r < RIDES; r++) own = own || (ride[r] && (PLACE[i].by >> r & 1)); return own ? "Go home first" : PLACE[i].needs;
}
// what to do in a far place: anything the collection does not have yet, as long as the bag has room
std::string wishIn(int pl) const { for (int k = 0; k < LOTS_N; k++) if (neighborPlace(k) == pl && atHome(k) && wants(k)) return wishFor(k); return ""; }
std::string farGoal(vec3* where, int* icon) const {
    const int pl = isIsle(pos); { std::string s; for (int k = 0; k < LOTS_N; k++) if (favorPlace(k) == pl && !(full() && favorDone(k)) && favorGoal(k, s, where, icon)) return s; } if (pl == P_SWAMP) { const std::string s = bogGoal(); if (!s.empty()) return s; } if (full()) return "Your bag is full. Time to go home"; for (int i = 0; i < BEASTS; i++) if (BEAST[i].place == pl && !found[BEAST[i].item] && lvl[T_DART] && beasts[i].st != ST_AWAY) return "Look for tracks";
    static const char* S[PLACES] = { "", "", "Look around in the sand", "Look between the big trees", "Look around in the snow", "Look at the rocks around the volcano", "Look at the tables of the flea market", "Look between the corals", "Look around between the puddles", "Break the rocks down here and look between the glowing caps" }; for (int k = 0; k < LOTS_N; k++) if (neighborPlace(k) == pl && !(met >> k & 1)) return std::string("Somebody lives here. Say hello to the ") + neighbor(k).work; const std::string w = wishIn(pl); return w.empty() || fmodf(time, 24) < 12 ? std::string(S[pl]) : w;
}
void placeSign() { const float a = smooth(0.4f, 0.9f, time - arrivedAt) * smooth(4.8f, 4.0f, time - arrivedAt); if (a <= 0 || inside) return; const int i = isIsle(pos); ui.over(PLACE[i].name, scrW / 2, 178, 56, 0.5f, a); ui.over(PLACE[i].line, scrW / 2, 212, 20, 0.5f, a); }
