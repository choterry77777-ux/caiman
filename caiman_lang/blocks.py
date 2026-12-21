"""Significant indentation for Caiman suites. Keep every location in the original source.

Only a colon terminating a block header opens a suite. Each physical pair of
delimiters has its own context. Thus lists, mappings, type annotations and
anonymous callbacks can span lines without changing the surrounding suite.
"""

from __future__ import annotations

import re
from dataclasses import dataclass

from .lex import PAIR, Tok, scan

VERBS = set("GET POST PUT DELETE PATCH HEAD OPTIONS".split())
HEADS = set("function if else while for class when repeat try catch finally with match case default".split())


@dataclass
class Frame:
    opener: str
    owner: str = ""
    base: str = ""
    indent: str | None = None
    start: Tok | None = None
    function: Tok | None = None
    flow: Tok | None = None
    signature: bool = False
    annotated: bool = False
    last: str = ""
    colon: Tok | None = None

    def reset(self):
        self.start = self.function = self.flow = None
        self.signature = self.annotated = False
        self.last = ""

    def observe(self, tok, following=None):
        if self.start is None or self.start.s == "async":
            self.start = tok
            self.signature = tok.k == "id" and following in ("(", "[")
        if self.signature and tok.s == ":" and self.last == ")":
            self.annotated = True
        if tok.s in ("pick", "each") and self.last not in (".", "as") and following != "=":
            data_key = self.opener in ("data", "{") and self.last in ("", ",") and following == ":"
            if not data_key and (tok == self.start or self.last in ("=", "return", ":", "async", "(", ",", "await", "?")):
                self.flow = tok
        if tok.s == "function" and self.last != "." and following != ":":
            self.function = tok
        self.last = tok.s

    def header(self):
        if self.flow is not None:
            return self.flow
        if self.function is not None:
            return self.function
        if self.start is None or self.opener in ("(", "[", "data"):
            return None
        if self.owner == "pick":
            return self.start
        if self.signature and (self.last == ")" or self.annotated):
            return self.start
        word = self.start.s
        if word in ("case", "default") and self.owner != "match":
            return None
        return self.start if word in HEADS or word in VERBS else None


def whitespace(src, tok):
    line, _ = src.point(tok.a)
    return re.match(r"[ \t\f]*", src.lines[line - 1])[0].split("\f")[-1]


def program_tokens(src):
    """Expose indent/dedent tokens as suite boundaries, not as text substitutions."""
    raw = scan(src, physical=True)
    frames = [Frame("", indent="")]
    result = []
    newline = None
    first = True
    first_extra = None
    src.indent_regions = []
    src.open_suite = False
    src.has_indentation = False

    def end_suite(before):
        frame = frames.pop()
        end = result[-1].b
        result.append(Tok("dedent", "}", end, end))
        src.indent_regions.append((frame.colon.b, before.a, frame.indent))

    for index, t in enumerate(raw):
        if t.k == "nl":
            if newline is None:
                newline = t
            continue
        frame = frames[-1]
        if t.k == "end":
            if frame.opener == ":":
                if frame.indent is None:
                    src.error(
                        frame.colon,
                        "콜론 다음 줄을 들여써서 내용을 적어 주세요. 빈 블록에는 pass를 써요.",
                        incomplete=True,
                    )
                src.open_suite = True
            while frames[-1].opener == ":":
                end_suite(t)
            if newline is not None and result:
                result.append(newline)
            result.append(t)
            break

        if first or newline is not None:
            first = False
            if frame.opener == ":":
                indent = whitespace(src, t)
                if frame.indent is None:
                    if not indent.startswith(frame.base) or indent == frame.base:
                        src.error(t, "콜론 다음 줄을 한 단계 들여써 주세요. 보통 공백 4칸을 써요.")
                    frame.indent = indent
                else:
                    while frame.opener == ":" and len(indent.expandtabs(8)) < len(
                        frame.indent.expandtabs(8)
                    ):
                        if not frame.indent.startswith(indent) or len(indent) > len(frame.base):
                            src.error(
                                t, "들여쓰기가 맞지 않아요. 앞에서 사용한 들여쓰기 단계로 돌아가세요."
                            )
                        end_suite(t)
                        frame = frames[-1]
                    if frame.opener == ":" and indent != frame.indent:
                        if indent.startswith(frame.indent):
                            src.error(
                                t, "갑자기 들여쓰기가 늘었어요. 같은 블록의 시작 위치를 맞춰 주세요."
                            )
                        src.error(t, "들여쓰기에 공백과 탭을 섞지 말고 앞줄과 맞춰 주세요.")
            if frame.opener not in ("(", "["):
                if newline is not None and result:
                    result.append(newline)
                frame.reset()
                if frame.opener == "" and first_extra is None and whitespace(src, t):
                    first_extra = t
            newline = None

        if t.s == ":" and raw[index + 1].k in ("nl", "end") and (header := frame.header()):
            if first_extra is not None:
                src.error(first_extra, "가장 바깥 문장은 들여쓰기 없이 시작해 주세요.")
            child = Frame(":", header.s, whitespace(src, header))
            child.colon = t
            frames.append(child)
            result.append(Tok("indent", "{", t.a, t.b))
            src.has_indentation = True
        else:
            result.append(t)
            if t.s in PAIR:
                opener = t.s
                header = frame.header()
                owner = header.s if header else ""
                if opener == "{" and (not owner or owner in ("pick", "each", "repeat", "when")):
                    opener = "data"
                    owner = ""
                frame.observe(t, raw[index + 1].s)
                frames.append(Frame(opener, owner))
            elif t.s in PAIR.values():
                if frame.opener == ":":
                    src.error(t, "닫는 괄호는 다음 줄에서 블록 바깥에 적어 주세요.")
                frames.pop()
                frames[-1].last = t.s
            elif t.s == ";":
                frame.reset()
            else:
                frame.observe(t, raw[index + 1].s)
        if len(frames) > 171:
            src.error(t, "블록이 너무 깊어요. 함수로 나눠 주세요.")
    if src.has_indentation and first_extra is not None:
        src.error(first_extra, "가장 바깥 문장은 들여쓰기 없이 시작해 주세요.")
    return result
