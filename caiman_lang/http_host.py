"""Native development HTTP server and synchronous client."""

from __future__ import annotations

import json
import signal
import socket
import sys
import threading
import traceback
import types
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.error import HTTPError
from urllib.request import Request, urlopen
from urllib.parse import urlsplit

from .routes import MAX_BODY, error, is_json
from .values import stringify


def request(options):
    if not isinstance(options, dict) or not isinstance(options.get("url"), str):
        raise ValueError("http.request에는 url이 포함된 객체가 필요해요.")
    url = options["url"]
    if urlsplit(url).scheme not in ("http", "https"):
        raise ValueError("http 또는 https URL을 사용하세요.")
    headers = dict(options.get("headers", {}))
    data = None
    if "body" in options:
        body = options["body"]
        if not isinstance(body, (str, bytes, bytearray)):
            body = stringify(body)
            if not any(k.lower() == "content-type" for k in headers):
                headers["Content-Type"] = "application/json"
        data = body.encode() if isinstance(body, str) else bytes(body)
    req = Request(url, data=data, headers=headers, method=options.get("method", "GET").upper())
    try:
        response = urlopen(req, timeout=options.get("timeout", 10))
    except HTTPError as e:
        response = e
    with response:
        payload = response.read((16 << 20) + 1)
        if len(payload) > 16 << 20:
            raise ValueError("HTTP 응답 본문이 16 MiB를 넘었어요.")
        meta = {k.lower(): ", ".join(response.headers.get_all(k, [])) for k in response.headers.keys()}
        text = payload.decode(response.headers.get_content_charset() or "utf-8", errors="replace")
        body = json.loads(text) if text and is_json(meta) else text
        return dict(status=response.status, headers=meta, body=body, text=text, content=payload)


client = types.SimpleNamespace(
    request=request,
    get=lambda url: request(dict(url=url)),
    post=lambda url, data: request(dict(method="POST", url=url, body=data)),
)


class Handler(BaseHTTPRequestHandler):
    server_version = "Caiman"
    sys_version = ""

    def setup(self):
        super().setup()
        self.connection.settimeout(12)

    def log_message(self, format, *a):
        if self.server.logging:
            super().log_message(format, *a)

    def send_result(self, result):
        status, headers, body = result
        self.send_response(status)
        for k, v in headers.items():
            self.send_header(k, v)
        if status not in (204, 304):
            self.send_header("Content-Length", str(len(body)))
        if "x-content-type-options" not in headers:
            self.send_header("X-Content-Type-Options", "nosniff")
        self.end_headers()
        if self.command != "HEAD" and body:
            self.wfile.write(body)

    def handle_route(self):
        try:
            result = self.process().result()
        except (ConnectionError, TimeoutError):
            return
        except Exception:
            traceback.print_exc(file=sys.stderr)
            result = error(500, "internal error").result()
        try:
            self.send_result(result)
        except (ConnectionError, TimeoutError):
            return

    def process(self):
        if "transfer-encoding" in self.headers or len(self.headers.get_all("content-length", [])) > 1:
            return error(400, "invalid body length")
        length = self.headers.get("content-length", "0").strip()
        if not length.isascii() or not length.isdecimal() or len(length) > 16:
            return error(400, "invalid body length")
        n = int(length)
        if n > MAX_BODY:
            return error(413, "request too large")
        payload = self.rfile.read(n)
        if len(payload) != n:
            return error(400, "invalid body")
        headers = {k.lower(): ", ".join(self.headers.get_all(k, [])) for k in self.headers.keys()}
        return self.server.routes.dispatch(self.command, self.path, payload, headers)

    do_GET = do_POST = do_PUT = do_PATCH = do_DELETE = do_HEAD = do_OPTIONS = handle_route


class Server(ThreadingHTTPServer):
    request_queue_size = 64
    daemon_threads = True
    allow_reuse_address = True

    def __init__(self, addr, routes, logging=False):
        self.routes = routes
        self.logging = logging
        self.slots = threading.BoundedSemaphore(32)
        if ":" in addr[0]:
            self.address_family = socket.AF_INET6
        super().__init__(addr, Handler)

    def process_request(self, conn, addr):
        if not self.slots.acquire(False):
            try:
                conn.sendall(
                    b'HTTP/1.0 503 Service Unavailable\r\nContent-Type: application/json\r\nConnection: close\r\n\r\n{"error":"busy"}'
                )
            finally:
                self.shutdown_request(conn)
            return
        try:
            super().process_request(conn, addr)
        except BaseException:
            self.slots.release()
            raise

    def process_request_thread(self, conn, addr):
        try:
            super().process_request_thread(conn, addr)
        finally:
            self.slots.release()


def address(port):
    if isinstance(port, str):
        host, sep, value = port.rpartition(":")
        if not sep:
            raise ValueError('주소는 "127.0.0.1:8080" 또는 숫자 포트로 지정해요.')
        host = host.strip("[]")
        port = int(value)
    else:
        host = "127.0.0.1"
    if type(port) is not int or not 0 <= port <= 65535:
        raise ValueError("포트는 0부터 65535까지의 정수예요.")
    return host or "127.0.0.1", port


def serve(routes, port, *, certfile=None, keyfile=None, log=False):
    addr = address(port)
    if bool(certfile) != bool(keyfile):
        raise ValueError("TLS 사용 시 certfile과 keyfile을 함께 지정해 주세요.")
    with Server(addr, routes, log) as server:
        scheme = "http"
        if certfile:
            import ssl

            context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
            context.load_cert_chain(certfile, keyfile)
            server.socket = context.wrap_socket(server.socket, server_side=True)
            scheme = "https"
        host, port = server.server_address[:2]
        if ":" in host:
            host = "[" + host + "]"
        stop = threading.Event()
        server.timeout = 0.2
        can_signal = threading.current_thread() is threading.main_thread()
        if can_signal:
            old = signal.signal(signal.SIGTERM, lambda *_: stop.set())
        try:
            print(f"Caiman · {scheme}://{host}:{port} · Ctrl+C 종료", file=sys.stderr, flush=True)
            while not stop.is_set():
                server.handle_request()
        except KeyboardInterrupt:
            pass
        finally:
            if can_signal:
                signal.signal(signal.SIGTERM, old)
