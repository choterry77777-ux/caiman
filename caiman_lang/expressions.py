"""Pratt parser for Caiman expressions. No translation by text substitution."""

from __future__ import annotations

import ast as A
import copy

from .lex import Tok, STRING_START, field_end, literal, scan

BIN = {
    "+": A.Add,
    "-": A.Sub,
    "*": A.Mult,
    "/": A.Div,
    "%": A.Mod,
    "**": A.Pow,
    "@": A.MatMult,
    "<<": A.LShift,
    ">>": A.RShift,
    "&": A.BitAnd,
    "|": A.BitOr,
    "^": A.BitXor,
}
CMP = {
    "==": A.Eq,
    "!=": A.NotEq,
    "<": A.Lt,
    ">": A.Gt,
    "<=": A.LtE,
    ">=": A.GtE,
    "in": A.In,
    "not in": A.NotIn,
    "is": A.Is,
    "is not": A.IsNot,
}
PREC = {
    ":=": 1,
    "?": 2,
    "??": 3,
    "||": 4,
    "&&": 5,
    **{op: 6 for op in CMP},
    "|": 7,
    "^": 8,
    "&": 9,
    "<<": 10,
    ">>": 10,
    "..": 11,
    "+": 12,
    "-": 12,
    "*": 13,
    "/": 13,
    "%": 13,
    "@": 13,
    "**": 15,
    ".": 16,
    "[": 16,
    "(": 16,
}
LITERALS = {"true": True, "false": False, "null": None, "...": Ellipsis}
KEYWORDS = set(
    "print return function if else while for of break continue true false null try catch throw import listen exit with finally class async await yield assert del global nonlocal".split()
)


def name(s):
    return A.Name(s, A.Load())


def const(v):
    return A.Constant(value=v)


def call(s, *xs):
    return A.Call(name(s), list(xs), [])


def stored(x, ctx=None):
    ctx = A.Store() if ctx is None else ctx
    x.ctx = ctx
    if isinstance(x, (A.List, A.Tuple)):
        for el in x.elts:
            stored(el, ctx)
    elif isinstance(x, A.Starred):
        stored(x.value, ctx)
    return x


class Expressions:
    def conditional_separator(self):
        self.need(":", "조건식은 조건 ? 참일때 : 거짓일때 형식이에요.")

    def comparator(self):
        if self.at("not") and self.peek().s == "in":
            return "not in"
        if self.at("is") and self.peek().s == "not":
            return "is not"
        return self.cur.s

    def expr(self, low=1):
        t = self.take()
        x = self.prefix(t)
        count = 0
        while (prec := PREC.get(op := self.comparator(), 0)) >= low:
            count += 1
            if count > 280:
                self.fail("하나의 식이 너무 길어요. 중간 결과를 변수에 담으세요.")
            p = self.take()
            if op == ".":
                attr = self.key(allow_strings=False)
                x = A.Attribute(x, attr, A.Load())
            elif op == "(":
                args, kws = self.args()
                x = A.Call(x, args, kws)
            elif op == "[":
                x = A.Subscript(x, self.subscript(), A.Load())
            elif op in CMP:
                operators, values = [], []
                while True:
                    if " " in op:
                        self.take()
                    self.nl()
                    operators.append(CMP[op]())
                    values.append(self.expr(prec + 1))
                    if (op := self.comparator()) not in CMP:
                        break
                    self.take()
                x = A.Compare(x, operators, values)
            elif op == ":=":
                if not isinstance(x, A.Name):
                    self.fail(":= 왼쪽에는 변수 이름만 올 수 있어요.", p)
                self.check_target(x, t)
                x = A.NamedExpr(stored(x), self.expr(prec))
            elif op == "?":
                self.nl()
                yes = self.expr()
                self.conditional_separator()
                self.nl()
                x = A.IfExp(x, yes, self.expr(prec))
            else:
                self.nl()
                y = self.expr(prec if op == "**" else prec + 1)
                if op == "..":
                    x = call("_c_span", x, y)
                elif op == "??":
                    # A one-element tuple is truthy even for false, zero or an empty string.
                    pair = A.BoolOp(A.Or(), [call("_c_present", x), A.Tuple([y], A.Load())])
                    x = A.Subscript(pair, const(0), A.Load())
                elif op in ("&&", "||"):
                    x = A.BoolOp(A.And() if op == "&&" else A.Or(), [x, y])
                else:
                    x = A.BinOp(x, BIN[op](), y)
            x = self.mark(x, t)
        return x

    def prefix(self, t):
        s = t.s
        if s in LITERALS:
            x = const(LITERALS[s])
        elif s in ("True", "False", "None"):
            equivalent = {"True": "true", "False": "false", "None": "null"}[s]
            self.fail(f"카이만에서는 {s} 대신 {equivalent}로 적어 주세요.", t)
        elif t.k == "num":
            x = const(literal(self.src, t))
        elif t.k == "str":
            x = self.string(t)
            while self.cur.k == "str":
                token = self.take()
                rhs = self.string(token)
                if isinstance(x, A.Constant) and isinstance(rhs, A.Constant):
                    if type(x.value) is not type(rhs.value):
                        self.fail("바이트열과 일반 문자열을 나란히 쓸 수 없어요.", token)
                    x = const(x.value + rhs.value)
                elif isinstance(x, A.JoinedStr) or isinstance(rhs, A.JoinedStr):

                    def pieces(v):
                        if isinstance(v, A.JoinedStr):
                            return v.values
                        if isinstance(v, A.Constant) and isinstance(v.value, str):
                            return [v]
                        self.fail("서식 문자열에는 일반 문자열만 이어 쓸 수 있어요.", token)

                    x = A.JoinedStr(pieces(x) + pieces(rhs))
                elif type(x) is type(rhs):
                    x = A.TemplateStr(x.values + rhs.values)
                else:
                    self.fail("템플릿 문자열끼리만 이어 쓸 수 있어요.", token)
        elif s in ("!", "+", "-", "~"):
            x = A.UnaryOp({"!": A.Not, "+": A.UAdd, "-": A.USub, "~": A.Invert}[s](), self.expr(14))
        elif s == "await":
            x = A.Await(self.expr(16))
        elif s == "yield":
            if self.eat("from"):
                x = A.YieldFrom(self.expr())
            else:
                x = A.Yield(None if self.end() or self.at(")") else self.tuple_expr())
        elif s == "(":
            if self.eat(")"):
                x = A.Tuple([], A.Load())
            else:
                x = self.item()
                if self.comprehension_start():
                    x = A.GeneratorExp(x, self.comprehension())
                elif self.eat(","):
                    x = A.Tuple(self.sequence(")", [x]), A.Load())
                self.need(")", "식 뒤에 )가 필요해요.")
        elif s == "[":
            values = []
            if not self.at("]"):
                first = self.item()
                if self.comprehension_start():
                    x = A.ListComp(first, self.comprehension())
                    self.need("]")
                    return self.mark(x, t)
                values.append(first)
                if self.eat(","):
                    self.sequence("]", values)
            self.need("]", "배열 항목은 쉼표로 나눈 뒤 ]로 닫아 주세요.")
            x = A.List(values, A.Load())
        elif s == "{":
            x = self.record()
        elif s == "function" or (s == "async" and self.eat("function")):
            x = self.anonymous(t, s == "async")
        elif s == "lambda" and self.at("("):
            params = self.parameters(annotations=False)
            self.need(":", "짧은 익명 함수는 lambda(x): x * 2 형식이에요.")
            x = A.Lambda(params, self.expr())
        elif s == "pick" and self.header_ahead("pick", -1):
            x = self.pick(t, value=True)
        elif s == "each" and self.header_ahead("each", -1):
            x = self.each_value(t)
        elif s == "async" and self.header_ahead("each"):
            self.take()
            x = self.each_value(t, True)
        elif s == "print":
            self.fail('출력은 독립된 문장으로 print("안녕")처럼 써 주세요.', t)
        elif t.k == "id" and s not in KEYWORDS:
            if s.startswith("_c_"):
                self.fail("_c_로 시작하는 이름은 실행기가 사용해요.", t)
            x = name(s)
        else:
            self.fail("여기에 값이나 계산식이 필요해요.", t)
        return self.mark(x, t)

    def item(self):
        t = self.cur
        if self.eat("*"):
            return self.mark(A.Starred(self.expr(), A.Load()), t)
        return self.expr()

    def tuple_expr(self):
        start = self.cur
        x = self.item()
        if not self.eat(","):
            return x
        values = [x]
        while not self.end() and not self.at(")") and not self.at("="):
            values.append(self.item())
            if not self.eat(","):
                break
        return self.mark(A.Tuple(values, A.Load()), start)

    def sequence(self, end, items):
        while not self.at(end):
            items.append(self.item())
            if not self.eat(","):
                break
        return items

    def subscript(self):
        items, comma = [], False
        while not self.at("]"):
            start = self.cur
            val = None if self.at(":") else self.item()
            if self.eat(":"):
                upper = None if self.cur.s in (":", ",", "]") else self.expr()
                step = None
                if self.eat(":") and self.cur.s not in (",", "]"):
                    step = self.expr()
                val = self.mark(A.Slice(val, upper, step), start)
            items.append(val)
            comma = self.eat(",")
            if not comma:
                break
        if not items:
            self.fail("대괄호 안에 위치나 범위를 써 주세요.")
        self.need("]")
        return A.Tuple(items, A.Load()) if comma or len(items) > 1 else items[0]

    def args(self):
        args, kws, named = [], [], set()
        while not self.at(")"):
            t = self.cur
            if self.eat("**"):
                kws.append(self.mark(A.keyword(None, self.expr()), t))
            elif t.k == "id" and self.peek().s == "=":
                key = self.take().s
                self.take()
                if key in named:
                    self.fail(f"인자 {key}가 중복됐어요.", t)
                named.add(key)
                kws.append(self.mark(A.keyword(key, self.expr()), t))
            else:
                if kws and not self.at("*"):
                    self.fail("이름을 지정한 인자 앞에 위치 인자를 써 주세요.")
                item = self.item()
                if self.comprehension_start():
                    if args or kws:
                        self.fail("제너레이터 식을 괄호로 묶어 주세요.")
                    item = self.mark(A.GeneratorExp(item, self.comprehension()), t)
                args.append(item)
            if not self.eat(","):
                break
        self.need(")", "인자를 쉼표로 나누고 )로 닫아 주세요.")
        return args, kws

    def record(self):
        self.nl()
        keys, values, labels = [], [], set()
        as_obj = None
        while not self.at("}"):
            start = self.cur
            if self.eat("**"):
                key, value, obj = None, self.expr(), True
            else:
                if self.cur.k == "id" and self.peek().s == ":":
                    key = self.mark(const(self.take().s), start)
                else:
                    key = self.item()
                obj = self.eat(":")
                if obj:
                    self.nl()
                    if isinstance(key, A.List):
                        if len(key.elts) != 1:
                            self.fail("계산한 키는 [표현식] 하나로 지정해요.", start)
                        key = key.elts[0]
                    if isinstance(key, A.Constant):
                        if key.value in labels:
                            self.fail("객체에 같은 필드가 두 번 나왔어요.", start)
                        labels.add(key.value)
                    value = self.expr()
                else:
                    value, key = key, None
            if as_obj is None:
                as_obj = obj
            if as_obj != obj:
                self.fail("객체 필드와 집합 원소를 섞을 수 없어요.", start)
            self.nl()
            if not keys and self.comprehension_start():
                comps = self.comprehension()
                self.nl()
                self.need("}")
                if not obj:
                    return A.SetComp(value, comps)
                if key is None:
                    self.fail("객체 컴프리헨션에는 키가 필요해요.", start)
                if (
                    start.k == "id"
                    and isinstance(key, A.Constant)
                    and any(
                        isinstance(item, A.Name)
                        and isinstance(item.ctx, A.Store)
                        and item.id == start.s
                        for comp in comps
                        for item in A.walk(comp.target)
                    )
                ):
                    key = self.src.mark(name(start.s), start)
                return A.DictComp(key, value, comps)
            keys.append(key)
            values.append(value)
            if not self.eat(","):
                break
            self.nl()
        self.need("}", "항목은 쉼표로 구분하고 마지막에 }를 써 주세요.")
        return A.Dict(keys, values) if as_obj is not False else A.Set(values)

    def comprehension_start(self):
        return self.at("for") or (self.at("async") and self.peek().s == "for")

    def comprehension(self):
        groups = []
        while self.comprehension_start():
            is_async = self.eat("async")
            self.need("for")
            wrapped = self.at("(") and self.contains_for_binding()
            if wrapped:
                self.take()
            target = self.binding()
            self.of()
            it = self.expr()
            if wrapped:
                self.need(")")
            self.nl()
            tests = []
            while self.eat("if"):
                tests.append(self.expr())
                self.nl()
            if not is_async:
                it = call("_c_iter", it)
            groups.append(A.comprehension(target, it, tests, int(is_async)))
        return groups

    def string(self, t):
        prefix, q = STRING_START.match(t.s).groups()
        prefix = (prefix or "").lower()
        template = "t" in prefix
        if not template and "f" not in prefix:
            return const(literal(self.src, t))
        if template and not hasattr(A, "TemplateStr"):
            self.fail("t 문자열은 Python 3.14 이상이 필요해요.", t)
        a, b = t.a + len(prefix) + len(q), t.b - len(q)
        return self.template(a, b, prefix.replace("f", "").replace("t", ""), q, template)

    def template(self, a, b, prefix, quote, template=False):
        text = self.src.text
        parts = []

        def append_plain(start, end):
            raw = text[start:end].replace("{{", "{").replace("}}", "}")
            if raw:
                value = literal(self.src, Tok("str", prefix + quote + raw + quote, start, end))
                parts.append(self.src.mark(const(value), start, end))

        i = last = a
        while i < b:
            if text[i : i + 2] in ("{{", "}}"):
                i += 2
                continue
            if text[i] == "}":
                self.src.error(i, "문자열에 }를 쓰려면 }}처럼 두 번 써 주세요.")
            if text[i] != "{":
                i += 1
                continue
            append_plain(last, i)
            end = field_end(self.src, i, b)
            # Find the expression / conversion / format boundary without parsing
            # a numeric format such as 08,.2f as source code.
            j, depth = i + 1, 0
            while j < end:
                c = text[j]
                if c in "'\"":
                    from .lex import _string_end

                    j = _string_end(self.src, j, STRING_START.match(text, j), end)
                    continue
                if c in "([{":
                    depth += 1
                elif c in ")]}":
                    depth -= 1
                elif not depth and (
                    c == ":"
                    or (
                        c == "!"
                        and text[j + 1 : j + 2] in ("r", "s", "a")
                        and text[j + 2 : j + 3] in (":", "}")
                    )
                ):
                    break
                j += 1
            rhs = text[i + 1 : j].rstrip()
            debug = rhs.endswith("=") and not rhs.endswith(("==", "<=", ">=", "!="))
            if debug:
                parts.append(const(text[i + 1 : j]))
                rhs = rhs[:-1]
            sub = copy.copy(self)
            sub.tokens = scan(self.src, i + 1, i + 1 + len(rhs))
            sub.i = 0
            sub.index_groups()
            x = sub.tuple_expr()
            sub.nl()
            if sub.cur.k != "end":
                sub.fail("서식 문자열의 식이 올바르지 않아요.")
            conv = ord("r") if debug and j == end else -1
            spec = None
            if text[j] == "!":
                conv, j = ord(text[j + 1]), j + 2
            if j < end:
                if text[j] != ":":
                    self.src.error(j, "서식에 :가 필요해요.")
                spec = self.template(j + 1, end, prefix, quote)
            field = (
                A.Interpolation(x, rhs.strip(), conv, spec)
                if template
                else A.FormattedValue(x, conv, spec)
            )
            parts.append(self.src.mark(field, i, end + 1))
            i = last = end + 1
        append_plain(last, b)
        return self.src.mark(A.TemplateStr(parts) if template else A.JoinedStr(parts), a, b)
