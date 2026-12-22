/* Caiman 3 in WebAssembly: runs one program, checks or formats one file. JavaScript supplies the few things below. */
#include "../src/caiman.h"

#define IMPORT(name) __attribute__((import_module("host"), import_name(#name)))
#define EXPORT(name) __attribute__((export_name(#name)))
IMPORT(write) void js_write(int fd, const char *s, int n);
IMPORT(digits) int js_digits(double v, char *out);
IMPORT(parse) double js_parse(const char *s, int n);
IMPORT(now) double js_now(void);
IMPORT(clock) double js_clock(void);
IMPORT(math) double js_math(int op, double a, double b);
IMPORT(seed) double js_seed(void);
IMPORT(date) void js_date(double t, int utc, int *out);
IMPORT(fatal) void js_fatal(const char *s, int n);

void host_write(int fd, const char *s, size_t n) { js_write(fd, s, (int)n); }
void host_flush(void) { }
int host_digits(double v, char *out) { int n = js_digits(v, out); out[n] = 0; return n; }
double host_strtod(const char *s) { return js_parse(s, (int)strlen(s)); }
double host_now(void) { return js_now(); }
double host_clock(void) { return js_clock(); }
double host_math(int op, double a, double b) { return js_math(op, a, b); }
uint64_t host_seed(void) { return (uint64_t)(js_seed() * 9007199254740992.0); }
void host_date(double t, bool utc, int out[7]) { js_date(t, utc, out); }
void host_oom(void) { const char *t = msg_text(E_MEMORY); js_fatal(t, (int)strlen(t)); __builtin_trap(); }
char *host_read_file(const char *path, int *len) { (void)path; (void)len; return NULL; }
int host_ask(VM *vm, Str **out) {
  if (!vm->answer) return -1;
  *out = vm->answer;
  vm->answer = NULL;
  return 1;
}

static VM vm;
static Buf result;
static char *req[3]; /* method, target, body of the sample request */

static bool away(VM *m, int argc, Value *argv, Value *out) { (void)argc; (void)out; return fail(m, "io", E_BROWSER, ((Native *)AS_OBJ(argv[-1]))->name, "", ""); }
void host_library(VM *m) {
  static const char *const names[] = {"file.read", "file.write", "file.append", "file.exists", "file.isfolder", "file.size", "file.remove", "file.folder", "file.list",
    "http.get", "http.post", "http.request", "system.run", "time.sleep"};
  for (size_t i = 0; i < sizeof names / sizeof *names; i++) {
    const char *dot = strchr(names[i], '.');
    Str *mod = str_intern(m, names[i], (int)(dot - names[i]));
    Value v = map_get(m->builtins, OBJ(mod));
    if (v == V_UNDEF) {
      Module *x = (Module *)obj_new(m, sizeof(Module), O_MODULE);
      x->name = mod;
      x->values = map_new(m);
      map_set(m, m->builtins, OBJ(mod), v = OBJ(x));
    }
    map_sets(m, ((Module *)AS_OBJ(v))->values, dot + 1, OBJ(native_new(m, names[i], away, 0, -1)));
  }
  map_sets(m, m->builtins, "env", OBJ(native_new(m, "env", away, 0, -1)));
  map_sets(m, m->builtins, "readall", OBJ(native_new(m, "readall", away, 0, -1)));
  map_sets(m, m->builtins, "args", m->args);
}

/* A browser cannot listen on a port, so `serve` answers the request typed next to the editor and ends. */
bool host_serve(VM *m, double port, const char *host, List *routes) {
  (void)port; (void)host;
  int status;
  Buf body = {0}, out = {0};
  const char *type, *data = req[2] ? req[2] : "";
  Map *headers = map_new(m), *more;
  char n[16];
  if (*data == '{' || *data == '[') map_sets(m, headers, "content-type", OBJ(str_c(m, "application/json")));
  if (!handle_request(m, routes, req[0] ? req[0] : "GET", req[1] && *req[1] ? req[1] : "/", headers, data, (int)strlen(data), &status, &body, &type, &more)) return false;
  fmt_num(status, n);
  buf_s(&out, "HTTP "); buf_s(&out, n); buf_c(&out, '\n');
  if (body.n) { buf_add(&out, body.s, body.n); buf_c(&out, '\n'); }
  js_write(1, out.s, (int)out.n);
  buf_free(&out); buf_free(&body);
  m->exiting = true;
  return false;
}

EXPORT(alloc) char *caiman_alloc(int n) { return xmalloc((size_t)n + 1); }
EXPORT(result) const char *caiman_result(void) { return result.s ? result.s : ""; }
EXPORT(size) int caiman_size(void) { return (int)result.n; }
EXPORT(exitcode) int caiman_exitcode(void) { return vm.exitcode; }
EXPORT(request) void caiman_request(int i, char *s, int n) { s[n] = 0; free(req[i]); req[i] = s; }

enum { DONE, FAILED, WAITING };
static int finish(int how) {
  Value v = V_NULL;
  result.n = 0;
  if (how == RUN_SUSPEND) return WAITING;
  if (how == RUN_ERROR && !vm.exiting) { report_error(&vm, &result, vm.err); return FAILED; }
  if (!vm.exiting && AS_LIST(vm.tests)->n) {
    int a, b;
    Buf t = {0};
    if (!run_tests(&vm, &t, &a, &b)) vm.exitcode = 1;
    js_write(1, t.s, (int)t.n);
    buf_free(&t);
  }
  (void)v;
  return DONE;
}
static Unit *begin(char *s, int n, int lang) {
  g_lang = lang >= 0 && lang < L_COUNT ? lang : L_EN;
  if (vm.stack) vm_free(&vm);
  vm_init(&vm);
  vm.nowait = true;
  result.n = 0;
  Unit *u = unit_new(&vm, "main.cai", s, n);
  free(s);
  return u;
}
EXPORT(run) int caiman_run(char *s, int n, int lang) {
  static Scope names;
  Value out;
  Unit *u = begin(s, n, lang);
  names.n = 0;
  vm.collect = true;
  Closure *c = compile(&vm, u, &names);
  if (!c) { report_diag(&vm, &result); return FAILED; }
  return finish(vm_run(&vm, c, &out));
}
EXPORT(answer) int caiman_answer(char *s, int n) {
  Value out;
  vm.answer = str_new(&vm, s, n);
  free(s);
  return finish(vm_resume(&vm, &out));
}
/* 0 when the program is fine, otherwise 1 and the result is "start end\nmessage" in bytes. */
EXPORT(check) int caiman_check(char *s, int n, int lang) {
  static Scope names;
  Unit *u = begin(s, n, lang);
  names.n = 0;
  if (compile(&vm, u, &names)) return 0;
  char t[24];
  int a = vm.diag.pos, e = a;
  while (e < u->len && is_ident(u->text + e, 1)) e++;
  fmt_num(a, t); buf_s(&result, t); buf_c(&result, ' ');
  fmt_num(e > a ? e : a + 1, t); buf_s(&result, t); buf_c(&result, '\n');
  buf_s(&result, vm.diag.message);
  return 1;
}
EXPORT(format) int caiman_format(char *s, int n) { Unit *u = begin(s, n, 0); return !format_source(&vm, u, &result); }
