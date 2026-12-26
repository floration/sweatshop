// big.h - numbers of any size. A Big is an ordinary double until 1e15; past that it is a tower of tens:
//   l = 0: the number is m.   l = 1: 10^m.   l = 2: 10^(10^m).   l = 3: 10^(10^(10^m)) ... up to 9 quintillion tens on top of each other.
// The game keeps amounts as Lg, which is the base-10 logarithm of the amount, itself a Big. So multiplying is adding, and nothing overflows.
// About 15 digits are kept at the top of the tower. Adding 1 to 10^(10^20) changes nothing, as with every number of this kind.
#pragma once
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>

struct Big {
    double m; long long l; static const long long INF = 0x7fffffffffffffffLL;
    Big() : m(0), l(0) {}
    Big(double v) : m(v), l(0) { if (!(fabs(v) < 1e15)) norm(); }
    Big(double v, long long k) : m(v), l(k) { norm(); }
    void norm() { if (l == INF || m != m) return; double a = fabs(m); const double s = m < 0 ? -1 : 1; if (a > 1.79e308) { m = s; l = INF; return; } while (a >= 1e15) { a = log10(a); l++; } while (l > 0 && a < 15) { a = pow(10.0, a); l--; } m = s * a; }
    explicit operator bool() const { return m != 0; }
    bool inf() const { return l == INF; } bool nan() const { return m != m; }
    Big operator-() const { Big r = *this; r.m = -r.m; return r; }
    static int cmpAbs(const Big& a, const Big& b) { if (a.l != b.l) return a.l < b.l ? -1 : 1; const double x = fabs(a.m), y = fabs(b.m); return x < y ? -1 : x > y; }
    static int cmp(const Big& a, const Big& b) { if (!(a.l | b.l)) return a.m < b.m ? -1 : a.m > b.m; const bool na = a.m < 0, nb = b.m < 0; if (na != nb) return na ? -1 : 1; return na ? -cmpAbs(a, b) : cmpAbs(a, b); }
    static Big logAbs(const Big& a) { if (a.l == INF) return a.m < 0 ? -a : a; if (a.l == 0) return a.m == 0 ? Big(-1, INF) : Big(log10(fabs(a.m))); return Big(fabs(a.m), a.l - 1); }
    static Big p10(const Big& x) { if (x.l == INF) return x.m < 0 ? Big() : x; if (x.l == 0) return x.m < 15 ? Big(pow(10.0, x.m)) : Big(x.m, 1); return x.m < 0 ? Big() : Big(x.m, x.l + 1); }
    static Big add(Big a, Big b) {
        if (a.inf()) return a; if (b.inf()) return b; if (a.m == 0) return b; if (b.m == 0) return a; int c = cmpAbs(a, b); if (c < 0) std::swap(a, b); const bool same = (a.m < 0) == (b.m < 0); if (!c && !same) return Big(); if (a.l == 0) return Big(a.m + b.m); if (a.l > 1) return a;
        const double la = fabs(a.m), lb = b.l ? fabs(b.m) : log10(fabs(b.m)), d = pow(10.0, lb - la), r = same ? 1 + d : 1 - d; if (r <= 0) return Big(); return Big((a.m < 0 ? -1 : 1) * (la + log10(r)), 1);
    }
    static Big mul(const Big& a, const Big& b, int way) { if (a.m == 0) return a; if (b.m == 0) return way > 0 ? b : Big(a.m < 0 ? -1 : 1, INF); const bool neg = (a.m < 0) != (b.m < 0); Big r = p10(way > 0 ? add(logAbs(a), logAbs(b)) : add(logAbs(a), -logAbs(b))); return neg ? -r : r; }
};
static inline Big operator+(const Big& a, const Big& b) { return (a.l | b.l) ? Big::add(a, b) : Big(a.m + b.m); }
static inline Big operator-(const Big& a, const Big& b) { return (a.l | b.l) ? Big::add(a, -b) : Big(a.m - b.m); }
static inline Big operator*(const Big& a, const Big& b) { return (a.l | b.l) ? Big::mul(a, b, 1) : Big(a.m * b.m); }
static inline Big operator/(const Big& a, const Big& b) { return (a.l | b.l) ? Big::mul(a, b, -1) : Big(a.m / b.m); }
static inline Big& operator+=(Big& a, const Big& b) { return a = a + b; }
static inline Big& operator-=(Big& a, const Big& b) { return a = a - b; }
static inline Big& operator*=(Big& a, const Big& b) { return a = a * b; }
static inline bool operator<(const Big& a, const Big& b) { return Big::cmp(a, b) < 0; }
static inline bool operator>(const Big& a, const Big& b) { return Big::cmp(a, b) > 0; }
static inline bool operator<=(const Big& a, const Big& b) { return Big::cmp(a, b) <= 0; }
static inline bool operator>=(const Big& a, const Big& b) { return Big::cmp(a, b) >= 0; }
static inline bool operator==(const Big& a, const Big& b) { return a.m == b.m && a.l == b.l; }
static inline bool operator!=(const Big& a, const Big& b) { return !(a == b); }
static inline Big tmin(const Big& a, const Big& b) { return a < b ? a : b; }
static inline Big tmax(const Big& a, const Big& b) { return a > b ? a : b; }
static inline double num(const Big& a) { if (a.l == 0) return a.m; const double s = a.m < 0 ? -1 : 1; return a.l == 1 && fabs(a.m) < 300 ? s * pow(10.0, fabs(a.m)) : s * 1e300; }     // back to an ordinary number, 1e300 at most
static inline Big fl(const Big& a) { return a.l ? a : Big(floor(a.m)); }
static inline int mod10(const Big& a) { return a.l ? 0 : (int)fmod(a.m, 10.0); }
static Big tower(long long k, double x) { Big t = x; long long i = 0; for (; i < k && i < 8; i++) t = Big::p10(t); if (i < k) t.l += k - i; return t; }     // 10^(10^(...^x)), k tens
static std::string bigStr(const Big& a) { char b[64]; if (a.inf()) return a.m < 0 ? "-z" : "z"; if (a.l) snprintf(b, sizeof b, "T%lld:%.17g", a.l, a.m); else snprintf(b, sizeof b, "%.17g", a.m); return b; }
static Big bigRead(const char*& p) {         // the next number of a line. Old saves wrote nothing at all as -1e30
    while (*p == ' ') p++; char* e; if (*p == '-' && p[1] == 'z') { p += 2; return Big(-1, Big::INF); } if (*p == 'z') { p++; return Big(); }
    if (*p == 'T') { const long long l = strtoll(p + 1, &e, 10); p = e; if (*p != ':') return Big(); const double m = strtod(p + 1, &e); p = e; return m == m && l >= 0 && l < Big::INF ? Big(m, l) : Big(); }
    const double v = strtod(p, &e); p = e; if (v != v) return Big(); return v < -1e20 ? Big(-1, Big::INF) : Big(v);
}
