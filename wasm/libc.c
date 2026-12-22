/* The few C library functions the interpreter needs, for WebAssembly without a system. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void *memcpy(void *to, const void *from, size_t n) { __builtin_memmove(to, from, n); return to; } /* becomes memory.copy */
void *memmove(void *to, const void *from, size_t n) { __builtin_memmove(to, from, n); return to; }
void *memset(void *to, int c, size_t n) { __builtin_memset(to, c, n); return to; }
int memcmp(const void *a, const void *b, size_t n) {
  const unsigned char *x = a, *y = b;
  for (; n; n--, x++, y++) if (*x != *y) return *x - *y;
  return 0;
}
void *memchr(const void *s, int c, size_t n) { for (const unsigned char *p = s; n; n--, p++) if (*p == (unsigned char)c) return (void *)p; return NULL; }
size_t strlen(const char *s) { const char *p = s; while (*p) p++; return (size_t)(p - s); }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return (unsigned char)*a - (unsigned char)*b; }
int strncmp(const char *a, const char *b, size_t n) { for (; n; n--, a++, b++) if (*a != *b || !*a) return (unsigned char)*a - (unsigned char)*b; return 0; }
char *strchr(const char *s, int c) { for (;; s++) { if (*s == (char)c) return (char *)s; if (!*s) return NULL; } }
char *strrchr(const char *s, int c) { const char *r = NULL; for (;; s++) { if (*s == (char)c) r = s; if (!*s) return (char *)r; } }
char *strstr(const char *s, const char *t) { size_t n = strlen(t); for (; *s; s++) if (!strncmp(s, t, n)) return (char *)s; return n ? NULL : (char *)s; }
char *strcpy(char *to, const char *from) { char *p = to; while ((*p++ = *from++)) { } return to; }

/* Blocks come in four sizes per power of two and go back to a list for their size when freed. */
typedef struct Block { uint32_t size, class; struct Block *next; } Block;
#define HEAD 8
static Block *lists[128];
extern unsigned char __heap_base;
static uint32_t top, end;

static uint32_t class_of(uint32_t n, uint32_t *size) {
  if (n <= 16) { *size = 16; return 0; }
  uint32_t p = 31 - (uint32_t)__builtin_clz(n - 1), step = 1u << (p - 2), k = (n - 1 - (1u << p)) / step;
  *size = (1u << p) + (k + 1) * step;
  return (p - 3) * 4 + k;
}
void *malloc(size_t n) {
  uint32_t size, c;
  if (n > 0x7000000) return NULL;
  c = class_of((uint32_t)((n + 7) & ~(size_t)7), &size);
  Block *b = lists[c];
  if (b) { lists[c] = b->next; return (char *)b + HEAD; }
  if (!top) { top = ((uint32_t)&__heap_base + 7) & ~7u; end = (uint32_t)__builtin_wasm_memory_size(0) << 16; }
  if (top + HEAD + size > end) {
    uint32_t pages = (top + HEAD + size - end + 65535) >> 16, more = pages < 16 ? 16 : pages;
    if (__builtin_wasm_memory_grow(0, more) == (size_t)-1) { more = pages; if (__builtin_wasm_memory_grow(0, more) == (size_t)-1) return NULL; }
    end += more << 16;
  }
  b = (Block *)top;
  top += HEAD + size;
  b->size = size;
  b->class = c;
  return (char *)b + HEAD;
}
void free(void *p) {
  if (!p) return;
  Block *b = (Block *)((char *)p - HEAD);
  b->next = lists[b->class];
  lists[b->class] = b;
}
void *realloc(void *p, size_t n) {
  if (!p) return malloc(n);
  Block *b = (Block *)((char *)p - HEAD);
  if (n <= b->size && n * 4 >= b->size) return p;
  void *q = malloc(n);
  if (!q) return NULL;
  memcpy(q, p, n < b->size ? n : b->size);
  free(p);
  return q;
}
