/* Caiman 3 - turns source text into tokens. Interpolated text becomes a token run. */
#include "caiman.h"

static const char *const KEYWORDS[] = {
  "let", "const", "fun", "give", "when", "else", "pick", "each", "repeat",
  "while", "until", "in", "is", "end", "stop", "skip", "try", "rescue", "always", "fail",
  "use", "kind", "my", "base", "true", "false", "null", "div", "serve", "test", "check"
};

/* Words from other languages, and what to write here instead. */
static const struct { const char *word, *use; } HINTS[] = {
  {"say", "print"}, {"println", "print"}, {"echo", "print"}, {"puts", "print"}, {"console", "print"}, {"def", "fun"}, {"function", "fun"},
  {"func", "fun"}, {"fn", "fun"}, {"lambda", "x => x + 1"}, {"return", "give"}, {"if", "when"}, {"elif", "else when"},
  {"elseif", "else when"}, {"unless", "when"}, {"switch", "pick"}, {"match", "pick"}, {"for", "each"}, {"foreach", "each"},
  {"break", "stop"}, {"continue", "skip"}, {"import", "use"}, {"from", "use"}, {"require", "use"}, {"class", "kind"},
  {"self", "my"}, {"this", "my"}, {"super", "base"}, {"except", "rescue"}, {"catch", "rescue"}, {"finally", "always"},
  {"raise", "fail"}, {"throw", "fail"}, {"assert", "check"}, {"True", "true"}, {"False", "false"}, {"None", "null"},
  {"nil", "null"}, {"undefined", "null"}, {"and", "&&"}, {"or", "||"}, {"not", "!"}, {"var", "let"}, {"len", "count"},
  {"length", "count"}, {"input", "ask"}, {"str", "text"}, {"string", "text"}, {"int", "number"}, {"float", "number"},
  {"type", "typeof"}, {"range", "0..<10"}, {"mod", "%"}, {"new", "Name(...)"}
};

Msg word_hint(const char *s, int n, const char **use) {
  for (size_t i = 0; i < sizeof HINTS / sizeof *HINTS; i++)
    if ((int)strlen(HINTS[i].word) == n && !memcmp(HINTS[i].word, s, (size_t)n)) {
      *use = HINTS[i].use;
      return E_HINT;
    }
  return MSG_COUNT;
}

typedef struct {
  VM *vm; Unit *u; Tokens *out;
  const char *s; int n, i;
  bool failed;
  int depth;
} Lexer;

static void put(Lexer *l, int type, int pos, int end, double number, Str *str) {
  Tokens *t = l->out;
  if (t->n == t->cap) {
    t->cap = t->cap ? t->cap * 2 : 256;
    t->v = xrealloc(t->v, sizeof(Token) * (size_t)t->cap);
  }
  t->v[t->n++] = (Token){(uint8_t)type, pos, end, number, str};
}

static void oops(Lexer *l, int pos, Msg id, const char *a, const char *b) {
  if (!l->failed) diag_set(l->vm, l->u, pos, id, a, b, "");
  l->failed = true;
}

static bool id_start(unsigned char c) { return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c >= 0x80; }
static bool digit(int c) { return c >= '0' && c <= '9'; }
static int peek(Lexer *l, int k) { return l->i + k < l->n ? (unsigned char)l->s[l->i + k] : 0; }

/* Full-width and curly symbols that are easy to type by accident with an East Asian keyboard. */
static const char *lookalike(uint32_t c) {
  switch (c) {
    case 0x201C: case 0x201D: case 0xFF02: case 0x300C: case 0x300D: return "\"";
    case 0x2018: case 0x2019: case 0xFF07: return "'";
    case 0xFF08: return "("; case 0xFF09: return ")"; case 0xFF3B: return "["; case 0xFF3D: return "]";
    case 0xFF5B: return "{"; case 0xFF5D: return "}"; case 0xFF0C: case 0x3001: return ","; case 0xFF1A: return ":";
    case 0xFF1D: return "="; case 0xFF0B: return "+"; case 0xFF0D: case 0x2212: case 0x2013: case 0x2014: return "-";
    case 0xFF0A: case 0x00D7: return "*"; case 0xFF0F: case 0x00F7: return "/"; case 0xFF1C: return "<";
    case 0xFF1E: return ">"; case 0xFF01: return "!"; case 0xFF1F: return "?"; case 0xFF0E: case 0x3002: return ".";
    case 0x3000: case 0x00A0: case 0x200B: case 0xFEFF: return " "; case 0x2026: return "..."; case 0x21D2: return "=>";
    default: return NULL;
  }
}

static void number(Lexer *l) {
  int a = l->i, radix = 0;
  char tmp[400];
  int m = 0;
  if (peek(l, 0) == '0' && (peek(l, 1) == 'x' || peek(l, 1) == 'b')) {
    radix = peek(l, 1) == 'x' ? 16 : 2;
    l->i += 2;
    double v = 0;
    int digits = 0;
    for (;; l->i++) {
      int c = peek(l, 0), d;
      if (c == '_') continue;
      if (digit(c)) d = c - '0';
      else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
      else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
      else break;
      if (d >= radix) break;
      v = v * radix + d;
      digits++;
    }
    if (!digits || id_start((unsigned char)peek(l, 0)) || digit(peek(l, 0))) { oops(l, a, E_BAD_NUMBER, "", ""); return; }
    put(l, T_NUM, a, l->i, v, NULL);
    return;
  }
#define EAT(cond) while ((cond) || (peek(l, 0) == '_' && digit(peek(l, 1)))) { if (peek(l, 0) != '_' && m < 390) tmp[m++] = (char)peek(l, 0); l->i++; }
  EAT(digit(peek(l, 0)))
  if (peek(l, 0) == '.' && digit(peek(l, 1))) {
    tmp[m++] = '.'; l->i++;
    EAT(digit(peek(l, 0)))
  }
  if ((peek(l, 0) == 'e' || peek(l, 0) == 'E') &&
      (digit(peek(l, 1)) || ((peek(l, 1) == '-' || peek(l, 1) == '+') && digit(peek(l, 2))))) {
    tmp[m++] = 'e'; l->i++;
    if (!digit(peek(l, 0))) { tmp[m++] = (char)peek(l, 0); l->i++; }
    EAT(digit(peek(l, 0)))
  }
  tmp[m] = 0;
  double v = host_strtod(tmp);
  uint32_t cp = 0;
  utf8_decode(l->s + l->i, l->n - l->i, &cp);
  bool glued = id_start((unsigned char)peek(l, 0)) && !(cp >= 0x80 && lookalike(cp));
  if (glued || (peek(l, 0) == '.' && digit(peek(l, 1))) || m >= 390 || v > 1.7976931348623157e308) { oops(l, a, E_BAD_NUMBER, "", ""); return; }
  put(l, T_NUM, a, l->i, v, NULL);
}

static void tokens(Lexer *l, bool inside);

/* Reads "...", '...' or triple-quoted text. l->i is at the opening quote. */
static void text(Lexer *l) {
  int start = l->i;
  char q = l->s[l->i];
  bool raw = q == '\'';
  bool triple = !raw && peek(l, 1) == '"' && peek(l, 2) == '"';
  int strip = 0, stop = -1;
  bool interp = false;
  Buf b = {0};
  l->i += triple ? 3 : 1;
  if (triple) {
    int e = l->i;
    while (e + 2 < l->n && !(l->s[e] == '"' && l->s[e + 1] == '"' && l->s[e + 2] == '"')) e += l->s[e] == '\\' ? 2 : 1;
    if (e + 2 >= l->n) { oops(l, start, E_OPEN_TEXT, "\"\"\"", ""); l->vm->diag.incomplete = true; return; }
    int w = e;
    while (w > l->i && (l->s[w - 1] == ' ' || l->s[w - 1] == '\t')) w--;
    if (w > l->i && l->s[w - 1] == '\n') { strip = e - w; stop = w - 1; }
    int k = l->i;
    while (k < l->n && (l->s[k] == ' ' || l->s[k] == '\t')) k++;
    if (l->s[k] == '\n' && k < e) {
      l->i = k + 1;
      if (stop >= 0 && stop < l->i) stop = l->i;
      for (int j = 0; j < strip && (peek(l, 0) == ' ' || peek(l, 0) == '\t') && l->i < e; j++) l->i++;
    }
  }
  int chunk = l->i;
  for (;;) {
    if (l->failed) break;
    if (l->i >= l->n || (!triple && l->s[l->i] == '\n')) {
      oops(l, start, E_OPEN_TEXT, raw ? "'" : "\"", "");
      break;
    }
    if (triple && l->i == stop) { /* the line break before the closing quotes is not part of the text */
      while (l->s[l->i] != '"') l->i++;
    }
    char c = l->s[l->i];
    if (triple ? (c == '"' && peek(l, 1) == '"' && peek(l, 2) == '"') : c == q) {
      l->i += triple ? 3 : 1;
      Str *s = str_intern(l->vm, b.s ? b.s : "", (int)b.n);
      if (!interp) put(l, T_STR, start, l->i, 0, s);
      else {
        if (b.n) put(l, T_STR, chunk, l->i, 0, s);
        put(l, T_IEND, l->i - 1, l->i, 0, NULL);
      }
      break;
    }
    if (triple && c == '\n') {
      buf_c(&b, '\n');
      l->i++;
      if (l->i == stop + 1) continue;
      for (int j = 0; j < strip && (peek(l, 0) == ' ' || peek(l, 0) == '\t'); j++) l->i++;
      continue;
    }
    if (!raw && c == '\\') {
      int e = peek(l, 1);
      l->i += 2;
      switch (e) {
        case 'n': buf_c(&b, '\n'); break;
        case 't': buf_c(&b, '\t'); break;
        case 'r': buf_c(&b, '\r'); break;
        case 'e': buf_c(&b, 27); break;
        case '0': buf_c(&b, 0); break;
        case '\\': case '"': case '{': case '}': case '\'': buf_c(&b, (char)e); break;
        case 'u': {
          uint32_t cp = 0; int d = 0;
          if (peek(l, 0) == '{') {
            l->i++;
            for (; d < 7; d++, l->i++) {
              int h = peek(l, 0);
              if (digit(h)) cp = cp * 16 + (uint32_t)(h - '0');
              else if (h >= 'a' && h <= 'f') cp = cp * 16 + (uint32_t)(h - 'a' + 10);
              else if (h >= 'A' && h <= 'F') cp = cp * 16 + (uint32_t)(h - 'A' + 10);
              else break;
            }
          }
          char out[4];
          int m = d && peek(l, 0) == '}' ? utf8_encode(cp, out) : 0;
          if (!m) { oops(l, l->i - 1, E_BAD_ESCAPE, "\\u", ""); break; }
          l->i++;
          buf_add(&b, out, (size_t)m);
          break;
        }
        default: {
          char w[3] = {'\\', (char)(e < 0x80 && e >= 32 ? e : 0), 0};
          oops(l, l->i - 2, E_BAD_ESCAPE, w, "");
        }
      }
      continue;
    }
    if (!raw && c == '{') {
      if (!interp) { put(l, T_ISTART, start, start + 1, 0, NULL); interp = true; }
      if (b.n) put(l, T_STR, chunk, l->i, 0, str_intern(l->vm, b.s, (int)b.n));
      b.n = 0;
      int at = l->i;
      put(l, T_IOPEN, at, at + 1, 0, NULL);
      l->i++;
      if (++l->depth > 30) { oops(l, at, E_TOO_DEEP, "", ""); break; }
      int before = l->out->n;
      tokens(l, true);
      l->depth--;
      if (l->failed) break;
      if (l->out->n == before) { oops(l, at, E_EMPTY_BRACES, "", ""); break; }
      if (peek(l, 0) != '}') { oops(l, at, E_OPEN_BRACE_TEXT, "", ""); break; }
      put(l, T_ICLOSE, l->i, l->i + 1, 0, NULL);
      l->i++;
      chunk = l->i;
      continue;
    }
    if (!raw && c == '}') { oops(l, l->i, E_LONE_BRACE, "", ""); break; }
    buf_c(&b, c);
    l->i++;
  }
  buf_free(&b);
}

/* inside: reading the {...} part of a text, stops at the matching brace. */
static void tokens(Lexer *l, bool inside) {
  int braces = 0;
  while (!l->failed && l->i < l->n) {
    int a = l->i;
    unsigned char c = (unsigned char)l->s[a];
    if (c == ' ' || c == '\t' || c == '\r') { l->i++; continue; }
    if (c == '\n') {
      if (inside) return;
      put(l, T_NL, a, a + 1, 0, NULL);
      l->i++;
      continue;
    }
    if (c == '-' && peek(l, 1) == '-') {
      if (inside) return;
      while (l->i < l->n && l->s[l->i] != '\n') l->i++;
      continue;
    }
    if (digit(c)) { number(l); continue; }
    if (c == '"' || c == '\'') { text(l); continue; }
    if (id_start(c)) {
      while (l->i < l->n && (id_start((unsigned char)l->s[l->i]) || digit(l->s[l->i]))) {
        uint32_t cp;
        int w = utf8_decode(l->s + l->i, l->n - l->i, &cp);
        const char *fix = cp >= 0x80 ? lookalike(cp) : NULL;
        if (fix) {
          char got[5] = {0};
          memcpy(got, l->s + l->i, (size_t)w);
          oops(l, l->i, E_LOOKALIKE, got, *fix == ' ' ? msg_text(M_SPACE) : fix);
          return;
        }
        l->i += w;
      }
      Str *s = str_intern(l->vm, l->s + a, l->i - a);
      int type = T_ID;
      for (int k = 0; k < T_COUNT - K_FIRST; k++)
        if (!strcmp(KEYWORDS[k], s->s)) type = K_FIRST + k;
      put(l, type, a, l->i, 0, s);
      continue;
    }
    int type = -1, w = 1, d = peek(l, 1), e = peek(l, 2);
    switch (c) {
      case '(': type = T_LP; break;
      case ')': type = T_RP; break;
      case '[': type = T_LB; break;
      case ']': type = T_RB; break;
      case '{': type = T_LC; braces++; break;
      case '}': if (inside && braces == 0) return; type = T_RC; braces--; break;
      case ',': type = T_COMMA; break;
      case ';': type = T_SEMI; break;
      case ':': type = T_COLON; break;
      case '.':
        if (d == '.' && e == '<') { type = T_DOTDOTLT; w = 3; }
        else if (d == '.' && e == '.') { type = T_ELLIPSIS; w = 3; }
        else if (d == '.') { type = T_DOTDOT; w = 2; }
        else type = T_DOT;
        break;
      case '?':
        if (d == '?') { type = T_QQ; w = 2; }
        else if (d == '.' && !digit(e)) { type = T_QDOT; w = 2; }
        else type = T_QUEST;
        break;
      case '=': type = d == '=' ? T_EQ : d == '>' ? T_ARROW : T_ASSIGN; w = type == T_ASSIGN ? 1 : 2; break;
      case '!':
        if (d == '=') { type = T_NE; w = 2; }
        else if (d == 'i' && e == 'n' && !id_start((unsigned char)peek(l, 3)) && !digit(peek(l, 3))) { type = T_NIN; w = 3; }
        else type = T_BANG;
        break;
      case '<': type = d == '=' ? T_LE : T_LT; w = d == '=' ? 2 : 1; break;
      case '>': type = d == '=' ? T_GE : T_GT; w = d == '=' ? 2 : 1; break;
      case '&': if (d == '&') { type = T_ANDAND; w = 2; } else { oops(l, a, E_HINT, "&", "&&"); return; } break;
      case '|': if (d == '|') { type = T_OROR; w = 2; } else { oops(l, a, E_HINT, "|", "||"); return; } break;
      case '+':
        if (d == '+') { oops(l, a, E_HINT, "++", "+= 1"); return; }
        type = d == '=' ? T_PLUSEQ : T_PLUS; w = d == '=' ? 2 : 1; break;
      case '-': type = d == '=' ? T_MINUSEQ : T_MINUS; w = d == '=' ? 2 : 1; break;
      case '*':
        if (d == '*') { oops(l, a, E_HINT, "**", "^"); return; }
        type = d == '=' ? T_STAREQ : T_STAR; w = d == '=' ? 2 : 1; break;
      case '/':
        if (d == '/') { oops(l, a, E_SLASHES, "", ""); return; }
        if (d == '*') { oops(l, a, E_HINT, "/*", "--"); return; }
        type = d == '=' ? T_SLASHEQ : T_SLASH; w = d == '=' ? 2 : 1; break;
      case '%': type = d == '=' ? T_PCTEQ : T_PCT; w = d == '=' ? 2 : 1; break;
      case '^': type = T_CARET; break;
      case '#': oops(l, a, E_HINT, "#", "--"); return;
      default: {
        char got[2] = {(char)c, 0};
        oops(l, a, E_BAD_CHAR, c >= 32 ? got : "?", "");
        return;
      }
    }
    put(l, type, a, a + w, 0, NULL);
    l->i += w;
  }
}

bool lex(VM *vm, Unit *u, Tokens *out) {
  Lexer l = {.vm = vm, .u = u, .out = out, .s = u->text, .n = u->len};
  int bad;
  if (u->len > MAX_SOURCE) { diag_set(vm, u, 0, E_BIG_FILE, "", "", ""); return false; }
  if (!utf8_valid(u->text, u->len, &bad)) { diag_set(vm, u, bad, E_UTF8, "", "", ""); return false; }
  if (l.n > 1 && l.s[0] == '#' && l.s[1] == '!') while (l.i < l.n && l.s[l.i] != '\n') l.i++;
  tokens(&l, false);
  put(&l, T_NL, u->len, u->len, 0, NULL);
  put(&l, T_EOF, u->len, u->len, 0, NULL);
  return !l.failed;
}
