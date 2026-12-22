// Runs the shared cases on the WebAssembly build. Usage: node tests/wasm_test.mjs
import { readFileSync } from "node:fs";
import { loadCaiman } from "../wasm/caiman.mjs";

const module = await WebAssembly.compile(readFileSync("build/caiman.wasm"));
let out = "", fails = 0, total = 0;
const caiman = await loadCaiman(module, s => (out += s));
const same = (name, got, want) => {
  total++;
  if (got === want) return;
  fails++;
  console.log(`FAIL ${name}\n-- expected\n${want}\n-- got\n${got}`);
};
function run(code, answers = [], request, lang) {
  out = "";
  let r = caiman.run(code, lang, request);
  while (r.state === "input" && answers.length) r = caiman.answer(answers.shift());
  return out + (r.state === "error" ? r.text + "[error]" : r.state === "input" ? "[input]" : `[exit ${r.code}]`);
}
for (const file of ["errors", "output"])
  for (const part of ("\n" + readFileSync(`tests/${file}.txt`, "utf8")).split("\n=== ").slice(1)) {
    const cut = part.indexOf("\n"), name = part.slice(0, cut), [code, wanted] = part.slice(cut + 1).split("\n---\n");
    if (/\b(file|http|system|ask)\b|too big/.test(name + "\n" + code) || name === "port" || name === "deep recursion is caught") continue;
    const want = wanted.trim().replaceAll("stdin", "main.cai").replace(/\[exit [12]\]$/, "[error]");
    same(`${file}: ${name}`, run(code).replace(/^ +$/gm, ""), want);
  }
for (const file of ["language", "library"]) {
  const code = readFileSync(`tests/${file}_test.cai`, "utf8").replace(/\ntest "(files|programs)"[^]*?\nend/g, "");
  const got = run(code);
  same(file, /, 0 failed\n\[exit 0\]$/.test(got) ? "ok" : got, "ok");
}
same("ask", run('let a = number(ask("a? "))\nfun more() => ask()\nprint(a + number(more()))', ["2", "3"]), "a? 5\n[exit 0]");
same("ask in a loop", run('repeat 3 as i\n    write("{ask("{i}? ")};")\nend', ["x", "한", ""]), "0? x;1? 한;2? ;[exit 0]");
same("ask with spread", run('print(ask(...["q "]))', ["y"]), "q y\n[exit 0]");
same("ask in a method", run('let m = {read: ask}\nprint(m.read("m ") + m.read("n "))', ["1", "2"]), "m n 12\n[exit 0]");
same("ask waits", run('ask("x")'), "x[input]");
same("ask in a callback", run("[1].map(ask)").includes("cannot run inside a callback"), true);
same("ask after an error", run('try\n    fail "a"\nrescue e\n    print(ask("? "), e.message)\nend', ["ok"]), "? ok a\n[exit 0]");
const api = 'serve 8080\n    GET "/hello/:name" => {hello: req.params.name}\n    POST "/double" => req.body.n * 2\nend\nprint("never")';
same("serve", run(api, [], { method: "GET", target: "/hello/Sky" }), 'HTTP 200\n{"hello":"Sky"}\n[exit 0]');
same("serve post", run(api, [], { method: "POST", target: "/double", body: '{"n": 21}' }), "HTTP 200\n42\n[exit 0]");
same("serve 404", run(api, [], { method: "GET", target: "/x" }), 'HTTP 404\n{"error":"not found"}\n[exit 0]');
same("no files", run('file.read("/etc/passwd")').includes("`file.read` is not available in the browser"), true);
same("korean", run("print(x)", [], undefined, "ko").includes("`x`라는 이름이 없어요."), true);
same("check", JSON.stringify(caiman.check("print(1)\r\nprint(😀 + totl)", "en")), JSON.stringify({ start: 15, end: 17, message: "`😀` is not defined. Create it with `let 😀 = ...`." }));
same("check ok", caiman.check("print(1)"), null);
same("format", caiman.format("when true\nprint(1)\nend"), "when true\n    print(1)\nend\n");
same("deep recursion", run("fun f(n) => f(n + 1)\nf(0)").includes("Too many nested calls"), true);
same("deep nesting", run("print" + "(".repeat(5000) + "1" + ")".repeat(5000)).includes("nested too deeply"), true);
same("deep callbacks", run("fun f(n) => [n].map(x => f(x + 1))\nf(0)").includes("Too many nested calls"), true);
same("deep lists", run("let a = []\nrepeat 5000 => a = [a]\nprint(count(\"{a}\") > 10, a == [a])").includes("[exit 0]"), true);
same("memory", run('let a = []\nwhile true => a.add("{count(a)} abcdefghij")').includes("out of memory"), true);
same("after running out of memory", run("print(1)"), "1\n[exit 0]");
const start = performance.now();
run("fun fib(n) => n < 2 ? n : fib(n - 1) + fib(n - 2)\nprint(fib(27))");
console.log(`fib(27) in WebAssembly: ${(performance.now() - start).toFixed(0)} ms`);
console.log(`WebAssembly: ${total - fails} of ${total} match`);
process.exit(fails ? 1 : 0);
