// The single-file editor. The build puts code.js above this and fills in WORDS, SAMPLES, WORKER and WASM.
const $ = id => document.getElementById(id);
const code = $("code"), out = $("output"), files = $("files"), state = $("state"), language = $("language");
const memory = {
  read(name) { try { return JSON.parse(localStorage.getItem("caiman." + name)); } catch { return null; } },
  write(name, value) { try { localStorage.setItem("caiman." + name, JSON.stringify(value)); } catch {} },
};
const NEW = "";
let lang = memory.read("language") ?? (navigator.languages ?? [navigator.language]).map(l => l.slice(0, 2)).find(l => l in WORDS);
if (!(lang in WORDS)) lang = "en";
// Text the user changed, by file name. Everything else comes from the examples.
const edited = memory.read("edited") ?? {};
let file = memory.read("file") ?? Object.keys(SAMPLES.en)[0], worker = null, status = "";

const t = key => WORDS[lang][key];
const original = name => SAMPLES[lang][name] ?? "";
function show(key) { status = key; state.textContent = key ? t(key) : ""; }
function write(text, bad) {
  const end = out.scrollHeight - out.scrollTop - out.clientHeight < 40;
  if (bad) { const span = document.createElement("span"); span.className = "bad"; span.textContent = text; out.append(span); }
  else out.append(text);
  if (end || bad) out.scrollTop = out.scrollHeight;
}
function translate() {
  document.documentElement.lang = language.value = lang;
  for (const e of document.querySelectorAll("[data-text]")) e.textContent = t(e.dataset.text);
  for (const e of document.querySelectorAll("[data-label]")) e.setAttribute("aria-label", t(e.dataset.label));
  $("answer").placeholder = t("input");
  $("docs").href = "https://caiman.cholab.kr/" + (lang === "en" ? "" : lang + "/") + "docs/";
  $("run").textContent = t(worker ? "stop" : "run");
  const names = new Set([...Object.keys(SAMPLES[lang]), ...Object.keys(edited).filter(n => n !== NEW)]);
  files.replaceChildren(new Option(t("new"), NEW), ...[...names].map(n => new Option(n, n)));
  files.value = file;
  show(status);
}
function requests(force) {
  const list = routes(code.value), row = $("request");
  if (list.length && (row.hidden || force)) { $("method").value = list[0].method; $("target").value = list[0].path; $("body").value = '{"n": 21}'; }
  row.hidden = !list.length;
  $("body").hidden = !["POST", "PUT", "PATCH", "DELETE"].includes($("method").value);
}
function select(name) {
  stop();
  file = name;
  files.value = name;
  code.value = edited[name] ?? original(name);
  code.scrollTop = code.scrollLeft = 0;
  out.textContent = "";
  show("");
  memory.write("file", file);
  sync();
  requests(true);
}
function edit() {
  if (code.value === original(file)) delete edited[file]; else edited[file] = code.value;
  memory.write("edited", edited);
  sync();
  requests();
}

function finish(key) {
  worker?.terminate();
  worker = null;
  code.readOnly = false;
  $("entry").hidden = true;
  $("run").textContent = t("run");
  show(key);
}
function stop() { if (worker) finish("stopped"); }
function run() {
  if (worker) return stop();
  out.textContent = "";
  if (!code.value.trim()) return code.focus();
  if (!globalThis.WebAssembly) return write(t("unsupported"), true);
  const url = URL.createObjectURL(new Blob([WORKER], { type: "text/javascript" }));
  const mine = worker = new Worker(url), pair = new MessageChannel();
  const fail = text => { write((out.textContent && !out.textContent.endsWith("\n") ? "\n" : "") + text, true); finish("error"); };
  worker.onerror = () => { if (worker === mine) fail(t("unsupported")); };
  pair.port1.onmessage = ({ data: m }) => {
    if (worker !== mine) return;
    if (m.kind === "ready") URL.revokeObjectURL(url);
    else if (m.kind === "write") write(m.text);
    else if (m.kind === "input") { $("entry").hidden = false; $("answer").focus(); show("input"); }
    else if (m.kind === "error" || m.kind === "initError") fail(m.text);
    else if (m.kind === "limit") fail(t("tooLarge"));
    else if (m.text === "0") finish("success");
    else fail(t("exitCode") + " " + m.text);
  };
  port = pair.port1;
  code.readOnly = true;
  $("run").textContent = t("stop");
  show("running");
  const wasm = Uint8Array.from(atob(WASM), c => c.charCodeAt(0)).buffer;
  const request = { method: $("method").value, target: $("target").value || "/", body: $("body").hidden ? "" : $("body").value };
  worker.postMessage({ wasm, code: code.value, language: lang, request, limit: 1e6 }, [pair.port2, wasm]);
}
let port;

const { sync } = typing({ code, ink: $("ink"), lines: $("lines"), onedit: edit, onrun: run });
files.onchange = () => select(files.value);
language.onchange = () => {
  lang = language.value;
  memory.write("language", lang);
  translate();
  if (!(file in edited) && !worker) select(file); // an unchanged example appears in the new language
};
$("run").onclick = run;
$("method").onchange = () => {
  const same = routes(code.value).find(r => r.method === $("method").value);
  if (same) $("target").value = same.path;
  requests();
};
$("entry").onsubmit = event => {
  event.preventDefault();
  if (!worker || $("entry").hidden) return;
  const line = $("answer").value;
  $("answer").value = "";
  $("entry").hidden = true;
  write(line + "\n");
  show("running");
  port.postMessage(line);
};
$("open").onclick = () => $("upload").click();
$("upload").onchange = async () => {
  const chosen = $("upload").files[0];
  $("upload").value = "";
  if (!chosen) return;
  try {
    const text = new TextDecoder("utf-8", { fatal: true }).decode(await chosen.arrayBuffer()).replace(/\r\n?/g, "\n");
    if (text.includes("\0")) throw 0;
    edited[chosen.name] = text;
    memory.write("edited", edited);
    file = chosen.name;
    translate();
    select(file);
  } catch { stop(); out.textContent = ""; write(t("invalidFile"), true); }
};
$("save").onclick = () => {
  const link = document.createElement("a");
  link.download = file || "main.cai";
  link.href = URL.createObjectURL(new Blob([code.value], { type: "text/plain;charset=utf-8" }));
  link.click();
  setTimeout(() => URL.revokeObjectURL(link.href), 2000);
};
if (file !== NEW && !(file in SAMPLES[lang]) && !(file in edited)) file = Object.keys(SAMPLES.en)[0];
translate();
select(file);
