"""Token-aware source formatting that avoids modifying strings and comments."""

from __future__ import annotations

import os
from pathlib import Path
import sys
import tempfile

from .lex import Source, scan, Diagnostic
from .parser import Parser
from .blocks import program_tokens, whitespace

OPEN = {"(", "[", "{"}
END = {")", "]", "}"}
SPACE_BEFORE = {
    "if",
    "pick",
    "when",
    "each",
    "repeat",
    "where",
    "until",
    "while",
    "for",
    "catch",
    "with",
    "match",
    "else",
    "case",
    "return",
    "throw",
    "yield",
    "await",
    "of",
    "in",
    "not",
    "assert",
    "del",
    "as",
    "from",
    "import",
    "is",
    "extends",
}
PREFIX = {"+", "-", "!", "~", "*", "**", "@"}


class Layout(Parser):
    """Keep structural punctuation separate from collection and call punctuation."""

    def __init__(self, src):
        super().__init__(src)
        self.braces = set()
        self.calls = set()
        self.ternary = set()

    def record(self):
        begin = self.peek(-1)
        result = super().record()
        self.braces.update((begin.a, self.peek(-1).a))
        return result

    def pattern_atom(self):
        begin = self.cur
        result = super().pattern_atom()
        if begin.s == "{":
            self.braces.update((begin.a, self.peek(-1).a))
        return result

    def args(self):
        self.calls.add(self.peek(-1).a)
        return super().args()

    def conditional_separator(self):
        self.ternary.add(self.cur.a)
        return super().conditional_separator()


def gap(previous, t, unary, old_unary, stack, layout):
    a, b = previous.s, t.s
    if t.k == "comment":
        return "  "
    if a == "," or a == ";":
        return "" if b in END | {";"} else " "
    if (a == "{" and previous.a in layout.braces) or (b == "}" and t.a in layout.braces):
        return ""
    if a == "{" or b == "}":
        return "" if a == "{" and b == "}" else " "
    if b in {")", "]", ",", ";"} or a in {"(", "["}:
        return ""
    if a in {".", ".."} or b in {".", ".."}:
        return ""
    if a == ":" or b == ":":
        if previous.a in layout.ternary or t.a in layout.ternary:
            return " "
        if stack and stack[-1].s == "[":
            return ""
        return "" if b == ":" else " "
    if old_unary:
        if a + b in ("++", "--", "**", "!=", "//"):
            return " "
        return ""
    if a == "catch" and b == "*":
        return ""
    if b in ("++", "--"):
        return ""
    if b in ("(", "[") and a not in SPACE_BEFORE and (previous.k in {"id", "str", "num"} or a in END):
        return ""
    if (a == "=" or b == "=") and stack and stack[-1].a in layout.calls:
        return ""
    if a == "=" and b in ("+", "-"):
        return " "
    if a == "!" and b == "!":
        return ""
    return " "


def signature(source):
    return [(t.k, t.s) for t in program_tokens(source)]


def format_source(text, filename="<서식>"):
    src = Source(filename, text)
    layout = Layout(src)
    layout.parse()
    tokens = scan(src, comments=True)
    result = []
    stack = []
    regions = sorted(src.indent_regions, reverse=True)
    active = []
    line = ""
    previous = None
    old_unary = False
    for t in tokens:
        if t.k in ("nl", "end"):
            if line.strip():
                result.append(line.rstrip())
            elif result and result[-1]:
                result.append("")
            line = ""
            previous = None
            old_unary = False
            continue
        val = t.s
        if previous and "\\\n" in src.text[previous.b : t.a]:
            result.append(line + " \\")
            line = ""
            previous = None
        unary = val in PREFIX and not (
            previous
            and (
                previous.s in END
                or (previous.k in {"id", "num", "str"} and previous.s not in SPACE_BEFORE)
            )
        )
        if val == "*" and previous and previous.s == "catch":
            unary = False
        if previous is None:
            while regions and regions[-1][0] <= t.a:
                active.append(regions.pop())
            active = [r for r in active if t.a < r[1]]
            levels = {src.point(token.a)[0] for token in stack}
            for begin, _, indent in active:
                if t.k != "comment" or whitespace(src, t).startswith(indent):
                    levels.add(src.point(begin)[0])
            level = len(levels) - int(val in END)
            line = "    " * max(0, level)
        else:
            line += gap(previous, t, unary, old_unary, stack, layout)
        line += val
        if val in END:
            stack.pop()
        if val in OPEN:
            stack.append(t)
        previous = t
        old_unary = unary
    formatted = "\n".join(result).rstrip() + "\n" if result else ""
    if not src.text.endswith("\n") and not formatted:
        return ""

    def sig(x):
        chars = signature(x)[:-1]
        while chars and chars[-1][0] == "nl":
            chars.pop()
        return chars

    if sig(src) != sig(Source(filename, formatted)):
        raise Diagnostic("서식 변경으로 토큰이 바뀔 수 있어 원본을 유지했어요.", filename)
    if text.startswith("\ufeff"):
        formatted = "\ufeff" + formatted
    return formatted.replace("\n", "\r\n") if "\r\n" in text else formatted


def indent_blocks(text, filename="<들여쓰기>"):
    """Change only structural braces. Refuse edits if the parsed program would change."""
    import ast

    src = Source(filename, text)
    parser = Layout(src)
    original = parser.parse().tree
    tokens = scan(src, comments=True)
    braces = {t.a for t in tokens if t.s in ("{", "}") and t.a not in parser.braces}
    if not braces:
        return text

    # Keep original tokens and horizontal spacing. The parser tells us exactly
    # which delimiters belong to data or patterns, including inside calls.
    empty = set()
    opening = []
    for t in tokens:
        if t.a in braces and t.s == "}":
            start, has_code = opening.pop()
            if not has_code:
                empty.add(t.a)
        elif t.k not in ("nl", "comment", "end"):
            if opening:
                opening[-1][1] = True
            if t.a in braces:
                opening.append([t.a, False])

    rows = []
    line = ""
    groups = []
    regions = sorted(src.indent_regions, reverse=True)
    active = []
    dropped = False
    previous = None

    def finish():
        nonlocal line, previous
        if line.strip():
            rows.append(line.rstrip())
        line = ""
        previous = None

    def level(t):
        while regions and regions[-1][0] <= t.a:
            active.append(regions.pop())
        active[:] = [r for r in active if t.a < r[1]]
        return len(set(groups)) + sum(
            t.k != "comment" or whitespace(src, t).startswith(indent) for _, _, indent in active
        )

    for i, t in enumerate(tokens):
        if t.k in ("nl", "end"):
            if not line.strip() and t.k == "nl" and not dropped:
                rows.append("")
            finish()
            dropped = False
            continue
        if t.a in braces:
            if t.s == "{":
                if not line.strip():
                    if not rows:
                        raise Diagnostic("블록 앞의 문장을 확인해 주세요.", filename)
                    line = rows.pop()
                line = line.rstrip() + ":"
                groups.append(len(rows))
                previous = t
                if tokens[i + 1].k not in ("nl", "comment"):
                    finish()
                continue
            finish()
            if t.a in empty:
                rows.append("    " * level(t) + "pass")
            groups.pop()
            dropped = True
            continue
        if dropped and t.s == ";":
            continue
        if not line:
            line = "    " * max(0, level(t) - int(t.s in END))
        elif previous:
            line += src.text[previous.b : t.a]
        line += t.s
        dropped = False
        previous = t
        if t.s in OPEN:
            groups.append(len(rows))
        elif t.s in END:
            groups.pop()

    updated = "\n".join(rows) + ("\n" if src.text.endswith("\n") else "")
    try:
        new = Parser(Source(filename, updated)).parse().tree
        same = ast.dump(original) == ast.dump(new)
    except (Diagnostic, RecursionError):
        same = False
    if not same:
        raise Diagnostic(
            "블록 구조가 달라질 수 있어 원본을 유지했어요. 한 줄에 여러 블록을 썼다면 줄을 나눠 주세요.",
            filename,
        )
    if text.startswith("\ufeff"):
        updated = "\ufeff" + updated
    return updated.replace("\n", "\r\n") if "\r\n" in text else updated


def cli(args):
    convert = "--indent" in args
    args = [a for a in args if a != "--indent"]
    check = "--check" in args
    rewrite = "--write" in args
    paths = [p for p in args if p not in ("--check", "--write")]
    if (
        not paths
        or (check and rewrite)
        or ("-" in paths and rewrite)
        or (len(paths) > 1 and not (check or rewrite))
    ):
        raise ValueError("caiman fmt [--indent] [--check|--write] 파일.cai 형식으로 입력하세요.")
    status = 0
    for path in paths:
        original = sys.stdin.read() if path == "-" else Path(path).read_bytes().decode("utf-8")
        updated = indent_blocks(original, path) if convert else format_source(original, path)
        if check:
            if updated != original:
                print(path)
                status = 1
        elif rewrite:
            if original == updated:
                continue
            dest = Path(path)
            if dest.is_symlink():
                raise ValueError("심볼릭 링크는 대상 파일을 직접 지정해 주세요.")
            with tempfile.NamedTemporaryFile(dir=dest.parent, delete=False) as tmp:
                tmp.write(updated.encode("utf-8"))
            try:
                os.chmod(tmp.name, dest.stat().st_mode & 0o777)
                os.replace(tmp.name, dest)
            finally:
                Path(tmp.name).unlink(missing_ok=True)
        else:
            sys.stdout.write(updated)
    return status
