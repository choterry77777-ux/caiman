"""Compile a Caiman file and its local module graph. The checker never executes code."""

from __future__ import annotations

import ast as A
import inspect
import os

from .lex import Diagnostic, MAX_SOURCE, Source
from .parser import Parser, call, const


class Bindings(A.NodeVisitor):
    """Inspect only one scope. Nested functions and comprehensions own their stores."""

    def __init__(self):
        self.written = set()
        self.read = set()
        self.explicit = set()

    def visit_Name(self, node):
        if isinstance(node.ctx, A.Store):
            self.written.add(node.id)
        elif isinstance(node.ctx, A.Load):
            self.read.add(node.id)

    def visit_AugAssign(self, node):
        self.generic_visit(node)
        if isinstance(node.target, A.Name):
            self.read.add(node.target.id)

    def visit_Global(self, node):
        self.explicit.update(node.names)

    visit_Nonlocal = visit_Global

    def visit_FunctionDef(self, node):
        pass

    visit_AsyncFunctionDef = visit_ClassDef = visit_Lambda = visit_comprehension = visit_FunctionDef


class Lower(A.NodeTransformer):
    """Use native values for package interoperability, with Caiman field/index semantics."""

    def visit_Module(self, node):
        names = Bindings()
        names.visit(node)
        self.globals = names.written
        return self.generic_visit(node)

    def visit_FunctionDef(self, node):
        # In 1.x a local can use the previous global value in x += n.
        # Only seed declared shadowing names, and never overwrite arguments.
        names = Bindings()
        for child in node.body:
            names.visit(child)
        params = {t.arg for t in A.walk(node.args) if isinstance(t, A.arg)}
        overlap = names.written & names.read & self.globals - params - names.explicit
        head = []
        for key in sorted(overlap):
            if key.startswith("_c_"):
                continue
            stmt = A.If(
                call("_c_defined", const(key)),
                [A.Assign([A.Name(key, A.Store())], call("_c_global", const(key)))],
                [],
            )
            head.append(A.copy_location(stmt, node.body[0]))
        start = int(
            isinstance(node.body[0], A.Expr)
            and isinstance(node.body[0].value, A.Constant)
            and isinstance(node.body[0].value.value, str)
        )
        node.body[start:start] = head
        return self.generic_visit(node)

    visit_AsyncFunctionDef = visit_FunctionDef

    def visit_Call(self, node):
        if isinstance(node.func, A.Attribute):
            attr = node.func
            obj = self.visit(attr.value)
            node.func = A.copy_location(call("_c_member", obj, const(attr.attr)), attr)
            node.args = [self.visit(a) for a in node.args]
            node.keywords = [self.visit(k) for k in node.keywords]
            return node
        return self.generic_visit(node)

    def visit_Attribute(self, node):
        obj = self.visit(node.value)
        if isinstance(node.ctx, A.Load):
            return A.copy_location(call("_c_attr", obj, const(node.attr)), node)
        return A.copy_location(A.Subscript(call("_c_slot", obj), const(node.attr), node.ctx), node)

    def visit_Subscript(self, node):
        self.generic_visit(node)
        if isinstance(node.ctx, A.Load) and not isinstance(node.slice, (A.Tuple, A.Slice, A.Starred)):
            return A.copy_location(call("_c_at", node.value, node.slice), node)
        return node

    def visit_BinOp(self, node):
        self.generic_visit(node)
        if isinstance(node.op, (A.Add, A.Mod)):
            return A.copy_location(
                call("_c_add" if isinstance(node.op, A.Add) else "_c_mod", node.left, node.right), node
            )
        return node

    def visit_Compare(self, node):
        self.generic_visit(node)
        if len(node.ops) == 1 and isinstance(node.ops[0], (A.Eq, A.NotEq)):
            out = call(
                "_c_eq" if isinstance(node.ops[0], A.Eq) else "_c_ne", node.left, node.comparators[0]
            )
            return A.copy_location(out, node)
        return node

    def visit_match_case(self, node):
        # Pattern syntax only allows literal and dotted constant names.
        if node.guard:
            node.guard = self.visit(node.guard)
        node.body = [self.visit(t) for t in node.body]
        return node


ARITY = {
    "input": (0, 1),
    "number": (1, 1),
    "string": (1, 1),
    "type": (1, 1),
    "keys": (1, 1),
    "stdin": (0, 0),
    "env": (1, 2),
    "warn": (1, 1),
    "response": (2, 3),
    "fs.read": (1, 1),
    "fs.exists": (1, 1),
    "fs.write": (2, 2),
    "fs.append": (2, 2),
    "json.parse": (1, 1),
    "json.stringify": (1, 2),
    "http.get": (1, 1),
    "http.post": (2, 2),
    "http.request": (1, 1),
    "math.abs": (1, 1),
    "math.round": (1, 1),
    "math.min": (2, 2),
    "math.max": (2, 2),
}


def at_node(src, node, msg):
    row = src.lines[node.lineno - 1]
    col = len(row.encode("utf-8")[: node.col_offset].decode("utf-8", "ignore"))
    src.error(src.starts[node.lineno - 1] + col, msg)


def check_arity(unit, functions):
    # Only infer calls where no binding can shadow the known callable.
    bound = set(unit.modules)
    for node in A.walk(unit.tree):
        if isinstance(node, A.arg):
            bound.add(node.arg)
        elif isinstance(node, A.Name) and isinstance(node.ctx, A.Store):
            bound.add(node.id)
        elif isinstance(node, (A.FunctionDef, A.AsyncFunctionDef)) and node is not functions.get(
            node.name
        ):
            bound.add(node.name)
        elif isinstance(node, A.ClassDef):
            bound.add(node.name)
    for node in A.walk(unit.tree):
        if (
            not isinstance(node, A.Call)
            or node.keywords
            or any(isinstance(a, A.Starred) for a in node.args)
        ):
            continue
        f = node.func
        if isinstance(f, A.Name):
            key = f.id
        elif isinstance(f, A.Attribute) and isinstance(f.value, A.Name):
            key = f.value.id + "." + f.attr
        else:
            continue
        if key.split(".")[0] in bound:
            continue
        if key in functions:
            fn = functions[key]
            if fn.decorator_list:
                continue
            a = fn.args
            upper = len(a.posonlyargs) + len(a.args)
            lower = upper - len(a.defaults)
            if a.vararg:
                upper = None
        elif key in ARITY:
            lower, upper = ARITY[key]
        else:
            continue
        if len(node.args) < lower or (upper is not None and len(node.args) > upper):
            needed = (
                f"{lower}개 이상"
                if upper is None
                else str(lower) + "개"
                if lower == upper
                else f"{lower}~{upper}개"
            )
            at_node(
                unit.src, node, f"{key}()에 인자 {needed}가 필요해요. 받은 값은 {len(node.args)}개예요."
            )


def read_file(filename):
    try:
        with open(filename, "rb") as f:
            raw = f.read(MAX_SOURCE + 1)
        if len(raw) > MAX_SOURCE:
            raise Diagnostic("한 파일은 4 MiB까지 읽을 수 있어요.", filename, kind="읽기 오류")
        return raw.decode("utf-8-sig")
    except (ValueError, OSError, UnicodeError) as e:
        raise Diagnostic(f"파일을 열 수 없어요. {e}", filename, kind="읽기 오류") from None


class Project:
    def __init__(self, read=read_file):
        self.read = read
        self.units = {}
        self.edges = {}
        self.exports = {}
        self.pending = set()
        self.symbols = []
        self.root = None
        self.total = 0

    def build(self, filename, text=None):
        if not filename.startswith("<"):
            filename = os.path.abspath(filename)
        self.root = filename
        self._build(filename, text)
        return self

    def _build(self, filename, text=None):
        if text is None:
            text = self.read(filename)
        self.total += len(text)
        if self.total > 32 * 1024 * 1024 or len(self.units) >= 256:
            raise Diagnostic("모듈이 너무 많거나 커요.", filename)
        source = Source(filename, text)
        parser = None
        try:
            parser = Parser(source)
            unit = parser.parse()
            self.units[filename] = unit
            self.pending.add(filename)
            self.symbols.extend(unit.symbols)
            available = dict(unit.functions)
            links = []
            for raw, alias, items, token in unit.imports:
                path = os.path.abspath(os.path.join(os.path.dirname(filename), raw))
                if path in self.pending:
                    source.error(token, f"순환 import가 있어요. {raw}", kind="읽기 오류")
                if path not in self.units:
                    try:
                        self._build(path)
                    except Diagnostic as d:
                        if d.data["Kind"] == "읽기 오류" and d.data["File"] == path:
                            source.error(token, f"{raw} 모듈을 열 수 없어요. {d}", kind="읽기 오류")
                        raise
                links.append((path, alias, items))
                if alias:
                    unit.modules.add(alias)
                    continue
                for key, fn in self.exports[path].items():
                    target = key
                    if items and items[0][0] != "*":
                        names = dict(items)
                        if key not in names:
                            continue
                        target = names[key] or key
                    if target in available and available[target] is not fn:
                        source.error(token, f"{target} 함수가 중복돼요. 모듈에 as 이름을 붙여 주세요.")
                    available[target] = fn
            self.edges[filename] = links
            self.exports[filename] = available
            self.pending.discard(filename)
            check_arity(unit, available)
            tree = Lower().visit(unit.tree)
            A.fix_missing_locations(tree)
            unit.code = compile(
                tree, filename, "exec", flags=A.PyCF_ALLOW_TOP_LEVEL_AWAIT, dont_inherit=True
            )
            if filename != self.root and unit.code.co_flags & inspect.CO_COROUTINE:
                source.error(0, "불러오는 모듈의 최상위 await는 async function으로 감싸 주세요.")
        except RecursionError:
            source.error(parser.cur if parser else 0, "식이나 중첩이 너무 깊어요. 함수로 나눠 주세요.")
        except SyntaxError as e:
            row = max(1, min(e.lineno or 1, len(source.lines)))
            raise Diagnostic(
                e.msg, filename, row, max(1, e.offset or 1), text=source.lines[row - 1]
            ) from None
        except (ValueError, TypeError, OverflowError) as e:
            source.error(parser.cur if parser else 0, f"지원하지 않는 식이에요. {e}")
