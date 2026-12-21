"""Run the new syntax through the public parser, formatter, CLI and REPL."""

from __future__ import annotations

import ast
import json
from pathlib import Path
import subprocess
import sys
import unittest

from caiman_lang.compiler import Project
from caiman_lang.formatter import format_source, indent_blocks
from caiman_lang.lex import Diagnostic, Source
from caiman_lang.parser import Parser

ROOT = Path(__file__).resolve().parents[1]


def result(source, *args):
    return subprocess.run(
        [sys.executable, "-I", "-B", ROOT / "caiman.pyz", *(args or ["-"])],
        input=source, text=True, capture_output=True, timeout=12,
    )


class FlowTests(unittest.TestCase):
    def run_code(self, code, expected):
        src = code.strip("\n") + "\n"
        proc = result(src)
        self.assertEqual(proc.returncode, 0, proc.stderr)
        self.assertEqual(proc.stdout, expected)
        self.assertFalse(proc.stderr)
        formatted = format_source(src)
        self.assertEqual(formatted, format_source(formatted))
        self.assertEqual(self.tree(src), self.tree(formatted))

    def tree(self, code):
        return ast.dump(Parser(Source("flow.cai", code)).parse().tree)

    def test_intro(self):
        self.run_code((ROOT / "examples/score.cai").read_text(), "합격\n0\n1\n2\n3\n4\n")
        self.run_code((ROOT / "examples/first.cai").read_text(),"무료 배송\n상품 합계 5000 원\n")
        self.run_code((ROOT / "examples/grades.cai").read_text(),
            "73 C\n85 B\n92 A\n66 C\n100 A\n통과 [85, 92, 100]\n")

    def test_equations_and_blocks(self):
        self.run_code("""
print(더하기(2,3))
더하기(a,b) = a + b
amount(price: int, qty: int = 1, *, cut = 0): int = price * qty - cut
both(a, b) = a, b
factory(x):
    inner(n = 2) = x * n
    return inner
value(n: int): int:
    return factory(n)()
print(amount(120,3,cut=10), both(1,2), value(4))
""","5\n350 (1, 2) 8\n")

    def test_recursion_and_decorators(self):
        self.run_code("""
traced(f):
    call(x):
        print(f.__name__)
        return f(x)
    return call
fact(n) = pick n:
    <= 1: 1
    else: n * fact(n - 1)
@traced
run(n) = fact(n)
print(run(6))
""", "run\n720\n")

    def test_methods(self):
        self.run_code("""
class Point:
    init(x):
        this.x = x
    doubled() = this.x * 2
    @staticmethod
    create(y) = Point(y)
class Offset extends Point:
    doubled() = super().doubled() + 5
print(Point.create(3).doubled(), Offset(3).doubled())
""", "6 11\n")

    def test_subject_once_and_no_unselected_side_effects(self):
        self.run_code("""
audit = []
note(n):
    audit.push(n)
    return n
chosen = pick note(85):
    >= note(90): 1 / 0
    >= note(80): note(1)
    >= note(70): note(2)
    else: note(3)
print(chosen, audit)
pick note(0):
    -1: print("bad")
    0: print("ok")
    else: print(1/0)
print(audit)
""", "1 [85, 90, 80, 1]\nok\n[85, 90, 80, 1, 0]\n")

    def test_pick_values_ranges_and_truth(self):
        self.run_code("""
grade(x) = pick x:
    null: "missing"
    true: "yes"
    0: "zero"
    1..10: "small"
    in [40,50]: "mid"
    >= 60: "big"
    else: "other"
print(each [null, true, 0, 1, 10, 40, 60, 11] as x: grade(x))
choice(flag) = pick:
    flag && 1 == 1: "yes"
    else: "no"
print(choice(true), choice(false))
""", '["missing", "yes", "zero", "small", "small", "mid", "big", "other"]\nyes no\n')

    def test_branches_as_statements(self):
        self.run_code("""
each 0..3 as n:
    pick n:
        0: continue
        1:
            print("one")
            print(n)
        2: break
        else: print("bad")
pick:
    2 < 1: print("never")
when false: print("bad")
else when true: print("yes")
else: print("bad")
""", "one\n1\nyes\n")

    def test_repeat(self):
        self.run_code("""
i = 20
repeat 0: print("bad")
repeat 2: print("ok")
repeat 5 as i:
    when i == 2: continue
    when i == 4: break
    print(i)
else: print("bad")
print(i)
n = 3
repeat until n == 0:
    n--
repeat while n < 2: n++
else: print(n)
repeat until true: print("bad")
repeat 2 + 2 as i: print(i, end="")
""", "ok\nok\n0\n1\n3\n20\n2\n0123")

    def test_invalid_counts(self):
        for count in ["-1", "1.4", "true", "null", "'5'"]:
            with self.subTest(count=count):
                proc = result(f"repeat {count}: print('bad')")
                self.assertEqual(proc.returncode, 1)
                self.assertIn("repeat 횟수", proc.stderr)
                self.assertFalse(proc.stdout)

    def test_each_as_statement_or_value(self):
        self.run_code("""
items = [1,2,3]
i = 42
each items as i where i > 1:
    items.push(i)
else:
    print("done")
print(i, items)
each [(3,4), (1,2)] as x,y where x > 1: print(x+y)
print(each 5..1 as n where n % 2 == 1: n * n)
words = each "카이만" as ch:
    ch + "!"
print(words)
""", 'done\n42 [1, 2, 3, 2, 3]\n7\n[25, 9, 1]\n["카!", "이!", "만!"]\n')

    def test_loop_bindings_restore_after_exceptions(self):
        self.run_code("""
key = "original"
try:
    repeat 2 as key:
        each 1..3 as key:
            throw "done"
catch (err):
    print(key, err)
""","original done\n")

    def test_nested_values(self):
        self.run_code("""
prices = [{name:"A",price:3000},{name:"B",price:500}]
labels = each prices as p: pick p.price:
    >= 1000: p.name + "!"
    else: p.name
print(labels)
meta = {
    tag: pick labels.length:
        2: "ok"
        else: null
}
print(meta.tag)
print(pick 2:
    1: "no"
    else:
        pick 3:
            3: "yes"
            else: "no"
)
""", '["A!", "B"]\nok\nyes\n')

    def test_async_traversal_and_equation(self):
        self.run_code("""
import asyncio
async double(n) = await asyncio.sleep(0, result=n*2)
async generate():
    each 1..3 as n:
        yield n
async main():
    out = async each generate() as n where n > 1: await double(n)
    print(out)
    async each generate() as n where n < 2:
        print(await double(n))
await main()
""", "[4, 6]\n2\n")

    def test_old_identifiers_and_field_names(self):
        self.run_code("""
pick = 5
repeat: int = 6
each = 7
when = 8
data = {
    pick:
        pick,
    each:
        each,
    repeat: repeat, when: when, where: "here"
}
print(data.pick, data.repeat, data.each, data.when, data.where)
function show(pick, when) { return pick + when }
print(show(2,3))
each [10] as pick:
    print(pick)
print(pick)
""", "5 6 7 8 here\n5\n10\n5\n")

    def test_positions_and_editor(self):
        code = '더하기(a, b) = a + b\nprint(더하기(1, 2))\n'
        proc = result(code, "check", "--stdin", "new.cai")
        findings = json.loads(proc.stdout)
        self.assertIsNone(findings["Problem"])
        s = findings["Symbols"][0]
        self.assertEqual((s["Line"], s["Column"], s["Name"], s["Arg"]), (1, 1, "더하기", "a, b"))
        error = result('bug(n) = pick n:\n    0: 5\n    1: 1/0\n    else: 2\nprint(bug(1))')
        self.assertIn("3줄",error.stderr)
        self.assertIn("0으로",error.stderr)

    def test_new_repl(self):
        proc = result("grade(n) = pick n:\n    >= 80: 'pass'\n    else: 'fail'\n\ngrade(85)\nrepeat 2 as i:\n    print(i)\n\n:q\n","-i")
        self.assertEqual(proc.returncode,0)
        self.assertEqual(proc.stderr,"")
        self.assertIn("cai> pass",proc.stdout)
        self.assertIn("0\n1\n",proc.stdout)

    def test_mixed_syntax_and_line_endings(self):
        src = '\ufeffidentity(n) = n\r\nwhen true:\r\n\tif (true) { print(identity({name:"A"}).name) }\r\n'
        new = indent_blocks(src)
        self.assertEqual(self.tree(src), self.tree(new))
        self.assertTrue(new.startswith("\ufeff"))
        self.assertNotIn("\n",new.replace("\r\n",""))
        self.run_code(new, "A\n")

    def test_diagnostics(self):
        for code, message in [
            ("n = pick 1:\n    >= 1: 'hi'","else"),
            ("pick 1:\n    else: pass","else"),
            ("pick 1:\n    0: pass\n    else: pass\n    1: pass", "마지막"),
            ("each items:\n    print(1)", "as"),
            ("each items as:\n    print(1)", "as"),
            ("each items as x where: print(1)","where"),
            ("when x = 5: print(1)", "=="),
            ("repeat 5\n    print(1)", "콜론"),
            ("repeat 5 as i:\nprint(i)", "들여"),
            ("repeat 3: print(1); print(2)", "여러"),
            ("f(a) =","결과"),
            ("f(a,b) = a+b\nprint(f(1))", "2개"),
            ("x = pick 1:\n    0: 1\n    else: print(2)", "print"),
        ]:
            with self.subTest(code=code):
                with self.assertRaises(Diagnostic) as ctx:
                    Project().build("<test>", code)
                self.assertIn(message,str(ctx.exception))
