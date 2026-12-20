/* Tiny test helpers: no framework, just counts failures. */
#ifndef CHECK_H
#define CHECK_H
#include <stdio.h>

static int check_failures;
static int check_count;

#define CHECK(cond) do { check_count++; if (!(cond)) { \
  printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); check_failures++; } } while (0)

#define CHECK_EQ_LL(a, b) do { check_count++; long long _a = (long long)(a), _b = (long long)(b); \
  if (_a != _b) { printf("  FAIL %s:%d: %s == %lld, expected %lld\n", __FILE__, __LINE__, #a, _a, _b); \
  check_failures++; } } while (0)

#define CHECK_DONE(name) (printf("%s: %d checks, %d failed\n", name, check_count, check_failures), check_failures != 0)
#endif
