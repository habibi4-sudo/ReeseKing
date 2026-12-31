// Counts what the audio thread must never do: ask for or give back memory. (glibc only; switched off under the sanitizers, which bring their own.)
#include <cstddef>
#include <atomic>
thread_local bool rtWatch = false; std::atomic<int> rtAlloc { 0 }, rtFree { 0 };
#if defined (__has_feature)
 #if __has_feature (address_sanitizer) || __has_feature (thread_sanitizer)
  #define KING_SANITIZED 1
 #endif
#endif
#if defined (__SANITIZE_ADDRESS__) || defined (__SANITIZE_THREAD__)
 #define KING_SANITIZED 1
#endif
#if defined (__GLIBC__) && ! defined (KING_SANITIZED)
bool rtCanCount = true;
extern "C" { void* __libc_malloc (size_t); void* __libc_calloc (size_t, size_t); void* __libc_realloc (void*, size_t); void __libc_free (void*); void* __libc_memalign (size_t, size_t);
void* malloc (size_t n) { if (rtWatch) ++rtAlloc; return __libc_malloc (n); }
void* calloc (size_t a, size_t b) { if (rtWatch) ++rtAlloc; return __libc_calloc (a, b); }
void* realloc (void* p, size_t n) { if (rtWatch) ++rtAlloc; return __libc_realloc (p, n); }
void free (void* p) { if (rtWatch && p != nullptr) ++rtFree; __libc_free (p); }
void* aligned_alloc (size_t a, size_t n) { if (rtWatch) ++rtAlloc; return __libc_memalign (a, n); }
int posix_memalign (void** p, size_t a, size_t n) { if (rtWatch) ++rtAlloc; *p = __libc_memalign (a, n); return *p == nullptr ? 12 : 0; } }
#else
bool rtCanCount = false;
#endif
