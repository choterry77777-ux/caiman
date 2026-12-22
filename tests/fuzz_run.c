/* Runs arbitrary programs with a host that has no files, network or processes. */
#include "../src/caiman.h"
#include <math.h>
#include <stdio.h>
#include <unistd.h>
extern int g_steps;
void host_write(int fd, const char *s, size_t n) { (void)fd; volatile char c = 0; for (size_t i = 0; i < n; i++) c = (char)(c ^ s[i]); }
void host_flush(void) { }
int host_digits(double v, char *out) { for (int p = fabs(v) < 2.3e-308 ? 0 : 14; p <= 16; p++) { snprintf(out, 40, "%.*e", p, v); if (strtod(out, NULL) == v) break; } return (int)strlen(out); }
double host_strtod(const char *s) { return strtod(s, NULL); }
double host_now(void) { return 1.7e9; }
double host_clock(void) { return 1; }
double host_math(int op, double a, double b) { return op == MF_POW ? pow(a, b) : op == MF_FMOD ? fmod(a, b) : op == MF_LOG ? log(a) : sin(a); }
uint64_t host_seed(void) { return 1; }
int host_ask(VM *vm, Str **out) { *out = str_c(vm, "12"); return 1; }
char *host_read_file(const char *p, int *len) { (void)p; (void)len; return NULL; }
bool host_serve(VM *vm, double port, const char *host, List *routes) {
  static const char *const targets[] = {"/", "/hello/Kai?x=1&y=%20", "/items/5"};
  (void)port; (void)host;
  for (int i = 0; i < 3; i++) {
    int status; Buf b = {0}; const char *type; Map *h;
    bool ok = handle_request(vm, routes, i ? "GET" : "POST", targets[i], NULL, "{}", 2, &status, &b, &type, &h);
    buf_free(&b);
    if (!ok) return false;
  }
  return true;
}
void host_library(VM *vm) { map_sets(vm, vm->builtins, "args", vm->args); }
void host_oom(void) { _exit(0); }
void host_date(double t, bool utc, int out[7]) { (void)t; (void)utc; for (int i = 0; i < 7; i++) out[i] = 1; }

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t n) {
  static VM vm;
  if (n > 8000 || !n) return 0;
  vm_init(&vm);
  vm.heapmax = 64 << 20;
  vm.stress = data[0] & 1;
  vm.collect = true;
  g_steps = vm.stress ? 3000 : 60000;
  Scope names = {0};
  Value out;
  Closure *c = compile(&vm, unit_new(&vm, "fuzz", (const char *)data, (int)n), &names);
  free(names.v);
  if (c) {
    Buf b = {0};
    int p, f;
    if (vm_run(&vm, c, &out) == RUN_OK) run_tests(&vm, &b, &p, &f);
    else if (!vm.exiting) report_error(&vm, &b, vm.err);
    buf_free(&b);
  }
  g_steps = 0;
  vm_free(&vm);
  return 0;
}
