"""Terminal, REPL and editor integration. The check path only reaches the compiler."""

from __future__ import annotations

import ast
import json
import os
from pathlib import Path
import sys
import traceback
import types

from . import VERSION
from .compiler import Project
from .lex import Diagnostic, MAX_SOURCE

USAGE = """Caiman · 카이만
  caiman script.cai [인자...]         파일 실행
  caiman -m 모듈 [인자...]           모듈 또는 도구 실행
  caiman -e 'print("문자열")'         한 줄 실행
  caiman -                           표준 입력 코드를 실행
  caiman | caiman -i                 대화 모드
  caiman check script.cai            모듈을 포함한 문법 검사
  caiman check --stdin 경로          편집기의 미저장 코드 검사, JSON 출력
  caiman fmt [--check|--write] 경로  정렬 결과 출력, 확인, 파일에 반영
  caiman fmt --indent 파일.cai      중괄호 블록을 들여쓰기 문법으로 변환해 출력
  caiman venv                        이 폴더에 .venv 만들기
  caiman add 패키지 ...               .venv에 패키지 설치
  caiman install -r requirements.txt 의존성 설치
  caiman list | freeze | remove      패키지 관리
  caiman pip 명령 ...                 이 폴더의 .venv에서 pip 사용
  caiman test [경로]                 test_*.cai, *_test.cai 또는 특정 파일 실행
  caiman watch 파일.cai               파일을 저장하면 다시 실행
  caiman doctor                      Python 환경과 모듈 확인
  caiman --version | --help          버전 또는 도움말
"""


def stdin_source():
    data = sys.stdin.buffer.read(MAX_SOURCE + 1)
    try:
        return data.decode("utf-8-sig")
    except UnicodeError:
        raise Diagnostic("UTF-8 텍스트가 필요해요.", "<표준 입력>", kind="읽기 오류") from None


def check_editor(path):
    project = Project()
    problem = None
    try:
        project.build(path, stdin_source())
    except Diagnostic as d:
        problem = d.data
    print(json.dumps(dict(Problem=problem, Symbols=project.symbols), ensure_ascii=False))
    return 0


def execute(project, args=(), module=None, echo=False):
    from .runtime import Runtime
    from .values import output

    runtime = Runtime(project, args)
    if echo:
        tree = project.units[project.root].tree
        if tree.body and isinstance(tree.body[-1], ast.Expr):
            expr = tree.body[-1]
            expr.value = ast.copy_location(
                ast.Call(ast.Name("_c_echo", ast.Load()), [expr.value], []), expr
            )
            module._c_echo = lambda x: output(x) if x is not None else None
            project.units[project.root].code = compile(
                ast.fix_missing_locations(tree),
                project.root,
                "exec",
                flags=ast.PyCF_ALLOW_TOP_LEVEL_AWAIT,
                dont_inherit=True,
            )
    try:
        runtime.run(module)
    except Exception as e:
        if os.environ.get("CAIMAN_TRACE") == "1":
            traceback.print_exc()
        raise runtime.diagnostic(e) from None
    return 0


def repl():
    if sys.stdin.isatty():
        try:
            import readline  # noqa: F401 - installs terminal editing hooks
        except ImportError:
            pass
    print(f'카이만 {VERSION} · print("안녕")을 입력해 보세요.  :help 도움말  :quit 종료')
    module = types.ModuleType("__main__")
    previous = ""
    counter = 1
    while True:
        try:
            row = input("...> " if previous else "cai> ")
        except EOFError:
            print()
            return 0
        except KeyboardInterrupt:
            previous = ""
            print()
            continue
        cmd = row.strip()
        if cmd == ":cancel":
            previous = ""
            continue
        if not previous:
            if cmd in (":quit", ":q"):
                return 0
            if cmd == ":help":
                print(
                    "식의 값을 바로 보여 줘요. 블록은 콜론(:)과 들여쓰기로 시작하고 빈 줄로 마쳐요.\n:cancel 작성 취소    :quit 종료\nprint([1, 2, 3].sum())"
                )
                continue
            if not cmd:
                continue
        previous += row + "\n"
        try:
            proj = Project().build(f"<대화 {counter}>", previous)
            if proj.units[proj.root].src.open_suite and row.strip():
                # Let the user add statements and optional else/catch clauses.
                continue
            execute(proj, module=module, echo=True)
        except Diagnostic as e:
            if e.incomplete and row.strip():
                continue
            print(e, file=sys.stderr)
        except KeyboardInterrupt:
            print()
        counter += 1
        previous = ""


def tests(paths):
    import unittest

    files = []
    for raw in paths or ["."]:
        p = Path(raw)
        if p.is_file():
            files.append(p)
        elif p.is_dir():
            files += sorted(
                f
                for f in p.rglob("*.cai")
                if (f.name.startswith("test_") or f.name.endswith("_test.cai"))
                and not any(
                    i.startswith(".") or i in ("venv", "node_modules") for i in f.relative_to(p).parts
                )
            )
        else:
            raise ValueError(f"경로를 찾을 수 없어요. {p}")
    suite = unittest.TestSuite()
    for i, f in enumerate(files):
        project = Project().build(str(f))
        module = types.ModuleType(f"_caiman_tests_{i}")
        execute(project, module=module)
        suite.addTests(unittest.defaultTestLoader.loadTestsFromModule(module))
        import inspect

        for k, v in vars(module).items():
            if k.startswith("test_") and inspect.isfunction(v) and v.__module__ == module.__name__:

                def check(fn=v):
                    result = fn()
                    if inspect.isawaitable(result):
                        import asyncio

                        asyncio.run(result)

                suite.addTest(unittest.FunctionTestCase(check, description=f"{f} · {k}"))
    if not suite.countTestCases():
        print("실행할 test_ 함수나 TestCase가 없어요.", file=sys.stderr)
        return 2
    return 0 if unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful() else 1


def watch(argv):
    import signal
    import subprocess
    import time

    if not argv:
        raise ValueError("caiman watch 프로그램.cai 형식으로 입력하세요.")
    path = os.path.abspath(argv[0])
    files = {path}
    child = None

    def stop():
        if child is not None and child.poll() is None:
            child.terminate()
            try:
                child.wait(timeout=4)
            except subprocess.TimeoutExpired:
                child.kill()
                child.wait()

    def snapshot():
        return {f: os.stat(f).st_mtime_ns if os.path.exists(f) else None for f in files}

    def signal_stop(*a):
        raise KeyboardInterrupt

    signal.signal(signal.SIGTERM, signal_stop)
    try:
        while True:
            stop()
            project = Project()
            try:
                project.build(path)
                files = set(project.units)
                child = subprocess.Popen([sys.executable, "-I", "-B", "-u", sys.argv[0], *argv])
            except Diagnostic as d:
                files.update(project.units)
                if not d.data["File"].startswith("<"):
                    files.add(d.data["File"])
                print(d, file=sys.stderr)
            state = snapshot()
            while snapshot() == state:
                time.sleep(0.3)
            print("Caiman · 변경 사항 반영", file=sys.stderr)
    except KeyboardInterrupt:
        return 0
    finally:
        stop()


def dispatch(argv):
    op = argv[0] if argv else ""
    rest = argv[1:]
    if op in ("-h", "--help", "help"):
        print(USAGE)
        return 0
    if op in ("-v", "--version"):
        print("Caiman", VERSION)
        return 0
    if op in ("check", "--check") and len(rest) == 2 and rest[0] == "--stdin":
        return check_editor(rest[1])
    if op == "fmt":
        from .formatter import cli

        return cli(rest)
    if op in {"venv", "doctor", "pip", "add", "install", "remove", "list", "freeze"}:
        from .packages import manage

        return manage(op, rest)
    if op == "test":
        return tests(rest)
    if op == "watch":
        return watch(rest)
    if op == "debug-adapter":
        from .debug import main as debug

        return debug()
    if op == "-i" or (not argv and sys.stdin.isatty()):
        return repl()
    if op in ("check", "--check"):
        if len(rest) != 1:
            raise ValueError(USAGE)
        if rest[0] == "-":
            Project().build("<표준 입력>", stdin_source())
        else:
            Project().build(rest[0])
        print("검사 통과")
        return 0
    if op == "-m":
        from .imports import run_module

        return run_module(rest)
    if op == "-e" and rest:
        return execute(Project().build("<명령>", rest[0]), rest[1:])
    if not argv or op == "-":
        return execute(Project().build("<표준 입력>", stdin_source()), rest)
    if op.startswith("-"):
        raise ValueError(USAGE)
    if not Path(op).is_file():
        print("파일을 열 수 없어요. " + op, file=sys.stderr)
        return 2
    return execute(Project().build(op), rest)


def main():
    try:
        return dispatch(sys.argv[1:])
    except Diagnostic as d:
        print(d, file=sys.stderr)
        return 1
    except (ValueError, OSError) as e:
        print(f"Caiman · {e}", file=sys.stderr)
        return 2
    except KeyboardInterrupt:
        return 130
