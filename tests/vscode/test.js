"use strict";
// Runs inside VS Code with the packed extension installed.
const vscode = require("vscode"), assert = require("node:assert/strict"), fs = require("node:fs"), path = require("node:path");
const dir = process.env.CAIMAN_TEST_ROOT, log = text => fs.appendFileSync(path.join(dir, "results.log"), text + "\n");
const pause = ms => new Promise(done => setTimeout(done, ms));
async function until(name, test) {
  for (let i = 0; i < 250; i++) { const r = await test(); if (r) return r; await pause(100); }
  throw new Error("waited too long for " + name);
}
const run = (id, ...args) => vscode.commands.executeCommand(id, ...args);

exports.run = async () => {
  try {
    const file = path.join(dir, "work", "예제 file.cai"), result = path.join(dir, "work", "result.txt");
    fs.writeFileSync(file, 'fun 두배(n) => n * 2\nlet 답 = 두배([8, 12].sum())\nfile.write("result.txt", "{답} {args}")\nprint(답)\n');
    const document = await vscode.workspace.openTextDocument(file), editor = await vscode.window.showTextDocument(document);
    assert.equal(document.languageId, "caiman");
    const extension = vscode.extensions.getExtension("caiman-local.caiman");
    await extension.activate();
    const version = extension.packageJSON.version;
    const problems = () => vscode.languages.getDiagnostics(document.uri).filter(d => d.source === "Caiman");

    const at = (line, character) => new vscode.Position(line, character);
    const replace = text => editor.edit(b => b.replace(new vscode.Range(at(0, 0), document.lineAt(document.lineCount - 1).range.end), text));
    let list = await run("vscode.executeCompletionItemProvider", document.uri, at(1, 19));
    assert(list.items.some(i => i.label === "sum" && i.detail === "sum() -> number"));
    list = await run("vscode.executeCompletionItemProvider", document.uri, at(3, 0));
    for (const name of ["print", "each", "ask", "json", "두배"]) assert(list.items.some(i => i.label === name), name);
    let hover = await run("vscode.executeHoverProvider", document.uri, at(2, 6));
    assert(hover[0].contents[0].value.includes("file.write(path, text)"));
    hover = await run("vscode.executeHoverProvider", document.uri, at(1, 9));
    assert(hover[0].contents[0].value.includes("fun 두배(n)"));
    log("ok completion and hover");

    const target = await run("vscode.executeDefinitionProvider", document.uri, at(1, 9));
    assert.equal(target[0].range.start.line, 0);
    const outline = await run("vscode.executeDocumentSymbolProvider", document.uri);
    assert.deepEqual(outline.map(s => s.name), ["두배", "답"]);
    log("ok definition and outline");

    await run("caiman.runFile");
    await until("the program", () => fs.existsSync(result) && fs.readFileSync(result, "utf8") === "40 []");
    log("ok run");

    await replace('let a = 1\nwhen a == 1\nprint("😀", b)\nend\n');
    const [problem] = await until("a problem", () => problems().length && problems());
    assert.deepEqual([problem.range.start.line, problem.range.start.character, problem.range.end.character], [2, 12, 13]);
    assert(problem.message.includes("`b`"));
    await replace('let a = 1\r\nwhen a == 1\r\nprint("x", a)   \r\nend\r\n');
    await until("no problems", () => !problems().length);
    log("ok problems: " + problem.message);

    const edits = await run("vscode.executeFormatDocumentProvider", document.uri, { tabSize: 4, insertSpaces: true });
    const change = new vscode.WorkspaceEdit();
    change.set(document.uri, edits);
    await vscode.workspace.applyEdit(change);
    assert.equal(document.getText().replace(/\r/g, ""), 'let a = 1\nwhen a == 1\n    print("x", a)\nend\n');
    log("ok format");

    await replace('while true => time.sleep(0.05)\n');
    await document.save();
    let ended = false;
    const watch = vscode.tasks.onDidEndTask(() => { ended = true; });
    await run("caiman.runFile");
    await until("the task", () => vscode.tasks.taskExecutions.length);
    await run("caiman.stop");
    await until("the end of the task", () => ended);
    watch.dispose();
    log("ok stop");


    // The command itself is not run: it would replace what the person at this computer has copied.
    assert((await vscode.commands.getCommands(true)).includes("caiman.copyReference"));
    assert(fs.readFileSync(path.join(extension.extensionPath, "AI.md"), "utf8").startsWith("# Caiman 3 reference"));
    log(`ok reference\nALL PASSED with version ${version}`);
  } catch (error) { log("FAIL " + (error.stack ?? error)); }
};
