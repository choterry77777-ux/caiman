"""Caiman 2.1 indentation, original positions, editor conversion and legacy compatibility."""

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


def tree(code):
    return ast.dump(Parser(Source("check.cai", code)).parse().tree)


class Blocks(unittest.TestCase):
    def run_source(self, code):
        r = subprocess.run(
            [sys.executable, "-I", "-B", ROOT / "caiman.pyz", "-"],
            input=code,
            text=True,
            capture_output=True,
            timeout=12,
        )
        self.assertEqual(r.returncode, 0, r.stderr)
        return r.stdout

    def test_nested_branches_and_empty_lines(self):
        code = """
function test(x):
    if (x > 0):  // first
        # comment
        if (x > 1):
            print("large")

        else:
            print("one")
    else if (x == 0):
        print("zero")
    else:
        print("negative")
    return "end"

for (value of [2,1,0,-1]):
    print(test(value))
print("done")"""
        self.assertEqual(
            self.run_source(code), "large\nend\none\nend\nzero\nend\nnegative\nend\ndone\n"
        )

    def test_colons_that_are_not_blocks(self):
        code = """
function describe(
    x: list[int],
    more = false
): str:
    data = {
        name:
            "지우",
        items: x[1:],
        extra: more ? {x:1} : {}
    }
    names = {data.name, "지우"}
    f = lambda(v): v + 1
    return f"{{{data.name}}} {f(len(names)):03d} {data.items[0]}"

print(describe([3,4]))"""
        self.assertEqual(self.run_source(code), "{지우} 002 4\n")
        self.assertEqual(indent_blocks(code), code)
        self.assertEqual(tree(code), tree(format_source(code)))

    def test_strings_and_comments(self):
        code = '''if (true): # string is opaque
    print("""path:
if (wrong): //
    {}
end""")
    print("not a block:") // :
print("ok")
'''
        self.assertEqual(
            self.run_source(code), "path:\nif (wrong): //\n    {}\nend\nnot a block:\nok\n"
        )
        self.assertEqual(format_source(format_source(code)), format_source(code))

    def test_mixed_conversions(self):
        for source in [
            'if (true) { print("{hi}"); print({name:"hi"}) } else { pass }',
            "function f(x){if (x){return x} else{return null}}\nprint(f(5))\n",
            'function f(){ // comment\n    return {msg:"{ok}",tags:{1,2}}\n}\n',
            "function f() {}\n",
            "print([1,2].map(function(n) { return n*n }))\n",
            'match ({a: 3}) {case {a:n} {print(n)} default {print("bad")}}',
            'if (true):\n    if (false) { print("no") }\n    print("yes")\n',
        ]:
            with self.subTest(source=source):
                new = indent_blocks(source)
                self.assertNotEqual(new, source)
                self.assertEqual(tree(source), tree(new))
                self.assertEqual(indent_blocks(new), new)
                self.assertEqual(tree(format_source(new)), tree(new))

    def test_old_programs(self):
        for label, source, _ in json.loads((ROOT / "tests/legacy.json").read_text()):
            with self.subTest(label=label):
                self.assertEqual(tree(source), tree(indent_blocks(source)))

    def test_blocks_and_callback(self):
        code = """if (true) {
    for (i of 1..2):
        print(i)
}
if (true):
    print([2,3].map(function(n):
        d = {x: n}
        return d.x * 2
    ))
"""
        self.assertEqual(self.run_source(code), "1\n2\n[4, 6]\n")
        self.assertEqual(tree(code), tree(format_source(code)))

    def test_positions(self):
        code = """// comment
function 이름(값):
    if (값):
        return {value: 값}
    return null
print(이름(7))
"""
        p = Project().build("<test>", code)
        self.assertEqual(next(s["Line"] for s in p.symbols if s["Name"] == "이름"), 2)
        self.assertIn(
            4, {n.lineno for n in ast.walk(p.units[p.root].tree) if isinstance(n, ast.Return)}
        )
        for bad, line in [
            ('if (true):\nprint("no")', 2),
            ("while (true):\n    pass\n  print(1)", 3),
            ("if (true):\n    pass\n        pass", 3),
            ("function empty():\n    # no code", 1),
            ("if (true):\n\tprint(1)\n        print(2)", 3),
            ("if (true):\n    if (true):\n        print(1)\n      pass", 4),
            ('if (true):\n    print("ok")\nelse:\npass', 4),
        ]:
            with self.subTest(bad=bad):
                with self.assertRaises(Diagnostic) as ctx:
                    Project().build("<test>", bad)
                self.assertEqual(ctx.exception.data["Line"], line)
                self.assertIn("들여", str(ctx.exception))

    def test_crlf_and_tabs(self):
        code = '\ufeffif (true):\r\n\tprint("ok")\r\nelse:\r\n\tpass\r\n'
        new = format_source(code)
        self.assertEqual(new, code.replace("\t", "    "))
        self.assertEqual(self.run_source(code), "ok\n")

    def test_interactive(self):
        lines = 'function f(n):\n    if (n):\n        return "ok"\n    else:\n        return "no"\n\nf(1)\nf(0)\n:q\n'
        r = subprocess.run(
            [ROOT / "caiman", "-i"], input=lines, capture_output=True, text=True, timeout=10
        )
        self.assertEqual(r.returncode, 0)
        self.assertEqual(r.stderr, "")
        self.assertIn("cai> ok\ncai> no\n", r.stdout)
