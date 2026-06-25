// RUN: %check_clang_tidy %s bugprone-unsafe-alloc-arithmetic %t

namespace std {
typedef decltype(sizeof(void *)) size_t;
void *malloc(size_t);
void *calloc(size_t, size_t);
void *realloc(void *, size_t);
} // namespace std

// ---------------------------------------------------------------------------
// std::malloc — should warn and fix to std::calloc
// ---------------------------------------------------------------------------

void std_malloc_simple(int n, int m) {
  void *p = std::malloc(n * m);
  // CHECK-MESSAGES: :[[@LINE-1]]:13: warning: integer multiplication in call to malloc() may overflow; use std::calloc() to perform a checked allocation [bugprone-unsafe-alloc-arithmetic]
  // CHECK-FIXES: void *p = std::calloc(n, m);
}

void std_malloc_sizeof(int n) {
  int *p = (int *)std::malloc(n * sizeof(int));
  // CHECK-MESSAGES: :[[@LINE-1]]:19: warning: integer multiplication in call to malloc() may overflow; use std::calloc() to perform a checked allocation [bugprone-unsafe-alloc-arithmetic]
  // CHECK-FIXES: int *p = (int *)std::calloc(n, sizeof(int));
}

// ---------------------------------------------------------------------------
// std::realloc — should warn only
// ---------------------------------------------------------------------------

void std_realloc_simple(int n, int m) {
  void *p = std::malloc(n * sizeof(int));
  // CHECK-MESSAGES: :[[@LINE-1]]:13: warning: integer multiplication in call to malloc() may overflow; use std::calloc() to perform a checked allocation [bugprone-unsafe-alloc-arithmetic]
  // CHECK-FIXES: void *p = std::calloc(n, sizeof(int));
  void *q = std::realloc(p, n * m);
  // CHECK-MESSAGES: :[[@LINE-1]]:13: warning: integer multiplication in size argument of realloc() may overflow; consider using a checked multiplication or 'reallocarray()' [bugprone-unsafe-alloc-arithmetic]
}

// ---------------------------------------------------------------------------
// Negative cases
// ---------------------------------------------------------------------------

void no_warn_constant() {
  void *p = std::malloc(4 * sizeof(int)); // sizeof(int)*4 is a constant
}

void no_warn_single_arg(int n) {
  void *p = std::malloc(n);
}
