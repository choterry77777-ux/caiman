// Opens the single-file editor from disk and uses it in every language.
// Usage: node tests/html_test.mjs dist/caiman-3.0.0.html [folder for screenshots]
import { resolve } from "node:path";
import { check, finish, sleep, tab } from "./chrome.mjs";
const page = "file://" + resolve(process.argv[2]), shots = process.argv[3];
const STATE = "document.getElementById('run').textContent", OUT = "document.getElementById('output').textContent";
const RUN = { en: "Run", ko: "실행", ja: "実行", zh: "运行", ru: "Запустить" };
const HELLO = { en: "Hello, Ada!", ko: "안녕, 지우!", ja: "こんにちは, さくら!", zh: "你好, 小明!", ru: "Привет, Аня!" };
const UNKNOWN = { en: "is not defined", ko: "이름이 없어요", ja: "定義されていません", zh: "尚未定义", ru: "не" };
const setCode = code => `const c = document.getElementById('code'); c.value = ${JSON.stringify(code)}; c.dispatchEvent(new Event('input'));`;
const start = "document.getElementById('run').click();";

async function language(lang) {
  const t = await tab(page, shots, 1100, 700), n = s => `[${lang}] ${s}`;
  const run = async () => { await t.run(start); await t.until("the end", `${STATE} === ${JSON.stringify(RUN[lang])} || !document.getElementById('entry').hidden`); return t.run("return " + OUT); };
  await t.open("");
  await t.run(`const l = document.getElementById('language'); l.value = '${lang}'; l.onchange();`);
  check(n("labels"), await t.run("return " + STATE) === RUN[lang] && await t.run("return document.documentElement.lang") === lang);
  check(n("hello"), (await run()).startsWith(HELLO[lang]), await t.run("return " + OUT));
  await t.shot("html-" + lang);
  for (const name of await t.run("return [...document.getElementById('files').options].map(o => o.value).filter(Boolean)")) {
    await t.run(`const f = document.getElementById('files'); f.value = '${name}'; f.onchange();`);
    let text = await run();
    if (name === "greet.cai") {
      await t.run("document.getElementById('answer').value = 'Zoe'; document.getElementById('entry').requestSubmit();");
      await t.until("greet", `${STATE} === ${JSON.stringify(RUN[lang])}`);
      text = await t.run("return " + OUT);
      check(n("ask"), text.split("Zoe").length === 3, text);
    }
    check(n(name), text.length > 3 && !await t.run("return !!document.querySelector('#output .bad')"), text);
  }
  await t.run(setCode("print(totl)"));
  const error = await run();
  check(n("error"), error.includes("main.cai:1:7") && error.includes(UNKNOWN[lang]), error);
  await t.run(setCode("let a = 1\nwhile true => a = 2") + start); await sleep(300);
  await t.run(start);
  check(n("stop"), await t.run("return " + STATE) === RUN[lang]);
  await t.size(390, 780); await t.shot("html-phone-" + lang);
  check(n("fits a phone"), await t.run("return document.documentElement.scrollWidth <= innerWidth && document.getElementById('run').getBoundingClientRect().right <= innerWidth"), await t.run("return document.documentElement.scrollWidth"));
  check(n("no errors in the console"), !t.problems.length, t.problems);
}

async function editor() {
  const t = await tab(page, shots, 1100, 700), ends = STATE + " === 'Run'";
  await t.open("");
  await t.run("const l = document.getElementById('language'); l.value = 'en'; l.onchange(); const f = document.getElementById('files'); f.value = ''; f.onchange(); document.getElementById('code').focus();");
  const enter = (m = 0) => t.key("Enter", "Enter", 13, m);
  await t.type("each 1..3 as n"); await enter(); await t.type("print(n)"); await enter(); await t.type("end");
  check("indentation while typing", await t.run("return document.getElementById('code').value") === "each 1..3 as n\n    print(n)\nend", await t.run("return document.getElementById('code').value"));
  await enter(2); await t.until("Ctrl+Enter", ends + " && " + OUT + ".length > 5");
  check("Ctrl+Enter", await t.run("return " + OUT) === "1\n2\n3\n");
  await t.run(setCode("while true => print(\"0123456789\".repeat(100))") + start); await t.until("output limit", ends);
  check("output limit", (await t.run("return " + OUT)).endsWith("more than 1 MB."));
  await t.run(setCode("repeat 20000 as i => print(i)") + start); await t.until("many lines", ends);
  check("many lines", (await t.run("return " + OUT)).split("\n").length === 20001);
  await t.run("const f = document.getElementById('files'); f.value = 'api.cai'; f.onchange(); const m = document.getElementById('method'); m.value = 'POST'; m.onchange();" + start); await t.until("POST", ends);
  check("simulated request", await t.run("return " + OUT) === "HTTP 200\n{\"result\":42}\n", await t.run("return " + OUT));
  await t.shot("html-api");
  await t.run("const d = new DataTransfer(); d.items.add(new File(['print(\"opened\")\\r\\n'], 'mine.cai')); const u = document.getElementById('upload'); u.files = d.files; await u.onchange();" + start); await t.until("open", ends);
  check("open a file", await t.run("return [document.getElementById('files').value, " + OUT + "].join()") === "mine.cai,opened\n", await t.run("return " + OUT));
  await t.run("const d = new DataTransfer(); d.items.add(new File([new Uint8Array([255, 254, 0])], 'bad.cai')); const u = document.getElementById('upload'); u.files = d.files; await u.onchange();");
  check("not a text file", (await t.run("return " + OUT)).includes("not a UTF-8"));
  check("no errors in the console", !t.problems.length, t.problems);
}
// Changes and the language are still there after opening the file again. Alone, because Chrome sometimes
// shows an empty storage to a page that opens while many others are busy.
async function kept() {
  const t = await tab(page, shots, 1100, 700);
  await t.open("");
  for (const lang of Object.keys(RUN)) {
    await t.run(`const l = document.getElementById('language'); l.value = '${lang}'; l.onchange();` + setCode(`print("${lang}")`)); await sleep(300); await t.open("");
    const got = await t.run("return [document.getElementById('code').value, document.documentElement.lang]");
    check("kept in " + lang, got[0] === `print("${lang}")` && got[1] === lang, got);
  }
}
try { await Promise.all([...Object.keys(RUN).map(language), editor()]); await kept(); }
catch (error) { check(error.stack, false); }
await finish();
