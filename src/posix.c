/* Caiman 3 - files, processes, terminal and HTTP on macOS and Linux. */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#define _DARWIN_C_SOURCE
#include "caiman.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <netdb.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <sys/random.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define RET(v) do { *out = (v); return true; } while (0)
#define FN(name) static bool h_##name(VM *vm, int argc, Value *argv, Value *out)

/* ---- output and input ---- */
static char outbuf[1 << 16];
static size_t outn;
static int out_tty = -1;

static void put_all(int fd, const char *s, size_t n) {
  while (n) {
    ssize_t w = write(fd, s, n);
    if (w < 0) {
      if (errno == EINTR) continue;
      if (errno == EAGAIN) { struct pollfd p = {fd, POLLOUT, 0}; poll(&p, 1, 1000); continue; }
      return;
    }
    s += w;
    n -= (size_t)w;
  }
}
void host_flush(void) { put_all(1, outbuf, outn); outn = 0; }
void host_write(int fd, const char *s, size_t n) {
  if (fd != 1) { host_flush(); put_all(fd, s, n); return; }
  if (out_tty < 0) out_tty = isatty(1);
  if (outn + n > sizeof outbuf) host_flush();
  if (n > sizeof outbuf) { put_all(1, s, n); return; }
  memcpy(outbuf + outn, s, n);
  outn += n;
  if (out_tty && memchr(s, '\n', n)) host_flush();
}
int host_ask(VM *vm, Str **out) {
  char *line = NULL;
  size_t cap = 0;
  host_flush();
  ssize_t n = getline(&line, &cap, stdin);
  if (n < 0) { free(line); return 0; }
  while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) n--;
  *out = utf8_valid(line, (int)n, NULL) ? str_new(vm, line, (int)n) : str_c(vm, "");
  free(line);
  return 1;
}
void host_oom(void) {
  const char *t = msg_text(E_MEMORY);
  host_flush();
  put_all(2, t, strlen(t));
  put_all(2, "\n", 1);
  _exit(1);
}

/* ---- numbers, time ---- */
int host_digits(double v, char *out) {
  int from = fabs(v) < 2.2250738585072014e-308 ? 0 : 14;
  for (int p = from; p <= 16; p++) {
    snprintf(out, 40, "%.*e", p, v);
    if (strtod(out, NULL) == v) break;
  }
  return (int)strlen(out);
}
double host_strtod(const char *s) { return strtod(s, NULL); }
double host_now(void) { struct timeval t; gettimeofday(&t, NULL); return (double)t.tv_sec + (double)t.tv_usec / 1e6; }
double host_clock(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + (double)t.tv_nsec / 1e9; }
double host_math(int op, double a, double b) {
  switch (op) {
    case MF_SIN: return sin(a); case MF_COS: return cos(a); case MF_TAN: return tan(a);
    case MF_ASIN: return asin(a); case MF_ACOS: return acos(a); case MF_ATAN: return atan(a); case MF_ATAN2: return atan2(a, b);
    case MF_LOG: return log(a); case MF_LOG2: return log2(a); case MF_LOG10: return log10(a);
    case MF_EXP: return exp(a); case MF_POW: return pow(a, b); default: return fmod(a, b);
  }
}
uint64_t host_seed(void) { uint64_t v = 0; if (getentropy(&v, sizeof v)) v = (uint64_t)(host_now() * 1e6); return v; }
void host_date(double t, bool utc, int out[7]) {
  time_t s = (time_t)floor(t);
  struct tm m;
  if (utc) gmtime_r(&s, &m); else localtime_r(&s, &m);
  out[0] = m.tm_year + 1900; out[1] = m.tm_mon + 1; out[2] = m.tm_mday;
  out[3] = m.tm_hour; out[4] = m.tm_min; out[5] = m.tm_sec; out[6] = m.tm_wday ? m.tm_wday : 7;
}

/* ---- files ---- */
static char *slurp(int fd, size_t max, size_t *len) {
  Buf b = {0};
  char t[1 << 16];
  ssize_t n;
  buf_add(&b, "", 0);
  while ((n = read(fd, t, sizeof t)) != 0) {
    if (n < 0) { if (errno == EINTR) continue; buf_free(&b); return NULL; }
    if (b.n + (size_t)n > max) { buf_free(&b); errno = EFBIG; return NULL; }
    buf_add(&b, t, (size_t)n);
  }
  *len = b.n;
  return b.s;
}
static char *read_path(const char *path, size_t max, size_t *len) {
  int fd = open(path, O_RDONLY | O_CLOEXEC);
  if (fd < 0) return NULL;
  char *s = slurp(fd, max, len);
  int e = errno;
  close(fd);
  errno = e;
  return s;
}
char *host_read_file(const char *path, int *len) {
  size_t n;
  char *s = read_path(path, MAX_SOURCE + 1, &n);
  if (s) *len = (int)n;
  return s;
}
static bool want(VM *vm, const char *name, Value v, int type, const char *need) {
  bool ok = type < 0 ? IS_NUM(v) : IS_T(v, (ObjType)type);
  return ok ? true : fail(vm, "type", E_ARG, name, need, type_name(v));
}
/* A file name with a zero byte would silently name another file. */
static bool path_of(VM *vm, const char *name, Value v, const char **path) {
  if (!want(vm, name, v, O_STR, "text")) return false;
  *path = AS_STR(v)->s;
  return strlen(*path) == (size_t)AS_STR(v)->len ? true : fail(vm, "file", E_READ, *path, "", "");
}
static bool file_error(VM *vm, const char *path) { return fail(vm, "file", E_WRITE, path, strerror(errno), ""); }

FN(read) {
  const char *p; size_t n; (void)argc;
  if (!path_of(vm, "file.read", argv[0], &p)) return false;
  char *s = read_path(p, TEXT_MAX, &n);
  if (!s) return fail(vm, "file", E_READ, p, "", "");
  if (!utf8_valid(s, (int)n, NULL)) { free(s); return fail(vm, "file", E_NOT_TEXT, p, "", ""); }
  *out = OBJ(str_new(vm, s, (int)n));
  free(s);
  return true;
}
static bool save(VM *vm, const char *name, Value *argv, int flags, Value *out) {
  const char *p;
  Buf b = {0};
  if (!path_of(vm, name, argv[0], &p)) return false;
  if (!show(vm, &b, argv[1], false)) { buf_free(&b); return false; }
  int fd = open(p, O_WRONLY | O_CREAT | O_CLOEXEC | flags, 0666);
  bool ok = fd >= 0;
  for (size_t at = 0; ok && at < b.n;) {
    ssize_t w = write(fd, b.s + at, b.n - at);
    if (w < 0 && errno != EINTR) ok = false;
    if (w > 0) at += (size_t)w;
  }
  int e = errno;
  if (fd >= 0 && close(fd) && ok) { ok = false; e = errno; }
  buf_free(&b);
  errno = e;
  if (!ok) return file_error(vm, p);
  RET(V_NULL);
}
FN(write) { (void)argc; return save(vm, "file.write", argv, O_TRUNC, out); }
FN(append) { (void)argc; return save(vm, "file.append", argv, O_APPEND, out); }
FN(exists) { const char *p; struct stat s; (void)argc; if (!path_of(vm, "file.exists", argv[0], &p)) return false; RET(BOOL(!stat(p, &s))); }
FN(isfolder) { const char *p; struct stat s; (void)argc; if (!path_of(vm, "file.isfolder", argv[0], &p)) return false; RET(BOOL(!stat(p, &s) && S_ISDIR(s.st_mode))); }
FN(size) { const char *p; struct stat s; (void)argc; if (!path_of(vm, "file.size", argv[0], &p)) return false; if (stat(p, &s)) return fail(vm, "file", E_READ, p, "", ""); RET(num((double)s.st_size)); }
FN(remove) { const char *p; (void)argc; if (!path_of(vm, "file.remove", argv[0], &p)) return false; if (remove(p)) return file_error(vm, p); RET(V_NULL); }
FN(folder) {
  const char *p; (void)argc;
  if (!path_of(vm, "file.folder", argv[0], &p)) return false;
  char *t = strdup(p);
  bool ok = true;
  for (char *s = t + (*t == '/'); ok; s++) {
    if (*s && *s != '/') continue;
    char c = *s;
    *s = 0;
    struct stat st;
    if (*t && mkdir(t, 0777) && !(errno == EEXIST && !stat(t, &st) && S_ISDIR(st.st_mode))) ok = false;
    *s = c;
    if (!c) break;
  }
  int e = errno;
  free(t);
  errno = e;
  if (!ok) return file_error(vm, p);
  RET(V_NULL);
}
static int by_name(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }
static char **names_in(const char *path, int *count) {
  DIR *d = opendir(path);
  if (!d) return NULL;
  char **v = xmalloc(sizeof(char *));
  int n = 0;
  for (struct dirent *e; (e = readdir(d));) {
    if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || !utf8_valid(e->d_name, (int)strlen(e->d_name), NULL)) continue;
    v = xrealloc(v, sizeof(char *) * (size_t)(n + 1));
    v[n++] = strdup(e->d_name);
  }
  closedir(d);
  qsort(v, (size_t)n, sizeof(char *), by_name);
  *count = n;
  return v;
}
FN(names) {
  const char *p = "."; int n;
  if (argc && !path_of(vm, "file.list", argv[0], &p)) return false;
  char **v = names_in(p, &n);
  if (!v) return fail(vm, "file", E_READ, p, "", "");
  List *l = list_new(vm, n);
  for (int i = 0; i < n; i++) { list_add(vm, l, OBJ(str_c(vm, v[i]))); free(v[i]); }
  free(v);
  RET(OBJ(l));
}

/* ---- running programs ---- */
static void close_pair(int p[2]) { for (int i = 0; i < 2; i++) if (p[i] >= 0) { close(p[i]); p[i] = -1; } }

/* Runs argv, feeds `input`, collects stdout, stderr and fd 3; `extra` is readable on fd 4. */
static bool process(char **argv, const char *input, size_t ninput, const char *extra, Buf got[3], int *code) {
  int in[2] = {-1, -1}, o[3][2] = {{-1, -1}, {-1, -1}, {-1, -1}}, fail_[2] = {-1, -1}, ex[2] = {-1, -1};
  bool ok = !pipe(in) && !pipe(o[0]) && !pipe(o[1]) && !pipe(o[2]) && !pipe(fail_) && !pipe(ex);
  int *all[] = {in, o[0], o[1], o[2], fail_, ex};
  for (int i = 0; i < 6 && ok; i++) for (int j = 0; j < 2; j++) { /* keep clear of 0-9 so dup2 below cannot overwrite one */
    int fd = fcntl(all[i][j], F_DUPFD_CLOEXEC, 10);
    if (fd < 0) { ok = false; break; }
    close(all[i][j]);
    all[i][j] = fd;
  }
  if (ok && extra) { ssize_t w = write(ex[1], extra, strlen(extra)); ok = w == (ssize_t)strlen(extra); }
  host_flush();
  pid_t pid = ok ? fork() : -1;
  if (pid == 0) {
    signal(SIGPIPE, SIG_DFL);
    dup2(in[0], 0); dup2(o[0][1], 1); dup2(o[1][1], 2);
    if (extra) { dup2(o[2][1], 3); dup2(ex[0], 4); }
    execvp(argv[0], argv);
    int e = errno;
    ssize_t w = write(fail_[1], &e, sizeof e);
    _exit(w ? 127 : 126);
  }
  if (pid < 0) { int e = errno; for (int i = 0; i < 6; i++) close_pair(all[i]); errno = e; return false; }
  close(in[0]); in[0] = -1;
  close(fail_[1]); fail_[1] = -1;
  close_pair(ex);
  for (int i = 0; i < 3; i++) { close(o[i][1]); o[i][1] = -1; }
  int e = 0;
  bool started = read(fail_[0], &e, sizeof e) != sizeof e;
  close_pair(fail_);
  void (*old)(int) = signal(SIGPIPE, SIG_IGN);
  fcntl(in[1], F_SETFL, O_NONBLOCK);
  size_t sent = 0;
  if (!ninput) { close(in[1]); in[1] = -1; }
  for (;;) {
    struct pollfd p[4] = {{o[0][0], POLLIN, 0}, {o[1][0], POLLIN, 0}, {o[2][0], POLLIN, 0}, {in[1], POLLOUT, 0}};
    if (o[0][0] < 0 && o[1][0] < 0 && o[2][0] < 0) break;
    if (poll(p, 4, -1) < 0 && errno != EINTR) break;
    for (int i = 0; i < 3; i++) if (o[i][0] >= 0 && p[i].revents) {
      char t[1 << 14];
      ssize_t n = read(o[i][0], t, sizeof t);
      if (n > 0 && got[i].n + (size_t)n <= TEXT_MAX) buf_add(&got[i], t, (size_t)n);
      else if (n >= 0 || errno != EINTR) { close(o[i][0]); o[i][0] = -1; }
    }
    if (in[1] >= 0 && p[3].revents) {
      ssize_t n = write(in[1], input + sent, ninput - sent);
      if (n > 0) sent += (size_t)n;
      if (sent == ninput || (n < 0 && errno != EAGAIN && errno != EINTR)) { close(in[1]); in[1] = -1; }
    }
  }
  for (int i = 0; i < 3; i++) close_pair(o[i]);
  close_pair(in);
  signal(SIGPIPE, old);
  int st = 0;
  while (waitpid(pid, &st, 0) < 0 && errno == EINTR) { }
  *code = WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st);
  errno = e;
  return started;
}
static Value text_or_empty(VM *vm, Buf *b) {
  if (!b->s || !utf8_valid(b->s, (int)b->n, NULL)) { buf_free(b); return OBJ(str_c(vm, "")); }
  return OBJ(buf_str(vm, b));
}
FN(run) {
  if (!IS_LIST(argv[0]) || !AS_LIST(argv[0])->n) return fail(vm, "type", E_COMMAND, "", "", "");
  if (argc > 1 && !want(vm, "system.run", argv[1], O_STR, "text")) return false;
  List *l = AS_LIST(argv[0]);
  char **a = xmalloc(sizeof(char *) * (size_t)(l->n + 1));
  for (int i = 0; i < l->n; i++) {
    if (!IS_STR(l->v[i]) || strlen(AS_STR(l->v[i])->s) != (size_t)AS_STR(l->v[i])->len) { free(a); return fail(vm, "type", E_COMMAND, "", "", ""); }
    a[i] = AS_STR(l->v[i])->s;
  }
  a[l->n] = NULL;
  Buf got[3] = {{0}, {0}, {0}};
  int code = 0;
  bool ok = process(a, argc > 1 ? AS_STR(argv[1])->s : "", argc > 1 ? (size_t)AS_STR(argv[1])->len : 0, NULL, got, &code);
  if (!ok) fail(vm, "system", E_RUN, a[0], strerror(errno), "");
  else {
    Map *m = map_new(vm);
    map_sets(vm, m, "code", num(code));
    map_sets(vm, m, "out", text_or_empty(vm, &got[0]));
    map_sets(vm, m, "err", text_or_empty(vm, &got[1]));
    *out = OBJ(m);
  }
  free(a);
  for (int i = 0; i < 3; i++) buf_free(&got[i]);
  return ok;
}

/* ---- HTTP requests, made by the system's curl ---- */
static bool token(const char *s, int n) {
  if (!n) return false;
  for (int i = 0; i < n; i++) if ((unsigned char)s[i] <= ' ' || (unsigned char)s[i] > 126 || strchr("()<>@,;:\\\"/[]?={}", s[i])) return false;
  return true;
}
static bool clean(const char *s, int n) { for (int i = 0; i < n; i++) if (((unsigned char)s[i] < ' ' && s[i] != '\t') || s[i] == 127) return false; return true; }
static bool header_line(VM *vm, Buf *b, Value k, Value v) {
  Buf t = {0};
  bool ok = IS_STR(k) && show(vm, &t, v, false) && token(AS_STR(k)->s, AS_STR(k)->len) && clean(t.s ? t.s : "", (int)t.n);
  if (ok) { buf_s(b, AS_STR(k)->s); buf_s(b, ": "); if (t.s) buf_s(b, t.s); buf_s(b, "\r\n"); }
  buf_free(&t);
  return ok ? true : IS_NULL(vm->err) ? fail(vm, "http", E_HEADER, "", "", "") : false;
}
static bool same_name(const char *a, const char *b) { return !strcasecmp(a, b); }

static bool request(VM *vm, const char *method, Value url, Value body, Value options, Value *out) {
  if (!want(vm, "http", url, O_STR, "text")) return false;
  if (!IS_NULL(options) && !want(vm, "http", options, O_MAP, "map")) return false;
  Str *u = AS_STR(url);
  if ((strncmp(u->s, "http://", 7) && strncmp(u->s, "https://", 8)) || !clean(u->s, u->len) || strchr(u->s, ' ')) return fail(vm, "http", E_URL, "", "", "");
  if (!token(method, (int)strlen(method))) return fail(vm, "http", E_HEADER, "", "", "");
  Value headers = V_NULL, limit = num(30);
  if (IS_MAP(options)) {
    Value v = map_gets(vm, AS_MAP(options), "headers");
    if (v != V_UNDEF && !IS_NULL(v)) { if (!want(vm, "headers", v, O_MAP, "map")) return false; headers = v; }
    v = map_gets(vm, AS_MAP(options), "timeout");
    if (v != V_UNDEF) { if (!want(vm, "timeout", v, -1, "number")) return false; limit = v; }
    v = map_gets(vm, AS_MAP(options), "body");
    if (v != V_UNDEF) body = v;
  }
  Buf h = {0}, data = {0}, got[3] = {{0}, {0}, {0}};
  bool typed = false, ok = true;
  vm->err = V_NULL;
  if (IS_MAP(headers)) for (int i = 0; i < AS_MAP(headers)->used && ok; i++) {
    Entry *e = &AS_MAP(headers)->e[i];
    if (e->key == V_UNDEF) continue;
    ok = header_line(vm, &h, e->key, e->val);
    if (ok && same_name(AS_STR(e->key)->s, "content-type")) typed = true;
  }
  if (ok && IS_STR(body)) buf_add(&data, AS_STR(body)->s, (size_t)AS_STR(body)->len);
  else if (ok && !IS_NULL(body)) { ok = json_write(vm, &data, body, 0); if (!typed) buf_s(&h, "Content-Type: application/json\r\n"); typed = true; }
  if (ok && !IS_NULL(body) && !typed) buf_s(&h, "Content-Type: text/plain; charset=utf-8\r\n");
  buf_s(&h, "Expect:\r\n");
  if (ok && h.n > 16000) ok = fail(vm, "http", E_HEADER, "", "", "");
  if (ok) {
    char t[48];
    int n = 0, code = 0;
    double sec = as_num(limit);
    fmt_num(sec > 0 && sec < 86400 ? sec : 30, t);
    char *a[32];
    a[n++] = "curl"; a[n++] = "-q"; a[n++] = "-sSL"; a[n++] = "--globoff"; a[n++] = "--proto"; a[n++] = "=http,https"; a[n++] = "--max-redirs"; a[n++] = "10";
    a[n++] = "--max-time"; a[n++] = t; a[n++] = "-D"; a[n++] = "/dev/fd/3"; a[n++] = "-H"; a[n++] = "@/dev/fd/4";
    if (!strcmp(method, "HEAD")) a[n++] = "-I"; else if (strcmp(method, "GET") || !IS_NULL(body)) { a[n++] = "-X"; a[n++] = (char *)method; }
    if (!IS_NULL(body)) { a[n++] = "--data-binary"; a[n++] = "@-"; }
    a[n++] = "--url"; a[n++] = u->s; a[n] = NULL;
    ok = process(a, data.s ? data.s : "", data.n, h.s, got, &code);
    if (!ok) fail(vm, "http", E_RUN, "curl", strerror(errno), "");
    else if (code) {
      while (got[1].n && got[1].s[got[1].n - 1] == '\n') got[1].s[--got[1].n] = 0;
      bool text = got[1].s && utf8_valid(got[1].s, (int)got[1].n, NULL);
      ok = fail(vm, "http", E_HTTP, text ? got[1].s : "curl", "", "");
    } else if (got[0].s && !utf8_valid(got[0].s, (int)got[0].n, NULL)) ok = fail(vm, "http", E_NOT_TEXT, u->s, "", "");
  }
  if (ok) {
    Map *m = map_new(vm), *hm = map_new(vm);
    double status = 0;
    char *s = got[2].s ? got[2].s : "";
    for (char *e; *s; s = e) { /* after redirects only the last block counts */
      e = strchr(s, '\n');
      if (!e) e = s + strlen(s); else e++;
      int n = (int)(e - s);
      while (n && (s[n - 1] == '\n' || s[n - 1] == '\r')) n--;
      if (n > 5 && !strncmp(s, "HTTP/", 5)) { const char *c = memchr(s, ' ', (size_t)n); status = c ? atoi(c + 1) : 0; hm = map_new(vm); continue; }
      char *c = memchr(s, ':', (size_t)n);
      if (!c || !utf8_valid(s, n, NULL)) continue;
      for (char *k = s; k < c; k++) if (*k >= 'A' && *k <= 'Z') *k = (char)(*k + 32);
      int v = (int)(c - s) + 1;
      while (v < n && s[v] == ' ') v++;
      map_set(vm, hm, OBJ(str_intern(vm, s, (int)(c - s))), OBJ(str_new(vm, s + v, n - v)));
    }
    map_sets(vm, m, "status", num(status));
    map_sets(vm, m, "headers", OBJ(hm));
    map_sets(vm, m, "body", !strcmp(method, "HEAD") ? OBJ(str_c(vm, "")) : text_or_empty(vm, &got[0]));
    *out = OBJ(m);
  }
  buf_free(&h); buf_free(&data);
  for (int i = 0; i < 3; i++) buf_free(&got[i]);
  return ok;
}
FN(get) { return request(vm, "GET", argv[0], V_NULL, argc > 1 ? argv[1] : V_NULL, out); }
FN(post) { return request(vm, "POST", argv[0], argv[1], argc > 2 ? argv[2] : V_NULL, out); }
FN(request) { if (!want(vm, "http.request", argv[0], O_STR, "text")) return false; return request(vm, AS_STR(argv[0])->s, argv[1], V_NULL, argc > 2 ? argv[2] : V_NULL, out); }

/* ---- the rest of the library ---- */
FN(sleep) {
  (void)argc;
  if (!want(vm, "time.sleep", argv[0], -1, "number")) return false;
  double s = as_num(argv[0]);
  if (!(s >= 0 && s < 1e9)) return fail(vm, "value", E_NEGATIVE, "time.sleep", "", "");
  host_flush();
  struct timespec t = {(time_t)s, (long)((s - floor(s)) * 1e9)};
  while (nanosleep(&t, &t) && errno == EINTR) { }
  RET(V_NULL);
}
FN(env) {
  (void)argc;
  if (!want(vm, "env", argv[0], O_STR, "text")) return false;
  const char *v = getenv(AS_STR(argv[0])->s);
  RET(v && utf8_valid(v, (int)strlen(v), NULL) ? OBJ(str_c(vm, v)) : V_NULL);
}
FN(readall) {
  (void)argc; (void)argv;
  Buf b = {0};
  char t[1 << 14];
  size_t n;
  host_flush();
  while ((n = fread(t, 1, sizeof t, stdin)) > 0) { if (b.n + n > TEXT_MAX) { buf_free(&b); return fail(vm, "memory", E_TEXT_BIG, "", "", ""); } buf_add(&b, t, n); }
  if (b.s && !utf8_valid(b.s, (int)b.n, NULL)) { buf_free(&b); return fail(vm, "io", E_NOT_TEXT, "stdin", "", ""); }
  RET(OBJ(buf_str(vm, &b)));
}

static void add_fun(VM *vm, Map *m, const char *name, NativeFn fn, int min, int max) { map_sets(vm, m, name, OBJ(native_new(vm, name, fn, min, max))); }
static Map *add_module(VM *vm, const char *name) {
  Value old = map_gets(vm, vm->builtins, name);
  if (IS_T(old, O_MODULE)) return ((Module *)AS_OBJ(old))->values;
  Module *m = (Module *)obj_new(vm, sizeof(Module), O_MODULE);
  m->name = str_c(vm, name);
  m->values = map_new(vm);
  map_sets(vm, vm->builtins, name, OBJ(m));
  return m->values;
}
void host_library(VM *vm) {
  Map *m = add_module(vm, "file");
  add_fun(vm, m, "read", h_read, 1, 1);
  add_fun(vm, m, "write", h_write, 2, 2);
  add_fun(vm, m, "append", h_append, 2, 2);
  add_fun(vm, m, "exists", h_exists, 1, 1);
  add_fun(vm, m, "isfolder", h_isfolder, 1, 1);
  add_fun(vm, m, "size", h_size, 1, 1);
  add_fun(vm, m, "remove", h_remove, 1, 1);
  add_fun(vm, m, "folder", h_folder, 1, 1);
  add_fun(vm, m, "list", h_names, 0, 1);
  m = add_module(vm, "http");
  add_fun(vm, m, "get", h_get, 1, 2);
  add_fun(vm, m, "post", h_post, 2, 3);
  add_fun(vm, m, "request", h_request, 2, 3);
  add_fun(vm, add_module(vm, "system"), "run", h_run, 1, 2);
  add_fun(vm, add_module(vm, "time"), "sleep", h_sleep, 1, 1);
  add_fun(vm, vm->builtins, "env", h_env, 1, 1);
  add_fun(vm, vm->builtins, "readall", h_readall, 0, 0);
  map_sets(vm, vm->builtins, "args", vm->args);
}

/* ---- HTTP server: one thread, many connections ---- */
#define CONNS 512
#define HEAD_MAX (32 * 1024)
#define BODY_MAX (16 * 1024 * 1024)
#define IDLE 30.0
typedef struct { int fd; Buf in, out; size_t sent; double last; bool close, waiting; } Conn;

static const char *reason(int s) {
  static const struct { int s; const char *t; } R[] = {{200, "OK"}, {201, "Created"}, {202, "Accepted"}, {204, "No Content"}, {301, "Moved Permanently"}, {302, "Found"},
    {303, "See Other"}, {304, "Not Modified"}, {307, "Temporary Redirect"}, {308, "Permanent Redirect"}, {400, "Bad Request"}, {401, "Unauthorized"}, {403, "Forbidden"},
    {404, "Not Found"}, {405, "Method Not Allowed"}, {408, "Request Timeout"}, {409, "Conflict"}, {413, "Content Too Large"}, {422, "Unprocessable Content"},
    {429, "Too Many Requests"}, {431, "Request Header Fields Too Large"}, {500, "Internal Server Error"}, {501, "Not Implemented"}, {503, "Service Unavailable"}};
  for (size_t i = 0; i < sizeof R / sizeof *R; i++) if (R[i].s == s) return R[i].t;
  return "Status";
}
static void respond(VM *vm, Conn *c, int status, const char *type, Map *headers, const char *body, size_t n, bool head) {
  Buf *o = &c->out;
  char t[32];
  bool nobody = status < 200 || status == 204 || status == 304, typed = false;
  buf_s(o, "HTTP/1.1 "); fmt_num(status, t); buf_s(o, t); buf_c(o, ' '); buf_s(o, reason(status)); buf_s(o, "\r\n");
  if (headers) for (int i = 0; i < headers->used; i++) {
    Entry *e = &headers->e[i];
    if (e->key == V_UNDEF || !IS_STR(e->key)) continue;
    const char *k = AS_STR(e->key)->s;
    if (same_name(k, "content-length") || same_name(k, "transfer-encoding") || same_name(k, "connection")) continue;
    if (same_name(k, "content-type")) typed = true;
    if (!header_line(vm, o, e->key, e->val)) vm->err = V_NULL;
  }
  if (!nobody) {
    if (!typed) { buf_s(o, "Content-Type: "); buf_s(o, type); buf_s(o, "\r\n"); }
    buf_s(o, "Content-Length: "); fmt_num((double)n, t); buf_s(o, t); buf_s(o, "\r\n");
  }
  buf_s(o, "X-Content-Type-Options: nosniff\r\nConnection: "); buf_s(o, c->close ? "close" : "keep-alive"); buf_s(o, "\r\n\r\n");
  if (!nobody && !head) buf_add(o, body, n);
}
static int refuse(VM *vm, Conn *c, int status) {
  Buf b = {0};
  buf_s(&b, "{\"error\":\""); buf_s(&b, reason(status)); buf_s(&b, "\"}");
  c->close = true;
  respond(vm, c, status, "application/json; charset=utf-8", NULL, b.s, b.n, false);
  buf_free(&b);
  c->in.n = 0;
  return 1;
}
/* 0: more bytes needed, 1: answered, -1: the program must stop */
static int serve_one(VM *vm, List *routes, Conn *c) {
  char *s = c->in.s, *end = c->in.n ? memmem(s, c->in.n, "\r\n\r\n", 4) : NULL;
  if (!end) return c->in.n > HEAD_MAX ? refuse(vm, c, 431) : 0;
  size_t head = (size_t)(end - s) + 4;
  if (head > HEAD_MAX) return refuse(vm, c, 431);
  if (memchr(s, 0, head)) return refuse(vm, c, 400);
  char method[24] = "", *line = memmem(s, head, "\r\n", 2), *sp = memchr(s, ' ', (size_t)(line - s));
  if (!sp || sp - s >= (int)sizeof method || !token(s, (int)(sp - s))) return refuse(vm, c, 400);
  memcpy(method, s, (size_t)(sp - s));
  char *target = sp + 1, *sp2 = memchr(target, ' ', (size_t)(line - target));
  if (!sp2 || *target != '/' || line - sp2 != 9 || strncmp(sp2 + 1, "HTTP/1.", 7)) return refuse(vm, c, 400);
  bool old = sp2[8] == '0', chunked = false, expect = false, close_ = old;
  double length = -1;
  Map *headers = map_new(vm);
  for (char *p = line + 2; p < end;) {
    char *e = memmem(p, (size_t)(end + 2 - p), "\r\n", 2), *col = memchr(p, ':', (size_t)(e - p));
    if (!col || !token(p, (int)(col - p))) return refuse(vm, c, 400);
    char *v = col + 1, *ve = e;
    while (v < ve && (*v == ' ' || *v == '\t')) v++;
    while (ve > v && (ve[-1] == ' ' || ve[-1] == '\t')) ve--;
    int nv = (int)(ve - v);
    if (!clean(v, nv)) return refuse(vm, c, 400);
    char name[128];
    int nk = (int)(col - p);
    if (nk < (int)sizeof name) {
      for (int i = 0; i < nk; i++) name[i] = p[i] >= 'A' && p[i] <= 'Z' ? (char)(p[i] + 32) : p[i];
      name[nk] = 0;
      if (!strcmp(name, "content-length")) {
        double d = 0;
        if (!nv || nv > 15 || length >= 0) return refuse(vm, c, 400);
        for (int i = 0; i < nv; i++) { if (v[i] < '0' || v[i] > '9') return refuse(vm, c, 400); d = d * 10 + v[i] - '0'; }
        length = d;
      } else if (!strcmp(name, "transfer-encoding")) {
        if (nv != 7 || strncasecmp(v, "chunked", 7) || chunked) return refuse(vm, c, 501);
        chunked = true;
      } else if (!strcmp(name, "connection")) { if (nv == 5 && !strncasecmp(v, "close", 5)) close_ = true; }
      else if (!strcmp(name, "expect")) expect = true;
      if (utf8_valid(v, nv, NULL)) {
        Str *k = str_new(vm, name, nk);
        Value was = map_get(headers, OBJ(k));
        if (IS_STR(was)) { Buf j = {0}; buf_s(&j, AS_STR(was)->s); buf_s(&j, !strcmp(name, "cookie") ? "; " : ", "); buf_add(&j, v, (size_t)nv); map_set(vm, headers, OBJ(k), OBJ(buf_str(vm, &j))); }
        else map_set(vm, headers, OBJ(k), OBJ(str_new(vm, v, nv)));
      }
    }
    p = e + 2;
  }
  if (chunked && length >= 0) return refuse(vm, c, 400);
  if (length > BODY_MAX) return refuse(vm, c, 413);
  Buf body = {0};
  size_t used = head;
  if (chunked) {
    for (;;) {
      char *q = s + used, *e = memmem(q, c->in.n - used, "\r\n", 2);
      if (!e) { bool long_ = c->in.n - used > 1024; buf_free(&body); if (long_) return refuse(vm, c, 400); goto wait; }
      size_t n = 0;
      int digits = 0;
      for (; q < e && *q != ';'; q++, digits++) {
        int d = *q >= '0' && *q <= '9' ? *q - '0' : *q >= 'a' && *q <= 'f' ? *q - 'a' + 10 : *q >= 'A' && *q <= 'F' ? *q - 'A' + 10 : -1;
        if (d < 0 || digits > 7) { buf_free(&body); return refuse(vm, c, 400); }
        n = n * 16 + (size_t)d;
      }
      if (!digits) { buf_free(&body); return refuse(vm, c, 400); }
      if (body.n + n > BODY_MAX) { buf_free(&body); return refuse(vm, c, 413); }
      used = (size_t)(e - s) + 2;
      if (!n) {
        /* skip trailers up to the empty line */
        for (;;) {
          char *t = memmem(s + used, c->in.n - used, "\r\n", 2);
          if (!t) { bool long_ = c->in.n - used > HEAD_MAX; buf_free(&body); if (long_) return refuse(vm, c, 431); goto wait; }
          bool last = t == s + used;
          used = (size_t)(t - s) + 2;
          if (last) break;
        }
        break;
      }
      if (c->in.n - used < n + 2) { buf_free(&body); goto wait; }
      if (memcmp(s + used + n, "\r\n", 2)) { buf_free(&body); return refuse(vm, c, 400); }
      buf_add(&body, s + used, n);
      used += n + 2;
    }
  } else if (length > 0) {
    if (c->in.n - head < (size_t)length) goto wait;
    buf_add(&body, s + head, (size_t)length);
    used += (size_t)length;
  }
  c->waiting = false;
  c->close = close_;
  *sp2 = 0;
  int status;
  Buf reply = {0};
  const char *type;
  Map *outheaders;
  bool ok = utf8_valid(target, (int)strlen(target), NULL)
    ? handle_request(vm, routes, method, target, headers, body.s ? body.s : "", (int)body.n, &status, &reply, &type, &outheaders)
    : (status = 400, type = "text/plain", outheaders = NULL, true);
  buf_free(&body);
  if (!ok) { buf_free(&reply); return -1; }
  respond(vm, c, status, type, outheaders, reply.s ? reply.s : "", reply.n, !strcmp(method, "HEAD"));
  buf_free(&reply);
  memmove(c->in.s, c->in.s + used, c->in.n - used);
  c->in.n -= used;
  return 1;
wait:
  if (expect && !c->waiting) { buf_s(&c->out, "HTTP/1.1 100 Continue\r\n\r\n"); c->waiting = true; }
  return 0;
}
static void drop(Conn *c) { close(c->fd); buf_free(&c->in); buf_free(&c->out); memset(c, 0, sizeof *c); c->fd = -1; }

bool host_serve(VM *vm, double port, const char *host, List *routes) {
  char ps[16];
  fmt_num(port, ps);
  if (!host || !strcmp(host, "localhost")) host = "127.0.0.1";
  struct addrinfo hint = {.ai_socktype = SOCK_STREAM, .ai_flags = AI_PASSIVE | AI_NUMERICSERV}, *info = NULL;
  int bad = getaddrinfo(host, ps, &hint, &info), one = 1;
  if (bad) return fail(vm, "serve", E_LISTEN, ps, gai_strerror(bad), "");
  int ls = socket(info->ai_family, SOCK_STREAM, 0);
  setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
  bool up = ls >= 0 && !bind(ls, info->ai_addr, info->ai_addrlen) && !listen(ls, 128);
  int e = errno;
  bool six = info->ai_family == AF_INET6;
  freeaddrinfo(info);
  if (!up) { if (ls >= 0) close(ls); return fail(vm, "serve", E_LISTEN, ps, strerror(e), ""); }
  fcntl(ls, F_SETFL, O_NONBLOCK);
  fcntl(ls, F_SETFD, FD_CLOEXEC);
  struct sockaddr_storage at;
  socklen_t atlen = sizeof at;
  char where[NI_MAXHOST], svc[NI_MAXSERV];
  if (!getsockname(ls, (struct sockaddr *)&at, &atlen) && !getnameinfo((struct sockaddr *)&at, atlen, where, sizeof where, svc, sizeof svc, NI_NUMERICHOST | NI_NUMERICSERV)) {
    Buf b = {0}, u = {0};
    buf_s(&u, "http://"); if (six) buf_c(&u, '['); buf_s(&u, where); if (six) buf_c(&u, ']'); buf_c(&u, ':'); buf_s(&u, svc);
    msg_format(&b, M_HTTP_ON, u.s, "", "");
    buf_c(&b, '\n');
    host_write(2, b.s, b.n);
    buf_free(&b); buf_free(&u);
  }
  signal(SIGPIPE, SIG_IGN);
  Conn *cs = xmalloc(sizeof(Conn) * CONNS);
  struct pollfd *pf = xmalloc(sizeof(struct pollfd) * (CONNS + 1));
  int map[CONNS + 1], n = 0;
  bool running = true;
  memset(cs, 0, sizeof(Conn) * CONNS);
  for (int i = 0; i < CONNS; i++) cs[i].fd = -1;
  while (running) {
    int k = 0;
    if (n < CONNS) { pf[k] = (struct pollfd){ls, POLLIN, 0}; map[k++] = -1; }
    for (int i = 0; i < CONNS; i++) if (cs[i].fd >= 0) { pf[k] = (struct pollfd){cs[i].fd, (short)(cs[i].out.n ? POLLOUT : POLLIN), 0}; map[k++] = i; }
    host_flush();
    if (poll(pf, (nfds_t)k, n ? 1000 : -1) < 0 && errno != EINTR) break;
    double now = host_clock();
    for (int q = 0; q < k && running; q++) {
      if (map[q] < 0) {
        if (!(pf[q].revents & POLLIN)) continue;
        int fd = accept(ls, NULL, NULL);
        if (fd < 0) continue;
        fcntl(fd, F_SETFL, O_NONBLOCK);
        fcntl(fd, F_SETFD, FD_CLOEXEC);
        for (int i = 0; i < CONNS; i++) if (cs[i].fd < 0) { cs[i].fd = fd; cs[i].last = now; n++; break; }
        continue;
      }
      Conn *c = &cs[map[q]];
      if (!pf[q].revents) { if (now - c->last > IDLE) { drop(c); n--; } continue; }
      if (!c->out.n) {
        char t[1 << 16];
        ssize_t r = read(c->fd, t, sizeof t);
        if (r < 0 && (errno == EAGAIN || errno == EINTR)) continue;
        if (r <= 0) { drop(c); n--; continue; }
        if (!c->in.n) c->last = now; /* the clock covers the whole request, so slow clients cannot hold on forever */
        buf_add(&c->in, t, (size_t)r);
        if (c->in.n > HEAD_MAX + BODY_MAX * 2u) { drop(c); n--; continue; }
      }
      for (;;) {
        if (!c->out.n) {
          int r = c->in.n ? serve_one(vm, routes, c) : 0;
          if (r < 0) { running = false; break; }
          if (!c->out.n) break;
        }
        ssize_t w = write(c->fd, c->out.s + c->sent, c->out.n - c->sent);
        if (w < 0) { if (errno == EAGAIN || errno == EINTR) break; drop(c); n--; break; }
        c->sent += (size_t)w;
        c->last = now;
        if (c->sent < c->out.n) break;
        c->sent = c->out.n = 0;
        if (c->close) { drop(c); n--; break; }
        if (c->waiting) break;
      }
    }
  }
  for (int i = 0; i < CONNS; i++) if (cs[i].fd >= 0) drop(&cs[i]);
  close(ls);
  free(cs);
  free(pf);
  return running;
}
