"use strict";
const vscode = require("vscode");
const fs = require("fs");
const path = require("path");
const words = require("./words.json");
const { loadCaiman } = require("./caiman.js");

const t = vscode.l10n.t;
const language = /^ko/i.test(vscode.env.language) ? "ko" : /^ja/i.test(vscode.env.language) ? "ja" : /^zh/i.test(vscode.env.language) ? "zh" : /^ru/i.test(vscode.env.language) ? "ru" : "en";
const settings = uri => vscode.workspace.getConfiguration("caiman", uri);

const keywords = "let const fun give when else pick each where repeat while until stop skip kind from my base try rescue always fail check test use serve in is div by true false null end".split(" ");

let interpreter, home;
/* Checking and formatting use the WebAssembly build, so they need no program on the computer. */
const checker = () => (interpreter ??= fs.promises.readFile(path.join(home, "caiman.wasm")).then(bytes => loadCaiman(bytes)).catch(error => { interpreter = undefined; throw error; }));
async function useChecker(work) {
  try { return work(await checker()); }
  catch (error) { interpreter = undefined; throw error; }
}

/* The configured program, then the one in the extension, then `caiman` on the PATH. */
async function program(uri) {
  const chosen = settings(uri).get("path", "").trim();
  if (chosen) return chosen;
  const name = process.platform === "darwin" ? "caiman-macos" : process.platform === "linux" ? `caiman-linux-${process.arch}` : "";
  const bundled = path.join(home, "bin", name);
  if (name && fs.existsSync(bundled)) {
    await fs.promises.access(bundled, fs.constants.X_OK).catch(() => fs.promises.chmod(bundled, 0o755));
    return bundled;
  }
  return "caiman";
}

let running;
async function start(uri, args, title) {
  if (!vscode.workspace.isTrusted) return vscode.window.showWarningMessage(t("Trust this workspace to run its programs."));
  if (process.platform === "win32" && !settings(uri).get("path", "").trim())
    return vscode.window.showErrorMessage(t("Caiman runs on macOS and Linux. On Windows, open the folder in WSL."));
  running?.terminate();
  const folder = vscode.workspace.getWorkspaceFolder(uri) ?? vscode.TaskScope.Workspace;
  const task = new vscode.Task({ type: "caiman", title }, folder, title, "Caiman",
    new vscode.ProcessExecution(await program(uri), args, { cwd: path.dirname(uri.fsPath), env: { CAIMAN_LANG: language } }), []);
  task.presentationOptions = { reveal: vscode.TaskRevealKind.Always, focus: true, panel: vscode.TaskPanelKind.Shared, clear: true, showReuseMessage: false };
  try {
    running = await vscode.tasks.executeTask(task);
    await vscode.commands.executeCommand("setContext", "caiman.running", true);
  } catch (error) { vscode.window.showErrorMessage(t("Could not start Caiman: {0}", String(error.message ?? error))); }
}
async function savedFile(uri) {
  const document = uri instanceof vscode.Uri ? await vscode.workspace.openTextDocument(uri) : vscode.window.activeTextEditor?.document;
  if (document?.languageId !== "caiman") { vscode.window.showInformationMessage(t("Open a .cai file first.")); return null; }
  if ((document.isDirty || document.isUntitled) && !(await document.save())) return null;
  const file = document.isUntitled ? vscode.window.activeTextEditor.document.uri : document.uri;
  return file.scheme === "file" ? file : null;
}
async function run(uri) { const file = await savedFile(uri); if (file) await start(file, [file.fsPath], path.basename(file.fsPath)); }
async function test(uri) { const file = await savedFile(uri); if (file) await start(file, ["test", file.fsPath], t("Test {0}", path.basename(file.fsPath))); }
let lastArguments = "";
async function runWithArguments(uri) {
  const file = await savedFile(uri);
  if (!file) return;
  const typed = await vscode.window.showInputBox({ title: t("Program arguments"), value: lastArguments, placeHolder: 'input.csv --limit 10 "two words"' });
  if (typed === undefined) return;
  lastArguments = typed;
  const list = [...typed.matchAll(/"((?:\\.|[^"\\])*)"|'([^']*)'|(\S+)/g)].map(m => m[1]?.replace(/\\(.)/g, "$1") ?? m[2] ?? m[3]);
  await start(file, [file.fsPath, ...list], path.basename(file.fsPath));
}

function watchProblems(context) {
  const problems = vscode.languages.createDiagnosticCollection("caiman"), timers = new Map();
  const check = async document => {
    if (document.languageId !== "caiman") return;
    if (!settings(document.uri).get("diagnostics", true)) return problems.delete(document.uri);
    const version = document.version, code = document.getText();
    if (code.length > 2_000_000) return;
    let found;
    try { found = await useChecker(caiman => caiman.check(code, language)); } catch (error) { console.error("Caiman check", error); return; }
    if (document.isClosed || document.version !== version) return;
    if (!found) return problems.set(document.uri, []);
    // Positions are counted with \n line ends; the document may use \r\n.
    const before = code.replace(/\r\n?/g, "\n").slice(0, found.start).split("\n"), from = new vscode.Position(before.length - 1, before.at(-1).length);
    const problem = new vscode.Diagnostic(new vscode.Range(from, from.translate(0, found.end - found.start)), found.message, vscode.DiagnosticSeverity.Error);
    problem.source = "Caiman";
    problems.set(document.uri, [problem]);
  };
  const later = document => {
    const key = document.uri.toString();
    clearTimeout(timers.get(key));
    timers.set(key, setTimeout(() => { timers.delete(key); check(document); }, 200));
  };
  const all = () => vscode.workspace.textDocuments.forEach(check);
  context.subscriptions.push(problems,
    vscode.workspace.onDidOpenTextDocument(check), vscode.workspace.onDidChangeTextDocument(e => later(e.document)),
    vscode.workspace.onDidCloseTextDocument(document => { clearTimeout(timers.get(document.uri.toString())); problems.delete(document.uri); }),
    vscode.workspace.onDidChangeConfiguration(e => e.affectsConfiguration("caiman.diagnostics") && all()));
  all();
}

const formatter = {
  async provideDocumentFormattingEdits(document) {
    const text = document.getText(), result = await useChecker(caiman => caiman.format(text));
    if (result === null || result === text.replace(/\r\n/g, "\n")) return [];
    return [vscode.TextEdit.replace(new vscode.Range(document.positionAt(0), document.positionAt(text.length)), result)];
  },
};

/* Names created in the file: functions, kinds and variables. Comments and texts are skipped. */
const NAME = "[\\p{L}_][\\p{L}\\p{M}\\p{N}_]*";
const DECLARATION = new RegExp(`^(\\s*)(fun|kind|let|const)\\s+(${NAME})(\\([^)\\n]*\\))?`, "u");
const TEST = /^(\s*)test\s+"((?:\\.|[^"\\])*)"/;
function declarations(document) {
  const found = [];
  let inside = false;
  for (let i = 0; i < document.lineCount; i++) {
    const line = document.lineAt(i).text, quotes = (line.match(/"""/g) ?? []).length;
    if (!inside) {
      const m = DECLARATION.exec(line), named = m ? null : TEST.exec(line);
      if (m) {
        const at = m[0].indexOf(m[3], m[1].length + m[2].length);
        found.push({ depth: m[1].length, word: m[2], name: m[3], detail: m[4] ?? "", line: i, range: new vscode.Range(i, at, i, at + m[3].length) });
      } else if (named) found.push({ depth: named[1].length, word: "test", name: named[2], detail: "", line: i, range: document.lineAt(i).range });
    }
    if (quotes % 2) inside = !inside;
  }
  return found;
}
const KINDS = { fun: vscode.SymbolKind.Function, kind: vscode.SymbolKind.Class, let: vscode.SymbolKind.Variable, const: vscode.SymbolKind.Constant, test: vscode.SymbolKind.Event };
const symbols = {
  provideDocumentSymbols(document) {
    const top = [], open = [];
    for (const d of declarations(document)) {
      let last = d.line;
      if ((d.word === "fun" || d.word === "kind" || d.word === "test") && !document.lineAt(d.line).text.includes("=>"))
        for (let i = d.line + 1; i < document.lineCount; i++) {
          const text = document.lineAt(i).text;
          if (text.trim() && text.length - text.trimStart().length <= d.depth) { last = i; break; }
          last = i;
        }
      const symbol = new vscode.DocumentSymbol(d.name || " ", d.detail, KINDS[d.word], new vscode.Range(new vscode.Position(d.line, 0), document.lineAt(last).range.end), d.range);
      while (open.length && open.at(-1).last < d.line) open.pop();
      const parent = open.at(-1);
      if (parent && (d.word === "fun" || parent.word === "kind")) parent.symbol.children.push(symbol);
      else if (!parent) top.push(symbol);
      if (last > d.line) open.push({ symbol, last, word: d.word });
    }
    return top;
  },
};
const definition = {
  provideDefinition(document, position) {
    const range = document.getWordRangeAtPosition(position);
    if (!range) return;
    const name = document.getText(range), same = declarations(document).filter(d => d.name === name && d.word !== "test");
    const target = same.filter(d => d.line <= position.line).at(-1) ?? same[0];
    return target && new vscode.Location(document.uri, target.range);
  },
};

function item(label, kind, detail, note, call) {
  const c = new vscode.CompletionItem(label, kind);
  c.detail = detail;
  if (note) c.documentation = new vscode.MarkdownString(note);
  if (call) c.insertText = new vscode.SnippetString(`${label}(${/^[\w.]+\(\)/.test(detail) ? "" : "$0"})`);
  return c;
}
const Kind = vscode.CompletionItemKind;
const known = (list, name) => Object.hasOwn(list, name) ? list[name] : undefined;
const completion = {
  provideCompletionItems(document, position) {
    const before = document.lineAt(position.line).text.slice(0, position.character);
    if (before.replace(/"(?:\\.|[^"\\])*"|'[^']*'/g, "").includes("--")) return;
    const dot = new RegExp(`(${NAME})?\\??\\.(${NAME})?$`, "u").exec(before);
    if (dot && !/\d\.$/.test(before)) {
      const module = dot[1] && known(words.modules, dot[1]);
      if (module) return Object.entries(module).map(([name, w]) => item(name, w.sig.includes("(") ? Kind.Function : Kind.Constant, w.sig, w[language], w.sig.includes("(")));
      const own = declarations(document).filter(d => d.depth > 0 && d.word !== "test");
      return [
        ...Object.entries(words.methods).map(([name, list]) => item(name, Kind.Method, list[0].sig, list.map(w => `\`${w.on}\` ${w[language]}`).join("  \n"), true)),
        ...own.map(d => item(d.name, d.word === "fun" ? Kind.Method : Kind.Field, d.name + d.detail)),
      ];
    }
    const names = new Map(declarations(document).filter(d => d.word !== "test").map(d => [d.name, d]));
    return [
      ...keywords.map(k => item(k, Kind.Keyword, "")),
      ...Object.entries(words.functions).map(([name, w]) => item(name, Kind.Function, w.sig, w[language], w.sig.includes("("))),
      ...Object.keys(words.modules).map(name => item(name, Kind.Module, Object.keys(words.modules[name]).join(", "))),
      ...[...names.values()].map(d => item(d.name, d.word === "kind" ? Kind.Class : d.word === "fun" ? Kind.Function : Kind.Variable, `${d.word} ${d.name}${d.detail}`)),
    ];
  },
};
const hover = {
  provideHover(document, position) {
    const range = document.getWordRangeAtPosition(position);
    if (!range) return;
    const name = document.getText(range), before = document.lineAt(position.line).text.slice(0, range.start.character);
    const owner = new RegExp(`(${NAME})\\.$`, "u").exec(before)?.[1], module = owner && known(words.modules, owner);
    const declared = declarations(document).filter(d => d.name === name && d.word !== "test");
    const found = module ? [known(module, name)] : /\.$/.test(before) ? known(words.methods, name)
      : declared.length ? declared.slice(0, 1).map(d => ({ sig: `${d.word} ${d.name}${d.detail}` })) : [known(words.functions, name)];
    const text = new vscode.MarkdownString();
    for (const w of found ?? []) if (w) { text.appendCodeblock(w.sig, "caiman"); if (w[language]) text.appendMarkdown(w[language] + "\n"); }
    if (text.value) return new vscode.Hover(text, range);
  },
};

exports.activate = context => {
  home = context.extensionPath;
  const selector = { language: "caiman" }, command = (id, work) => vscode.commands.registerCommand(id, work);
  context.subscriptions.push(
    command("caiman.newFile", async () => vscode.window.showTextDocument(await vscode.workspace.openTextDocument({ language: "caiman", content: 'let name = ask("Name? ")\nprint("Hello, {name}!")\n' }))),
    command("caiman.runFile", run), command("caiman.runWithArgs", runWithArguments), command("caiman.test", test),
    command("caiman.stop", () => running?.terminate()),
    command("caiman.copyReference", async () => {
      await vscode.env.clipboard.writeText(await fs.promises.readFile(path.join(home, "AI.md"), "utf8"));
      vscode.window.showInformationMessage(t("Copied the Caiman reference. Paste it before your question to an AI assistant."));
    }),
    vscode.tasks.onDidEndTask(e => { if (e.execution === running) { running = undefined; vscode.commands.executeCommand("setContext", "caiman.running", false); } }),
    vscode.languages.registerDocumentFormattingEditProvider(selector, formatter),
    vscode.languages.registerDocumentSymbolProvider(selector, symbols),
    vscode.languages.registerDefinitionProvider(selector, definition),
    vscode.languages.registerCompletionItemProvider(selector, completion, "."),
    vscode.languages.registerHoverProvider(selector, hover));
  watchProblems(context);
};
exports.deactivate = () => running?.terminate();
