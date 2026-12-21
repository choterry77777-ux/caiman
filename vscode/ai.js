'use strict';

// One user gesture, one reviewed excerpt, at most one model call. The inline
// provider only reads a previously checked result. It never contacts a model.
const MARK = '<CAIMAN_CURSOR>';
const SEND = '이번 한 번 보내기';
const COPY = '문법표 복사';
const PREVIEW = '보내고 확인창으로 보기';
const LIMIT = 8192;

function excerpt(prefix, suffix) {
  // Keep the preview and the model's source context identical. Slice by
  // Unicode code point to avoid splitting a Korean syllable or emoji.
  const left = [...prefix.slice(-1050).split('\n').slice(-10).join('\n')].slice(-510).join('');
  const right = [...suffix.slice(0, 380).split('\n').slice(0, 5).join('\n')].slice(0, 170).join('');
  return left + MARK + right;
}

function prompt(reference, sample) {
  return [
    reference.trim(),
    '위 카이만 문법으로 아래 커서 자리에 추가할 코드만 작성해 줘.',
    '주변 코드는 맥락이야. 기존 내용, 커서 표시, 문법표, 설명, 마크다운을 반복하지 마.',
    '커서가 있는 줄의 처음부터 작성한다고 가정하고 필요한 한 문장이나 한 블록만 완성해.',
    '이미 적힌 줄 앞부분은 덧붙일 코드에서 제외해. 들여쓰기는 공백 4칸으로 해.',
    '커서 표시는 ' + MARK + '야.',
    sample,
  ].join('\n\n');
}

function insertion(raw, line) {
  const fence = String.fromCharCode(96).repeat(3);
  let text = raw.replace(/\r\n?/g, '\n').trimEnd().replace(/^(?:[ \t]*\n)+/, '');
  const head = text.trimStart().split('\n', 1)[0].trim().toLowerCase();
  if ([fence, fence + 'caiman', fence + 'cai', '~~~caiman', '~~~cai', '~~~'].includes(head)) {
    const rows = text.split('\n');
    if (rows.length < 3 || rows.at(-1).trim() !== head.slice(0, 3)) return '';
    text = rows.slice(1, -1).join('\n').trimEnd().replace(/^(?:[ \t]*\n)+/, '');
  }
  if (!text.trim() || text.length > LIMIT || text.includes(MARK) ||
      /[\x00-\x08\x0b\x0c\x0e-\x1f\u202a-\u202e\u2066-\u2069]/.test(text) ||
      text.includes(fence) || text.includes('~~~')) return '';
  const lines = text.split('\n');
  if (lines.length > 120) return '';
  const indent = line.match(/^[\t ]*/)[0];
  if (!line.trim()) {
    const leading = lines[0].match(/^[ \t]*/)[0];
    return lines.map((v, i) => {
      if (!v.trim()) return '';
      const body = v.startsWith(leading) ? v.slice(leading.length) : v.trimStart();
      return i ? indent + body : body;
    }).join('\n');
  }
  // Trim an echoed prefix from models that complete the entire current line.
  if (lines[0].startsWith(line)) lines[0] = lines[0].slice(line.length);
  else if (lines[0].startsWith(line.trimStart())) lines[0] = lines[0].slice(line.trimStart().length);
  if (/\s$/.test(line)) lines[0] = lines[0].trimStart();
  return lines.join('\n');
}

async function generate(v, model, request, parent, timeout = 45000) {
  const source = new v.CancellationTokenSource();
  const sub = parent.onCancellationRequested(() => source.cancel());
  let timer, cancelSub;
  try {
    if (parent.isCancellationRequested) return '';
    const canceled = new Promise((resolve) => {
      cancelSub = source.token.onCancellationRequested(() => resolve(''));
    });
    const expired = new Promise((resolve, reject) => {
      timer = setTimeout(() => {
        reject(new Error('모델 응답을 기다리다 시간이 초과됐어요.'));
        source.cancel();
      }, timeout);
    });
    const run = async () => {
      const msg = v.LanguageModelChatMessage.User(request);
      const response = await model.sendRequest([msg], {}, source.token);
      let text = '';
      for await (const fragment of response.text) {
        if (source.token.isCancellationRequested) return '';
        text += fragment;
        if (text.length > LIMIT) throw new Error('AI 제안이 너무 길어요. 더 작은 작업으로 나눠 보세요.');
      }
      return text;
    };
    return await Promise.race([run(), canceled, expired]);
  } finally {
    clearTimeout(timer);
    cancelSub?.dispose();
    sub.dispose();
    source.cancel();
    source.dispose();
  }
}

function install(v, context, { command, reference, check, isCai }) {
  let cached = null;
  let busy = false;
  const add = (d) => context.subscriptions.push(d);
  const info = (s) => v.window.showInformationMessage(s);
  async function copy() {
    await v.env.clipboard.writeText(reference());
    v.window.setStatusBarMessage('$(check) 카이만 문법표를 복사했어요. AI 채팅에 붙여 넣으세요.', 3800);
    return true;
  }
  async function missing() {
    const selected = await v.window.showInformationMessage(
      '사용할 수 있는 VS Code AI 모델이 없어요. 문법표를 복사해 원하는 AI에 붙여 넣을 수 있어요.', COPY,
    );
    if (selected === COPY) await copy();
    return false;
  }
  const clear = () => { cached = null; };
  add(v.workspace.onDidChangeTextDocument((e) => { if (e.document === cached?.doc) clear(); }));
  add(v.workspace.onDidCloseTextDocument((d) => { if (d === cached?.doc) clear(); }));
  add(v.window.onDidChangeActiveTextEditor(clear));
  add(v.window.onDidChangeTextEditorSelection((e) => {
    if (cached && (e.textEditor !== cached.editor || !e.selections[0]?.active.isEqual(cached.pos))) clear();
  }));
  add(v.languages.registerInlineCompletionItemProvider({language:'caiman'}, {
    provideInlineCompletionItems(doc, pos) {
      if (!cached || cached.doc !== doc || cached.version !== doc.version || !cached.pos.isEqual(pos) ||
          !v.workspace.isTrusted || v.window.activeTextEditor !== cached.editor) return [];
      return [new v.InlineCompletionItem(cached.text, new v.Range(pos, pos))];
    },
  }));
  command('copyAIReference', copy);
  command('suggestAI', async () => {
    const editor = v.window.activeTextEditor;
    if (!editor || !isCai(editor.document) || !v.workspace.isTrusted) return false;
    if (busy) { info('AI 제안을 기다리고 있어요.'); return false; }
    if (!v.lm?.selectChatModels || !v.LanguageModelChatMessage?.User) return missing();
    const doc = editor.document, pos = editor.selection.active, version = doc.version;
    const lineText = doc.lineAt(pos.line).text;
    if (editor.selections.length !== 1 || !editor.selection.isEmpty || lineText.slice(pos.character).trim()) {
      info('선택을 해제하고 코드를 이어 쓸 줄 끝에 커서 하나를 놓으세요.');
      return false;
    }
    const current = () => editor === v.window.activeTextEditor && !doc.isClosed &&
      version === doc.version && editor.selection.isEmpty && editor.selection.active.isEqual(pos) &&
      editor.selections.length === 1 && v.workspace.isTrusted;
    const source = doc.getText();
    if (Buffer.byteLength(source) > 4194304) throw new Error('4 MiB 이하 파일에서 사용할 수 있어요.');
    const offset = doc.offsetAt(pos);
    const sample = excerpt(source.slice(0, offset), source.slice(offset));
    const rules = reference();
    clear();
    busy = true;
    try {
      // The model picker is never reached by editor events or on activation.
      const models = await v.lm.selectChatModels();
      if (!current()) return false;
      if (!models.length) return missing();
      const choice = await v.window.showQuickPick(
        models.map(m => ({label:m.name, description:m.vendor, detail:m.id, model:m})),
        {title:'Caiman · 이번 제안에 사용할 모델', placeHolder:'모델을 고르면 보낼 코드를 확인할 수 있어요.'},
      );
      if (!choice || !current()) return false;
      const selected = await v.window.showWarningMessage(
        choice.model.name + '에 카이만 문법표와 아래 코드만 보낼까요?',
        {modal:true, detail:'제공자 ' + choice.model.vendor + ' · 사용량이 차감될 수 있어요. 비밀값이 있으면 취소하세요.\n\n' + sample},
        SEND, PREVIEW,
      );
      if (![SEND, PREVIEW].includes(selected) || !current()) return false;
      const text = await v.window.withProgress(
        {location:v.ProgressLocation.Notification, title:'Caiman · AI 제안과 문법 확인', cancellable:true},
        async (_, token) => {
          const raw = await generate(v, choice.model, prompt(rules, sample), token);
          if (token.isCancellationRequested || !current()) return '';
          const suggestion = insertion(raw, lineText.slice(0,pos.character));
          if (!suggestion.trim()) throw new Error('추가할 코드가 없어요. 주석으로 원하는 동작을 적어 보세요.');
          const full = source.slice(0,offset) + suggestion + source.slice(offset);
          const problem = await check(doc, full);
          if (token.isCancellationRequested || !current()) return '';
          if (problem) throw new Error('제안 적용 전 문법 검사에서 멈췄어요. ' +
            problem.Line + '줄 · ' + String(problem.Message).slice(0,220));
          return suggestion;
        },
      );
      if (!text || !current()) return false;
      if (selected === PREVIEW || !v.workspace.getConfiguration('editor',doc).get('inlineSuggest.enabled',true)) {
        const insert = '코드 삽입';
        const answer = await v.window.showInformationMessage('추가할 코드를 확인하세요.',
          {modal:true,detail:text}, insert);
        if (answer !== insert || !current()) return false;
        return editor.edit(builder => builder.insert(pos,text));
      }
      cached = {doc,editor,version,pos,text};
      await v.commands.executeCommand('editor.action.inlineSuggest.trigger');
      v.window.setStatusBarMessage('Caiman · 문법 확인 완료   Tab 적용 · Esc 닫기', 5800);
      return true;
    } catch (err) {
      if (err.code === 'NoPermissions' || err.code === 'NotFound' || err.code === 'Blocked') return missing();
      if (err.name === 'Canceled' || err.name === 'CancellationError') return false;
      throw err;
    } finally {
      busy = false;
    }
  });
}

module.exports = {install, excerpt, insertion, prompt, generate};
