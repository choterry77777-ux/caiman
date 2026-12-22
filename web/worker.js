// Runs one program for the website and for the single-file editor. A worker is used once.
// The build puts wasm/caiman.mjs, which defines loadCaiman, above this code.
self.onmessage = async event => {
  self.onmessage = null;
  const { wasm, code, language, request, limit = 65536 } = event.data, pipe = event.ports[0];
  const post = pipe.postMessage.bind(pipe), encoder = new TextEncoder();
  // A program can only reach the interpreter. As a second barrier, take away what the worker itself could use.
  for (const key of ["Worker", "SharedWorker", "BroadcastChannel", "WebSocket", "WebTransport", "XMLHttpRequest", "EventSource", "RTCPeerConnection", "indexedDB", "caches", "postMessage", "fetch", "importScripts", "WebSocketStream"])
    try { Object.defineProperty(globalThis, key, { value: undefined, writable: false, configurable: false }); } catch {}

  const full = new Error("output limit");
  let waiting = "", bytes = 0, messages = 0, sent = 0;
  const flush = () => {
    if (!waiting) return;
    post({ kind: "write", text: waiting });
    waiting = ""; messages++; sent = performance.now();
  };
  // The first lines go out at once. After that, small pieces travel together.
  const write = text => {
    bytes += encoder.encode(text).length;
    if (bytes > limit) throw full;
    waiting += text;
    if (messages < 200 || waiting.length > 2000 || performance.now() - sent > 50) flush();
  };
  let next;
  pipe.onmessage = m => { if (next && typeof m.data === "string") { const f = next; next = null; f(m.data.slice(0, 4096)); } };

  let started = false;
  try {
    const caiman = await loadCaiman(wasm, write);
    started = true;
    post({ kind: "ready" });
    let step = caiman.run(code, language, request);
    while (step.state === "input") {
      flush();
      const line = new Promise(resolve => { next = resolve; });
      post({ kind: "input" });
      step = caiman.answer(await line);
    }
    flush();
    post(step.state === "error" ? { kind: "error", text: step.text } : { kind: "done", text: String(step.code) });
  } catch (error) {
    flush();
    if (error === full) post({ kind: "limit", text: "output" });
    else post({ kind: started ? "error" : "initError", text: String(error?.message || error).slice(0, 1000) });
  }
};
