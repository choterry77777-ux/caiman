"""Checks the HTTP server and the command line. Usage: python3 tests/server_test.py ./caiman"""
import atexit, http.client, json, os, re, socket, subprocess, sys, tempfile, threading, time

BIN = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else "./caiman")
ENV = {**os.environ, "CAIMAN_LANG": "en"}
APP = r'''
let items = [{id: 1, name: "pen"}]
serve 0
    GET "/" => "<!doctype html><h1>Hi</h1>"
    GET "/hello/:name" => {hello: req.params.name, q: req.query}
    GET "/items/:id"
        let item = items.find(i => i.id == number(req.params.id))
        when item == null => give reply(404, {error: "missing"})
        give item
    end
    POST "/items"
        let item = {id: count(items) + 1, name: req.body.name}
        items.add(item)
        give reply(201, item, {Location: "/items/{item.id}"})
    end
    POST "/echo" => reply(200, req.body, {"X-Type": req.headers["content-type"] ?? "none"})
    DELETE "/items/:id" => null
    GET "/files/*" => req.params.rest
    GET "/bad" => 1 / 0
    GET "/inject" => reply(200, "x", {"X-A": "a\r\nX-B: b"})
    GET "/quit" => exit(7)
end
'''
fails = 0
def check(name, got, want):
    global fails
    if got != want:
        fails += 1
        print(f"FAIL {name}\n  got  {got!r}\n  want {want!r}")

d = tempfile.mkdtemp()
app = os.path.join(d, "app.cai")
open(app, "w").write(APP)
srv = subprocess.Popen([BIN, app], stderr=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=ENV)
atexit.register(srv.kill)
port = int(re.search(r":(\d+) ", srv.stderr.readline())[1])

def req(method, path, body=None, headers={}):
    c = http.client.HTTPConnection("127.0.0.1", port, timeout=5)
    c.request(method, path, body.encode() if body else body, headers)
    r = c.getresponse()
    data = r.read().decode()
    c.close()
    return r.status, data, r

def raw(data, wait=True):
    s = socket.create_connection(("127.0.0.1", port), 5)
    s.sendall(data)
    s.settimeout(3)
    out = b""
    try:
        while wait and (b := s.recv(65536)): out += b
    except TimeoutError: pass
    s.close()
    return out.decode(errors="replace")

s, b, r = req("GET", "/")
check("html", (s, b, r.getheader("content-type")), (200, "<!doctype html><h1>Hi</h1>", "text/html; charset=utf-8"))
check("params", json.loads(req("GET", "/hello/%ED%95%9C%EA%B8%80?a=1&b=x+y&c")[1]), {"hello": "한글", "q": {"a": "1", "b": "x y", "c": ""}})
check("found", req("GET", "/items/1")[:2], (200, '{"id":1,"name":"pen"}'))
check("missing", req("GET", "/items/9")[:2], (404, '{"error":"missing"}'))
s, b, r = req("POST", "/items", '{"name":"한"}', {"Content-Type": "application/json"})
check("created", (s, b, r.getheader("location")), (201, '{"id":2,"name":"한"}', "/items/2"))
check("bad json", req("POST", "/items", '{"name"', {"Content-Type": "application/json"})[0], 400)
check("form", req("POST", "/echo", "a=1&b=%20", {"Content-Type": "application/x-www-form-urlencoded"})[1], '{"a":"1","b":" "}')
check("text body", req("POST", "/echo", "plain")[1], "plain")
check("no content", req("DELETE", "/items/1")[:2], (204, ""))
check("rest", req("GET", "/files/a/b.txt")[1], "a/b.txt")
check("404", req("GET", "/nope")[:2], (404, '{"error":"not found"}'))
check("405", req("PUT", "/items")[0], 405)
check("500", req("GET", "/bad")[:2], (500, '{"error":"internal error"}'))
s, b, r = req("GET", "/inject")
check("no header injection", (s, r.getheader("x-b")), (200, None))
s, b, r = req("HEAD", "/items/1")
check("head", (s, b, r.getheader("content-length")), (200, "", "21"))
c = http.client.HTTPConnection("127.0.0.1", port, timeout=5)
for i in range(3):
    c.request("GET", "/items/1"); check("keep-alive", c.getresponse().read(), b'{"id":1,"name":"pen"}')
c.close()
two = raw(b"GET /files/1 HTTP/1.1\r\nHost: a\r\n\r\nGET /files/2 HTTP/1.1\r\nHost: a\r\nConnection: close\r\n\r\n")
check("pipelining", (two.count("HTTP/1.1 200"), two[-1]), (2, "2"))
chunk = raw(b"POST /echo HTTP/1.1\r\nHost: a\r\nTransfer-Encoding: chunked\r\nConnection: close\r\n\r\n3\r\nabc\r\n2;x=1\r\nde\r\n0\r\nT: 1\r\n\r\n")
check("chunked", chunk.endswith("\r\n\r\nabcde"), True)
for name, data, want in [
    ("both lengths", b"POST /echo HTTP/1.1\r\nContent-Length: 3\r\nTransfer-Encoding: chunked\r\n\r\n0\r\n\r\n", 400),
    ("two lengths", b"POST /echo HTTP/1.1\r\nContent-Length: 3\r\nContent-Length: 4\r\n\r\nabcd", 400),
    ("bad length", b"POST /echo HTTP/1.1\r\nContent-Length: -1\r\n\r\n", 400),
    ("space before colon", b"GET / HTTP/1.1\r\nHost : a\r\n\r\n", 400),
    ("folded header", b"GET / HTTP/1.1\r\nA: b\r\n c\r\n\r\n", 400),
    ("bad chunk", b"POST /echo HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\nzz\r\n", 400),
    ("not http", b"hello\r\n\r\n", 400),
    ("absolute target", b"GET http://x/ HTTP/1.1\r\n\r\n", 400),
    ("too large", b"POST /echo HTTP/1.1\r\nContent-Length: 99999999\r\n\r\n", 413),
    ("huge header", b"GET / HTTP/1.1\r\nA: " + b"x" * 40000, 431),
]:
    check(name, raw(data)[:12], f"HTTP/1.1 {want}")
slow = [socket.create_connection(("127.0.0.1", port)) for _ in range(20)]
for s in slow: s.sendall(b"GET / HT")
t = time.time()
check("slow clients do not block others", (req("GET", "/items/1")[0], time.time() - t < 1), (200, True))
for s in slow: s.close()
errors = []
def many():
    try:
        for _ in range(100):
            if req("GET", "/hello/x")[0] != 200: errors.append(1)
    except Exception as e: errors.append(e)
ts = [threading.Thread(target=many) for _ in range(8)]
t = time.time()
[x.start() for x in ts]; [x.join() for x in ts]
check("800 requests from 8 clients", errors, [])
print(f"800 requests in {time.time() - t:.2f} s")
raw(b"GET /quit HTTP/1.1\r\n\r\n")
check("exit code from a route", srv.wait(5), 7)
check("error is logged", "Cannot divide by zero" in srv.stderr.read(), True)

def cli(*a, stdin=""):
    r = subprocess.run([BIN, *a], input=stdin, text=True, capture_output=True, env=ENV, cwd=d, timeout=20)
    return r.returncode, r.stdout, r.stderr
check("version", cli("--version"), (0, "Caiman 3.0.0\n", ""))
check("-e with arguments", cli("-e", "print(args)", "a", "b"), (0, '["a", "b"]\n', ""))
open(d + "/util.cai", "w").write("let hits = 0\nfun hit()\n    hits += 1\n    give hits\nend\nlet _private = 1\n")
open(d + "/main.cai", "w").write('use "util.cai"\nuse "util.cai" as u\nutil.hit()\nprint(u.hit(), util.hits)\nprint(try util._private else "hidden")\n')
check("modules load once", cli("main.cai"), (0, "2 2\nhidden\n", ""))
open(d + "/a.cai", "w").write('use "b.cai"\n'); open(d + "/b.cai", "w").write('use "a.cai"\n')
check("circular use", "already being loaded" in cli("a.cai")[2], True)
open(d + "/broken.cai", "w").write('use "bad.cai"\n'); open(d + "/bad.cai", "w").write('print(1)\nlet x = )\n')
check("error inside a used file", cli("broken.cai")[2].split("\n")[0], "bad.cai:2:9 - syntax error")
code, out, _ = cli("check", "--json", "broken.cai")
check("check --json", (code, json.loads(out)["problems"][0]["file"], json.loads(out)["problems"][0]["line"]), (2, "bad.cai", 2))
code, out, _ = cli("check", "--json", "--stdin", "x.cai", stdin="print(😀 + totl)\n")
p = json.loads(out)["problems"][0]
check("check --stdin", (p["file"], p["line"], p["column"], p["start"], p["end"]), ("x.cai", 1, 7, 6, 8))
code, out, _ = cli("check", "--json", "--stdin", "x.cai", stdin="print(1)\n")
check("check ok", (code, json.loads(out)), (0, {"problems": []}))
messy = 'when 1 > 0\nprint(1)   \n  -- note\n      each [1,\n2] as x\n  print(x)\n end\nelse\nprint("""\n   keep\n  """)\nend\n\n\n'
tidy = 'when 1 > 0\n    print(1)\n    -- note\n    each [1,\n        2] as x\n        print(x)\n    end\nelse\n    print("""\n   keep\n  """)\nend\n'
check("fmt", cli("fmt", "--stdin", stdin=messy)[1], tidy)
open(d + "/m.cai", "w").write(messy)
check("fmt --check", cli("fmt", "--check", "m.cai")[0], 1)
check("fmt --write", (cli("fmt", "--write", "m.cai")[0], open(d + "/m.cai").read()), (0, tidy))
check("fmt twice", cli("fmt", "--check", "m.cai")[0], 0)
open(d + "/x_test.cai", "w").write('test "one"\n    check 1 == 1\nend\ntest "two"\n    check 1 == 2\nend\n')
code, out, _ = cli("test")
check("test", (code, "1 passed, 1 failed" in out, "left:  1" in out), (1, True, True))
check("repl", cli("repl", stdin='let x = 2\nx * 3\nfun f(n)\n  give n + 1\nend\nf(x)\nlet x = 5\nx\nnope\n')[1].replace("> ", "").replace("... ", "").split("\n")[1:4], ["6", "3", "5"])
check("no file", cli("nothing.cai"), (2, "", "Cannot open nothing.cai.\n"))
check("not utf-8", "UTF-8" in subprocess.run([BIN, "-"], input=b"print(\"\xff\")", capture_output=True, env=ENV).stderr.decode(), True)
check("korean", cli("--lang", "ko", "-e", "print(x)")[2].split("\n")[1], "`x`라는 이름이 없어요. `let x = ...`로 먼저 만드세요.")
print("server and command line:", "ok" if not fails else f"{fails} failed")
sys.exit(fails > 0)
