/* A very small test helper: no dependencies, works with any C compiler. */
#ifndef MINITEST_H
#define MINITEST_H
#include <stdio.h>

static int mt_failures = 0;
static int mt_checks = 0;

#define CHECK(cond) do { mt_checks++; if (!(cond)) { \
    fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); mt_failures++; } } while (0)

#define CHECK_EQ(a, b) do { long long mt_a = (long long)(a), mt_b = (long long)(b); mt_checks++; \
    if (mt_a != mt_b) { fprintf(stderr, "%s:%d: %s == %s failed (%lld vs %lld)\n", \
    __FILE__, __LINE__, #a, #b, mt_a, mt_b); mt_failures++; } } while (0)

#define CHECK_STR(a, b) do { const char *mt_a = (a), *mt_b = (b); mt_checks++; \
    if (strcmp(mt_a, mt_b) != 0) { fprintf(stderr, "%s:%d: strings differ\n  got:      %s\n  expected: %s\n", \
    __FILE__, __LINE__, mt_a, mt_b); mt_failures++; } } while (0)

#define CHECK_NEAR(a, b, tol) do { double mt_a = (double)(a), mt_b = (double)(b); mt_checks++; \
    double mt_d = mt_a > mt_b ? mt_a - mt_b : mt_b - mt_a; \
    if (mt_d > (tol)) { fprintf(stderr, "%s:%d: %s ~ %s failed (%g vs %g)\n", \
    __FILE__, __LINE__, #a, #b, mt_a, mt_b); mt_failures++; } } while (0)

#define RUN(fn) do { fn(); } while (0)

#define TEST_REPORT() (printf("%d checks, %d failed\n", mt_checks, mt_failures), mt_failures ? 1 : 0)

#endif
