// Drives a separate Chrome with an empty profile. Used by the browser tests.
import { spawn } from "node:child_process";
import { mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
const profile = mkdtempSync(join(tmpdir(), "caiman-chrome-"));
const chrome = spawn(process.env.CHROME ?? "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + profile, "--no-first-run", "--disable-extensions", "--use-mock-keychain", "--password-store=basic", "--disable-background-timer-throttling", "--disable-renderer-backgrounding", "--disable-backgrounding-occluded-windows", "--disable-background-networking", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
const address = await new Promise((resolve, reject) => {
  let text = "";
  chrome.stderr.on("data", d => { text += d; const m = /ws:\/\/\S+/.exec(text); if (m) resolve(m[0]); });
  setTimeout(() => reject(new Error("Chrome did not start")), 15000).unref();
});
const socket = new WebSocket(address), waiting = new Map(), listeners = [];
await new Promise(r => socket.addEventListener("open", r));
let id = 0, bad = 0, count = 0;
socket.addEventListener("message", ({ data }) => {
  const m = JSON.parse(data);
  if (m.id) { const { resolve, reject } = waiting.get(m.id); waiting.delete(m.id); m.error ? reject(new Error(m.error.message)) : resolve(m.result); }
  else for (const f of listeners) f(m);
});
const send = (method, params = {}, sessionId) => new Promise((resolve, reject) => { waiting.set(++id, { resolve, reject }); socket.send(JSON.stringify({ id, method, params, sessionId })); });
export const sleep = ms => new Promise(r => setTimeout(r, ms));
export const check = (name, ok, got) => { count++; if (!ok) { bad++; console.log("FAIL " + name + (got === undefined ? "" : "\n     " + JSON.stringify(got).slice(0, 600))); } };

export async function tab(base, shots, width = 1280, height = 900) {
  const { browserContextId } = await send("Target.createBrowserContext");
  const { targetId } = await send("Target.createTarget", { url: "about:blank", browserContextId });
  const { sessionId } = await send("Target.attachToTarget", { targetId, flatten: true });
  const call = (m, p) => send(m, p, sessionId), problems = [];
  listeners.push(m => {
    if (m.sessionId !== sessionId) return;
    if (m.method === "Runtime.exceptionThrown") problems.push(m.params.exceptionDetails.exception?.description ?? m.params.exceptionDetails.text);
    if (m.method === "Log.entryAdded" && m.params.entry.level === "error" && !/favicon/.test(m.params.entry.url ?? "")) problems.push(m.params.entry.text + " " + (m.params.entry.url ?? ""));
  });
  await Promise.all(["Page.enable", "Runtime.enable", "Log.enable"].map(m => call(m)));
  await call("Emulation.setDeviceMetricsOverride", { width, height, deviceScaleFactor: 1, mobile: width < 700 });
  const run = async code => {
    const r = await call("Runtime.evaluate", { expression: `(async () => { ${code} })()`, awaitPromise: true, returnByValue: true });
    if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description ?? "page error");
    return r.result.value;
  };
  const until = async (what, code, ms = 12000) => {
    for (const end = Date.now() + ms; Date.now() < end; await sleep(40)) if (await run("return " + code).catch(() => false)) return true;
    check("waited for " + what, false, await run("return [document.getElementById('state')?.textContent, document.getElementById('output')?.textContent]")); return false;
  };
  return {
    problems, run, until,
    async open(path, ready = "document.readyState === 'complete' && (!document.getElementById('run') || !document.getElementById('run').disabled)") {
      await call("Page.navigate", { url: base + path }); await sleep(60); await until(path, ready);
    },
    key: async (key, code = key, n = 0, modifiers = 0) => { for (const type of ["keyDown", "keyUp"]) await call("Input.dispatchKeyEvent", { type, key, code, windowsVirtualKeyCode: n, modifiers, ...(key === "Enter" && type === "keyDown" && !modifiers ? { text: "\r" } : {}) }); },
    type: async text => { for (const c of text) await call("Input.dispatchKeyEvent", { type: "char", text: c }); },
    shot: async (name, full) => { if (shots) writeFileSync(join(shots, name + ".png"), Buffer.from((await call("Page.captureScreenshot", { captureBeyondViewport: !!full, ...(full ? { clip: { x: 0, y: 0, width, height: Math.min(4000, await run("return document.documentElement.scrollHeight")), scale: 1 } } : {}) })).data, "base64")); },
    size: (w, h) => call("Emulation.setDeviceMetricsOverride", { width: w, height: h, deviceScaleFactor: 1, mobile: w < 700 }),
  };
}

export async function finish() {
  await send("Browser.close").catch(() => {});
  await new Promise(r => { chrome.on("exit", r); setTimeout(r, 3000); });
  rmSync(profile, { recursive: true, force: true, maxRetries: 5 });
  console.log(bad ? `${bad} of ${count} failed` : `all ${count} browser checks passed`);
  process.exit(bad ? 1 : 0);
}
