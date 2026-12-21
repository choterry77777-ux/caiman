# 구성 요소와 참고 문서

The CLI and VS Code extension use an existing CPython installation. The optional offline editor bundles Pyodide 314.0.8 and its Python runtime. Their notices are included in [PYODIDE.txt](licenses/PYODIDE.txt) and [PYTHON.txt](licenses/PYTHON.txt), and in the generated HTML file. The upstream runtime files are embedded without modification. The Caiman integration code is in [web/](web/).

## 배포본에 포함된 구성 요소

브라우저용 `Caiman.html`에는 Pyodide 314.0.8 패키지의 자바스크립트 로더, WebAssembly 실행 파일, Python 표준 라이브러리 압축 파일과 패키지 메타데이터가 포함됩니다. 원본 실행 파일은 바이트 단위로 읽어 인코딩했습니다. 카이만의 브라우저 연결 코드는 [web/worker.js](web/worker.js)와 [web/runner.py](web/runner.py)에 있습니다.

- Pyodide의 Mozilla Public License 2.0 고지는 [PYODIDE.txt](licenses/PYODIDE.txt)에 있습니다. 해당 버전의 소스는 [Pyodide 314.0.8](https://github.com/pyodide/pyodide/tree/314.0.8)에서 확인할 수 있습니다.
- 포함된 Python의 라이선스와 기존 고지는 [PYTHON.txt](licenses/PYTHON.txt)에 있습니다. [CPython 소스](https://github.com/python/cpython)와 [Python 표준 라이브러리 설명서](https://docs.python.org/3/library/)를 참고할 수 있습니다.

`caiman`, `caiman.pyz`와 VSIX에 들어 있는 실행기는 사용자의 컴퓨터에 설치된 Python을 불러옵니다. 별도의 네이티브 Python 설치 파일은 포함하지 않습니다.

## 개발 인터페이스

- 브라우저 연동은 [Pyodide JavaScript API](https://pyodide.org/en/stable/usage/api/js-api.html)를 사용합니다.
- [VS Code 확장](vscode/extension.js)과 [디버거](caiman_lang/debug.py)는 [VS Code 디버거 확장 안내](https://code.visualstudio.com/api/extension-guides/debugger-extension)와 [Debug Adapter Protocol](https://microsoft.github.io/debug-adapter-protocol/overview)을 참고해 구현했습니다.
- [선택 예제의 의존성](examples/packages/requirements.txt)은 사용자가 프로젝트에 별도로 설치합니다. 웹 예제는 [FastAPI](https://fastapi.tiangolo.com/)와 [Flask-Login](https://flask-login.readthedocs.io/en/latest/)을 사용합니다.
