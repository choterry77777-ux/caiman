/* Caiman 3 - the bytecode interpreter. */
#include "caiman.h"

enum {
#define OP(x) OP_##x,
#include "ops.h"
#undef OP
  OP_COUNT_
};

/* ---- errors ---- */
void where_am_i(VM *vm, Error *e) {
  for (int i = vm->nframes - 1; i >= 0 && e->nat < 8; i--) {
    Frame *f = &vm->frames[i];
    Proto *p = f->fn->p;
    int at = (int)(f->ip - p->code) - 1;
    e->at[e->nat++] = (Where){p->unit, p->pos[at < 0 ? 0 : at], p->name};
  }
}
static Error *error_new(VM *vm, const char *kind, Str *message, Value value) {
  Error *e = (Error *)obj_new(vm, sizeof(Error), O_ERROR);
  e->kind = str_intern(vm, kind, (int)strlen(kind));
  e->message = message;
  e->value = value;
  where_am_i(vm, e);
  return e;
}
bool fail_str(VM *vm, const char *kind, Str *message) {
  vm->err = OBJ(error_new(vm, kind, message, V_NULL));
  return false;
}
bool fail(VM *vm, const char *kind, Msg id, const char *a, const char *b, const char *c) {
  Buf t = {0};
  msg_format(&t, id, a, b, c);
  return fail_str(vm, kind, buf_str(vm, &t));
}

static void place_line(Buf *b, Unit *u, int pos) {
  int line, col;
  char n[24];
  unit_place(u, pos, &line, &col);
  buf_s(b, u->name);
  buf_c(b, ':'); fmt_num(line, n); buf_s(b, n);
  buf_c(b, ':'); fmt_num(col, n); buf_s(b, n);
}
void report_diag(VM *vm, Buf *b) {
  place_line(b, vm->diag.unit, vm->diag.pos);
  buf_s(b, " - "); buf_s(b, msg_text(M_SYNTAX_ERROR)); buf_c(b, '\n');
  buf_s(b, vm->diag.message);
  print_place(b, vm->diag.unit, vm->diag.pos);
  buf_c(b, '\n');
}
void report_error(VM *vm, Buf *b, Value v) {
  (void)vm;
  Error *e = AS_ERROR(v);
  if (e->nat) { place_line(b, e->at[0].unit, e->at[0].pos); buf_s(b, " - "); }
  buf_s(b, msg_text(!strcmp(e->kind->s, "syntax") ? M_SYNTAX_ERROR : M_RUN_ERROR));
  buf_c(b, '\n');
  buf_s(b, e->message->s);
  if (e->nat) print_place(b, e->at[0].unit, e->at[0].pos);
  buf_c(b, '\n');
  for (int i = 0; i + 1 < e->nat; i++) {
    int line, col;
    if (i && e->at[i].fn == e->at[i - 1].fn && e->at[i].unit == e->at[i - 1].unit && e->at[i].pos == e->at[i - 1].pos) continue;
    char n[24];
    unit_place(e->at[i + 1].unit, e->at[i + 1].pos, &line, &col);
    fmt_num(line, n);
    buf_s(b, "  ");
    msg_format(b, M_CALLED_FROM, e->at[i].fn ? e->at[i].fn->s : "fun", e->at[i + 1].unit->name, n);
    buf_c(b, '\n');
  }
}

/* ---- calls ---- */
static Upvalue *capture(VM *vm, Value *at) {
  Upvalue **p = &vm->open;
  while (*p && (*p)->at > at) p = &(*p)->nextopen;
  if (*p && (*p)->at == at) return *p;
  Upvalue *u = (Upvalue *)obj_new(vm, sizeof(Upvalue), O_UPVALUE);
  u->at = at;
  u->closed = V_NULL;
  u->nextopen = *p;
  return *p = u;
}
static inline void close_from(VM *vm, Value *from) {
  while (vm->open && vm->open->at >= from) {
    Upvalue *u = vm->open;
    u->closed = *u->at;
    u->at = &u->closed;
    vm->open = u->nextopen;
  }
}
Closure *find_method(Kind *k, Str *name) {
  Value v = map_get(k->methods, OBJ(name));
  return v == V_UNDEF ? NULL : AS_CLOSURE(v);
}

static bool arity(VM *vm, const char *name, int min, int max, bool rest, int got) {
  char w[40], g[16], t[16];
  int n = fmt_num(min, w);
  if (rest) w[n++] = '+', w[n] = 0;
  else if (max != min) { w[n++] = '-'; fmt_num(max, t); strcpy(w + n, t); }
  fmt_num(got, g);
  return fail(vm, "type", E_ARITY, name, w, g);
}

/* Arguments are on the stack; slot 0 below them is the function or the receiver. */
static inline bool enter(VM *vm, Closure *c, int argc) {
  Proto *p = c->p;
  if (__builtin_expect(argc != p->max || p->rest, 0)) {
    if (argc < p->min || (argc > p->max && !p->rest)) return arity(vm, p->name ? p->name->s : "fun", p->min, p->max, p->rest, argc);
    List *rest = NULL;
    if (p->rest) {
      rest = list_new(vm, 0);
      for (int i = p->max; i < argc; i++) list_add(vm, rest, vm->sp[i - argc]);
      if (argc > p->max) { vm->sp -= argc - p->max; argc = p->max; }
    }
    if (vm->sp + (p->max - argc) + 1 > vm->limit) return fail(vm, "depth", E_DEPTH, "", "", "");
    for (; argc < p->max; argc++) *vm->sp++ = V_UNDEF;
    if (rest) { *vm->sp++ = OBJ(rest); argc++; }
  }
  if (__builtin_expect(vm->nframes >= FRAMES_MAX || vm->sp + p->maxstack > vm->limit, 0)) return fail(vm, "depth", E_DEPTH, "", "", "");
  Frame *f = &vm->frames[vm->nframes++];
  f->fn = c;
  f->ip = p->code;
  f->base = vm->sp - argc - 1;
  return true;
}

enum { CALL_FAIL, CALL_FRAME, CALL_DONE };
/* `out` is a pointer because C may read arguments before it makes the call that fills it. */
static bool native_result(VM *vm, int argc, bool ok, const Value *out) {
  if (!ok) return false;
  vm->sp -= argc + 1;
  *vm->sp++ = *out;
  return true;
}
static int start_call(VM *vm, int argc) {
  Value *slot = &vm->sp[-argc - 1], out = V_NULL;
  if (IS_OBJ(*slot)) switch (OBJ_TYPE(*slot)) {
    case O_CLOSURE: return enter(vm, AS_CLOSURE(*slot), argc) ? CALL_FRAME : CALL_FAIL;
    case O_NATIVE: {
      Native *n = (Native *)AS_OBJ(*slot);
      if (argc < n->min || (argc > n->max && n->max >= 0)) { arity(vm, n->name, n->min, n->max, n->max < 0, argc); return CALL_FAIL; }
      return native_result(vm, argc, n->fn(vm, argc, vm->sp - argc, &out), &out) ? CALL_DONE : CALL_FAIL;
    }
    case O_KIND: {
      Kind *k = AS_KIND(*slot);
      int nf = k->fields->used;
      Inst *x = (Inst *)obj_new(vm, sizeof(Inst) + sizeof(Value) * (size_t)nf, O_INST);
      x->kind = k; x->n = nf;
      for (int i = 0; i < nf; i++) x->f[i] = V_NULL;
      *slot = OBJ(x);
      return enter(vm, k->init, argc) ? CALL_FRAME : CALL_FAIL;
    }
    case O_BOUND: {
      Bound *b = (Bound *)AS_OBJ(*slot);
      *slot = b->self;
      if (b->fn != V_UNDEF) return enter(vm, AS_CLOSURE(b->fn), argc) ? CALL_FRAME : CALL_FAIL;
      return native_result(vm, argc, invoke_builtin(vm, b->self, b->method, argc, vm->sp - argc, &out), &out) ? CALL_DONE : CALL_FAIL;
    }
    default: break;
  }
  fail(vm, "type", E_NOT_CALLABLE, type_name(*slot), "", "");
  return CALL_FAIL;
}

static bool module_get(VM *vm, Module *m, Str *name, Value *out) {
  if (m->values) *out = map_get(m->values, OBJ(name));
  else {
    Value slot = m->names ? map_get(m->names, OBJ(name)) : V_UNDEF;
    *out = slot == V_UNDEF ? V_UNDEF : vm->globals[(int)as_num(slot)];
  }
  if (*out == V_UNDEF) return fail(vm, "name", E_MODULE_NAME, m->name->s, name->s, "");
  return true;
}

static int start_invoke(VM *vm, Str *name, int argc) {
  Value *slot = &vm->sp[-argc - 1], out = V_NULL;
  if (IS_OBJ(*slot)) switch (OBJ_TYPE(*slot)) {
    case O_INST: {
      Inst *x = AS_INST(*slot);
      Closure *c = find_method(x->kind, name);
      if (c) return enter(vm, c, argc) ? CALL_FRAME : CALL_FAIL;
      Value i = map_get(x->kind->fields, OBJ(name));
      if (i == V_UNDEF) { fail(vm, "name", E_NO_MEMBER, x->kind->name->s, name->s, ""); return CALL_FAIL; }
      *slot = x->f[(int)as_num(i)];
      return start_call(vm, argc);
    }
    case O_MAP: {
      Value v = map_get(AS_MAP(*slot), OBJ(name));
      if (v == V_UNDEF || !(IS_T(v, O_CLOSURE) || IS_T(v, O_NATIVE) || IS_T(v, O_BOUND) || IS_T(v, O_KIND))) break;
      *slot = v;
      return start_call(vm, argc);
    }
    case O_MODULE:
      if (!module_get(vm, (Module *)AS_OBJ(*slot), name, &out)) return CALL_FAIL;
      *slot = out;
      return start_call(vm, argc);
    default: break;
  }
  return native_result(vm, argc, invoke_builtin(vm, *slot, name, argc, vm->sp - argc, &out), &out) ? CALL_DONE : CALL_FAIL;
}

static int run(VM *vm, int base, Value *out);

static bool finish(VM *vm, int how, int base, Value *out) {
  bool ok = how != CALL_FAIL;
  if (how == CALL_DONE) *out = *--vm->sp;
  if (how == CALL_FRAME) ok = run(vm, base, out) == RUN_OK;
  return ok;
}
static bool guard(VM *vm, int argc) {
  if (vm->nest >= NEST_MAX || vm->sp + argc + 2 > vm->limit) return fail(vm, "depth", E_DEPTH, "", "", "");
  return true;
}
bool vm_call(VM *vm, Value fn, int argc, const Value *argv, Value *out) {
  if (!guard(vm, argc)) return false;
  Value *sp = vm->sp;
  int base = vm->nframes;
  *vm->sp++ = fn;
  for (int i = 0; i < argc; i++) *vm->sp++ = argv[i];
  vm->nest++;
  bool ok = finish(vm, start_call(vm, argc), base, out);
  vm->nest--;
  vm->sp = sp;
  return ok;
}
bool vm_method(VM *vm, Value self, Str *name, int argc, const Value *argv, Value *out) {
  if (!guard(vm, argc)) return false;
  Value *sp = vm->sp;
  int base = vm->nframes;
  *vm->sp++ = self;
  for (int i = 0; i < argc; i++) *vm->sp++ = argv[i];
  vm->nest++;
  bool ok = finish(vm, start_invoke(vm, name, argc), base, out);
  vm->nest--;
  vm->sp = sp;
  return ok;
}

/* ---- operators ---- */
static bool need_numbers(VM *vm, const char *op, Value a, Value b) {
  return fail(vm, "type", E_NEED_NUMBERS, op, type_name(a), type_name(b));
}
static bool add_values(VM *vm, Value a, Value b, Value *out) {
  if (IS_STR(a) && IS_STR(b)) {
    Str *x = AS_STR(a), *y = AS_STR(b);
    if ((size_t)x->len + (size_t)y->len > TEXT_MAX) return fail(vm, "memory", E_TEXT_BIG, "", "", "");
    Str *s = str_raw(vm, x->len + y->len);
    memcpy(s->s, x->s, (size_t)x->len);
    memcpy(s->s + x->len, y->s, (size_t)y->len);
    if (x->chars >= 0 && y->chars >= 0) s->chars = x->chars + y->chars;
    *out = OBJ(s);
    return true;
  }
  if (IS_LIST(a) && IS_LIST(b)) {
    List *x = AS_LIST(a), *y = AS_LIST(b), *l = list_new(vm, x->n + y->n);
    if (x->n) memcpy(l->v, x->v, sizeof(Value) * (size_t)x->n);
    if (y->n) memcpy(l->v + x->n, y->v, sizeof(Value) * (size_t)y->n);
    l->n = x->n + y->n;
    *out = OBJ(l);
    return true;
  }
  if (IS_MAP(a) && IS_MAP(b)) {
    Map *m = map_new(vm);
    for (int k = 0; k < 2; k++) {
      Map *x = AS_MAP(k ? b : a);
      for (int i = 0; i < x->used; i++) if (x->e[i].key != V_UNDEF) map_set(vm, m, x->e[i].key, x->e[i].val);
    }
    *out = OBJ(m);
    return true;
  }
  if (IS_STR(a) || IS_STR(b)) return fail(vm, "type", E_ADD_TEXT, type_name(IS_STR(a) ? b : a), "", "");
  return need_numbers(vm, "+", a, b);
}
static bool whole(double d) { return d == __builtin_floor(d) && d < 9e15 && d > -9e15; }
static bool arith(VM *vm, int op, Value x, Value y, Value *out) {
  static const char *const names[] = {"+", "-", "*", "/", "div", "%", "^"};
  if (!IS_NUM(x) || !IS_NUM(y)) return op == OP_ADD ? add_values(vm, x, y, out) : need_numbers(vm, names[op - OP_ADD], x, y);
  double a = as_num(x), b = as_num(y), r;
  switch (op) {
    case OP_ADD: r = a + b; break;
    case OP_SUB: r = a - b; break;
    case OP_MUL: r = a * b; break;
    case OP_POW: r = host_math(MF_POW, a, b); break;
    default:
      if (b == 0) return fail(vm, "math", E_ZERO, "", "", "");
      if (op == OP_DIV) { r = a / b; break; }
      if (whole(a) && whole(b)) {
        int64_t p = (int64_t)a, q = (int64_t)b, d = p / q, m = p % q;
        if (m && (m < 0) != (q < 0)) { d--; m += q; }
        r = op == OP_IDIV ? (double)d : (double)m;
      } else {
        r = host_math(MF_FMOD, a, b);
        if (r != 0 && (r < 0) != (b < 0)) r += b;
        if (op == OP_IDIV) r = __builtin_floor((a - r) / b + 0.5);
      }
  }
  if (r != r) return fail(vm, "math", E_NOT_A_NUMBER, "", "", "");
  *out = num(r);
  return true;
}
static bool compare(VM *vm, Value a, Value b, int *out) { /* -1, 0, 1 */
  if (IS_NUM(a) && IS_NUM(b)) { *out = as_num(a) < as_num(b) ? -1 : as_num(a) > as_num(b); return true; }
  if (IS_STR(a) && IS_STR(b)) {
    Str *x = AS_STR(a), *y = AS_STR(b);
    int r = memcmp(x->s, y->s, (size_t)(x->len < y->len ? x->len : y->len));
    *out = r < 0 ? -1 : r > 0 ? 1 : x->len < y->len ? -1 : x->len > y->len;
    return true;
  }
  return fail(vm, "type", E_COMPARE, type_name(a), type_name(b), "");
}
static bool find_bytes(const char *h, int n, const char *s, int m) {
  if (!m) return true;
  for (int i = 0; i + m <= n; i++) if (h[i] == s[0] && !memcmp(h + i, s, (size_t)m)) return true;
  return false;
}
bool contains(VM *vm, Value x, Value box, bool *out) {
  if (IS_LIST(box)) {
    *out = false;
    for (int i = 0; i < AS_LIST(box)->n && !*out; i++) *out = equal(x, AS_LIST(box)->v[i]);
    return true;
  }
  if (IS_STR(box) && IS_STR(x)) { *out = find_bytes(AS_STR(box)->s, AS_STR(box)->len, AS_STR(x)->s, AS_STR(x)->len); return true; }
  if (IS_MAP(box)) { *out = (IS_STR(x) || IS_NUM(x) || IS_BOOL(x)) && map_get(AS_MAP(box), x) != V_UNDEF; return true; }
  if (IS_RANGE(box)) {
    Range *r = AS_RANGE(box);
    *out = false;
    if (!IS_NUM(x)) return true;
    double v = as_num(x), lo = r->step > 0 ? r->lo : r->hi, hi = r->step > 0 ? r->hi : r->lo;
    if (v < lo || v > hi || (r->open && v == r->hi)) return true;
    if (r->step == 1) { *out = true; return true; }
    double k = (v - r->lo) / r->step;
    *out = k - __builtin_floor(k + 0.5) < 1e-9 && k - __builtin_floor(k + 0.5) > -1e-9;
    return true;
  }
  return fail(vm, "type", E_IN, type_name(box), "", "");
}
static bool relation(VM *vm, int tok, Value a, Value b, bool *out) {
  int c = 0;
  switch (tok) {
    case T_EQ: *out = equal(a, b); return true;
    case T_NE: *out = !equal(a, b); return true;
    case K_IN: return contains(vm, a, b, out);
    case T_NIN: if (!contains(vm, a, b, out)) return false; *out = !*out; return true;
    case K_IS: {
      if (!IS_T(b, O_KIND)) return fail(vm, "type", E_IS, type_name(b), "", "");
      Kind *k = IS_T(a, O_INST) ? AS_INST(a)->kind : NULL;
      while (k && k != AS_KIND(b)) k = k->parent;
      *out = k != NULL;
      return true;
    }
    default:
      if (!compare(vm, a, b, &c)) return false;
      *out = tok == T_LT ? c < 0 : tok == T_LE ? c <= 0 : tok == T_GT ? c > 0 : c >= 0;
      return true;
  }
}

/* ---- fields ---- */
static Value bind(VM *vm, Value self, Str *name, Value fn) {
  Bound *b = (Bound *)obj_new(vm, sizeof(Bound), O_BOUND);
  b->self = self; b->method = name; b->fn = fn;
  return OBJ(b);
}
static bool get_field(VM *vm, Value v, Str *name, Cache *c, Value *out) {
  if (IS_OBJ(v)) switch (OBJ_TYPE(v)) {
    case O_INST: {
      Inst *x = AS_INST(v);
      Value i = map_get(x->kind->fields, OBJ(name));
      if (i != V_UNDEF) {
        if (c) { c->kind = x->kind->id; c->slot = (int)as_num(i); }
        *out = x->f[(int)as_num(i)];
        return true;
      }
      Closure *m = find_method(x->kind, name);
      if (m) { *out = bind(vm, v, name, OBJ(m)); return true; }
      return fail(vm, "name", E_NO_MEMBER, x->kind->name->s, name->s, "");
    }
    case O_MAP: *out = map_get(AS_MAP(v), OBJ(name)); if (*out == V_UNDEF) *out = V_NULL; return true;
    case O_MODULE: return module_get(vm, (Module *)AS_OBJ(v), name, out);
    case O_ERROR: {
      Error *e = AS_ERROR(v);
      int line = 0, col = 0;
      if (e->nat) unit_place(e->at[0].unit, e->at[0].pos, &line, &col);
      if (!strcmp(name->s, "message")) *out = OBJ(e->message);
      else if (!strcmp(name->s, "kind")) *out = OBJ(e->kind);
      else if (!strcmp(name->s, "value")) *out = e->value;
      else if (!strcmp(name->s, "line")) *out = num(line);
      else if (!strcmp(name->s, "file")) *out = e->nat ? OBJ(str_c(vm, e->at[0].unit->name)) : V_NULL;
      else break;
      return true;
    }
    default: break;
  }
  if (IS_NULL(v)) return fail(vm, "null", E_NULL_FIELD, name->s, "", "");
  if (!strcmp(name->s, "length") || !strcmp(name->s, "size") || !strcmp(name->s, "len")) return fail(vm, "name", E_USE_COUNT, name->s, "", "");
  if (has_builtin(v, name)) return fail(vm, "type", E_METHOD_CALL, name->s, "", "");
  return fail(vm, "name", E_NO_MEMBER, type_name(v), name->s, "");
}
static bool set_field(VM *vm, Value obj, Str *name, Value v, Cache *c) {
  if (IS_MAP(obj)) { map_set(vm, AS_MAP(obj), OBJ(name), v); return true; }
  if (IS_T(obj, O_INST)) {
    Inst *x = AS_INST(obj);
    Value i = map_get(x->kind->fields, OBJ(name));
    if (i == V_UNDEF) return fail(vm, "name", E_NO_FIELD, x->kind->name->s, name->s, "");
    if (c) { c->kind = x->kind->id; c->slot = (int)as_num(i); }
    x->f[(int)as_num(i)] = v;
    return true;
  }
  if (IS_NULL(obj)) return fail(vm, "null", E_NULL_FIELD, name->s, "", "");
  return fail(vm, "type", E_SET_FIELD, type_name(obj), name->s, "");
}

/* Loops work on a snapshot, so changing the collection inside the loop is safe. */
static bool iter_start(VM *vm, Value v, bool two, Value *out) {
  if (IS_RANGE(v) || (IS_STR(v) && !two)) { *out = v; return true; }
  if (IS_LIST(v)) {
    List *l = AS_LIST(v), *c = list_new(vm, l->n);
    if (l->n) memcpy(c->v, l->v, sizeof(Value) * (size_t)l->n);
    c->n = l->n;
    *out = OBJ(c);
    return true;
  }
  if (IS_MAP(v)) {
    Map *m = AS_MAP(v);
    List *c = list_new(vm, m->live * (two ? 2 : 1));
    for (int i = 0; i < m->used; i++) if (m->e[i].key != V_UNDEF) { list_add(vm, c, m->e[i].key); if (two) list_add(vm, c, m->e[i].val); }
    c->o.mid = two;
    *out = OBJ(c);
    return true;
  }
  if (IS_STR(v)) {
    Str *s = AS_STR(v);
    List *c = list_new(vm, 0);
    uint32_t cp;
    for (int i = 0; i < s->len;) { int w = utf8_decode(s->s + i, s->len - i, &cp); if (w < 1) w = 1; list_add(vm, c, OBJ(str_new(vm, s->s + i, w))); i += w; }
    *out = OBJ(c);
    return true;
  }
  return fail(vm, "type", IS_NUM(v) ? E_EACH_NUMBER : E_EACH, type_name(v), "", "");
}

static bool raise(VM *vm, Value v) {
  if (IS_T(v, O_ERROR)) { vm->err = v; return false; }
  Buf b = {0};
  if (!show(vm, &b, v, false)) { buf_free(&b); return false; }
  vm->err = OBJ(error_new(vm, "fail", buf_str(vm, &b), IS_STR(v) ? V_NULL : v));
  return false;
}

static bool check_failed(VM *vm, int op, Value *v) {
  Buf l = {0}, r = {0}, m = {0};
  bool ok = show(vm, &l, v[0], true) && (!op || show(vm, &r, v[1], true)) && (IS_NULL(v[2]) || show(vm, &m, v[2], false));
  if (ok) {
    Buf t = {0};
    if (m.n) { buf_s(&t, m.s); buf_c(&t, '\n'); }
    msg_format(&t, op ? E_CHECK_PAIR : E_CHECK, l.s, r.s, "");
    fail_str(vm, "check", buf_str(vm, &t));
  }
  buf_free(&l); buf_free(&r); buf_free(&m);
  return false;
}

static bool heap_full(VM *vm) { return fail(vm, "memory", E_MEMORY, "", "", ""); }

/* ---- the loop ---- */
#define SAVE() (f->ip = ip, vm->sp = sp)
#define LOAD() (f = &vm->frames[vm->nframes - 1], ip = f->ip, bp = f->base, k = f->fn->p->k)
#ifdef CAIMAN_FUZZ /* lets tests/fuzz_run.c stop endless programs */
int g_steps;
#define STEP() do { if (g_steps && !--g_steps) { SAVE(); vm->exiting = true; goto error; } } while (0)
#else
#define STEP() do { } while (0)
#endif
#define SAFE() do { STEP(); if (__builtin_expect(vm->bytes > vm->nextgc || vm->stress, 0)) { SAVE(); gc(vm); if (vm->bytes > vm->heapmax && !heap_full(vm)) goto error; } } while (0)
#define FAILED() do { SAVE(); goto error; } while (0)
#define TRYV(e) do { SAVE(); if (!(e)) goto error; } while (0)
#define A (w >> 8)
#define NUMS(a, b) (IS_NUM(a) && IS_NUM(b))
#ifdef __wasm__
#define CASE(x) case OP_##x:
#define NEXT goto next
#else
#define CASE(x) L_##x:
#define NEXT do { w = *ip++; goto *labels[w & 0xFF]; } while (0)
#endif

static int run(VM *vm, int base, Value *out) {
#ifndef __wasm__
  static const void *const labels[] = {
#define OP(x) &&L_##x,
#include "ops.h"
#undef OP
  };
#endif
  Frame *f;
  uint32_t *ip, w;
  Value *bp, *sp = vm->sp, *k;
  int how;
  LOAD();
#ifdef __wasm__
next:
  w = *ip++;
  switch (w & 0xFF) {
#else
  NEXT;
#endif
  CASE(CONST) *sp++ = k[A]; NEXT;
  CASE(INT) *sp++ = num((double)((int32_t)A - 0x800000)); NEXT;
  CASE(NULLV) *sp++ = V_NULL; NEXT;
  CASE(TRUEV) *sp++ = V_TRUE; NEXT;
  CASE(FALSEV) *sp++ = V_FALSE; NEXT;
  CASE(POP) sp -= A; NEXT;
  CASE(CLOSE) sp -= A; close_from(vm, sp); NEXT;
  CASE(SLIDE) sp[-1 - (int)A] = sp[-1]; sp -= A; NEXT;
  CASE(DUP) sp[0] = sp[-1]; sp++; NEXT;
  CASE(DUP2) sp[0] = sp[-2]; sp[1] = sp[-1]; sp += 2; NEXT;
  CASE(GETL) *sp++ = bp[A]; NEXT;
  CASE(SETL) bp[A] = *--sp; NEXT;
  CASE(GETU) *sp++ = *f->fn->ups[A]->at; NEXT;
  CASE(SETU) *f->fn->ups[A]->at = *--sp; NEXT;
  CASE(GETG) {
    Value v = vm->globals[A];
    if (__builtin_expect(v == V_UNDEF, 0)) { SAVE(); fail(vm, "name", E_NOT_YET, AS_STR(k[*ip])->s, "", ""); goto error; }
    ip++;
    *sp++ = v;
    NEXT;
  }
  CASE(SETG)
    if (__builtin_expect(vm->globals[A] == V_UNDEF, 0)) { SAVE(); fail(vm, "name", E_NOT_YET, AS_STR(k[*ip])->s, "", ""); goto error; }
    ip++;
    vm->globals[A] = *--sp;
    NEXT;
  CASE(DEFG) vm->globals[A] = *--sp; NEXT;

  CASE(ADD) {
    Value a = sp[-2], b = sp[-1];
    if (NUMS(a, b)) { sp--; sp[-1] = num(as_num(a) + as_num(b)); NEXT; }
    Value r;
    TRYV(add_values(vm, a, b, &r));
    sp[-2] = r; sp--;
    SAFE();
    NEXT;
  }
#define ARITH(NAME, EXPR) CASE(NAME) { \
    Value a = sp[-2], b = sp[-1]; \
    if (NUMS(a, b)) { double x = as_num(a), y = as_num(b); sp--; sp[-1] = num(EXPR); NEXT; } \
    TRYV(arith(vm, OP_##NAME, a, b, &sp[-2])); sp--; NEXT; }
  ARITH(SUB, x - y)
  ARITH(MUL, x * y)
#define SLOW(NAME) CASE(NAME) TRYV(arith(vm, OP_##NAME, sp[-2], sp[-1], &sp[-2])); sp--; NEXT;
  CASE(DIV) {
    Value a = sp[-2], b = sp[-1];
    if (NUMS(a, b) && as_num(b) != 0) { sp--; sp[-1] = num(as_num(a) / as_num(b)); NEXT; }
    TRYV(arith(vm, OP_DIV, a, b, &sp[-2])); sp--; NEXT;
  }
  SLOW(IDIV)
  CASE(MOD) {
    Value a = sp[-2], b = sp[-1];
    if (NUMS(a, b)) {
      double x = as_num(a), y = as_num(b);
      if (x >= 0 && y > 0 && x < 2147483648.0 && y < 2147483648.0) {
        uint32_t p = (uint32_t)x, q = (uint32_t)y;
        if ((double)p == x && (double)q == y) { sp--; sp[-1] = num((double)(p % q)); NEXT; }
      }
    }
    TRYV(arith(vm, OP_MOD, a, b, &sp[-2])); sp--; NEXT;
  }
  SLOW(POW)
  CASE(NEG)
    if (!IS_NUM(sp[-1])) { SAVE(); fail(vm, "type", E_NEED_NUMBER, "-", type_name(sp[-1]), ""); goto error; }
    sp[-1] = num(-as_num(sp[-1]));
    NEXT;
  CASE(NOT)
    if (!IS_BOOL(sp[-1])) { SAVE(); fail(vm, "type", E_NEED_BOOL, type_name(sp[-1]), "", ""); goto error; }
    sp[-1] ^= 1;
    NEXT;
  CASE(ADDI) {
    double d = (double)((int32_t)A - 0x800000);
    if (__builtin_expect(!IS_NUM(sp[-1]), 0)) {
      SAVE();
      if (IS_STR(sp[-1])) fail(vm, "type", E_ADD_TEXT, "number", "", ""); else need_numbers(vm, d < 0 ? "-" : "+", sp[-1], num(d));
      goto error;
    }
    sp[-1] = num(as_num(sp[-1]) + d);
    NEXT;
  }
  CASE(EQ) sp--; sp[-1] = BOOL(equal(sp[-1], sp[0])); NEXT;
  CASE(NE) sp--; sp[-1] = BOOL(!equal(sp[-1], sp[0])); NEXT;
#define COMPARE(NAME, OPR) CASE(NAME) { \
    Value a = sp[-2], b = sp[-1]; int c; \
    if (NUMS(a, b)) { sp--; sp[-1] = BOOL(as_num(a) OPR as_num(b)); NEXT; } \
    TRYV(compare(vm, a, b, &c)); sp--; sp[-1] = BOOL(c OPR 0); NEXT; }
  COMPARE(LT, <)
  COMPARE(LE, <=)
  COMPARE(GT, >)
  COMPARE(GE, >=)
#define RELATION(NAME, TOK) CASE(NAME) { bool r; TRYV(relation(vm, TOK, sp[-2], sp[-1], &r)); sp--; sp[-1] = BOOL(r); NEXT; }
  RELATION(IN, K_IN)
  RELATION(NIN, T_NIN)
  RELATION(IS, K_IS)

  CASE(JUMP) ip += A; NEXT;
  CASE(LOOP) ip -= A; SAFE(); NEXT;
  CASE(JF) {
    Value v = sp[-1];
    if (__builtin_expect(!IS_BOOL(v), 0)) { SAVE(); fail(vm, "type", E_NEED_BOOL, type_name(v), "", ""); goto error; }
    sp--;
    if (v == V_FALSE) ip += A;
    NEXT;
  }
#define CJUMP(NAME, OPR) CASE(NAME) { \
    Value a = sp[-2], b = sp[-1]; int c; \
    if (NUMS(a, b)) { sp -= 2; if (!(as_num(a) OPR as_num(b))) ip += A; NEXT; } \
    TRYV(compare(vm, a, b, &c)); sp -= 2; if (!(c OPR 0)) ip += A; NEXT; }
  CJUMP(JNLT, <)
  CJUMP(JNLE, <=)
  CJUMP(JNGT, >)
  CJUMP(JNGE, >=)
  CASE(JNEQ) sp -= 2; if (!equal(sp[0], sp[1])) ip += A; NEXT;
  CASE(JEQ) sp -= 2; if (equal(sp[0], sp[1])) ip += A; NEXT;
  CASE(ANDJ) CASE(ORJ) {
    Value v = sp[-1];
    if (!IS_BOOL(v)) { SAVE(); fail(vm, "type", E_NEED_BOOL, type_name(v), "", ""); goto error; }
    if (v == ((w & 0xFF) == OP_ANDJ ? V_FALSE : V_TRUE)) ip += A; else sp--;
    NEXT;
  }
  CASE(BOOLV)
    if (!IS_BOOL(sp[-1])) { SAVE(); fail(vm, "type", E_NEED_BOOL, type_name(sp[-1]), "", ""); goto error; }
    NEXT;
  CASE(QQJ) if (IS_NULL(sp[-1])) sp--; else ip += A; NEXT;
  CASE(NULLJ) if (IS_NULL(sp[-1])) ip += A; NEXT;

  CASE(RANGE) {
    Value step = A & 2 ? *--sp : num(1), hi = sp[-1], lo = sp[-2];
    if (!IS_NUM(lo) || !IS_NUM(hi) || !IS_NUM(step)) { SAVE(); fail(vm, "type", E_RANGE, type_name(IS_NUM(lo) ? IS_NUM(hi) ? step : hi : lo), "", ""); goto error; }
    if (as_num(step) == 0) { SAVE(); fail(vm, "value", E_STEP, "", "", ""); goto error; }
    sp--;
    sp[-1] = OBJ(range_new(vm, as_num(lo), as_num(hi), as_num(step), A & 1));
    NEXT;
  }
  CASE(LIST) {
    int n = (int)A;
    List *l = list_new(vm, n);
    if (n) memcpy(l->v, sp - n, sizeof(Value) * (size_t)n);
    l->n = n;
    sp -= n;
    *sp++ = OBJ(l);
    NEXT;
  }
  CASE(LISTADD) sp--; list_add(vm, AS_LIST(sp[-1]), sp[0]); NEXT;
  CASE(LISTEXT) {
    Value v = sp[-1], it;
    if (!IS_LIST(v) && !IS_RANGE(v) && !IS_STR(v)) { SAVE(); fail(vm, "type", E_SPREAD, type_name(v), "", ""); goto error; }
    TRYV(iter_start(vm, v, true, &it));
    List *to = AS_LIST(sp[-2]);
    if (IS_RANGE(v)) {
      Range *r = AS_RANGE(v);
      double n = range_count(r);
      if (n > 5e7) { SAVE(); fail(vm, "memory", E_LIST_BIG, "", "", ""); goto error; }
      for (int i = 0; i < (int)n; i++) list_add(vm, to, num(r->lo + i * r->step));
    } else for (int i = 0; i < AS_LIST(it)->n; i++) list_add(vm, to, AS_LIST(it)->v[i]);
    sp--;
    NEXT;
  }
  CASE(LISTPUT) sp--; list_add(vm, AS_LIST(bp[A]), *sp); NEXT;
  CASE(MAP) *sp++ = OBJ(map_new(vm)); NEXT;
  CASE(MAPSET)
    if (!IS_STR(sp[-2]) && !IS_NUM(sp[-2]) && !IS_BOOL(sp[-2])) { SAVE(); fail(vm, "type", E_KEY, type_name(sp[-2]), "", ""); goto error; }
    map_set(vm, AS_MAP(sp[-3]), sp[-2], sp[-1]);
    sp -= 2;
    NEXT;
  CASE(MAPEXT) {
    if (!IS_MAP(sp[-1])) { SAVE(); fail(vm, "type", E_SPREAD, type_name(sp[-1]), "", ""); goto error; }
    Map *from = AS_MAP(sp[-1]), *to = AS_MAP(sp[-2]);
    for (int i = 0; i < from->used; i++) if (from->e[i].key != V_UNDEF) map_set(vm, to, from->e[i].key, from->e[i].val);
    sp--;
    NEXT;
  }
  CASE(INTERP) {
    int n = (int)A;
    Buf b = {0};
    SAVE();
    for (int i = -n; i < 0; i++) if (!show(vm, &b, sp[i], false)) { buf_free(&b); goto error; }
    if (b.n > TEXT_MAX) { buf_free(&b); fail(vm, "memory", E_TEXT_BIG, "", "", ""); goto error; }
    sp -= n;
    *sp++ = OBJ(buf_str(vm, &b));
    SAFE();
    NEXT;
  }

  CASE(INDEX) {
    Value a = sp[-2], b = sp[-1];
    if (IS_LIST(a) && IS_NUM(b)) {
      double d = as_num(b);
      if (d >= 0 && d < AS_LIST(a)->n && d == (double)(int)d) { sp--; sp[-1] = AS_LIST(a)->v[(int)d]; NEXT; }
    }
    Value r;
    TRYV(index_get(vm, a, b, &r));
    sp--;
    sp[-1] = r;
    NEXT;
  }
  CASE(INDEXQ) { /* the left side of ??: null for a position outside a list or text */
    Value a = sp[-2], b = sp[-1], r = V_NULL;
    double d = IS_NUM(b) ? as_num(b) : 0, n = IS_LIST(a) ? AS_LIST(a)->n : IS_STR(a) ? str_chars(AS_STR(a)) : -1;
    if (n < 0 || !IS_NUM(b) || d != __builtin_floor(d) || (d >= -n && d < n)) TRYV(index_get(vm, a, b, &r));
    sp--;
    sp[-1] = r;
    NEXT;
  }
  CASE(SETI) TRYV(index_set(vm, sp[-3], sp[-2], sp[-1])); sp -= 3; NEXT;
  CASE(GETP) {
    Value v = sp[-1];
    Cache *c = &f->fn->p->cache[*ip++];
    if (IS_T(v, O_INST) && AS_INST(v)->kind->id == c->kind) { sp[-1] = AS_INST(v)->f[c->slot]; NEXT; }
    Value r;
    TRYV(get_field(vm, v, AS_STR(k[A]), c, &r));
    sp[-1] = r;
    NEXT;
  }
  CASE(SETP) {
    Value v = sp[-2];
    Cache *c = &f->fn->p->cache[*ip++];
    if (IS_T(v, O_INST) && AS_INST(v)->kind->id == c->kind) { AS_INST(v)->f[c->slot] = sp[-1]; sp -= 2; NEXT; }
    TRYV(set_field(vm, v, AS_STR(k[A]), sp[-1], c));
    sp -= 2;
    NEXT;
  }
  CASE(GETM) {
    Value v = sp[-1], r = V_UNDEF;
    Str *name = AS_STR(k[A]);
    if (IS_MAP(v)) r = map_get(AS_MAP(v), OBJ(name));
    if (r == V_UNDEF && !IS_MAP(v) && !has_builtin(v, name)) TRYV(get_field(vm, v, name, NULL, &r));
    sp[-1] = r == V_UNDEF ? bind(vm, v, name, V_UNDEF) : r;
    NEXT;
  }

  CASE(CALL) {
    SAFE();
    SAVE();
    Value v = sp[-(int)A - 1];
    if (IS_T(v, O_CLOSURE)) { if (!enter(vm, AS_CLOSURE(v), (int)A)) goto error; sp = vm->sp; LOAD(); NEXT; }
    how = start_call(vm, (int)A);
    goto called;
  }
  CASE(CALLL) {
    SAFE();
    List *l = AS_LIST(*--sp);
    if (l->n > 250) { SAVE(); fail(vm, "type", E_MANY_ARGS, "", "", ""); goto error; }
    if (sp + l->n > vm->limit) { SAVE(); fail(vm, "depth", E_DEPTH, "", "", ""); goto error; }
    int n = l->n;
    memcpy(sp, l->v, sizeof(Value) * (size_t)n);
    sp += n;
    SAVE();
    how = start_call(vm, n);
    goto called;
  }
  CASE(INVOKE) {
    SAFE();
    int argc = (int)ip[0];
    ip += 2;
    SAVE();
    Value v = sp[-argc - 1];
    if (IS_T(v, O_INST)) {
      Closure *c = find_method(AS_INST(v)->kind, AS_STR(k[A]));
      if (c) { if (!enter(vm, c, argc)) goto error; sp = vm->sp; LOAD(); NEXT; }
    }
    how = start_invoke(vm, AS_STR(k[A]), argc);
    goto called;
  }
  CASE(BASE) {
    int argc = (int)*ip++;
    SAVE();
    Kind *up = f->fn->home ? f->fn->home->parent : NULL;
    Closure *c = up ? find_method(up, AS_STR(k[A])) : NULL;
    if (!c) { fail(vm, "name", E_NO_BASE, AS_STR(k[A])->s, "", ""); goto error; }
    if (!enter(vm, c, argc)) goto error;
    sp = vm->sp; LOAD(); NEXT;
  }
  CASE(BASEINIT)
    SAVE();
    if (!enter(vm, f->fn->home->parent->init, (int)A)) goto error;
    sp = vm->sp; LOAD(); NEXT;
  CASE(CLOSURE) {
    Proto *p = (Proto *)AS_OBJ(k[A]);
    Closure *c = (Closure *)obj_new(vm, sizeof(Closure) + sizeof(Upvalue *) * (size_t)p->nups, O_CLOSURE);
    c->p = p; c->home = f->fn->home; c->nups = p->nups;
    for (int i = 0; i < p->nups; i++) { uint32_t u = *ip++; c->ups[i] = u & 1 ? capture(vm, bp + (u >> 1)) : f->fn->ups[u >> 1]; }
    *sp++ = OBJ(c);
    NEXT;
  }
  CASE(RET) {
    Value r = sp[-1];
    if (vm->open) close_from(vm, bp);
    sp = bp;
    if (--vm->nframes == base) { vm->sp = sp; *out = r; return RUN_OK; }
    *sp++ = r;
    LOAD();
    NEXT;
  }
  CASE(DEFAULT) if (bp[A] == V_UNDEF) ip++; NEXT;

  CASE(KIND) {
    Value up = sp[-1];
    if (!IS_NULL(up) && !IS_T(up, O_KIND)) { SAVE(); fail(vm, "type", E_KIND_FROM, "", "", ""); goto error; }
    Kind *x = (Kind *)obj_new(vm, sizeof(Kind), O_KIND);
    x->name = AS_STR(k[A]);
    x->id = ++vm->kindid;
    x->fields = map_new(vm);
    x->methods = map_new(vm);
    if (IS_T(up, O_KIND)) {
      x->parent = AS_KIND(up);
      for (int i = 0; i < x->parent->fields->used; i++) map_set(vm, x->fields, x->parent->fields->e[i].key, x->parent->fields->e[i].val);
      for (int i = 0; i < x->parent->methods->used; i++) map_set(vm, x->methods, x->parent->methods->e[i].key, x->parent->methods->e[i].val);
    }
    sp[-1] = OBJ(x);
    NEXT;
  }
  CASE(FIELD) {
    Map *m = AS_KIND(sp[-1])->fields;
    if (map_get(m, k[A]) == V_UNDEF) map_set(vm, m, k[A], num(m->live));
    NEXT;
  }
  CASE(METHOD) sp--; AS_CLOSURE(*sp)->home = AS_KIND(sp[-1]); map_set(vm, AS_KIND(sp[-1])->methods, k[A], *sp); NEXT;
  CASE(KINIT) sp--; AS_CLOSURE(*sp)->home = AS_KIND(sp[-1]); AS_KIND(sp[-1])->init = AS_CLOSURE(*sp); NEXT;
  CASE(INITF) { /* a parameter becomes a field unless the parent already filled one with that name */
    Kind *up = f->fn->home->parent;
    sp--;
    if (!up || map_get(up->fields, k[A]) == V_UNDEF) TRYV(set_field(vm, bp[0], AS_STR(k[A]), *sp, NULL));
    NEXT;
  }

  CASE(SHOW) {
    sp--;
    if (!IS_NULL(*sp)) {
      Buf b = {0};
      SAVE();
      vm->sp++;
      if (!show(vm, &b, *sp, true)) { buf_free(&b); goto error; }
      buf_c(&b, '\n');
      host_write(1, b.s, b.n);
      buf_free(&b);
    }
    NEXT;
  }
  CASE(ITER) TRYV(iter_start(vm, sp[-1], A, &sp[-1])); *sp++ = num(0); NEXT;
  CASE(NEXT) {
    int vars = (int)*ip++;
    Value it = sp[-2];
    double i = as_num(sp[-1]);
    if (IS_LIST(it)) {
      List *l = AS_LIST(it);
      int at = (int)i;
      if (l->o.mid) {
        if (at * 2 >= l->n) { ip += A - 1; NEXT; }
        sp[0] = l->v[at * 2]; sp[1] = l->v[at * 2 + 1];
      } else {
        if (at >= l->n) { ip += A - 1; NEXT; }
        sp[0] = l->v[at]; sp[1] = num(i);
      }
    } else if (IS_RANGE(it)) {
      Range *r = AS_RANGE(it);
      double v = r->lo + i * r->step, d = (r->hi - v) * (r->step > 0 ? 1 : -1);
      if (r->open ? d <= 1e-12 : d < -1e-12) { ip += A - 1; NEXT; }
      sp[0] = num(v); sp[1] = num(i);
    } else {
      Str *s = AS_STR(it);
      int at = (int)i, n = 1;
      if (at >= s->len) { ip += A - 1; NEXT; }
      while (at + n < s->len && ((unsigned char)s->s[at + n] & 0xC0) == 0x80) n++;
      sp[0] = OBJ(str_new(vm, s->s + at, n));
      i += n - 1;
    }
    sp[-1] = num(i + 1);
    sp += vars;
    NEXT;
  }
  CASE(COUNT) {
    double n = IS_NUM(sp[-1]) ? as_num(sp[-1]) : -1;
    if (n < 0 || n != __builtin_floor(n)) { Buf b = {0}; SAVE(); show(vm, &b, sp[-1], true); fail(vm, "value", E_REPEAT, b.s, "", ""); buf_free(&b); goto error; }
    *sp++ = num(-1);
    NEXT;
  }
  CASE(NEXTN) {
    double i = as_num(sp[-1]) + 1;
    if (i >= as_num(sp[-2])) { ip += A; NEXT; }
    sp[-1] = num(i);
    *sp++ = num(i);
    NEXT;
  }

  CASE(TRY)
    if (vm->nhandlers == vm->caphandlers) {
      vm->caphandlers = vm->caphandlers ? vm->caphandlers * 2 : 32;
      vm->handlers = xrealloc(vm->handlers, sizeof(Handler) * (size_t)vm->caphandlers);
    }
    vm->handlers[vm->nhandlers++] = (Handler){vm->nframes, ip + A, sp};
    NEXT;
  CASE(ENDTRY) vm->nhandlers--; NEXT;
  CASE(FAIL) CASE(RETHROW) SAVE(); raise(vm, sp[-1]); goto error;
  CASE(CHECK) {
    bool ok;
    int op = (int)A;
    if (op) TRYV(relation(vm, op, sp[-3], sp[-2], &ok));
    else {
      if (!IS_BOOL(sp[-3])) { SAVE(); fail(vm, "type", E_NEED_BOOL, type_name(sp[-3]), "", ""); goto error; }
      ok = sp[-3] == V_TRUE;
    }
    if (!ok) { SAVE(); check_failed(vm, op, sp - 3); goto error; }
    sp -= 3;
    NEXT;
  }
  CASE(DESTL) {
    Value v = sp[-1];
    char a[24], b[24];
    if (!IS_LIST(v)) { SAVE(); fail(vm, "type", E_DESTRUCT_TYPE, "list", type_name(v), ""); goto error; }
    List *l = AS_LIST(v);
    if (l->n != (int)A) { fmt_num((double)A, a); fmt_num(l->n, b); SAVE(); fail(vm, "value", E_DESTRUCT, a, b, ""); goto error; }
    memcpy(sp - 1, l->v, sizeof(Value) * (size_t)l->n);
    sp += l->n - 1;
    NEXT;
  }
  CASE(DESTR) { /* the last name gets a list of the remaining items */
    Value v = sp[-1];
    int n = (int)A - 1;
    if (!IS_LIST(v)) { SAVE(); fail(vm, "type", E_DESTRUCT_TYPE, "list", type_name(v), ""); goto error; }
    if (AS_LIST(v)->n < n) { char a[24], b[24]; fmt_num(n, a); fmt_num(AS_LIST(v)->n, b); SAVE(); fail(vm, "value", E_DESTRUCT_REST, a, b, ""); goto error; }
    SAVE();
    List *l = AS_LIST(v), *rest = list_new(vm, l->n - n);
    if (l->n > n) memcpy(rest->v, l->v + n, sizeof(Value) * (size_t)(l->n - n));
    rest->n = l->n - n;
    memcpy(sp - 1, l->v, sizeof(Value) * (size_t)n);
    sp += n;
    sp[-1] = OBJ(rest);
    NEXT;
  }
  CASE(DESTM) {
    Value v = sp[-1];
    int n = (int)A;
    if (!IS_MAP(v) && !IS_T(v, O_INST) && !IS_T(v, O_MODULE)) { SAVE(); fail(vm, "type", E_DESTRUCT_TYPE, "map", type_name(v), ""); goto error; }
    SAVE();
    vm->sp += n;
    for (int i = 0; i < n; i++) if (!get_field(vm, v, AS_STR(k[ip[i]]), NULL, &sp[i])) { f->ip = ip; goto error; }
    memmove(sp - 1, sp, sizeof(Value) * (size_t)n);
    sp += n - 1;
    ip += n;
    NEXT;
  }
  CASE(USE) {
    SAVE();
    Module *m = load_module(vm, f->fn->p->unit, AS_STR(k[A]));
    if (!m) goto error;
    *sp++ = OBJ(m);
    NEXT;
  }
  CASE(SERVE) {
    Value port = sp[-3], host = sp[-2];
    SAVE();
    if (!vm->testing) {
      if (!IS_NUM(port) || as_num(port) < 0 || as_num(port) > 65535 || as_num(port) != (int)as_num(port)) { fail(vm, "value", E_PORT, "", "", ""); goto error; }
      if (!IS_NULL(host) && !IS_STR(host)) { fail(vm, "type", E_TYPE_WANT, "text", type_name(host), ""); goto error; }
      if (!host_serve(vm, as_num(port), IS_STR(host) ? AS_STR(host)->s : NULL, AS_LIST(sp[-1]))) goto error;
    }
    sp -= 3;
    NEXT;
  }
  CASE(TEST) {
    sp--;
    if (vm->collect) {
      List *t = list_new(vm, 2);
      list_add(vm, t, k[A]);
      list_add(vm, t, *sp);
      list_add(vm, AS_LIST(vm->tests), OBJ(t));
    }
    NEXT;
  }
#ifdef __wasm__
  }
#endif

called:
  if (how == CALL_FAIL) goto error;
  sp = vm->sp;
  if (how == CALL_FRAME) LOAD();
  NEXT;

error:
  if (vm->suspend) return RUN_SUSPEND; /* the frame and the call's arguments stay as they are */
  if (!vm->exiting && vm->nhandlers && vm->handlers[vm->nhandlers - 1].frame > base) {
    Handler *h = &vm->handlers[--vm->nhandlers];
    vm->nframes = h->frame;
    close_from(vm, h->sp);
    f = &vm->frames[vm->nframes - 1];
    f->ip = h->target;
    LOAD();
    sp = h->sp;
    *sp++ = vm->err;
    vm->sp = sp;
    vm->err = V_NULL;
    NEXT;
  }
  while (vm->nhandlers && vm->handlers[vm->nhandlers - 1].frame > base) vm->nhandlers--;
  if (vm->nframes > base) {
    Value *low = vm->frames[base].base;
    close_from(vm, low);
    vm->sp = low;
    vm->nframes = base;
  }
  return RUN_ERROR;
}

int vm_run(VM *vm, Closure *fn, Value *out) {
  vm->nest = 1;
  vm->nframes = 0;
  vm->nhandlers = 0;
  vm->sp = vm->stack;
  *vm->sp++ = OBJ(fn);
  if (!enter(vm, fn, 0)) return RUN_ERROR;
  return run(vm, 0, out);
}
int vm_resume(VM *vm, Value *out) { /* finish the ask() call that stopped the program, then go on */
  vm->suspend = false;
  if (start_call(vm, vm->askargs) != CALL_DONE) return RUN_ERROR;
  return run(vm, 0, out);
}

bool run_tests(VM *vm, Buf *b, int *passed, int *failed) {
  List *t = AS_LIST(vm->tests);
  *passed = *failed = 0;
  for (int i = 0; i < t->n && !vm->exiting; i++) {
    List *one = AS_LIST(t->v[i]);
    Value out;
    vm->nest = 1;
    vm->sp = vm->stack;
    vm->nframes = vm->nhandlers = 0;
    bool ok = vm_call(vm, one->v[1], 0, NULL, &out);
    host_flush();
    buf_s(b, ok ? "  ok    " : "  FAIL  ");
    buf_s(b, AS_STR(one->v[0])->s);
    buf_c(b, '\n');
    if (ok) ++*passed;
    else if (!vm->exiting) { ++*failed; report_error(vm, b, vm->err); }
  }
  char p[24], f[24];
  fmt_num(*passed, p);
  fmt_num(*failed, f);
  msg_format(b, M_TEST_SUMMARY, p, f, "");
  buf_c(b, '\n');
  return *failed == 0;
}

/* ---- modules ---- */
Module *load_module(VM *vm, Unit *from, Str *path) {
  Buf full = {0};
  if (path->s[0] != '/') buf_s(&full, from->dir);
  buf_s(&full, path->s);
  for (Loaded *l = vm->loaded; l; l = l->next)
    if (!strcmp(l->path, full.s)) {
      buf_free(&full);
      if (!l->mod->names) { fail(vm, "name", E_CYCLE, path->s, "", ""); return NULL; }
      return l->mod;
    }
  int len;
  char *text = host_read_file(full.s, &len);
  if (!text) { fail(vm, "file", E_READ, path->s, "", ""); buf_free(&full); return NULL; }
  Unit *u = unit_new(vm, full.s, text, len);
  free(text);
  Loaded *l = xmalloc(sizeof *l);
  Module *m = (Module *)obj_new(vm, sizeof(Module), O_MODULE);
  *l = (Loaded){vm->loaded, full.s, m};
  vm->loaded = l;
  m->name = str_c(vm, path->s);
  Scope names = {0};
  bool repl = vm->repl;
  vm->repl = false;
  Closure *c = compile(vm, u, &names);
  vm->repl = repl;
  Value out;
  bool ok = false;
  if (!c) {
    fail_str(vm, "syntax", str_c(vm, vm->diag.message));
    Error *e = AS_ERROR(vm->err);
    e->nat = 1;
    e->at[0] = (Where){vm->diag.unit, vm->diag.pos, NULL};
    vm->diag.set = false;
  } else {
    bool collect = vm->collect; /* only the file under test contributes tests */
    vm->collect = false;
    ok = vm_call(vm, OBJ(c), 0, NULL, &out);
    vm->collect = collect;
  }
  if (ok) {
    Map *n = map_new(vm);
    for (int i = 0; i < names.n; i++) if (names.v[i].name->s[0] != '_') map_set(vm, n, OBJ(names.v[i].name), num(names.v[i].slot));
    m->names = n;
  } else {
    vm->loaded = l->next;
    free(l->path);
    free(l);
  }
  free(names.v);
  return ok ? m : NULL;
}
