import contextlib
import io
import json
from pathlib import Path
import sys
import tempfile
import types
import unittest

from caiman_lang.compiler import Project
from caiman_lang.formatter import format_source
from caiman_lang.lex import Diagnostic
from caiman_lang.runtime import Runtime

ROOT = Path(__file__).resolve().parents[1]
EXAMPLES = ROOT / "examples"


class Language(unittest.TestCase):
    def execute(self, code, expect=None, stdin="", args=None):
        project = (
            Project().build(str(code)) if isinstance(code, Path) else Project().build("<test>", code)
        )
        rt = Runtime(project, args or [])
        old = sys.stdin, sys.argv, sys.path[:], sys.meta_path[:]
        module = types.ModuleType("_test_caiman_program")
        buf = io.StringIO()
        try:
            sys.stdin = io.StringIO(stdin)
            with contextlib.redirect_stdout(buf):
                rt.run(module)
        finally:
            sys.stdin, sys.argv, sys.path, sys.meta_path = old
            sys.modules.pop(module.__name__, None)
            for mod in rt.modules.values():
                sys.modules.pop(mod.__name__, None)
        if expect is not None:
            self.assertEqual(buf.getvalue(), expect)
        return buf.getvalue()

    def test_original_output(self):
        cases = json.loads((ROOT / "tests/legacy.json").read_text())
        self.assertEqual(len(cases), 31)
        for label, source, expected in cases:
            with self.subTest(case=label):
                self.execute(source, expected, "보라\n")

    def test_original_modules(self):
        self.execute(
            EXAMPLES / "report.cai",
            '{"orders":3,"paid":2,"total":8000}\n',
            args=[str(EXAMPLES / "orders.json")],
        )
        self.execute(EXAMPLES / "report.cai", '{"orders":0,"paid":0,"total":0}\n', stdin="[]")

    def test_class_and_inheritance(self):
        self.execute(EXAMPLES / "cart.cai", "결제 금액 5,400원\n")
        self.execute(
            """
class A {
    function init(n) { this.n = n }
    @property
    function twice() { return this.n * 2 }
    @staticmethod
    function plus(a,b) { return a+b }
    @classmethod
    function make(num) { return cls(num) }
    function __len__() { return this.n }
    function __add__(other) { return A(this.n+other.n) }
}
a = A.make(4)
b = A(5)
print(a.twice, A.plus(4,5), len(a+b), isinstance(a,A))
""",
            "8 9 9 true\n",
        )

    def test_typed_class_and_data(self):
        self.execute(
            """
from dataclasses import dataclass, asdict
@dataclass
class Order {
    name: str
    qty: int = 1
    function amount(price: int): int { return this.qty * price }
}
u=Order("tea",qty=2)
print(u.amount(500), asdict(u).name)
""",
            "1000 tea\n",
        )

    @unittest.skipUnless(sys.version_info >= (3, 12), "3.12+ generic syntax")
    def test_typeparams(self):
        self.execute(
            "type Pair[T] = tuple[T,T]\nclass Box[T] {function init(x: T){this.x=x}}\nprint(Box[int](1).x)",
            "1\n",
        )

    def test_scopes(self):
        self.execute(
            """
x = 5
function copyValue() { x += 3; return x }
function increment() { global x; x++ }
function closure(i){
    function f(){ nonlocal i; i++; return i }
    return f
}
print(copyValue(), x)
increment()
f=closure(5)
print(x, f(), f())
""",
            "8 5\n6 6 7\n",
        )

    def test_parameters(self):
        self.execute(
            """
function calc(a,/,b=5,*more, scale=2,**opts) {
    return (a+b+sum(more)+opts.extra) * scale
}
print(calc(1,2, *[3,4],scale=3,**{extra: 5}))
print(calc(2,extra=1))
""",
            "45\n16\n",
        )

    def test_callback(self):
        self.execute(
            """
function apply(x, f) { return f(x) }
f = function(a){ n=a*2; return n+1 }
g = lambda(x): x**2
print(apply(3,f),g(4),[1,2].map(function(n){return n+1}))
""",
            "7 16 [2, 3]\n",
        )
        self.assertIn("호출 invoice", self.execute(EXAMPLES / "functions.cai"))

    def test_comprehensions(self):
        self.execute(
            """
square = {i:i*i for i of 1..3}
k = [s + string(j) for s of ["a","b"] for j of 1..3 if j%2!=0]
print(k,square[3],sum(x for x of 1..3))
print({2,3} & {1,2}, {n%2 for n of 1..3})
print([n*2 for (n of 1..3)])
""",
            '["a1", "a3", "b1", "b3"] 9 6\n{2} {0, 1}\n[2, 4, 6]\n',
        )

    def test_generator_and_ranges(self):
        self.execute(
            """
function numbers() {yield 1;yield from 2..5}
seq=numbers()
print(next(seq), list(seq),list(range(3)),list(3..0))
""",
            "1 [2, 3, 4, 5] [0, 1, 2] [3, 2, 1, 0]\n",
        )

    def test_async(self):
        self.execute(EXAMPLES / "async.cai", '["상품 완료", "배송 완료"]\n1\n2\n3\n')
        self.execute(
            """
import asyncio
from contextlib import asynccontextmanager
@asynccontextmanager
async function session() {yield 7}
async function produce() {yield 1;yield 2}
async function task() {
    async with (session() as n) {
        return [x*n async for x of produce()]
    }
}
print(await task())
""",
            "[7, 14]\n",
        )

    def test_threads(self):
        self.execute(EXAMPLES / "threads.cai", "[1, 4, 9, 16, 25, 36] 91\n")

    def test_values(self):
        self.execute(
            """
x=0xFF & 0b111
y=2 ** 100
a,b,*rest=[1,2,3,4]
data=(a,b,*rest)
print(x, y+1, 4<<2, floorDiv(7,2), -7%3)
print(data, data[::-1], type(3j),abs(3+4j))
print("가나다"[1:], "가나다"[-2], b"ABC".decode())
""",
            "7 1267650600228229401496703205377 16 3 -1\n(1, 2, 3, 4) (4, 3, 2, 1) complex 5\n나다 나 ABC\n",
        )

    def test_operators(self):
        self.execute(
            """
a=5; print(1<a<=8, false!=0, 2 in [1,2], 4 not in [1,2])
a**=2
b = null
b ??= 3
print(a,b, a>2 ? 42 : missing, 0 ?? missing)
print((count:=2)*count)
print([1,2,3][::-1], (1..3).toArray())
d={}
print(d.items??[],d.get("cost",0))
""",
            "true true true true\n25 3 42 0\n4\n[3, 2, 1] [1, 2, 3]\n[] 0\n",
        )

    def test_strings(self):
        self.execute(
            r'''
item={price:2500}
n=2
print(f"{{합계}} {item.price*n:,}원")
print(f"{n:0{4}d}",f"{n=}",f"{item.empty ?? '대체'}")
print(r"c:\tmp", 'A\u0042')
print("""첫 줄
두 줄""")
''',
            "{합계} 5,000원\n0002 n=2 대체\nc:\\tmp AB\n첫 줄\n두 줄\n",
        )
        self.execute('print("a",1,sep="-",end="!")', "a-1!")

    def test_patterns(self):
        self.execute(EXAMPLES / "match.cai", "2개 주문\n이동 (4, 8)\n종료\n")
        self.execute(
            """
class Event { function init(msg){this.msg=msg} }
match (Event("ready")) { case Event(msg=m) {print(m)} }
match ([1,2,3]) { case [a,*mid,b] { print(a,mid,b) } }
""",
            "ready\n1 [2] 3\n",
        )

    def test_try_finally_and_conditions(self):
        self.execute(
            """
try {throw ValueError("bad")} catch (ValueError as e) {print(str(e))} finally {print("done")}
try {assert 1==1} catch(err){print("fail")} else {print("OK")}
for (i=0;i<3;i++){
    try {continue} finally {print(i)}
} else {print("finished")}
""",
            "bad\ndone\nOK\n0\n1\n2\nfinished\n",
        )

    def test_modules(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            (folder / "maths.cai").write_text("constant=2\nfunction double(n){return n*constant}")
            (folder / "helper.py").write_text("def triple(n): return n*3\n")
            main = folder / "main.cai"
            main.write_text(
                'import "maths.cai" as m\nfrom "maths.cai" import double as twice\nfrom helper import triple\nprint(m.constant, twice(4),triple(5))'
            )
            self.execute(main, "2 8 15\n")
            sys.modules.pop("helper", None)
            (folder / "maths.cai").write_text('import "main.cai"')
            with self.assertRaisesRegex(Diagnostic, "순환"):
                Project().build(str(main))

    def test_sqlite(self):
        self.execute(EXAMPLES / "sqlite.cai", "볼펜 800원\n노트 2,500원\n")

    def test_builtin_tkinter_bridge(self):
        try:
            import tkinter  # noqa: F401 - verify native Tk is available
        except ImportError:
            self.skipTest("Tk not installed")
        self.execute('import tkinter as tk; t=tk.Tcl(); print(t.eval("expr {9+6}"))', "15\n")

    def test_diagnostic(self):
        for bad in [
            'print "hello"',
            "score -> 5",
            "if (x = 1) {}",
            "function bad(x,x){}",
            "x = {a:1,a:2}",
            "break",
            "return 42",
            'GET "/" {return 0}',
            "function f(n){return n}; f()",
            "if x {print(1)}",
            "(2+3)=1",
            '"미완성',
            "print(“잘못”)",
            "class X {",
        ]:
            with self.subTest(bad=bad), self.assertRaises(Diagnostic):
                Project().build("<test>", bad)

    def test_lexer_format_roundtrip(self):
        for file in EXAMPLES.rglob("*.cai"):
            with self.subTest(file=file.name):
                text = file.read_text()
                formatted = format_source(text)
                self.assertEqual(format_source(formatted), formatted)
                Project().build(str(file), formatted)
        s = 'x=1//설명\nprint("글자   그대로",x+2)\n'
        self.assertEqual(format_source(s), 'x = 1  //설명\nprint("글자   그대로", x + 2)\n')

    @unittest.skipUnless(sys.version_info >= (3, 14), "3.14+ t strings")
    def test_templates(self):
        self.execute(
            """
item={n:7}
tally=t"수량 {item.n:03d}"
field=tally.interpolations[0]
print(field.value, field.expression,field.format_spec)
print(tally.strings)
""",
            '7 item.n 03d\n("수량 ", "")\n',
        )

    def test_docstrings_and_annotations(self):
        self.execute(
            """
"모듈 설명"
from __future__ import annotations
function start() { "시작"; return 5 }
function later(x: FutureName) {return x}
print(__doc__, start.__doc__, later.__annotations__.x)
print("앞 " f"{start()}" ' 끝')
""",
            "모듈 설명 시작 FutureName\n앞 5 끝\n",
        )

    def test_format_context(self):
        for code in [
            "function add(qty = 1) { return qty }\nprint(add(qty=2))\n",
            'd = {a: 1, b: 2}\nprint(d.a ? "yes" : "no")\n',
            "print([\n    1,\n    2\n])\n",
            'try { throw ValueError("bad") } catch* (ValueError as e) { print(e) }\n',
            "for (i = 0; i < 5; i++) { print(i) }\n",
        ]:
            with self.subTest(code=code):
                self.assertEqual(format_source(code), code)

    def test_contextmanager_and_exceptiongroup(self):
        self.execute(
            """
from contextlib import contextmanager
@contextmanager
function log() {
    try { yield 1 } finally { print("closed") }
}
try {
    with (log() as x) {
        print(x)
        throw ExceptionGroup("test", [ValueError("v"), TypeError("t")])
    }
} catch* (ValueError as group) {
    print(str(group.exceptions[0]))
} catch* (TypeError as group) {
    print(str(group.exceptions[0]))
}
""",
            "1\nclosed\nv\nt\n",
        )

    def test_data_protocol(self):
        self.execute(
            """
class Count {
    function init(){this._n=0}
    @property
    function n(){return this._n}
    @n.setter
    function n(value){this._n=value}
    function __iter__(){yield from range(this.n)}
}
c=Count()
c.n=4
print(c.n, list(c))
a=[1,2,3]
a[1:]=[9,8,7]
del a[0]
print(a)
""",
            "4 [0, 1, 2, 3]\n[9, 8, 7]\n",
        )
