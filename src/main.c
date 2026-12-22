/* Caiman 3 - the `caiman` command. */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "caiman.h"
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef __APPLE__
#include <editline/readline.h>
#endif

static VM vm;

static void print(int fd, Buf *b) { if (b->s) host_write(fd, b->s, b->n); buf_free(b); }
static void message(int fd, Msg id, const char *a, const char *c) { Buf b = {0}; msg_format(&b, id, a, c, ""); buf_c(&b, '\n'); print(fd, &b); }
static int syntax_error(void) { Buf b = {0}; report_diag(&vm, &b); print(2, &b); return 2; }
static int run_error(void) {
  if (vm.exiting) return vm.exitcode;
  Buf b = {0};
  report_error(&vm, &b, vm.err);
  print(2, &b);
  return 1;
}
static Unit *load(const char *path) {
  int n;
  char *s = host_read_file(path, &n);
  if (!s) { message(2, M_NO_FILE, path, ""); return NULL; }
  Unit *u = unit_new(&vm, path, s, n);
  free(s);
  return u;
}
static Unit *from_stdin(const char *name) {
  Buf b = {0};
  char t[1 << 14];
  size_t n;
  while ((n = fread(t, 1, sizeof t, stdin)) > 0 && b.n <= MAX_SOURCE) buf_add(&b, t, n);
  Unit *u = unit_new(&vm, name, b.s ? b.s : "", (int)b.n);
  buf_free(&b);
  return u;
}

static int run_unit(Unit *u, int argc, char **argv) {
  Scope names = {0};
  Value out;
  for (int i = 0; i < argc; i++) if (utf8_valid(argv[i], (int)strlen(argv[i]), NULL)) list_add(&vm, AS_LIST(vm.args), OBJ(str_c(&vm, argv[i])));
  Closure *c = compile(&vm, u, &names);
  int code = !c ? syntax_error() : vm_run(&vm, c, &out) == RUN_OK ? 0 : run_error();
  free(names.v);
  return code;
}

/* ---- check ---- */
static void json_text(Buf *b, const char *s) { json_write(&vm, b, OBJ(str_c(&vm, s)), 0); }
static bool check_unit(Unit *u, bool json, Buf *all, bool *first) {
  Scope names = {0};
  bool ok = compile(&vm, u, &names) != NULL;
  free(names.v);
  if (ok) { if (!json) message(1, M_OK, u->name, ""); return true; }
  if (!json) { syntax_error(); return false; }
  int line, col, start;
  char t[24];
  unit_place(vm.diag.unit, vm.diag.pos, &line, &col);
  int len = unit_line(vm.diag.unit, line, &start), a = vm.diag.pos, e = a;
  const char *s = vm.diag.unit->text;
  while (e < start + len && (is_ident(s + e, 1) || (s[e] >= '0' && s[e] <= '9'))) e++;
  if (e == a) e++;
  /* editors count UTF-16 units, so give both forms */
  int u16 = 0, u16e = 0;
  for (int i = start; i < e && i < start + len;) { uint32_t cp; int k = utf8_decode(s + i, start + len - i, &cp); int w = cp > 0xFFFF ? 2 : 1; if (i < a) u16 += w; u16e += w; i += k > 0 ? k : 1; }
  if (u16e <= u16) u16e = u16 + 1;
  if (!*first) buf_c(all, ',');
  *first = false;
  buf_s(all, "{\"file\":"); json_text(all, vm.diag.unit->name);
  buf_s(all, ",\"line\":"); fmt_num(line, t); buf_s(all, t);
  buf_s(all, ",\"column\":"); fmt_num(col, t); buf_s(all, t);
  buf_s(all, ",\"start\":"); fmt_num(u16, t); buf_s(all, t);
  buf_s(all, ",\"end\":"); fmt_num(u16e, t); buf_s(all, t);
  buf_s(all, ",\"message\":"); json_text(all, vm.diag.message);
  buf_c(all, '}');
  return false;
}
static int cmd_check(int argc, char **argv) {
  bool json = false, ok = true, first = true;
  const char *as = NULL;
  Buf all = {0};
  int files = 0;
  vm.checkonly = true;
  for (int i = 0; i < argc; i++) {
    if (!strcmp(argv[i], "--json")) json = true;
    else if (!strcmp(argv[i], "--stdin")) as = i + 1 < argc ? argv[++i] : "input.cai";
  }
  if (json) buf_s(&all, "{\"problems\":[");
  if (as) { ok = check_unit(from_stdin(as), json, &all, &first); files++; }
  else for (int i = 0; i < argc; i++) {
    if (!strcmp(argv[i], "--json")) continue;
    Unit *u = load(argv[i]);
    files++;
    if (!u) ok = false; else if (!check_unit(u, json, &all, &first)) ok = false;
  }
  if (json) { buf_s(&all, "]}\n"); print(1, &all); }
  if (!files) { message(2, M_USAGE_CHECK, "", ""); return 2; }
  return ok ? 0 : 2;
}

/* ---- fmt ---- */
static int cmd_fmt(int argc, char **argv) {
  bool write_ = false, check = false, in = false;
  int code = 0, files = 0;
  for (int i = 0; i < argc; i++) { if (!strcmp(argv[i], "--write")) write_ = true; if (!strcmp(argv[i], "--check")) check = true; if (!strcmp(argv[i], "--stdin")) in = true; }
  for (int i = 0; i < argc || in; i++) {
    if (!in && !strncmp(argv[i], "--", 2)) continue;
    Unit *u = in ? from_stdin("stdin") : load(argv[i]);
    files++;
    if (!u) { code = 1; continue; }
    Buf b = {0};
    if (!format_source(&vm, u, &b)) { code = syntax_error(); free(vm.diag.message); memset(&vm.diag, 0, sizeof vm.diag); }
    else {
      bool same = b.n == (size_t)u->len && !memcmp(b.s ? b.s : "", u->text, b.n);
      if (check) { if (!same) { message(1, M_NEEDS_FORMAT, u->name, ""); code = 1; } }
      else if (!write_) host_write(1, b.s ? b.s : "", b.n);
      else if (!same) {
        FILE *f = fopen(u->name, "wb");
        bool ok = f && fwrite(b.s, 1, b.n, f) == b.n;
        if (f && fclose(f)) ok = false;
        if (!ok) { Buf m = {0}; msg_format(&m, E_WRITE, u->name, strerror(errno), ""); buf_c(&m, '\n'); print(2, &m); code = 1; }
      }
    }
    buf_free(&b);
    if (in) break;
  }
  if (!files) { message(2, M_USAGE_FMT, "", ""); return 2; }
  return code;
}

/* ---- test ---- */
typedef struct { char **v; int n; } Paths;
static void add_path(Paths *p, const char *s) { p->v = xrealloc(p->v, sizeof(char *) * (size_t)(p->n + 1)); p->v[p->n++] = strdup(s); }
static bool ends_with(const char *s, const char *e) { size_t a = strlen(s), b = strlen(e); return a >= b && !strcmp(s + a - b, e); }
static int by_text(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }
static void walk(Paths *p, const char *dir, int depth) {
  DIR *d = opendir(dir);
  if (!d) return;
  for (struct dirent *e; (e = readdir(d));) {
    if (e->d_name[0] == '.' || !strcmp(e->d_name, "node_modules")) continue;
    Buf b = {0};
    struct stat st;
    if (strcmp(dir, ".")) { buf_s(&b, dir); if (!ends_with(dir, "/")) buf_c(&b, '/'); }
    buf_s(&b, e->d_name);
    if (!lstat(b.s, &st)) {
      if (S_ISDIR(st.st_mode) && depth < 20) walk(p, b.s, depth + 1);
      else if (S_ISREG(st.st_mode) && (ends_with(e->d_name, "_test.cai") || (!strncmp(e->d_name, "test_", 5) && ends_with(e->d_name, ".cai")))) add_path(p, b.s);
    }
    buf_free(&b);
  }
  closedir(d);
}
static int cmd_test(int argc, char **argv) {
  Paths p = {0};
  struct stat st;
  int passed = 0, failed = 0, code = 0;
  if (!argc) walk(&p, ".", 0);
  for (int i = 0; i < argc; i++) { if (!stat(argv[i], &st) && S_ISDIR(st.st_mode)) walk(&p, argv[i], 0); else add_path(&p, argv[i]); }
  if (p.n) qsort(p.v, (size_t)p.n, sizeof(char *), by_text);
  for (int i = 0; i < p.n; i++) {
    if (i) { vm_free(&vm); vm_init(&vm); }
    vm.testing = vm.collect = true;
    Unit *u = load(p.v[i]);
    if (!u) { code = 1; continue; }
    if (p.n > 1) { Buf h = {0}; buf_s(&h, p.v[i]); buf_c(&h, '\n'); print(1, &h); }
    Scope names = {0};
    Value out;
    Closure *c = compile(&vm, u, &names);
    free(names.v);
    if (!c) { syntax_error(); code = 1; continue; }
    if (vm_run(&vm, c, &out) != RUN_OK) { if (run_error()) code = 1; continue; }
    int a, b;
    Buf t = {0};
    if (!run_tests(&vm, &t, &a, &b)) code = 1;
    print(1, &t);
    passed += a; failed += b;
  }
  if (passed + failed && p.n > 1) { char a[24], b[24]; fmt_num(passed, a); fmt_num(failed, b); message(1, M_TEST_SUMMARY, a, b); }
  if (!(passed + failed) && !code) { message(2, M_NO_TESTS, "", ""); code = 1; }
  for (int i = 0; i < p.n; i++) free(p.v[i]);
  free(p.v);
  return code;
}

/* ---- interactive use ---- */
static char *read_line(const char *prompt) {
#ifdef __APPLE__
  if (isatty(0)) { char *s = readline(prompt); if (s && *s) add_history(s); return s; }
#endif
  char *line = NULL;
  size_t cap = 0;
  host_write(1, prompt, strlen(prompt));
  host_flush();
  ssize_t n = getline(&line, &cap, stdin);
  if (n < 0) { free(line); return NULL; }
  if (n && line[n - 1] == '\n') line[n - 1] = 0;
  return line;
}
static int repl(void) {
  Scope names = {0};
  Buf code = {0};
  vm.repl = true;
  Buf b = {0};
  buf_s(&b, "Caiman " CAIMAN_VERSION " - ");
  buf_s(&b, msg_text(M_REPL));
  buf_c(&b, '\n');
  print(1, &b);
  host_flush();
  for (char *line; (line = read_line(code.n ? "... " : "> "));) {
    bool blank = !*line && code.n;
    buf_s(&code, line);
    buf_c(&code, '\n');
    free(line);
    Unit *u = unit_new(&vm, "repl", code.s, (int)code.n);
    Closure *c = compile(&vm, u, &names);
    if (!c && vm.diag.incomplete && !blank) continue;
    buf_free(&code);
    Value out;
    if (!c) syntax_error();
    else if (vm_run(&vm, c, &out) != RUN_OK) { int r = run_error(); if (vm.exiting) { free(names.v); return r; } vm.err = V_NULL; }
    host_flush();
  }
  host_write(1, "\n", 1);
  buf_free(&code);
  free(names.v);
  return 0;
}

static void pick_language(void) {
  static const char *const vars[] = {"CAIMAN_LANG", "LC_ALL", "LC_MESSAGES", "LANG"};
  for (size_t i = 0; i < sizeof vars / sizeof *vars; i++) {
    const char *v = getenv(vars[i]);
    if (!v || !*v) continue;
    int l = lang_from(v);
    g_lang = l < 0 ? L_EN : l;
    return;
  }
}

int main(int argc, char **argv) {
  pick_language();
  int i = 1, code;
  if (argc > 2 && !strcmp(argv[1], "--lang")) { int l = lang_from(argv[2]); if (l >= 0) g_lang = l; i = 3; }
  const char *a = i < argc ? argv[i] : NULL;
  if (a && (!strcmp(a, "--version") || !strcmp(a, "-v"))) { puts("Caiman " CAIMAN_VERSION); return 0; }
  if (a && (!strcmp(a, "--help") || !strcmp(a, "-h") || !strcmp(a, "help"))) { puts(msg_text(M_HELP)); return 0; }
  vm_init(&vm);
  if (getenv("CAIMAN_GC_STRESS")) vm.stress = true;
  if (!a) code = isatty(0) ? repl() : run_unit(from_stdin("stdin"), 0, NULL);
  else if (!strcmp(a, "check")) code = cmd_check(argc - i - 1, argv + i + 1);
  else if (!strcmp(a, "fmt")) code = cmd_fmt(argc - i - 1, argv + i + 1);
  else if (!strcmp(a, "test")) code = cmd_test(argc - i - 1, argv + i + 1);
  else if (!strcmp(a, "repl") || !strcmp(a, "-i")) code = repl();
  else if (!strcmp(a, "-")) code = run_unit(from_stdin("stdin"), argc - i - 1, argv + i + 1);
  else if (!strcmp(a, "-e") && i + 1 < argc) code = run_unit(unit_new(&vm, "-e", argv[i + 1], (int)strlen(argv[i + 1])), argc - i - 2, argv + i + 2);
  else if (a[0] == '-') { fputs(msg_text(M_HELP), stderr); fputc('\n', stderr); code = 2; }
  else {
    if (!strcmp(a, "run") && i + 1 < argc) a = argv[++i];
    Unit *u = load(a);
    code = u ? run_unit(u, argc - i - 1, argv + i + 1) : 2;
  }
  host_flush();
#ifdef CAIMAN_CLEANUP
  vm_free(&vm);
#endif
  return code;
}
