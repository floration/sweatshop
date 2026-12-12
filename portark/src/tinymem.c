/* Memory and string helpers for the small MSVC build. They normally come from vcruntime140.dll,
   which is not part of Windows, so they are defined here. Plain C with no headers so the
   declarations can't clash with the C++ overloads in <string.h>. */
#ifdef _MSC_VER
typedef unsigned long long size_t;
void __stosb(unsigned char *, unsigned char, size_t);
void __movsb(unsigned char *, const unsigned char *, size_t);
#pragma intrinsic(__stosb, __movsb)
#pragma function(memset, memcpy, memmove)

void *memset(void *d, int c, size_t n) { __stosb((unsigned char *)d, (unsigned char)c, n); return d; }
void *memcpy(void *d, const void *s, size_t n) { __movsb((unsigned char *)d, (const unsigned char *)s, n); return d; }
void *memmove(void *d, const void *s, size_t n) {
    unsigned char *dp = (unsigned char *)d;
    const unsigned char *sp = (const unsigned char *)s;
    if (dp <= sp || dp >= sp + n) { __movsb(dp, sp, n); return d; }
    while (n--) dp[n] = sp[n];
    return d;
}
char *strchr(const char *s, int c) {
    for (;; s++) { if (*s == (char)c) return (char *)s; if (!*s) return 0; }
}
char *strrchr(const char *s, int c) {
    const char *r = 0;
    for (;; s++) { if (*s == (char)c) r = s; if (!*s) return (char *)r; }
}
#endif
