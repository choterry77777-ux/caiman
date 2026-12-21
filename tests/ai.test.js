'use strict';
// The provider is deliberately simulated. Tests never touch a clipboard, account,
// network or user document; accepted candidates go through the real local CLI.
const {test} = require('node:test');
const assert = require('node:assert/strict');
const {spawnSync} = require('node:child_process');
const path = require('node:path');
const fs = require('node:fs');
const {install, insertion, excerpt, generate} = require('../vscode/ai');
const ROOT = path.join(__dirname,'..');
const guide = fs.readFileSync(path.join(ROOT,'AI.md'),'utf8');
const fence = String.fromCharCode(96).repeat(3);

class Source {
  constructor() {
    const subs = new Set();
    this.token = {
      isCancellationRequested:false,
      onCancellationRequested(cb) {
        subs.add(cb); return {dispose:()=>subs.delete(cb)};
      },
    };
    this.cancel = () => {
      this.token.isCancellationRequested = true;
      for (const sub of subs) sub();
    };
  }
  dispose() { this.cancel(); }
}

function setup({text='scores = [65, 80, 98]\n// 통과자만 출력\n', after='', answer='print(each scores as n where n >= 80: n)', consent=true, inline=true}={}) {
  const pos = {line:text.split('\n').length-1,character:text.split('\n').at(-1).length,isEqual:p=>p===pos};
  const doc = {version:1,isClosed:false,getText:()=>text+after,lineAt:()=>({text:(text+after).split('\n')[pos.line]}),offsetAt:()=>text.length};
  const sel = {active:pos,isEmpty:true};
  const state = {calls:0,selects:0,inserted:'',clip:'',checks:0,events:{},cmd:{},doc,pos};
  const editor = {document:doc,selection:sel,selections:[sel],edit:async cb=>{cb({insert:(_,s)=>{state.inserted=s}});return true}};
  const model = { name:'Offline fake',vendor:'test',id:'private',
    async sendRequest(items) {
      ++state.calls;
      state.prompt=items[0].content;
      if (state.onRequest) state.onRequest();
      return {text:(async function*(){yield answer.slice(0,4);yield answer.slice(4);})()};
    },
  };
  const listen = name=>fn=>{ state.events[name]=fn; return {dispose(){}}; };
  state.v = {
    env:{clipboard:{writeText:async s=>{state.clip=s}}},
    languages:{registerInlineCompletionItemProvider:(_,p)=>{state.provider=p;return {dispose(){}}}},
    workspace:{isTrusted:true,getConfiguration:()=>({get:()=>inline}),
      onDidChangeTextDocument:listen('changed'),onDidCloseTextDocument:listen('close')},
    window:{
      activeTextEditor:editor,
      onDidChangeActiveTextEditor:listen('editor'),
      onDidChangeTextEditorSelection:listen('selection'),
      showInformationMessage:async (s,options,button)=>{state.info=s;return consent?(button||options):undefined},
      showWarningMessage:async (s,opts,button)=>{state.review=opts.detail;return consent?button:undefined},
      showQuickPick:async items=>items[0],
      setStatusBarMessage:()=>{},
      withProgress:async (_,cb)=>cb({},new Source().token),
    },
    ProgressLocation:{Notification:1},
    commands:{executeCommand:async id=>{state.last=id}},
    lm:{async selectChatModels(){++state.selects;return [model]}},
    LanguageModelChatMessage:{User:content=>({content})},
    CancellationTokenSource:Source,
    InlineCompletionItem:class {constructor(s,range){this.insertText=s;this.range=range}},
    Range:class {constructor(a,b){this.start=a;this.end=b}},
  };
  install(state.v,{subscriptions:[]},{
    isCai:()=>true, command:(id,fn)=>{state.cmd[id]=fn}, reference:()=>guide,
    check:async (d, source)=>{
      ++state.checks;
      state.checked=source;
      const p=spawnSync(path.join(ROOT,'caiman'),['check','--stdin','editor.cai'],{input:source,encoding:'utf8'});
      assert.equal(p.status,0,p.stderr);
      return JSON.parse(p.stdout).Problem;
    },
  });
  state.provide=()=>state.provider.provideInlineCompletionItems(doc,pos);
  return state;
}

test('the reference contains runnable syntax and is packaged verbatim',()=>{
  assert.equal(fs.readFileSync(path.join(ROOT,'vscode','AI.md'),'utf8'),guide);
  const blocks=[...guide.matchAll(/~~~caiman\n([\s\S]*?)\n~~~/g)];
  assert.equal(blocks.length,3);
  for (const [,code] of blocks){
    const ret=spawnSync(path.join(ROOT,'caiman'),['check','-'],{input:code,encoding:'utf8'});
    assert.equal(ret.status,0,ret.stderr);
  }
});

test('copy uses only the built-in reference and never requests a model',async()=>{
  const h=setup();
  await h.cmd.copyAIReference();
  assert.equal(h.clip,guide);
  assert.equal(h.selects,0);
  assert.equal(h.calls,0);
});

test('a passive provider never makes requests and cancel sends nothing',async()=>{
  const h=setup({consent:false});
  for(let i=0;i<8;i++)assert.deepEqual(h.provide(),[]);
  assert.equal(h.selects,0);
  assert.equal(await h.cmd.suggestAI(),false);
  assert.equal(h.calls,0);
  assert.ok(h.review.includes('통과자만 출력'));
});

test('no available model gives a local fallback',async()=>{
  const h=setup();
  h.v.lm.selectChatModels=async()=>[];
  assert.equal(await h.cmd.suggestAI(),false);
  assert.equal(h.clip,guide);
  h.v.lm=undefined;
  assert.equal(await h.cmd.suggestAI(),false);
  assert.equal(h.calls,0);
});

test('filter prompt context, use only what was reviewed and validate locally',async()=>{
  const h=setup({text:'// HIDDEN_LEFT\n'+'// ok\n'.repeat(10)+'scores = [81, 88]\n', after:'\n'+'// visible\n'.repeat(6)+'// HIDDEN_RIGHT\n'});
  assert.equal(await h.cmd.suggestAI(),true);
  assert.equal(h.last,'editor.action.inlineSuggest.trigger');
  assert.equal(h.calls,1);
  assert.equal(h.checks,1);
  assert.ok(!h.prompt.includes('HIDDEN_'));
  assert.ok(!h.review.includes('HIDDEN_'));
  assert.ok(h.prompt.endsWith(h.review.slice(h.review.indexOf('\n\n')+2)));
  assert.ok(h.prompt.includes(guide.trim()));
  assert.equal(h.inserted,'');
  assert.equal(h.provide()[0].insertText,'print(each scores as n where n >= 80: n)');
  assert.equal(h.provide()[0].range.start,h.pos);
  assert.equal(h.calls,1);
  h.events.changed({document:h.doc});
  assert.deepEqual(h.provide(),[]);
});

test('model output never executes and may not skip the syntax check',async()=>{
  const h=setup({answer:"print 'Python'"});
  await assert.rejects(h.cmd.suggestAI(),/문법 검사/);
  assert.equal(h.checks,1);
  assert.equal(h.inserted,'');
  assert.deepEqual(h.provide(),[]);
});

test('document changes and an untrusted workspace suppress stale completions',async()=>{
  const h=setup();
  h.v.workspace.isTrusted=false;
  assert.equal(await h.cmd.suggestAI(),false);
  assert.equal(h.calls,0);
  h.v.workspace.isTrusted=true;
  h.onRequest=()=>{h.doc.version++};
  assert.equal(await h.cmd.suggestAI(),false);
  assert.equal(h.checks,0);
  assert.deepEqual(h.provide(),[]);
});

test('inline suggestions off requires a second confirmation to insert',async()=>{
  const h=setup({inline:false,text:'show(score):\n    ',answer:fence+'caiman\npick score:\n    >= 80: print("OK")\n    else: print("NO")\n'+fence});
  assert.equal(await h.cmd.suggestAI(),true);
  assert.equal(h.inserted,'pick score:\n        >= 80: print("OK")\n        else: print("NO")');
  assert.equal(h.last,undefined);
  assert.equal(h.checks,1);
});

test('explicit preview works even with inline proposals enabled', async()=>{
  const h=setup();
  h.v.window.showWarningMessage=async (s,opts,inline,preview)=>preview;
  assert.equal(await h.cmd.suggestAI(),true);
  assert.equal(h.inserted,'print(each scores as n where n >= 80: n)');
  assert.equal(h.calls,1);
  assert.equal(h.checks,1);
});

test('cancel or move the cursor before insertion',async()=>{
  const h=setup();
  h.v.window.showQuickPick=async()=>undefined;
  assert.equal(await h.cmd.suggestAI(),false);
  assert.equal(h.calls,0);
  const m=setup({after:'existing'});
  assert.equal(await m.cmd.suggestAI(),false);
  assert.equal(m.calls,0);
});

test('timeouts and cancellation stop the request', async()=>{
  const h=setup();
  const hanging={sendRequest:()=>new Promise(()=>{})};
  const src=new Source();
  await assert.rejects(generate(h.v,hanging,'x',src.token,30),/시간/);
  const p=generate(h.v,hanging,'x',src.token,1000);
  src.cancel();
  assert.equal(await p,'');
});

test('normalize code fences, prefix echo and limit output',()=>{
  assert.equal(insertion('add(a,b) = a+b','add(a,b) = '),'a+b');
  assert.equal(insertion('print(1)\n    print(2)','    '),'print(1)\n        print(2)');
  assert.equal(insertion('  '+fence+'caiman\r\n    return 5\r\n'+fence,'    '),'return 5');
  assert.equal(insertion('a'.repeat(8300),''),'');
  assert.equal(insertion('x\u202e=7',''),'');
  assert.equal(insertion('x\n'+fence+'python',''),'');
  assert.equal(insertion('<CAIMAN_CURSOR>',''),'');
  assert.equal(excerpt('🦎'.repeat(1000),'🍀'.repeat(500)), '🦎'.repeat(510)+'<CAIMAN_CURSOR>'+'🍀'.repeat(170));
});
