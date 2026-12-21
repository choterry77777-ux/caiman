"use strict";
const $ = id => document.getElementById(id);
const examples = JSON.parse($("samples").textContent);
const mac = /Mac|iPad|iPhone/.test(navigator.platform);
const modifier = mac ? "⌘" : "Ctrl";
const code = $("code"), paint = $("paint"), screenEl = $("screen");
const play = $("play"), output = $("out"), problem = $("problem");
const initialSize = matchMedia("(max-width: 740px)").matches ? 15 : 17;
let fileName, baseline, savedName, currentSize = initialSize, leading;
let active = null, lastRun = null, lastState = null, locationError = null, toastTimer;
const shortcut = play.querySelector("kbd");
shortcut.textContent = modifier+" ↵";
$("shortcut").textContent = modifier+" + Enter";
$("saveShortcut").textContent = modifier+" + S";

function notify(message) {
  clearTimeout(toastTimer);
  $("notice").textContent = message;
  $("notice").hidden = false;
  toastTimer = setTimeout(() => { $("notice").hidden = true; }, 2200);
}
function state(key, message) {
  $("status").dataset.state = key;
  $("status").textContent = message;
}

// The textarea handles selection, IME input and undo. The layer behind it
// contains only escaped source text and our own syntax colour spans.
const scan = /(?:#|\/\/)[^\n]*|"(?:\\[^\n]|[^"\\\n])*"?|'(?:\\[^\n]|[^'\\\n])*'?|[\p{L}_][\p{L}\p{M}\p{Nd}_]*|[0-9]+(?:\.[0-9]+)?(?:[eE][+-]?\d+)?|\.\.|\+\+|--|\*\*|\?\?|\|\||&&|[|^:=!<>+\-*/%]=?|[^\n]/gu;
const words = new Set("pick when repeat until each where if else while for of break continue function return GET POST PUT PATCH DELETE HEAD OPTIONS import listen try catch throw exit finally assert as class extends this super async await from yield lambda with match case default nonlocal global del in is pass".split(" "));
const names = new Set("print input number string type env warn stdin response keys req args http json math fs int bool float dict range set list tuple str len sorted sum enumerate zip map filter open py".split(" "));
const safe = str => str.replace(/[&<>]/g, ch => ({"&":"&amp;","<":"&lt;",">":"&gt;"})[ch]);
function highlight() {
  const plain = code.value.length > 75000;
  code.classList.toggle("plain", plain);
  paint.hidden = plain;
  if (plain) return;
  paint.innerHTML = code.value.replace(scan, (s, offset, src) => {
    let style;
    if (s[0] === "#" || s.startsWith("//")) style = "com";
    else if (s[0] === '"' || s[0] === "'") style = "txt";
    else if (words.has(s)) style = "ky";
    else if (/^\d|^(true|false|null)$/.test(s)) style = "num";
    else if (names.has(s) || (/^[\p{L}_]/u.test(s) && src[offset+s.length] === "(")) style = "fn";
    else if (/^[|:?!^&=<>+.*%/-]/.test(s)) style = "op";
    return style ? '<span class="'+style+'">'+safe(s)+'</span>' : safe(s);
  }) + "\n";
}
let lineCount = 1, caretLine = 1;
function sync() {
  paint.scrollTop = code.scrollTop;
  paint.scrollLeft = code.scrollLeft;
  const start = Math.max(0, Math.floor(code.scrollTop / leading));
  const count = Math.ceil(code.clientHeight / leading) + 1;
  let nums = "";
  for (let i=start+1;i<=Math.min(start+count,lineCount);i++) nums+=i+"\n";
  $("numbers").textContent = nums;
  $("numbers").style.top = (start*leading-code.scrollTop)+"px";
  const line = locationError ? locationError.line : caretLine;
  $("cursorLine").style.transform = "translateY("+((line-1)*leading-code.scrollTop)+"px)";
  $("cursorLine").style.top = "var(--pad)";
  $("cursorLine").classList.toggle("bad", !!locationError);
}
function cursor() {
  const end = code.selectionDirection==="backward" ? code.selectionStart : code.selectionEnd;
  const left = code.value.slice(0,end);
  caretLine = left.split("\n").length;
  const column = [...left.slice(left.lastIndexOf("\n")+1)].length + 1;
  $("position").textContent = caretLine+"줄 "+column+"칸";
  sync();
}
function layout() {
  const digits = String(lineCount).length;
  const gutter = Math.ceil(digits*(currentSize-3)*0.63)+17;
  $("rail").parentElement.style.gridTemplateColumns = "max(var(--gutter), "+gutter+"px) minmax(0,1fr)";
  paint.style.width = code.clientWidth+"px";
  paint.style.height = code.clientHeight+"px";
  cursor();
}
function resizeFont(value) {
  currentSize = Math.max(12,Math.min(value,26));
  leading = Math.round(currentSize*1.75);
  document.documentElement.style.setProperty("--size",currentSize+"px");
  document.documentElement.style.setProperty("--leading",leading+"px");
  $("size").textContent = currentSize+"px";
  $("smaller").disabled = currentSize===12;
  $("larger").disabled = currentSize===26;
  layout();
}
function changed() { return code.value!==baseline || savedName!==fileName; }
function updateName() {
  $("filename").textContent = fileName;
  $("dirty").hidden = !changed();
  document.title = (changed()?"• ":"")+fileName+" · 카이만";
}
function edited() {
  lineCount = code.value.split("\n").length;

  if (lastRun!==null && !active) {
    if (lastRun!==code.value) {
      locationError = null;
      $("jump").hidden = true;
      state("idle","코드 변경됨");
    } else if (lastState) {
      state(lastState.key,lastState.message);
      locationError = lastState.location || null;
      $("jump").hidden = !locationError;
    }
  }
  updateName();
  highlight();
  layout();
}
code.addEventListener("input",edited);
code.addEventListener("scroll",sync);
document.addEventListener("selectionchange",() => { if (document.activeElement===code) cursor(); });
code.addEventListener("keyup",cursor);
code.addEventListener("click",cursor);
new ResizeObserver(layout).observe(code);
$("smaller").onclick = () => resizeFont(currentSize-1);
$("larger").onclick = () => resizeFont(currentSize+1);

function replaceSelection(text) {
  if (!document.execCommand("insertText",false,text)) {
    code.setRangeText(text,code.selectionStart,code.selectionEnd,"end");
    edited();
  }
}
code.addEventListener("keydown", e => {
  if (e.isComposing || e.keyCode===229 || e.ctrlKey || e.altKey || e.metaKey) return;
  const start = code.selectionStart, end = code.selectionEnd;
  const before = code.value.slice(0,start);
  const lineStart = before.lastIndexOf("\n")+1;
  const line = before.slice(lineStart);
  if (e.key==="Backspace" && start===end && /^ +$/.test(line)) {
    e.preventDefault();
    code.setSelectionRange(start-(line.length%4||4),end);
    replaceSelection("");
    return;
  }
  if (e.key==="Tab") {
    e.preventDefault();
    if (!e.shiftKey && start===end) {
      replaceSelection(" ".repeat(4-([...line].length%4)));
      return;
    }
    const text = code.value.slice(lineStart,end);
    const result = text.replace(/^(?!$)/gm, "    ");
    const unindent = text.replace(/^( {1,4}|\t)/gm,"");
    const next = e.shiftKey ? unindent : result;
    if (text===next) return;
    code.setSelectionRange(lineStart,end);
    replaceSelection(next);
    code.setSelectionRange(start===end?lineStart+next.length:lineStart,lineStart+next.length);
  } else if (e.key==="Enter" && !e.shiftKey) {
    const base = line.match(/^[ \t]*/)[0];
    const bracket = /[{[(]\s*$/.test(line);
    const opens = bracket || /^(?:[^"'#\/\r\n]|\/(?!\/)|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')+:\s*(?:(?:#|\/\/).*)?$/.test(line);
    if (!opens && !base) return;
    e.preventDefault();
    const extraLine = bracket && /^[}\])]/.test(code.value.slice(end));
    const text = "\n"+base+(opens?"    ":"");
    replaceSelection(text+(extraLine?"\n"+base:""));
    code.setSelectionRange(start+text.length,start+text.length);
    cursor();
  }
});

function menu(show) {
  $("choices").hidden = !show;
  $("examples").setAttribute("aria-expanded",String(show));
  for (const btn of $("choices").children) {
    btn.classList.toggle("selected",btn.dataset.file===fileName && code.value===examples[fileName]);
  }
}
$("examples").onclick = () => menu($("choices").hidden);
document.addEventListener("click",e=>{if(!e.target.closest(".picker"))menu(false);});
$("guide").onclick = () => $("help").showModal();
$("dismiss").onclick = () => $("help").close();
$("cancelName").onclick = () => $("naming").close();
$("rename").onclick = () => {
  $("basename").value = fileName.replace(/\.cai$/i,"");
  $("naming").showModal();
  $("basename").select();
};
function cleanName(name) {
  let base=name.trim().replace(/\.cai$/i,"").replace(/[\\/:*?"<>|\x00-\x1f]/g,"_").replace(/^\.+/,"").trim();
  return ([...base].slice(0,60).join("") || "main")+".cai";
}
$("naming").querySelector("form").onsubmit = e => {
  e.preventDefault();
  fileName=cleanName($("basename").value);
  updateName();
  $("naming").close();
};
function loadFile(name, text) {
  if (changed() && fileName && !confirm("저장하지 않은 변경을 버리고 새 코드를 열까요?")) return false;
  if (active) stop();
  clearScreen();
  savedName = fileName = cleanName(name);
  code.value = text;
  baseline = code.value;
  code.setSelectionRange(0,0);
  code.scrollTop = code.scrollLeft = 0;
  config(fileName);
  edited();
  return true;
}
$("choices").onclick = e => {
  const button = e.target.closest("button");
  if (!button) return;
  menu(false);
  const name = button.dataset.file;
  if (loadFile(name,examples[name])) run();
};
$("newFile").onclick = () => { if(loadFile("main.cai","")) code.focus(); };
$("openFile").onclick = () => $("upload").click();
$("upload").onchange = async e => {
  const file = e.target.files[0];
  e.target.value = "";
  if (!file) return;
  if (file.size>4194304) {notify("4 MiB 이하의 파일을 열어 주세요.");return;}
  try {
    const text=new TextDecoder("utf-8",{fatal:true}).decode(await file.arrayBuffer());
    loadFile(file.name.replace(/\.txt$/i,""),text);
  } catch {notify("UTF-8로 저장한 코드 파일을 열어 주세요.");}
};
function save() {
  const url=URL.createObjectURL(new Blob([code.value],{type:"text/plain;charset=utf-8"}));
  const a=document.createElement("a");
  a.href=url;
  a.download=fileName;
  document.body.append(a);
  a.click();
  a.remove();
  setTimeout(()=>URL.revokeObjectURL(url),10000);
  savedName=fileName;
  baseline=code.value;
  updateName();
  notify(fileName+" 다운로드 요청됨");
}
$("saveFile").onclick = save;
window.addEventListener("beforeunload",e=>{
  if (changed()) { e.preventDefault(); e.returnValue=""; }
});

// One worker per run lets Stop interrupt even a loop with no output.
const workerURL="data:text/javascript;charset=utf-8,"+encodeURIComponent($("worker").textContent);
const files=JSON.parse($("sources").textContent), lock=$("lock").textContent;
const blobs=JSON.parse($("assets").textContent);
for(const k of ["wasm","stdlib"]){
  const data=atob(blobs[k]), out=new Uint8Array(data.length);
  for(let i=0;i<out.length;i++)out[i]=data.charCodeAt(i);
  blobs[k]=out;
}
for(const k of ["api","module"])blobs[k]="data:text/javascript;base64,"+blobs[k];
$("assets").remove();
let timeout;
function bottom() { screenEl.scrollTop = screenEl.scrollHeight; }
function controls() {
  const busy=!!active;
  play.classList.toggle("busy",busy);
  play.querySelector("use").setAttribute("href",busy?"#stop":"#run");
  play.querySelector("span").textContent=busy?"중지":"실행";
  shortcut.textContent=busy?"Esc":modifier+" ↵";
  $("clearResult").disabled=busy;
  $("copyResult").disabled=!output.textContent && !problem.textContent;
}
function clearScreen() {
  output.replaceChildren();
  problem.textContent="";
  problem.hidden=$("jump").hidden=$("entry").hidden=true;
  $("answer").value="";
  lastRun=lastState=locationError=null;
  state("idle","실행 대기");
  controls();
  sync();
}
function finish(key,message) {
  clearTimeout(timeout);
  if (active) active.terminate();
  active=null;
  $("entry").hidden=true;
  lastState={key,message};
  if (lastRun!==code.value) state("idle","코드 변경됨");
  else state(key,message);
  controls();
}
function stop() {finish("idle","실행 중지");}
function showError(message,line,column) {
  finish("error","오류 발생");
  problem.hidden=false;
  problem.textContent=message;
  if (line && lastRun===code.value) {
    locationError={line,column};
    lastState.location=locationError;
    $("jump").textContent=line+"줄로 이동 ↗";
    $("jump").hidden=false;
    sync();
  }
  controls();
  screenEl.scrollTop = Math.max(0,problem.offsetTop-20);
}
$("jump").onclick = () => {
  if (!locationError) return;
  const {line,column}=locationError;
  const lines=code.value.split("\n");
  const prefix=lines.slice(0,line-1).join("\n");
  const offset=prefix.length+(line>1?1:0)+[...lines[line-1]||""].slice(0,column-1).join("").length;
  code.focus();
  code.setSelectionRange(offset,offset);
  code.scrollTop=Math.max(0,(line-1)*leading-code.clientHeight/3);
  cursor();
};

function requestType() {
  $("bodyField").hidden=["GET","HEAD"].includes($("method").value);
}
$("method").onchange=requestType;
function updateMode() {
  const http=/^\s*listen\s*\(/m.test(code.value);
  const switched=$("httpFields").hidden===http;
  $("httpFields").hidden=!http;
  $("cliFields").hidden=http;
  $("inputTitle").textContent=http?"HTTP 요청 테스트":"CLI 입력";
  $("inputHint").textContent=http?"브라우저 내부 실행":"인자와 표준 입력";
  if (switched) $("inputs").open=http;
}
function config(name) {
  const isReport=name==="report.cai";
  const isAPI=name==="api.cai";
  $("arguments").value=isReport?"orders.json --pretty":"";
  $("stdin").value=name==="words.cai"?"카이만으로 단어 수 세기":"";
  $("method").value=(isAPI||name==="echo.cai")?"POST":"GET";
  $("target").value=isAPI?"/summary":name==="echo.cai"?"/double":"/";
  $("payload").value=isAPI?examples["orders.json"]:'{"n": 21}';
  requestType();
  updateMode();
  $("inputs").open=isReport||name==="words.cai"||!$("httpFields").hidden;
}
function options() {
  const args=[];
  const entry=$("arguments").value;
  for (const m of entry.matchAll(/"([^"]*)"|'([^']*)'|([^\s]+)/g)) args.push(m[1]??m[2]??m[3]);
  return {args,files:examples,stdin:$("stdin").value,method:$("method").value,
    target:$("target").value.trim()||"/",body:$("bodyField").hidden?"":$("payload").value};
}
code.addEventListener("input",updateMode);

function run() {
  if (active) return;
  clearScreen();
  lastRun=code.value;
  state("busy","실행 중");
  timeout=setTimeout(()=>showError("브라우저 실행 시간 한도에 도달했어요."),20000);
  try {
    const worker=new Worker(workerURL,{type:"module"});
    active=worker;
    controls();
    worker.onerror=e=>{
      if (active===worker) showError("실행기를 시작할 수 없어요. 파일을 최신 브라우저에서 다시 열어 주세요.\n"+e.message);
    };
    worker.onmessage=({data})=>{
      if (active!==worker) return;
      switch (data.kind) {
        case "write":
          output.append(document.createTextNode(data.text));
          bottom();
          break;
        case "read":
          clearTimeout(timeout);
          $("entry").hidden=false;
          $("answer").value="";
          state("busy","입력 대기");
          bottom();
          $("answer").focus();
          break;
        case "done":
          if(data.text!=="0") finish("error","종료 코드 "+data.text);
          else finish("done",output.textContent ? "실행 완료" : "실행 완료 · 출력 없음");
          bottom();
          break;
        case "error":showError(data.text,data.line,data.column);break;
      }
    };
    worker.postMessage({kind:"run",code:lastRun,name:fileName,options:options(),blobs,files,lock});
  } catch (e) {showError("브라우저가 실행기를 열 수 없어요.\n"+e.message);}
}
$("entry").onsubmit = e => {
  e.preventDefault();
  if (!active || $("entry").hidden) return;
  const line=$("answer").value;
  const span=document.createElement("span");
  span.className="reply";
  span.textContent=line+"\n";
  output.append(span);
  $("entry").hidden=true;
  $("answer").value="";
  state("busy","실행 중");
  timeout=setTimeout(()=>showError("브라우저 실행 시간 한도에 도달했어요."),20000);
  active.postMessage({kind:"input",line});
  bottom();
};
$("answer").onkeydown = e => {
  if (e.key==="Enter" && (e.isComposing || e.keyCode===229)) e.preventDefault();
};
$("copyResult").onclick = async () => {
  const text=[output.textContent,problem.textContent].filter(Boolean).join("\n");
  try {
    await navigator.clipboard.writeText(text);
    notify("실행 결과를 복사했어요.");
  } catch {
    const area=document.createElement("textarea");
    area.value=text;
    area.style.cssText="position:fixed;top:0;opacity:0";
    document.body.append(area);
    area.select();
    const ok=document.execCommand("copy");
    area.remove();
    notify(ok?"실행 결과를 복사했어요.":"결과를 선택해 직접 복사해 주세요.");
  }
};
$("clearResult").onclick=clearScreen;
play.onclick = () => active ? stop() : run();
document.addEventListener("keydown",e=>{
  if (e.isComposing || e.keyCode===229 || document.querySelector("dialog[open]")) return;
  if (e.key==="Escape") {
    if (!$("choices").hidden) {menu(false);$("examples").focus();}
    else if (active) stop();
  } else if (e.metaKey||e.ctrlKey) {
    if (e.key==="Enter") {e.preventDefault();if(!active) run();}
    if (e.key.toLowerCase()==="s") {e.preventDefault();save();}
  }
});

resizeFont(initialSize);
loadFile("first.cai",examples["first.cai"]);
run();
