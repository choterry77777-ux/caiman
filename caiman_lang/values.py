"""Caiman display, operations and adapters for native Python values."""

from __future__ import annotations

import builtins
import functools
import json
import math
import operator
import os
import sys
import types
from pathlib import Path


class CaimanError(Exception):
    pass


class Span:
    """A reiterable, inclusive range with constant storage."""

    def __init__(self, first, last):
        self.first, self.last = integer(first), integer(last)
        step = 1 if first <= last else -1
        self._data = range(self.first, self.last + step, step)

    def __iter__(self):
        return iter(self._data)

    def __len__(self):
        return len(self._data)

    def __contains__(self, x):
        return x in self._data

    def __getitem__(self, k):
        value = self._data[k]
        return list(value) if isinstance(k, slice) else value

    def __eq__(self, other):
        return isinstance(other, Span) and self._data == other._data

    def __repr__(self):
        return f"{self.first}..{self.last}"

    def toArray(self):
        return list(self)


def integer(n):
    if type(n) is float and n.is_integer():
        return int(n)
    if isinstance(n, bool):
        raise TypeError("정수가 필요해요.")
    return operator.index(n)


def number(x):
    if type(x) in (float, int):
        return x
    if isinstance(x, str):
        text = x.strip()
        try:
            if text.lstrip("+-").replace("_", "").isdecimal():
                return int(text)
            v = float(text)
            if math.isfinite(v):
                return v
        except (ValueError, OverflowError):
            pass
    raise ValueError('숫자로 변환할 수 없어요. 예를 들어 number("12.5")처럼 써 주세요.')


def kind(value):
    tags = {
        str: "string",
        int: "number",
        float: "number",
        bool: "bool",
        type(None): "null",
        dict: "object",
        list: "array",
        Span: "range",
        range: "range",
        types.ModuleType: "module",
        types.SimpleNamespace: "module",
        types.FunctionType: "function",
        types.BuiltinFunctionType: "function",
        types.MethodType: "function",
        type: "class",
    }
    return tags.get(type(value), getattr(type(value), "_caiman_type", type(value).__name__))


def string(v, inner=False, active=None):
    if v is None:
        return "null"
    t = type(v)
    if t is bool:
        return "true" if v else "false"
    if t is str:
        return json.dumps(v, ensure_ascii=False) if inner else v
    if t is float:
        if v == 0:
            return "0"
        if v.is_integer() and abs(v) < 1e18:
            return str(int(v))
    if t in (list, dict, tuple, set, frozenset):
        if active is None:
            active = set()
        if id(v) in active or len(active) > 128:
            raise ValueError("출력할 자료가 순환하거나 너무 깊어요.")
        active.add(id(v))
        try:

            def show(x):
                return string(x, True, active)

            if t is dict:
                ordered = sorted(v) if all(isinstance(k, str) for k in v) else v
                return "{" + ", ".join(show(k) + ": " + show(v[k]) for k in ordered) + "}"
            if t is list:
                return "[" + ", ".join(map(show, v)) + "]"
            if t is tuple:
                return "(" + ", ".join(map(show, v)) + ("," if len(v) == 1 else "") + ")"
            if not v:
                return t.__name__ + "()"
            s = "{" + ", ".join(sorted(map(show, v))) + "}"
            return "frozenset(" + s + ")" if t is frozenset else s
        finally:
            active.remove(id(v))
    if t in (types.FunctionType, types.BuiltinFunctionType):
        return "<function>"
    if t in (types.ModuleType, types.SimpleNamespace):
        return "<module>"
    return str(v)


def output(*values, **kwargs):
    builtins.print(*(string(v) for v in values), **kwargs)


def warn(value):
    output(value, file=sys.stderr)


def exit_code(code):
    code = integer(code)
    if not 0 <= code <= 255:
        raise ValueError("종료 코드는 0부터 255까지예요.")
    raise SystemExit(code)


def keys(value):
    if not isinstance(value, dict):
        raise TypeError("keys()에는 객체가 필요해요.")
    try:
        return sorted(value)
    except TypeError:
        return list(value)


def saved(key):
    return sys._getframe(1).f_locals.get(key, EMPTY)


EMPTY = object()


def exception(x):
    if isinstance(x, BaseException) or (isinstance(x, type) and issubclass(x, BaseException)):
        return x
    return CaimanError(string(x))


def message(err):
    if isinstance(err, ZeroDivisionError):
        return "0으로 나눌 수 없어요."
    if isinstance(err, IndexError):
        return "위치가 범위를 벗어났어요. 첫 위치는 0이에요."
    if isinstance(err, RecursionError):
        return "함수 호출 또는 계산이 너무 깊어요. 종료 조건을 확인하세요."
    if isinstance(err, UnboundLocalError):
        return f"지역 변수에 값을 먼저 저장하세요. {err}"
    if isinstance(err, NameError):
        return f"정의되지 않은 이름 {getattr(err, 'name', '')!r}예요. 철자나 따옴표를 확인하세요."
    if isinstance(err, EOFError):
        return "입력이 끝났어요."
    if isinstance(err, json.JSONDecodeError):
        return f"올바른 JSON이 아니에요. {err}"
    if isinstance(err, KeyError):
        return f"키 {err}를 찾을 수 없어요."
    if isinstance(err, ModuleNotFoundError):
        return f"모듈 {err.name!r}을 찾을 수 없어요. 가상환경과 설치된 패키지를 확인하세요."
    if isinstance(err, AssertionError) and not str(err):
        return "assert 조건이 거짓이에요."
    return str(err) or type(err).__name__


def add(a, b):
    if type(a) is dict and type(b) is dict:
        return a | b
    return a + b


def mod(a, b):
    if type(a) is int and type(b) is int:
        return -(abs(a) % abs(b)) if a < 0 else a % abs(b)
    if type(a) in (int, float) and type(b) in (int, float):
        if b == 0:
            raise ZeroDivisionError
        return math.fmod(a, b)
    return a % b


def eq(a, b):
    if (type(a) is bool and type(b) in (int, float)) or (type(b) is bool and type(a) in (int, float)):
        return False
    return a == b


def ne(a, b):
    if (type(a) is bool and type(b) in (int, float)) or (type(b) is bool and type(a) in (int, float)):
        return True
    return a != b


def at(obj, key):
    if type(obj) is dict:
        return obj.get(key)
    if type(obj) in (str, list, tuple, Span) and type(key) is float and key.is_integer():
        key = int(key)
    return obj[key]


def repetitions(n):
    try:
        count = integer(n)
    except TypeError:
        raise TypeError("repeat 횟수에는 0 이상의 정수가 필요해요.") from None
    if count < 0:
        raise ValueError("repeat 횟수는 0 이상이어야 해요.")
    return range(count)


def iterate(obj):
    return obj.copy() if type(obj) is list else obj


def js_slice(obj, start, end=None):
    return obj[integer(start) : None if end is None else integer(end)]


def push(obj, value):
    obj.append(value)
    return len(obj)


def pop(obj, *args):
    if not obj and not args:
        return None
    return obj.pop(*args)


def arrmap(obj, f):
    return [f(x) for x in iterate(obj)]


def arrfilter(obj, f):
    return [x for x in iterate(obj) if f(x)]


def includes(obj, x):
    if type(obj) is str:
        return x in obj
    return any(eq(item, x) for item in obj)


STRING_METHODS = {
    "trim": str.strip,
    "toUpperCase": str.upper,
    "toLowerCase": str.lower,
    "startsWith": str.startswith,
    "endsWith": str.endswith,
    "includes": includes,
    "slice": js_slice,
    "words": str.split,
    "lines": str.splitlines,
    "split": lambda obj, sep=None, *rest: list(obj) if sep == "" else obj.split(sep, *rest),
}
LIST_METHODS = {
    "join": lambda obj, sep: sep.join(obj),
    "sum": sum,
    "includes": includes,
    "map": arrmap,
    "filter": arrfilter,
    "slice": js_slice,
}
MUTATORS = {"push": push, "pop": pop}


def member(obj, key):
    if type(obj) is dict and key not in obj:
        return getattr(obj, key, None)
    return attr(obj, key)


def attr(obj, key):
    t = type(obj)
    if t is dict:
        return obj.get(key)
    if key == "length" and t in (list, tuple, dict, set, frozenset, str, bytes, bytearray, Span, range):
        return len(obj)
    if t is str and key in STRING_METHODS:
        return functools.partial(STRING_METHODS[key], obj)
    if t in (list, tuple) and key in LIST_METHODS:
        return functools.partial(LIST_METHODS[key], obj)
    if t is list and key in MUTATORS:
        return functools.partial(MUTATORS[key], obj)
    if obj is json and key in ("parse", "stringify"):
        return json.loads if key == "parse" else stringify
    if obj is math and key in ("abs", "round", "min", "max"):
        return {"abs": abs, "round": round_math, "min": min, "max": max}[key]
    if key == "init" and isinstance(obj, super):
        return obj.__init__
    return getattr(obj, key)


class Slot:
    """Proxy for assigning, incrementing or deleting a field with only one receiver evaluation."""

    def __init__(self, obj):
        self.obj = obj

    def __getitem__(self, key):
        return attr(self.obj, key)

    def __setitem__(self, key, value):
        if type(self.obj) is dict:
            self.obj[key] = value
        else:
            setattr(self.obj, key, value)

    def __delitem__(self, key):
        if type(self.obj) is dict:
            del self.obj[key]
        else:
            delattr(self.obj, key)


def write(path, text):
    Path(path).write_text(text, encoding="utf-8")


def append(path, text):
    with open(path, "a", encoding="utf-8") as f:
        f.write(text)


def read(path):
    if path == "-":
        return sys.stdin.read()
    with open(path, encoding="utf-8", newline="") as f:
        return f.read()


def stringify(value, pretty=False):
    return json.dumps(
        value,
        ensure_ascii=False,
        allow_nan=False,
        sort_keys=True,
        indent=2 if pretty else None,
        separators=None if pretty else (",", ":"),
    )


def round_math(x):
    if isinstance(x, int):
        return x
    f, i = math.modf(x)
    return int(i) + (1 if f >= 0.5 else -1 if f <= -0.5 else 0)


def namespace(base, **extra):
    values = {k: v for k, v in vars(base).items() if not k.startswith("_")}
    values.update(extra)
    return types.SimpleNamespace(**values)


def environment(args):
    return {
        "args": list(args),
        "input": builtins.input,
        "stdin": lambda: sys.stdin.read(),
        "warn": warn,
        "env": os.getenv,
        "number": number,
        "string": string,
        "keys": keys,
        "type": kind,
        "floorDiv": operator.floordiv,
        "py": builtins,
        "fs": types.SimpleNamespace(read=read, write=write, append=append, exists=os.path.exists),
        "json": namespace(json, parse=json.loads, stringify=stringify),
        "math": namespace(math, abs=abs, round=round_math, min=min, max=max),
        "_c_span": Span,
        "_c_print": output,
        "_c_exit": exit_code,
        "_c_iter": iterate,
        "_c_repeat": repetitions,
        "_c_defined": lambda k: k in sys._getframe(1).f_globals,
        "_c_global": lambda k: sys._getframe(1).f_globals[k],
        "_c_present": lambda v: None if v is None else (v,),
        "_c_at": at,
        "_c_member": member,
        "_c_attr": attr,
        "_c_slot": Slot,
        "_c_add": add,
        "_c_mod": mod,
        "_c_eq": eq,
        "_c_ne": ne,
        "_c_empty": EMPTY,
        "_c_saved": saved,
        "_c_name_error": NameError,
        "_c_error": Exception,
        "_c_exception": exception,
        "_c_message": message,
    }
