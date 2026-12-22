// Loads caiman.wasm. The interpreter can only reach what is passed in `imports` below.
const LANGS = ["en", "ko", "ja", "zh", "ru"];
const encoder = new TextEncoder(), decoder = new TextDecoder();

export async function loadCaiman(source, write = () => {}) {
  let memory;
  const text = (at, n) => decoder.decode(new Uint8Array(memory.buffer, at, n));
  const f = [Math.sin, Math.cos, Math.tan, Math.asin, Math.acos, Math.atan, Math.atan2, Math.log, Math.log2, Math.log10, Math.exp, Math.pow, (a, b) => a % b];
  const host = {
    write: (fd, at, n) => write(text(at, n), fd),
    digits(v, at) {
      const s = encoder.encode(v.toExponential());
      new Uint8Array(memory.buffer, at, s.length).set(s);
      return s.length;
    },
    parse: (at, n) => Number(text(at, n)),
    now: () => Date.now() / 1000,
    clock: () => performance.now() / 1000,
    math: (op, a, b) => f[op](a, b),
    seed: () => Math.random(),
    date(t, utc, at) {
      const d = new Date(t * 1000), g = utc ? "getUTC" : "get";
      new Int32Array(memory.buffer, at, 7).set([d[g + "FullYear"](), d[g + "Month"]() + 1, d[g + "Date"](), d[g + "Hours"](), d[g + "Minutes"](), d[g + "Seconds"](), d[g + "Day"]() || 7]);
    },
    fatal(at, n) { throw new Error(text(at, n)); },
  };
  const made = await WebAssembly.instantiate(source, { host });
  const x = (made.instance ?? made).exports;
  memory = x.memory;
  const put = s => {
    const b = encoder.encode(s), at = x.alloc(b.length);
    new Uint8Array(memory.buffer, at, b.length).set(b);
    return [at, b.length];
  };
  const lang = name => Math.max(0, LANGS.indexOf(name));
  const outcome = state => state === 2 ? { state: "input" } : state === 1 ? { state: "error", text: text(x.result(), x.size()) } : { state: "done", code: x.exitcode() };
  return {
    // request: {method, target, body} answers the first `serve` block
    run(code, language = "en", request = {}) {
      [request.method, request.target, request.body].forEach((s, i) => x.request(i, ...put(s ?? "")));
      return outcome(x.run(...put(code), lang(language)));
    },
    answer: line => outcome(x.answer(...put(line))),
    // null, or {start, end, message} with positions in UTF-16 units of the source
    check(code, language = "en") {
      if (!x.check(...put(code), lang(language))) return null;
      const [head, ...message] = text(x.result(), x.size()).split("\n"), [a, b] = head.split(" ").map(Number);
      const bytes = encoder.encode(code.replace(/^\uFEFF/, "").replace(/\r\n?/g, "\n")), before = decoder.decode(bytes.subarray(0, a));
      return { start: before.length, end: before.length + Math.max(1, decoder.decode(bytes.subarray(a, b)).length), message: message.join("\n") };
    },
    format: code => x.format(...put(code)) ? null : text(x.result(), x.size()),
  };
}
