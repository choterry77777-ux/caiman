# Caiman 2.2 · 카이만

[한국어 설명서](GUIDE.ko.md) · [English guide](GUIDE.en.md) · [Download v2.2.0](https://github.com/choterry77777-ux/caiman/releases/tag/v2.2.0) · [MIT](LICENSE)

Caiman is an indentation-based language for command-line tools and HTTP services. It compiles `.cai` source into a CPython syntax tree, so you can import Python packages directly.

카이만은 터미널 도구와 HTTP 서버를 만들 수 있는 언어입니다. `.cai` 파일을 CPython 구문 트리로 변환하고 Python 라이브러리와 값을 직접 주고받습니다.

~~~caiman
grade(score) = pick score:
    >= 90: "A"
    >= 80: "B"
    else: "C"

scores = [73, 85, 92]
each scores as score where score >= 80:
    print(score, grade(score))
~~~

### Run from source · 소스에서 실행하기

Use CPython 3.11 or newer on macOS or Linux. The CLI build uses only the standard library. Python 3.14 is recommended for the full guide.

~~~sh
git clone https://github.com/choterry77777-ux/caiman.git
cd caiman
python3 scripts/build.py
./caiman -e 'print("Hello, Caiman!")'
./caiman examples/grades.cai
./caiman test examples
~~~

- **[Mac 배포본 · macOS bundle](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman-2.2.0-Mac.zip)** — 압축을 풀면 실행기, 두 언어의 설명서, 예제와 개발 도구가 있습니다. 이미 빌드된 배포본에서는 `python3 scripts/build.py`를 건너뛰세요.
- **[VS Code 확장 · VSIX](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman-2.2.0.vsix)** — Install from VSIX, open a `.cai` file, then press **⌘⌥R** on Mac.
- **[오프라인 편집기 · offline editor](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman.html)** — Download the HTML file and open it locally. The browser uses Pyodide and a temporary filesystem.
- **[English examples](GUIDE.en.md#ch01)** · [AI reference](AI.en.md) · [한국어 AI 문법표](AI.md) · [문구점 주문 테스트](examples/test_shop.cai)

For an HTTP example, run `./caiman examples/api.cai 8080` and try `curl http://127.0.0.1:8080/health` in a second terminal. Press Ctrl+C to stop the development server.

## 1분 만에 시작하기

먼저 [합격 판정](examples/score.cai)에서 두 수를 더하고 합격 여부를 고른 뒤 0부터 4까지 출력해 보세요. [성적표](examples/grades.cai)에서는 여러 점수를 한 번에 처리해요.

Mac의 VS Code에서 이 폴더를 열고 [첫 예제](examples/first.cai)나 [장바구니](examples/cart.cai)를 연 다음 **⌘⌥R**을 누르세요. 처음 설치할 때는 확장 메뉴의 **VSIX에서 설치**로 [`Caiman-2.2.0.vsix`](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman-2.2.0.vsix)를 고르세요. F5는 디버그, ⇧⌥F는 서식 정리입니다.

~~~caiman
add(a, b) = a + b

score = add(60, 25)
result = pick score:
    >= 80: "합격"
    else: '불합격'
print(result)

repeat 5 as i:
    print(i)
~~~

- 함수는 `이름(인자) = 식`으로 만들어요. 여러 줄이면 `이름(인자):` 아래에 들여쓰고 `return`으로 결과를 돌려줘요.
- `pick`은 처음 맞는 줄의 값을 골라요. 60을 50으로 고치고 다시 실행해 보세요.
- `repeat 5 as i:`는 0부터 4까지 다섯 번 돌아요. 목록은 `each scores as n:`으로 하나씩 읽어요.
- 블록은 콜론 뒤에서 공백 4칸으로 들여써요. 편집기에서 나올 때는 Shift+Tab을 누르세요.

~~~caiman
scores = [73, 85, 92, 66, 100]
passed = each scores as n where n >= 80: n
print(passed)   // [85, 92, 100]
~~~

일반 터미널에서 이 폴더로 이동하면 아래 명령을 그대로 쓸 수 있습니다.

~~~sh
./caiman doctor
./caiman -e 'print("안녕")'
./caiman examples/score.cai
./caiman examples/cart.cai
./caiman examples/async.cai
./caiman examples/sales.cai --min 2000 --json
./caiman test examples
~~~

**로컬 실행에는 CPython 3.11 이상이 필요합니다.** 제네릭 선언은 3.12 이상, 타입 매개변수 기본값은 3.13 이상, t 문자열은 3.14 이상입니다. 이 배포본에서는 3.14를 권장합니다. `caiman` 하나만 다른 프로젝트에 복사해도 됩니다. `caiman.pyz`는 지정한 인터프리터로 실행하는 버전입니다. `python3 caiman.pyz --help`로 확인하세요.

## VS Code와 AI

- **⌘⇧P → Caiman: AI용 문법표 복사**로 [AI.md](AI.md)를 복사한 뒤 다른 AI 채팅의 질문 앞에 붙여 넣으세요.
- **⌘⇧P → Caiman: AI 코드 제안**은 선택한 모델에 카이만 문법과 커서 주변 코드만 한 번 전달합니다. 전송할 코드를 먼저 확인하고 승인하세요. AI 모델을 쓸 수 있는 VS Code 환경이 필요합니다. 자동완성 목록과 문법 검사는 AI 없이도 사용할 수 있습니다.
- [모델 선택, 전송 범위와 적용 방법](GUIDE.ko.md#ch01) · [VS Code 언어 모델 API](https://code.visualstudio.com/api/extension-guides/ai/language-model)

## 만들고 싶은 프로그램 고르기

| 목표 | 파일 | 실행 |
|---|---|---|
| 입력받기 | [hello](examples/hello.cai) | `./caiman examples/hello.cai` |
| 함수와 클래스 | [functions](examples/functions.cai), [cart](examples/cart.cai) | `./caiman examples/cart.cai` |
| 자료 처리 | [collections](examples/collections.cai), [generator](examples/generator.cai) | `./caiman examples/collections.cai` |
| Python 파일 연동 | [bridge](examples/bridge.cai), [tax.py](examples/tax.py) | `./caiman examples/bridge.cai` |
| HTTP 서버 | [api](examples/api.cai) | `./caiman watch examples/api.cai` |
| 주문, 재고, 환불과 자동 테스트 17개 | [test_shop](examples/test_shop.cai) | `./caiman examples/test_shop.cai` |
| 주문 API 호출 | [client](examples/client.cai) | 위 서버 실행 중 다른 터미널에서 `./caiman examples/client.cai` |
| 메모 API와 DB | [notes_api](examples/notes_api.cai) | `./caiman examples/notes_api.cai notes.sqlite3 8080` |
| 비동기, 병렬 실행 | [async](examples/async.cai), [threads](examples/threads.cai), [processes](examples/processes.cai) | `./caiman examples/processes.cai` |
| 데스크톱 | [gui](examples/gui.cai) | Tk가 있는 Python으로 `./caiman examples/gui.cai` |

서버 정지는 Ctrl+C입니다. 내장 서버는 로컬 개발용입니다. 예제 두 개가 같은 포트를 동시에 열지 않도록 하나씩 실행하세요.

## 외부 패키지를 쓰는 예제

프로젝트에 `.venv`를 만들고 해당 환경에 설치합니다. 아래 전체 설치 대신 `./caiman add numpy pandas`로 필요한 패키지만 골라도 됩니다. 이 배포본에는 설치된 외부 패키지나 개인 가상환경을 넣지 않았습니다.

~~~sh
./caiman install -r examples/packages/requirements.txt
./caiman examples/packages/analysis.cai
./caiman examples/packages/plot.cai
./caiman examples/packages/iris.cai
./caiman test examples/packages/web_checks.cai
./caiman examples/packages/fastapi_app.cai
~~~

분석, 그래프, 붓꽃 분류, FastAPI와 Flask 로그인 검사 순서입니다. 마지막 명령은 8090 포트에 서버를 열고 기다립니다. [전체 설명서 29장](GUIDE.ko.md#ch29)에서 요청 예시와 주의할 점을 확인하세요.

## 호환 범위

- 기존 `function`, `if`, `for`, `while`과 중괄호 블록도 실행할 수 있어요. VS Code의 **Caiman: 중괄호를 들여쓰기로 변환**은 블록 기호만 바꿔요.

- Python 표준 라이브러리와 설치된 패키지는 `import`로 가져옵니다. 기존 Python 코드는 `.py`로 유지하고 카이만에서 불러올 수 있습니다. 일부 Python 소스 분석 도구, 네이티브 확장, 운영체제별 라이브러리는 개별 호환성 확인이 필요합니다.
- 카이만은 `true`, `false`, `null`, `pick`, `repeat`, `each`, 콜론과 들여쓰기, `//` 주석을 사용합니다. Python의 문법 및 실행 규칙과 다른 부분은 [호환 범위](GUIDE.ko.md#ch34)에 정리했습니다.
- [브라우저 편집기](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman.html)는 오프라인 예제용입니다. 저장소가 임시이며 HTTP는 모의 요청으로 확인합니다. 외부 패키지, 실제 파일 및 네트워크, GUI와 프로세스는 터미널이나 VS Code에서 사용하세요.
- 로컬 코드는 현재 사용자의 권한으로 실행됩니다. 신뢰할 수 있는 소스와 의존성만 실행하세요.

## 소스에서 다시 만들기

실행기와 검증 코드는 Python 표준 라이브러리만 사용합니다. 명령은 이 폴더에서 실행합니다.

| 작업 | 명령과 필요한 도구 |
|---|---|
| 실행기 갱신 | `python3 scripts/build.py` 또는 `make cli` |
| 실행기와 언어 검사 | `make test`. 로컬 임시 포트를 사용하고 종료 시 닫습니다. |
| VSIX | Node.js와 `@vscode/vsce`의 `vsce`가 있는 환경에서 `make extension` |
| AI 제안 처리 검사 | Node.js 20 이상에서 `node --test tests/ai.test.js`. 테스트용 모의 응답으로 실행합니다. |
| VS Code 검사 | `make test-editor`. Mac의 Visual Studio Code와 별도의 일시적인 테스트 프로필을 사용합니다. |
| 브라우저 파일 | `npm ci --ignore-scripts` 후 `make web`. 이미 설치된 Pyodide 경로는 `PYODIDE_DIR`로 지정할 수 있습니다. |
| 설명서 HTML | `markdown-it-py` 4가 있는 Python으로 `make guide` |
| 설명서 실행 예제 | CPython 3.14 이상으로 `make check-guide`. `python3 scripts/check-guide.py GUIDE.en.md`로 영어판도 검사할 수 있습니다. |

[실행기 소스](caiman_lang/) · [개발 도구](scripts/) · [자동 검증](tests/) · [확장 안내](vscode/README.md) · [서드파티 구성 요소](THIRD_PARTY.md)

## License · 라이선스

Caiman's original code, documentation and examples are available under the [MIT License](LICENSE). The offline editor includes third-party components under their respective licenses. See [third-party notices](THIRD_PARTY.md).

카이만 자체 코드와 문서, 예제에는 [MIT 라이선스](LICENSE)가 적용됩니다. 오프라인 편집기에 포함된 Python과 Pyodide의 고지는 [구성 요소 안내](THIRD_PARTY.md)에 있습니다.
