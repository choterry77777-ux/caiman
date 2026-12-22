/* Caiman 3 - built-in functions, methods of text, lists, maps and numbers, and request routing. */
#include "caiman.h"

#define RET(v) do { *out = (v); return true; } while (0)
typedef bool (*MethodFn)(VM *, Value self, int argc, Value *argv, Value *out);
typedef struct { const char *name; MethodFn fn; int min, max; const char *types; } Method;

/* ---- argument checks: n number, i whole number, s text, l list, m map, f function, * anything ---- */
static bool callable(Value v) { return IS_T(v, O_CLOSURE) || IS_T(v, O_NATIVE) || IS_T(v, O_BOUND) || IS_T(v, O_KIND); }
static bool whole(Value v) { return IS_NUM(v) && as_num(v) == __builtin_floor(as_num(v)) && as_num(v) < 2e9 && as_num(v) > -2e9; }
static bool want(VM *vm, const char *name, const char *types, int argc, Value *argv) {
  int n = (int)strlen(types);
  for (int i = 0; i < argc; i++) {
    char t = i < n ? types[i] : n ? types[n - 1] : '*'; /* the last letter also covers all further arguments */
    Value v = argv[i];
    const char *need = NULL;
    if (t == 'n' && !IS_NUM(v)) need = "number";
    if (t == 'i' && !whole(v)) need = "whole";
    if (t == 's' && !IS_STR(v)) need = "text";
    if (t == 'l' && !IS_LIST(v)) need = "list";
    if (t == 'm' && !IS_MAP(v)) need = "map";
    if (t == 'f' && !callable(v)) need = "fun";
    if (need) return fail(vm, "type", E_ARG, name, need, type_name(v));
  }
  return true;
}
static int in(Value v) { return (int)as_num(v); }
static Value text_of(VM *vm, const char *s) { return OBJ(str_c(vm, s)); }

static bool range_list(VM *vm, Value v, Value *out) {
  Range *r = AS_RANGE(v);
  double n = range_count(r);
  if (n > 5e7) return fail(vm, "memory", E_LIST_BIG, "", "", "");
  List *l = list_new(vm, (int)n);
  for (int i = 0; i < (int)n; i++) l->v[l->n++] = num(r->lo + i * r->step);
  RET(OBJ(l));
}

/* A callback may take the item, the item and its position, or nothing. */
static bool call_item(VM *vm, Value fn, Value item, int i, Value *out) {
  Value a[2] = {item, num(i)};
  Value target = IS_T(fn, O_BOUND) && ((Bound *)AS_OBJ(fn))->fn != V_UNDEF ? ((Bound *)AS_OBJ(fn))->fn : fn;
  int n = 1;
  if (IS_T(target, O_CLOSURE)) { Proto *p = AS_CLOSURE(target)->p; n = p->min >= 2 ? 2 : p->max || p->rest ? 1 : 0; }
  return vm_call(vm, fn, n, a, out);
}
static bool call_test(VM *vm, Value fn, Value item, int i, bool *yes) {
  Value r;
  if (!call_item(vm, fn, item, i, &r)) return false;
  if (!IS_BOOL(r)) return fail(vm, "type", E_NEED_BOOL, type_name(r), "", "");
  *yes = r == V_TRUE;
  return true;
}

/* ---- text ---- */
#define T(name) static bool t_##name(VM *vm, Value self, int argc, Value *argv, Value *out)
#define S AS_STR(self)
#define UNUSED (void)vm, (void)self, (void)argc, (void)argv
static bool space(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; }

static Value change_case(VM *vm, Str *s, bool up) {
  Buf b = {0};
  for (int i = 0; i < s->len;) {
    uint32_t c;
    int w = utf8_decode(s->s + i, s->len - i, &c);
    if (w < 1) w = 1;
    uint32_t d = c;
    if (up) {
      if (c >= 'a' && c <= 'z') d = c - 32;
      else if ((c >= 0xE0 && c <= 0xFE && c != 0xF7) || (c >= 0x3B1 && c <= 0x3C9 && c != 0x3C2) || (c >= 0x430 && c <= 0x44F)) d = c - 32;
      else if (c >= 0x450 && c <= 0x45F) d = c - 80;
      else if (((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177) || (c >= 0x460 && c <= 0x481)) && (c & 1)) d = c - 1;
    } else {
      if (c >= 'A' && c <= 'Z') d = c + 32;
      else if ((c >= 0xC0 && c <= 0xDE && c != 0xD7) || (c >= 0x391 && c <= 0x3A9 && c != 0x3A2) || (c >= 0x410 && c <= 0x42F)) d = c + 32;
      else if (c >= 0x400 && c <= 0x40F) d = c + 80;
      else if (((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177) || (c >= 0x460 && c <= 0x481)) && !(c & 1)) d = c + 1;
    }
    if (d == c) buf_add(&b, s->s + i, (size_t)w);
    else { char o[4]; buf_add(&b, o, (size_t)utf8_encode(d, o)); }
    i += w;
  }
  return OBJ(buf_str(vm, &b));
}
T(upper) { UNUSED; RET(change_case(vm, S, true)); }
T(lower) { UNUSED; RET(change_case(vm, S, false)); }
T(trim) {
  UNUSED;
  int a = 0, b = S->len;
  while (a < b && space(S->s[a])) a++;
  while (b > a && space(S->s[b - 1])) b--;
  RET(OBJ(str_new(vm, S->s + a, b - a)));
}
static int find_at(Str *h, Str *n, int from) {
  for (int i = from; i + n->len <= h->len; i++) if (!memcmp(h->s + i, n->s, (size_t)n->len)) return i;
  return -1;
}
T(split) {
  List *l = list_new(vm, 0);
  *out = OBJ(l);
  if (!argc) { /* words */
    for (int i = 0; i < S->len;) {
      while (i < S->len && space(S->s[i])) i++;
      int a = i;
      while (i < S->len && !space(S->s[i])) i++;
      if (i > a) list_add(vm, l, OBJ(str_new(vm, S->s + a, i - a)));
    }
    return true;
  }
  Str *sep = AS_STR(argv[0]);
  if (!sep->len) return fail(vm, "value", E_EMPTY_SEP, "", "", "");
  int a = 0, i;
  while ((i = find_at(S, sep, a)) >= 0) { list_add(vm, l, OBJ(str_new(vm, S->s + a, i - a))); a = i + sep->len; }
  list_add(vm, l, OBJ(str_new(vm, S->s + a, S->len - a)));
  return true;
}
T(lines) {
  UNUSED;
  List *l = list_new(vm, 0);
  int a = 0;
  for (int i = 0; i <= S->len; i++)
    if (i == S->len ? i > a : S->s[i] == '\n') {
      int e = i > a && S->s[i - 1] == '\r' ? i - 1 : i;
      list_add(vm, l, OBJ(str_new(vm, S->s + a, e - a)));
      a = i + 1;
    }
  RET(OBJ(l));
}
T(chars) {
  UNUSED;
  List *l = list_new(vm, str_chars(S));
  for (int i = 0; i < S->len;) { int n = 1; while (i + n < S->len && ((unsigned char)S->s[i + n] & 0xC0) == 0x80) n++; list_add(vm, l, OBJ(str_new(vm, S->s + i, n))); i += n; }
  RET(OBJ(l));
}
T(has) { UNUSED; RET(BOOL(find_at(S, AS_STR(argv[0]), 0) >= 0)); }
T(starts) { UNUSED; Str *p = AS_STR(argv[0]); RET(BOOL(p->len <= S->len && !memcmp(S->s, p->s, (size_t)p->len))); }
T(ends) { UNUSED; Str *p = AS_STR(argv[0]); RET(BOOL(p->len <= S->len && !memcmp(S->s + S->len - p->len, p->s, (size_t)p->len))); }
T(index) {
  UNUSED;
  int i = find_at(S, AS_STR(argv[0]), 0), n = 0;
  if (i < 0) RET(V_NULL);
  for (int k = 0; k < i; k++) n += ((unsigned char)S->s[k] & 0xC0) != 0x80;
  RET(num(n));
}
T(count) {
  UNUSED;
  Str *p = AS_STR(argv[0]);
  int n = 0, i = 0;
  if (!p->len) return fail(vm, "value", E_EMPTY_SEP, "", "", "");
  while ((i = find_at(S, p, i)) >= 0) { n++; i += p->len; }
  RET(num(n));
}
T(replace) {
  UNUSED;
  Str *a = AS_STR(argv[0]), *b = AS_STR(argv[1]);
  if (!a->len) return fail(vm, "value", E_EMPTY_SEP, "", "", "");
  Buf t = {0};
  int from = 0, i;
  while ((i = find_at(S, a, from)) >= 0) {
    buf_add(&t, S->s + from, (size_t)(i - from));
    buf_add(&t, b->s, (size_t)b->len);
    from = i + a->len;
    if (t.n > TEXT_MAX) { buf_free(&t); return fail(vm, "memory", E_TEXT_BIG, "", "", ""); }
  }
  buf_add(&t, S->s + from, (size_t)(S->len - from));
  RET(OBJ(buf_str(vm, &t)));
}
T(repeat) {
  UNUSED;
  int n = in(argv[0]);
  if (n < 0) return fail(vm, "value", E_NEGATIVE, "repeat", "", "");
  if ((double)n * S->len > TEXT_MAX) return fail(vm, "memory", E_TEXT_BIG, "", "", "");
  Str *s = str_raw(vm, n * S->len);
  for (int i = 0; i < n; i++) memcpy(s->s + i * S->len, S->s, (size_t)S->len);
  RET(OBJ(s));
}
T(reverse) {
  UNUSED;
  Str *s = str_raw(vm, S->len);
  for (int i = 0; i < S->len;) { int n = 1; while (i + n < S->len && ((unsigned char)S->s[i + n] & 0xC0) == 0x80) n++; memcpy(s->s + S->len - i - n, S->s + i, (size_t)n); i += n; }
  RET(OBJ(s));
}
static bool pad(VM *vm, Str *s, int argc, Value *argv, bool left, Value *out) {
  Str *fill = argc > 1 ? AS_STR(argv[1]) : str_intern(vm, " ", 1);
  int k = in(argv[0]) - str_chars(s);
  if (str_chars(fill) != 1) return fail(vm, "value", E_ONE_CHAR, left ? "padleft" : "padright", "", "");
  if (k > 100000000) return fail(vm, "memory", E_TEXT_BIG, "", "", "");
  Buf b = {0};
  if (!left) buf_add(&b, s->s, (size_t)s->len);
  for (; k > 0; k--) buf_add(&b, fill->s, (size_t)fill->len);
  if (left) buf_add(&b, s->s, (size_t)s->len);
  RET(OBJ(buf_str(vm, &b)));
}
T(padleft) { return pad(vm, S, argc, argv, true, out); }
T(padright) { return pad(vm, S, argc, argv, false, out); }
T(code) {
  UNUSED;
  uint32_t c;
  if (!S->len) RET(V_NULL);
  utf8_decode(S->s, S->len, &c);
  RET(num(c));
}
static const Method TEXT[] = {
  {"upper", t_upper, 0, 0, ""}, {"lower", t_lower, 0, 0, ""}, {"trim", t_trim, 0, 0, ""}, {"split", t_split, 0, 1, "s"},
  {"lines", t_lines, 0, 0, ""}, {"chars", t_chars, 0, 0, ""}, {"has", t_has, 1, 1, "s"}, {"starts", t_starts, 1, 1, "s"},
  {"ends", t_ends, 1, 1, "s"}, {"index", t_index, 1, 1, "s"}, {"count", t_count, 1, 1, "s"}, {"replace", t_replace, 2, 2, "ss"},
  {"repeat", t_repeat, 1, 1, "i"}, {"reverse", t_reverse, 0, 0, ""}, {"padleft", t_padleft, 1, 2, "is"},
  {"padright", t_padright, 1, 2, "is"}, {"code", t_code, 0, 0, ""}, {0}
};
#undef S
#undef T

/* ---- numbers ---- */
#define N(name) static bool n_##name(VM *vm, Value self, int argc, Value *argv, Value *out)
#define D as_num(self)
static double half_away(double d) { return d < 0 ? -__builtin_floor(-d + 0.5) : __builtin_floor(d + 0.5); }
static double fix(double d, int digits) {
  char t[40];
  double p = 1;
  for (int i = 0; i < digits; i++) p *= 10;
  if (d > 1e15 / p || d < -1e15 / p) return d;
  /* 1.005 is stored slightly below 1.005; rounding the shortest decimal form matches what people read */
  int n = fmt_num(d, t), dot = -1;
  for (int i = 0; i < n; i++) { if (t[i] == '.') dot = i; if (t[i] == 'e') return half_away(d * p) / p; }
  if (dot < 0 || n - dot - 1 <= digits) return d;
  bool up = t[dot + 1 + digits] >= '5';
  t[dot + 1 + digits] = 0;
  double r = host_strtod(t);
  return up ? half_away((r + (t[0] == '-' ? -1 : 1) / p) * p) / p : r;
}
N(round) { UNUSED; int d = argc ? in(argv[0]) : 0; if (d < 0 || d > 15) return fail(vm, "value", E_DIGITS, "", "", ""); RET(num(d ? fix(D, d) : half_away(D))); }
N(floor) { UNUSED; RET(num(__builtin_floor(D))); }
N(ceil) { UNUSED; RET(num(__builtin_ceil(D))); }
N(abs) { UNUSED; RET(num(__builtin_fabs(D))); }
N(sqrt) { UNUSED; if (D < 0) return fail(vm, "math", E_NOT_A_NUMBER, "", "", ""); RET(num(__builtin_sqrt(D))); }
N(whole) { UNUSED; RET(BOOL(D == __builtin_floor(D))); }
N(clamp) { UNUSED; double a = as_num(argv[0]), b = as_num(argv[1]); RET(num(D < a ? a : D > b ? b : D)); }
static bool number_text(VM *vm, double d, int digits, bool commas, Value *out) {
  char t[48];
  Buf b = {0};
  int n = fmt_num(digits < 0 ? d : digits ? fix(d, digits) : half_away(d), t), i = t[0] == '-', dot = n;
  for (int k = 0; k < n; k++) { if (t[k] == 'e' || t[k] == 'i') RET(text_of(vm, t)); if (t[k] == '.') dot = k; }
  if (i) buf_c(&b, '-');
  for (int k = i; k < dot; k++) { if (commas && k > i && (dot - k) % 3 == 0) buf_c(&b, ','); buf_c(&b, t[k]); }
  int have = n - dot - 1;
  if (digits > 0 || (digits < 0 && have > 0)) buf_c(&b, '.');
  for (int k = dot + 1; k < n; k++) buf_c(&b, t[k]);
  for (int k = have < 0 ? 0 : have; k < digits; k++) buf_c(&b, '0');
  RET(OBJ(buf_str(vm, &b)));
}
N(fixed) { int d = in(argv[0]); (void)argc; if (d < 0 || d > 15) return fail(vm, "value", E_DIGITS, "", "", ""); return number_text(vm, D, d, false, out); }
N(commas) { int d = argc ? in(argv[0]) : -1; if (d < -1 || d > 15) return fail(vm, "value", E_DIGITS, "", "", ""); return number_text(vm, D, d, true, out); }
N(char) { UNUSED; char t[4]; int n = D >= 0 && D <= 0x10FFFF ? utf8_encode((uint32_t)D, t) : 0; if (!n) return fail(vm, "value", E_CHAR_CODE, "", "", ""); RET(OBJ(str_new(vm, t, n))); }
static const Method NUMBER[] = {
  {"round", n_round, 0, 1, "i"}, {"floor", n_floor, 0, 0, ""}, {"ceil", n_ceil, 0, 0, ""}, {"abs", n_abs, 0, 0, ""},
  {"sqrt", n_sqrt, 0, 0, ""}, {"whole", n_whole, 0, 0, ""}, {"clamp", n_clamp, 2, 2, "nn"}, {"fixed", n_fixed, 1, 1, "i"},
  {"commas", n_commas, 0, 1, "i"}, {"char", n_char, 0, 0, ""}, {0}
};
#undef D
#undef N

/* ---- lists ---- */
#define L(name) static bool l_##name(VM *vm, Value self, int argc, Value *argv, Value *out)
#define X AS_LIST(self)
static bool place(VM *vm, List *l, Value v, int extra, int *at) {
  int i = in(v);
  if (i < 0) i += l->n;
  if (i < 0 || i >= l->n + extra) { char a[24], b[24]; fmt_num(as_num(v), a); fmt_num(l->n, b); return fail(vm, "index", E_INDEX, a, b, ""); }
  *at = i;
  return true;
}
/* Values made by callbacks are kept on the VM stack so the collector can see them. */
#define KEEP(v) (*vm->sp++ = (v))
#define DROP(n) (vm->sp -= (n))

L(add) { for (int i = 0; i < argc; i++) list_add(vm, X, argv[i]); RET(self); }
L(insert) {
  int at; (void)argc;
  if (!place(vm, X, argv[0], 1, &at)) return false;
  list_add(vm, X, V_NULL);
  memmove(X->v + at + 1, X->v + at, sizeof(Value) * (size_t)(X->n - 1 - at));
  X->v[at] = argv[1];
  RET(self);
}
static Value take_out(List *l, int at) { Value v = l->v[at]; memmove(l->v + at, l->v + at + 1, sizeof(Value) * (size_t)(l->n - at - 1)); l->n--; return v; }
L(remove) { int at = 0; (void)argc; if (!place(vm, X, argv[0], 0, &at)) return false; RET(take_out(X, at)); }
L(pop) { UNUSED; if (!X->n) return fail(vm, "index", E_EMPTY_LIST, "pop", "", ""); RET(take_out(X, X->n - 1)); }
L(shift) { UNUSED; if (!X->n) return fail(vm, "index", E_EMPTY_LIST, "shift", "", ""); RET(take_out(X, 0)); }
L(drop) { UNUSED; for (int i = 0; i < X->n; i++) if (equal(X->v[i], argv[0])) { take_out(X, i); RET(V_TRUE); } RET(V_FALSE); }
L(clear) { UNUSED; X->n = 0; RET(self); }
L(first) { UNUSED; RET(X->n ? X->v[0] : V_NULL); }
L(last) { UNUSED; RET(X->n ? X->v[X->n - 1] : V_NULL); }
L(has) { UNUSED; for (int i = 0; i < X->n; i++) if (equal(X->v[i], argv[0])) RET(V_TRUE); RET(V_FALSE); }
L(index) { UNUSED; for (int i = 0; i < X->n; i++) if (equal(X->v[i], argv[0])) RET(num(i)); RET(V_NULL); }
static List *copy(VM *vm, List *l) { List *c = list_new(vm, l->n); if (l->n) memcpy(c->v, l->v, sizeof(Value) * (size_t)l->n); c->n = l->n; return c; }
L(copy) { UNUSED; RET(OBJ(copy(vm, X))); }
L(reverse) { UNUSED; List *c = list_new(vm, X->n); for (int i = X->n; i > 0; i--) c->v[c->n++] = X->v[i - 1]; RET(OBJ(c)); }
L(map) {
  (void)argc;
  List *r = list_new(vm, X->n);
  KEEP(OBJ(r));
  for (int i = 0; i < X->n; i++) { Value v; if (!call_item(vm, argv[0], X->v[i], i, &v)) return false; list_add(vm, r, v); }
  DROP(1);
  RET(OBJ(r));
}
L(keep) {
  (void)argc;
  List *r = list_new(vm, 0);
  KEEP(OBJ(r));
  for (int i = 0; i < X->n; i++) { bool y; Value v = X->v[i]; KEEP(v); if (!call_test(vm, argv[0], v, i, &y)) return false; DROP(1); if (y) list_add(vm, r, v); }
  DROP(1);
  RET(OBJ(r));
}
L(find) { (void)argc; for (int i = 0; i < X->n; i++) { bool y; Value v = X->v[i]; KEEP(v); if (!call_test(vm, argv[0], v, i, &y)) return false; DROP(1); if (y) RET(v); } RET(V_NULL); }
L(any) { (void)argc; for (int i = 0; i < X->n; i++) { bool y; if (!call_test(vm, argv[0], X->v[i], i, &y)) return false; if (y) RET(V_TRUE); } RET(V_FALSE); }
L(all) { (void)argc; for (int i = 0; i < X->n; i++) { bool y; if (!call_test(vm, argv[0], X->v[i], i, &y)) return false; if (!y) RET(V_FALSE); } RET(V_TRUE); }
L(count) {
  (void)argc;
  int n = 0;
  for (int i = 0; i < X->n; i++) { bool y = false; if (callable(argv[0])) { if (!call_test(vm, argv[0], X->v[i], i, &y)) return false; } else y = equal(X->v[i], argv[0]); n += y; }
  RET(num(n));
}
L(fold) {
  (void)argc;
  Value acc = argv[0];
  for (int i = 0; i < X->n; i++) { Value a[2] = {acc, X->v[i]}; if (!vm_call(vm, argv[1], 2, a, &acc)) return false; }
  RET(acc);
}
L(sum) {
  UNUSED;
  double t = 0, c = 0; /* compensated, so 0.1 ten times is 1 */
  for (int i = 0; i < X->n; i++) {
    if (!IS_NUM(X->v[i])) return fail(vm, "type", E_ITEMS, "sum", "number", type_name(X->v[i]));
    double v = as_num(X->v[i]), s = t + v;
    c += __builtin_fabs(t) >= __builtin_fabs(v) ? (t - s) + v : (v - s) + t;
    t = s;
  }
  RET(num(t + (c == c ? c : 0)));
}
static bool order(VM *vm, Value a, Value b, int *r) {
  if (IS_NUM(a) && IS_NUM(b)) { *r = as_num(a) < as_num(b) ? -1 : as_num(a) > as_num(b); return true; }
  if (IS_BOOL(a) && IS_BOOL(b)) { *r = (a == V_TRUE) - (b == V_TRUE); return true; }
  if (IS_STR(a) && IS_STR(b)) {
    Str *x = AS_STR(a), *y = AS_STR(b);
    int c = memcmp(x->s, y->s, (size_t)(x->len < y->len ? x->len : y->len));
    *r = c ? c : x->len - y->len;
    return true;
  }
  if (IS_LIST(a) && IS_LIST(b)) {
    List *x = AS_LIST(a), *y = AS_LIST(b);
    for (int i = 0; i < x->n && i < y->n; i++) { if (IS_LIST(x->v[i])) break; if (!order(vm, x->v[i], y->v[i], r)) return false; if (*r) return true; }
    *r = x->n - y->n;
    return true;
  }
  return fail(vm, "type", E_COMPARE, type_name(a), type_name(b), "");
}
/* Stable merge sort by key. Lists of only numbers or only texts compare a 64-bit prefix first. */
typedef struct { uint64_t k; int i; } Sort;
enum { S_ANY, S_NUM, S_TEXT };
static uint64_t prefix(Value v, int mode) {
  uint64_t k = 0;
  if (mode == S_NUM) { k = num(as_num(v) + 0.0); return k >> 63 ? ~k : k | SIGN; }
  if (mode == S_TEXT) { Str *s = AS_STR(v); for (int i = 0; i < 8; i++) k = k << 8 | (i < s->len ? (unsigned char)s->s[i] : 0); }
  return k;
}
static bool before(VM *vm, List *keys, int mode, Sort *a, Sort *b, bool *yes) { /* a < b */
  int c;
  if (mode != S_ANY && (a->k != b->k || mode == S_NUM)) { *yes = a->k < b->k; return true; }
  if (!order(vm, keys->v[a->i], keys->v[b->i], &c)) return false;
  *yes = c < 0;
  return true;
}
L(sort) {
  int n = X->n;
  List *vals = copy(vm, X), *keys = vals;
  KEEP(OBJ(vals));
  if (argc) {
    keys = list_new(vm, n);
    KEEP(OBJ(keys));
    for (int i = 0; i < n; i++) { Value k; if (!call_item(vm, argv[0], vals->v[i], i, &k)) return false; list_add(vm, keys, k); }
    DROP(1);
  }
  DROP(1);
  int mode = !n ? S_ANY : IS_NUM(keys->v[0]) ? S_NUM : IS_STR(keys->v[0]) ? S_TEXT : S_ANY;
  for (int i = 1; i < n && mode; i++) if (mode == S_NUM ? !IS_NUM(keys->v[i]) : !IS_STR(keys->v[i])) mode = S_ANY;
  Sort *a = xmalloc(sizeof(Sort) * (size_t)(n + 1)), *b = xmalloc(sizeof(Sort) * (size_t)(n + 1));
  bool ok = true, less;
  for (int i = 0; i < n; i++) a[i] = (Sort){prefix(keys->v[i], mode), i};
  for (int w = 1; w < n && ok; w *= 2) {
    for (int lo = 0; lo < n && ok; lo += 2 * w) {
      int mid = lo + w < n ? lo + w : n, hi = lo + 2 * w < n ? lo + 2 * w : n, i = lo, j = mid, k = lo;
      if (j < hi && !(ok = before(vm, keys, mode, &a[j], &a[j - 1], &less))) break;
      if (j >= hi || !less) { memcpy(b + lo, a + lo, sizeof(Sort) * (size_t)(hi - lo)); continue; } /* already in order */
      while (i < mid && j < hi) { if (!before(vm, keys, mode, &a[j], &a[i], &less)) { ok = false; break; } b[k++] = less ? a[j++] : a[i++]; }
      while (i < mid) b[k++] = a[i++];
      while (j < hi) b[k++] = a[j++];
    }
    Sort *t = a; a = b; b = t;
    if (w > n / 2) break;
  }
  if (ok) {
    List *r = list_new(vm, n);
    for (int i = 0; i < n; i++) r->v[r->n++] = vals->v[a[i].i];
    *out = OBJ(r);
  }
  free(a); free(b);
  return ok;
}
static bool extreme(VM *vm, List *l, int sign, Value *out) {
  if (!l->n) RET(V_NULL);
  Value best = l->v[0];
  for (int i = 1; i < l->n; i++) { int c; if (!order(vm, l->v[i], best, &c)) return false; if (c * sign > 0) best = l->v[i]; }
  RET(best);
}
L(min) { UNUSED; return extreme(vm, X, -1, out); }
L(max) { UNUSED; return extreme(vm, X, 1, out); }
L(join) {
  Buf b = {0};
  for (int i = 0; i < X->n; i++) {
    if (i && argc) buf_add(&b, AS_STR(argv[0])->s, (size_t)AS_STR(argv[0])->len);
    if (!show(vm, &b, X->v[i], false)) { buf_free(&b); return false; }
    if (b.n > TEXT_MAX) { buf_free(&b); return fail(vm, "memory", E_TEXT_BIG, "", "", ""); }
  }
  RET(OBJ(buf_str(vm, &b)));
}
static bool key_ok(VM *vm, Value k) { return IS_STR(k) || IS_NUM(k) || IS_BOOL(k) ? true : fail(vm, "type", E_KEY, type_name(k), "", ""); }
L(unique) {
  UNUSED;
  List *r = list_new(vm, 0);
  Map *seen = map_new(vm);
  for (int i = 0; i < X->n; i++) {
    Value v = X->v[i];
    bool dup = false;
    if (IS_STR(v) || IS_NUM(v) || IS_BOOL(v)) { dup = map_get(seen, v) != V_UNDEF; if (!dup) map_set(vm, seen, v, V_TRUE); }
    else for (int j = 0; j < r->n && !dup; j++) dup = equal(r->v[j], v);
    if (!dup) list_add(vm, r, v);
  }
  RET(OBJ(r));
}
L(group) {
  (void)argc;
  Map *m = map_new(vm);
  KEEP(OBJ(m));
  for (int i = 0; i < X->n; i++) {
    Value k, v = X->v[i];
    KEEP(v);
    if (!call_item(vm, argv[0], v, i, &k) || !key_ok(vm, k)) return false;
    DROP(1);
    Value g = map_get(m, k);
    if (g == V_UNDEF) { g = OBJ(list_new(vm, 0)); map_set(vm, m, k, g); }
    list_add(vm, AS_LIST(g), v);
  }
  DROP(1);
  RET(OBJ(m));
}
L(zip) {
  (void)argc;
  List *y = AS_LIST(argv[0]), *r = list_new(vm, 0);
  for (int i = 0; i < X->n && i < y->n; i++) { List *p = list_new(vm, 2); list_add(vm, p, X->v[i]); list_add(vm, p, y->v[i]); list_add(vm, r, OBJ(p)); }
  RET(OBJ(r));
}
L(flat) { UNUSED; List *r = list_new(vm, 0); for (int i = 0; i < X->n; i++) { if (IS_LIST(X->v[i])) for (int j = 0; j < AS_LIST(X->v[i])->n; j++) list_add(vm, r, AS_LIST(X->v[i])->v[j]); else list_add(vm, r, X->v[i]); } RET(OBJ(r)); }
static const Method LIST[] = {
  {"add", l_add, 1, 250, "*"}, {"insert", l_insert, 2, 2, "i*"}, {"remove", l_remove, 1, 1, "i"}, {"pop", l_pop, 0, 0, ""},
  {"shift", l_shift, 0, 0, ""}, {"drop", l_drop, 1, 1, "*"}, {"clear", l_clear, 0, 0, ""}, {"first", l_first, 0, 0, ""},
  {"last", l_last, 0, 0, ""}, {"has", l_has, 1, 1, "*"}, {"index", l_index, 1, 1, "*"}, {"copy", l_copy, 0, 0, ""},
  {"reverse", l_reverse, 0, 0, ""}, {"map", l_map, 1, 1, "f"}, {"keep", l_keep, 1, 1, "f"}, {"find", l_find, 1, 1, "f"},
  {"any", l_any, 1, 1, "f"}, {"all", l_all, 1, 1, "f"}, {"count", l_count, 1, 1, "*"}, {"fold", l_fold, 2, 2, "*f"},
  {"sum", l_sum, 0, 0, ""}, {"sort", l_sort, 0, 1, "f"}, {"min", l_min, 0, 0, ""}, {"max", l_max, 0, 0, ""},
  {"join", l_join, 0, 1, "s"}, {"unique", l_unique, 0, 0, ""}, {"group", l_group, 1, 1, "f"}, {"zip", l_zip, 1, 1, "l"},
  {"flat", l_flat, 0, 0, ""}, {0}
};
#undef X
#undef L

/* ---- maps ---- */
#define P(name) static bool m_##name(VM *vm, Value self, int argc, Value *argv, Value *out)
#define Q AS_MAP(self)
static bool m_list(VM *vm, Map *m, int what, Value *out) {
  List *l = list_new(vm, m->live);
  for (int i = 0; i < m->used; i++) if (m->e[i].key != V_UNDEF) {
    if (what < 2) list_add(vm, l, what ? m->e[i].val : m->e[i].key);
    else { List *p = list_new(vm, 2); list_add(vm, p, m->e[i].key); list_add(vm, p, m->e[i].val); list_add(vm, l, OBJ(p)); }
  }
  RET(OBJ(l));
}
P(keys) { UNUSED; return m_list(vm, Q, 0, out); }
P(values) { UNUSED; return m_list(vm, Q, 1, out); }
P(pairs) { UNUSED; return m_list(vm, Q, 2, out); }
P(has) { UNUSED; if (!key_ok(vm, argv[0])) return false; RET(BOOL(map_get(Q, argv[0]) != V_UNDEF)); }
P(get) { if (!key_ok(vm, argv[0])) return false; Value v = map_get(Q, argv[0]); RET(v != V_UNDEF ? v : argc > 1 ? argv[1] : V_NULL); }
P(remove) { UNUSED; if (!key_ok(vm, argv[0])) return false; Value v = map_get(Q, argv[0]); map_del(Q, argv[0]); RET(v == V_UNDEF ? V_NULL : v); }
P(clear) { UNUSED; map_clear(vm, Q); RET(self); }
P(copy) { UNUSED; Map *m = map_new(vm); for (int i = 0; i < Q->used; i++) if (Q->e[i].key != V_UNDEF) map_set(vm, m, Q->e[i].key, Q->e[i].val); RET(OBJ(m)); }
static const Method MAP[] = {
  {"keys", m_keys, 0, 0, ""}, {"values", m_values, 0, 0, ""}, {"pairs", m_pairs, 0, 0, ""}, {"has", m_has, 1, 1, "*"},
  {"get", m_get, 1, 2, "**"}, {"remove", m_remove, 1, 1, "*"}, {"clear", m_clear, 0, 0, ""}, {"copy", m_copy, 0, 0, ""}, {0}
};
#undef P
#undef Q

/* ---- method lookup: each method name gets a small number stored in its interned text ---- */
#define MIDS 96
static const Method *METHODS[4][MIDS];
static int nmids;

static const Method *lookup(Value self, Str *name) {
  int t = IS_NUM(self) ? 0 : IS_STR(self) ? 1 : IS_LIST(self) || IS_RANGE(self) ? 2 : IS_MAP(self) ? 3 : -1;
  return t < 0 || !name->o.mid ? NULL : METHODS[t][name->o.mid];
}
bool has_builtin(Value self, Str *name) { return lookup(self, name) != NULL; }
bool invoke_builtin(VM *vm, Value self, Str *name, int argc, Value *argv, Value *out) {
  const Method *m = lookup(self, name);
  if (!m) {
    if (IS_NULL(self)) return fail(vm, "null", E_NULL_FIELD, name->s, "", "");
    static const struct { const char *from, *to; } other[] = {
      {"append", "add"}, {"push", "add"}, {"extend", "+"}, {"filter", "keep"}, {"reduce", "fold"}, {"includes", "has"}, {"contains", "has"},
      {"strip", "trim"}, {"startswith", "starts"}, {"startsWith", "starts"}, {"endswith", "ends"}, {"endsWith", "ends"}, {"toUpperCase", "upper"},
      {"toLowerCase", "lower"}, {"items", "pairs"}, {"entries", "pairs"}, {"sorted", "sort"}, {"length", "count(...)"}, {"size", "count(...)"}, {"indexOf", "index"}};
    for (size_t i = 0; i < sizeof other / sizeof *other; i++) if (!strcmp(other[i].from, name->s)) return fail(vm, "name", E_HINT, name->s, other[i].to, "");
    return fail(vm, "name", E_NO_MEMBER, type_name(self), name->s, "");
  }
  if (argc < m->min || argc > m->max) {
    char w[32], g[16];
    int n = fmt_num(m->min, w);
    if (m->max == 250) strcpy(w + n, "+");
    else if (m->max != m->min) { w[n++] = '-'; fmt_num(m->max, w + n); }
    fmt_num(argc, g);
    return fail(vm, "type", E_ARITY, name->s, w, g);
  }
  if (!want(vm, name->s, m->types, argc, argv)) return false;
  if (IS_RANGE(self)) { if (!range_list(vm, self, &self)) return false; *vm->sp++ = self; bool ok = m->fn(vm, self, argc, argv, out); vm->sp--; return ok; }
  return m->fn(vm, self, argc, argv, out);
}

/* ---- a[i], a[2..4] ---- */
static bool slice(VM *vm, Range *r, int n, int *from, int *to) {
  if (r->step != 1 || r->lo != __builtin_floor(r->lo) || r->hi != __builtin_floor(r->hi)) return fail(vm, "index", E_SLICE, "", "", "");
  double a = r->lo < 0 ? r->lo + n : r->lo, b = (r->hi < 0 ? r->hi + n : r->hi) + (r->open ? 0 : 1);
  if (a < 0) a = 0;
  if (b > n) b = n;
  if (a > b) a = b < 0 ? 0 : b;
  *from = (int)a; *to = b < a ? (int)a : (int)b;
  return true;
}
bool index_get(VM *vm, Value box, Value key, Value *out) {
  if (IS_MAP(box)) { if (!key_ok(vm, key)) return false; *out = map_get(AS_MAP(box), key); if (*out == V_UNDEF) *out = V_NULL; return true; }
  bool list = IS_LIST(box);
  if (IS_RANGE(box)) { if (!range_list(vm, box, &box)) return false; list = true; }
  if (!list && !IS_STR(box)) return IS_NULL(box) ? fail(vm, "null", E_NULL_INDEX, "", "", "") : fail(vm, "type", E_INDEX_TYPE, type_name(box), "", "");
  int n = list ? AS_LIST(box)->n : str_chars(AS_STR(box)), a = 0, b = 0;
  if (IS_RANGE(key)) {
    if (!slice(vm, AS_RANGE(key), n, &a, &b)) return false;
    if (list) { List *l = list_new(vm, b - a); if (b > a) memcpy(l->v, AS_LIST(box)->v + a, sizeof(Value) * (size_t)(b - a)); l->n = b - a; RET(OBJ(l)); }
    Str *s = AS_STR(box);
    int i = str_offset(s, a), j = i + 0;
    j = str_offset(s, b);
    RET(OBJ(str_new(vm, s->s + i, j - i)));
  }
  if (!IS_NUM(key)) return fail(vm, "type", E_INDEX_NUMBER, type_name(key), "", "");
  double d = as_num(key);
  if (d != __builtin_floor(d)) return fail(vm, "index", E_SLICE, "", "", "");
  if (d < 0) d += n;
  if (d < 0 || d >= n) { char x[32], y[24]; fmt_num(as_num(key), x); fmt_num(n, y); return fail(vm, "index", E_INDEX, x, y, ""); }
  if (list) RET(AS_LIST(box)->v[(int)d]);
  Str *s = AS_STR(box);
  int i = str_offset(s, (int)d), w = 1;
  while (i + w < s->len && ((unsigned char)s->s[i + w] & 0xC0) == 0x80) w++;
  RET(OBJ(str_new(vm, s->s + i, w)));
}
bool index_set(VM *vm, Value box, Value key, Value val) {
  if (IS_MAP(box)) { if (!key_ok(vm, key)) return false; map_set(vm, AS_MAP(box), key, val); return true; }
  if (!IS_LIST(box)) return IS_NULL(box) ? fail(vm, "null", E_NULL_INDEX, "", "", "") : fail(vm, "type", E_INDEX_SET, type_name(box), "", "");
  int at;
  if (!whole(key)) return fail(vm, "type", E_INDEX_NUMBER, type_name(key), "", "");
  if (!place(vm, AS_LIST(box), key, 0, &at)) return false;
  AS_LIST(box)->v[at] = val;
  return true;
}

/* ---- global functions ---- */
#define F(name) static bool f_##name(VM *vm, int argc, Value *argv, Value *out)
#define NOARGS (void)vm, (void)argc, (void)argv
F(ask) {
  if (vm->nest > 1 && vm->nowait) return fail(vm, "io", E_ASK_HERE, "", "", "");
  if (argc && !vm->answer) {
    Buf b = {0};
    if (!show(vm, &b, argv[0], false)) { buf_free(&b); return false; }
    host_write(1, b.s, b.n);
    buf_free(&b);
  }
  Str *s = NULL;
  int r = host_ask(vm, &s);
  if (r < 0) { vm->suspend = true; vm->askargs = argc; return false; }
  if (!r) return fail(vm, "io", E_INPUT_END, "", "", "");
  RET(OBJ(s));
}
F(number) {
  NOARGS;
  double d;
  if (IS_NUM(argv[0])) RET(argv[0]);
  if (IS_STR(argv[0]) && parse_num(AS_STR(argv[0])->s, AS_STR(argv[0])->len, &d)) RET(num(d));
  Buf b = {0};
  if (!show(vm, &b, argv[0], true)) { buf_free(&b); return false; }
  fail(vm, "value", E_TO_NUMBER, b.s, "", "");
  buf_free(&b);
  return false;
}
F(text) { NOARGS; if (IS_STR(argv[0])) RET(argv[0]); Buf b = {0}; if (!show(vm, &b, argv[0], false)) { buf_free(&b); return false; } RET(OBJ(buf_str(vm, &b))); }
F(typeof) { NOARGS; const char *s = type_name(argv[0]); RET(OBJ(str_intern(vm, s, (int)strlen(s)))); }
F(count) {
  NOARGS;
  Value v = argv[0];
  if (IS_LIST(v)) RET(num(AS_LIST(v)->n));
  if (IS_STR(v)) RET(num(str_chars(AS_STR(v))));
  if (IS_MAP(v)) RET(num(AS_MAP(v)->live));
  if (IS_RANGE(v)) RET(num(range_count(AS_RANGE(v))));
  return fail(vm, "type", E_COUNT, type_name(v), "", "");
}
static bool put(VM *vm, int fd, Value v, bool line) { Buf b = {0}; bool ok = show(vm, &b, v, false); if (ok && line) buf_c(&b, '\n'); if (ok && b.n) host_write(fd, b.s, b.n); buf_free(&b); return ok; }
F(print) { /* the values with a space between them, then a new line */
  (void)out;
  Buf b = {0};
  for (int i = 0; i < argc; i++) {
    if (i) buf_c(&b, ' ');
    if (!show(vm, &b, argv[i], false)) { buf_free(&b); return false; }
  }
  buf_c(&b, '\n');
  host_write(1, b.s, b.n);
  buf_free(&b);
  RET(V_NULL);
}
F(write) { NOARGS; *out = V_NULL; return put(vm, 1, argv[0], false); }
F(warn) { NOARGS; *out = V_NULL; return put(vm, 2, argv[0], true); }
F(exit) { int c = argc && whole(argv[0]) ? in(argv[0]) : 0; if (argc && (!whole(argv[0]) || c < 0 || c > 255)) return fail(vm, "value", E_EXIT, "", "", ""); (void)out; vm->exiting = true; vm->exitcode = c; vm->err = V_NULL; return false; }
F(list) {
  NOARGS;
  Value v = argv[0];
  if (IS_RANGE(v)) return range_list(vm, v, out);
  if (IS_LIST(v)) RET(OBJ(copy(vm, AS_LIST(v))));
  if (IS_STR(v)) return t_chars(vm, v, 0, NULL, out);
  if (IS_MAP(v)) return m_list(vm, AS_MAP(v), 0, out);
  return fail(vm, "type", E_EACH, type_name(v), "", "");
}
static bool pick_extreme(VM *vm, int argc, Value *argv, int sign, Value *out) {
  if (argc == 1 && IS_LIST(argv[0])) return extreme(vm, AS_LIST(argv[0]), sign, out);
  Value best = argv[0];
  for (int i = 1; i < argc; i++) { int c; if (!order(vm, argv[i], best, &c)) return false; if (c * sign > 0) best = argv[i]; }
  RET(best);
}
F(min) { return pick_extreme(vm, argc, argv, -1, out); }
F(max) { return pick_extreme(vm, argc, argv, 1, out); }
F(reply) {
  if (!whole(argv[0]) || in(argv[0]) < 100 || in(argv[0]) > 599) return fail(vm, "value", E_STATUS, "", "", "");
  if (argc > 2 && !IS_MAP(argv[2])) return fail(vm, "type", E_ARG, "reply", "map", type_name(argv[2]));
  Reply *r = (Reply *)obj_new(vm, sizeof(Reply), O_REPLY);
  r->status = in(argv[0]);
  r->body = argc > 1 ? argv[1] : V_NULL;
  r->headers = argc > 2 ? argv[2] : V_NULL;
  RET(OBJ(r));
}

/* ---- math, random, time, json, bit ---- */
#define NUMARGS(name) if (!want(vm, name, "n", argc, argv)) return false
static bool checked(VM *vm, double d, Value *out) { if (d != d) return fail(vm, "math", E_NOT_A_NUMBER, "", "", ""); RET(num(d)); }
#define MATH1(name, op) F(name) { NUMARGS(#name); return checked(vm, host_math(op, as_num(argv[0]), 0), out); }
MATH1(sin, MF_SIN) MATH1(cos, MF_COS) MATH1(tan, MF_TAN) MATH1(asin, MF_ASIN) MATH1(acos, MF_ACOS) MATH1(atan, MF_ATAN) MATH1(exp, MF_EXP)
#define LOG(name, op) F(name) { NUMARGS(#name); if (as_num(argv[0]) <= 0) return fail(vm, "math", E_NOT_A_NUMBER, "", "", ""); return checked(vm, host_math(op, as_num(argv[0]), 0), out); }
LOG(log, MF_LOG) LOG(log2, MF_LOG2) LOG(log10, MF_LOG10)
F(atan2) { NUMARGS("atan2"); return checked(vm, host_math(MF_ATAN2, as_num(argv[0]), as_num(argv[1])), out); }
F(hypot) { NUMARGS("hypot"); double a = as_num(argv[0]), b = as_num(argv[1]); return checked(vm, __builtin_sqrt(a * a + b * b), out); }

static uint64_t next(VM *vm) { uint64_t z = (vm->rng += 0x9E3779B97F4A7C15ull); z = (z ^ z >> 30) * 0xBF58476D1CE4E5B9ull; z = (z ^ z >> 27) * 0x94D049BB133111EBull; return z ^ z >> 31; }
static double unit(VM *vm) { return (double)(next(vm) >> 11) / 9007199254740992.0; }
static double below(VM *vm, double n) { return __builtin_floor(unit(vm) * n); }
F(rnumber) { NOARGS; RET(num(unit(vm))); }
F(rint) {
  NOARGS;
  double a = as_num(argv[0]), b = as_num(argv[1]);
  if (!whole(argv[0]) || !whole(argv[1]) || a > b) return fail(vm, "value", E_RANDOM_INT, "", "", "");
  RET(num(a + below(vm, b - a + 1)));
}
F(rpick) { NOARGS; if (!want(vm, "pick", "l", argc, argv)) return false; List *l = AS_LIST(argv[0]); if (!l->n) return fail(vm, "index", E_EMPTY_LIST, "pick", "", ""); RET(l->v[(int)below(vm, l->n)]); }
F(rshuffle) { NOARGS; if (!want(vm, "shuffle", "l", argc, argv)) return false; List *l = copy(vm, AS_LIST(argv[0])); for (int i = l->n - 1; i > 0; i--) { int j = (int)below(vm, i + 1); Value t = l->v[i]; l->v[i] = l->v[j]; l->v[j] = t; } RET(OBJ(l)); }
F(rseed) { NOARGS; if (!want(vm, "seed", "n", argc, argv)) return false; vm->rng = (uint64_t)(int64_t)as_num(argv[0]); RET(V_NULL); }

F(now) { NOARGS; RET(num(__builtin_floor(host_now() * 1000) / 1000)); }
F(clock) { NOARGS; RET(num(host_clock())); }
static bool when_is(VM *vm, int argc, Value *argv, int d[7]) {
  NUMARGS("time");
  double t = argc ? as_num(argv[0]) : host_now();
  if (t < -6e10 || t > 2.5e11) return fail(vm, "value", E_TIME, "", "", "");
  host_date(t, false, d);
  return true;
}
F(date) {
  int d[7];
  static const char *const names[] = {"year", "month", "day", "hour", "minute", "second", "weekday"};
  if (!when_is(vm, argc, argv, d)) return false;
  Map *m = map_new(vm);
  for (int i = 0; i < 7; i++) map_sets(vm, m, names[i], num(d[i]));
  RET(OBJ(m));
}
F(timetext) {
  int d[7];
  if (!when_is(vm, argc, argv, d)) return false;
  Buf b = {0};
  static const char sep[] = "-- ::";
  for (int i = 0; i < 6; i++) {
    char t[24];
    int n = fmt_num(d[i], t);
    for (; n < (i ? 2 : 4); n++) buf_c(&b, '0');
    buf_s(&b, t);
    if (i < 5) buf_c(&b, sep[i]);
  }
  RET(OBJ(buf_str(vm, &b)));
}
F(jparse) { NOARGS; if (!want(vm, "json.parse", "s", argc, argv)) return false; return json_read(vm, AS_STR(argv[0])->s, AS_STR(argv[0])->len, out); }
F(jtext) {
  Buf b = {0};
  if (argc > 1 && !IS_BOOL(argv[1])) return fail(vm, "type", E_ARG, "json.text", "bool", type_name(argv[1]));
  if (!json_write(vm, &b, argv[0], argc > 1 && argv[1] == V_TRUE ? 1 : 0)) { buf_free(&b); return false; }
  RET(OBJ(buf_str(vm, &b)));
}
static bool bits(VM *vm, const char *name, int argc, Value *argv, int op, Value *out) {
  if (!want(vm, name, "n", argc, argv)) return false;
  double a = as_num(argv[0]), b = argc > 1 ? as_num(argv[1]) : 0;
  if (a != __builtin_floor(a) || b != __builtin_floor(b) || a < -2147483648.0 || a > 4294967295.0 || b < -2147483648.0 || b > 4294967295.0 || (op > 3 && (b < 0 || b > 31)))
    return fail(vm, "value", E_BITS, "", "", "");
  uint32_t x = (uint32_t)(int64_t)a, y = (uint32_t)(int64_t)b;
  RET(num(op == 0 ? x & y : op == 1 ? x | y : op == 2 ? x ^ y : op == 3 ? ~x : op == 4 ? x << y : x >> y));
}
F(band) { return bits(vm, "bit.and", argc, argv, 0, out); }
F(bor) { return bits(vm, "bit.or", argc, argv, 1, out); }
F(bxor) { return bits(vm, "bit.xor", argc, argv, 2, out); }
F(bnot) { return bits(vm, "bit.not", argc, argv, 3, out); }
F(bleft) { return bits(vm, "bit.left", argc, argv, 4, out); }
F(bright) { return bits(vm, "bit.right", argc, argv, 5, out); }

static Module *module_new(VM *vm, const char *name) {
  Module *m = (Module *)obj_new(vm, sizeof(Module), O_MODULE);
  m->name = str_c(vm, name);
  m->values = map_new(vm);
  map_sets(vm, vm->builtins, name, OBJ(m));
  return m;
}
typedef struct { const char *name; NativeFn fn; int min, max; } Fun;
static void fill(VM *vm, Map *m, const Fun *f) { for (; f->name; f++) map_sets(vm, m, f->name, OBJ(native_new(vm, f->name, f->fn, f->min, f->max))); }

void lib_init(VM *vm) {
  static const Method *const groups[] = {NUMBER, TEXT, LIST, MAP};
  nmids = 0;
  memset(METHODS, 0, sizeof METHODS);
  for (int g = 0; g < 4; g++)
    for (const Method *m = groups[g]; m->name; m++) {
      Str *s = str_intern(vm, m->name, (int)strlen(m->name));
      if (!s->o.mid) s->o.mid = (uint16_t)++nmids;
      METHODS[g][s->o.mid] = m;
    }
  static const Fun global[] = {
    {"ask", f_ask, 0, 1}, {"number", f_number, 1, 1}, {"text", f_text, 1, 1}, {"typeof", f_typeof, 1, 1}, {"count", f_count, 1, 1},
    {"print", f_print, 0, -1}, {"write", f_write, 1, 1}, {"warn", f_warn, 1, 1}, {"exit", f_exit, 0, 1}, {"list", f_list, 1, 1}, {"min", f_min, 1, -1},
    {"max", f_max, 1, -1}, {"reply", f_reply, 1, 3}, {0}};
  static const Fun math[] = {
    {"sin", f_sin, 1, 1}, {"cos", f_cos, 1, 1}, {"tan", f_tan, 1, 1}, {"asin", f_asin, 1, 1}, {"acos", f_acos, 1, 1}, {"atan", f_atan, 1, 1},
    {"atan2", f_atan2, 2, 2}, {"exp", f_exp, 1, 1}, {"log", f_log, 1, 1}, {"log2", f_log2, 1, 1}, {"log10", f_log10, 1, 1}, {"hypot", f_hypot, 2, 2}, {0}};
  static const Fun random_[] = {{"number", f_rnumber, 0, 0}, {"int", f_rint, 2, 2}, {"pick", f_rpick, 1, 1}, {"shuffle", f_rshuffle, 1, 1}, {"seed", f_rseed, 1, 1}, {0}};
  static const Fun time_[] = {{"now", f_now, 0, 0}, {"clock", f_clock, 0, 0}, {"date", f_date, 0, 1}, {"text", f_timetext, 0, 1}, {0}};
  static const Fun json[] = {{"parse", f_jparse, 1, 1}, {"text", f_jtext, 1, 2}, {0}};
  static const Fun bit[] = {{"and", f_band, 2, 2}, {"or", f_bor, 2, 2}, {"xor", f_bxor, 2, 2}, {"not", f_bnot, 1, 1}, {"left", f_bleft, 2, 2}, {"right", f_bright, 2, 2}, {0}};
  fill(vm, vm->builtins, global);
  Module *m = module_new(vm, "math");
  fill(vm, m->values, math);
  map_sets(vm, m->values, "pi", num(3.141592653589793));
  map_sets(vm, m->values, "e", num(2.718281828459045));
  fill(vm, module_new(vm, "random")->values, random_);
  fill(vm, module_new(vm, "time")->values, time_);
  fill(vm, module_new(vm, "json")->values, json);
  fill(vm, module_new(vm, "bit")->values, bit);
  host_library(vm);
}

/* ---- HTTP: matching routes and building replies, shared by the server and the browser playground ---- */
static int hex(int c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
static Value decode(VM *vm, const char *s, int n, bool plus) {
  Buf b = {0};
  for (int i = 0; i < n; i++) {
    if (s[i] == '%' && i + 2 < n && hex(s[i + 1]) >= 0 && hex(s[i + 2]) >= 0) { buf_c(&b, (char)(hex(s[i + 1]) * 16 + hex(s[i + 2]))); i += 2; }
    else buf_c(&b, plus && s[i] == '+' ? ' ' : s[i]);
  }
  if (!utf8_valid(b.s ? b.s : "", (int)b.n, NULL)) { buf_free(&b); return OBJ(str_new(vm, s, n)); }
  return OBJ(buf_str(vm, &b));
}
bool route_match(VM *vm, const char *p, const char *path, Map *params) {
  while (*p || *path) {
    if (*p == ':' ) {
      const char *a = ++p, *v = path;
      while (*p && *p != '/') p++;
      while (*path && *path != '/') path++;
      if (path == v) return false;
      map_set(vm, params, OBJ(str_intern(vm, a, (int)(p - a))), decode(vm, v, (int)(path - v), false));
    } else if (*p == '*' && !p[1]) { map_sets(vm, params, "rest", decode(vm, path, (int)strlen(path), false)); return true; }
    else if (*p != *path) return false;
    else { p++; path++; }
  }
  return true;
}
void url_query(VM *vm, const char *q, int n, Map *into) {
  for (int i = 0; i < n;) {
    int e = i, eq = -1;
    while (e < n && q[e] != '&') { if (q[e] == '=' && eq < 0) eq = e; e++; }
    if (e > i) {
      Value k = decode(vm, q + i, (eq < 0 ? e : eq) - i, true);
      map_set(vm, into, k, eq < 0 ? OBJ(str_c(vm, "")) : decode(vm, q + eq + 1, e - eq - 1, true));
    }
    i = e + 1;
  }
}
static void plain_error(Buf *b, const char *text) { buf_s(b, "{\"error\":\""); buf_s(b, text); buf_s(b, "\"}"); }

bool make_reply(VM *vm, Value v, int *status, Buf *body, const char **type, Map **headers) {
  *status = 200;
  *headers = NULL;
  if (IS_T(v, O_REPLY)) {
    Reply *r = (Reply *)AS_OBJ(v);
    *status = r->status;
    if (IS_MAP(r->headers)) *headers = AS_MAP(r->headers);
    v = r->body;
  } else if (IS_NULL(v)) *status = 204;
  *type = "text/plain; charset=utf-8";
  if (IS_NULL(v)) return true;
  if (IS_STR(v)) {
    const char *s = AS_STR(v)->s;
    while (space(*s)) s++;
    if (!strncmp(s, "<!doctype html", 14) || !strncmp(s, "<!DOCTYPE html", 14) || !strncmp(s, "<html", 5)) *type = "text/html; charset=utf-8";
    buf_add(body, AS_STR(v)->s, (size_t)AS_STR(v)->len);
    return true;
  }
  *type = "application/json; charset=utf-8";
  return json_write(vm, body, v, 0);
}

/* Runs the matching route. Returns false only when the program must stop. */
bool handle_request(VM *vm, List *routes, const char *method, const char *target, Map *headers,
                    const char *body, int nbody, int *status, Buf *out, const char **type, Map **outheaders) {
  const char *q = strchr(target, '?');
  int np = q ? (int)(q - target) : (int)strlen(target);
  Str *path = str_new(vm, target, np);
  const char *look = !strcmp(method, "HEAD") ? "GET" : method;
  bool other = false;
  *type = "application/json; charset=utf-8";
  *outheaders = NULL;
  Value *base = vm->sp;
  KEEP(OBJ(path));
  if (headers) KEEP(OBJ(headers));
  for (int i = 0; i < routes->n; i++) {
    List *r = AS_LIST(routes->v[i]);
    Map *params = map_new(vm);
    if (!route_match(vm, AS_STR(r->v[1])->s, path->s, params)) continue;
    if (strcmp(AS_STR(r->v[0])->s, look) && strcmp(AS_STR(r->v[0])->s, method)) { other = true; continue; }
    Map *req = map_new(vm), *query = map_new(vm);
    KEEP(OBJ(req));
    if (q) url_query(vm, q + 1, (int)strlen(q + 1), query);
    map_sets(vm, req, "method", text_of(vm, method));
    map_sets(vm, req, "path", OBJ(path));
    map_sets(vm, req, "params", OBJ(params));
    map_sets(vm, req, "query", OBJ(query));
    map_sets(vm, req, "headers", OBJ(headers ? headers : map_new(vm)));
    Value data = V_NULL, ct = headers ? map_gets(vm, headers, "content-type") : V_UNDEF;
    if (nbody) {
      if (!utf8_valid(body, nbody, NULL)) { *status = 400; plain_error(out, "body is not UTF-8"); vm->sp = base; return true; }
      if (IS_STR(ct) && strstr(AS_STR(ct)->s, "json")) {
        if (!json_read(vm, body, nbody, &data)) { *status = 400; vm->err = V_NULL; plain_error(out, "invalid JSON"); vm->sp = base; return true; }
      } else if (IS_STR(ct) && strstr(AS_STR(ct)->s, "x-www-form-urlencoded")) { Map *form = map_new(vm); url_query(vm, body, nbody, form); data = OBJ(form); }
      else data = OBJ(str_new(vm, body, nbody));
    }
    map_sets(vm, req, "body", data);
    Value arg = OBJ(req), v = V_NULL;
    bool ok = vm_call(vm, r->v[2], 1, &arg, &v);
    if (ok) { KEEP(v); ok = make_reply(vm, v, status, out, type, outheaders); }
    vm->sp = base;
    if (ok) return true;
    if (vm->exiting || vm->suspend) return false;
    out->n = 0;
    *status = 500;
    *outheaders = NULL;
    *type = "application/json; charset=utf-8";
    plain_error(out, "internal error");
    Buf e = {0};
    report_error(vm, &e, vm->err);
    host_write(2, e.s, e.n);
    buf_free(&e);
    vm->err = V_NULL;
    return true;
  }
  vm->sp = base;
  *status = other ? 405 : 404;
  plain_error(out, other ? "method not allowed" : "not found");
  return true;
}
