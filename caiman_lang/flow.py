"""Caiman definitions, decisions and source-first iteration.

All the new constructs are parsed from the same tokens as regular expressions.
Contextual words remain legal names in existing programs.
"""

from __future__ import annotations

import ast as A

from .expressions import CMP, KEYWORDS, call, const, name


class Flow:
    def index_groups(self):
        """Index matching delimiters for constant-time skips during lookahead."""
        self.closing = {}
        stack = []
        for i, t in enumerate(self.tokens):
            if t.s in ("(", "[", "{"):
                stack.append(i)
            elif t.s in (")", "]", "}"):
                self.closing[stack.pop()] = i

    def is_definition(self):
        """A call followed by = or an indented suite declares a named function."""
        if self.cur.k != "id" or self.cur.s in KEYWORDS:
            return False
        i = self.i + 1
        if self.tokens[i].s == "[":
            i = self.closing.get(i, i) + 1
        if self.tokens[i].s != "(":
            return False
        tail = self.tokens[self.closing.get(i, i) + 1]
        if tail.s == "=":
            return True
        return self.cur.s not in ("pick", "repeat", "when", "each", "match", "lambda") and (
            tail.k == "indent" or tail.s == ":"
        )

    def header_ahead(self, word, offset=0):
        """Recognise a contextual header, skipping calls, collections and slices."""
        i = self.i + offset
        if self.tokens[i].s != word:
            return False
        i += 1
        first = self.tokens[i]
        if first.k in ("num", "str") or (first.k == "id" and first.s not in ("is", "in", "not", "for", "if", "as")):
            # Adjacent values are not a valid use of the word as a variable.
            # Parsing them as a header also gives precise missing-colon errors.
            return True
        if first.s == ":":
            return False  # a type annotation on an identifier, e.g. repeat: int = 3
        saw_as = False
        while i < len(self.tokens):
            t = self.tokens[i]
            if t.k == "indent" or t.s == ":":
                if word == "each":
                    return saw_as
                return word != "pick" or t.k == "indent"
            if t.s in ("", "\n", ";", ")", "]", "}", "=", ","):
                if t.s != "," or not saw_as:
                    break
            if t.s == "as":
                saw_as = True
            i = self.closing.get(i, i) + 1
        return False

    def action(self, loop=None):
        """Parse an indented suite or one statement after an inline colon."""
        if not self.eat(":"):
            return self.block(loop)
        if self.end():
            self.fail("콜론 다음에 실행할 문장을 써 주세요.")
        if loop is not None:
            self.loops.append(loop)
        self.nesting += 1
        old, self.pre = self.pre, []
        t = self.cur
        try:
            result = self.statement()
            items = result if isinstance(result, list) else [result]
            body = self.pre + [s if hasattr(s, "lineno") else self.mark(s, t) for s in items]
            if self.at(";") and self.peek().s not in ("", "\n", "}"):
                self.fail("문장이 여러 개면 다음 줄부터 들여써 주세요.")
            return body
        finally:
            self.pre = old
            self.nesting -= 1
            if loop is not None:
                self.loops.pop()

    def choice_value(self):
        """A value may be on the same line or indented on the next line."""
        if self.eat(":"):
            if self.end():
                self.fail("콜론 뒤에 결과로 사용할 값을 적어 주세요.")
            return self.expr()
        if self.cur.k != "indent":
            self.fail("조건과 결과 사이에 콜론(:)이 필요해요.")
        self.take()
        self.nl()
        value = self.expr()
        self.nl()
        self.need("}", "결과에는 값 하나를 적어 주세요. 여러 줄의 작업은 함수로 묶을 수 있어요.")
        return value

    def when_statement(self, start):
        if self.cur.k == "indent":
            self.fail("when 다음에 조건을 적어 주세요. 예를 들어 when score >= 80: 처럼 써요.")
        test = self.expr()
        if self.at("="):
            self.fail("두 값을 비교하려면 ==를 써 주세요.")
        yes = self.action()
        other = []
        if self.following("else"):
            if self.at("when"):
                other = [self.when_statement(self.take())]
            else:
                other = self.action()
        return self.mark(A.If(test, yes, other), start)

    def pick(self, start, *, value):
        """Choose the first matching arm. A selected subject is evaluated exactly once."""
        subject = None if self.cur.k == "indent" else self.expr()
        if self.cur.k != "indent":
            self.fail("pick 뒤에 콜론(:)을 쓰고 다음 줄부터 선택지를 들여써 주세요.")
        self.take()
        self.nl()
        cases = []
        fallback = None
        while not self.at("}"):
            t = self.cur
            if fallback is not None:
                self.fail("else는 pick의 마지막 줄에 한 번만 적어 주세요.")
            if self.eat("else"):
                if not cases:
                    self.fail("else 앞에 조건을 하나 이상 써 주세요.", t)
                fallback = self.choice_value() if value else self.action()
            else:
                if subject is None:
                    test = self.expr()
                else:
                    op = self.comparator()
                    explicit = op in CMP
                    if explicit:
                        self.take()
                        if " " in op:
                            self.take()
                    else:
                        if self.at("="):
                            self.fail("pick에서 같은 값은 = 없이 적거나 ==로 비교해요.")
                        op = "=="
                    if self.cur.k == "indent" or self.at(":"):
                        self.fail("비교할 값을 적어 주세요. 예를 들어 >= 80: 처럼 써요.")
                    target = self.expr()
                    if not explicit and isinstance(target, A.Call) and isinstance(target.func, A.Name) and target.func.id == "_c_span":
                        op = "in"
                    test = self.mark(A.Compare(subject, [CMP[op]()], [target]), t)
                answer = self.choice_value() if value else self.action()
                cases.append((t, test, answer))
            if not self.at("}") and not self.at("\n"):
                self.fail("pick의 다음 선택지는 새 줄에 적어 주세요.")
            self.nl()
        if not cases:
            self.fail("pick에 조건을 하나 이상 적어 주세요.", start)
        if value and fallback is None:
            self.src.error(
                self.cur, "값을 고르는 pick은 마지막에 else: 기본값을 적어 주세요.",
                incomplete=self.cur.k == "dedent" and self.src.open_suite,
            )
        self.take()

        # One test can use the subject directly. Multiple tests share a private
        # binding. Keep evaluation in the current scope so that await, super(),
        # closures and access to class locals continue to work.
        slot = None
        if subject is not None and len(cases) > 1:
            slot = self.unit.unique("pick")
            for n, (_, test, _) in enumerate(cases):
                ref = name(slot) if n else A.NamedExpr(A.Name(slot, A.Store()), subject)
                test.left = A.copy_location(ref, subject)
        if value:
            out = fallback
            for t, test, answer in reversed(cases):
                out = self.mark(A.IfExp(test, answer, out), t)
            if slot:
                # Release the temporary subject even in a long-lived REPL module.
                clear = A.NamedExpr(A.Name(slot, A.Store()), const(None))
                out = A.Subscript(A.Tuple([out, clear], A.Load()), const(0), A.Load())
            return self.mark(out, start)
        branches = fallback or []
        for t, test, body in reversed(cases):
            branches = [self.mark(A.If(test, body, branches), t)]
        if slot:
            # Establish the binding before the try, so a failing subject cannot
            # be hidden by a cleanup error. Also clean up on break/return/throw.
            first = cases[0][1]
            first.left = A.copy_location(name(slot), subject)
            assign = self.src.mark(A.Assign([A.Name(slot, A.Store())], subject), start)
            clean = self.src.mark(A.Delete([A.Name(slot, A.Del())]), start)
            return [assign, self.mark(A.Try(branches, [], [], [clean]), start)]
        return branches

    def each_parts(self):
        if self.cur.k == "indent" or self.at("as"):
            self.fail("each 다음에 순회할 값을 적어 주세요. each scores as n: 처럼 써요.")
        iterator = self.expr()
        self.need("as", "each 목록 as 항목: 형식으로 써 주세요.")
        if self.cur.k == "indent" or self.end() or self.at(":"):
            self.fail("as 뒤에 항목의 이름을 적어 주세요. each scores as n: 처럼 써요.")
        target = self.binding()
        condition = None
        if self.eat("where"):
            if self.cur.k == "indent" or self.end() or self.at(":"):
                self.fail("where 뒤에 항목을 고를 조건을 적어 주세요.")
            condition = self.expr()
        return iterator, target, condition

    def each_value(self, start, async_=False):
        iterator, target, condition = self.each_parts()
        if not async_:
            iterator = A.copy_location(call("_c_iter", iterator), iterator)
        result = self.choice_value()
        tests = [condition] if condition is not None else []
        group = A.comprehension(target, iterator, tests, int(async_))
        return self.mark(A.ListComp(result, [group]), start)

    def each_statement(self, start, async_):
        self.need("each")
        iterator, target, condition = self.each_parts()
        return self.iterator_block(start, target, iterator, async_, condition, modern=True)

    def repeat_statement(self, start):
        if self.cur.k == "indent" or self.at("as"):
            self.fail("repeat 다음에 횟수를 적어 주세요. 예를 들어 repeat 5 as i: 처럼 써요.")
        if self.cur.s in ("while", "until") and self.peek().s != "as":
            mode = self.take()
            test = self.expr()
            if mode.s == "until":
                test = self.mark(A.UnaryOp(A.Not(), test), mode)
            body = self.action(loop=[])
            other = self.action() if self.following("else") else []
            return self.mark(A.While(test, body, other), start)
        count = self.expr()
        if self.eat("as"):
            t = self.cur
            key = self.ident()
            self.check_target(name(key), t)
        else:
            key = self.unit.unique("index")
            t = start
        target = self.src.mark(A.Name(key, A.Store()), t)
        iterator = self.mark(call("_c_repeat", count), start)
        return self.iterator_block(start, target, iterator, False, modern=True)
