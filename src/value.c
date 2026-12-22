/* Caiman 3 - memory, garbage collection, values and how they are written. */
#include "caiman.h"

int g_lang = L_EN;

static const char *const TEXTS[MSG_COUNT][L_COUNT] = {
#define M(id, en, ko, ja, zh, ru) {en, ko, ja, zh, ru},
#include "messages.h"
#undef M
};
const char *msg_text(Msg id) { return TEXTS[id][g_lang]; }

int lang_from(const char *s) {
  if (!s) return -1;
  if (!strncmp(s, "ko", 2)) return L_KO;
  if (!strncmp(s, "ja", 2)) return L_JA;
  if (!strncmp(s, "zh", 2)) return L_ZH;
  if (!strncmp(s, "ru", 2)) return L_RU;
  if (!strncmp(s, "en", 2) || !strcmp(s, "C") || !strncmp(s, "C.", 2) || !strcmp(s, "POSIX")) return L_EN;
  return -1;
}

/* Does a word end in a consonant when read aloud in Korean? 2 means it ends in ㄹ. */
static int final_sound(const char *s) {
  int n = (int)strlen(s);
  while (n && strchr("`'\")]}", s[n - 1])) n--;
  if (!n) return 0;
  int i = n - 1;
  while (i > 0 && ((unsigned char)s[i] & 0xC0) == 0x80) i--;
  uint32_t cp;
  utf8_decode(s + i, n - i, &cp);
  if (cp >= 0xAC00 && cp <= 0xD7A3) { int f = (int)(cp - 0xAC00) % 28; return f == 0 ? 0 : f == 8 ? 2 : 1; }
  if (cp == '1' || cp == '7' || cp == '8') return 2;
  if (cp == '0' || cp == '3' || cp == '6') return 1;
  /* English words: read the way Koreans read them aloud (map -> ㅂ, list -> none, file -> ㄹ) */
#define LOW(k) ((k) < 0 ? 0 : s[k] >= 'A' && s[k] <= 'Z' ? s[k] + 32 : s[k])
#define LETTER(k) (LOW(k) >= 'a' && LOW(k) <= 'z')
#define VOWEL(k) (LETTER(k) && strchr("aeiou", LOW(k)))
  int c = LOW(i), before = LOW(i - 1);
  if (!LETTER(i)) return 0;
  if (!LETTER(i - 1)) return c == 'l' || c == 'r' ? 2 : c == 'm' || c == 'n';
  if (c == 'l' || (c == 'e' && before == 'l')) return 2;
  if (c == 'm' || c == 'n' || (c == 'g' && before == 'n')) return 1;
  if (c == 'e' && (before == 'm' || before == 'n') && VOWEL(i - 2)) return 1;
  if (c == 'k' && before == 'c') return !(i >= 4 && !strncmp(s + i - 4, "check", 5));
  if (strchr("pkbct", c) && VOWEL(i - 1) && !VOWEL(i - 2)) return 1;
  return 0;
}

/* "number" -> "a number", 숫자, 数値 ... Names of the user's own kinds stay as they are. */
static void type_label(Buf *b, const char *t) {
  static const struct { const char *t; Msg id; } T[] = {{"number", M_T_NUMBER}, {"text", M_T_TEXT}, {"bool", M_T_BOOL}, {"list", M_T_LIST}, {"map", M_T_MAP},
    {"range", M_T_RANGE}, {"fun", M_T_FUN}, {"error", M_T_ERROR}, {"module", M_T_MODULE}, {"reply", M_T_REPLY}, {"kind", M_T_KIND}, {"whole", M_WHOLE}, {"null", M_T_NULL}};
  for (size_t i = 0; i < sizeof T / sizeof *T; i++) if (!strcmp(t, T[i].t)) { buf_s(b, msg_text(T[i].id)); return; }
  if (g_lang == L_EN && strcmp(t, "infinity")) buf_s(b, strchr("AEIOU", *t) ? "an " : "a ");
  buf_s(b, t);
}

/* {0} is replaced by an argument. After a colon, q adds backquotes, t translates a type name,
   and the rest picks the right Korean particle: {0:q은}, {1:t을}. */
void msg_format(Buf *b, Msg id, const char *a0, const char *a1, const char *a2) {
  const char *args[3] = {a0 ? a0 : "", a1 ? a1 : "", a2 ? a2 : ""};
  static const char *const parts[][2] = {{"은", "는"}, {"을", "를"}, {"이", "가"}, {"과", "와"}, {"으로", "로"}, {"이에요", "예요"}, {"이라는", "라는"}};
  for (const char *s = msg_text(id); *s; s++) {
    if (*s != '{' || s[1] < '0' || s[1] > '2') { buf_c(b, *s); continue; }
    const char *arg = args[s[1] - '0'], *end = strchr(s, '}'), *want = s + 2 + (s[2] == ':');
    char how = *want == 'q' || *want == 't' ? *want++ : 0;
    size_t from = b->n, n = (size_t)(end - want);
    if (how == 'q') buf_c(b, '`');
    if (how == 't') type_label(b, arg); else buf_s(b, arg);
    if (how == 'q') buf_c(b, '`');
    for (size_t k = 0; k < sizeof parts / sizeof *parts; k++)
      if (strlen(parts[k][0]) == n && !memcmp(parts[k][0], want, n)) {
        int f = b->n > from ? final_sound(b->s + from) : 0;
        buf_s(b, parts[k][k == 4 ? f != 1 : !f]);
      }
    s = end;
  }
}

/* ---- memory ---- */
void *xmalloc(size_t n) { void *p = malloc(n ? n : 1); if (!p) host_oom(); return p; }
void *xrealloc(void *p, size_t n) { p = realloc(p, n ? n : 1); if (!p) host_oom(); return p; }
void *mem(VM *vm, void *p, size_t old, size_t want) {
  vm->bytes += want - old;
  if (!want) { free(p); return NULL; }
  return xrealloc(p, want);
}

Obj *obj_new(VM *vm, size_t size, ObjType t) {
  Obj *o = xmalloc(size);
  memset(o, 0, size);
  vm->bytes += size;
  o->type = (uint8_t)t;
  o->next = vm->objects;
  vm->objects = o;
  return o;
}

static size_t obj_size(Obj *o) {
  switch (o->type) {
    case O_STR: return sizeof(Str) + (size_t)((Str *)o)->len + 1;
    case O_LIST: return sizeof(List);
    case O_MAP: return sizeof(Map);
    case O_RANGE: return sizeof(Range);
    case O_PROTO: return sizeof(Proto);
    case O_CLOSURE: return sizeof(Closure) + sizeof(Upvalue *) * (size_t)((Closure *)o)->nups;
    case O_UPVALUE: return sizeof(Upvalue);
    case O_NATIVE: return sizeof(Native);
    case O_BOUND: return sizeof(Bound);
    case O_KIND: return sizeof(Kind);
    case O_INST: return sizeof(Inst) + sizeof(Value) * (size_t)((Inst *)o)->n;
    case O_ERROR: return sizeof(Error);
    case O_MODULE: return sizeof(Module);
    default: return sizeof(Reply);
  }
}

static void obj_free(VM *vm, Obj *o) {
  if (o->type == O_LIST) mem(vm, ((List *)o)->v, sizeof(Value) * (size_t)((List *)o)->cap, 0);
  if (o->type == O_MAP) {
    Map *m = (Map *)o;
    mem(vm, m->e, sizeof(Entry) * (size_t)m->cap, 0);
    mem(vm, m->index, sizeof(int32_t) * (size_t)m->icap, 0);
  }
  if (o->type == O_PROTO) { Proto *p = (Proto *)o; free(p->code); free(p->pos); free(p->k); free(p->cache); }
  vm->bytes -= obj_size(o);
  free(o);
}

static void grey(VM *vm, Obj *o) {
  if (!o || o->marked) return;
  o->marked = 1;
  if (o->type == O_STR || o->type == O_RANGE || o->type == O_NATIVE) return;
  if (vm->ngray == vm->capgray) {
    vm->capgray = vm->capgray ? vm->capgray * 2 : 256;
    vm->gray = xrealloc(vm->gray, sizeof(Obj *) * (size_t)vm->capgray);
  }
  vm->gray[vm->ngray++] = o;
}
static void greyv(VM *vm, Value v) { if (IS_OBJ(v)) grey(vm, AS_OBJ(v)); }

static void trace(VM *vm, Obj *o) {
  switch (o->type) {
    case O_LIST: for (int i = 0; i < ((List *)o)->n; i++) greyv(vm, ((List *)o)->v[i]); break;
    case O_MAP: for (int i = 0; i < ((Map *)o)->used; i++) { greyv(vm, ((Map *)o)->e[i].key); greyv(vm, ((Map *)o)->e[i].val); } break;
    case O_PROTO: grey(vm, (Obj *)((Proto *)o)->name); for (int i = 0; i < ((Proto *)o)->nk; i++) greyv(vm, ((Proto *)o)->k[i]); break;
    case O_CLOSURE: {
      Closure *c = (Closure *)o;
      grey(vm, (Obj *)c->p); grey(vm, (Obj *)c->home);
      for (int i = 0; i < c->nups; i++) grey(vm, (Obj *)c->ups[i]);
      break;
    }
    case O_UPVALUE: greyv(vm, ((Upvalue *)o)->closed); break;
    case O_BOUND: greyv(vm, ((Bound *)o)->self); greyv(vm, ((Bound *)o)->fn); grey(vm, (Obj *)((Bound *)o)->method); break;
    case O_KIND: {
      Kind *k = (Kind *)o;
      grey(vm, (Obj *)k->name); grey(vm, (Obj *)k->parent); grey(vm, (Obj *)k->fields); grey(vm, (Obj *)k->methods); grey(vm, (Obj *)k->init);
      break;
    }
    case O_INST: grey(vm, (Obj *)((Inst *)o)->kind); for (int i = 0; i < ((Inst *)o)->n; i++) greyv(vm, ((Inst *)o)->f[i]); break;
    case O_ERROR: {
      Error *e = (Error *)o;
      grey(vm, (Obj *)e->message); grey(vm, (Obj *)e->kind); greyv(vm, e->value);
      for (int i = 0; i < e->nat; i++) grey(vm, (Obj *)e->at[i].fn);
      break;
    }
    case O_MODULE: grey(vm, (Obj *)((Module *)o)->name); grey(vm, (Obj *)((Module *)o)->names); grey(vm, (Obj *)((Module *)o)->values); break;
    case O_REPLY: greyv(vm, ((Reply *)o)->body); greyv(vm, ((Reply *)o)->headers); break;
    default: break;
  }
}

/* Runs only at safe points in the interpreter loop, when every live value is reachable from the roots. */
void gc(VM *vm) {
  for (Value *v = vm->stack; v < vm->sp; v++) greyv(vm, *v);
  for (int i = 0; i < vm->nframes; i++) grey(vm, (Obj *)vm->frames[i].fn);
  for (Upvalue *u = vm->open; u; u = u->nextopen) grey(vm, (Obj *)u);
  for (int i = 0; i < vm->nglobals; i++) greyv(vm, vm->globals[i]);
  for (int i = 0; i < vm->capinterned; i++) grey(vm, (Obj *)vm->interned[i]);
  for (Loaded *l = vm->loaded; l; l = l->next) grey(vm, (Obj *)l->mod);
  grey(vm, (Obj *)vm->builtins);
  grey(vm, (Obj *)vm->answer);
  greyv(vm, vm->err); greyv(vm, vm->tests); greyv(vm, vm->args);
  while (vm->ngray) trace(vm, vm->gray[--vm->ngray]);
  Obj **p = &vm->objects;
  while (*p) {
    Obj *o = *p;
    if (o->marked) { o->marked = 0; p = &o->next; }
    else { *p = o->next; obj_free(vm, o); }
  }
  vm->nextgc = vm->bytes * 2 > GC_FIRST ? vm->bytes * 2 : GC_FIRST;
}

void vm_init(VM *vm) {
  memset(vm, 0, sizeof *vm);
  vm->stack = xmalloc(sizeof(Value) * STACK_MAX);
  vm->sp = vm->stack;
  vm->limit = vm->stack + STACK_MAX - STACK_SLACK;
  vm->frames = xmalloc(sizeof(Frame) * FRAMES_MAX);
  vm->nextgc = GC_FIRST;
  vm->heapmax = HEAP_MAX;
  vm->err = V_NULL;
  vm->capinterned = 1024;
  vm->interned = xmalloc(sizeof(Str *) * 1024);
  memset(vm->interned, 0, sizeof(Str *) * 1024);
  vm->rng = host_seed();
  vm->tests = OBJ(list_new(vm, 0));
  vm->args = OBJ(list_new(vm, 0));
  vm->builtins = map_new(vm);
  lib_init(vm);
}

void vm_free(VM *vm) {
  while (vm->objects) { Obj *n = vm->objects->next; obj_free(vm, vm->objects); vm->objects = n; }
  while (vm->units) { Unit *n = vm->units->next; free(vm->units->name); free(vm->units->dir); free(vm->units->text); free(vm->units->lines); free(vm->units); vm->units = n; }
  while (vm->loaded) { Loaded *n = vm->loaded->next; free(vm->loaded->path); free(vm->loaded); vm->loaded = n; }
  free(vm->stack); free(vm->frames); free(vm->handlers); free(vm->gray); free(vm->globals); free(vm->interned); free(vm->diag.message);
}

/* ---- text ---- */
int utf8_decode(const char *str, int n, uint32_t *cp) {
  const unsigned char *s = (const unsigned char *)str;
  if (n < 1) { *cp = 0; return 0; }
  if (s[0] < 0x80) { *cp = s[0]; return 1; }
  if (s[0] >= 0xC2 && s[0] < 0xE0 && n > 1 && (s[1] & 0xC0) == 0x80) { *cp = (uint32_t)(s[0] & 31) << 6 | (s[1] & 63); return 2; }
  if (s[0] >= 0xE0 && s[0] < 0xF0 && n > 2 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
    *cp = (uint32_t)(s[0] & 15) << 12 | (uint32_t)(s[1] & 63) << 6 | (s[2] & 63);
    if (*cp >= 0x800 && (*cp < 0xD800 || *cp > 0xDFFF)) return 3;
  }
  if (s[0] >= 0xF0 && s[0] < 0xF5 && n > 3 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80 && (s[3] & 0xC0) == 0x80) {
    *cp = (uint32_t)(s[0] & 7) << 18 | (uint32_t)(s[1] & 63) << 12 | (uint32_t)(s[2] & 63) << 6 | (s[3] & 63);
    if (*cp >= 0x10000 && *cp <= 0x10FFFF) return 4;
  }
  *cp = 0xFFFD;
  return -1;
}
int utf8_encode(uint32_t c, char *o) {
  if (c < 0x80) { o[0] = (char)c; return 1; }
  if (c < 0x800) { o[0] = (char)(0xC0 | c >> 6); o[1] = (char)(0x80 | (c & 63)); return 2; }
  if (c >= 0xD800 && c < 0xE000) return 0;
  if (c < 0x10000) { o[0] = (char)(0xE0 | c >> 12); o[1] = (char)(0x80 | (c >> 6 & 63)); o[2] = (char)(0x80 | (c & 63)); return 3; }
  if (c > 0x10FFFF) return 0;
  o[0] = (char)(0xF0 | c >> 18); o[1] = (char)(0x80 | (c >> 12 & 63)); o[2] = (char)(0x80 | (c >> 6 & 63)); o[3] = (char)(0x80 | (c & 63));
  return 4;
}
bool utf8_valid(const char *s, int n, int *bad) {
  uint32_t cp;
  for (int i = 0; i < n;) {
    if ((unsigned char)s[i] < 0x80) { i++; continue; }
    int w = utf8_decode(s + i, n - i, &cp);
    if (w < 0) { if (bad) *bad = i; return false; }
    i += w;
  }
  return true;
}

uint32_t str_hash(Str *s) {
  if (!s->hash) {
    uint32_t h = 2166136261u;
    for (int i = 0; i < s->len; i++) h = (h ^ (unsigned char)s->s[i]) * 16777619u;
    s->hash = h ? h : 1;
  }
  return s->hash;
}
int str_chars(Str *s) {
  if (s->chars < 0) {
    int n = 0;
    for (int i = 0; i < s->len; i++) n += ((unsigned char)s->s[i] & 0xC0) != 0x80;
    s->chars = n;
  }
  return s->chars;
}
int str_offset(Str *s, int ch) { /* character index to byte offset */
  if (str_chars(s) == s->len) return ch;
  int i = 0;
  while (ch > 0 && i < s->len) { i++; while (i < s->len && ((unsigned char)s->s[i] & 0xC0) == 0x80) i++; ch--; }
  return i;
}
bool str_eq(Str *a, Str *b) { return a == b || (a->len == b->len && str_hash(a) == str_hash(b) && !memcmp(a->s, b->s, (size_t)a->len)); }
Str *str_raw(VM *vm, int n) {
  size_t size = sizeof(Str) + (size_t)n + 1;
  Str *s = xmalloc(size);
  memset(s, 0, sizeof(Str));
  vm->bytes += size;
  s->o.type = O_STR;
  s->o.next = vm->objects;
  vm->objects = &s->o;
  s->len = n;
  s->chars = -1;
  s->s[n] = 0;
  return s;
}
Str *str_new(VM *vm, const char *s, int n) { Str *t = str_raw(vm, n); if (n) memcpy(t->s, s, (size_t)n); return t; }
Str *str_c(VM *vm, const char *s) { return str_new(vm, s, (int)strlen(s)); }
Str *str_intern(VM *vm, const char *s, int n) {
  uint32_t h = 2166136261u;
  for (int i = 0; i < n; i++) h = (h ^ (unsigned char)s[i]) * 16777619u;
  if (!h) h = 1;
  for (;;) {
    uint32_t mask = (uint32_t)vm->capinterned - 1, i = h & mask;
    for (; vm->interned[i]; i = (i + 1) & mask) {
      Str *t = vm->interned[i];
      if (t->hash == h && t->len == n && !memcmp(t->s, s, (size_t)n)) return t;
    }
    if (vm->ninterned * 2 < vm->capinterned) {
      Str *t = str_new(vm, s, n);
      t->hash = h;
      vm->interned[i] = t;
      vm->ninterned++;
      return t;
    }
    Str **old = vm->interned;
    int cap = vm->capinterned;
    vm->capinterned *= 2;
    vm->interned = xmalloc(sizeof(Str *) * (size_t)vm->capinterned);
    memset(vm->interned, 0, sizeof(Str *) * (size_t)vm->capinterned);
    for (int k = 0; k < cap; k++) if (old[k]) {
      uint32_t j = old[k]->hash & (uint32_t)(vm->capinterned - 1);
      while (vm->interned[j]) j = (j + 1) & (uint32_t)(vm->capinterned - 1);
      vm->interned[j] = old[k];
    }
    free(old);
  }
}

/* ---- lists and maps ---- */
List *list_new(VM *vm, int cap) {
  List *l = (List *)obj_new(vm, sizeof(List), O_LIST);
  if (cap) { l->v = mem(vm, NULL, 0, sizeof(Value) * (size_t)cap); l->cap = cap; }
  return l;
}
void list_add(VM *vm, List *l, Value v) {
  if (l->n == l->cap) {
    int cap = l->cap ? l->cap * 2 : 8;
    l->v = mem(vm, l->v, sizeof(Value) * (size_t)l->cap, sizeof(Value) * (size_t)cap);
    l->cap = cap;
  }
  l->v[l->n++] = v;
}

Map *map_new(VM *vm) { return (Map *)obj_new(vm, sizeof(Map), O_MAP); }
static uint32_t hash_value(Value v) {
  if (IS_STR(v)) return str_hash(AS_STR(v));
  if (v == num(-0.0)) v = num(0);
  v ^= v >> 33; v *= 0xff51afd7ed558ccdull; v ^= v >> 33;
  return (uint32_t)v;
}
static bool same_key(Value a, Value b) {
  if (a == b) return true;
  if (IS_NUM(a) && IS_NUM(b)) return as_num(a) == as_num(b);
  return IS_STR(a) && IS_STR(b) && str_eq(AS_STR(a), AS_STR(b));
}
static int find(Map *m, Value key, uint32_t h, int *slot) {
  if (!m->icap) return -1;
  uint32_t mask = (uint32_t)m->icap - 1, i = h & mask;
  for (;; i = (i + 1) & mask) {
    int32_t x = m->index[i];
    if (x == -1) return -1;
    if (x >= 0 && m->e[x].hash == h && same_key(m->e[x].key, key)) { if (slot) *slot = (int)i; return x; }
  }
}
Value map_get(Map *m, Value key) { int i = find(m, key, hash_value(key), NULL); return i < 0 ? V_UNDEF : m->e[i].val; }
static void rebuild(VM *vm, Map *m, int want) {
  int j = 0;
  for (int i = 0; i < m->used; i++) if (m->e[i].key != V_UNDEF) m->e[j++] = m->e[i];
  m->used = j;
  if (want > m->cap) { m->e = mem(vm, m->e, sizeof(Entry) * (size_t)m->cap, sizeof(Entry) * (size_t)want); m->cap = want; }
  int icap = 8;
  while (icap < m->cap * 2) icap *= 2;
  if (icap != m->icap) { m->index = mem(vm, m->index, sizeof(int32_t) * (size_t)m->icap, sizeof(int32_t) * (size_t)icap); m->icap = icap; }
  memset(m->index, 0xFF, sizeof(int32_t) * (size_t)icap);
  for (int i = 0; i < m->used; i++) {
    uint32_t k = m->e[i].hash & (uint32_t)(icap - 1);
    while (m->index[k] != -1) k = (k + 1) & (uint32_t)(icap - 1);
    m->index[k] = i;
  }
}
void map_set(VM *vm, Map *m, Value key, Value val) {
  uint32_t h = hash_value(key);
  int i = find(m, key, h, NULL);
  if (i >= 0) { m->e[i].val = val; return; }
  if (m->used == m->cap) rebuild(vm, m, !m->cap ? 8 : m->live * 2 > m->cap ? m->cap * 2 : m->cap);
  uint32_t mask = (uint32_t)m->icap - 1, k = h & mask;
  while (m->index[k] >= 0) k = (k + 1) & mask;
  m->index[k] = m->used;
  m->e[m->used++] = (Entry){key, val, h};
  m->live++;
}
bool map_del(Map *m, Value key) {
  int slot, i = find(m, key, hash_value(key), &slot);
  if (i < 0) return false;
  m->index[slot] = -2;
  m->e[i].key = V_UNDEF;
  m->e[i].val = V_NULL;
  m->live--;
  return true;
}
void map_clear(VM *vm, Map *m) { (void)vm; m->live = m->used = 0; if (m->icap) memset(m->index, 0xFF, sizeof(int32_t) * (size_t)m->icap); }
Value map_gets(VM *vm, Map *m, const char *key) { return map_get(m, OBJ(str_intern(vm, key, (int)strlen(key)))); }
void map_sets(VM *vm, Map *m, const char *key, Value v) { map_set(vm, m, OBJ(str_intern(vm, key, (int)strlen(key))), v); }

Range *range_new(VM *vm, double lo, double hi, double step, bool open) {
  Range *r = (Range *)obj_new(vm, sizeof(Range), O_RANGE);
  r->lo = lo; r->hi = hi; r->step = step; r->open = open;
  return r;
}
double range_count(Range *r) {
  double span = (r->hi - r->lo) / r->step;
  if (!(span >= 0)) return 0;
  double n = __builtin_floor(span + 1e-9);
  if (r->open && r->lo + n * r->step * 1.0 >= r->hi && r->step > 0) return n;
  if (r->open && r->step < 0 && r->lo + n * r->step <= r->hi) return n;
  return n + 1;
}

Native *native_new(VM *vm, const char *name, NativeFn fn, int min, int max) {
  Native *n = (Native *)obj_new(vm, sizeof(Native), O_NATIVE);
  n->name = name; n->fn = fn; n->min = min; n->max = max;
  return n;
}

static bool equal_deep(Value a, Value b, int depth) {
  if (a == b) return !IS_NUM(a) || as_num(a) == as_num(a);
  if (IS_NUM(a) && IS_NUM(b)) return as_num(a) == as_num(b);
  if (!IS_OBJ(a) || !IS_OBJ(b) || OBJ_TYPE(a) != OBJ_TYPE(b) || depth > 200) return false;
  switch (OBJ_TYPE(a)) {
    case O_STR: return str_eq(AS_STR(a), AS_STR(b));
    case O_LIST: {
      List *x = AS_LIST(a), *y = AS_LIST(b);
      if (x->n != y->n) return false;
      for (int i = 0; i < x->n; i++) if (!equal_deep(x->v[i], y->v[i], depth + 1)) return false;
      return true;
    }
    case O_MAP: {
      Map *x = AS_MAP(a), *y = AS_MAP(b);
      if (x->live != y->live) return false;
      for (int i = 0; i < x->used; i++) {
        if (x->e[i].key == V_UNDEF) continue;
        Value v = map_get(y, x->e[i].key);
        if (v == V_UNDEF || !equal_deep(x->e[i].val, v, depth + 1)) return false;
      }
      return true;
    }
    case O_RANGE: { Range *x = AS_RANGE(a), *y = AS_RANGE(b); return x->lo == y->lo && x->hi == y->hi && x->step == y->step && x->open == y->open; }
    default: return false;
  }
}
bool equal(Value a, Value b) { return equal_deep(a, b, 0); }

/* ---- writing values ---- */
void buf_add(Buf *b, const char *s, size_t n) {
  if (b->n + n + 1 > b->cap) {
    size_t cap = b->cap ? b->cap : 64;
    while (cap < b->n + n + 1) cap *= 2;
    b->s = xrealloc(b->s, cap);
    b->cap = cap;
  }
  if (n) memcpy(b->s + b->n, s, n);
  b->n += n;
  b->s[b->n] = 0;
}
void buf_c(Buf *b, char c) { buf_add(b, &c, 1); }
void buf_s(Buf *b, const char *s) { buf_add(b, s, strlen(s)); }
void buf_free(Buf *b) { free(b->s); memset(b, 0, sizeof *b); }
Str *buf_str(VM *vm, Buf *b) { Str *s = str_new(vm, b->s ? b->s : "", (int)b->n); buf_free(b); return s; }

int fmt_num(double d, char *out) {
  if (d != d) return (int)(strcpy(out, "nan"), 3);
  if (d == __builtin_floor(d) && d < 1e15 && d > -1e15) {
    char tmp[24];
    int n = 0, m = 0;
    uint64_t u = (uint64_t)(d < 0 ? -d : d);
    if (d < 0) out[m++] = '-';
    do tmp[n++] = (char)('0' + u % 10); while (u /= 10);
    while (n) out[m++] = tmp[--n];
    out[m] = 0;
    return m;
  }
  if (d > 1.7976931348623157e308 || d < -1.7976931348623157e308) { strcpy(out, d > 0 ? "infinity" : "-infinity"); return (int)strlen(out); }
  char t[40], digits[24];
  host_digits(d, t);
  int m = 0, n = 0, i = 0, ex = 0;
  bool neg = false;
  if (t[i] == '-') { out[m++] = '-'; i++; }
  for (; t[i] && t[i] != 'e'; i++) if (t[i] != '.') digits[n++] = t[i];
  if (t[i] == 'e') { i++; if (t[i] == '-') { neg = true; i++; } else if (t[i] == '+') i++; while (t[i]) ex = ex * 10 + t[i++] - '0'; }
  if (neg) ex = -ex;
  while (n > 1 && digits[n - 1] == '0') n--;
  if (ex >= 21 || ex < -7) {
    out[m++] = digits[0];
    if (n > 1) { out[m++] = '.'; for (int k = 1; k < n; k++) out[m++] = digits[k]; }
    out[m++] = 'e';
    if (ex < 0) { out[m++] = '-'; ex = -ex; }
    if (ex >= 100) out[m++] = (char)('0' + ex / 100);
    if (ex >= 10) out[m++] = (char)('0' + ex / 10 % 10);
    out[m++] = (char)('0' + ex % 10);
  } else if (ex < 0) {
    out[m++] = '0'; out[m++] = '.';
    for (int k = 1; k < -ex; k++) out[m++] = '0';
    for (int k = 0; k < n; k++) out[m++] = digits[k];
  } else {
    for (int k = 0; k <= ex || k < n; k++) { if (k == ex + 1) out[m++] = '.'; out[m++] = k < n ? digits[k] : '0'; }
  }
  out[m] = 0;
  return m;
}

bool parse_num(const char *s, int n, double *out) {
  char t[400];
  int m = 0, digits = 0;
  while (n && (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r')) { s++; n--; }
  while (n && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\n' || s[n - 1] == '\r')) n--;
  if (!n || n > 390) return false;
  bool dot = false, ex = false;
  for (int i = 0; i < n; i++) {
    char c = s[i];
    if (c >= '0' && c <= '9') digits++;
    else if ((c == '-' || c == '+') && (i == 0 || s[i - 1] == 'e' || s[i - 1] == 'E')) { }
    else if (c == '.' && !dot && !ex && digits) dot = true;
    else if ((c == 'e' || c == 'E') && digits && !ex) { ex = true; if (i + 1 >= n) return false; }
    else if (c == '_' && i && s[i - 1] >= '0' && s[i - 1] <= '9' && i + 1 < n && s[i + 1] >= '0' && s[i + 1] <= '9') continue;
    else return false;
    t[m++] = c;
  }
  t[m] = 0;
  char last = t[m - 1];
  if (!digits || last < '0' || last > '9') return false;
  *out = host_strtod(t);
  return *out <= 1.7976931348623157e308 && *out >= -1.7976931348623157e308;
}

bool is_ident(const char *s, int n) {
  if (!n || (s[0] >= '0' && s[0] <= '9')) return false;
  for (int i = 0; i < n; i++) {
    unsigned char c = (unsigned char)s[i];
    if (!(c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c >= 0x80)) return false;
  }
  return true;
}

const char *type_name(Value v) {
  if (IS_NUM(v)) return "number";
  if (IS_BOOL(v)) return "bool";
  if (!IS_OBJ(v)) return "null";
  switch (OBJ_TYPE(v)) {
    case O_STR: return "text";
    case O_LIST: return "list";
    case O_MAP: return "map";
    case O_RANGE: return "range";
    case O_KIND: return "kind";
    case O_INST: return AS_INST(v)->kind->name->s;
    case O_ERROR: return "error";
    case O_MODULE: return "module";
    case O_REPLY: return "reply";
    default: return "fun";
  }
}

static void quoted(Buf *b, Str *s) {
  buf_c(b, '"');
  for (int i = 0; i < s->len; i++) {
    char c = s->s[i];
    if (c == '\n') buf_s(b, "\\n");
    else if (c == '\t') buf_s(b, "\\t");
    else if (c == '\r') buf_s(b, "\\r");
    else if (c == '"' || c == '\\' || c == '{' || c == '}') { buf_c(b, '\\'); buf_c(b, c); }
    else buf_c(b, c);
  }
  buf_c(b, '"');
}

typedef struct Seen { struct Seen *up; Obj *o; int depth; } Seen;
static bool write_value(VM *vm, Buf *b, Value v, bool inner, Seen *up) {
  char t[48];
  if (IS_NUM(v)) { buf_add(b, t, (size_t)fmt_num(as_num(v), t)); return true; }
  if (IS_BOOL(v)) { buf_s(b, v == V_TRUE ? "true" : "false"); return true; }
  if (!IS_OBJ(v)) { buf_s(b, "null"); return true; }
  Obj *o = AS_OBJ(v);
  if (o->type == O_STR) { if (inner) quoted(b, AS_STR(v)); else buf_add(b, AS_STR(v)->s, (size_t)AS_STR(v)->len); return true; }
  if (b->n > TEXT_MAX) return fail(vm, "memory", E_TEXT_BIG, "", "", "");
  for (Seen *s = up; s; s = s->up) if (s->o == o) { buf_s(b, o->type == O_LIST ? "[...]" : "{...}"); return true; }
  Seen here = {up, o, up ? up->depth + 1 : 0};
  if (here.depth > 100) { buf_s(b, "..."); return true; }
  switch (o->type) {
    case O_LIST:
      buf_c(b, '[');
      for (int i = 0; i < AS_LIST(v)->n; i++) {
        if (i) buf_s(b, ", ");
        if (!write_value(vm, b, AS_LIST(v)->v[i], true, &here)) return false;
      }
      buf_c(b, ']');
      return true;
    case O_MAP: {
      bool first = true;
      buf_c(b, '{');
      for (int i = 0; i < AS_MAP(v)->used; i++) {
        Entry e = AS_MAP(v)->e[i];
        if (e.key == V_UNDEF) continue;
        if (!first) buf_s(b, ", ");
        first = false;
        if (IS_STR(e.key) && is_ident(AS_STR(e.key)->s, AS_STR(e.key)->len)) buf_s(b, AS_STR(e.key)->s);
        else if (IS_BOOL(e.key)) { buf_c(b, '['); write_value(vm, b, e.key, true, &here); buf_c(b, ']'); }
        else write_value(vm, b, e.key, true, &here);
        buf_s(b, ": ");
        if (!write_value(vm, b, e.val, true, &here)) return false;
      }
      buf_c(b, '}');
      return true;
    }
    case O_RANGE: {
      Range *r = AS_RANGE(v);
      buf_add(b, t, (size_t)fmt_num(r->lo, t));
      buf_s(b, r->open ? "..<" : "..");
      buf_add(b, t, (size_t)fmt_num(r->hi, t));
      if (r->step != 1) { buf_s(b, " by "); buf_add(b, t, (size_t)fmt_num(r->step, t)); }
      return true;
    }
    case O_CLOSURE: case O_NATIVE: case O_BOUND: {
      const char *n = o->type == O_NATIVE ? ((Native *)o)->name : o->type == O_BOUND ? ((Bound *)o)->method->s : AS_CLOSURE(v)->p->name ? AS_CLOSURE(v)->p->name->s : "";
      buf_s(b, *n ? "<fun " : "<fun");
      buf_s(b, n);
      buf_c(b, '>');
      return true;
    }
    case O_KIND: buf_s(b, "<kind "); buf_s(b, AS_KIND(v)->name->s); buf_c(b, '>'); return true;
    case O_ERROR: buf_s(b, AS_ERROR(v)->message->s); return true;
    case O_MODULE: buf_s(b, "<module "); buf_s(b, ((Module *)o)->name->s); buf_c(b, '>'); return true;
    case O_INST: {
      Inst *x = AS_INST(v);
      Str *text = str_intern(vm, "text", 4);
      if (find_method(x->kind, text)) {
        Value out;
        if (!vm_method(vm, v, text, 0, NULL, &out)) return false;
        *vm->sp++ = out; /* keep it alive: writing it may run more code */
        bool ok = write_value(vm, b, out, inner && !IS_STR(out), &here);
        vm->sp--;
        return ok;
      }
      buf_s(b, x->kind->name->s);
      buf_c(b, '{');
      for (int i = 0; i < x->kind->fields->used; i++) {
        if (i) buf_s(b, ", ");
        buf_s(b, AS_STR(x->kind->fields->e[i].key)->s);
        buf_s(b, ": ");
        if (!write_value(vm, b, x->f[(int)as_num(x->kind->fields->e[i].val)], true, &here)) return false;
      }
      buf_c(b, '}');
      return true;
    }
    default: buf_s(b, "<reply>"); return true;
  }
}
bool show(VM *vm, Buf *b, Value v, bool inner) { return write_value(vm, b, v, inner, NULL); }

/* ---- source positions ---- */
Unit *unit_new(VM *vm, const char *name, const char *text, int len) {
  Unit *u = xmalloc(sizeof(Unit));
  if (len >= 3 && !memcmp(text, "\xEF\xBB\xBF", 3)) { text += 3; len -= 3; }
  u->name = xmalloc(strlen(name) + 1);
  strcpy(u->name, name);
  const char *slash = strrchr(name, '/');
  size_t d = slash ? (size_t)(slash - name) + 1 : 0;
  u->dir = xmalloc(d + 1);
  memcpy(u->dir, name, d);
  u->dir[d] = 0;
  u->text = xmalloc((size_t)len + 1);
  u->len = 0;
  for (int i = 0; i < len; i++) {
    if (text[i] == '\r') { if (i + 1 < len && text[i + 1] == '\n') continue; u->text[u->len++] = '\n'; }
    else u->text[u->len++] = text[i];
  }
  u->text[u->len] = 0;
  u->nlines = 1;
  for (int i = 0; i < u->len; i++) u->nlines += u->text[i] == '\n';
  u->lines = xmalloc(sizeof(int) * (size_t)(u->nlines + 1));
  u->lines[0] = 0;
  for (int i = 0, n = 1; i < u->len; i++) if (u->text[i] == '\n') u->lines[n++] = i + 1;
  u->next = vm->units;
  vm->units = u;
  return u;
}
void unit_place(Unit *u, int pos, int *line, int *col) {
  int lo = 0, hi = u->nlines - 1;
  while (lo < hi) { int mid = (lo + hi + 1) / 2; if (u->lines[mid] <= pos) lo = mid; else hi = mid - 1; }
  *line = lo + 1;
  int n = 1;
  for (int i = u->lines[lo]; i < pos && i < u->len; i++) n += ((unsigned char)u->text[i] & 0xC0) != 0x80;
  *col = n;
}
int unit_line(Unit *u, int line, int *start) {
  *start = u->lines[line - 1];
  int end = line < u->nlines ? u->lines[line] - 1 : u->len;
  return end - *start;
}
static bool wide(uint32_t c) {
  return (c >= 0x1100 && c <= 0x115F) || (c >= 0x2E80 && c <= 0xA4CF) || (c >= 0xAC00 && c <= 0xD7A3) || (c >= 0xF900 && c <= 0xFAFF) ||
         (c >= 0xFE30 && c <= 0xFE6F) || (c >= 0xFF00 && c <= 0xFF60) || (c >= 0xFFE0 && c <= 0xFFE6) || (c >= 0x1F300 && c <= 0x1FAFF) || (c >= 0x20000 && c <= 0x3FFFD);
}
/* The source line with a caret under the position. */
void print_place(Buf *b, Unit *u, int pos) {
  int line, col, start;
  unit_place(u, pos, &line, &col);
  int len = unit_line(u, line, &start);
  if (len > 300) return;
  char n[24];
  int w = fmt_num(line, n);
  buf_s(b, "\n  "); buf_s(b, n); buf_s(b, " | ");
  for (int i = 0; i < len;) { /* bytes that are not text could upset a terminal */
    uint32_t cp;
    int k = utf8_decode(u->text + start + i, len - i, &cp);
    if (k < 1) buf_c(b, '?'); else if (cp < 32 || cp == 127) buf_c(b, ' '); else buf_add(b, u->text + start + i, (size_t)k);
    i += k > 0 ? k : 1;
  }
  buf_s(b, "\n  ");
  for (int i = 0; i < w; i++) buf_c(b, ' ');
  buf_s(b, " | ");
  for (int i = start; i < pos && i < start + len;) {
    uint32_t cp;
    int k = utf8_decode(u->text + i, start + len - i, &cp);
    buf_s(b, wide(cp) ? "  " : " ");
    i += k > 0 ? k : 1;
  }
  buf_c(b, '^');
}

void diag_set(VM *vm, Unit *u, int pos, Msg id, const char *a, const char *b, const char *c) {
  if (vm->diag.set) return;
  Buf t = {0};
  msg_format(&t, id, a, b, c);
  free(vm->diag.message);
  vm->diag = (Diag){true, t.s, u, pos, false};
}
