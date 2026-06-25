.. title:: clang-tidy - bugprone-unsafe-alloc-arithmetic

bugprone-unsafe-alloc-arithmetic
=================================

Finds calls to ``malloc()`` or ``realloc()`` where the size argument is an
integer multiplication that may overflow.

When ``malloc(a * b)`` is used and the product ``a * b`` overflows
``size_t``, a much smaller buffer than intended is allocated. Subsequent
writes into that buffer then corrupt memory. ``calloc(a, b)`` avoids this by
performing a checked multiplication internally and returning ``NULL`` on
overflow.

For ``realloc(ptr, a * b)`` there is no direct standard replacement, but
the POSIX extension ``reallocarray(ptr, a, b)`` provides the same overflow
protection.

Example:

.. code-block:: c

  void *bad_alloc(size_t rows, size_t cols) {
    return malloc(rows * cols);  // overflows if rows * cols > SIZE_MAX
  }

Suggested fix for ``malloc``:

.. code-block:: c

  void *good_alloc(size_t rows, size_t cols) {
    return calloc(rows, cols);
  }

The check provides an automatic fix-it for simple ``malloc(a * b)`` calls.
It does not offer a fix-it for chained multiplications (e.g.
``malloc(a * b * c)``), macro-expanded arguments, or ``realloc()``, since
those cases require manual restructuring.

Constant-expression size arguments are not flagged, as they cannot overflow
at runtime.
