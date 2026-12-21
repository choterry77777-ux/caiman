"""Statement parser. Input programs are compiled to location-aware CPython AST."""

from __future__ import annotations

import ast as A
import copy
import re
from dataclasses import dataclass, field

from .expressions import BIN, KEYWORDS, Expressions, call, const, name, stored
from .lex import Source, literal
from .blocks import VERBS, program_tokens
from .flow import Flow

ASSIGN = {op + "=" for op in BIN} | {"=", "++", "--", "??="}
RESERVED = {"args", "req"}
HINTS = "함수와 클래스를 선언하거나 실행할 문장을 써 주세요."


def definition(kind, **fields):
    if "type_params" in kind._fields:
        fields.setdefault("type_params", [])
    return kind(**fields)


def node_name(x):
    if isinstance(x, A.Name):
        return x.id
    if isinstance(x, A.Attribute):
        return x.attr
    if isinstance(x, A.Call):
        return node_name(x.func)
    return ""


def target_names(x):
    return [e.id for e in A.walk(x) if isinstance(e, A.Name) and isinstance(e.ctx, A.Store)]


def assigns(n, value):
    return A.Assign([A.Name(n, A.Store())], value)


@dataclass
class Unit:
    src: Source
    symbols: list = field(default_factory=list)
    imports: list = field(default_factory=list)
    routes: list = field(default_factory=list)
    listen: object = None
    counter: int = 0
    tree: object = None
    code: object = None
    functions: dict = field(default_factory=dict)
    modules: set = field(default_factory=set)

    def unique(self, label):
        self.counter += 1
        return f"_c_{label}_{self.counter}"


class Parser(Flow, Expressions):
    def __init__(self, source):
        self.src = source
        self.tokens = program_tokens(source)
        self.index_groups()
        self.unit = Unit(source)
        self.i = 0
        self.scope = "file"
        self.loops = []
        self.nesting = 0
        self.pre = []
        self.owner = ""
        self.async_fn = False

    @property
    def cur(self):
        return self.tokens[self.i]

    def peek(self, offset=1):
        return self.tokens[min(self.i + offset, len(self.tokens) - 1)]

    def take(self):
        t = self.cur
        if t.k != "end":
            self.i += 1
        return t

    def at(self, s):
        return self.cur.s == s

    def eat(self, s):
        if self.at(s):
            self.take()
            return True
        return False

    def nl(self):
        while self.eat("\n"):
            pass

    def fail(self, message, t=None):
        t = self.cur if t is None else t
        self.src.error(t, message, incomplete=t.k == "end")

    def need(self, s, msg=None):
        if not self.at(s):
            self.fail(msg or f"{s}가 필요해요.")
        return self.take()

    def following(self, s):
        if self.at("\n") and self.peek().s == s:
            self.take()
        return self.eat(s)

    def end(self):
        return self.cur.s in ("", "\n", "}", ";")

    def mark(self, node, start):
        return self.src.mark(node, start, self.tokens[max(0, self.i - 1)])

    def key(self, allow_strings=True):
        if allow_strings and self.cur.k == "str":
            return self.static_string()
        if self.cur.k != "id":
            self.fail("여기에 필드 이름이 필요해요.")
        return self.take().s

    def static_string(self):
        t = self.cur
        if t.k != "str":
            self.fail("따옴표로 감싼 경로가 필요해요.")
        val = literal(self.src, self.take())
        if not isinstance(val, str) or "\x00" in val:
            self.fail("일반 문자열 경로를 사용하세요.", t)
        return val

    def ident(self, *, binding=True):
        t = self.cur
        if t.k != "id" or (binding and (t.s in KEYWORDS or t.s.startswith("_c_"))):
            self.fail("여기에는 변수나 함수 이름이 필요해요.")
        self.take()
        return t.s

    def symbol(self, t, label, kind, args=""):
        line, col = self.src.point(t.a)
        self.unit.symbols.append(
            dict(
                Name=label,
                File=self.src.name,
                Line=line,
                Column=col + 1,
                Kind=kind,
                Arg=args,
                Owner=self.owner,
            )
        )

    def check_target(self, x, t):
        if isinstance(x, A.Name):
            if x.id in RESERVED and self.scope == "file":
                self.fail(f"{x.id}는 실행기가 제공하는 이름이에요.", t)
        elif isinstance(x, (A.Tuple, A.List)):
            for e in x.elts:
                self.check_target(e, t)
        elif isinstance(x, A.Starred):
            self.check_target(x.value, t)
        elif not isinstance(x, (A.Subscript, A.Attribute)):
            self.fail("변수, 필드, 배열의 한 칸 또는 묶음에만 값을 저장할 수 있어요.", t)

    def target(self, x, t, ctx=None):
        self.check_target(x, t)
        return stored(x, ctx)

    def contains_for_binding(self):
        depth = 0
        for t in self.tokens[self.i :]:
            if t.s in ("(", "[", "{"):
                depth += 1
            elif t.s in (")", "]", "}"):
                depth -= 1
                if depth == 0:
                    return False
            elif depth == 1:
                if t.s in (";", "=", ":="):
                    return False
                if t.s in ("of", "in"):
                    return True
        return False

    def binding(self):
        start = self.cur
        items = []
        while True:
            star = self.eat("*")
            if self.cur.s in ("pick", "each") and self.peek().s not in ("[", "."):
                x = self.src.mark(name(self.cur.s), self.take())
            else:
                x = self.expr(16)
            items.append(A.Starred(x, A.Load()) if star else x)
            if not self.eat(","):
                break
        result = items[0] if len(items) == 1 else self.mark(A.Tuple(items, A.Load()), start)
        return self.target(result, start)

    def of(self):
        if not (self.eat("of") or self.eat("in")):
            self.fail("for (항목 of 목록) 형식으로 써 주세요.")

    def parse(self):
        stmts = self.body()
        if self.cur.k != "end":
            self.fail("짝이 없는 닫는 괄호예요.")
        if self.unit.routes and not self.unit.listen:
            self.fail(
                "경로를 열려면 마지막 줄에 listen(8080)처럼 포트를 지정해 주세요.",
                self.unit.routes[0][3],
            )
        # The original language permits calling a plain top-level function before its declaration.
        leading, early, main = [], [], []
        if (
            stmts
            and isinstance(stmts[0], A.Expr)
            and isinstance(stmts[0].value, A.Constant)
            and isinstance(stmts[0].value.value, str)
        ):
            leading.append(stmts.pop(0))
        while stmts and isinstance(stmts[0], A.ImportFrom) and stmts[0].module == "__future__":
            leading.append(stmts.pop(0))
        for s in stmts:
            if isinstance(s, (A.FunctionDef, A.AsyncFunctionDef)) and getattr(s, "early", False):
                early.append(s)
            else:
                main.append(s)
        self.unit.tree = A.Module(body=leading + early + main, type_ignores=[])
        return self.unit

    def body(self):
        out = []
        self.nl()
        while self.cur.k != "end" and not self.at("}"):
            t = self.cur
            if self.unit.listen is not None and self.scope == "file" and self.nesting == 0:
                self.fail("listen()은 파일의 마지막 문장이어야 해요.")
            old, self.pre = self.pre, []
            stmts = self.statement()
            out.extend(self.pre)
            self.pre = old
            for s in stmts if isinstance(stmts, list) else [stmts]:
                out.append(self.mark(s, t) if not hasattr(s, "lineno") else s)
            if not self.end():
                self.fail("문장을 줄바꿈이나 세미콜론으로 나눠 주세요.")
            self.eat(";")
            self.nl()
        return out

    def block(self, loop=None):
        self.nl()
        begin = self.need("{", "줄 끝에 콜론(:)을 쓰고 다음 줄을 들여써 주세요.")
        self.nesting += 1
        if loop is not None:
            self.loops.append(loop)
        body = self.body()
        if loop is not None:
            self.loops.pop()
        self.nesting -= 1
        self.need("}")
        return body or [self.mark(A.Pass(), begin)]

    def condition(self):
        self.need("(", "조건을 ( ) 안에 써 주세요.")
        x = self.expr()
        if self.at("="):
            self.fail("두 값을 비교하려면 ==를 써 주세요.")
        self.need(")", "조건 뒤에 )가 필요해요.")
        return x

    def top(self, t):
        if self.nesting or self.scope != "file":
            self.fail("이 선언은 파일의 가장 바깥쪽에 써 주세요.", t)

    def statement(self):
        t = self.cur
        decos = []
        while self.eat("@"):
            decos.append(self.expr())
            if not self.eat("\n"):
                self.fail("데코레이터 뒤에는 줄을 바꿔 주세요.")
            self.nl()
        async_ = self.eat("async")
        if self.eat("function"):
            return self.function(t, decos, async_)
        if self.is_definition():
            return self.function(t, decos, async_)
        if not async_ and self.eat("class"):
            return self.class_def(t, decos)
        if decos:
            self.fail("데코레이터 다음에는 함수나 클래스를 선언하세요.")
        if self.header_ahead("each"):
            return self.each_statement(t, async_)
        if self.at("for"):
            return self.for_statement(t, async_)
        if self.eat("with"):
            return self.with_statement(async_)
        if self.cur.s in VERBS and self.peek().k == "str":
            return self.route(t, async_)
        if async_:
            self.fail("async는 함수, each, for, with 또는 HTTP 경로 앞에 써요.")
        if self.header_ahead("pick"):
            return self.pick(self.take(), value=False)
        if self.header_ahead("when"):
            return self.when_statement(self.take())
        if self.header_ahead("repeat"):
            return self.repeat_statement(self.take())
        if self.eat("if"):
            return self.if_statement(t)
        if self.eat("while"):
            test = self.condition()
            body = self.block(loop=[])
            other = self.block() if self.following("else") else []
            return A.While(test, body, other)
        if self.eat("break"):
            if not self.loops:
                self.fail("break는 반복문 안에서만 쓸 수 있어요.", t)
            return A.Break()
        if self.eat("continue"):
            if not self.loops:
                self.fail("continue는 반복문 안에서만 쓸 수 있어요.", t)
            return A.Continue()
        if self.eat("return"):
            if self.scope not in ("function", "route"):
                self.fail("return은 함수나 HTTP 경로 안에서만 쓸 수 있어요.", t)
            if self.end():
                return A.Return(value=None)
            value = self.tuple_expr()
            if self.scope == "route":
                value = call("_c_reply", value)
            return A.Return(value)
        if self.eat("try"):
            return self.try_statement(t)
        if self.eat("throw"):
            if self.end():
                return A.Raise(exc=None, cause=None)
            value = self.expr()
            cause = self.expr() if self.eat("from") else None
            return A.Raise(call("_c_exception", value), cause)
        if self.eat("assert"):
            test = self.expr()
            msg = self.expr() if self.eat(",") else None
            if msg is None and isinstance(test, A.Tuple) and len(test.elts) == 2:
                test, msg = test.elts
            return A.Assert(test, msg)
        if self.eat("del"):
            xs = self.tuple_expr()
            self.target(xs, t, A.Del())
            return A.Delete(xs.elts if isinstance(xs, A.Tuple) else [xs])
        if self.eat("pass"):
            return A.Pass()
        if self.eat("global") or self.eat("nonlocal"):
            names = [self.ident()]
            while self.eat(","):
                names.append(self.ident())
            return A.Global(names) if t.s == "global" else A.Nonlocal(names)
        if self.at("import") or (
            self.at("from") and (self.peek().k in ("str", "id") or self.peek().s in (".", "..", "..."))
        ):
            return self.import_statement(t)
        if self.at("match") and self.peek().s == "(" and self.is_match():
            return self.match_statement()
        if self.at("type") and self.peek().k == "id" and self.peek(2).s in ("=", "["):
            self.take()
            key = self.ident()
            params = self.type_params()
            self.need("=")
            if not hasattr(A, "TypeAlias"):
                self.fail("type 별칭에는 Python 3.12 이상이 필요해요.", t)
            return A.TypeAlias(A.Name(key, A.Store()), params, self.expr())
        if t.s in ("print", "listen", "exit"):
            self.take()
            self.need(
                "(",
                '출력은 print("안녕")처럼 괄호 안에 값을 넣어 주세요.'
                if t.s == "print"
                else f"{t.s} 뒤에 ( 가 필요해요.",
            )
            args, kws = self.args()
            if t.s == "listen":
                self.top(t)
                if not self.unit.routes:
                    self.fail("listen() 앞에 GET 또는 POST 같은 경로를 선언하세요.", t)
                if len(args) != 1:
                    self.fail("listen()에는 포트나 주소 한 개가 필요해요.", t)
                self.unit.listen = t
            if t.s == "exit":
                if self.scope != "file":
                    self.fail("exit()는 CLI 본문에서만 사용할 수 있어요.", t)
                if len(args) != 1 or kws:
                    self.fail("exit()에는 종료 코드 한 개가 필요해요.", t)
            return A.Expr(self.mark(A.Call(name("_c_" + t.s), args, kws), t))
        return self.simple()

    def if_statement(self, t):
        test = self.condition()
        yes = self.block()
        other = []
        if self.following("else"):
            if self.at("if"):
                other = [self.if_statement(self.take())]
            else:
                other = self.block()
        return self.mark(A.If(test, yes, other), t)

    def simple(self):
        t = self.cur
        x = self.tuple_expr()
        if self.eat(":"):
            if isinstance(x, A.Tuple):
                self.fail("형식 주석은 이름 하나에 지정하세요.", t)
            typ = self.expr()
            value = self.expr() if self.eat("=") else None
            if not isinstance(x, (A.Name, A.Subscript, A.Attribute)):
                self.fail("타입 주석을 붙일 수 없는 대상이에요.", t)
            return self.mark(A.AnnAssign(self.target(x, t), typ, value, int(isinstance(x, A.Name))), t)
        if self.cur.s not in ASSIGN:
            return self.mark(A.Expr(x), t)
        op = self.take()
        if op.s == "=":
            targets = [self.target(x, t)]
            self.nl()
            val = self.tuple_expr()
            while self.eat("="):
                targets.append(self.target(val, t))
                val = self.tuple_expr()
            return self.mark(A.Assign(targets, val), t)
        if isinstance(x, (A.Tuple, A.List, A.Starred)):
            self.fail("복합 대입은 한 곳에만 할 수 있어요.", t)
        if op.s == "??=":
            if not isinstance(x, A.Name):
                self.fail("??= 왼쪽에는 변수 이름을 써 주세요.", t)
            assign = A.Assign([self.target(copy.deepcopy(x), t)], self.expr())
            return self.mark(A.If(A.Compare(x, [A.Is()], [const(None)]), [assign], []), t)
        val = const(1) if op.s in ("++", "--") else self.expr()
        operator = BIN[op.s[:-1]]()
        if isinstance(x, A.Name) and op.s in ("+=", "%="):
            # Caiman list addition and merging objects create a new container.
            return self.mark(
                A.Assign([self.target(copy.deepcopy(x), t)], self.mark(A.BinOp(x, operator, val), t)), t
            )
        return self.mark(A.AugAssign(self.target(x, t), operator, val), t)

    def iterator_block(self, t, target, iterator, async_, condition=None, *, modern=False):
        suite = self.action if modern else self.block
        body = suite(loop=[])
        if condition is not None:
            body = [A.copy_location(A.If(condition, body, []), condition)]
        other = suite() if self.following("else") else []
        if not async_:
            iterator = self.mark(call("_c_iter", iterator), t)
        cls = A.AsyncFor if async_ else A.For
        loop = self.mark(cls(target, iterator, body, other), t)
        # Restore a pre-existing loop binding, also on break, return or exceptions.
        before, after = [], []
        for key in dict.fromkeys(target_names(target)):
            saved = self.unit.unique("previous")
            before.append(self.src.mark(assigns(saved, call("_c_saved", const(key))), t))
            yes = [A.Delete([A.Name(key, A.Del())])]
            yes = [A.Try(yes, [A.ExceptHandler(name("_c_name_error"), None, [A.Pass()])], [], [])]
            test = A.Compare(name(saved), [A.Is()], [name("_c_empty")])
            restore = A.If(test, yes, [assigns(key, name(saved))])
            after += [
                self.src.mark(restore, t),
                self.src.mark(A.Delete([A.Name(saved, A.Del())]), t),
            ]
        if not before:
            return loop
        return before + [self.mark(A.Try([loop], [], [], after), t)]

    def for_statement(self, t, async_):
        self.need("for")
        if not self.at("("):
            self.fail("for 다음에는 ( 가 필요해요.")
        each = self.contains_for_binding()
        self.take()
        if each:
            target = self.binding()
            self.of()
            iterator = self.expr()
            self.need(")")
            return self.iterator_block(t, target, iterator, async_)
        if async_:
            self.fail("async for에는 of로 순회할 값이 필요해요.", t)
        before = [] if self.at(";") else [self.simple()]
        self.need(";", "for (항목 of 목록) 또는 for (i = 0; i < 5; i++) 형식이에요.")
        cond = const(True) if self.at(";") else self.expr()
        self.need(";", "for의 조건 뒤에는 세미콜론이 필요해요.")
        update = None if self.at(")") else self.simple()
        self.need(")")
        body = self.block(loop=[])
        other = self.block() if self.following("else") else []
        if update is not None:
            # Put the update at the loop head after the first pass. This preserves
            # correct ordering even for continue inside try/finally.
            flag = self.unit.unique("first")
            before.append(self.src.mark(assigns(flag, const(True)), t))
            start = self.src.mark(A.If(name(flag), [assigns(flag, const(False))], [update]), t)
            done = self.mark(A.If(A.UnaryOp(A.Not(), cond), other + [A.Break()], []), t)
            return before + [self.mark(A.While(const(True), [start, done] + body, []), t)]
        return before + [self.mark(A.While(cond, body, other), t)]

    def with_statement(self, async_):
        self.need("(", "with (표현식 as 이름): 다음 줄을 들여써 주세요.")
        items = []
        while not self.at(")"):
            x = self.expr()
            t = self.cur
            v = self.target(self.expr(16), t) if self.eat("as") else None
            items.append(A.withitem(x, v))
            if not self.eat(","):
                break
        if not items:
            self.fail("with에 사용할 값을 써 주세요.")
        self.need(")")
        return (A.AsyncWith if async_ else A.With)(items, self.block())

    def try_statement(self, t):
        body = self.block()
        handlers = []
        star = None
        while self.following("catch"):
            c = self.peek(-1)
            group = self.eat("*")
            if star is not None and star != group:
                self.fail("catch와 catch*를 한 try에 섞을 수 없어요.", c)
            star = group
            self.need("(", "catch (오류이름) 또는 catch (오류종류 as 이름)으로 써 주세요.")
            binding, typ, original = None, name("_c_error"), False
            if self.cur.k == "id" and self.peek().s == ")" and not self.cur.s[0].isupper():
                binding = self.ident()
            else:
                original = True
                typ = self.expr()
                if self.eat("as"):
                    binding = self.ident()
            self.need(")")
            suite = self.block()
            arg = self.unit.unique("error")
            if binding:
                value = name(arg) if original else call("_c_message", name(arg))
                suite.insert(0, self.src.mark(assigns(binding, value), c))
            handlers.append(self.mark(A.ExceptHandler(typ, arg, suite), c))
        other = self.block() if handlers and self.following("else") else []
        final = self.block() if self.following("finally") else []
        if not handlers and not final:
            self.fail("try 뒤에 catch (err) 또는 finally가 필요해요.")
        return (A.TryStar if star else A.Try)(body, handlers, other, final)

    def type_params(self):
        if not self.eat("["):
            return []
        if not hasattr(A, "TypeVar"):
            self.fail("제네릭 선언에는 Python 3.12 이상이 필요해요.")
        result = []
        while not self.at("]"):
            t = self.cur
            kind = A.ParamSpec if self.eat("**") else A.TypeVarTuple if self.eat("*") else A.TypeVar
            vals = dict(name=self.ident())
            if kind == A.TypeVar:
                vals["bound"] = self.expr() if self.eat(":") else None
            if self.eat("="):
                if "default_value" not in kind._fields:
                    self.fail("타입 기본값은 Python 3.13 이상에서 지원돼요.")
                vals["default_value"] = self.expr()
            result.append(self.mark(kind(**vals), t))
            if not self.eat(","):
                break
        self.need("]")
        if not result:
            self.fail("타입 매개변수 이름이 필요해요.")
        return result

    def parameters(self, annotations=True):
        self.need("(", "함수 이름 뒤에 ( 가 필요해요.")
        posonly, pos, defaults, kw, kw_defaults = [], [], [], [], []
        vararg, kwarg, starred, seen = None, None, False, set()
        while not self.at(")"):
            t = self.cur
            if self.eat("/"):
                if posonly or not pos or starred:
                    self.fail("위치 인자 뒤에서 /를 한 번만 사용하세요.", t)
                posonly, pos = pos, []
            else:
                if kwarg:
                    self.fail("** 매개변수가 마지막이어야 해요.", t)
                kind = "**" if self.eat("**") else "*" if self.eat("*") else ""
                if kind == "*":
                    if starred:
                        self.fail("* 매개변수가 중복됐어요.", t)
                    starred = True
                    if self.eat(","):
                        continue
                key = self.ident()
                if key in seen:
                    self.fail(f"매개변수 {key}가 중복돼요.", t)
                seen.add(key)
                ann = self.expr() if annotations and self.eat(":") else None
                arg = self.mark(A.arg(key, ann), t)
                default = self.expr() if self.eat("=") else None
                if kind and default is not None:
                    self.fail("가변 매개변수에는 기본값을 줄 수 없어요.", t)
                if kind == "**":
                    kwarg = arg
                elif kind == "*":
                    vararg = arg
                elif starred:
                    kw.append(arg)
                    kw_defaults.append(default)
                else:
                    pos.append(arg)
                    if default is not None:
                        defaults.append(default)
                    elif defaults:
                        self.fail("기본값이 없는 매개변수를 먼저 적어 주세요.", t)
            if not self.eat(","):
                break
        self.need(")", "매개변수 사이에 쉼표를 넣고 )로 닫아 주세요.")
        if starred and not vararg and not kw:
            self.fail("* 뒤에 이름을 지정할 매개변수가 필요해요.")
        return A.arguments(posonly, pos, vararg, kw, kw_defaults, kwarg, defaults)

    def in_scope(self, scope, owner, async_, equation=False):
        old = self.scope, self.owner, self.loops, self.async_fn
        self.scope, self.owner, self.loops, self.async_fn = scope, owner, [], async_
        try:
            if not equation:
                return self.block()
            if self.end():
                self.fail("함수의 = 뒤에 결과가 되는 식을 써 주세요. 여러 문장은 콜론(:)으로 시작해요.")
            start = self.cur
            old_pre, self.pre = self.pre, []
            self.nesting += 1
            try:
                result = self.tuple_expr()
                return self.pre + [self.mark(A.Return(result), start)]
            finally:
                self.pre = old_pre
                self.nesting -= 1
        finally:
            self.scope, self.owner, self.loops, self.async_fn = old

    def function(self, t, decos, async_, anonymous=False):
        label = self.unit.unique("function") if anonymous else self.ident()
        method = self.scope == "class" and not anonymous
        real_name = "__init__" if method and label == "init" else label
        params = self.type_params()
        opening = self.cur
        args = self.parameters()
        arg_source = self.src.text[opening.b : self.peek(-1).a].strip()
        returns = self.expr() if self.eat(":") else None
        if method:
            mods = {node_name(d) for d in decos}
            if "staticmethod" not in mods:
                receiver = "cls" if "classmethod" in mods else "this"
                positional = args.posonlyargs + args.args
                if not positional or positional[0].arg not in ("self", "this", "cls"):
                    where = args.posonlyargs or args.args
                    where.insert(0, self.src.mark(A.arg(receiver, None), t))
        if not anonymous:
            self.symbol(t, label, "method" if method else "function", arg_source)
        equation = not anonymous and self.eat("=")
        body = self.in_scope("function", label, async_, equation)
        cls = A.AsyncFunctionDef if async_ else A.FunctionDef
        fn = definition(
            cls,
            name=real_name,
            args=args,
            body=body,
            decorator_list=decos,
            returns=returns,
            **({"type_params": params} if params else {}),
        )
        if self.scope == "file" and self.nesting == 0 and not anonymous:
            if label in self.unit.functions:
                self.fail(f"함수 {label}가 이미 있어요.", t)
            self.unit.functions[label] = fn
            allargs = (
                args.posonlyargs
                + args.args
                + args.kwonlyargs
                + [x for x in (args.vararg, args.kwarg) if x]
            )
            fn.early = not (
                decos
                or args.defaults
                or any(args.kw_defaults)
                or params
                or returns
                or any(a.annotation for a in allargs)
            )
        return self.mark(fn, t)

    def anonymous(self, t, async_):
        fn = self.function(t, [], async_, anonymous=True)
        if (
            not async_
            and len(fn.body) == 1
            and isinstance(fn.body[0], A.Return)
            and not fn.returns
            and not any(isinstance(n, (A.Await, A.Yield, A.YieldFrom)) for n in A.walk(fn.body[0]))
        ):
            return A.Lambda(fn.args, fn.body[0].value or const(None))
        self.pre.append(fn)
        return name(fn.name)

    def class_def(self, t, decos):
        key = self.ident()
        self.symbol(t, key, "class")
        params = self.type_params()
        bases, kws = [], []
        if self.eat("extends"):
            bases.append(self.expr())
            while self.eat(","):
                bases.append(self.expr())
        elif self.eat("("):
            bases, kws = self.args()
        body = self.in_scope("class", key, False)
        return definition(
            A.ClassDef,
            name=key,
            bases=bases,
            keywords=kws,
            body=body,
            decorator_list=decos,
            **({"type_params": params} if params else {}),
        )

    def dotted(self):
        parts = [self.ident(binding=False)]
        while self.eat("."):
            parts.append(self.ident(binding=False))
        if parts[0].startswith("_c_"):
            self.fail("실행기 전용 이름은 가져올 수 없어요.")
        return ".".join(parts)

    def import_statement(self, t):
        from_ = self.take().s == "from"
        local = self.cur.k == "str"
        level = 0
        if from_ and not local:
            while self.cur.s in (".", "..", "..."):
                level += len(self.take().s)
        path = self.static_string() if local else None if level and self.at("import") else self.dotted()
        if local:
            self.top(t)
            if not path or not path.endswith(".cai"):
                self.fail(
                    '로컬 파일은 import "파일.cai"처럼 불러오세요. Python 모듈은 따옴표 없이 적어요.', t
                )
        aliases = []
        if from_:
            self.need("import")
            paren = self.eat("(")
            while True:
                word = "*" if self.eat("*") else self.ident(binding=False)
                alias = self.ident() if self.eat("as") else None
                aliases.append((word, alias))
                if not self.eat(",") or (paren and self.at(")")):
                    break
            if paren:
                self.need(")")
        if local:
            alias = self.ident() if not from_ and self.eat("as") else None
            self.unit.imports.append((path, alias, aliases, t))
            if alias:
                self.symbol(t, alias, "module")
            return A.Expr(call("_c_import", const(len(self.unit.imports) - 1)))
        if from_:
            for k, alias in aliases:
                self.unit.modules.add(alias or k)
            return A.ImportFrom(
                path, [self.src.mark(A.alias(k, alias), t) for k, alias in aliases], level
            )
        result = []
        while True:
            alias = self.ident() if self.eat("as") else None
            bound = alias or path.split(".")[0]
            self.unit.modules.add(bound)
            self.symbol(t, bound, "module")
            result.append(self.src.mark(A.alias(path, alias), t))
            if not self.eat(","):
                break
            path = self.dotted()
        return A.Import(result)

    def route(self, t, async_):
        method = self.take().s
        self.top(t)
        path = self.static_string()
        if not path.startswith("/") or re.search(r"[\s?#%]", path):
            self.fail("경로는 /로 시작하고 쿼리 문자열을 포함하지 않아요.", t)
        parts = path.split("/")
        names = [k[1:] for k in parts if k.startswith(":")]
        if any(not k.isidentifier() for k in names) or len(set(names)) != len(names):
            self.fail("경로 변수 이름이 잘못됐거나 중복돼요.", t)
        shape = [k if not k.startswith(":") else ":" for k in parts]
        for verb, old, _, _ in self.unit.routes:
            if verb == method and shape == [
                k if not k.startswith(":") else ":" for k in old.split("/")
            ]:
                self.fail(f"{method} {path} 경로가 중복돼요.", t)
        owner = f"{method} {path}"
        self.symbol(t, owner, "route")
        label = self.unit.unique("route")
        self.unit.routes.append((method, path, label, t))
        body = self.in_scope("route", owner, async_)
        args = A.arguments([], [A.arg("req", None)], None, [], [], None, [])
        return definition(
            A.AsyncFunctionDef if async_ else A.FunctionDef,
            name=label,
            args=args,
            body=body,
            decorator_list=[],
            returns=None,
        )

    def is_match(self):
        depth = 0
        for i in range(self.i + 1, len(self.tokens)):
            t = self.tokens[i]
            if t.s == "(":
                depth += 1
            elif t.s == ")":
                depth -= 1
                if depth == 0:
                    j = i + 1
                    if self.tokens[j].k == "nl":
                        j += 1
                    return self.tokens[j].s == "{"
        return False

    def pattern(self):
        t = self.cur
        patterns = [self.pattern_atom()]
        while self.eat("|"):
            patterns.append(self.pattern_atom())
        x = patterns[0] if len(patterns) == 1 else A.MatchOr(patterns)
        if self.eat("as"):
            x = A.MatchAs(x, self.ident())
        return self.mark(x, t)

    def pattern_atom(self):
        t = self.cur
        if self.eat("*"):
            key = self.ident()
            x = A.MatchStar(None if key == "_" else key)
        elif self.at("[") or self.at("("):
            end = "]" if self.take().s == "[" else ")"
            items = []
            while not self.at(end):
                items.append(self.pattern())
                if not self.eat(","):
                    break
            self.need(end)
            x = A.MatchSequence(items)
        elif self.eat("{"):
            keys, pats, rest = [], [], None
            self.nl()
            while not self.at("}"):
                if self.eat("**"):
                    rest = self.ident()
                    self.eat(",")
                    self.nl()
                    break
                k = self.cur
                if k.k == "id":
                    key = self.src.mark(const(self.take().s), k)
                else:
                    key = self.expr(16)
                keys.append(key)
                self.need(":")
                pats.append(self.pattern())
                self.nl()
                if not self.eat(","):
                    break
                self.nl()
            self.need("}")
            x = A.MatchMapping(keys, pats, rest)
        elif t.s in ("true", "false", "null"):
            self.take()
            x = A.MatchSingleton({"true": True, "false": False, "null": None}[t.s])
        elif t.k == "id":
            val = self.mark(name(self.ident()), t)
            while self.eat("."):
                val = self.mark(A.Attribute(val, self.key(False), A.Load()), t)
            if self.eat("("):
                pos, kw, sub = [], [], []
                while not self.at(")"):
                    if self.cur.k == "id" and self.peek().s == "=":
                        kw.append(self.take().s)
                        self.take()
                        sub.append(self.pattern())
                    else:
                        pos.append(self.pattern())
                    if not self.eat(","):
                        break
                self.need(")")
                x = A.MatchClass(val, pos, kw, sub)
            elif isinstance(val, A.Attribute):
                x = A.MatchValue(val)
            else:
                x = A.MatchAs(None, None if t.s == "_" else t.s)
        else:
            x = A.MatchValue(self.expr(14))
        return self.mark(x, t)

    def match_statement(self):
        self.take()
        test = self.condition()
        self.nl()
        self.need("{")
        self.nl()
        cases = []
        while not self.at("}"):
            t = self.cur
            if self.eat("default"):
                pat = self.src.mark(A.MatchAs(None, None), t)
            else:
                self.need("case", "match 안에는 case 또는 default가 필요해요.")
                pat = self.pattern()
            guard = self.condition() if self.eat("if") else None
            cases.append(A.match_case(pat, guard, self.block()))
            self.eat(";")
            self.nl()
        if not cases:
            self.fail("최소 한 가지 경우를 적어 주세요.")
        self.need("}")
        return A.Match(test, cases)
