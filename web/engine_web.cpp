// Exposes the plugin's engine to the browser draft page. Same TransitionEngine.h as the real plugin.
#include "../src/TransitionEngine.h"

#define EXPORT(name) extern "C" __attribute__ ((export_name (#name)))

static tfx::Engine* engine = nullptr;
static float left[1024], right[1024];

EXPORT (leftPtr)  float* leftPtr()  { return left; }
EXPORT (rightPtr) float* rightPtr() { return right; }
// Call prepare once, before anything else.
EXPORT (prepare)  void prepare (double sampleRate)                  { engine = new tfx::Engine; engine->prepare (sampleRate); }
EXPORT (set)      void set (double transition, int keepSub)         { engine->setTargets (transition, keepSub != 0); }
EXPORT (process)  void process (int frames)                         { engine->process (left, right, frames); }

// The few things the C++ library needs from its surroundings. Maths comes from the browser.
extern unsigned char __heap_base;
static unsigned long heapTop = 0;
void* operator new (unsigned long bytes)
{
    if (heapTop == 0) heapTop = (unsigned long) &__heap_base;
    const auto start = (heapTop + 15) & ~15ul;
    heapTop = start + bytes;
    const auto have = __builtin_wasm_memory_size (0) * 65536ul;
    if (heapTop > have) __builtin_wasm_memory_grow (0, (heapTop - have + 65535) / 65536);
    return (void*) start;
}
void operator delete (void*) noexcept {}
void operator delete (void*, unsigned long) noexcept {}
namespace std { void __throw_length_error (const char*) { __builtin_trap(); } void __throw_bad_alloc() { __builtin_trap(); }
                void __throw_bad_array_new_length() { __builtin_trap(); } }
extern "C" void* memset (void* d, int v, unsigned long n)  { auto* p = (unsigned char*) d; while (n--) *p++ = (unsigned char) v; return d; }
extern "C" void* memcpy (void* d, const void* s, unsigned long n) { auto* p = (unsigned char*) d; auto* q = (const unsigned char*) s; while (n--) *p++ = *q++; return d; }
extern "C" void* memmove (void* d, const void* s, unsigned long n)
{
    auto* p = (unsigned char*) d; auto* q = (const unsigned char*) s;
    if (p < q) while (n--) *p++ = *q++; else while (n--) p[n] = q[n];
    return d;
}
