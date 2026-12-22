/* Caiman 3 - syntax tree to bytecode. `depth` mirrors the run-time stack so locals live among temporaries. */
#include "caiman.h"

enum {
#define OP(x) OP_##x,
#include "ops.h"
#undef OP
};

typedef struct { Str *name; int slot; bool captured, konst; } Local;
typedef struct { int index; bool local; } Up;
typedef struct Try Try;
typedef struct Loop { struct Loop *up; Try *tries; int skipdepth, stopdepth, skip, stop; } Loop;
struct Try { Try *up; Loop *loop; int handlers; Node *always; };
typedef struct Fn {
  struct Fn *up;
  Proto *p;
  Local *locals; int nlocals, caplocals;
  Up ups[250];
  int depth;
  Loop *loop; Try *tries;
  bool method, top;
} Fn;
typedef struct { VM *vm; Unit *u; Scope *g; Fn *f; int pos; int scope; } C;

static void expr(C *c, Node *n);
static void stmt(C *c, Node *n);
static void function(C *c, Node *n, bool method, Node *kind);

static void err(C *c, int pos, Msg id, const char *a, const char *b) {
  if (!c->vm->diag.set) diag_set(c->vm, c->u, pos, id, a, b, "");
}

/* ---- emitting ---- */
static int emit(C *c, int op, int64_t a, int effect) {
  Proto *p = c->f->p;
  if (p->ncode == p->capcode) {
    int cap = p->capcode ? p->capcode * 2 : 64;
    p->code = xrealloc(p->code, sizeof(uint32_t) * (size_t)cap);
    p->pos = xrealloc(p->pos, sizeof(int) * (size_t)cap);
    p->capcode = cap;
  }
  if (a > 0xFFFFFF || a < 0) { err(c, c->pos, E_TOO_BIG, "", ""); a = 0; }
  p->code[p->ncode] = (uint32_t)op | (uint32_t)a << 8;
  p->pos[p->ncode] = c->pos;
  c->f->depth += effect;
  if (c->f->depth > p->maxstack) p->maxstack = c->f->depth;
  return p->ncode++;
}
static void word(C *c, uint32_t w) { emit(c, 0, 0, 0); c->f->p->code[c->f->p->ncode - 1] = w; }
static int here(C *c) { return c->f->p->ncode; }

/* Forward jumps to one place form a chain through their operands until patched. */
static void jump(C *c, int op, int *chain, int effect) { *chain = emit(c, op, *chain, effect) + 1; }
static void patch(C *c, int chain) {
  uint32_t *code = c->f->p->code;
  while (chain) {
    int at = chain - 1;
    chain = (int)(code[at] >> 8);
    code[at] = (code[at] & 0xFF) | (uint32_t)(here(c) - at - 1) << 8;
  }
}
static void loop_to(C *c, int start) { emit(c, OP_LOOP, here(c) + 1 - start, 0); }

static int konst(C *c, Value v) {
  Proto *p = c->f->p;
  int from = p->nk > 60 ? p->nk - 60 : 0;
  for (int i = p->nk - 1; i >= from; i--) if (p->k[i] == v) return i;
  if (p->nk == p->capk) {
    p->capk = p->capk ? p->capk * 2 : 8;
    p->k = xrealloc(p->k, sizeof(Value) * (size_t)p->capk);
  }
  p->k[p->nk] = v;
  return p->nk++;
}
static int cache(C *c) { return c->f->p->ncache++; }

/* ---- names ---- */
static void declare(C *c, Str *name, int slot, bool k) {
  Fn *f = c->f;
  if (f->nlocals == f->caplocals) {
    f->caplocals = f->caplocals ? f->caplocals * 2 : 16;
    f->locals = xrealloc(f->locals, sizeof(Local) * (size_t)f->caplocals);
  }
  if (name) for (int i = f->nlocals - 1; i >= c->scope; i--)
    if (f->locals[i].name == name) err(c, c->pos, E_DUPLICATE, name->s, "");
  f->locals[f->nlocals++] = (Local){name, slot, false, k};
}
static int find_local(Fn *f, Str *name) {
  for (int i = f->nlocals - 1; i >= 0; i--) if (f->locals[i].name == name) return i;
  return -1;
}
static int find_up(C *c, Fn *f, Str *name, bool *k) {
  if (!f->up) return -1;
  int i = find_local(f->up, name), index;
  bool local = i >= 0;
  if (local) { f->up->locals[i].captured = true; index = f->up->locals[i].slot; *k = f->up->locals[i].konst; }
  else if ((index = find_up(c, f->up, name, k)) < 0) return -1;
  for (int j = 0; j < f->p->nups; j++) if (f->ups[j].index == index && f->ups[j].local == local) return j;
  if (f->p->nups == 250) { err(c, c->pos, E_TOO_BIG, "", ""); return 0; }
  f->ups[f->p->nups] = (Up){index, local};
  return f->p->nups++;
}
static GName *find_global(C *c, Str *name) {
  for (int i = c->g->n - 1; i >= 0; i--) if (c->g->v[i].name == name) return &c->g->v[i];
  return NULL;
}

/* Edit distance, enough to notice a small typo. */
static int distance(const char *a, int n, const char *b, int m) {
  int row[34];
  if (n > 32 || m > 32) return 99;
  for (int j = 0; j <= m; j++) row[j] = j;
  for (int i = 1; i <= n; i++) {
    int prev = row[0];
    row[0] = i;
    for (int j = 1; j <= m; j++) {
      int t = row[j], best = prev + (a[i - 1] != b[j - 1]);
      if (row[j] + 1 < best) best = row[j] + 1;
      if (row[j - 1] + 1 < best) best = row[j - 1] + 1;
      row[j] = best;
      prev = t;
    }
  }
  return row[m];
}
static void closest(Str *want, Str *have, int *best, const char **out) {
  if (!have || have->len < 2 || want->len < 3) return;
  int d = distance(want->s, want->len, have->s, have->len);
  if (d < *best && d * 3 <= want->len) { *best = d; *out = have->s; }
}
static void unknown(C *c, Str *name, int pos, bool assigning) {
  const char *use = NULL;
  int best = 3;
  if (word_hint(name->s, name->len, &use) != MSG_COUNT) { err(c, pos, E_HINT, name->s, use); return; }
  for (Fn *f = c->f; f; f = f->up) for (int i = 0; i < f->nlocals; i++) closest(name, f->locals[i].name, &best, &use);
  for (int i = 0; i < c->g->n; i++) closest(name, c->g->v[i].name, &best, &use);
  Map *b = c->vm->builtins;
  for (int i = 0; i < b->used; i++) if (b->e[i].key != V_UNDEF) closest(name, AS_STR(b->e[i].key), &best, &use);
  if (use) err(c, pos, E_UNKNOWN_CLOSE, name->s, use);
  else err(c, pos, assigning ? E_ASSIGN_NEW : E_UNKNOWN, name->s, "");
}

static void get(C *c, Str *name, int pos) {
  bool k;
  int i = find_local(c->f, name);
  if (i >= 0) { emit(c, OP_GETL, c->f->locals[i].slot, 1); return; }
  if ((i = find_up(c, c->f, name, &k)) >= 0) { emit(c, OP_GETU, i, 1); return; }
  GName *g = find_global(c, name);
  if (g) { emit(c, OP_GETG, g->slot, 1); word(c, (uint32_t)konst(c, OBJ(name))); return; }
  Value v = map_get(c->vm->builtins, OBJ(name));
  if (v != V_UNDEF) { emit(c, OP_CONST, konst(c, v), 1); return; }
  unknown(c, name, pos, false);
  emit(c, OP_NULLV, 0, 1);
}

static void set(C *c, Str *name, int pos) { /* stores and pops the top value */
  bool k = false;
  int i = find_local(c->f, name);
  if (i >= 0) { k = c->f->locals[i].konst; emit(c, OP_SETL, c->f->locals[i].slot, -1); }
  else if ((i = find_up(c, c->f, name, &k)) >= 0) emit(c, OP_SETU, i, -1);
  else {
    GName *g = find_global(c, name);
    if (!g) {
      if (map_get(c->vm->builtins, OBJ(name)) != V_UNDEF) err(c, pos, E_ASSIGN_NEW, name->s, "");
      else unknown(c, name, pos, true);
      c->f->depth--;
      return;
    }
    k = g->konst;
    emit(c, OP_SETG, g->slot, -1);
    word(c, (uint32_t)konst(c, OBJ(name)));
  }
  if (k) err(c, pos, E_CONST, name->s, "");
}

/* ---- scopes ---- */
typedef struct { int scope, locals, depth; } Mark;
static Mark enter(C *c) {
  Mark m = {c->scope, c->f->nlocals, c->f->depth};
  c->scope = c->f->nlocals;
  return m;
}
static void drop_to(C *c, int depth, bool captured) { /* emits, but leaves compile-time state alone */
  int n = c->f->depth - depth;
  if (n > 0) emit(c, captured ? OP_CLOSE : OP_POP, n, 0);
}
static void leave(C *c, Mark m) {
  bool captured = false;
  for (int i = m.locals; i < c->f->nlocals; i++) captured |= c->f->locals[i].captured;
  drop_to(c, m.depth, captured);
  c->f->nlocals = m.locals;
  c->f->depth = m.depth;
  c->scope = m.scope;
}

static void hoisted(C *c, Node *b, int type) {
  for (int i = 0; i < b->n; i++)
    if (b->list[i]->type == type && (type != N_FUN || b->list[i]->flag)) stmt(c, b->list[i]);
}
static void statements(C *c, Node *b) {
  bool top = c->f->top && c->f->nlocals == 1 && c->scope == 0;
  if (top) { hoisted(c, b, N_USE); hoisted(c, b, N_FUN); hoisted(c, b, N_KIND); }
  for (int i = 0; i < b->n; i++) {
    Node *s = b->list[i];
    if (top && (s->type == N_USE || s->type == N_KIND || (s->type == N_FUN && s->flag))) continue;
    if (i && (b->list[i - 1]->type == N_GIVE || b->list[i - 1]->type == N_STOP || b->list[i - 1]->type == N_SKIP || b->list[i - 1]->type == N_FAIL))
      err(c, s->pos, E_UNREACHABLE, "", "");
    stmt(c, s);
  }
}
static void block(C *c, Node *b) {
  Mark m = enter(c);
  declare(c, NULL, -1, false); /* a nested block is never mistaken for the module level */
  statements(c, b);
  leave(c, m);
}

/* ---- expressions ---- */
static void exprs(C *c, Node **v, int n) { for (int i = 0; i < n; i++) expr(c, v[i]); }
static bool spreads(Node *n) {
  for (int i = 0; i < n->n; i++) if (n->list[i]->type == N_SPREAD) return true;
  return false;
}
static void list_items(C *c, Node *n) {
  if (!spreads(n)) { exprs(c, n->list, n->n); emit(c, OP_LIST, n->n, 1 - n->n); return; }
  emit(c, OP_LIST, 0, 1);
  for (int i = 0; i < n->n; i++) {
    bool s = n->list[i]->type == N_SPREAD;
    expr(c, s ? n->list[i]->a : n->list[i]);
    c->pos = n->list[i]->pos;
    emit(c, s ? OP_LISTEXT : OP_LISTADD, 0, -1);
  }
}

static void chain(C *c, Node *n, int *nulls) {
  Node *a = n->a;
  if (n->type == N_CALL && a->type == N_PROP) { /* obj.name(...) */
    if (a->a->type == N_PROP || a->a->type == N_CALL || a->a->type == N_INDEX) chain(c, a->a, nulls);
    else expr(c, a->a);
    c->pos = a->pos;
    if (a->flag) jump(c, OP_NULLJ, nulls, 0);
    if (spreads(n)) {
      emit(c, OP_GETM, konst(c, OBJ(a->str)), 0);
      list_items(c, n);
      c->pos = n->pos;
      emit(c, OP_CALLL, 0, -1);
      return;
    }
    exprs(c, n->list, n->n);
    c->pos = a->pos;
    emit(c, OP_INVOKE, konst(c, OBJ(a->str)), -n->n);
    word(c, (uint32_t)n->n);
    word(c, (uint32_t)cache(c));
    return;
  }
  if (a->type == N_PROP || a->type == N_CALL || a->type == N_INDEX) chain(c, a, nulls);
  else expr(c, a);
  if (n->type == N_PROP) {
    c->pos = n->pos;
    if (n->flag) jump(c, OP_NULLJ, nulls, 0);
    emit(c, OP_GETP, konst(c, OBJ(n->str)), 0);
    word(c, (uint32_t)cache(c));
  } else if (n->type == N_INDEX) {
    expr(c, n->b);
    c->pos = n->pos;
    emit(c, n->flag ? OP_INDEXQ : OP_INDEX, 0, -1);
  } else if (spreads(n)) {
    list_items(c, n);
    c->pos = n->pos;
    emit(c, OP_CALLL, 0, -1);
  } else {
    exprs(c, n->list, n->n);
    c->pos = n->pos;
    emit(c, OP_CALL, n->n, -n->n);
  }
}

static bool small(Node *n) { return n->type == N_NUM && n->num > -8000000 && n->num < 8000000 && n->num == (double)(int)n->num; }

static void binary(C *c, Node *n) {
  if ((n->op == T_PLUS || n->op == T_MINUS) && small(n->b)) {
    expr(c, n->a);
    c->pos = n->pos;
    int k = (int)n->b->num;
    emit(c, OP_ADDI, (n->op == T_PLUS ? k : -k) + 0x800000, 0);
    return;
  }
  expr(c, n->a);
  expr(c, n->b);
  c->pos = n->pos;
  int op;
  switch (n->op) {
    case T_PLUS: op = OP_ADD; break; case T_MINUS: op = OP_SUB; break; case T_STAR: op = OP_MUL; break;
    case T_SLASH: op = OP_DIV; break; case K_DIV: op = OP_IDIV; break; case T_PCT: op = OP_MOD; break;
    case T_CARET: op = OP_POW; break; case T_EQ: op = OP_EQ; break; case T_NE: op = OP_NE; break;
    case T_LT: op = OP_LT; break; case T_LE: op = OP_LE; break; case T_GT: op = OP_GT; break; case T_GE: op = OP_GE; break;
    case K_IN: op = OP_IN; break; case T_NIN: op = OP_NIN; break; default: op = OP_IS;
  }
  emit(c, op, 0, -1);
}

/* Jumps to `no` when the condition is false; leaves nothing on the stack. */
static void condition(C *c, Node *n, int *no) {
  if (n->type == N_AND) { condition(c, n->a, no); condition(c, n->b, no); return; }
  if (n->type == N_BIN) {
    int op = n->op == T_LT ? OP_JNLT : n->op == T_LE ? OP_JNLE : n->op == T_GT ? OP_JNGT : n->op == T_GE ? OP_JNGE :
             n->op == T_EQ ? OP_JNEQ : n->op == T_NE ? OP_JEQ : 0;
    if (op) {
      expr(c, n->a);
      expr(c, n->b);
      c->pos = n->pos;
      jump(c, op, no, -2);
      return;
    }
  }
  expr(c, n);
  c->pos = n->pos;
  jump(c, OP_JF, no, -1);
}

static void bind(C *c, Node **names, int n) { /* values are already on the stack */
  for (int i = 0; i < n; i++) {
    c->pos = names[i]->pos;
    declare(c, names[i]->str, c->f->depth - n + i, false);
  }
}

/* [a, b] takes a list of exactly two items; [a, ...b] puts the rest in a list */
static int unpack_op(Node *n) { return n->list[n->n - 1]->flag ? OP_DESTR : OP_DESTL; }

static void each(C *c, Node *n) {
  Fn *f = c->f;
  int result = f->depth;
  if (n->flag) emit(c, OP_LIST, 0, 1);
  Mark outer = enter(c);
  expr(c, n->a);
  c->pos = n->a->pos;
  emit(c, OP_ITER, n->n > 1 && !n->op, 1);
  declare(c, NULL, -1, false);
  Loop loop = {.up = f->loop, .tries = f->tries, .stopdepth = f->depth};
  int start = here(c), done = 0, vars = n->op ? 1 : n->n;
  c->pos = n->a->pos;
  jump(c, OP_NEXT, &done, vars);
  word(c, (uint32_t)vars);
  Mark inner = enter(c);
  inner.depth -= vars;
  if (n->op) { c->pos = n->list[0]->pos; emit(c, unpack_op(n), n->n, n->n - 1); }
  bind(c, n->list, n->n);
  loop.skipdepth = f->depth;
  if (n->b) condition(c, n->b, &loop.skip);
  if (n->flag) {
    expr(c, n->c);
    emit(c, OP_LISTPUT, result, -1);
  } else {
    f->loop = &loop;
    block(c, n->c);
    f->loop = loop.up;
  }
  patch(c, loop.skip);
  leave(c, inner);
  loop_to(c, start);
  patch(c, done);
  patch(c, loop.stop);
  leave(c, outer);
}

static void pattern(C *c, Node *q, int subject, int *no) {
  if (subject < 0) { condition(c, q->a, no); return; }
  emit(c, OP_GETL, subject, 1);
  if (q->op == T_EQ && q->a->type == N_RANGE) q->op = K_IN;
  Node *k = q->a;
  if (q->op == T_EQ && small(k)) emit(c, OP_INT, (int)k->num + 0x800000, 1);
  else expr(c, k);
  c->pos = q->pos;
  switch (q->op) {
    case T_EQ: jump(c, OP_JNEQ, no, -2); return;
    case T_NE: jump(c, OP_JEQ, no, -2); return;
    case T_LT: jump(c, OP_JNLT, no, -2); return;
    case T_LE: jump(c, OP_JNLE, no, -2); return;
    case T_GT: jump(c, OP_JNGT, no, -2); return;
    case T_GE: jump(c, OP_JNGE, no, -2); return;
    case K_IN: emit(c, OP_IN, 0, -1); break;
    case T_NIN: emit(c, OP_NIN, 0, -1); break;
    default: emit(c, OP_IS, 0, -1);
  }
  jump(c, OP_JF, no, -1);
}

static void pick(C *c, Node *n) {
  Fn *f = c->f;
  Mark m = enter(c);
  int subject = -1, end = 0;
  if (n->a) { subject = f->depth; expr(c, n->a); }
  declare(c, NULL, -1, false);
  int base = f->depth;
  for (int i = 0; i < n->n; i++) {
    Node *a = n->list[i];
    int next = 0, yes = 0;
    for (int j = 0; j < a->n; j++) {
      int no = 0;
      pattern(c, a->list[j], subject, j == a->n - 1 ? &next : &no);
      if (j < a->n - 1) { jump(c, OP_JUMP, &yes, 0); patch(c, no); }
    }
    patch(c, yes);
    if (n->flag) expr(c, a->a);
    else block(c, a->a);
    f->depth = base;
    if (!a->flag) jump(c, OP_JUMP, &end, 0);
    patch(c, next);
  }
  patch(c, end);
  if (n->flag) {
    f->depth = base + 1;
    if (n->a) emit(c, OP_SLIDE, 1, -1);
    f->nlocals = m.locals;
    c->scope = m.scope;
  } else leave(c, m);
}

static void my(C *c, int pos) {
  bool k;
  Str *s = str_intern(c->vm, "my", 2);
  int i = find_local(c->f, s);
  if (i >= 0) emit(c, OP_GETL, 0, 1);
  else if ((i = find_up(c, c->f, s, &k)) >= 0) emit(c, OP_GETU, i, 1);
  else { err(c, pos, E_MY_OUTSIDE, "", ""); emit(c, OP_NULLV, 0, 1); }
}

static void expr(C *c, Node *n) {
  int keep = c->pos;
  c->pos = n->pos;
  switch (n->type) {
    case N_NUM:
      if (small(n) && !(n->num == 0 && num(n->num) != num(0))) emit(c, OP_INT, (int)n->num + 0x800000, 1);
      else emit(c, OP_CONST, konst(c, num(n->num)), 1);
      break;
    case N_STR: emit(c, OP_CONST, konst(c, OBJ(n->str)), 1); break;
    case N_TRUE: emit(c, OP_TRUEV, 0, 1); break;
    case N_FALSE: emit(c, OP_FALSEV, 0, 1); break;
    case N_NULL: emit(c, OP_NULLV, 0, 1); break;
    case N_NAME: get(c, n->str, n->pos); break;
    case N_MY: my(c, n->pos); break;
    case N_INTERP:
      if (!n->n) { emit(c, OP_CONST, konst(c, OBJ(str_intern(c->vm, "", 0))), 1); break; }
      exprs(c, n->list, n->n);
      c->pos = n->pos;
      emit(c, OP_INTERP, n->n, 1 - n->n);
      break;
    case N_LIST: list_items(c, n); break;
    case N_MAP:
      emit(c, OP_MAP, 0, 1);
      for (int i = 0; i < n->n; i++) {
        Node *e = n->list[i];
        if (e->type == N_SPREAD) { expr(c, e->a); c->pos = e->pos; emit(c, OP_MAPEXT, 0, -1); }
        else { expr(c, e->a); expr(c, e->b); c->pos = e->pos; emit(c, OP_MAPSET, 0, -2); }
      }
      break;
    case N_BIN: binary(c, n); break;
    case N_AND: case N_OR: {
      int end = 0;
      expr(c, n->a);
      c->pos = n->a->pos;
      jump(c, n->type == N_AND ? OP_ANDJ : OP_ORJ, &end, -1);
      expr(c, n->b);
      c->pos = n->b->pos;
      emit(c, OP_BOOLV, 0, 0);
      patch(c, end);
      break;
    }
    case N_COAL: {
      int end = 0;
      expr(c, n->a);
      jump(c, OP_QQJ, &end, -1);
      expr(c, n->b);
      patch(c, end);
      break;
    }
    case N_NOT: expr(c, n->a); c->pos = n->a->pos; emit(c, OP_NOT, 0, 0); break;
    case N_NEG: expr(c, n->a); c->pos = n->pos; emit(c, OP_NEG, 0, 0); break;
    case N_COND: {
      int no = 0, end = 0;
      condition(c, n->a, &no);
      expr(c, n->b);
      jump(c, OP_JUMP, &end, -1);
      patch(c, no);
      expr(c, n->c);
      patch(c, end);
      break;
    }
    case N_RANGE:
      expr(c, n->a);
      expr(c, n->b);
      if (n->c) expr(c, n->c);
      c->pos = n->pos;
      emit(c, OP_RANGE, n->flag + (n->c ? 2 : 0), n->c ? -2 : -1);
      break;
    case N_INDEX: case N_PROP: case N_CALL: {
      int nulls = 0;
      chain(c, n, &nulls);
      patch(c, nulls);
      break;
    }
    case N_BASECALL:
      my(c, n->pos);
      if (spreads(n)) err(c, n->pos, E_SPREAD_HERE, "", "");
      exprs(c, n->list, n->n);
      c->pos = n->pos;
      emit(c, OP_BASE, konst(c, OBJ(n->str)), -n->n);
      word(c, (uint32_t)n->n);
      break;
    case N_FUN: function(c, n, false, NULL); break;
    case N_PICK: pick(c, n); break;
    case N_EACH: each(c, n); break;
    case N_TRYELSE: {
      int bad = 0, end = 0;
      jump(c, OP_TRY, &bad, 0);
      expr(c, n->a);
      emit(c, OP_ENDTRY, 0, 0);
      jump(c, OP_JUMP, &end, 0); /* the failing path has the error where the value would be */
      patch(c, bad);
      emit(c, OP_POP, 1, -1);
      expr(c, n->b);
      patch(c, end);
      break;
    }
    case N_SPREAD: err(c, n->pos, E_SPREAD_HERE, "", ""); emit(c, OP_NULLV, 0, 1); break;
    default: emit(c, OP_NULLV, 0, 1);
  }
  c->pos = keep;
}

/* ---- functions and kinds ---- */
static void begin(C *c, Fn *f, Str *name) {
  f->up = c->f;
  f->p = (Proto *)obj_new(c->vm, sizeof(Proto), O_PROTO);
  f->p->name = name;
  f->p->unit = c->u;
  c->f = f;
}
static void end(C *c, Fn *f) { free(f->locals); c->f = f->up; }

static void function(C *c, Node *n, bool method, Node *kind) {
  Fn *f = xmalloc(sizeof(Fn));
  memset(f, 0, sizeof *f);
  int scope = c->scope, pos = c->pos;
  begin(c, f, n->str);
  c->scope = 0;
  f->method = method;
  f->depth = 1;
  c->pos = n->pos;
  declare(c, method ? str_intern(c->vm, "my", 2) : NULL, 0, true);
  for (int i = 0; i < n->n; i++) {
    c->pos = n->list[i]->pos;
    declare(c, n->list[i]->str, f->depth++, false);
    if (n->list[i]->flag) f->p->rest = true;
    else { f->p->max++; if (!n->list[i]->a) f->p->min++; }
  }
  f->p->maxstack = f->depth;
  for (int i = 0; i < n->n; i++) if (n->list[i]->a) {
    int given = 0;
    emit(c, OP_DEFAULT, i + 1, 0);
    jump(c, OP_JUMP, &given, 0);
    expr(c, n->list[i]->a);
    emit(c, OP_SETL, i + 1, -1);
    patch(c, given);
  }
  if (kind) { /* the function that fills in a new instance */
    if (kind->b) {
      emit(c, OP_GETL, 0, 1);
      if (spreads(kind->b)) err(c, kind->b->pos, E_SPREAD_HERE, "", "");
      exprs(c, kind->b->list, kind->b->n);
      c->pos = kind->b->pos;
      emit(c, OP_BASEINIT, kind->b->n, -kind->b->n);
      emit(c, OP_POP, 1, -1);
    }
    for (int i = 0; i < n->n; i++) {
      emit(c, OP_GETL, i + 1, 1);
      emit(c, OP_INITF, konst(c, OBJ(n->list[i]->str)), -1);
    }
    for (int i = 0; i < kind->nx; i++) {
      Node *m = kind->extra[i];
      if (m->type != N_LET) continue;
      c->pos = m->pos;
      emit(c, OP_GETL, 0, 1);
      if (m->a) expr(c, m->a); else emit(c, OP_NULLV, 0, 1);
      emit(c, OP_SETP, konst(c, OBJ(m->list[0]->str)), -2);
      word(c, (uint32_t)cache(c));
    }
    emit(c, OP_GETL, 0, 1);
    emit(c, OP_RET, 0, -1);
  } else {
    statements(c, n->a);
    emit(c, OP_NULLV, 0, 1);
    emit(c, OP_RET, 0, -1);
  }
  Proto *p = f->p;
  Up ups[250];
  memcpy(ups, f->ups, sizeof(Up) * (size_t)p->nups);
  end(c, f);
  free(f);
  c->scope = scope;
  c->pos = pos;
  p->cache = xmalloc(sizeof(Cache) * (size_t)(p->ncache + 1));
  memset(p->cache, 0, sizeof(Cache) * (size_t)(p->ncache + 1));
  emit(c, OP_CLOSURE, konst(c, OBJ(p)), 1);
  for (int i = 0; i < p->nups; i++) word(c, (uint32_t)ups[i].index << 1 | ups[i].local);
}

static bool top(C *c) { return c->f->top && c->f->nlocals == 1 && c->scope == 0; }

/* The value for a new name is on the stack. */
static void define(C *c, Str *name, bool k) {
  if (top(c)) {
    GName *g = find_global(c, name);
    emit(c, OP_DEFG, g ? g->slot : 0, -1);
  } else declare(c, name, c->f->depth - 1, k);
}

static void kind(C *c, Node *n) {
  bool global = top(c);
  if (n->a) expr(c, n->a); else emit(c, OP_NULLV, 0, 1);
  c->pos = n->pos;
  emit(c, OP_KIND, konst(c, OBJ(n->str)), 0);
  if (!global) declare(c, n->str, c->f->depth - 1, true);
  for (int i = 0; i < n->n; i++) {
    if (n->list[i]->flag) err(c, n->list[i]->pos, E_SPREAD_HERE, "", "");
    emit(c, OP_FIELD, konst(c, OBJ(n->list[i]->str)), 0);
  }
  for (int i = 0; i < n->nx; i++)
    if (n->extra[i]->type == N_LET) emit(c, OP_FIELD, konst(c, OBJ(n->extra[i]->list[0]->str)), 0);
  function(c, n, true, n);
  emit(c, OP_KINIT, 0, -1);
  for (int i = 0; i < n->nx; i++)
    if (n->extra[i]->type == N_FUN) {
      function(c, n->extra[i], true, NULL);
      emit(c, OP_METHOD, konst(c, OBJ(n->extra[i]->str)), -1);
    }
  if (global) define(c, n->str, true);
}

/* ---- leaving blocks early ---- */
static void unwind(C *c, Try *until) {
  Try *t = c->f->tries;
  Loop *loop = c->f->loop;
  for (; t && t != until; t = t->up) {
    for (int i = 0; i < t->handlers; i++) emit(c, OP_ENDTRY, 0, 0);
    if (t->always) {
      Try *keep = c->f->tries;
      c->f->tries = t->up;
      c->f->loop = t->loop;
      block(c, t->always);
      c->f->tries = keep;
      c->f->loop = loop;
    }
  }
}

static void try_(C *c, Node *n) {
  Fn *f = c->f;
  int outer = 0, inner = 0, after = 0, done = 0, base = f->depth;
  Try t = {.up = f->tries, .loop = f->loop, .handlers = (n->b != NULL) + (n->c != NULL), .always = n->c};
  if (n->c) jump(c, OP_TRY, &outer, 0);
  if (n->b) jump(c, OP_TRY, &inner, 0);
  f->tries = &t;
  block(c, n->a);
  if (n->b) {
    emit(c, OP_ENDTRY, 0, 0);
    jump(c, OP_JUMP, &after, 0);
    patch(c, inner);
    t.handlers--;
    f->depth = base + 1;
    if (f->depth > f->p->maxstack) f->p->maxstack = f->depth;
    Mark m = enter(c);
    m.depth = base;
    declare(c, n->str, base, false);
    block(c, n->b);
    leave(c, m);
    patch(c, after);
  }
  f->tries = t.up;
  if (n->c) {
    emit(c, OP_ENDTRY, 0, 0);
    block(c, n->c);
    jump(c, OP_JUMP, &done, 0);
    patch(c, outer);
    f->depth = base + 1;
    Mark m = enter(c);
    declare(c, NULL, -1, false);
    block(c, n->c);
    f->nlocals = m.locals;
    c->scope = m.scope;
    emit(c, OP_RETHROW, 0, -1);
    patch(c, done);
  }
}

/* ---- statements ---- */
static void assign(C *c, Node *n) {
  Node *t = n->a;
  int op = n->op == T_PLUS ? OP_ADD : n->op == T_MINUS ? OP_SUB : n->op == T_STAR ? OP_MUL : n->op == T_SLASH ? OP_DIV : n->op == T_PCT ? OP_MOD : -1;
  switch (t->type) {
    case N_NAME:
      if (op >= 0) {
        get(c, t->str, t->pos);
        if ((op == OP_ADD || op == OP_SUB) && small(n->b)) {
          int k = (int)n->b->num;
          emit(c, OP_ADDI, (op == OP_ADD ? k : -k) + 0x800000, 0);
        } else {
          expr(c, n->b);
          c->pos = n->pos;
          emit(c, op, 0, -1);
        }
      } else expr(c, n->b);
      c->pos = n->pos;
      set(c, t->str, t->pos);
      break;
    case N_PROP: {
      expr(c, t->a);
      c->pos = t->pos;
      if (op >= 0) {
        emit(c, OP_DUP, 0, 1);
        emit(c, OP_GETP, konst(c, OBJ(t->str)), 0);
        word(c, (uint32_t)cache(c));
      }
      expr(c, n->b);
      c->pos = n->pos;
      if (op >= 0) emit(c, op, 0, -1);
      c->pos = t->pos;
      emit(c, OP_SETP, konst(c, OBJ(t->str)), -2);
      word(c, (uint32_t)cache(c));
      break;
    }
    case N_INDEX:
      expr(c, t->a);
      expr(c, t->b);
      c->pos = t->pos;
      if (op >= 0) { emit(c, OP_DUP2, 0, 2); emit(c, OP_INDEX, 0, -1); }
      expr(c, n->b);
      c->pos = n->pos;
      if (op >= 0) emit(c, op, 0, -1);
      c->pos = t->pos;
      emit(c, OP_SETI, 0, -3);
      break;
    case N_LIST: { /* [a, b] = [b, a] */
      int base = c->f->depth;
      expr(c, n->b);
      c->pos = n->pos;
      emit(c, OP_DESTL, t->n, t->n - 1);
      for (int i = 0; i < t->n; i++) {
        Node *x = t->list[i];
        c->pos = x->pos;
        if (x->type == N_NAME) { emit(c, OP_GETL, base + i, 1); set(c, x->str, x->pos); continue; }
        expr(c, x->a);
        if (x->type == N_INDEX) expr(c, x->b);
        emit(c, OP_GETL, base + i, 1);
        c->pos = x->pos;
        if (x->type == N_INDEX) emit(c, OP_SETI, 0, -3);
        else { emit(c, OP_SETP, konst(c, OBJ(x->str)), -2); word(c, (uint32_t)cache(c)); }
      }
      emit(c, OP_POP, t->n, -t->n);
      break;
    }
    default: break;
  }
}

static void let(C *c, Node *n) {
  bool global = top(c);
  if (!n->op) {
    Str *name = n->list[0]->str;
    if (n->a && n->a->type == N_FUN) {
      if (!n->a->str) n->a->str = name;
      c->pos = n->list[0]->pos;
      if (!global) declare(c, name, c->f->depth, n->flag); /* the function may call itself */
      expr(c, n->a);
      if (global) define(c, name, n->flag);
      return;
    }
    if (n->a) expr(c, n->a); else emit(c, OP_NULLV, 0, 1);
    c->pos = n->list[0]->pos;
    define(c, name, n->flag);
    return;
  }
  expr(c, n->a);
  c->pos = n->pos;
  if (n->op == 1) emit(c, unpack_op(n), n->n, n->n - 1);
  else {
    emit(c, OP_DESTM, n->n, n->n - 1);
    for (int i = 0; i < n->n; i++) word(c, (uint32_t)konst(c, OBJ(n->list[i]->str)));
  }
  if (global) for (int i = n->n - 1; i >= 0; i--) define(c, n->list[i]->str, n->flag);
  else for (int i = 0; i < n->n; i++) {
    c->pos = n->list[i]->pos;
    declare(c, n->list[i]->str, c->f->depth - n->n + i, n->flag);
  }
}

static void stmt(C *c, Node *n) {
  Fn *f = c->f;
  c->pos = n->pos;
  switch (n->type) {
    case N_BLOCK: block(c, n); break;
    case N_LET: let(c, n); break;
    case N_ASSIGN: assign(c, n); break;
    case N_EXPR: {
      int k = n->a->type;
      expr(c, n->a);
      if (c->vm->repl && f->top) { emit(c, OP_SHOW, 0, -1); break; }
      if (k == N_BIN && n->a->op == T_EQ) err(c, n->a->pos, E_UNUSED_EQ, "", "");
      else if (k == N_NAME || k == N_PROP) err(c, n->a->pos, E_UNUSED_NAME, n->a->str->s, "");
      else if (k != N_CALL && k != N_BASECALL && k != N_TRYELSE && k != N_COND && k != N_AND && k != N_OR && k != N_COAL && k != N_PICK && k != N_EACH)
        err(c, n->pos, E_UNUSED, "", "");
      emit(c, OP_POP, 1, -1);
      break;
    }
    case N_GIVE:
      if (f->top) { err(c, n->pos, E_GIVE_OUTSIDE, "", ""); break; }
      if (n->a) expr(c, n->a); else emit(c, OP_NULLV, 0, 1);
      if (f->tries) {
        Mark m = enter(c);
        declare(c, NULL, -1, false);
        unwind(c, NULL);
        f->nlocals = m.locals;
        c->scope = m.scope;
      }
      c->pos = n->pos;
      emit(c, OP_RET, 0, -1);
      break;
    case N_WHEN: {
      int end = 0;
      for (int i = 0; i < n->nx; i++) {
        int no = 0;
        if (n->list[i]) condition(c, n->list[i], &no);
        block(c, n->extra[i]);
        if (n->list[i] && i < n->nx - 1) jump(c, OP_JUMP, &end, 0);
        patch(c, no);
      }
      patch(c, end);
      break;
    }
    case N_REPEAT: {
      Mark outer = enter(c);
      expr(c, n->a);
      c->pos = n->a->pos;
      emit(c, OP_COUNT, 0, 1);
      declare(c, NULL, -1, false);
      Loop loop = {.up = f->loop, .tries = f->tries, .stopdepth = f->depth};
      int start = here(c), done = 0;
      jump(c, OP_NEXTN, &done, 1);
      Mark inner = enter(c);
      inner.depth--;
      if (n->str) declare(c, n->str, f->depth - 1, false);
      loop.skipdepth = f->depth;
      f->loop = &loop;
      block(c, n->c);
      f->loop = loop.up;
      patch(c, loop.skip);
      leave(c, inner);
      loop_to(c, start);
      patch(c, done);
      patch(c, loop.stop);
      leave(c, outer);
      break;
    }
    case N_WHILE: {
      Loop loop = {.up = f->loop, .tries = f->tries, .stopdepth = f->depth, .skipdepth = f->depth};
      int start = here(c), done = 0;
      if (n->flag) {
        int no = 0;
        condition(c, n->a, &no);
        jump(c, OP_JUMP, &done, 0);
        patch(c, no);
      } else condition(c, n->a, &done);
      f->loop = &loop;
      block(c, n->c);
      f->loop = loop.up;
      patch(c, loop.skip);
      loop_to(c, start);
      patch(c, done);
      patch(c, loop.stop);
      break;
    }
    case N_EACH: each(c, n); break;
    case N_PICK: pick(c, n); break;
    case N_STOP: case N_SKIP: {
      Loop *l = f->loop;
      if (!l) { err(c, n->pos, E_LOOP_OUTSIDE, n->type == N_STOP ? "stop" : "skip", ""); break; }
      unwind(c, l->tries);
      c->pos = n->pos;
      drop_to(c, n->type == N_STOP ? l->stopdepth : l->skipdepth, true);
      jump(c, OP_JUMP, n->type == N_STOP ? &l->stop : &l->skip, 0);
      break;
    }
    case N_FAIL: expr(c, n->a); c->pos = n->pos; emit(c, OP_FAIL, 0, -1); break;
    case N_TRY: try_(c, n); break;
    case N_FUN:
      if (top(c)) { function(c, n, false, NULL); define(c, n->str, true); }
      else { declare(c, n->str, f->depth, true); function(c, n, false, NULL); }
      break;
    case N_KIND: kind(c, n); break;
    case N_USE:
      if (!top(c)) { err(c, n->pos, E_TOP_ONLY, "use", ""); break; }
      c->pos = n->a->pos;
      emit(c, OP_USE, konst(c, OBJ(n->a->str)), 1);
      define(c, n->str, true);
      break;
    case N_SERVE:
      expr(c, n->a);
      if (n->b) expr(c, n->b); else emit(c, OP_NULLV, 0, 1);
      for (int i = 0; i < n->nx; i++) {
        Node *r = n->extra[i];
        c->pos = r->pos;
        emit(c, OP_CONST, konst(c, OBJ(r->str)), 1);
        expr(c, r->a);
        function(c, r->b, false, NULL);
        emit(c, OP_LIST, 3, -2);
      }
      emit(c, OP_LIST, n->nx, 1 - n->nx);
      c->pos = n->pos;
      emit(c, OP_SERVE, 0, -3);
      break;
    case N_TEST:
      if (!top(c)) { err(c, n->pos, E_TOP_ONLY, "test", ""); break; }
      function(c, n->a, false, NULL);
      emit(c, OP_TEST, konst(c, OBJ(n->str)), -1);
      break;
    case N_CHECK: {
      Node *a = n->a;
      bool cmp = a->type == N_BIN && (a->op == K_IN || a->op == K_IS || (a->op >= T_EQ && a->op <= T_GE) || a->op == T_NIN);
      if (cmp) { expr(c, a->a); expr(c, a->b); }
      else { expr(c, a); emit(c, OP_NULLV, 0, 1); }
      if (n->b) expr(c, n->b); else emit(c, OP_NULLV, 0, 1);
      c->pos = a->pos;
      emit(c, OP_CHECK, cmp ? a->op : 0, -3);
      break;
    }
    default: break;
  }
}

/* ---- a whole file ---- */
static void add_name(C *c, Str *name, int pos, bool k) {
  GName *old = find_global(c, name);
  if (old) {
    if (!c->vm->repl) err(c, pos, E_DUPLICATE, name->s, "");
    old->konst = k;
    return;
  }
  VM *vm = c->vm;
  if (vm->nglobals == vm->capglobals) {
    vm->capglobals = vm->capglobals ? vm->capglobals * 2 : 256;
    vm->globals = xrealloc(vm->globals, sizeof(Value) * (size_t)vm->capglobals);
  }
  vm->globals[vm->nglobals] = V_UNDEF;
  if (c->g->n == c->g->cap) {
    c->g->cap = c->g->cap ? c->g->cap * 2 : 32;
    c->g->v = xrealloc(c->g->v, sizeof(GName) * (size_t)c->g->cap);
  }
  c->g->v[c->g->n++] = (GName){name, vm->nglobals++, k};
}

/* `caiman check` also looks at the files this one uses. */
static void check_used(VM *vm, Unit *u, Node *n) {
  Buf full = {0};
  Str *path = n->a->str;
  if (path->s[0] != '/') buf_s(&full, u->dir);
  buf_s(&full, path->s);
  for (Unit *k = vm->units; k; k = k->next) if (!strcmp(k->name, full.s)) { buf_free(&full); return; }
  int len;
  char *text = host_read_file(full.s, &len);
  if (!text) diag_set(vm, u, n->a->pos, E_READ, path->s, "", "");
  else {
    Scope names = {0};
    compile(vm, unit_new(vm, full.s, text, len), &names);
    free(names.v);
    free(text);
  }
  buf_free(&full);
}

Closure *compile(VM *vm, Unit *u, Scope *names) {
  Arena *mem_ = NULL;
  Parser p = {.vm = vm, .unit = u, .mem = &mem_};
  Closure *out = NULL;
  free(vm->diag.message);
  memset(&vm->diag, 0, sizeof vm->diag);
  if (lex(vm, u, &p.t)) {
    Node *b = parse(&p);
    if (!vm->diag.set) {
      Fn *f = xmalloc(sizeof(Fn));
      memset(f, 0, sizeof *f);
      C c = {.vm = vm, .u = u, .g = names};
      for (int i = 0; i < b->n; i++) {
        Node *s = b->list[i];
        if (s->type == N_LET) for (int j = 0; j < s->n; j++) add_name(&c, s->list[j]->str, s->list[j]->pos, s->flag);
        if ((s->type == N_FUN && s->flag) || s->type == N_KIND || s->type == N_USE) add_name(&c, s->str, s->pos, true);
      }
      begin(&c, f, NULL);
      f->top = true;
      f->depth = f->p->maxstack = 1;
      declare(&c, NULL, 0, true);
      c.scope = 0;
      statements(&c, b);
      emit(&c, OP_NULLV, 0, 1);
      emit(&c, OP_RET, 0, -1);
      Proto *pr = f->p;
      pr->cache = xmalloc(sizeof(Cache) * (size_t)(pr->ncache + 1));
      memset(pr->cache, 0, sizeof(Cache) * (size_t)(pr->ncache + 1));
      end(&c, f);
      free(f);
      for (int i = 0; vm->checkonly && i < b->n && !vm->diag.set; i++) if (b->list[i]->type == N_USE) check_used(vm, u, b->list[i]);
      if (!vm->diag.set) {
        out = (Closure *)obj_new(vm, sizeof(Closure), O_CLOSURE);
        out->p = pr;
      }
    }
  }
  free(p.t.v);
  arena_free(&mem_);
  return out;
}
