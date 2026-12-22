/* Caiman 3 - JSON reading and writing. */
#include "caiman.h"

static void quote(Buf *b, Str *s) {
  static const char h[] = "0123456789abcdef";
  buf_c(b, '"');
  for (int i = 0; i < s->len; i++) {
    unsigned char c = (unsigned char)s->s[i];
    if (c == '"' || c == '\\') { buf_c(b, '\\'); buf_c(b, (char)c); }
    else if (c == '\n') buf_s(b, "\\n");
    else if (c == '\r') buf_s(b, "\\r");
    else if (c == '\t') buf_s(b, "\\t");
    else if (c < 32 || c == 127) { buf_s(b, "\\u00"); buf_c(b, h[c >> 4]); buf_c(b, h[c & 15]); }
    else buf_c(b, (char)c);
  }
  buf_c(b, '"');
}
static void line(Buf *b, int pretty) { if (pretty) { buf_c(b, '\n'); for (int i = 1; i < pretty; i++) buf_s(b, "  "); } }

static bool put(VM *vm, Buf *b, Value v, int pretty, int depth) {
  char t[48];
  if (depth > 200) return fail(vm, "json", E_JSON_DEEP, "", "", "");
  if (b->n > TEXT_MAX) return fail(vm, "memory", E_TEXT_BIG, "", "", "");
  int in = pretty ? pretty + 1 : 0;
  if (IS_NUM(v)) {
    double d = as_num(v);
    if (d - d != 0) return fail(vm, "json", E_JSON_TYPE, "infinity", "", "");
    buf_add(b, t, (size_t)fmt_num(d, t));
    return true;
  }
  if (IS_BOOL(v)) { buf_s(b, v == V_TRUE ? "true" : "false"); return true; }
  if (IS_NULL(v)) { buf_s(b, "null"); return true; }
  if (IS_STR(v)) { quote(b, AS_STR(v)); return true; }
  if (IS_LIST(v)) {
    List *l = AS_LIST(v);
    buf_c(b, '[');
    for (int i = 0; i < l->n; i++) { if (i) buf_c(b, ','); line(b, in); if (!put(vm, b, l->v[i], in, depth + 1)) return false; }
    if (l->n) line(b, pretty);
    buf_c(b, ']');
    return true;
  }
  if (IS_MAP(v) || IS_T(v, O_INST)) {
    Map *m = IS_MAP(v) ? AS_MAP(v) : AS_INST(v)->kind->fields;
    bool first = true;
    buf_c(b, '{');
    for (int i = 0; i < m->used; i++) {
      Value k = m->e[i].key, x = m->e[i].val;
      if (k == V_UNDEF) continue;
      if (!IS_MAP(v)) x = AS_INST(v)->f[(int)as_num(x)];
      if (!first) buf_c(b, ',');
      first = false;
      line(b, in);
      if (IS_STR(k)) quote(b, AS_STR(k));
      else { buf_c(b, '"'); put(vm, b, k, 0, depth + 1); buf_c(b, '"'); }
      buf_s(b, pretty ? ": " : ":");
      if (!put(vm, b, x, in, depth + 1)) return false;
    }
    if (!first) line(b, pretty);
    buf_c(b, '}');
    return true;
  }
  return fail(vm, "json", E_JSON_TYPE, type_name(v), "", "");
}
bool json_write(VM *vm, Buf *b, Value v, int pretty) { return put(vm, b, v, pretty, 0); }

typedef struct { VM *vm; const char *s; int n, i, depth; } J;
static bool bad(J *j) {
  int l = 1, c = 1;
  char a[24], b[24];
  for (int k = 0; k < j->i && k < j->n; k++) { if (j->s[k] == '\n') { l++; c = 1; } else if (((unsigned char)j->s[k] & 0xC0) != 0x80) c++; }
  fmt_num(l, a); fmt_num(c, b);
  return fail(j->vm, "json", E_JSON, a, b, "");
}
static void blank(J *j) { while (j->i < j->n && (j->s[j->i] == ' ' || j->s[j->i] == '\n' || j->s[j->i] == '\t' || j->s[j->i] == '\r')) j->i++; }
static int hex4(J *j) {
  int v = 0;
  if (j->i + 4 > j->n) return -1;
  for (int k = 0; k < 4; k++) {
    char c = j->s[j->i++];
    int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
    if (d < 0) return -1;
    v = v * 16 + d;
  }
  return v;
}
static bool text(J *j, Str **out) {
  Buf b = {0};
  for (j->i++; j->i < j->n && j->s[j->i] != '"';) {
    char c = j->s[j->i++];
    if ((unsigned char)c < 32) goto no;
    if (c != '\\') { buf_c(&b, c); continue; }
    c = j->i < j->n ? j->s[j->i++] : 0;
    switch (c) {
      case '"': case '\\': case '/': buf_c(&b, c); break;
      case 'n': buf_c(&b, '\n'); break; case 't': buf_c(&b, '\t'); break; case 'r': buf_c(&b, '\r'); break;
      case 'b': buf_c(&b, '\b'); break; case 'f': buf_c(&b, '\f'); break;
      case 'u': {
        int u = hex4(j);
        if (u < 0) goto no;
        if (u >= 0xD800 && u < 0xDC00) {
          if (j->i + 6 > j->n || j->s[j->i] != '\\' || j->s[j->i + 1] != 'u') goto no;
          j->i += 2;
          int lo = hex4(j);
          if (lo < 0xDC00 || lo > 0xDFFF) goto no;
          u = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00);
        }
        char t[4];
        int w = utf8_encode((uint32_t)u, t);
        if (!w) goto no;
        buf_add(&b, t, (size_t)w);
        break;
      }
      default: goto no;
    }
  }
  if (j->i >= j->n) goto no;
  j->i++;
  if (b.n < 64) { *out = str_intern(j->vm, b.s ? b.s : "", (int)b.n); buf_free(&b); }
  else *out = buf_str(j->vm, &b);
  return true;
no:
  buf_free(&b);
  return bad(j);
}
static bool value(J *j, Value *out) {
  blank(j);
  if (j->i >= j->n || ++j->depth > 200) return bad(j);
  char c = j->s[j->i];
  Str *s;
  if (c == '"') { if (!text(j, &s)) return false; *out = OBJ(s); }
  else if (c == '[') {
    List *l = list_new(j->vm, 0);
    j->i++; blank(j);
    if (j->i < j->n && j->s[j->i] == ']') j->i++;
    else for (;;) {
      Value v;
      if (!value(j, &v)) return false;
      list_add(j->vm, l, v);
      blank(j);
      if (j->i < j->n && j->s[j->i] == ',') { j->i++; continue; }
      if (j->i < j->n && j->s[j->i] == ']') { j->i++; break; }
      return bad(j);
    }
    *out = OBJ(l);
  } else if (c == '{') {
    Map *m = map_new(j->vm);
    j->i++; blank(j);
    if (j->i < j->n && j->s[j->i] == '}') j->i++;
    else for (;;) {
      Value v;
      blank(j);
      if (j->i >= j->n || j->s[j->i] != '"' || !text(j, &s)) return bad(j);
      blank(j);
      if (j->i >= j->n || j->s[j->i] != ':') return bad(j);
      j->i++;
      if (!value(j, &v)) return false;
      map_set(j->vm, m, OBJ(s), v);
      blank(j);
      if (j->i < j->n && j->s[j->i] == ',') { j->i++; continue; }
      if (j->i < j->n && j->s[j->i] == '}') { j->i++; break; }
      return bad(j);
    }
    *out = OBJ(m);
  } else if (j->n - j->i >= 4 && !memcmp(j->s + j->i, "true", 4)) { j->i += 4; *out = V_TRUE; }
  else if (j->n - j->i >= 5 && !memcmp(j->s + j->i, "false", 5)) { j->i += 5; *out = V_FALSE; }
  else if (j->n - j->i >= 4 && !memcmp(j->s + j->i, "null", 4)) { j->i += 4; *out = V_NULL; }
  else {
    int a = j->i, k = a;
    double d;
#define DIG(x) ((x) < j->n && j->s[x] >= '0' && j->s[x] <= '9')
    if (k < j->n && j->s[k] == '-') k++;
    if (!DIG(k) || (j->s[k] == '0' && DIG(k + 1))) return bad(j);
    while (DIG(k)) k++;
    if (k < j->n && j->s[k] == '.') { k++; if (!DIG(k)) return bad(j); while (DIG(k)) k++; }
    if (k < j->n && (j->s[k] == 'e' || j->s[k] == 'E')) { k++; if (k < j->n && (j->s[k] == '+' || j->s[k] == '-')) k++; if (!DIG(k)) return bad(j); while (DIG(k)) k++; }
    if (!parse_num(j->s + a, k - a, &d)) return bad(j);
    j->i = k;
    *out = num(d);
  }
  j->depth--;
  return true;
}
bool json_read(VM *vm, const char *s, int n, Value *out) {
  J j = {vm, s, n, 0, 0};
  if (!value(&j, out)) return false;
  blank(&j);
  return j.i == n ? true : bad(&j);
}
