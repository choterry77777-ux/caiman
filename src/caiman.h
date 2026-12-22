/* Caiman 3 - shared types. Everything the interpreter needs is declared here. */
#ifndef CAIMAN_H
#define CAIMAN_H

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define CAIMAN_VERSION "3.0.0"
#define MAX_SOURCE (4 * 1024 * 1024)

#ifdef __wasm__
#define STACK_MAX (64 * 1024)
#define FRAMES_MAX 4000
#define NEST_MAX 40
#define TEXT_MAX (8 * 1024 * 1024)
#define HEAP_MAX ((size_t)48 * 1024 * 1024)
#define GC_FIRST ((size_t)2 * 1024 * 1024)
#else
#define STACK_MAX (1024 * 1024)
#define FRAMES_MAX 20000
#define NEST_MAX 150
#ifdef CAIMAN_FUZZ
#define TEXT_MAX (4 * 1024 * 1024)
#else
#define TEXT_MAX (512 * 1024 * 1024)
#endif
#define HEAP_MAX ((size_t)4 * 1024 * 1024 * 1024)
#define GC_FIRST ((size_t)8 * 1024 * 1024)
#endif
#define STACK_SLACK 64

/* ---- values: NaN boxing ---- */
typedef uint64_t Value;
#define QNAN ((uint64_t)0x7ffc000000000000)
#define SIGN ((uint64_t)0x8000000000000000)
#define V_UNDEF (QNAN | 1)
#define V_NULL (QNAN | 2)
#define V_FALSE (QNAN | 4)
#define V_TRUE (QNAN | 5)
#define IS_NUM(v) (((v) & QNAN) != QNAN)
#define IS_BOOL(v) (((v) | 1) == V_TRUE)
#define IS_NULL(v) ((v) == V_NULL)
#define IS_OBJ(v) (((v) & (QNAN | SIGN)) == (QNAN | SIGN))
#define BOOL(b) ((b) ? V_TRUE : V_FALSE)
#define AS_OBJ(v) ((Obj *)(uintptr_t)((v) & ~(SIGN | QNAN)))
#define OBJ(p) ((Value)(SIGN | QNAN | (uint64_t)(uintptr_t)(p)))
static inline double as_num(Value v) { double d; memcpy(&d, &v, 8); return d; }
static inline Value num(double d) { Value v; memcpy(&v, &d, 8); return v; }

typedef enum {
  O_STR, O_LIST, O_MAP, O_RANGE, O_PROTO, O_CLOSURE, O_UPVALUE, O_NATIVE,
  O_BOUND, O_KIND, O_INST, O_ERROR, O_MODULE, O_REPLY
} ObjType;

typedef struct Obj { struct Obj *next; uint8_t type, marked; uint16_t mid; } Obj;
typedef struct VM VM;

typedef struct { Obj o; uint32_t hash; int len; int chars; char s[]; } Str;
typedef struct { Obj o; int n, cap; Value *v; } List;
typedef struct { Value key, val; uint32_t hash; } Entry;
typedef struct { Obj o; int live, used, cap, icap; Entry *e; int32_t *index; } Map;
typedef struct { Obj o; double lo, hi, step; bool open; } Range; /* open: hi is excluded */

typedef struct Unit { /* one source file */
  struct Unit *next;
  char *name, *dir, *text;
  int len, nlines;
  int *lines;
} Unit;

typedef struct { uint32_t kind; int slot; } Cache;
typedef struct {
  Obj o;
  Str *name;
  Unit *unit;
  int min, max, nups, maxstack;
  bool rest;
  uint32_t *code; int *pos; int ncode, capcode;
  Value *k; int nk, capk;
  Cache *cache; int ncache;
} Proto;
typedef struct Upvalue { Obj o; Value *at; Value closed; struct Upvalue *nextopen; } Upvalue;
typedef struct Kind Kind;
typedef struct { Obj o; Proto *p; Kind *home; int nups; Upvalue *ups[]; } Closure;
typedef bool (*NativeFn)(VM *, int argc, Value *argv, Value *out);
typedef struct { Obj o; const char *name; NativeFn fn; int min, max; } Native;
typedef struct { Obj o; Value self; Value fn; Str *method; } Bound;
struct Kind { Obj o; uint32_t id; Str *name; Kind *parent; Map *fields; Map *methods; Closure *init; };
typedef struct { Obj o; Kind *kind; int n; Value f[]; } Inst;
typedef struct { Unit *unit; int pos; Str *fn; } Where;
typedef struct { Obj o; Str *message, *kind; Value value; Where at[8]; int nat; } Error;
typedef struct { Obj o; Str *name; Map *names; Map *values; } Module; /* names: slot numbers, values: built-in */
typedef struct { Obj o; int status; Value body, headers; } Reply;

#define OBJ_TYPE(v) (AS_OBJ(v)->type)
#define IS_T(v, t) (IS_OBJ(v) && AS_OBJ(v)->type == (t))
#define IS_STR(v) IS_T(v, O_STR)
#define IS_LIST(v) IS_T(v, O_LIST)
#define IS_MAP(v) IS_T(v, O_MAP)
#define IS_RANGE(v) IS_T(v, O_RANGE)
#define AS_STR(v) ((Str *)AS_OBJ(v))
#define AS_LIST(v) ((List *)AS_OBJ(v))
#define AS_MAP(v) ((Map *)AS_OBJ(v))
#define AS_RANGE(v) ((Range *)AS_OBJ(v))
#define AS_CLOSURE(v) ((Closure *)AS_OBJ(v))
#define AS_KIND(v) ((Kind *)AS_OBJ(v))
#define AS_INST(v) ((Inst *)AS_OBJ(v))
#define AS_ERROR(v) ((Error *)AS_OBJ(v))

typedef struct { char *s; size_t n, cap; } Buf;

typedef struct { Closure *fn; uint32_t *ip; Value *base; } Frame;
typedef struct { int frame; uint32_t *target; Value *sp; } Handler;
typedef struct Loaded { struct Loaded *next; char *path; Module *mod; } Loaded;

typedef struct { bool set; char *message; Unit *unit; int pos; bool incomplete; } Diag;

struct VM {
  Value *stack, *sp, *limit;
  Frame *frames; int nframes;
  Handler *handlers; int nhandlers, caphandlers;
  Upvalue *open;
  Obj *objects; Obj **gray; int ngray, capgray;
  size_t bytes, nextgc, heapmax;
  Value err;
  int nest;
  Value *globals; int nglobals, capglobals;
  Str **interned; int ninterned, capinterned;
  Map *builtins;                      /* name -> value */
  Unit *units; Loaded *loaded;
  uint32_t kindid;
  bool stress, repl, checkonly;
  bool testing;                       /* `caiman test`: serve does not start */
  bool collect;                       /* remember test blocks */
  bool suspend, nowait; Str *answer; int askargs; /* ask() in hosts that cannot wait, such as a browser */
  Value tests;                        /* list of [name, fun] */
  Value args;
  uint64_t rng;
  int exitcode; bool exiting;
  Diag diag;
};

/* A module's top-level names while compiling. */
typedef struct { Str *name; int slot; bool konst; } GName;
typedef struct { GName *v; int n, cap; } Scope;

/* ---- messages ---- */
enum { L_EN, L_KO, L_JA, L_ZH, L_RU, L_COUNT };
extern int g_lang;
typedef enum {
#define M(id, en, ko, ja, zh, ru) id,
#include "messages.h"
#undef M
  MSG_COUNT
} Msg;
const char *msg_text(Msg id);
int lang_from(const char *code);
void msg_format(Buf *b, Msg id, const char *a0, const char *a1, const char *a2);

/* ---- memory and values (value.c) ---- */
void *mem(VM *vm, void *p, size_t old, size_t want);
void *xmalloc(size_t n);
void *xrealloc(void *p, size_t n);
void gc(VM *vm);
void vm_init(VM *vm);
void vm_free(VM *vm);
Str *str_new(VM *vm, const char *s, int n);
Str *str_raw(VM *vm, int n);
Str *str_c(VM *vm, const char *s);
Str *str_intern(VM *vm, const char *s, int n);
uint32_t str_hash(Str *s);
int str_chars(Str *s);
bool str_eq(Str *a, Str *b);
int utf8_decode(const char *s, int n, uint32_t *cp);
int utf8_encode(uint32_t cp, char *out);
bool utf8_valid(const char *s, int n, int *bad);
int str_offset(Str *s, int ch);
List *list_new(VM *vm, int cap);
void list_add(VM *vm, List *l, Value v);
Map *map_new(VM *vm);
Value map_get(Map *m, Value key);
void map_set(VM *vm, Map *m, Value key, Value val);
bool map_del(Map *m, Value key);
void map_clear(VM *vm, Map *m);
Value map_gets(VM *vm, Map *m, const char *key);
void map_sets(VM *vm, Map *m, const char *key, Value val);
Range *range_new(VM *vm, double lo, double hi, double step, bool open);
double range_count(Range *r);
Obj *obj_new(VM *vm, size_t size, ObjType t);
Native *native_new(VM *vm, const char *name, NativeFn fn, int min, int max);
bool equal(Value a, Value b);
void buf_add(Buf *b, const char *s, size_t n);
void buf_c(Buf *b, char c);
void buf_s(Buf *b, const char *s);
void buf_free(Buf *b);
Str *buf_str(VM *vm, Buf *b);
int fmt_num(double d, char *out);
bool parse_num(const char *s, int n, double *out);
bool is_ident(const char *s, int n);
const char *type_name(Value v);
bool show(VM *vm, Buf *b, Value v, bool inner);

/* ---- source ---- */
Unit *unit_new(VM *vm, const char *name, const char *text, int len);
void unit_place(Unit *u, int pos, int *line, int *col);
int unit_line(Unit *u, int line, int *start);
void print_place(Buf *b, Unit *u, int pos);

/* ---- compiling (parse.c, compile.c) ---- */
enum {
  T_EOF, T_NL, T_NUM, T_STR, T_ISTART, T_IOPEN, T_ICLOSE, T_IEND, T_ID,
  T_LP, T_RP, T_LB, T_RB, T_LC, T_RC, T_COMMA, T_DOT, T_QDOT, T_COLON, T_SEMI, T_ARROW,
  T_QUEST, T_QQ, T_OROR, T_ANDAND, T_BANG, T_NIN, T_ASSIGN, T_PLUSEQ, T_MINUSEQ, T_STAREQ,
  T_SLASHEQ, T_PCTEQ, T_EQ, T_NE, T_LT, T_LE, T_GT, T_GE, T_DOTDOT, T_DOTDOTLT, T_ELLIPSIS,
  T_PLUS, T_MINUS, T_STAR, T_SLASH, T_PCT, T_CARET,
  K_FIRST,
  K_LET = K_FIRST, K_CONST, K_FUN, K_GIVE, K_WHEN, K_ELSE, K_PICK, K_EACH, K_REPEAT,
  K_WHILE, K_UNTIL, K_IN, K_IS, K_END, K_STOP, K_SKIP, K_TRY, K_RESCUE, K_ALWAYS, K_FAIL,
  K_USE, K_KIND, K_MY, K_BASE, K_TRUE, K_FALSE, K_NULL, K_DIV, K_SERVE, K_TEST, K_CHECK,
  T_COUNT
};
typedef struct { uint8_t type; int pos, end; double num; Str *str; } Token;
typedef struct { Token *v; int n, cap; } Tokens;

typedef enum {
  N_ERROR, N_NUM, N_STR, N_TRUE, N_FALSE, N_NULL, N_NAME, N_MY, N_INTERP, N_LIST, N_MAP, N_SPREAD,
  N_BIN, N_AND, N_OR, N_COAL, N_NOT, N_NEG, N_COND, N_RANGE, N_INDEX, N_PROP, N_CALL, N_BASECALL,
  N_FUN, N_PICK, N_EACH, N_TRYELSE,
  N_BLOCK, N_LET, N_ASSIGN, N_EXPR, N_GIVE, N_WHEN, N_REPEAT, N_WHILE, N_STOP, N_SKIP,
  N_TRY, N_FAIL, N_USE, N_KIND, N_SERVE, N_ROUTE, N_TEST, N_CHECK, N_ARM, N_PAT, N_PARAM, N_ENTRY
} NodeType;
typedef struct Node {
  uint8_t type, op;
  bool flag, paren;
  uint16_t depth;
  int pos;
  double num;
  Str *str;
  struct Node *a, *b, *c;
  struct Node **list; int n;
  struct Node **extra; int nx;
} Node;
typedef struct Arena { struct Arena *next; size_t used, cap; char data[]; } Arena;
void *arena(Arena **a, size_t n);
void arena_free(Arena **a);

typedef struct Parser {
  VM *vm; Unit *unit; Arena **mem; Tokens t;
  int i, nest, depth, stmt;
  bool noarrow, inarm;
  int *indent; /* wanted depth for each line, -1 when the line is a continuation */
} Parser;

void diag_set(VM *vm, Unit *u, int pos, Msg id, const char *a, const char *b, const char *c);
bool lex(VM *vm, Unit *u, Tokens *out);
Node *parse(Parser *p);
Msg word_hint(const char *s, int n, const char **use);
Closure *compile(VM *vm, Unit *u, Scope *names);
bool format_source(VM *vm, Unit *u, Buf *out);

/* ---- running (vm.c) ---- */
enum { RUN_OK, RUN_ERROR, RUN_SUSPEND };
int vm_run(VM *vm, Closure *fn, Value *out);
int vm_resume(VM *vm, Value *out);
bool vm_call(VM *vm, Value fn, int argc, const Value *argv, Value *out);
bool vm_method(VM *vm, Value self, Str *name, int argc, const Value *argv, Value *out);
bool fail(VM *vm, const char *kind, Msg id, const char *a, const char *b, const char *c);
bool fail_str(VM *vm, const char *kind, Str *message);
void where_am_i(VM *vm, Error *e);
void report_error(VM *vm, Buf *b, Value err);
void report_diag(VM *vm, Buf *b);
bool run_tests(VM *vm, Buf *out, int *passed, int *failed);
Module *load_module(VM *vm, Unit *from, Str *path);
bool contains(VM *vm, Value item, Value box, bool *out);
Closure *find_method(Kind *k, Str *name);

/* ---- library (lib.c, json.c) ---- */
void lib_init(VM *vm);
bool invoke_builtin(VM *vm, Value self, Str *name, int argc, Value *argv, Value *out);
bool has_builtin(Value self, Str *name);
bool index_get(VM *vm, Value box, Value key, Value *out);
bool index_set(VM *vm, Value box, Value key, Value val);
bool json_write(VM *vm, Buf *b, Value v, int pretty);
bool json_read(VM *vm, const char *s, int n, Value *out);
bool make_reply(VM *vm, Value v, int *status, Buf *body, const char **type, Map **headers);
bool route_match(VM *vm, const char *pattern, const char *path, Map *params);
void url_query(VM *vm, const char *q, int n, Map *into);
bool handle_request(VM *vm, List *routes, const char *method, const char *target, Map *headers,
                    const char *body, int nbody, int *status, Buf *out, const char **type, Map **outheaders);

/* ---- host: implemented once for POSIX and once for WebAssembly ---- */
void host_write(int fd, const char *s, size_t n);
void host_flush(void);
int host_digits(double v, char *out);            /* shortest d.ddde+x form */
double host_strtod(const char *s);
double host_now(void);
double host_clock(void);
double host_math(int op, double a, double b);
enum { MF_SIN, MF_COS, MF_TAN, MF_ASIN, MF_ACOS, MF_ATAN, MF_ATAN2, MF_LOG, MF_LOG2, MF_LOG10, MF_EXP, MF_POW, MF_FMOD };
uint64_t host_seed(void);
int host_ask(VM *vm, Str **out);                 /* 1 line, 0 end of input, -1 suspend */
char *host_read_file(const char *path, int *len);
bool host_serve(VM *vm, double port, const char *host, List *routes);
void host_library(VM *vm);
void host_oom(void);
void host_date(double t, bool utc, int out[7]);

#endif
