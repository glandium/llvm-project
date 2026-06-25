// RUN: %check_clang_tidy %s bugprone-unsafe-alloc-arithmetic %t

typedef __typeof(sizeof(int)) size_t;
void *malloc(size_t);
void *calloc(size_t, size_t);
void *realloc(void *, size_t);

// ---------------------------------------------------------------------------
// malloc cases — should warn and offer calloc fix-it
// ---------------------------------------------------------------------------

void malloc_simple(int n, int m) {
  char *p = (char *)malloc(n * m);
  // CHECK-MESSAGES: :[[@LINE-1]]:21: warning: integer multiplication in call to malloc() may overflow; use calloc() to perform a checked allocation [bugprone-unsafe-alloc-arithmetic]
  // CHECK-FIXES: char *p = (char *)calloc(n, m);
}

void malloc_sizeof(int n) {
  int *p = (int *)malloc(n * sizeof(int));
  // CHECK-MESSAGES: :[[@LINE-1]]:19: warning: integer multiplication in call to malloc() may overflow; use calloc() to perform a checked allocation [bugprone-unsafe-alloc-arithmetic]
  // CHECK-FIXES: int *p = (int *)calloc(n, sizeof(int));
}

void malloc_sizeof_reversed(int n) {
  int *p = (int *)malloc(sizeof(int) * n);
  // CHECK-MESSAGES: :[[@LINE-1]]:19: warning: integer multiplication in call to malloc() may overflow; use calloc() to perform a checked allocation [bugprone-unsafe-alloc-arithmetic]
  // CHECK-FIXES: int *p = (int *)calloc(sizeof(int), n);
}

void malloc_expressions(int n, int m) {
  // Expressions with sub-expressions — fix-it preserves them verbatim.
  char *p = (char *)malloc((n + 1) * m);
  // CHECK-MESSAGES: :[[@LINE-1]]:21: warning: integer multiplication in call to malloc() may overflow; use calloc() to perform a checked allocation [bugprone-unsafe-alloc-arithmetic]
  // CHECK-FIXES: char *p = (char *)calloc((n + 1), m);
}

// ---------------------------------------------------------------------------
// realloc cases — should warn, no fix-it
// ---------------------------------------------------------------------------

void realloc_simple(char *p, int n, int m) {
  p = (char *)realloc(p, n * m);
  // CHECK-MESSAGES: :[[@LINE-1]]:15: warning: integer multiplication in size argument of realloc() may overflow; consider using a checked multiplication or 'reallocarray()' [bugprone-unsafe-alloc-arithmetic]
}

void realloc_sizeof(int *p, int n) {
  p = (int *)realloc(p, n * sizeof(int));
  // CHECK-MESSAGES: :[[@LINE-1]]:14: warning: integer multiplication in size argument of realloc() may overflow; consider using a checked multiplication or 'reallocarray()' [bugprone-unsafe-alloc-arithmetic]
}

// ---------------------------------------------------------------------------
// malloc — chained multiplication: warn only, no fix-it
// ---------------------------------------------------------------------------

void malloc_chained(int a, int b, int c) {
  char *p = (char *)malloc(a * b * c);
  // CHECK-MESSAGES: :[[@LINE-1]]:21: warning: integer multiplication in call to malloc() may overflow; use calloc() to perform a checked allocation [bugprone-unsafe-alloc-arithmetic]
}

// ---------------------------------------------------------------------------
// Negative cases — no warning expected
// ---------------------------------------------------------------------------

void no_warn_constant(void) {
  // Constant expression: no overflow at runtime.
  char *p = (char *)malloc(4 * 8);
}

void no_warn_addition(int n, int m) {
  // Addition, not multiplication.
  char *p = (char *)malloc(n + m);
}

void no_warn_single_arg(int n) {
  // No multiplication.
  char *p = (char *)malloc(n);
}

void no_warn_sizeof_only(void) {
  // sizeof alone, no multiplication.
  int *p = (int *)malloc(sizeof(int));
}

void no_warn_calloc(int n, int m) {
  // Already using calloc.
  char *p = (char *)calloc(n, m);
}
