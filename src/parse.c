/* Caiman 3 - tokens to syntax tree, plus the indentation formatter that reuses it. */
#include "caiman.h"

#define DEPTH_PARSE 120
#define DEPTH_TREE 700

void *arena(Arena **a, size_t n) {
  n = (n + 15) & ~(size_t)15;
  if (!*a || (*a)->used + n > (*a)->cap) {
    size_t cap = n > 32000 ? n : 32000;
    Arena *x = xmalloc(sizeof(Arena) + cap + 16);
    x->next = *a; x->used = 0; x->cap = cap;
    *a = x;
  }
  char *p = (*a)->data + (*a)->used;
  p = (char *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
  (*a)->used = (size_t)(p - (*a)->data) + n;
  if ((*a)->used > (*a)->cap + 16) (*a)->used = (*a)->cap + 16;
  memset(p, 0, n);
  return p;
}

void arena_free(Arena **a) {
  while (*a) { Arena *n = (*a)->next; free(*a); *a = n; }
}

/* ---- token access ---- */
static Token *raw(Parser *p, int i) { return &p->t.v[i < p->t.n ? i : p->t.n - 1]; }

static bool joins(int type) {
  return type == T_DOT || type == T_QDOT || type == T_ANDAND || type == T_OROR || type == T_QQ || type == T_QUEST || type == T_COLON;
}

/* The current token. Line breaks vanish inside brackets and before a line that starts with . && || ?? ? : */
static Token *cur(Parser *p) {
  if (raw(p, p->i)->type == T_NL) {
    int j = p->i;
    while (raw(p, j)->type == T_NL) j++;
    if (p->nest > 0 || joins(raw(p, j)->type)) p->i = j;
  }
  return raw(p, p->i);
}
static bool at(Parser *p, int type) { return cur(p)->type == type; }
static bool eat(Parser *p, int type) {
  if (!at(p, type)) return false;
  p->i++;
  return true;
}
static void skip_nl(Parser *p) { while (raw(p, p->i)->type == T_NL) p->i++; }

static Node *mk(Parser *p, NodeType type, int pos) {
  Node *n = arena(p->mem, sizeof(Node));
  n->type = (uint8_t)type;
  n->pos = pos;
  n->depth = 1;
  return n;
}

typedef struct { Node **v; int n, cap; } Nodes;
static void add(Parser *p, Nodes *l, Node *n) {
  if (l->n == l->cap) {
    int cap = l->cap ? l->cap * 2 : 4;
    Node **v = arena(p->mem, sizeof(Node *) * (size_t)cap);
    if (l->n) memcpy(v, l->v, sizeof(Node *) * (size_t)l->n);
    l->v = v; l->cap = cap;
  }
  l->v[l->n++] = n;
}

/* ---- errors ---- */
static Node *stop_at(Parser *p, int pos, Msg id, const char *a, const char *b) {
  if (!p->vm->diag.set) {
    int j = p->i;
    while (raw(p, j)->type == T_NL) j++;
    bool eof = raw(p, j)->type == T_EOF;
    diag_set(p->vm, p->unit, pos, id, a, b, "");
    p->vm->diag.incomplete = eof;
  }
  p->i = p->t.n - 1; /* everything after the first error reads as the end of the file */
  p->nest = 0;
  return mk(p, N_ERROR, pos);
}

static const char *spell(Parser *p, Token *t, char *buf, int size) {
  int n = t->end - t->pos;
  if (n > size - 1) n = size - 1;
  while (n > 0 && n < t->end - t->pos && ((unsigned char)p->unit->text[t->pos + n] & 0xC0) == 0x80) n--;
  memcpy(buf, p->unit->text + t->pos, (size_t)n);
  buf[n] = 0;
  return buf;
}

/* A failed expectation. Words borrowed from other languages get a specific suggestion. */
static Node *wrong(Parser *p, Msg id, const char *a, const char *b) {
  if (p->vm->diag.set) return stop_at(p, 0, id, a, b);
  Token *t = cur(p), *first = raw(p, p->stmt);
  const char *use;
  if (first->type == T_ID && first != t && word_hint(first->str->s, first->str->len, &use) != MSG_COUNT)
    return stop_at(p, first->pos, E_HINT, first->str->s, use);
  if (t->type == T_ID && word_hint(t->str->s, t->str->len, &use) != MSG_COUNT)
    return stop_at(p, t->pos, E_HINT, t->str->s, use);
  Token *last = raw(p, p->i ? p->i - 1 : 0);
  while (last > p->t.v && last->type == T_NL) last--;
  if (last->type == T_ID && last != t && word_hint(last->str->s, last->str->len, &use) != MSG_COUNT)
    return stop_at(p, last->pos, E_HINT, last->str->s, use);
  if (t->type == T_COLON && raw(p, p->i + 1)->type == T_NL) return stop_at(p, t->pos, E_COLON_BLOCK, "", "");
  if (t->type == T_LC && raw(p, p->i + 1)->type == T_NL) return stop_at(p, t->pos, E_BRACE_BLOCK, "", "");
  if (t->type == T_ASSIGN) return stop_at(p, t->pos, E_HINT, "=", "==");
  char buf[40];
  bool line_end = t->type == T_NL || t->type == T_EOF;
  if (id == E_UNEXPECTED && line_end) id = E_INCOMPLETE;
  if (id == E_UNEXPECTED) a = spell(p, t, buf, sizeof buf);
  /* something missing is shown where the line stops, not at the start of the next one */
  bool next_line = last < t && memchr(p->unit->text + last->end, '\n', (size_t)(t->pos - last->end > 0 ? t->pos - last->end : 0));
  return stop_at(p, last != t && (next_line || t->type == T_EOF) ? last->end : t->pos, id, a, b);
}

static bool need(Parser *p, int type, Msg id, const char *a) {
  if (eat(p, type)) return true;
  wrong(p, id, a, "");
  return false;
}

/* ---- expressions ---- */
static Node *expr(Parser *p);
static Node *binary(Parser *p, int min);
static Str *name(Parser *p);
static Node *statement(Parser *p, bool value);
static Node *block(Parser *p);
static Node *function(Parser *p, int pos, Str *name);

static Node *two(Parser *p, NodeType type, int op, int pos, Node *a, Node *b) {
  Node *n = mk(p, type, pos);
  n->op = (uint8_t)op; n->a = a; n->b = b;
  int d = a ? a->depth : 0;
  if (b && b->depth > d) d = b->depth;
  if (d > DEPTH_TREE) return stop_at(p, pos, E_TOO_DEEP, "", "");
  n->depth = (uint16_t)(d + 1);
  return n;
}

typedef struct { int nest; bool noarrow; } Saved;
static Saved open(Parser *p) { Saved s = {p->nest, p->noarrow}; p->nest++; p->noarrow = false; return s; }
static void shut(Parser *p, Saved s) { p->nest = s.nest; p->noarrow = s.noarrow; }

/* Reads a comma separated list up to `close`; the opening bracket is already consumed. */
static void items(Parser *p, int close, const char *name, Nodes *out) {
  Saved s = open(p);
  while (!at(p, close) && !at(p, T_EOF)) {
    int pos = cur(p)->pos;
    if (eat(p, T_ELLIPSIS)) add(p, out, two(p, N_SPREAD, 0, pos, expr(p), NULL));
    else add(p, out, expr(p));
    if (!eat(p, T_COMMA)) break;
  }
  if (!at(p, close)) wrong(p, E_CLOSE, name, "");
  else p->i++;
  shut(p, s);
}

static Node *map_literal(Parser *p) {
  Node *n = mk(p, N_MAP, raw(p, p->i - 1)->pos);
  Nodes l = {0};
  Saved s = open(p);
  while (!at(p, T_RC) && !at(p, T_EOF)) {
    Token *t = cur(p);
    if (eat(p, T_ELLIPSIS)) {
      add(p, &l, two(p, N_SPREAD, 0, t->pos, expr(p), NULL));
    } else {
      Node *e = mk(p, N_ENTRY, t->pos);
      if (t->type == T_ID || t->type >= K_FIRST || t->type == T_STR) {
        p->i++;
        e->a = mk(p, N_STR, t->pos);
        e->a->str = t->str;
      } else if (t->type == T_NUM) {
        p->i++;
        e->a = mk(p, N_NUM, t->pos);
        e->a->num = t->num;
      } else if (eat(p, T_LB)) {
        e->a = expr(p);
        need(p, T_RB, E_CLOSE, "]");
      } else {
        wrong(p, E_MAP_KEY, "", "");
        break;
      }
      if (eat(p, T_COLON)) e->b = expr(p);
      else if (t->type == T_ID && (at(p, T_COMMA) || at(p, T_RC))) {
        e->b = mk(p, N_NAME, t->pos);
        e->b->str = t->str;
      } else { wrong(p, E_MAP_COLON, "", ""); break; }
      e->depth = (uint16_t)(e->b->depth + 1);
      add(p, &l, e);
    }
    if (!eat(p, T_COMMA)) break;
  }
  if (!at(p, T_RC)) wrong(p, E_CLOSE, "}", "");
  else p->i++;
  shut(p, s);
  n->list = l.v; n->n = l.n;
  return n;
}

static Node *names_pattern(Parser *p, int close, const char *mark) {
  Node *n = mk(p, N_LIST, cur(p)->pos);
  Nodes l = {0};
  Saved s = open(p);
  while (at(p, T_ID) || (close == T_RB && at(p, T_ELLIPSIS))) {
    if (l.n && l.v[l.n - 1]->flag) { stop_at(p, l.v[l.n - 1]->pos, E_REST_LAST, "", ""); break; }
    bool rest = eat(p, T_ELLIPSIS); /* [first, ...others] */
    Node *x = mk(p, N_NAME, cur(p)->pos);
    x->str = name(p);
    x->flag = rest;
    add(p, &l, x);
    if (!eat(p, T_COMMA)) break;
  }
  if (!l.n) wrong(p, E_NAME, "", "");
  else if (!at(p, close)) wrong(p, E_CLOSE, mark, "");
  else p->i++;
  shut(p, s);
  n->list = l.v; n->n = l.n;
  return n;
}

static Node *header(Parser *p) { /* an expression followed by a body: `=>` belongs to the body */
  bool old = p->noarrow;
  p->noarrow = true;
  Node *n = expr(p);
  p->noarrow = old;
  return n;
}

static Str *name(Parser *p) {
  Token *t = cur(p);
  if (t->type != T_ID) {
    if (t->type >= K_FIRST) { stop_at(p, t->pos, E_RESERVED, t->str->s, ""); return t->str; }
    wrong(p, E_NAME, "", "");
    return str_intern(p->vm, "?", 1);
  }
  p->i++;
  return t->str;
}

static bool word(Parser *p, const char *w) {
  if (!at(p, T_ID) || strcmp(cur(p)->str->s, w)) return false;
  p->i++;
  return true;
}

static void need_end(Parser *p, const char *what, int pos) {
  skip_nl(p);
  if (at(p, K_END)) { p->i++; return; }
  if (p->vm->diag.set) return;
  int line, col;
  char num_[16];
  unit_place(p->unit, pos, &line, &col);
  fmt_num(line, num_);
  if (at(p, T_EOF)) stop_at(p, pos, E_NO_END, what, num_);
  else wrong(p, E_NO_END, what, num_);
}

static void mark(Parser *p, int depth) {
  if (!p->indent) return;
  int line, col;
  unit_place(p->unit, cur(p)->pos, &line, &col);
  if (p->indent[line] < 0) p->indent[line] = depth;
}

static Node *each(Parser *p, bool value) {
  int pos = raw(p, p->i - 1)->pos;
  Node *n = mk(p, N_EACH, pos);
  n->flag = value;
  n->a = header(p);
  if (!word(p, "as")) return wrong(p, E_EACH_AS, "", "");
  Nodes l = {0};
  if (at(p, T_LB) || at(p, T_LC)) {
    n->op = at(p, T_LB) ? 1 : 2;
    p->i++;
    Node *q = n->op == 1 ? names_pattern(p, T_RB, "]") : names_pattern(p, T_RC, "}");
    n->list = q->list; n->n = q->n;
  } else {
    do {
      Node *x = mk(p, N_NAME, cur(p)->pos);
      x->str = name(p);
      add(p, &l, x);
    } while (l.n < 2 && eat(p, T_COMMA));
    n->list = l.v; n->n = l.n;
  }
  if (word(p, "where")) n->b = header(p);
  if (value) {
    if (!eat(p, T_ARROW)) return wrong(p, E_EACH_VALUE, "", "");
    if (raw(p, p->i)->type == T_NL) return stop_at(p, raw(p, p->i - 1)->pos, E_ARROW_LINE, "", "");
    n->c = expr(p);
    n->depth = (uint16_t)(n->c->depth + 1);
  }
  return n;
}

static Node *pick(Parser *p, bool value);

static Node *interpolated(Parser *p) {
  Node *n = mk(p, N_INTERP, raw(p, p->i - 1)->pos);
  Nodes l = {0};
  Saved s = open(p);
  while (!at(p, T_IEND) && !at(p, T_EOF)) {
    Token *t = cur(p);
    if (t->type == T_STR) {
      Node *x = mk(p, N_STR, t->pos);
      x->str = t->str;
      p->i++;
      add(p, &l, x);
    } else if (eat(p, T_IOPEN)) {
      add(p, &l, expr(p));
      if (!eat(p, T_ICLOSE)) wrong(p, E_CLOSE, "}", "");
    } else break;
  }
  if (!p->vm->diag.set) p->i++;
  shut(p, s);
  n->list = l.v; n->n = l.n;
  return n;
}

static Node *primary(Parser *p) {
  Token *t = cur(p);
  Node *n;
  switch (t->type) {
    case T_NUM: p->i++; n = mk(p, N_NUM, t->pos); n->num = t->num; return n;
    case T_STR: p->i++; n = mk(p, N_STR, t->pos); n->str = t->str; return n;
    case T_ISTART: p->i++; return interpolated(p);
    case T_ID: p->i++; n = mk(p, N_NAME, t->pos); n->str = t->str; return n;
    case K_TRUE: p->i++; return mk(p, N_TRUE, t->pos);
    case K_FALSE: p->i++; return mk(p, N_FALSE, t->pos);
    case K_NULL: p->i++; return mk(p, N_NULL, t->pos);
    case K_MY: p->i++; return mk(p, N_MY, t->pos);
    case K_BASE: {
      p->i++;
      n = mk(p, N_BASECALL, t->pos);
      if (!eat(p, T_DOT)) return wrong(p, E_BASE_CALL, "", "");
      Token *m = cur(p);
      if (!m->str || m->type == T_STR) return wrong(p, E_BASE_CALL, "", "");
      n->str = m->str;
      p->i++;
      if (!eat(p, T_LP)) return wrong(p, E_BASE_CALL, "", "");
      Nodes l = {0};
      items(p, T_RP, ")", &l);
      n->list = l.v; n->n = l.n;
      return n;
    }
    case T_LP: {
      p->i++;
      Saved s = open(p);
      n = expr(p);
      if (!at(p, T_RP)) wrong(p, E_CLOSE, ")", "");
      else p->i++;
      shut(p, s);
      n->paren = true;
      return n;
    }
    case T_LB: {
      p->i++;
      Nodes l = {0};
      items(p, T_RB, "]", &l);
      n = mk(p, N_LIST, t->pos);
      n->list = l.v; n->n = l.n;
      for (int i = 0; i < l.n; i++) if (l.v[i]->depth >= n->depth) n->depth = (uint16_t)(l.v[i]->depth + 1);
      return n;
    }
    case T_LC: p->i++; return map_literal(p);
    case K_FUN: p->i++; return function(p, t->pos, NULL);
    default: return wrong(p, E_UNEXPECTED, "", "");
  }
}

static Node *postfix(Parser *p) {
  Node *n = primary(p);
  for (;;) {
    Token *t = cur(p);
    if (t->type == T_LP) {
      p->i++;
      Nodes l = {0};
      items(p, T_RP, ")", &l);
      Node *c = two(p, N_CALL, 0, n->type == N_PROP ? n->pos : t->pos, n, NULL);
      if (c->type == N_ERROR) return c;
      if (n->type != N_PROP) c->pos = n->pos;
      c->list = l.v; c->n = l.n;
      for (int i = 0; i < l.n; i++) if (l.v[i]->depth >= c->depth) c->depth = (uint16_t)(l.v[i]->depth + 1);
      n = c;
    } else if (t->type == T_LB) {
      p->i++;
      Saved s = open(p);
      Node *k;
      int rpos = cur(p)->pos;
      if (at(p, T_RB)) k = wrong(p, E_UNEXPECTED, "", "");
      else if (at(p, T_DOTDOT) || at(p, T_DOTDOTLT)) { /* a[..<3] starts at the first item */
        bool less = at(p, T_DOTDOTLT);
        p->i++;
        k = two(p, N_RANGE, 0, rpos, mk(p, N_NUM, rpos), binary(p, 6));
        k->flag = less;
      } else k = expr(p);
      /* a[2..] reads to the end */
      if (at(p, T_DOTDOT) && raw(p, p->i + 1)->type == T_RB) {
        p->i++;
        Node *end = mk(p, N_NUM, rpos);
        end->num = -1;
        k = two(p, N_RANGE, 0, rpos, k, end);
      }
      if (!at(p, T_RB)) wrong(p, E_CLOSE, "]", "");
      else p->i++;
      shut(p, s);
      n = two(p, N_INDEX, 0, t->pos, n, k);
    } else if (t->type == T_DOT || t->type == T_QDOT) {
      p->i++;
      Token *m = cur(p);
      if (!m->str || m->type == T_STR) return wrong(p, E_FIELD_NAME, "", "");
      p->i++;
      n = two(p, N_PROP, 0, m->pos, n, NULL);
      n->str = m->str;
      n->flag = t->type == T_QDOT;
    } else return n;
    if (n->type == N_ERROR) return n;
  }
}

static Node *unary(Parser *p);
static Node *power(Parser *p) {
  Node *n = postfix(p);
  if (at(p, T_CARET)) {
    int pos = cur(p)->pos;
    p->i++;
    skip_nl(p);
    n = two(p, N_BIN, T_CARET, pos, n, unary(p));
  }
  return n;
}
static Node *unary(Parser *p) {
  Token *t = cur(p);
  if (t->type == T_MINUS || t->type == T_BANG || t->type == T_PLUS) {
    if (++p->depth > DEPTH_PARSE) return stop_at(p, t->pos, E_TOO_DEEP, "", "");
    p->i++;
    Node *a = unary(p);
    p->depth--;
    if (t->type == T_PLUS) return a;
    if (t->type == T_MINUS && a->type == N_NUM && !a->paren) { a->num = -a->num; a->pos = t->pos; return a; }
    return two(p, t->type == T_MINUS ? N_NEG : N_NOT, 0, t->pos, a, NULL);
  }
  return power(p);
}

static int level(int type) {
  switch (type) {
    case T_STAR: case T_SLASH: case T_PCT: case K_DIV: return 7;
    case T_PLUS: case T_MINUS: return 6;
    case T_DOTDOT: case T_DOTDOTLT: return 5;
    case T_EQ: case T_NE: case T_LT: case T_LE: case T_GT: case T_GE: case K_IN: case T_NIN: case K_IS: return 4;
    case T_ANDAND: return 3;
    case T_OROR: return 2;
    case T_QQ: return 1;
    default: return 0;
  }
}

static Node *binary(Parser *p, int min) {
  Node *n = unary(p);
  for (;;) {
    Token *t = cur(p);
    int lv = level(t->type);
    if (!lv || lv < min) return n;
    if (lv == 5 && raw(p, p->i + 1)->type == T_RB) return n; /* a[1..] */
    if (lv == 4 && n->type == N_NOT && !n->paren) return stop_at(p, n->pos, E_NOT_PAREN, "", "");
    p->i++;
    skip_nl(p);
    if (lv == 4 && t->type == K_IS) {
      Node *k = postfix(p);
      n = two(p, N_BIN, K_IS, t->pos, n, k);
    } else {
      Node *b = binary(p, lv + 1);
      if (lv == 3) n = two(p, N_AND, 0, t->pos, n, b);
      else if (lv == 2) n = two(p, N_OR, 0, t->pos, n, b);
      else if (lv == 1) { /* in `list[9] ?? x` a missing position counts as null */
        Node *left = n->type == N_COAL && !n->paren ? n->b : n;
        if (left->type == N_INDEX) left->flag = true;
        n = two(p, N_COAL, 0, t->pos, n, b);
      }
      else if (lv == 5) {
        n = two(p, N_RANGE, 0, t->pos, n, b);
        n->flag = t->type == T_DOTDOTLT;
        if (n->type == N_RANGE && word(p, "by")) n->c = binary(p, 6);
      } else n = two(p, N_BIN, t->type, t->pos, n, b);
    }
    if (n->type == N_ERROR) return n;
    if (lv == 4 && level(cur(p)->type) == 4) return stop_at(p, cur(p)->pos, E_CHAIN, "", "");
  }
}

/* (a, b) => ... : is the bracket at the cursor a parameter list? */
static bool lambda_ahead(Parser *p) {
  Token *t = cur(p);
  if (p->noarrow) return false;
  if (t->type == T_ID) return raw(p, p->i + 1)->type == T_ARROW;
  if (t->type != T_LP) return false;
  int d = 0;
  for (int j = p->i; j < p->t.n; j++) {
    int k = p->t.v[j].type;
    if (k == T_LP || k == T_LB || k == T_LC) d++;
    if (k == T_RP || k == T_RB || k == T_RC) if (--d == 0) return raw(p, j + 1)->type == T_ARROW;
  }
  return false;
}

static Node *expr(Parser *p) {
  Token *t = cur(p);
  Node *n;
  if (++p->depth > DEPTH_PARSE) return stop_at(p, t->pos, E_TOO_DEEP, "", "");
  if (lambda_ahead(p)) n = function(p, t->pos, NULL);
  else if (t->type == K_PICK) { p->i++; n = pick(p, true); }
  else if (t->type == K_EACH) { p->i++; n = each(p, true); }
  else if (t->type == K_TRY) {
    p->i++;
    if (raw(p, p->i)->type == T_NL && !p->nest) n = wrong(p, E_TRY_VALUE, "", "");
    else {
      Node *a = expr(p);
      if (!eat(p, K_ELSE)) n = wrong(p, E_TRY_VALUE, "", "");
      else n = two(p, N_TRYELSE, 0, t->pos, a, expr(p));
    }
  } else {
    n = binary(p, 1);
    if (at(p, T_QUEST)) {
      int pos = cur(p)->pos;
      p->i++;
      skip_nl(p);
      Node *a = expr(p);
      if (!eat(p, T_COLON)) n = wrong(p, E_COND_COLON, "", "");
      else {
        skip_nl(p);
        Node *c = n;
        n = two(p, N_COND, 0, pos, c, a);
        if (n->type != N_ERROR) {
          n->c = expr(p);
          if (n->c->depth >= n->depth) n->depth = (uint16_t)(n->c->depth + 1);
        }
      }
    }
  }
  p->depth--;
  return n;
}

/* ---- functions ---- */
static void params(Parser *p, Nodes *out) {
  Saved s = open(p);
  while (!at(p, T_RP) && !at(p, T_EOF)) {
    Node *x = mk(p, N_PARAM, cur(p)->pos);
    x->flag = eat(p, T_ELLIPSIS);
    x->str = name(p);
    if (!x->flag && eat(p, T_ASSIGN)) x->a = expr(p);
    if (out->n && out->v[out->n - 1]->flag) stop_at(p, x->pos, E_REST_LAST, "", "");
    else if (out->n && out->v[out->n - 1]->a && !x->a && !x->flag) stop_at(p, x->pos, E_DEFAULT_LAST, x->str->s, "");
    for (int i = 0; i < out->n; i++) if (out->v[i]->str == x->str) stop_at(p, x->pos, E_DUPLICATE, x->str->s, "");
    add(p, out, x);
    if (!eat(p, T_COMMA)) break;
  }
  if (!at(p, T_RP)) wrong(p, E_CLOSE, ")", "");
  else p->i++;
  shut(p, s);
}

static Node *body_of(Parser *p, const char *what, int pos) {
  Node *b;
  if (eat(p, T_ARROW)) {
    Nodes l = {0};
    int d = p->depth;
    if (raw(p, p->i)->type == T_NL) return stop_at(p, raw(p, p->i - 1)->pos, E_ARROW_LINE, "", "");
    Node *s = statement(p, true);
    p->depth = d;
    if (s->type == N_EXPR) { s->type = N_GIVE; }
    add(p, &l, s);
    b = mk(p, N_BLOCK, pos);
    b->list = l.v; b->n = l.n;
    b->depth = (uint16_t)(s->depth + 1);
    return b;
  }
  Saved s = {p->nest, p->noarrow};
  p->nest = 0;
  p->noarrow = false;
  if (raw(p, p->i)->type != T_NL) b = wrong(p, E_BODY, what, "");
  else {
    b = block(p);
    need_end(p, what, pos);
  }
  shut(p, s);
  return b;
}

/* The name, if any, is already consumed. Accepts (a, b) ... and the short x => ... */
static Node *function(Parser *p, int pos, Str *fname) {
  Node *n = mk(p, N_FUN, pos);
  Nodes l = {0};
  n->str = fname;
  if (at(p, T_ID) && !fname) {
    Node *x = mk(p, N_PARAM, cur(p)->pos);
    x->str = name(p);
    add(p, &l, x);
  } else if (eat(p, T_LP)) params(p, &l);
  else return wrong(p, E_PARAMS, "", "");
  n->list = l.v; n->n = l.n;
  n->a = body_of(p, "fun", pos);
  if (n->a->depth >= n->depth) n->depth = (uint16_t)(n->a->depth + 1);
  return n;
}

/* ---- statements ---- */
static Node *one_line(Parser *p) { /* after => */
  Nodes l = {0};
  if (raw(p, p->i)->type == T_NL) return stop_at(p, raw(p, p->i - 1)->pos, E_ARROW_LINE, "", "");
  Node *b = mk(p, N_BLOCK, cur(p)->pos);
  add(p, &l, statement(p, false));
  b->list = l.v; b->n = l.n;
  b->flag = true;
  return b;
}

static bool closer(int type) { return type == K_END || type == K_ELSE || type == K_RESCUE || type == K_ALWAYS || type == T_EOF; }

static Node *block(Parser *p) {
  Node *b = mk(p, N_BLOCK, cur(p)->pos);
  Nodes l = {0};
  int depth = p->depth, saved = p->stmt;
  bool arm = p->inarm;
  p->inarm = false; /* inarm: a one-line `when` directly inside a pick arm must not take the arm's `else` */
  p->depth++;
  if (p->depth > DEPTH_PARSE) return stop_at(p, b->pos, E_TOO_DEEP, "", "");
  int want = p->indent ? p->indent[0] + 1 : 0;
  if (p->indent) p->indent[0] = want;
  for (;;) {
    while (raw(p, p->i)->type == T_NL || raw(p, p->i)->type == T_SEMI) p->i++;
    if (closer(cur(p)->type)) break;
    mark(p, want);
    p->stmt = p->i;
    add(p, &l, statement(p, false));
    int k = cur(p)->type;
    if (k != T_NL && k != T_SEMI && k != T_EOF) wrong(p, E_UNEXPECTED, "", "");
  }
  if (p->indent) { p->indent[0] = want - 1; mark(p, want - 1); }
  p->stmt = saved;
  p->depth = depth;
  p->inarm = arm;
  b->list = l.v; b->n = l.n;
  return b;
}

static Node *body(Parser *p, const char *what, int pos) { /* => statement, or lines and end */
  if (eat(p, T_ARROW)) return one_line(p);
  if (raw(p, p->i)->type != T_NL) return wrong(p, E_BODY, what, "");
  Node *b = block(p);
  need_end(p, what, pos);
  return b;
}

static bool short_else(Parser *p, int i) { /* `else => ...` or `else when ... => ...` */
  if (raw(p, i + 1)->type == T_ARROW) return true;
  if (raw(p, i + 1)->type != K_WHEN) return false;
  int d = 0;
  for (i += 2; i < p->t.n; i++) {
    int k = p->t.v[i].type;
    if (k == T_LP || k == T_LB || k == T_LC || k == T_IOPEN) d++;
    else if (k == T_RP || k == T_RB || k == T_RC || k == T_ICLOSE) d--;
    else if (d == 0 && k == T_ARROW) return true;
    else if (d == 0 && k == T_NL) return false;
  }
  return false;
}

static Node *when(Parser *p, int pos) {
  Node *n = mk(p, N_WHEN, pos);
  Nodes conds = {0}, blocks = {0};
  add(p, &conds, header(p));
  int want = p->indent ? p->indent[0] : 0;
  if (eat(p, T_ARROW)) {
    add(p, &blocks, one_line(p));
    while (!p->inarm) {
      int j = p->i;
      while (raw(p, j)->type == T_NL) j++;
      if (raw(p, j)->type != K_ELSE || !short_else(p, j)) break;
      p->i = j;
      mark(p, want);
      p->i++;
      bool more = eat(p, K_WHEN);
      add(p, &conds, more ? header(p) : NULL);
      p->i++;
      add(p, &blocks, one_line(p));
      if (!more) break;
    }
  } else {
    if (raw(p, p->i)->type != T_NL) return wrong(p, E_BODY, "when", "");
    add(p, &blocks, block(p));
    while (at(p, K_ELSE)) {
      p->i++;
      bool more = eat(p, K_WHEN);
      add(p, &conds, more ? header(p) : NULL);
      if (at(p, T_ARROW)) return stop_at(p, cur(p)->pos, E_ELSE_FORM, "", "");
      if (raw(p, p->i)->type != T_NL) return wrong(p, E_BODY, "else", "");
      add(p, &blocks, block(p));
      if (!more) break;
    }
    need_end(p, "when", pos);
  }
  n->list = conds.v; n->n = conds.n;
  n->extra = blocks.v; n->nx = blocks.n;
  return n;
}

static Node *pick(Parser *p, bool value) {
  int pos = raw(p, p->i - 1)->pos;
  Node *n = mk(p, N_PICK, pos);
  Nodes arms = {0};
  bool has_else = false;
  n->flag = value;
  if (raw(p, p->i)->type != T_NL) n->a = header(p);
  if (raw(p, p->i)->type != T_NL && !p->nest) return wrong(p, E_BODY, "pick", "");
  Saved s = {p->nest, p->noarrow};
  bool arm = p->inarm;
  int want = p->indent ? p->indent[0] + 1 : 0;
  if (p->indent) p->indent[0] = want;
  p->nest = 0;
  p->noarrow = false;
  for (;;) {
    skip_nl(p);
    if (at(p, K_END) || at(p, T_EOF)) break;
    mark(p, want);
    p->stmt = p->i;
    Node *a = mk(p, N_ARM, cur(p)->pos);
    Nodes pats = {0};
    if (has_else) return stop_at(p, a->pos, E_ELSE_LAST, "", "");
    if (eat(p, K_ELSE)) a->flag = has_else = true;
    else {
      do {
        Token *t = cur(p);
        Node *q = mk(p, N_PAT, t->pos);
        q->op = T_EQ;
        if (n->a && (level(t->type) == 4 || t->type == T_NIN)) { q->op = t->type; p->i++; }
        q->a = q->op == K_IS ? postfix(p) : header(p);
        add(p, &pats, q);
      } while (eat(p, T_COMMA));
    }
    a->list = pats.v; a->n = pats.n;
    if (value) {
      if (!eat(p, T_ARROW)) return wrong(p, raw(p, p->i)->type == T_NL ? E_PICK_BLOCK : E_ARM, "", "");
      if (raw(p, p->i)->type == T_NL) return stop_at(p, raw(p, p->i - 1)->pos, E_ARROW_LINE, "", "");
      a->a = expr(p);
      if (a->a->depth >= n->depth) n->depth = (uint16_t)(a->a->depth + 1);
    } else if (eat(p, T_ARROW)) {
      p->inarm = true;
      a->a = one_line(p);
      p->inarm = arm;
    } else if (raw(p, p->i)->type == T_NL) {
      a->a = block(p);
      need_end(p, "pick", a->pos);
    } else return wrong(p, E_ARM, "", "");
    add(p, &arms, a);
    if (!at(p, T_NL) && !at(p, T_EOF) && !at(p, K_END)) return wrong(p, E_UNEXPECTED, "", "");
  }
  if (p->indent) { p->indent[0] = want - 1; mark(p, want - 1); }
  need_end(p, "pick", pos);
  shut(p, s);
  if (!p->vm->diag.set && !arms.n) return stop_at(p, pos, E_PICK_EMPTY, "", "");
  if (!p->vm->diag.set && value && !has_else) return stop_at(p, pos, E_PICK_ELSE, "", "");
  n->list = arms.v; n->n = arms.n;
  return n;
}

static Node *let(Parser *p, bool konst, int pos) {
  Node *n = mk(p, N_LET, pos);
  n->flag = konst;
  Nodes l = {0};
  if (eat(p, T_LB)) { Node *q = names_pattern(p, T_RB, "]"); n->op = 1; n->list = q->list; n->n = q->n; }
  else if (eat(p, T_LC)) { Node *q = names_pattern(p, T_RC, "}"); n->op = 2; n->list = q->list; n->n = q->n; }
  else {
    Node *x = mk(p, N_NAME, cur(p)->pos);
    x->str = name(p);
    add(p, &l, x);
    n->list = l.v; n->n = 1;
  }
  if (eat(p, T_ASSIGN)) { skip_nl(p); n->a = expr(p); }
  else if (konst || n->op) return wrong(p, E_LET_VALUE, "", "");
  return n;
}

static bool target_ok(Node *n) {
  if (n->type == N_NAME || n->type == N_INDEX) return true;
  if (n->type == N_PROP) return !n->flag;
  if (n->type == N_LIST && n->n) {
    for (int i = 0; i < n->n; i++) if (n->list[i]->type == N_LIST || !target_ok(n->list[i])) return false;
    return true;
  }
  return false;
}

static bool is_method(const char *s) {
  static const char *const m[] = {"GET", "POST", "PUT", "PATCH", "DELETE", "HEAD", "OPTIONS"};
  for (int i = 0; i < 7; i++) if (!strcmp(m[i], s)) return true;
  return false;
}

static Node *serve(Parser *p, int pos) {
  Node *n = mk(p, N_SERVE, pos);
  Nodes l = {0};
  n->a = expr(p);
  if (eat(p, T_COMMA)) n->b = expr(p);
  if (raw(p, p->i)->type != T_NL) return wrong(p, E_BODY, "serve", "");
  int want = p->indent ? p->indent[0] + 1 : 0;
  if (p->indent) p->indent[0] = want;
  for (;;) {
    skip_nl(p);
    if (at(p, K_END) || at(p, T_EOF)) break;
    mark(p, want);
    p->stmt = p->i;
    Token *t = cur(p);
    if (t->type != T_ID || !is_method(t->str->s) || raw(p, p->i + 1)->type != T_STR) return wrong(p, E_ROUTE, "", "");
    p->i++;
    Node *r = mk(p, N_ROUTE, t->pos), *f = mk(p, N_FUN, t->pos), *q = mk(p, N_PARAM, t->pos);
    r->str = t->str;
    r->a = primary(p);
    if (r->a->str && (!r->a->str->len || r->a->str->s[0] != '/')) return stop_at(p, r->a->pos, E_ROUTE_PATH, "", "");
    q->str = str_intern(p->vm, "req", 3);
    Nodes one = {0};
    add(p, &one, q);
    f->list = one.v; f->n = 1;
    f->str = r->a->str;
    f->a = body_of(p, t->str->s, t->pos);
    r->b = f;
    add(p, &l, r);
    if (!at(p, T_NL) && !at(p, T_EOF)) return wrong(p, E_UNEXPECTED, "", "");
  }
  if (p->indent) { p->indent[0] = want - 1; mark(p, want - 1); }
  need_end(p, "serve", pos);
  if (!p->vm->diag.set && !l.n) return stop_at(p, pos, E_ROUTE, "", "");
  n->extra = l.v; n->nx = l.n;
  return n;
}

static Node *kind(Parser *p, int pos) {
  Node *n = mk(p, N_KIND, pos);
  Nodes ps = {0}, members = {0};
  n->str = name(p);
  if (eat(p, T_LP)) params(p, &ps);
  n->list = ps.v; n->n = ps.n;
  if (word(p, "from")) {
    if (raw(p, p->i)->type == T_NL) return stop_at(p, raw(p, p->i - 1)->end, E_KIND_FROM, "", "");
    Node *c = postfix(p);
    if (p->vm->diag.set) return c;
    if (c->type != N_CALL) return stop_at(p, c->pos, E_KIND_FROM, "", "");
    n->a = c->a;
    n->b = c;
  }
  if (raw(p, p->i)->type != T_NL) return wrong(p, E_BODY, "kind", "");
  int want = p->indent ? p->indent[0] + 1 : 0;
  if (p->indent) p->indent[0] = want;
  for (;;) {
    skip_nl(p);
    if (at(p, K_END) || at(p, T_EOF)) break;
    mark(p, want);
    p->stmt = p->i;
    Token *t = cur(p);
    Node *m;
    if (eat(p, K_LET)) {
      m = let(p, false, t->pos);
      if (m->type == N_LET && m->op) return stop_at(p, t->pos, E_KIND_MEMBER, "", "");
    } else if (eat(p, K_FUN)) {
      Token *q = cur(p);
      if (q->type >= K_FIRST) p->i++; /* methods may reuse words such as `end` because they follow a dot */
      m = function(p, t->pos, q->type >= K_FIRST ? q->str : name(p));
    } else return wrong(p, E_KIND_MEMBER, "", "");
    if (p->vm->diag.set) return m;
    Str *s = m->type == N_LET ? m->list[0]->str : m->str;
    for (int i = 0; i < members.n; i++) {
      Node *o = members.v[i];
      if ((o->type == N_LET ? o->list[0]->str : o->str) == s) return stop_at(p, t->pos, E_DUPLICATE, s->s, "");
    }
    for (int i = 0; i < ps.n; i++) if (ps.v[i]->str == s) return stop_at(p, t->pos, E_DUPLICATE, s->s, "");
    add(p, &members, m);
    if (!at(p, T_NL) && !at(p, T_EOF)) return wrong(p, E_UNEXPECTED, "", "");
  }
  if (p->indent) { p->indent[0] = want - 1; mark(p, want - 1); }
  need_end(p, "kind", pos);
  n->extra = members.v; n->nx = members.n;
  return n;
}

static Node *statement1(Parser *p, bool value) {
  Token *t = cur(p);
  int pos = t->pos;
  Node *n;
  switch (t->type) {
    case T_ID: { /* print "hi" without parentheses */
      int k = raw(p, p->i + 1)->type;
      if (t->str->len == 5 && !memcmp(t->str->s, "print", 5) && (k == T_STR || k == T_ISTART || k == T_NUM || k == T_ID || k == K_TRUE || k == K_FALSE || k == K_NULL || k == K_MY || k == T_NL || k == T_EOF))
        return stop_at(p, pos, E_PRINT, "", "");
      break;
    }
    case K_LET: p->i++; return let(p, false, pos);
    case K_CONST: p->i++; return let(p, true, pos);
    case K_FUN:
      if (raw(p, p->i + 1)->type == T_ID || raw(p, p->i + 1)->type >= K_FIRST) {
        p->i++;
        Str *s = name(p);
        n = function(p, pos, s);
        n->flag = true; /* a declaration */
        return n;
      }
      break;
    case K_GIVE: {
      p->i++;
      n = mk(p, N_GIVE, pos);
      int k = cur(p)->type;
      if (k != T_NL && k != T_EOF && k != T_SEMI) n->a = expr(p);
      return n;
    }
    case K_FAIL: p->i++; n = mk(p, N_FAIL, pos); n->a = expr(p); return n;
    case K_WHEN: p->i++; return when(p, pos);
    case K_PICK: if (value) break; p->i++; return pick(p, false);
    case K_EACH: {
      if (value) break;
      p->i++;
      n = each(p, false);
      if (n->type == N_EACH) n->c = body(p, "each", pos);
      return n;
    }
    case K_REPEAT: {
      p->i++;
      n = mk(p, N_REPEAT, pos);
      n->a = header(p);
      if (word(p, "as")) n->str = name(p);
      n->c = body(p, "repeat", pos);
      return n;
    }
    case K_WHILE: case K_UNTIL:
      p->i++;
      n = mk(p, N_WHILE, pos);
      n->flag = t->type == K_UNTIL;
      n->a = header(p);
      n->c = body(p, t->type == K_UNTIL ? "until" : "while", pos);
      return n;
    case K_STOP: p->i++; return mk(p, N_STOP, pos);
    case K_SKIP: p->i++; return mk(p, N_SKIP, pos);
    case K_TRY: {
      if (raw(p, p->i + 1)->type != T_NL) break;
      p->i++;
      n = mk(p, N_TRY, pos);
      n->a = block(p);
      if (eat(p, K_RESCUE)) {
        if (at(p, T_ID)) n->str = name(p);
        if (raw(p, p->i)->type != T_NL) return wrong(p, E_BODY, "rescue", "");
        n->b = block(p);
      }
      if (eat(p, K_ALWAYS)) {
        if (raw(p, p->i)->type != T_NL) return wrong(p, E_BODY, "always", "");
        n->c = block(p);
      }
      if (!n->b && !n->c) return wrong(p, E_TRY_RESCUE, "", "");
      need_end(p, "try", pos);
      return n;
    }
    case K_USE: {
      p->i++;
      n = mk(p, N_USE, pos);
      if (!at(p, T_STR)) return wrong(p, E_USE_PATH, "", "");
      n->a = primary(p);
      if (word(p, "as")) n->str = name(p);
      else {
        const char *s = n->a->str->s, *b = s;
        for (const char *q = s; *q; q++) if (*q == '/') b = q + 1;
        const char *dot = strchr(b, '.');
        int len = dot ? (int)(dot - b) : (int)strlen(b);
        if (!is_ident(b, len)) return stop_at(p, n->a->pos, E_USE_AS, "", "");
        n->str = str_intern(p->vm, b, len);
      }
      return n;
    }
    case K_KIND: p->i++; return kind(p, pos);
    case K_SERVE: p->i++; return serve(p, pos);
    case K_TEST: {
      p->i++;
      n = mk(p, N_TEST, pos);
      if (!at(p, T_STR)) return wrong(p, E_TEST_NAME, "", "");
      n->str = cur(p)->str;
      p->i++;
      Node *f = mk(p, N_FUN, pos);
      f->str = n->str;
      f->a = body(p, "test", pos);
      n->a = f;
      return n;
    }
    case K_CHECK:
      p->i++;
      n = mk(p, N_CHECK, pos);
      n->a = expr(p);
      if (eat(p, T_COMMA)) n->b = expr(p);
      return n;
    case K_ELSE: return stop_at(p, pos, E_STRAY_ELSE, "", "");
    default: break;
  }
  Node *e = expr(p);
  Token *o = cur(p);
  if (o->type >= T_ASSIGN && o->type <= T_PCTEQ) {
    if (e->type == N_STR || e->type == N_NUM || !target_ok(e) || (e->type == N_LIST && o->type != T_ASSIGN))
      return stop_at(p, e->pos, e->type == N_PROP ? E_SAFE_ASSIGN : E_ASSIGN_TARGET, "", "");
    p->i++;
    skip_nl(p);
    static const uint8_t ops[] = {0, T_PLUS, T_MINUS, T_STAR, T_SLASH, T_PCT};
    n = mk(p, N_ASSIGN, o->pos);
    n->op = ops[o->type - T_ASSIGN];
    n->a = e;
    n->b = expr(p);
    return n;
  }
  n = mk(p, N_EXPR, pos);
  n->a = e;
  n->depth = e->depth;
  return n;
}

static Node *statement(Parser *p, bool value) {
  if (++p->depth > DEPTH_PARSE) return stop_at(p, cur(p)->pos, E_TOO_DEEP, "", "");
  Node *n = statement1(p, value);
  p->depth--;
  return n;
}

Node *parse(Parser *p) {
  if (p->indent) p->indent[0] = -1;
  Node *b = block(p);
  if (!p->vm->diag.set && !at(p, T_EOF)) {
    p->stmt = p->i;
    stop_at(p, cur(p)->pos, at(p, K_END) ? E_STRAY_END : at(p, K_ELSE) ? E_STRAY_ELSE : E_STRAY_RESCUE, "", "");
  }
  return b;
}

/* ---- formatter: fixes indentation and trailing spaces, keeps everything else ---- */
bool format_source(VM *vm, Unit *u, Buf *out) {
  Arena *a = NULL;
  Parser p = {.vm = vm, .unit = u, .mem = &a};
  size_t lines = (size_t)u->nlines + 2;
  p.indent = xmalloc(sizeof(int) * lines);
  for (size_t i = 0; i < lines; i++) p.indent[i] = -1;
  bool ok = lex(vm, u, &p.t);
  if (ok) { parse(&p); ok = !vm->diag.set; }
  if (ok) {
    /* bracket depth at the start of each line, and lines that begin inside a triple-quoted text */
    int *nest = xmalloc(sizeof(int) * lines);
    bool *inside = xmalloc(lines);
    memset(nest, 0, sizeof(int) * lines);
    memset(inside, 0, lines);
    int d = 0, last = 1;
    for (int i = 0; i < p.t.n; i++) {
      Token *t = &p.t.v[i];
      int line, col, endline;
      unit_place(u, t->pos, &line, &col);
      while (last < line) nest[++last] = d;
      if (t->type == T_RP || t->type == T_RB || t->type == T_RC) {
        d--;
        if (i && p.t.v[i - 1].type == T_NL) nest[line] = d;
      }
      if (t->type == T_LP || t->type == T_LB || t->type == T_LC) d++;
      if (t->type == T_STR || t->type == T_ISTART || t->type == T_IEND) {
        int from = line;
        if (t->type == T_ISTART) {
          int j = i, k = 0;
          for (; j < p.t.n; j++) { if (p.t.v[j].type == T_ISTART) k++; if (p.t.v[j].type == T_IEND && --k == 0) break; }
          unit_place(u, p.t.v[j].pos, &endline, &col);
        } else unit_place(u, t->end - 1, &endline, &col);
        for (int k = from + 1; k <= endline && k < (int)lines; k++) inside[k] = true;
      }
    }
    int base = 0;
    for (int line = 1; line <= u->nlines; line++) {
      int start, len = unit_line(u, line, &start);
      const char *s = u->text + start;
      if (inside[line]) { buf_add(out, s, (size_t)len); buf_c(out, '\n'); continue; }
      int k = 0;
      while (k < len && (s[k] == ' ' || s[k] == '\t')) k++;
      while (len > k && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r')) {
        if (line < u->nlines && inside[line + 1]) break;
        len--;
      }
      if (k < len) {
        int want = p.indent[line];
        if (line == 1 && s[k] == '#') want = 0; /* #! */
        else if (want >= 0) { base = want; }
        else if (s[k] == '-' && k + 1 < len && s[k + 1] == '-' && !nest[line]) { /* comments follow the next statement */
          want = base;
          for (int j = line + 1; j <= u->nlines; j++) {
            if (p.indent[j] < 0) continue;
            int js, jl = unit_line(u, j, &js), q = 0;
            const char *w = u->text + js;
            while (q < jl && (w[q] == ' ' || w[q] == '\t')) q++;
            bool closes = !strncmp(w + q, "end", 3) || !strncmp(w + q, "else", 4) || !strncmp(w + q, "rescue", 6) || !strncmp(w + q, "always", 6);
            want = p.indent[j] + closes;
            break;
          }
        } else want = base + (nest[line] > 0 ? nest[line] : (s[k] == ')' || s[k] == ']' || s[k] == '}') ? 0 : 1);
        for (int j = 0; j < want * 4; j++) buf_c(out, ' ');
        buf_add(out, s + k, (size_t)(len - k));
      }
      buf_c(out, '\n');
    }
    while (out->n > 1 && out->s[out->n - 1] == '\n' && out->s[out->n - 2] == '\n') out->n--;
    free(nest);
    free(inside);
  }
  free(p.indent);
  free(p.t.v);
  arena_free(&a);
  return ok;
}
