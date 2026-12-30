// orders.h - what the factory makes, and what everybody says about it.
#pragma once
#include "models.h"

static const char* const INAME[I_N] = { "TOASTER", "RUBBER DUCK", "PHONE", "TEAPOT", "WHEEL", "PROPELLER", "LIGHT BULB", "SPRING", "BOOT", "ALARM CLOCK", "FAUCET", "PLUNGER", "HORN", "CONE", "MUG", "GEAR", "PLANK", "BUCKET", "IRON", "STEEL BAR", "SPINDLE",
    "FISH", "BANANA", "BRICK", "WRENCH", "RUBBER CHICKEN", "GNOME", "SANDWICH", "TEETH", "DYNAMITE", "HAND", "FOOT", "LEG", "ARM", "HEAD", "BOX", "BIT" };
static bool isLimb(int k) { return k >= I_HAND && k <= I_HEAD; }

// where a part goes: its middle above the turntable, and how it is turned (degrees about x, y, z)
struct Slot { int kind; bool flat; float x, y, z, rx, ry, rz; };
struct Order { const char* name; const char* note; std::vector<Slot> s; };
// Part sizes, for whoever adds one: tools\things.py builds them, and the self-test says when a part of an order floats or sinks.
static const std::vector<Order>& orders() {
    static const std::vector<Order> O = {
        { "TOAST BOAT", "FLOATS ONCE", { { I_TOASTER, false, 0, 0, 0, 0, 0, 0 }, { I_PROP, false, 0, 0, 1, 0, 180, 0 }, { I_DUCK, false, 0, 1, 0, 0, 0, 0 } } },
        { "TEA HORN", "FOR LOUD TEA", { { I_TEAPOT, false, 0, 0, 0, 0, 0, 0 }, { I_HORN, false, 1, 0, 0, 0, 0, 0 }, { I_BULB, false, 0, 1, 0, 0, 0, 0 } } },
        { "BOOT CLOCK", "TELLS SHOE TIME", { { I_BOOT, false, 0, 0, 0, 0, 0, 0 }, { I_CLOCK, false, 0, 1.012f, -.072f, 0, 0, 0 } } },
        { "PHONE ON A SPRING", "HARD TO ANSWER", { { I_BUCKET, false, 0, 0, 0, 0, 0, 0 }, { I_SPRING, false, 0, 1, 0, 0, 0, 0 }, { I_PHONE, false, 0, 1, 0, 0, 0, 0 } } },
        { "MOBILE BATH", "STREET LEGAL", { { I_BUCKET, false, 0, 0, 0, 0, 0, 0 }, { I_WHEEL, false, 1, 0, 0, 0, 90, 0 }, { I_WHEEL, false, -1, 0, 0, 0, -90, 0 }, { I_FAUCET, false, 0, 1, 0, 0, 0, 0 } } },
        { "ROCKET MUG", "HOT AND FAST", { { I_CONE, false, 0, 0, 0, 0, 0, 0 }, { I_MUG, false, 0, 1, 0, 0, 0, 0 }, { I_PROP, false, 0, 1, 0, 90, 0, 0 } } },
        { "WALL PHONE", "FOR THE WALL", { { I_PLANK, false, 0, 0, 0, 0, 0, 0 }, { I_PHONE, true, 0, 1, 0, 0, 0, 0 }, { I_PLUNGER, false, 0, 1, 0, 0, 0, 0 } } },
        { "TURNED LAMP", "DO NOT TOUCH", { { I_GEAR, false, 0, 0, 0, 90, 0, 0 }, { I_SPINDLE, false, 0, 1, 0, 0, 0, 90 }, { I_BULB, false, 0, 1, 0, 0, 0, 0 } } },
        { "DUCK DRILL", "AGES 3 AND UP", { { I_SPINDLE, false, 0, 0, 0, 0, 0, 90 }, { I_DUCK, false, 0, 1, 0, 0, 0, 0 }, { I_PROP, false, 0, 1, 0, 90, 0, 0 } } },
        { "TRAVEL TOASTER", "NOW FLATTER", { { I_TOASTER, true, 0, 0, 0, 0, 0, 0 }, { I_WHEEL, false, 1, 0, 0, 0, 90, 0 }, { I_WHEEL, false, -1, 0, 0, 0, -90, 0 }, { I_HORN, false, 0, 1, 0, 0, 0, 0 } } },
        { "SHOWER HAT", "ONE SIZE", { { I_CONE, true, 0, 0, 0, 0, 0, 0 }, { I_BUCKET, false, 0, 1, 0, 180, 0, 0 }, { I_FAUCET, false, 0, 1, 0, 0, 0, 0 }, { I_DUCK, false, 0, 1, 0, 0, 0, 0 } } },
        { "STEAM CAR", "BRAKES SOLD APART", { { I_IRON, false, 0, 0, 0, 0, 0, 0 }, { I_GEAR, false, 1, 0, 0, 0, 90, 0 }, { I_GEAR, false, -1, 0, 0, 0, -90, 0 }, { I_TEAPOT, false, 0, 1, 0, 0, 0, 0 }, { I_HORN, false, 0, 1, 0, 0, 0, 0 } } },
        { "ALARM BOOT", "WAKES THE FOOT", { { I_BOOT, false, 0, 0, 0, 0, 0, 0 }, { I_SPRING, false, 0, 1.01f, -.072f, 0, 0, 0 }, { I_CLOCK, true, 0, 1, -.072f, 0, 0, 0 }, { I_PLUNGER, false, 0, 1, -.072f, 180, 0, 0 } } },
        { "GRANDFATHER CLOCK", "HE INSISTED", { { I_PLANK, true, 0, 0, 0, 0, 0, 0 }, { I_SPINDLE, false, 0, 1, 0, 0, 0, 90 }, { I_CLOCK, false, 0, 1, 0, 0, 0, 0 }, { I_CONE, false, 0, 1, 0, 0, 0, 0 } } },
        { "AIR CONDITIONER", "SAME AS LAST YEAR", { { I_SPINDLE, false, 0, 0, 0, 0, 0, 90 }, { I_TOASTER, false, 0, 1, 0, 0, 0, 0 }, { I_PROP, false, 0, 0, 1, 0, 0, 0 }, { I_FAUCET, false, 1, 0, 0, 0, 90, 0 }, { I_MUG, true, 0, 1, 0, 0, 0, 0 } } },
    };
    return O;
}
// The numbers above only say on which side of what is already there a part goes (1 or -1). For a part on top, y is 1 plus how far it
// sinks in, and x and z move it sideways, in meters, for things like the boot whose top is not in the middle. This works out the real places, so that everything touches.
struct Built { std::vector<M34> at; vec3 lo, hi; };
static const float FLATK = .16f, FLATW = 1.12f;
static M34 flatten(const M34& R, vec3) { float a = fabsf(R.x.y), b = fabsf(R.y.y), c = fabsf(R.z.y); vec3 s = V(FLATW, FLATW, FLATW); (a > b && a > c ? s.x : b > c ? s.y : s.z) = FLATK; return mS(s.x, s.y, s.z); }   // squashed along whichever of its sides was up
static vec3 boxOf(const M34& R, vec3 h) { return V(fabsf(R.x.x) * h.x + fabsf(R.y.x) * h.y + fabsf(R.z.x) * h.z, fabsf(R.x.y) * h.x + fabsf(R.y.y) * h.y + fabsf(R.z.y) * h.z, fabsf(R.x.z) * h.x + fabsf(R.y.z) * h.y + fabsf(R.z.z) * h.z); }
static Built assemble(const Order& o, const Models& m) {
    Built b; b.lo = V(0, 0, 0); b.hi = V(0, 0, 0); vec3 core = V(0, 0, 0), ch = V(0, 0, 0); const float D = PI / 180;
    for (size_t i = 0; i < o.s.size(); i++) {
        const Slot& s = o.s[i]; M34 R = mRY(s.ry * D) * mRX(s.rx * D) * mRZ(s.rz * D); if (s.flat) R = R * flatten(R, V(0, 0, 0)); vec3 h = boxOf(R, m.half(s.kind)), p; const float in = .012f;
        if (i == 0) { p = V(0, h.y, 0); core = p; ch = h; } else if (s.y > 0) p = V(s.x, b.hi.y + h.y - in - (s.y - 1), s.z); else p = V(core.x + (s.x != 0 ? s.x * (ch.x + h.x - in) : 0), s.x != 0 && (s.kind == I_WHEEL || s.kind == I_GEAR) ? h.y : tmax(core.y, h.y), core.z + (s.z != 0 ? s.z * (ch.z + h.z - in) : 0));
        R.t = p; b.at.push_back(R); vec3 lo = p - h, hi = p + h; if (i == 0) { b.lo = lo; b.hi = hi; } else { b.lo = V(tmin(b.lo.x, lo.x), tmin(b.lo.y, lo.y), tmin(b.lo.z, lo.z)); b.hi = V(tmax(b.hi.x, hi.x), s.y > 0 ? hi.y : b.hi.y, tmax(b.hi.z, hi.z)); }
    } return b;
}

// The boss has seen everything and noticed nothing.
static const char* const SAY_START[] = { "GOOD MORNING! ANOTHER PERFECT DAY.", "WELCOME BACK. I SEE YOU BROUGHT HANDS.", "412 DAYS WITHOUT AN INCIDENT. LOVELY.", "LOOK AT THIS PLACE. RUNS LIKE A DREAM.", "SMELL THAT? THAT IS QUALITY." };
static const char* const SAY_IDLE[] = { "I LIKE THE NOISE. IT MEANS PROFIT.", "THE MACHINE GIVES US WHAT WE NEED.", "KEEP IT UP. WHATEVER IT IS.", "MY DOCTOR SAYS I SHOULD GO HOME. HA!", "NOBODY LEAVES THIS JOB. NOBODY CAN.", "WE HAVE A RAMP NOW. FOR SAFETY.", "I HAD A HAND IN THIS. IT IS IN THERE.", "THE INSPECTOR CAME ONCE. LOVELY MAN.", "IS IT WARM IN HERE? NO. IT IS NOT." };
static const char* const SAY_SHIP[] = { "BEAUTIFUL. SEND IT TO THE CHILDREN.", "THAT IS EXACTLY WHAT I DREW.", "I WOULD BUY TWO.", "PERFECT. DO NOT CHECK IT.", "MY MOTHER HAS ONE OF THOSE." };
static const char* const SAY_BAD[] = { "IS THAT A FOOT? LUXURY MODEL. NICE.", "EXTRA PARTS! THAT IS CALLED VALUE.", "IT IS SUPPOSED TO DO THAT.", "CLOSE ENOUGH. CLOSE IS THE WORD." };
static const char* const SAY_HURT[] = { "YOU HAVE ANOTHER ONE, NO?", "WALK IT OFF. OR ROLL.", "THAT IS WHY WE GIVE YOU TWO.", "LEAVE THE HAND. WE CAN USE IT.", "DO NOT BLEED ON THE BELT. THANK YOU." };
static const char* const SAY_KO[] = { "NICE NAP? BACK TO WORK.", "SLEEPING ON THE JOB? I ADMIRE THAT.", "YOU FELL. THE FLOOR IS FINE, THANKS.", "I MOVED YOUR LEGS. THEY WERE IN THE WAY." };
static const char* const SAY_SEEN[] = { "TEAM SPIRIT! LOOK AT THEM GO.", "HE DOES THAT EVERY TUESDAY.", "THAT ONE IS EMPLOYEE OF THE MONTH.", "SOMEONE IS TAKING THEIR BREAK EARLY.", "THAT WAS LIKE THAT WHEN WE BOUGHT IT.", "I DID NOT SEE ANYTHING. DID YOU? NO.", "THAT IS JUST HOW THE BUILDING SOUNDS." };
