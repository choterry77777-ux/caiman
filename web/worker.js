"use strict";
// Every run uses a fresh worker, interpreter and memory-only filesystem.
// No user source is interpolated into JavaScript, Python or HTML.
const send=(kind,text="",line=0,column=0)=>postMessage({kind,text,line,column});
let accept;
self.caimanWrite=text=>send("write",text);
self.caimanRead=()=>new Promise(resolve=>{accept=resolve;send("read");});
self.caimanEvent=send;

async function start(data) {
  const blobs=data.blobs, files=data.files;
  // Dynamic imports and all CPython resources are generated from this HTML file.
  // A private URL prefix exists solely for resolving Pyodide's built-in filenames.
  const prefix="https://caiman.invalid/runtime/";

  self.fetch=async input=>{
    const path=typeof input==="string"?input:input.url||String(input);
    if(path===prefix+"pyodide.asm.wasm")return new Response(blobs.wasm,{headers:{"Content-Type":"application/wasm"}});
    if(path===prefix+"python_stdlib.zip")return new Response(blobs.stdlib,{headers:{"Content-Type":"application/zip"}});
    throw Error("브라우저 편집기는 외부 네트워크에 연결하지 않아요.");
  };
  const [{loadPyodide},{default:createPyodideModule}]=await Promise.all([import(blobs.api),import(blobs.module)]);
  const py=await loadPyodide({
    indexURL:prefix,packageBaseUrl:prefix,lockFileContents:data.lock,
    stdLibURL:prefix+"python_stdlib.zip",createPyodideModule,
    stdout:t=>send("write",t+"\n"),stderr:t=>send("write",t+"\n")
  });
  py.FS.mkdirTree("/home/pyodide/caiman_lang");
  py.FS.mkdirTree("/home/pyodide/examples");
  py.FS.chdir("/home/pyodide");
  for(const [k,v] of Object.entries(files)){
    if(k.endsWith(".py") && k!=="runner.py")py.FS.writeFile("caiman_lang/"+k,v);
  }
  py.runPython(files["runner.py"]);
  const runner=py.globals.get("run_caiman");
  const answers=[];
  const config=JSON.stringify({...data.options,files:undefined});
  try{
    for(;;){
      for(const [name,text] of Object.entries(data.options.files)){
        py.FS.writeFile(name,text);
        py.FS.writeFile("examples/"+name,text);
      }
      const result=await runner(data.code,data.name,config,JSON.stringify(answers),!!WebAssembly.Suspending);
      if(result!=="need")break;
      answers.push(await self.caimanRead());
      if(answers.length>100)throw Error("이 브라우저에서 반복 입력은 100번까지 가능해요.");
    }
  }finally{runner.destroy();}
}
self.onmessage=async({data})=>{
  if(data.kind==="input"){
    const resolve=accept;accept=null;
    if(resolve)resolve(data.line);
    return;
  }
  try{await start(data);}
  catch(e){send("error",String(e?.message||e).slice(-1600));}
};
