const vscode = require('vscode'),
  assert = require('node:assert/strict');
const fs = require('node:fs'),
  path = require('node:path');
const dir = path.resolve(process.env.CAIMAN_TEST_ROOT || path.join(__dirname, '..', 'scratch'));
const log = (msg) => fs.appendFileSync(path.join(dir, 'results.log'), String(msg) + '\n');
const pause = (ms) => new Promise((resolve) => setTimeout(resolve, ms));
async function until(test) {
  for (let i = 0; i < 65; i++) {
    if (test()) return;
    await pause(100);
  }
  throw new Error('timeout waiting for ' + test.toString());
}
exports.run = async () => {
  fs.mkdirSync(path.join(dir, 'test workspace'), { recursive: true });
  fs.writeFileSync(path.join(dir, 'results.log'), 'Starting tests\n');
  try {
    const folder = path.join(dir, 'test workspace');
    const file = path.join(folder, '예제 file.cai'),
      lib = path.join(folder, 'common.cai');
    const flag = path.join(folder, 'result.txt');
    if (fs.existsSync(flag)) fs.unlinkSync(flag);
    fs.writeFileSync(lib, '두배(n) = n * 2\n');
    const src =
      'import "common.cai"\n답 = 두배([8, 12].sum())\nprint("정답", 답)\nfs.write("result.txt",string(답))\n';
    fs.writeFileSync(file, src);
    const ext = vscode.extensions.getExtension('caiman-local.caiman');
    assert.ok(ext);
    const doc = await vscode.workspace.openTextDocument(file);
    await vscode.window.showTextDocument(doc);
    log('language=' + doc.languageId + ' trusted=' + vscode.workspace.isTrusted);
    assert.equal(doc.languageId, 'caiman');
    await ext.activate();
    const cmd = (id, ...args) => vscode.commands.executeCommand(id, ...args);
    const registered = await cmd('setContext', 'caiman.test', true);
    const completions = await cmd(
      'vscode.executeCompletionItemProvider',
      doc.uri,
      new vscode.Position(1, 15),
    );
    assert(completions.items.some((i) => i.label === 'map'));
    const h = await cmd('vscode.executeHoverProvider', doc.uri, new vscode.Position(1, 17));
    assert(h.length > 0);
    log('PASS built-in completion and hover');
    const ids = await vscode.commands.getCommands(true);
    for (const id of ['caiman.suggestAI', 'caiman.copyAIReference']) assert(ids.includes(id),id);
    const reference = fs.readFileSync(path.join(ext.extensionPath,'AI.md'),'utf8');
    assert(reference.includes('grade(score) = pick score:'));
    log('PASS installed AI commands and local syntax reference');
    assert.ok(vscode.workspace.isTrusted, 'expected trust in development test host');
    await cmd('caiman.check');
    await pause(350);
    const ds = () => vscode.languages.getDiagnostics(doc.uri).filter((d) => d.source === 'Caiman');
    assert.deepEqual(ds(), []);
    const symbols = await cmd('vscode.executeDefinitionProvider', doc.uri, new vscode.Position(1, 5));
    log('definitions ' + JSON.stringify(symbols));
    assert(symbols.some((s) => (s.uri || s.targetUri).fsPath === lib));
    log('PASS imported Korean function definition');
    const errorText = 'print "잘못된 출력"\n';
    const e = new vscode.WorkspaceEdit();
    e.insert(doc.uri, new vscode.Position(0, 0), errorText);
    await vscode.workspace.applyEdit(e);
    await until(() => ds().length > 0);
    log('diagnostic ' + JSON.stringify(ds()));
    assert.equal(ds()[0].range.start.character, 6);
    const e2 = new vscode.WorkspaceEdit();
    e2.delete(doc.uri, new vscode.Range(0, 0, 1, 0));
    await vscode.workspace.applyEdit(e2);
    await until(() => ds().length === 0);
    assert(!fs.existsSync(flag));
    log('PASS unsaved diagnostic and no execution during editing');
    assert(await cmd('caiman.runFile'));
    await until(() => fs.existsSync(flag) && fs.statSync(flag).size > 0);
    assert.equal(fs.readFileSync(flag, 'utf8'), '40');
    log('PASS execution with Korean filename, spaces, modules and relative output');
    await pause(250);
    const net = require('node:net'),
      http = require('node:http');
    const port = await new Promise((resolve, reject) => {
      const srv = net.createServer();
      srv.once('error', reject);
      srv.listen(0, '127.0.0.1', () => {
        const p = srv.address().port;
        srv.close(() => resolve(p));
      });
    });
    const svc = path.join(folder, 'server.cai');
    fs.writeFileSync(svc, 'GET "/health":\n    return "up"\nlisten(' + port + ')\n');
    const sd = await vscode.workspace.openTextDocument(svc);
    await vscode.window.showTextDocument(sd);
    assert(await cmd('caiman.runFile'));
    const probe = () =>
      new Promise((resolve) => {
        const req = http.get('http://127.0.0.1:' + port + '/health', (res) => {
          let s = '';
          res.on('data', (b) => (s += b));
          res.on('end', () => resolve(s));
          res.on('aborted', () => resolve(false));
          res.on('error', () => resolve(false));
        });
        req.setTimeout(1500, () => req.destroy());
        req.on('error', () => resolve(false));
      });
    async function waitServer(expected) {
      for (let i = 0; i < 55; i++) {
        if ((await probe()) === expected) return;
        await pause(100);
      }
      throw Error('server expected ' + expected);
    }
    await waitServer('up');
    await cmd('caiman.stop');
    await pause(350);
    await waitServer(false);
    log('PASS live server GET /health then stop');
    const userFile = path.join(folder, 'ask.cai');
    const received = path.join(folder, 'received.txt');
    if (fs.existsSync(received)) fs.unlinkSync(received);
    fs.writeFileSync(userFile, 'fs.write("received.txt",input("? "))\n');
    const ud = await vscode.workspace.openTextDocument(userFile);
    await vscode.window.showTextDocument(ud);
    assert(await cmd('caiman.runFile'));
    await until(() => vscode.window.terminals.some((t) => t.name.endsWith('ask.cai')));
    await pause(400);
    vscode.window.terminals.find((t) => t.name.endsWith('ask.cai')).sendText('한글 입력', true);
    await until(() => fs.existsSync(received) && fs.statSync(received).size > 0);
    assert.equal(fs.readFileSync(received, 'utf8'), '한글 입력');
    log('PASS Korean stdin in integrated terminal');

    await cmd('workbench.action.closePanel');
    // Exercise the installed provider with a deterministic local model in an
    // isolated profile. Do not request access to any personal model or clipboard.
    const aiFile = path.join(folder, 'proposal.cai');
    fs.writeFileSync(aiFile, 'scores = [70,85,92]\n// 80점 이상\npassed = ');
    const aDoc = await vscode.workspace.openTextDocument(aiFile);
    const aEd = await vscode.window.showTextDocument(aDoc, {preview:false, preserveFocus:false});
    const anchor = aDoc.lineAt(2).range.end;
    aEd.selection = new vscode.Selection(anchor,anchor);
    await cmd('workbench.action.closePanel');
    await cmd('workbench.action.focusActiveEditorGroup');
    await pause(450);
    const suggest = require(path.join(ext.extensionPath, 'ai.js'));
    const synthetic = {subscriptions:[]};
    const aiCommands = {};
    let sent = 0, validated = 0, provided = 0, preview = false;
    const fakeModel = {
      id:'local-test', name:'Local test', vendor:'fixture',
      async sendRequest(messages) {
        assert(messages[0].content.includes('80점 이상'));
        assert(messages[0].content.includes('grade(score) = pick score:'));
        sent++;
        return {text:(async function*(){yield 'passed = each scores as n where ';yield 'n >= 80: n';})()};
      },
    };
    const host = {
      window:{
        get activeTextEditor(){return vscode.window.activeTextEditor},
        onDidChangeActiveTextEditor: vscode.window.onDidChangeActiveTextEditor,
        onDidChangeTextEditorSelection: vscode.window.onDidChangeTextEditorSelection,
        showQuickPick: async items=>items[0],
        showWarningMessage: async (m,opts,button,dialog)=>preview?dialog:button,
        withProgress: async (o,cb)=>{
          const cancel=new vscode.CancellationTokenSource();
          try {return await cb({},cancel.token)} finally {cancel.dispose()}
        },
        setStatusBarMessage:()=>{},
        showInformationMessage:async (msg,opts,button)=>{
          if (preview && opts?.detail==='each scores as n where n >= 80: n') return button;
          throw Error(msg);
        },
      },
      lm:{selectChatModels:async()=>[fakeModel]},
      workspace:vscode.workspace,
      languages:{
        registerInlineCompletionItemProvider(selector, provider){
          return vscode.languages.registerInlineCompletionItemProvider(selector, {
            provideInlineCompletionItems(doc,pos,...rest){
              const ans=provider.provideInlineCompletionItems(doc,pos,...rest);
              if (ans[0]?.insertText==='each scores as n where n >= 80: n') provided++;
              return ans;
            }
          });
        }
      },
      commands:vscode.commands,
      Range:vscode.Range,
      ProgressLocation:vscode.ProgressLocation,
      InlineCompletionItem:vscode.InlineCompletionItem,
      CancellationTokenSource:vscode.CancellationTokenSource,
      LanguageModelChatMessage:{User:content=>({content})},
    };
    suggest.install(host,synthetic,{
      command:(key,cb)=>{aiCommands[key]=cb},
      reference:()=>reference,
      isCai:d=>d.languageId==='caiman',
      check: async (d,code)=>{
        const data = require('node:child_process').execFileSync(path.join(ext.extensionPath,'bin','caiman'),
          ['check','--stdin',d.fileName],{encoding:'utf8',input:code});
        validated++;
        return JSON.parse(data).Problem;
      },
    });
    try {
      await pause(650);
      log('AI position '+JSON.stringify(aEd.selection)+' active '+vscode.window.state.focused);
      await cmd('workbench.action.focusActiveEditorGroup');
      assert.equal(sent,0);
      assert(await aiCommands.suggestAI());
      assert.equal(sent,1);
      assert.equal(validated,1);
      assert(!aDoc.isDirty);
      for (let i=0; i<3 && !aDoc.isDirty; i++) {
        if (i>0) {
          await cmd('workbench.action.focusActiveEditorGroup');
          await pause(250);
          await cmd('editor.action.inlineSuggest.trigger');
        }
        await pause(80);
        log('AI commit attempt '+i+' focused '+vscode.window.state.focused+' active '+(aEd===vscode.window.activeTextEditor));
        await cmd('editor.action.inlineSuggest.commit');
        await pause(250);
      }
      assert(provided>0, 'The VS Code inline provider was never invoked');
      assert.equal(sent,1);
      if (!aDoc.isDirty) {
        // On a background macOS test window VS Code can withhold native
        // acceptance. Verify our explicit preview path in the same real editor.
        log('Native acceptance unavailable, checking dialog insertion');
        preview=true;
        await vscode.window.showTextDocument(aDoc, {preview:false,preserveFocus:false});
        assert(await aiCommands.suggestAI());
        assert.equal(sent,2);
        assert.equal(validated,2);
      }
      await until(()=>aDoc.getText().includes('passed = each scores as n where n >= 80: n'));
      assert(aDoc.isDirty);
      assert(await aDoc.save());
      log('PASS offline AI fixture, local parser, real inline provider and '+(preview?'dialog insertion':'inline acceptance'));
    } finally {
      for (const item of synthetic.subscriptions) item.dispose();
    }

    // A terminal or a notification can retain keyboard focus during test-host
    // startup. Retry only a keystroke which made no edit at all. A wrong edit
    // must fail the assertion below rather than be masked by a second action.
    async function editorInput(ed, text) {
      const doc = ed.document;
      const version = doc.version;
      for (let attempt=0; attempt<3 && doc.version===version; ++attempt) {
        if (attempt || vscode.window.activeTextEditor?.document !== doc) {
          await vscode.window.showTextDocument(doc, {preserveFocus:false, preview:false});
          await cmd('workbench.action.focusActiveEditorGroup');
          await pause(250);
        }
        if (vscode.window.activeTextEditor?.document !== doc) continue;
        if (vscode.window.state.focused) {
          await cmd('type',{text});
        } else if (text==='\n') {
          // Background windows do not receive synthetic text input. This is
          // VS Code's own indented newline action on the same editor.
          await cmd('editor.action.insertLineAfter', doc.uri);
        } else {
          await ed.edit(b=>b.insert(doc.lineAt(doc.lineCount-1).range.end,text));
          const end=doc.lineAt(doc.lineCount-1).range.end;
          ed.selection=new vscode.Selection(end,end);
        }
        for(let j=0;j<12 && doc.version===version;j++) await pause(50);
      }
      assert.notEqual(doc.version, version, 'Editor did not receive input: '+text);
      await pause(80);
    }
    const fresh2 = path.join(folder, 'new-syntax.cai');
    fs.writeFileSync(fresh2, 'greet(name):');
    const file2 = await vscode.workspace.openTextDocument(fresh2);
    const ed2 = await vscode.window.showTextDocument(file2, {preview:false, preserveFocus:false});
    await cmd('workbench.action.focusActiveEditorGroup');
    ed2.selection = new vscode.Selection(file2.lineAt(0).range.end,file2.lineAt(0).range.end);
    await pause(250);
    for (const [index,line] of ['pick name:', '"Hi":', 'print("hi")'].entries()) {
      await editorInput(ed2, '\n');
      await pause(130);
      log('line '+index+' '+JSON.stringify(file2.getText())+' selection '+JSON.stringify(ed2.selection));
      assert.equal(file2.lineAt(index+1).text,'    '.repeat(index+1));
      await editorInput(ed2, line);
      await pause(120);
    }
    await cmd('caiman.check');
    assert.equal(vscode.languages.getDiagnostics(file2.uri).length, 0);
    assert(await file2.save());
    log('PASS 2.2 indentation in a named function, pick and nested branch');
    const advanced = path.join(folder, 'classes.cai');
    const transcript = path.join(folder, 'v2.txt');
    fs.writeFileSync(
      advanced,
      'class Cart {\nfunction init(qty){this.qty=qty}\nfunction total(price){return this.qty*price}\n}\ncart=Cart(2)\nanswer=cart.total(2500)\nfs.write("v2.txt",f"{answer:,}")\n',
    );
    const ad = await vscode.workspace.openTextDocument(advanced);
    await vscode.window.showTextDocument(ad);
    await cmd('caiman.check');
    assert.equal(vscode.languages.getDiagnostics(ad.uri).length, 0);
    const symbols2 = await cmd('vscode.executeDocumentSymbolProvider', ad.uri);
    assert(symbols2.some((s) => s.name === 'Cart'));
    const formatted = await cmd('vscode.executeFormatDocumentProvider', ad.uri, {
      insertSpaces: true,
      tabSize: 4,
    });
    assert(formatted.length > 0);
    const edits = new vscode.WorkspaceEdit();
    edits.set(ad.uri, formatted);
    assert(await vscode.workspace.applyEdit(edits));
    assert(ad.getText().includes('    function init(qty) { this.qty = qty }'), ad.getText());
    assert(await ad.save());
    log('PASS v2 class symbols and formatter');
    const original = ad.getText();
    assert(await cmd('caiman.indentBlocks'));
    assert(ad.getText().includes('class Cart:\n    function init(qty):\n        this.qty = qty'), ad.getText());
    assert(ad.getText().includes('f"{answer:,}"'));
    assert(ad.isDirty);
    assert.equal(fs.readFileSync(advanced, 'utf8'), original);
    await vscode.window.showTextDocument(ad, {preserveFocus:false, preview:false});
    await cmd('workbench.action.focusActiveEditorGroup');
    await pause(300);
    assert.equal(vscode.window.activeTextEditor.document, ad);
    await cmd('workbench.action.closeOtherEditors');
    await pause(250);
    const changedVersion = ad.version;
    for(let i=0; i<3 && ad.version === changedVersion;i++){
      await cmd('workbench.action.focusActiveEditorGroup');
      await cmd('undo', ad.uri);
      await pause(400);
    }
    await pause(200);
    log('Undo text: '+JSON.stringify(ad.getText()));
    await until(() => ad.getText() === original);
    assert(await cmd('caiman.indentBlocks'));
    await cmd('caiman.check');
    assert.equal(vscode.languages.getDiagnostics(ad.uri).length, 0);
    assert(await ad.save());
    log('PASS 2.1 convert, undo, reapply and validate');
    const stopLine = ad.getText().split('\n').findIndex(s => s.startsWith('answer ='));
    assert(stopLine > 0);
    if (fs.existsSync(transcript)) fs.unlinkSync(transcript);
    const bp = new vscode.SourceBreakpoint(new vscode.Location(ad.uri, new vscode.Position(stopLine, 0)));
    vscode.debug.addBreakpoints([bp]);
    let stopped = false,
      session = null,
      ended = false;
    const factory = vscode.debug.registerDebugAdapterTrackerFactory('caiman', {
      createDebugAdapterTracker(sess) {
        session = sess;
        return {
          onDidSendMessage(m) {
            if (m.event === 'stopped') stopped = true;
            if (m.event === 'terminated') ended = true;
          },
        };
      },
    });
    assert(await cmd('caiman.debug'));
    await until(() => stopped);
    const stack = await session.customRequest('stackTrace', { threadId: 1 });
    assert.equal(stack.stackFrames[0].line, stopLine + 1);
    const val = await session.customRequest('evaluate', {
      frameId: 1,
      expression: 'cart.qty',
      context: 'watch',
    });
    assert.equal(val.result, '2');
    await session.customRequest('continue', { threadId: 1 });
    await until(() => ended);
    assert(fs.existsSync(transcript));
    assert.equal(fs.readFileSync(transcript, 'utf8'), '5,000');
    vscode.debug.removeBreakpoints([bp]);
    factory.dispose();
    log('PASS F5 debug breakpoint, variables, resume and formatted output');
    const fresh = path.join(folder, 'indent.cai');
    fs.writeFileSync(fresh, 'function greet(name):');
    const sample = await vscode.workspace.openTextDocument(fresh);
    const ed = await vscode.window.showTextDocument(sample, {preview:false,preserveFocus:false});
    await cmd('workbench.action.focusActiveEditorGroup');
    const end = sample.lineAt(0).range.end;
    ed.selection = new vscode.Selection(end,end);
    await pause(300);
    await editorInput(ed,'\n');
    log('After Enter: ' + JSON.stringify(sample.getText()));
    assert.equal(sample.getText(),'function greet(name):\n    ');
    await editorInput(ed,'if (name):');
    await until(()=>sample.lineAt(1).text === '    if (name):');
    await pause(160);
    await editorInput(ed,'\n');
    await pause(150);
    assert.equal(sample.lineAt(2).text, '        ', JSON.stringify(sample.getText()));
    await editorInput(ed,'print(name)');
    await cmd('caiman.check');
    assert.equal(vscode.languages.getDiagnostics(sample.uri).length,0);
    assert(await sample.save());
    log('PASS autoindent and nested blocks on Enter');
    const scoreFile = path.join(folder, 'score.cai');
    const gradeText = [
      'grade(n) = pick n:',
      '    90..100: "A"',
      '    >= 80: "B"',
      '    else: "C"',
      'scores = [92, 86, 71]',
      'letters = each scores as n where n >= 80: grade(n)',
      'repeat 2 as i:',
      '    print(letters[i])',
      'fs.write("grade.txt", letters.join(","))',
      '',
    ].join('\n');
    fs.writeFileSync(scoreFile, gradeText);
    const sc = await vscode.workspace.openTextDocument(scoreFile);
    await vscode.window.showTextDocument(sc);
    await cmd('caiman.check');
    assert.equal(vscode.languages.getDiagnostics(sc.uri).length, 0);
    const scoreSyms = await cmd('vscode.executeDocumentSymbolProvider', sc.uri);
    assert(scoreSyms.some((s) => s.name === 'grade'));
    const decl = await cmd('vscode.executeDefinitionProvider', sc.uri, new vscode.Position(5, 44));
    assert(decl.some(s => (s.uri || s.targetUri).fsPath === scoreFile));
    const hover = await cmd('vscode.executeHoverProvider', sc.uri, new vscode.Position(0, 13));
    assert(hover.some(h => h.contents.some(item => (item.value || item).includes('처음 맞는'))));
    const choices = await cmd('vscode.executeCompletionItemProvider', sc.uri, new vscode.Position(9, 0));
    for (const word of ['each', 'pick', 'repeat', 'where', 'when'])
      assert(choices.items.some(i => i.label === word), word);
    const gradeOut = path.join(folder, 'grade.txt');
    assert(await cmd('caiman.runFile'));
    await until(() => fs.existsSync(gradeOut) && fs.readFileSync(gradeOut,'utf8') === 'A,B');
    log('PASS 2.2 score.cai, equation F12, hover, suggestions and execution');
    log('ALL PASSED');
  } catch (e) {
    log('FAIL ' + e.stack);
    throw e;
  }
};
