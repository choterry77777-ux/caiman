// Checks the rules the editor uses for indentation, and the names it offers. Usage: node tests/editor_test.mjs
import { readFileSync } from "node:fs";
import { execFileSync } from "node:child_process";
const json = name => JSON.parse(readFileSync(new URL("../vscode/" + name, import.meta.url), "utf8"));
const rules = json("language-configuration.json").indentationRules;
const more = new RegExp(rules.increaseIndentPattern), less = new RegExp(rules.decreaseIndentPattern);
let bad = 0;
const check = (name, ok) => { if (!ok) { bad++; console.log("FAIL " + name); } };

const opens = `when a == 1|else|else when a > 2|each 1..3 as n|each xs as x where x > 1 -- note|repeat 3|repeat 3 as i|while true|until done()|try|rescue err|always
kind Dog(name)|kind Cat(name) from Animal(name)|test "adding"|serve 8080|GET "/a/:id"|fun add(a, b)|fun add(a, b = 1)|let f = fun (x)|fun f(a = "(") -- note
let grade = pick score|pick day|let x = pick|fun grade(n) => pick n|give pick n|let xs = [|let m = {|print(|let m = {a: [`;
const stays = `when a == 1 => print(a)|else => print(1)|let x = 1|each xs as x => print(x)|let ys = each xs as x => x * 2|repeat 3 => a += 1|let n = try f() else 0|try f() else 0
fun add(a, b) => a + b|print("when")|print("(")|print('[')|-- when a|end|x = fun_of(a)|let when_ = 1|let pickup = 3|print(a) -- [|>= 90 => "A"|add(a, b)|whenever(a)|let a = {b: 1}`;
for (const line of opens.split(/[|\n]/)) check("opens a block: " + line, more.test(line));
for (const line of stays.replaceAll("||", "").split(/[|\n]/)) check("opens nothing: " + line, !more.test(line));
for (const line of ["end", "    end", "else", "  else when a", "rescue e", "always", "]", "  })"]) check("moves back: " + line, less.test(line));
for (const line of ["ending = 1", "elsewhere()", "let end_ = 1", "print(1)"]) check("stays: " + line, !less.test(line));

// Every documented name exists in the program.
const words = json("words.json"), names = Object.keys(words.functions).filter(n => n !== "args");
for (const [module, list] of Object.entries(words.modules)) for (const name of Object.keys(list)) names.push(`${module}.${name}`);
const code = names.map(n => `print(typeof(${n}))`).join("\n");
const types = execFileSync("./caiman", ["-"], { input: code, encoding: "utf8" }).trim().split("\n");
names.forEach((n, i) => check(`${n} exists`, types[i] === "fun" || /^math\.(pi|e)$/.test(n)));
const samples = { number: "(1)", text: '"a"', list: "[1]", map: "{a: 1}" };
for (const [name, list] of Object.entries(words.methods)) for (const { on } of list) {
  let error = "";
  try { execFileSync("./caiman", ["--lang", "en", "-e", `${samples[on]}.${name}(1, 2, 3, 4)`], { stdio: ["ignore", "ignore", "pipe"], encoding: "utf8" }); } catch (e) { error = e.stderr; }
  check(`${on}.${name} exists: ${error.split("\n")[1]}`, !/has no|There is no/.test(error));
}
for (const list of [words.functions, ...Object.values(words.modules)]) for (const [name, w] of Object.entries(list)) for (const l of ["en", "ko", "ja", "zh", "ru"]) check(`${name} described in ${l}`, w[l]);
console.log(bad ? `${bad} editor checks failed` : "editor rules and names: ok");
process.exit(bad ? 1 : 0);
