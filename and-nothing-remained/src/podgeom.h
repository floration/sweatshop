// podgeom.h - where things are in the capsule. You stand in its middle on y .13 and look at -z, where the hatch is. Used by its models (podmesh.h) and by whatever draws and moves them (cuts.h).
#pragma once
static const float POD_EYE = .13f + 1.65f, POD_DOORY = .15f, POD_DOORZ = .93f;
// The three screens: 0 a small one on the left, 1 the big one, 2 one on the right. away: 0 in front of you, 1 swung aside so that you can get out. yaw: where its front looks. w: how wide the glass is, it's three quarters as high
static void podScreen(int i, float away, vec3& at, float& yaw, float& w) {
    static const float A[3][2] = { { -64, -103 }, { -21, -66 }, { 46, 74 } }, D[3][2] = { { .60f, .60f }, { .57f, .54f }, { .60f, .58f } }, Y[3] = { 1.74f, 1.71f, 1.62f }, W[3] = { .25f, .42f, .26f };
    const float a = lerpf(A[i][0], A[i][1], away) * PI / 180, d = lerpf(D[i][0], D[i][1], away); at = V(sinf(a) * d, Y[i], -cosf(a) * d); yaw = a + PI; w = W[i]; }
static vec3 podEyeAt() { return V(sinf(.72f) * .62f, 1.97f, -cosf(.72f) * .62f); }
static float podEyeYaw() { return .72f + PI; }
static const float POD_WIN_A = .28f, POD_WIN_Y = 1.665f, POD_WIN_R = .116f;   // the window in the hatch: which way, how high above the hinge, how big
