// Assertions use the embedding runtime's diagnostic; no hosted output is needed.
// Deliberately no include guard: NDEBUG may change between inclusions.
#undef assert
#ifndef ZSTL_ASSERT_FAILURE
#include "sys/cstdlib.hpp"
#define ZSTL_ASSERT_FAILURE(expression, file, line) ::sys::abort()
#endif
#if defined(NDEBUG)
#define assert(expression) static_cast<void>(0)
#else
#define assert(expression) ((expression) ? static_cast<void>(0) : ZSTL_ASSERT_FAILURE(#expression, __FILE__, __LINE__))
#endif
