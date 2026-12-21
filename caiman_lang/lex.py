"""Caiman tokens keep original offsets for diagnostics, debugging and formatting."""

from __future__ import annotations

import ast
import bisect
import re
import unicodedata
import warnings
from typing import NamedTuple

MAX_SOURCE = 4 * 1024 * 1024


class Diagnostic(Exception):
    def __init__(self, message, file, line=1, column=1, kind="문법 오류", text="", incomplete=False):
        self.data = dict(Message=message, File=file, Line=line, Column=column, Kind=kind)
        self.text = text
        self.incomplete = incomplete
        super().__init__(message)

    def __str__(self):
        d = self.data
        msg = f"{d['File']} · {d['Line']}줄 {d['Column']}칸 · {d['Kind']}\n{d['Message']}"
        if self.text and len(self.text) < 500:
            before = self.text[: d["Column"] - 1].expandtabs(4)
            size = sum(2 if unicodedata.east_asian_width(c) in "WF" else 1 for c in before)
            msg += "\n  " + self.text.expandtabs(4) + "\n  " + " " * size + "^"
        return msg


class Tok(NamedTuple):
    k: str
    s: str
    a: int
    b: int


class Source:
    def __init__(self, name, text):
        self.name = name
        if len(text.encode("utf-8")) > MAX_SOURCE:
            raise Diagnostic("한 파일은 4 MiB까지 읽을 수 있어요.", name, kind="읽기 오류")
        self.text = text.removeprefix("\ufeff").replace("\r\n", "\n").replace("\r", "\n")
        self.starts = [0] + [m.end() for m in re.finditer("\n", self.text)]
        self.lines = self.text.split("\n")
        self.bytes = {}

    def point(self, i):
        line = bisect.bisect_right(self.starts, i)
        return line, i - self.starts[line - 1]

    def position(self, i):
        line, col = self.point(i)
        row = self.lines[line - 1]
        if not row.isascii():
            if line not in self.bytes:
                offsets = [0]
                for ch in row:
                    offsets.append(offsets[-1] + len(ch.encode("utf-8")))
                self.bytes[line] = offsets
            col = self.bytes[line][min(col, len(row))]
        return line, col

    def mark(self, node, start, end=None):
        a = start.a if isinstance(start, Tok) else start
        b = end.b if isinstance(end, Tok) else end
        if b is None:
            b = start.b if isinstance(start, Tok) else a + 1
        node.lineno, node.col_offset = self.position(a)
        node.end_lineno, node.end_col_offset = self.position(max(a, b))
        return node

    def error(self, where, msg, *, incomplete=False, kind="문법 오류"):
        line, col = self.point(where.a if isinstance(where, Tok) else where)
        raise Diagnostic(msg, self.name, line, col + 1, kind, self.lines[line - 1], incomplete)


PAIR = {"(": ")", "[": "]", "{": "}"}
OPERATORS = (
    "**=",
    "<<=",
    ">>=",
    "...",
    "??=",
    "==",
    "!=",
    "<=",
    ">=",
    "++",
    "--",
    "**",
    "<<",
    ">>",
    "+=",
    "-=",
    "*=",
    "/=",
    "%=",
    "^=",
    "|=",
    "&=",
    "@=",
    "&&",
    "||",
    "??",
    "..",
    ":=",
)
NUM = re.compile(r"""(?ix)
  0x(?:_?[0-9a-f])+ | 0o(?:_?[0-7])+ | 0b(?:_?[01])+
 |(?:[0-9](?:_?[0-9])*(?:\.(?!\.)(?:[0-9](?:_?[0-9])*)?)?|\.[0-9](?:_?[0-9])*)
   (?:e[+-]?[0-9](?:_?[0-9])*)?j?
""")
NAME = re.compile(r"[^\W\d]\w*")
STRING_START = re.compile(r"""(?i)(br|rb|fr|rf|rt|tr|r|f|t|b|u)?('''|\"\"\"|'|\")""")
SINGLE = "()[]{}.,:;?=+-*/%<>!~^|&@"


def _string_end(src, start, prefix, end, depth=0):
    if depth > 64:
        src.error(start, "문자열 안의 식이 너무 깊어요.")
    quote = prefix[2]
    fstring = bool({"f", "t"}.intersection((prefix[1] or "").lower()))
    i = prefix.end()
    text = src.text
    while i < end:
        if text.startswith(quote, i):
            return i + len(quote)
        c = text[i]
        if c == "\\":
            i += 1 if fstring and text[i + 1 : i + 2] in ("{", "}") else 2
            continue
        if c == "\n" and len(quote) == 1:
            break
        if fstring:
            if text[i : i + 2] in ("{{", "}}"):
                i += 2
                continue
            if c == "{":
                i = field_end(src, i, end, depth + 1) + 1
                continue
        i += 1
    src.error(start, f"문자열을 시작한 {quote}로 닫아 주세요.", incomplete=len(quote) == 3)


def field_end(src, start, end, depth=0):
    i, text, level = start + 1, src.text, 1
    while i < end:
        if text[i] in "'\"":
            i = _string_end(src, i, STRING_START.match(text, i), end, depth)
            continue
        if text[i] == "{":
            level += 1
        elif text[i] == "}":
            level -= 1
            if not level:
                return i
        i += 1
    src.error(start, "서식 문자열에서 }가 필요해요.")


def scan(src, start=0, end=None, *, comments=False, physical=False):
    text = src.text
    end = len(text) if end is None else end
    i, out, stack = start, [], []
    while i < end:
        c, a = text[i], i
        if c in " \t\f":
            i += 1
            continue
        if c == "\\" and text.startswith("\\\n", i):
            i += 2
            continue
        if c == "#" or text.startswith("//", i):
            j = text.find("\n", i, end)
            i = j if j >= 0 else end
            if comments:
                out.append(Tok("comment", text[a:i], a, i))
            continue
        if c == "\n":
            i += 1
            if (
                not physical
                and not comments
                and ((stack and stack[-1].s != "{") or not out or out[-1].k == "nl")
            ):
                continue
            k = "nl"
        elif m := STRING_START.match(text, i, end):
            k = "str"
            i = _string_end(src, i, m, end)
        elif m := NAME.match(text, i, end):
            i = m.end()
            while i < end and ("x" + text[i]).isidentifier():
                i += 1
            k = "id"
        elif m := NUM.match(text, i, end):
            k, i = "num", m.end()
        elif compound := next((x for x in OPERATORS if text.startswith(x, i, end)), None):
            k, i = "op", i + len(compound)
        elif c in SINGLE:
            k, i = "op", i + 1
        elif c in "“”‘’":
            src.error(a, "곧은 따옴표 \" 또는 ' 로 문자열을 감싸 주세요.")
        else:
            src.error(a, f"사용할 수 없는 문자 {c!r}예요.")
        token = Tok(k, text[a:i], a, i)
        if token.s in PAIR:
            stack.append(token)
            if len(stack) > 170:
                src.error(a, "괄호가 너무 깊어요.")
        elif token.s in PAIR.values():
            if not stack:
                src.error(a, f"짝이 없는 {token.s}예요.")
            last = stack.pop()
            if PAIR[last.s] != token.s:
                src.error(a, f"{last.s}는 {PAIR[last.s]}로 닫아 주세요.")
        out.append(token)
        if len(out) > 400_000:
            src.error(a, "소스가 너무 복잡해요. 모듈로 나눠 주세요.")
    if stack:
        last = stack[-1]
        src.error(last, f"여기서 연 {last.s}를 닫을 {PAIR[last.s]}가 필요해요.", incomplete=True)
    return out + [Tok("end", "", end, end)]


def literal(src, token):
    s = token.s
    try:
        if token.k == "num" and s.isdecimal():
            return int(s)
        with warnings.catch_warnings():
            warnings.simplefilter("error", SyntaxWarning)
            warnings.simplefilter("error", DeprecationWarning)
            return ast.literal_eval(s)
    except (SyntaxError, ValueError, Warning, OverflowError):
        if token.k == "num":
            src.error(token, "숫자 표기를 확인해 주세요.")
        src.error(token, "문자열 또는 역슬래시 표기가 잘못됐어요. 역슬래시 자체는 \\\\로 써 주세요.")
