"""Request routing shared by the loopback server and browser preview."""

from __future__ import annotations

import inspect
import json
import re
import types
import urllib.parse as url

from .values import stringify

MAX_BODY = 1 << 20
MEDIA_JSON = "application/json; charset=utf-8"
MEDIA_TEXT = "text/plain; charset=utf-8"


class Reply:
    _caiman_type = "response"

    def __init__(self, status, data=None, headers=None):
        if type(status) is not int or not 200 <= status <= 599:
            raise ValueError("응답 상태 코드는 200부터 599까지예요.")
        self.status = status
        self.data = data
        self.headers = {}
        for key, value in (headers or {}).items():
            if (
                not isinstance(key, str)
                or not isinstance(value, str)
                or not re.fullmatch(r"[!#$%&'*+\-.^_A-Za-z0-9|~]+", key)
                or any(ord(c) < 32 or ord(c) == 127 for c in value)
            ):
                raise ValueError("HTTP 응답 헤더의 이름과 값을 확인하세요.")
            if key.lower() in {
                "content-length",
                "transfer-encoding",
                "connection",
                "trailer",
                "upgrade",
            }:
                raise ValueError("응답의 전송 방식은 서버가 관리해요.")
            value.encode("latin1")
            self.headers[key.lower()] = value

    def result(self):
        if self.status in (204, 304):
            return self.status, self.headers, b""
        if isinstance(self.data, str):
            media, body = MEDIA_TEXT, self.data.encode()
        elif isinstance(self.data, bytes):
            media, body = "application/octet-stream", self.data
        else:
            media, body = MEDIA_JSON, stringify(self.data).encode()
        return self.status, {"content-type": media, **self.headers}, body


def reply(x):
    return x if isinstance(x, Reply) else Reply(200, x)


def error(code, message, headers=None):
    return Reply(code, {"error": message}, headers)


def is_json(headers):
    content = headers.get("content-type", "").partition(";")[0].strip().lower()
    return content == "application/json" or content.endswith("+json")


def isolated(ns):
    # Clone ordinary mutable startup values per request. Native package handles,
    # classes and modules keep their own intentional, external state.
    env = ns.copy()
    seen = {id(ns): env}

    def clone(x):
        if id(x) in seen:
            return seen[id(x)]
        if type(x) is list:
            out = seen[id(x)] = []
            out.extend(clone(i) for i in x)
        elif type(x) is dict:
            out = seen[id(x)] = {}
            out.update((k, clone(v)) for k, v in x.items())
        elif type(x) is tuple:
            items = [clone(i) for i in x]
            out = seen.setdefault(id(x), tuple(items))
        elif type(x) in (set, bytearray):
            out = seen[id(x)] = x.copy()
        elif isinstance(x, types.FunctionType) and x.__globals__ is ns:
            out = seen[id(x)] = types.FunctionType(
                x.__code__, env, x.__name__, x.__defaults__, x.__closure__
            )
            out.__kwdefaults__ = x.__kwdefaults__
        else:
            return x
        return out

    for k, x in ns.items():
        if k == "__builtins__" or k.startswith("__"):
            continue
        env[k] = clone(x)
    return env


class Routes:
    def __init__(self, unit, namespace):
        self.namespace = namespace
        self.entries = []
        for method, path, label, _ in unit.routes:
            parts = path.split("/")
            weight = sum(not k.startswith(":") for k in parts)
            self.entries.append((weight, method, parts, label))
        self.entries.sort(key=lambda x: -x[0])

    def resolve(self, method, target, payload=b"", headers=None):
        if not target.startswith("/") or re.search(r"%(?![0-9a-fA-F]{2})", target):
            return error(400, "invalid URL")
        headers = {k.lower(): v for k, v in (headers or {}).items()}
        path, _, raw_query = target.partition("?")
        try:
            parts = [url.unquote(part, errors="strict") for part in path.split("/")]
            query = {
                k: v[0]
                for k, v in url.parse_qs(
                    raw_query, keep_blank_values=True, errors="strict", max_num_fields=1024
                ).items()
            }
        except (UnicodeError, ValueError):
            return error(400, "invalid URL")
        methods = set()
        for _, verb, pattern, label in self.entries:
            if len(parts) != len(pattern):
                continue
            params = {}
            for actual, rule in zip(parts, pattern):
                if rule.startswith(":") and actual:
                    params[rule[1:]] = actual
                elif actual != rule:
                    break
            else:
                methods.add(verb)
                if verb == method:
                    break
        else:
            if methods:
                return error(405, "method not allowed", {"Allow": ", ".join(sorted(methods))})
            return error(404, "not found")
        if len(payload) > MAX_BODY:
            return error(413, "request too large")
        try:
            text = payload.decode("utf-8")
        except UnicodeError:
            return error(400, "invalid UTF-8")
        body = text or None
        if text and is_json(headers):
            try:
                body = json.loads(text, parse_constant=_invalid)
            except (ValueError, RecursionError):
                return error(400, "invalid JSON")
        req = dict(
            method=method,
            path="/".join(parts),
            query=query,
            params=params,
            headers=headers,
            text=text,
            body=body,
        )
        env = isolated(self.namespace)
        env["req"] = req
        return env[label], req

    @staticmethod
    def finish(value):
        return Reply(204) if value is None else reply(value)

    def dispatch(self, *a, **kw):
        match = self.resolve(*a, **kw)
        if isinstance(match, Reply):
            return match
        fn, req = match
        result = fn(req)
        if inspect.isawaitable(result):
            import asyncio

            result = asyncio.run(result)
        return self.finish(result)

    async def preview(self, *a, **kw):
        match = self.resolve(*a, **kw)
        if isinstance(match, Reply):
            return match
        fn, req = match
        result = fn(req)
        if inspect.isawaitable(result):
            result = await result
        return self.finish(result)


def _invalid(s):
    raise ValueError(f"invalid JSON constant {s}")
