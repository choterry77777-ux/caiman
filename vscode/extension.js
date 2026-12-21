'use strict';
const vscode = require('vscode');
const { execFile } = require('node:child_process');
const fs = require('node:fs');
const { launch } = require('./terminal');
const path = require('node:path');
const keywords = {
  pick: 'pick score: 아래에 >= 80: "합격"과 else: "불합격"처럼 적어요. 위에서 처음 맞는 줄을 선택해요.',
  when: 'when stock > 0: 처럼 조건이 맞을 때만 실행해요.',
  repeat: 'repeat 5 as i: 는 i를 0부터 4까지 바꿔요. 횟수만 필요하면 repeat 5: 로 충분해요.',
  until: 'repeat until done: 은 done이 참이 되면 끝나요. 시작할 때부터 조건을 확인해요.',
  each: 'each scores as n: 으로 하나씩 읽어요. squares = each scores as n: n * n 으로 배열을 만들어요.',
  where: 'each scores as n where n >= 80: 처럼 조건에 맞는 항목만 꺼내요.',
  function: '한 줄 함수는 double(n) = n * 2, 여러 줄은 이름(인자): 아래에 들여써요.',
  return: '함수 또는 HTTP 요청의 결과를 돌려줘요.',
  if: '조건이 참이면 블록을 실행해요.',
  else: '조건이 거짓이면 실행해요.',
  for: 'for (item of items): 또는 for (i = 0; i < 5; i++):',
  while: '조건이 참인 동안 반복해요.',
  of: '배열, 문자열 또는 범위의 항목을 읽어요.',
  continue: '다음 반복으로 넘어가요.',
  break: '반복을 끝내요.',
  import: '로컬 .cai 모듈에서 함수를 가져와요.',
  try: '오류가 날 수 있는 코드를 실행해요.',
  catch: '오류를 받아 처리해요.',
  throw: '오류를 발생시켜요.',
  req: '현재 HTTP 요청이에요.',
  args: '명령줄 인자 배열이에요.',
  GET: 'GET 요청 경로를 선언해요.',
  POST: 'POST 요청 경로를 선언해요.',
  true: '참',
  false: '거짓',
  null: '값 없음',
};
const functions = {
  print: 'print("안녕") 또는 print(\'안녕\')으로 출력해요.',
  input: 'input("질문")으로 한 줄을 읽어요.',
  number: '문자열을 숫자로 변환해요.',
  string: '값을 문자열로 변환해요.',
  type: '자료형 이름을 돌려줘요.',
  keys: '객체의 필드 이름을 배열로 돌려줘요.',
  env: '환경 변수의 값 또는 null을 돌려줘요.',
  stdin: '표준 입력이 끝날 때까지 텍스트를 읽어요.',
  warn: '표준 오류에 메시지를 출력해요.',
  exit: '지정한 코드로 종료해요.',
  listen: '포트를 지정해 HTTP 서버를 시작해요. 숫자만 쓰면 로컬에서 열어요.',
  response: 'response(201, data)처럼 상태 코드와 응답을 지정해요.',
};
const modules = {
  fs: {
    read: 'fs.read(path)로 파일을 읽어요.',
    write: 'fs.write(path, text)로 내용을 교체해요.',
    append: 'fs.append(path, text)로 내용을 추가해요.',
    exists: '경로가 있는지 검사해요.',
  },
  json: {
    parse: 'JSON 문자열을 값으로 변환해요.',
    stringify: '값을 JSON 문자열로 바꿔요. 두 번째 인수에 true를 주면 들여쓰기해요.',
  },
  math: {
    round: '반올림',
    floor: '내림',
    ceil: '올림',
    min: '작은 값',
    max: '큰 값',
    abs: '절댓값',
    sqrt: '제곱근',
  },
  http: {
    get: 'http.get(url)로 GET 요청을 보내요.',
    post: 'http.post(url, data)로 POST 요청을 보내요.',
    request: 'http.request(options)로 HTTP 요청을 보내요.',
  },
};
const methods = {
  length: '항목 또는 글자 수',
  push: '배열에 값을 추가해요.',
  pop: '배열의 마지막 값을 꺼내요.',
  map: '각 항목에 함수를 적용해요.',
  filter: '함수가 참을 돌려준 항목만 남겨요.',
  sum: '숫자의 합을 구해요.',
  includes: '값을 포함하는지 검사해요.',
  trim: '양쪽 공백을 없애요.',
  split: '구분자로 나눠요.',
  join: '구분자로 이어요.',
  toLowerCase: '소문자로 변환해요.',
  toUpperCase: '대문자로 변환해요.',
  words: '단어로 나눠요.',
  lines: '줄로 나눠요.',
  startsWith: '시작 부분을 비교해요.',
  endsWith: '끝 부분을 비교해요.',
  slice: '시작부터 끝 위치 전까지 잘라요.',
  toArray: '범위를 배열로 변환해요.',
};
Object.assign(keywords, {
  class: 'class Cart:\n    init():\n        pass',
  extends: '부모 클래스의 멤버를 물려받아요.',
  this: '현재 인스턴스',
  super: 'super()로 부모 클래스의 메서드를 사용해요.',
  yield: '제너레이터에서 값을 순서대로 돌려줘요.',
  async: '비동기 함수 또는 문장을 선언해요.',
  await: '비동기 결과를 기다려요.',
  from: '모듈에서 이름을 선택해요.',
  as: 'each, repeat에서 사용할 이름이나 모듈의 별칭을 지정해요.',
  with: '사용한 자원을 블록 끝에서 정리해요.',
  global: '전역 이름에 대입해요.',
  nonlocal: '바깥 함수의 이름에 대입해요.',
  del: '항목이나 변수를 지워요.',
  finally: '예외 발생 여부와 관계없이 정리해요.',
  match: '패턴에 따라 분기해요.',
  case: '일치하는 모양을 지정해요.',
  default: '일치하는 경우가 없을 때 실행해요.',
  assert: '조건이 거짓이면 오류를 발생시켜요.',
  lambda: 'lambda(x): x * 2',
});
Object.assign(functions, {
  floorDiv: '나눈 결과를 내림해요. //는 주석이에요.',
  len: '길이',
  sum: '합계',
  sorted: '정렬된 목록',
  zip: '두 목록을 함께 순회',
  enumerate: '인덱스와 값',
  range: '마지막 값을 포함하지 않는 연속 정수',
  set: '집합',
  tuple: '튜플',
  int: '정수',
  float: '실수',
  str: '문자열',
  list: '목록',
  bool: '참과 거짓',
  dict: '사전',
  open: '파일 열기',
  isinstance: '타입 검사',
});
Object.assign(modules, {
  asyncio: {
    sleep: '지정한 초 동안 양보해요.',
    gather: '여러 작업의 결과를 기다려요.',
    run: '비동기 함수 실행',
    to_thread: '스레드에서 실행',
  },
  sqlite3: { connect: 'SQLite 데이터베이스에 연결해요.' },
  re: { findall: '일치하는 문자열 찾기', sub: '치환', search: '정규식 검색' },
});
const descriptions = Object.assign({}, keywords, functions, methods, ...Object.values(modules));
const fields = ['params', 'query', 'method', 'path', 'body', 'text', 'headers'];
const language = { language: 'caiman' };
const key = (d) => d.uri.toString();
const cfg = () => vscode.workspace.getConfiguration('caiman');
const current = () => vscode.window.activeTextEditor?.document;
const isCai = (d) => d?.languageId === 'caiman' && ['file', 'untitled'].includes(d.uri.scheme);
function env() {
  const python = cfg().get('pythonPath', '').trim();
  if (!python) return { ...process.env };
  if (!path.isAbsolute(python)) throw Error('caiman.pythonPath에 절대 경로를 지정하세요.');
  return { ...process.env, CAIMAN_PYTHON: python };
}
const signature = (s) =>
  s.Kind === 'class'
    ? 'class ' + s.Name
    : s.Kind === 'module'
      ? 'import ' + s.Name
      : s.Kind === 'route'
        ? s.Name
        : s.Name + '(' + s.Arg + ')';
const definitions = new Map(),
  timers = new Map(),
  jobs = new Map(),
  running = new Set();

function executable(context) {
  const override = cfg().get('executablePath', '').trim();
  if (override && !path.isAbsolute(override))
    throw new Error('caiman.executablePath에 절대 경로를 지정해 주세요.');
  const exe = override || (process.platform !== 'win32' ? context.asAbsolutePath('bin/caiman') : '');
  if (!exe) throw new Error('설정에서 caiman.executablePath를 지정해 주세요.');
  fs.accessSync(exe, fs.constants.X_OK);
  return exe;
}
function cancel(doc) {
  const id = key(doc);
  clearTimeout(timers.get(id));
  timers.delete(id);
  const child = jobs.get(id);
  jobs.delete(id);
  if (child) child.kill();
}
function fromError(doc, problem) {
  const external = problem.File && path.normalize(problem.File) !== path.normalize(doc.fileName);
  let line = Math.min(doc.lineCount - 1, Math.max(0, problem.Line - 1));
  if (external) {
    const imports = doc.getText().split('\n');
    line = Math.max(
      0,
      imports.findIndex((s) => /^\s*(import|from)\s+/.test(s) && s.includes(path.basename(problem.File))),
    );
  }
  const text = doc.lineAt(line).text;
  // Interpreter columns count code points, editor offsets use UTF-16 units.
  const start = external ? 0 : [...text].slice(0, Math.max(0, problem.Column - 1)).join('').length;
  const end = external
    ? text.length
    : Math.min(text.length, start + (text.codePointAt(start) > 65535 ? 2 : 1));
  const range = new vscode.Range(line, start, line, end);
  const message =
    (external ? path.basename(problem.File) + ' ' + problem.Line + '줄 · ' : '') + problem.Message;
  const diagnostic = new vscode.Diagnostic(range, message, vscode.DiagnosticSeverity.Error);
  diagnostic.source = 'Caiman';
  if (external) {
    const pos = new vscode.Position(Math.max(0, problem.Line - 1), 0);
    diagnostic.relatedInformation = [
      new vscode.DiagnosticRelatedInformation(
        new vscode.Location(vscode.Uri.file(problem.File), pos),
        problem.Message,
      ),
    ];
  }
  return diagnostic;
}
function activate(context) {
  const add = (x) => context.subscriptions.push(x);
  const diagnostics = vscode.languages.createDiagnosticCollection('caiman');
  add(diagnostics);
  const onError = (err) => vscode.window.showErrorMessage('Caiman · ' + err.message);
  function check(doc, manual = false) {
    if (!isCai(doc) || !vscode.workspace.isTrusted) return;
    const id = key(doc),
      version = doc.version;
    const currentJob = jobs.get(id);
    if (currentJob && currentJob.version === version) {
      if (manual) currentJob.manual = true;
      return currentJob.promise;
    }
    cancel(doc);
    if (!manual && !cfg().get('diagnostics', true)) {
      diagnostics.delete(doc.uri);
      return;
    }
    let exe;
    try {
      exe = executable(context);
      env();
    } catch (err) {
      if (manual) onError(err);
      return;
    }
    const file = doc.isUntitled
      ? path.join(
          vscode.workspace.workspaceFolders?.[0]?.uri.fsPath || context.extensionPath,
          doc.fileName + '.cai',
        )
      : doc.fileName;
    const contents = doc.getText();
    if (Buffer.byteLength(contents) > 4194304) {
      diagnostics.set(doc.uri, [
        new vscode.Diagnostic(new vscode.Range(0, 0, 0, 1), '코드 파일은 4 MiB까지 읽을 수 있어요.'),
      ]);
      return;
    }
    const promise = new Promise((resolve) => {
      const child = execFile(
        exe,
        ['check', '--stdin', file],
        { env: env(), timeout: 9000, maxBuffer: 8 * 1024 * 1024, windowsHide: true },
        (err, stdout) => {
          try {
            if (jobs.get(id) !== child || doc.isClosed || version !== doc.version) return;
            jobs.delete(id);
            if (err) throw err;
            const { Problem, Symbols } = JSON.parse(stdout);
            if (Symbols) definitions.set(id, Symbols);
            if (!Problem && !Symbols) definitions.delete(id);
            if (Problem && doc.isUntitled && Problem.File === file) Problem.File = doc.fileName;
            diagnostics.set(doc.uri, Problem ? [fromError(doc, Problem)] : []);
            if (child.manual && !Problem)
              vscode.window.setStatusBarMessage('$(check) Caiman 검사 통과', 3000);
          } catch (e) {
            if (child.manual) onError(e);
          } finally {
            resolve();
          }
        },
      );
      child.version = version;
      child.manual = manual;
      jobs.set(id, child);
      child.stdin.on('error', () => {}); // the checker may close early after cancellation
      child.stdin.end(contents);
    });
    if (jobs.has(id)) jobs.get(id).promise = promise;
    return promise;
  }
  function schedule(doc) {
    if (!isCai(doc)) return;
    cancel(doc);
    timers.set(
      key(doc),
      setTimeout(() => check(doc), 240),
    );
  }
  function refresh() {
    for (const doc of vscode.workspace.textDocuments) schedule(doc);
  }
  add(vscode.workspace.onDidOpenTextDocument(schedule));
  add(
    vscode.workspace.onDidChangeTextDocument((e) => {
      if (e.contentChanges.length) schedule(e.document);
    }),
  );
  add(
    vscode.workspace.onDidSaveTextDocument((doc) => {
      if (isCai(doc)) refresh();
    }),
  );
  add(
    vscode.workspace.onDidCloseTextDocument((doc) => {
      cancel(doc);
      definitions.delete(key(doc));
      diagnostics.delete(doc.uri);
    }),
  );
  add(
    vscode.workspace.onDidChangeConfiguration((e) => {
      if (e.affectsConfiguration('caiman')) refresh();
    }),
  );
  add(vscode.workspace.onDidGrantWorkspaceTrust(refresh));
  refresh();
  const lookup = (doc, word) => (definitions.get(key(doc)) || []).find((s) => s.Name === word);
  add(
    vscode.languages.registerCompletionItemProvider(
      language,
      {
        provideCompletionItems(doc, pos) {
          const before = doc.lineAt(pos).text.slice(0, pos.character);
          const K = vscode.CompletionItemKind;
          if (/\breq\.\w*$/.test(before))
            return fields.map((name) => new vscode.CompletionItem(name, K.Field));
          const member = before.match(/([\p{L}\p{M}_0-9]*)\.\w*$/u);
          const items = [];
          const addWord = (name, detail, kind) => {
            const item = new vscode.CompletionItem(name, kind);
            item.detail = 'Caiman · ' + detail;
            items.push(item);
          };
          if (member) {
            const set = Object.hasOwn(modules, member[1]) ? modules[member[1]] : methods;
            for (const sym of definitions.get(key(doc)) || [])
              if (sym.Kind === 'method') addWord(sym.Name, signature(sym), K.Method);
            for (const [name, detail] of Object.entries(set))
              addWord(name, detail, name === 'length' ? K.Property : K.Method);
          } else {
            for (const [name, detail] of Object.entries(keywords)) addWord(name, detail, K.Keyword);
            for (const [name, detail] of Object.entries(functions)) addWord(name, detail, K.Function);
            for (const name of Object.keys(modules)) addWord(name, '기본 모듈', K.Module);
            for (const s of definitions.get(key(doc)) || [])
              if (s.Kind !== 'route' && s.Kind !== 'method')
                addWord(
                  s.Name,
                  signature(s),
                  s.Kind === 'class' ? K.Class : s.Kind === 'module' ? K.Module : K.Function,
                );
          }
          return items;
        },
      },
      '.',
    ),
  );
  add(
    vscode.languages.registerHoverProvider(language, {
      provideHover(doc, pos) {
        const range = doc.getWordRangeAtPosition(pos);
        if (!range) return;
        const word = doc.getText(range),
          sym = lookup(doc, word);
        const detail = Object.hasOwn(descriptions, word) ? descriptions[word] : null;
        if (sym) return new vscode.Hover({ language: 'caiman', value: signature(sym) }, range);
        if (detail) return new vscode.Hover(detail, range);
      },
    }),
  );
  add(
    vscode.languages.registerDefinitionProvider(language, {
      provideDefinition(doc, pos) {
        const range = doc.getWordRangeAtPosition(pos);
        const symbol = range && lookup(doc, doc.getText(range));
        if (symbol)
          return new vscode.Location(
            vscode.Uri.file(symbol.File),
            new vscode.Position(symbol.Line - 1, 0),
          );
      },
    }),
  );
  const updateRunning = () =>
    vscode.commands.executeCommand('setContext', 'caiman.running', running.size > 0);
  const prior = new Map();
  add(
    vscode.window.onDidCloseTerminal((term) => {
      for (const [key, value] of prior) if (value === term) prior.delete(key);
    }),
  );
  async function run(askArgs, action = '') {
    if (!vscode.workspace.isTrusted) return;
    let doc = current();
    if (!isCai(doc)) return;
    if (doc.isDirty || doc.isUntitled) {
      if (!(await doc.save())) return;
      if (doc.isUntitled) doc = current();
    }
    if (!isCai(doc) || doc.uri.scheme !== 'file') return;
    const exe = executable(context),
      file = doc.fileName;
    const args = [];
    if (askArgs) {
      const raw = await vscode.window.showInputBox({
        title: 'Caiman · 명령줄 인자',
        prompt: '공백으로 나누고 공백이 들어간 값은 따옴표로 감싸세요.',
        placeHolder: 'orders.json --pretty',
      });
      if (raw === undefined) return;
      for (const m of raw.matchAll(/"([^"]*)"|'([^']*)'|([^\s]+)/g)) args.push(m[1] ?? m[2] ?? m[3]);
    }
    const options = { env: env() };
    if (action) {
      const folder = vscode.workspace.getWorkspaceFolder(doc.uri);
      options.cwd = folder?.uri.fsPath || path.dirname(file);
      options.arguments = [action];
      options.label = action;
      if (action === 'test' && /(^test_|_test\.cai$)/.test(path.basename(file)))
        options.arguments.push(file);
      if (action === 'add') {
        const pkg = await vscode.window.showInputBox({
          title: '프로젝트 .venv에 패키지 설치',
          prompt: options.cwd,
          placeHolder: 'numpy pandas',
          validateInput: (s) =>
            s
              .trim()
              .split(/\s+/)
              .every((v) => /^[a-z0-9_][a-z0-9._-]*(?:==[a-z0-9._+-]+)?$/i.test(v))
              ? null
              : '패키지 이름 또는 package==1.0 형식으로 입력하세요.',
        });
        if (!pkg) return;
        options.arguments.push(...pkg.trim().split(/\s+/));
      }
    }
    const priorKey = file + '#' + action;
    prior.get(priorKey)?.dispose();
    const execution = launch(
      exe,
      file,
      args,
      () => {
        running.delete(execution);
        if (vscode.window.terminals.includes(execution.terminal)) prior.set(priorKey, execution.terminal);
        updateRunning();
      },
      options,
    );
    running.add(execution);
    updateRunning();
    return true;
  }
  function command(id, action) {
    add(
      vscode.commands.registerCommand('caiman.' + id, async () => {
        try {
          return await action();
        } catch (err) {
          onError(err);
        }
      }),
    );
  }
  require('./ai').install(vscode, context, {
    command,
    isCai,
    reference: () => fs.readFileSync(context.asAbsolutePath('AI.md'), 'utf8'),
    check(doc, text) {
      const file = doc.isUntitled
        ? path.join(vscode.workspace.workspaceFolders?.[0]?.uri.fsPath || context.extensionPath, 'untitled.cai')
        : doc.fileName;
      return new Promise((resolve, reject) => {
        const child = execFile(
          executable(context),
          ['check', '--stdin', file],
          { env: env(), timeout: 9500, maxBuffer: 10 * 1024 * 1024, windowsHide: true },
          (err, stdout) => {
            if (err) return reject(new Error('제안의 문법 검사를 완료하지 못했어요.'));
            try {
              const result = JSON.parse(stdout);
              if (!Object.hasOwn(result, 'Problem')) throw new Error('검사기 응답을 확인해 주세요.');
              resolve(result.Problem);
            } catch (failure) {
              reject(failure);
            }
          },
        );
        child.stdin.on('error', () => {});
        child.stdin.end(text);
      });
    },
  });
  add(
    vscode.languages.registerDocumentFormattingEditProvider(language, {
      provideDocumentFormattingEdits(doc, options, cancel) {
        if (!vscode.workspace.isTrusted || !isCai(doc)) return [];
        const exe = executable(context),
          src = doc.getText();
        return new Promise((resolve, reject) => {
          const child = execFile(
            exe,
            ['fmt', '-'],
            { env: env(), timeout: 9500, maxBuffer: 10 * 1024 * 1024, windowsHide: true },
            (err, stdout, stderr) => {
              listener.dispose();
              if (cancel.isCancellationRequested) return resolve([]);
              if (err) return reject(new Error(stderr || err.message));
              if (stdout === src) return resolve([]);
              resolve([
                vscode.TextEdit.replace(
                  new vscode.Range(doc.positionAt(0), doc.positionAt(src.length)),
                  stdout,
                ),
              ]);
            },
          );
          const listener = cancel.onCancellationRequested(() => child.kill());
          child.stdin.on('error', () => {});
          child.stdin.end(src);
        });
      },
    }),
  );
  add(
    vscode.languages.registerDocumentSymbolProvider(language, {
      async provideDocumentSymbols(doc) {
        if (!definitions.has(key(doc))) await check(doc);
        return (definitions.get(key(doc)) || [])
          .filter(
            (s) => path.normalize(s.File) === path.normalize(doc.fileName) && s.Line <= doc.lineCount,
          )
          .map((s) => {
            const range = doc.lineAt(s.Line - 1).range;
            const kind =
              {
                class: vscode.SymbolKind.Class,
                method: vscode.SymbolKind.Method,
                module: vscode.SymbolKind.Module,
                route: vscode.SymbolKind.Event,
              }[s.Kind] || vscode.SymbolKind.Function;
            return new vscode.DocumentSymbol(s.Name, s.Owner || s.Arg, kind, range, range);
          });
      },
    }),
  );
  add(
    vscode.debug.registerDebugConfigurationProvider('caiman', {
      resolveDebugConfiguration(folder, config) {
        if (!vscode.workspace.isTrusted) return undefined;
        if (!config.type && isCai(current()))
          Object.assign(config, {
            type: 'caiman',
            request: 'launch',
            name: 'Caiman · 현재 파일',
            program: current().fileName,
          });
        if (!config.program) return undefined;
        return config;
      },
    }),
  );
  add(
    vscode.debug.registerDebugAdapterDescriptorFactory('caiman', {
      createDebugAdapterDescriptor(session) {
        if (!vscode.workspace.isTrusted) throw Error('신뢰하는 폴더에서 디버깅할 수 있어요.');
        const program = session.configuration.program;
        if (!program || !path.isAbsolute(program) || !program.toLowerCase().endsWith('.cai'))
          throw Error('저장한 .cai 파일을 선택하세요.');
        return new vscode.DebugAdapterExecutable(executable(context), ['debug-adapter', program], {
          cwd: path.dirname(program),
          env: env(),
        });
      },
    }),
  );
  command('indentBlocks', async () => {
    const editor = vscode.window.activeTextEditor;
    if (!vscode.workspace.isTrusted || !editor || !isCai(editor.document)) return;
    const doc = editor.document;
    const source = doc.getText();
    const version = doc.version;
    const replacement = await new Promise((resolve, reject) => {
      const child = execFile(
        executable(context),
        ['fmt', '--indent', '-'],
        { env: env(), timeout: 9500, maxBuffer: 10 * 1024 * 1024, windowsHide: true },
        (err, stdout, stderr) => err ? reject(new Error(stderr || err.message)) : resolve(stdout),
      );
      child.stdin.on('error', () => {});
      child.stdin.end(source);
    });
    if (doc.isClosed || doc.version !== version || editor !== vscode.window.activeTextEditor) {
      throw new Error('편집 내용이 달라졌어요. 변환 명령을 다시 실행하세요.');
    }
    if (source.replace(/\r\n/g, '\n') === replacement.replace(/\r\n/g, '\n')) {
      vscode.window.setStatusBarMessage('변환할 중괄호 블록이 없어요.', 2600);
      return false;
    }
    const ok = await editor.edit(builder => {
      builder.replace(new vscode.Range(doc.positionAt(0), doc.positionAt(source.length)), replacement);
    });
    if (!ok) throw new Error('편집기에서 변경을 적용할 수 없어요.');
    vscode.window.setStatusBarMessage('중괄호 블록을 들여쓰기로 바꿨어요. 확인 후 저장하세요.', 4500);
    return true;
  });

  command('debug', async () => {
    if (!vscode.workspace.isTrusted) return;
    const doc = current();
    if (!isCai(doc)) return;
    if ((doc.isDirty || doc.isUntitled) && !(await doc.save())) return;
    const target = current();
    if (!target || target.uri.scheme !== 'file') return;
    return vscode.debug.startDebugging(vscode.workspace.getWorkspaceFolder(target.uri), {
      type: 'caiman',
      request: 'launch',
      name: 'Caiman · ' + path.basename(target.fileName),
      program: target.fileName,
      cwd: path.dirname(target.fileName),
    });
  });
  for (const action of ['test', 'doctor', 'venv', 'add']) command(action, () => run(false, action));

  command('check', () => check(current(), true));
  command('runFile', () => run(false));
  command('runWithArgs', () => run(true));
  command('stop', async () => {
    const tasks = [...running];
    if (!tasks.length) return;
    const task =
      tasks.length === 1
        ? tasks[0]
        : (
            await vscode.window.showQuickPick(
              tasks.map((t) => ({ label: path.basename(t.file), description: t.file, task: t })),
              { title: '중지할 카이만 프로그램' },
            )
          )?.task;
    task?.stop();
  });
  command('newFile', async () => {
    const doc = await vscode.workspace.openTextDocument({
      language: 'caiman',
      content: 'print("안녕, 카이만!")\n',
    });
    await vscode.window.showTextDocument(doc);
  });
}
function deactivate() {
  for (const timer of timers.values()) clearTimeout(timer);
  for (const child of jobs.values()) child.kill();
  for (const entry of running) entry.stop();
  timers.clear();
  jobs.clear();
  definitions.clear();
}
module.exports = { activate, deactivate };
