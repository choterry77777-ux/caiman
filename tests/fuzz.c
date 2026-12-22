/* Reads arbitrary bytes as source: the compiler and formatter must never crash, and formatting must be stable. */
#include "../src/caiman.h"
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t n) {
  static VM vm;
  if (n > 20000) return 0;
  vm_init(&vm);
  Scope names = {0};
  Unit *u = unit_new(&vm, "fuzz", (const char *)data, (int)n);
  Closure *c = compile(&vm, u, &names);
  free(names.v);
  free(vm.diag.message);
  memset(&vm.diag, 0, sizeof vm.diag);
  Buf a = {0}, b = {0};
  if (c) {
    if (!format_source(&vm, u, &a)) abort();
    Unit *w = unit_new(&vm, "fuzz", a.s ? a.s : "", (int)a.n);
    if (!format_source(&vm, w, &b)) abort();
    if (a.n != b.n || memcmp(a.s ? a.s : "", b.s ? b.s : "", a.n)) abort();
  }
  buf_free(&a); buf_free(&b);
  vm_free(&vm);
  return 0;
}
