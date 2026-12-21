# Caiman 2.2 언어 설명서

`add(a, b) = a + b`로 함수를 만들고 `pick`으로 값을 골라요. 횟수는 `repeat`, 목록은 `each`로 다뤄요. 여러 줄은 콜론과 들여쓰기로 묶고 파일은 `.cai`로 저장해요.

**처음이라면** 01~06에서 출력, 변수, 입력, 조건부터 익히세요. **반복과 함수**는 07~14, **CLI와 서버**는 15~19, **클래스와 자료 처리**는 20~24, **비동기 작업과 패키지**는 25~28, **앱 만들기와 개발 도구**는 29~34에서 찾을 수 있어요.

<a id="contents"></a>

## 목차

[English edition](GUIDE.en.md) · [파이썬 → 카이만 대조표](#quick) · [문법 색인과 심화 실습 8개](#appendix)

- **시작과 제어 흐름** · [01 · VS Code에서 시작하기](#ch01) · [02 · 출력과 코드 작성 규칙](#ch02) · [03 · 변수와 자료형](#ch03) · [04 · 입력, 변환, 기본 함수](#ch04) · [05 · 연산자와 계산 순서](#ch05) · [06 · pick으로 고르기와 when 조건문](#ch06) · [07 · 반복문과 범위](#ch07)
- **값과 함수** · [08 · 문자열 다루기](#ch08) · [09 · 배열 다루기](#ch09) · [10 · 객체와 값 공유](#ch10) · [11 · 함수, 반환값, 변수 범위](#ch11) · [12 · 수학과 숫자](#ch12) · [13 · 오류 처리](#ch13)
- **모듈, CLI, HTTP** · [14 · 여러 파일로 나누기](#ch14) · [15 · 파일과 JSON](#ch15) · [16 · 명령줄과 대화 모드](#ch16) · [17 · CLI 도구 만들기](#ch17) · [18 · HTTP 백엔드 만들기](#ch18) · [19 · HTTP 클라이언트 만들기](#ch19)
- **클래스와 고급 표현** · [20 · 클래스와 상속](#ch20) · [21 · 함수 인자, 클로저, 데코레이터](#ch21) · [22 · 튜플, 집합, 슬라이스, 컴프리헨션](#ch22) · [23 · 숫자, 연산자, 문자열 서식](#ch23) · [24 · 예외, with, 패턴 매칭](#ch24)
- **비동기와 파이썬 연동** · [25 · 제너레이터와 비동기 작업](#ch25) · [26 · 스레드와 프로세스](#ch26) · [27 · 타입 표시와 데이터 클래스](#ch27) · [28 · Python 모듈과 패키지 설치](#ch28)
- **실전과 개발 도구** · [29 · SQLite와 실제 API 만들기](#ch29) · [30 · CLI, 데이터 분석, 머신러닝, GUI](#ch30) · [31 · 테스트, 서식, 디버깅](#ch31) · [32 · 브라우저에서 바로 실행하기](#ch32) · [33 · 오류 메시지 해결하기](#ch33) · [34 · 호환 범위와 소스 코드](#ch34)

<a id="quick"></a>

## 파이썬에서 카이만으로

이 문서는 파이썬만 아는 사람도 카이만 2.2로 코드를 읽고 쓸 수 있게 만든 실습서예요. 표에서 익숙한 표현을 찾은 뒤 원하는 장으로 넘어가세요. **VS Code에서 ⌘⇧V**를 누르면 마크다운 미리보기가 열려요. [첫 프로그램](examples/first.cai) · [합격 판정](examples/score.cai) · [AI 문법표](AI.md)

| 하고 싶은 일 | Python | Caiman 2.2 |
|---|---|---|
| 값 저장과 출력 | `x = 10`, `print("hi")` | `x = 10`, `print("hi")` |
| 참과 값 없음 | `True, False, None` | `true, false, null` |
| 논리식 | `a and not b` | `a && !b` |
| 값이 없을 때만 대체 | `x if x is not None else 10` | `x ?? 10` |
| 짧은 조건식 | `"Y" if ok else "N"` | `ok ? "Y" : "N"` |
| 한 줄 함수 | `def add(a,b): return a+b` | `add(a,b) = a+b` |
| 여러 줄 함수 | `def show(x):` | `show(x):` |
| 조건 하나 | `if ok:` | `when ok:` |
| 여러 조건에서 값 고르기 | `if / elif / else` 각각에서 결과 저장 | `result = pick score:` 아래에 `>= 80: "합격"`, `else: "불합격"` |
| 횟수 반복 | `for i in range(5):` | `repeat 5 as i:` |
| 항목 반복 | `for item in items:` | `each items as item:` |
| 뒤집힌 정수 범위 | `range(5, 0, -1)` | `5..1` |
| 거르고 변환 | `[n*n for n in nums if n > 0]` | `each nums as n where n > 0: n*n` |
| 조건을 만족할 때까지 | `while not done:` | `repeat until done:` |
| 사전의 선택 필드 | `user.get("name")` | `user.name` 또는 `user["name"]` |
| 몫, 주석 | `a // b`, `# 메모` | `floorDiv(a, b)`, `// 메모` |
| 오류 | `raise ValueError("x")` | `throw ValueError("x")` |
| 예외 잡기 | `except ValueError as e:` | `catch (ValueError as e):` |
| 초기화, 현재 인스턴스 | `def __init__(self, x):`, `self.x` | `init(x):`, `this.x` |
| 비동기 함수 | `async def load():` | `async load():` |
| 표준 라이브러리 | `import sqlite3` | `import sqlite3` |
| 내장 함수에 직접 접근 | `type(x)` | `py.type(x)`. 카이만의 `type(x)`는 이름 문자열을 돌려줘요. |

**처음 옮길 때 조심할 부분**은 `//`, 범위, 반복 변수, 없는 키예요. `//` 뒤는 주석이고 `1..5`는 5를 포함해요. `each`와 `repeat`는 반복이 끝나면 같은 이름의 이전 값을 복원해요. 일반 객체에 없는 키를 읽으면 `null`이에요. `x ?? 10`은 0과 빈 문자열을 그대로 두고 `null`만 바꿔요.

<a id="ch01"></a>

## 01 · VS Code에서 시작하기

GitHub에서 소스를 받았다면 저장소 최상위 폴더에서 `python3 scripts/build.py`를 한 번 실행하세요. [Mac 배포본](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman-2.2.0-Mac.zip)에는 실행기가 이미 들어 있어요.

Mac에서는 압축을 푼 `Caiman-2.2` 폴더를 VS Code로 여세요. 이미 확장이 있다면 바로 [첫 예제](examples/first.cai)를 열어도 돼요. 새로 설치할 때는 **확장** 창의 점 세 개 메뉴에서 **VSIX에서 설치**를 선택하고 [Caiman-2.2.0.vsix](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman-2.2.0.vsix)를 지정하세요. 확장에 카이만 실행기가 들어 있어요. 로컬 실행에는 Python 3.11 이상이 필요해요. 설치 없이 맛보려면 [브라우저 편집기](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman.html)를 열면 돼요.

1. 왼쪽 탐색기에서 `examples/first.cai`를 열고 코드 안을 클릭하세요. 오른쪽 아래 언어 표시가 **Caiman**인지 확인하세요.
2. 오른쪽 위 **▶** 또는 Mac의 **⌘⌥R**을 누르세요. 편집 내용이 저장되고 아래쪽에 전용 터미널이 열려요.
3. 아래 코드를 실행하면 두 줄이 나와요. `qty = 2`를 `qty = 1`로 바꿔 다시 실행해 보세요. 배송비 문구가 달라져요.

~~~caiman
total(price, qty) = price * qty

price = 2500
qty = 2
amount = total(price, qty)

shipping = pick amount:
    >= 5000: "무료 배송"
    else: "배송비 3000원"

print(shipping)
print('상품 합계', amount, '원')
~~~

| 수량 | 첫 줄 | 두 번째 줄 |
|---|---|---|
| 2 | 무료 배송 | 상품 합계 5000 원 |
| 1 | 배송비 3000원 | 상품 합계 2500 원 |

상품 합계에는 배송비가 들어 있지 않아요. 가격과 개수를 곱하는 함수가 먼저 값을 돌려주고, `pick`이 배송 문구를 골라요. 다음으로 [합격 판정과 5번 반복](examples/score.cai)이나 [성적표](examples/grades.cai)를 실행해 보세요.

### 새 파일과 편집 기능

새 코드는 같은 폴더에 `practice.cai` 같은 이름으로 저장하면 돼요. 이 설명서의 코드 블록은 따로 설명한 경우를 제외하고 하나씩 실행하세요.

| 하고 싶은 일 | 방법 |
|---|---|
| 새 파일 만들기 | ⌘⇧P를 누르고 **Caiman: 새 파일 만들기**를 선택한 다음 ⌘S로 저장 |
| 실행 | 편집기에서 ⌘⌥R 또는 **Caiman: 현재 파일 실행** |
| 입력 | `input()` 대기 중에 아래쪽 Caiman 터미널을 클릭하고 입력한 다음 Enter |
| 인자 전달 | 편집기 우클릭 → **Caiman: 인자를 지정하여 실행** |
| 중지 | 편집기 오른쪽 위 **■** 또는 실행 중인 터미널에서 Ctrl+C |
| 오류 확인 | 빨간 밑줄 위에 마우스를 올리거나 **Caiman: 문법 검사** 선택 |
| 함수 정의 확인 | 사용자 함수 이름 위에서 F12로 정의 이동. 마우스를 올리면 인자 확인 |
| 코드 틀 넣기 | 아래의 단어를 입력한 뒤 자동완성 목록에서 코드 조각을 선택. Tab으로 다음 칸 이동 |
| 예전 중괄호 블록 바꾸기 | ⌘⇧P → **Caiman: 중괄호를 들여쓰기로 변환** → 확인한 뒤 저장 |
| 서식 맞추기 | ⇧⌥F로 문서 서식 적용 |
| 디버그 | 줄 번호 왼쪽에 중단점을 찍고 F5로 시작. 추가 설정은 31에서 확인 |

`fn`은 수식 함수, `function`은 여러 줄 함수, `pick`은 결과 선택, `repeat`는 횟수 반복, `each`는 목록 순회, `where`는 배열에서 원하는 항목을 고르는 코드 조각이에요. `fn`과 `var`는 VS Code에서 코드 조각을 찾는 단어예요. 완성된 코드는 `double(n) = n * 2`와 `price = 2500`처럼 보여요. `print`, `class`, `async`, `api`, `cli`도 자동완성 목록에서 찾아보세요.

확장은 현재 파일이 들어 있는 폴더에서 실행해요. `Caiman · first.cai` 터미널은 프로그램 입출력 전용이에요. 셸 명령은 **터미널 → 새 터미널**로 따로 여세요. 실행이 끝나면 종료 코드가 표시돼요. 보통 0이 성공이에요.

### AI에게 카이만 문법 알려주기

편집기에서 `fn`, `pick`, `repeat`, `each`를 입력할 때 보이는 기본 문법 제안은 확장이 직접 제공해요. 이 기능은 AI 계정이 없어도 동작해요.

**다른 AI 채팅에 물어볼 때**는 ⌘⇧P에서 **Caiman: AI용 문법표 복사**를 실행하고 질문 앞에 붙여 넣으세요. [AI.ko.md](AI.ko.md)에는 문법과 실행 가능한 예제가 들어 있어요. 복사 명령은 작성 중인 파일을 읽거나 전송하지 않아요. 파일을 폴더에 두는 것만으로 모든 AI가 그 문서를 읽는다고 가정하면 안 돼요.

**VS Code에서 한 번 제안받으려면** 아래 순서로 진행하세요.

1. `.cai` 파일에 원하는 동작을 주석으로 적고, 다음 줄이나 이어 쓸 줄 끝에 커서 하나를 두세요.
2. ⌘⇧P → **Caiman: AI 코드 제안**을 누르고 모델을 고르세요. VS Code에서 사용할 수 있는 언어 모델이 필요해요. 모델이 없으면 문법표 복사로 안내해요.
3. 카이만 문법표와 함께 보낼 코드 조각을 확인하세요. 최대 앞 510자, 뒤 170자예요. 민감한 내용이 보이면 취소하세요. **이번 한 번 보내기**는 인라인 제안, **보내고 확인창으로 보기**는 확인창에서 검토한 뒤 **코드 삽입**을 누르는 방식이에요. 두 버튼 모두 선택한 모델에 한 번만 요청해요. 제공자에 따라 로그인, 승인이나 사용량 차감이 있을 수 있어요.
4. 확장이 제안을 끼워 넣은 전체 파일의 문법을 로컬에서 검사해요. 회색 제안이 보이면 Tab으로 적용하고 Esc로 닫을 수 있어요. 인라인 제안을 껐다면 별도 확인창이 열려요.
5. 문법 검사로 결과의 정확성까지 확인할 수는 없어요. 변경 내용을 읽고 필요한 테스트를 실행하세요. 이미 파일에 문법 오류가 있으면 제안도 검사에서 멈출 수 있어요.

아래 두 줄을 작성한 뒤, 그 아래 빈 줄에서 제안을 요청해 보세요.

~~~caiman
scores = [73, 85, 92, 66, 100]
// 80점 이상인 점수만 모아 한 번에 출력해 줘
~~~

가능한 결과 중 하나는 `print(each scores as n where n >= 80: n)`이에요. 실행하면 `[85, 92, 100]`이 나와요. 모델은 요청할 때만 선택하고, 카이만 확장은 키 입력에 따라 모델을 호출하거나 제안 코드를 자동으로 실행하지 않아요. [VS Code 언어 모델 API](https://code.visualstudio.com/api/extension-guides/ai/language-model)

<a id="ch02"></a>

## 02 · 출력과 코드 작성 규칙

~~~caiman
print("문자열")
print('작은따옴표도 돼요')
print("이름", "지우", "나이", 20)
print()
print("줄 하나\n줄 둘")
print('그가 "안녕"이라고 했다.')
~~~

- `print(...)`는 값을 받은 순서대로 공백 한 칸씩 넣어 출력한 뒤 줄을 바꿔요. 빈 괄호는 빈 줄 하나예요.
- `print`는 출력 문장이에요. 괄호가 필요해요. `print(1, 2, sep="-", end="!")`는 줄바꿈 없이 `1-2!`를 출력해요. `file=`과 `flush=`도 쓸 수 있어요. `x = print("안녕")` 같은 식으로 결과를 저장할 수 없어요.
- 문자열은 곧은 큰따옴표나 작은따옴표로 감싸요. `“ ”`처럼 굽은 따옴표는 구분자로 쓸 수 없어요. 여러 줄이 필요하면 `"""여러 줄"""`처럼 같은 따옴표 세 개로 시작하고 닫아요.
- `\n`은 줄바꿈, `\t`는 탭, `\r`은 줄 맨 앞으로 이동, `\\`는 역슬래시 하나, `\"`와 `\'`는 따옴표 문자예요.
- 문장은 보통 한 줄에 하나씩 써요. 한 줄에 여러 문장을 쓰려면 `;`로 나눠요.
- **블록을 열 때**는 `repeat 3:`처럼 줄 끝에 콜론을 붙이고 Enter를 눌러요. 그 안의 코드는 공백 4칸으로 들여쓰세요. 같은 블록의 줄은 같은 위치에 맞춰요. 탭과 공백을 섞지 마세요.
- **블록을 마칠 때**는 다음 줄에서 Shift+Tab으로 한 단계 돌아오세요. `pick` 안의 `else`는 다른 선택지와 같은 위치에 써요. `when`의 `else`는 `when`과 같은 위치에 써요. 빈 줄과 주석은 블록을 끝내지 않아요. 아직 내용을 쓰지 않을 때는 들여쓴 줄에 `pass`를 적으세요.
- `{name: "지우"}`처럼 객체를 만들거나 `{1, 2, 3}`처럼 집합을 만들 때는 중괄호를 그대로 써요.
- `//`와 `#`은 줄 끝까지 주석이에요. 여러 줄 주석 문법은 없어요. 괄호나 대괄호 안에서는 여러 줄에 걸쳐 값을 쓸 수 있어요.

~~~caiman
// 두 줄에 걸친 하나의 식
amount = (2500 * 2
    + 3000)
print(amount)  # 8000
~~~

<a id="ch03"></a>

## 03 · 변수와 자료형

~~~caiman
이름 = "하늘"
price = 2500
qty = 2
amount = price * qty
qty += 1

print(이름, amount)    // 하늘 5000
print(price * qty)    // 7500
print(type(price))    // number
~~~

`=`는 오른쪽 식을 계산한 결과를 왼쪽에 저장해요. 이미 있는 이름에 새 값을 대입하면 갱신돼요. `qty`가 나중에 바뀌어도 먼저 계산한 `amount`는 그대로예요. 배열과 객체를 대입하면 같은 대상을 공유해요.

이름은 한글이나 영문 같은 글자 또는 밑줄로 시작할 수 있어요. 그 뒤에는 숫자도 쓸 수 있어요. `user`와 `User`는 달라요. 이름에는 공백을 쓸 수 없어요. 선언하지 않은 이름을 읽으면 실행 오류예요.

| type(x) 결과 | 예 | 뜻 |
|---|---|---|
| `number` | `0`, `-12`, `3.5`, `2e3` | 정수와 소수를 다루는 숫자 |
| `string` | `"안녕"`, `'Kai'` | 문자열 |
| `bool` | `true`, `false` | 참과 거짓 |
| `null` | `null` | 값 없음 |
| `array` | `[10, 20]` | 순서가 있는 목록 |
| `object` | `{id: 1, name: "Kai"}` | 키로 값을 찾는 객체 |
| `range` | `1..5` | 시작과 끝을 포함하는 정수 범위 |
| `function` | `number`, 직접 정의한 함수의 이름 | 호출 가능한 값 |
| `module` | `fs`, `math`, `http`, `json` | 내장 기능 묶음 |
| `response` | `response(201, {ok: true})` | 라우트에서 상태 코드와 본문을 함께 돌려주는 값 |
| `tuple`, `set` | `(2, 3)`, `{2, 3}` | 값의 묶음과 중복을 없앤 집합 |
| `bytes`, `bytearray` | `b"OK"`, `bytearray(4)` | 바이트열과 수정 가능한 바이트열 |
| `complex` | `3 + 4j` | 복소수 |
| `class` 또는 클래스 이름 | `type(int)`, `type(Cart())` | 클래스 자체와 클래스가 만든 값. 예제는 20에 있어요. |

### 미리 정해진 이름

`print function return if else while for of break continue true false null try catch throw import listen exit with finally class async await yield assert del global nonlocal`은 문법이 쓰는 이름이에요. `pick`, `when`, `repeat`, `until`, `each`, `where`, `match`, `case`, `default`, `as`, `from`, `extends`, `in`, `is`, `pass` 같은 단어는 문맥에 따라 특별한 의미가 있어요. 파일에서 `args`와 `req`에 직접 대입하지 마세요. `_c_`로 시작하는 이름은 실행기가 써요. 내장 함수도 같은 이름의 지역 변수로 가릴 수 있으니 이름이 겹치지 않게 정하세요.

<a id="ch04"></a>

## 04 · 입력, 변환, 기본 함수

~~~caiman
name = input("이름을 입력하세요. ").trim()
qty = number(input("몇 개 살까요? "))
print(name + "님의 주문 금액은", qty * 2500, "원입니다.")
~~~

터미널에 `민수`를 입력하고 Enter, 다음 줄에 `3`을 입력하고 Enter를 누르면 `민수님의 주문 금액은 7500 원입니다.`가 나와요. 숫자를 입력해도 `input()`은 문자열을 돌려줘요. 곱셈 전에 `number()`를 써야 해요.

| 사용법 | 동작 |
|---|---|
| `input()`, `input("질문")` | 한 줄을 읽어요. 질문을 주면 줄바꿈 없이 먼저 출력해요. 입력이 끝났으면 실행 오류예요. |
| `stdin()` | 남은 표준 입력을 끝까지 한 문자열로 읽어요. 직접 입력하는 경우 빈 줄에서 Ctrl+D로 끝내요. |
| `number(x)` | 숫자나 숫자 형식 문자열을 숫자로 바꿔요. 양쪽 공백은 무시해요. `number("3개")`는 오류예요. |
| `string(x)` | 값을 표시용 문자열로 바꿔요. JSON 전송에는 `json.stringify`를 사용하세요. |
| `type(x)` | 자료형 이름을 문자열로 돌려줘요. |
| `keys(obj)` | 객체의 키를 정렬한 배열로 돌려줘요. |
| `env("PORT")` | 환경 변수 문자열을 읽고, 없으면 `null`을 돌려줘요. |
| `warn(x)` | 값 하나를 표준 오류로 출력해요. |
| `exit(code)` | CLI 본문에서 0~255 사이의 정수로 프로그램을 끝내요. |
| `response(code, data)` | HTTP 응답 값을 만들어요. 자세한 사용법은 18을 보세요. |

<a id="ch05"></a>

## 05 · 연산자와 계산 순서

~~~caiman
n = 10
n += 5
n *= 2
n--
print(n)             // 29
print(7 / 2, 7 % 2)  // 3.5 1
print(2 ** 3)        // 8
print("★" * 3)       // ★★★
~~~

| 종류 | 기호와 사용법 |
|---|---|
| 대입 | `=`로 저장해요. `+=`, `-=`, `*=`, `/=`, `%=`는 기존 값으로 계산해서 다시 저장해요. |
| 증감 | `n++`, `n--`는 각각 1을 더하고 빼요. 독립된 문장이나 for의 마지막 칸에 써요. |
| 사칙 연산 | `+`, `-`, `*`, `/`를 써요. `/`는 소수까지 계산해요. |
| 나머지와 거듭제곱 | `%`는 나머지, `**`는 거듭제곱이에요. `-7 % 3`은 -1이에요. |
| 연결과 합치기 | 문자열 + 문자열, 배열 + 배열, 객체 + 객체를 지원해요. 객체의 중복 키는 오른쪽 값이 이겨요. |
| 문자열 반복 | `"ab" * 3`은 `"ababab"`예요. 오른쪽은 0 이상의 정수예요. |
| 비교 | `==`, `!=`, `<`, `<=`, `>`, `>=`. 배열과 객체의 동등성은 내용까지 비교해요. 순서 비교는 숫자끼리 또는 문자열끼리 해요. |
| 논리 | `&&`는 AND, `\|\|`는 OR, `!`는 참과 거짓을 뒤집어요. |
| 기본값 | `x ?? y`는 x가 null일 때만 y를 계산해요. |
| 범위 | `a..b`는 양 끝을 포함하는 정수 범위예요. |

우선순위는 높은 순으로 **호출·필드·인덱스**, `await`, `**`, 단항 `+ - ! ~`, `* / % @`, `+ -`, `..`, `<< >>`, `&`, `^`, `|`, 비교와 포함 검사, `&&`, `||`, `??`, `조건 ? 참 : 거짓`, `:=`예요. `2 ** 3 ** 2`는 512이고 `-2 ** 2`는 -4예요. 헷갈리면 괄호를 쓰세요.

문자열에 숫자를 바로 더하면 오류예요. `"총 " + string(3) + "개"`처럼 바꾸거나 `print("총", 3, "개")`로 출력하세요. `//`는 주석이라서 몫이 필요하면 `floorDiv(7, 2)`처럼 쓰세요.

<a id="ch06"></a>

## 06 · pick으로 고르기와 when 조건문

### 결과를 변수에 담기

~~~caiman
add(a, b) = a + b

score = add(60, 25)
result = pick score:
    >= 80: "합격"
    else: '불합격'
print(result)
~~~

`score`는 85이므로 `합격`이 나와요. 25를 15로 바꾸면 `불합격`이 나와요. [같은 예제 열기](examples/score.cai)

- `pick` 뒤에 **무엇을 비교할지** 한 번 써요. 위에서부터 처음 맞는 줄의 값을 골라요. 뒤쪽 조건과 결과는 계산하지 않아요.
- 콜론 왼쪽에는 `80`처럼 정확한 값, `>= 80`처럼 비교, `80..89`처럼 양쪽 끝을 포함한 정수 범위, `in ["가", "나"]`처럼 포함 조건을 쓸 수 있어요. `null`, `true`, `false`도 값이에요.
- `else`는 앞에서 맞는 줄이 없을 때 쓰는 기본값이에요. 결과를 변수에 넣거나 함수에서 돌려줄 때는 마지막에 꼭 적으세요. `else`는 다른 선택지와 같은 위치에 맞춰요.

### 고르는 규칙을 함수로 만들기

~~~caiman
grade(score) = pick score:
    90..100: "A"
    80..89: "B"
    0..79: "C"
    else: "점수 오류"

print(grade(85))    // B
print(grade(101))   // 점수 오류
~~~

`grade(85)`를 부르면 선택된 값이 그대로 돌아와요. 한 줄 함수의 `=` 뒤에는 값이 되는 식을 넣어요. `print`로 출력할 때는 위처럼 함수를 불러서 그 결과를 전달하세요. 함수는 [11장](#ch11)에서 자세히 배워요.

### 동작을 직접 고르기

~~~caiman
command = "save"
pick command:
    "open": print("열기")
    "save":
        print("저장 시작")
        print("완료")
    else: print("알 수 없는 명령")
~~~

이번에는 조건에 따라 실행할 문장을 적었어요. 한 문장은 콜론 옆에, 여러 문장은 다음 줄에 한 단계 더 들여써요. 아무 일도 하지 않고 넘어가려면 `else`를 생략해도 돼요. 선택지를 여는 `pick`은 다음 줄부터 들여쓰세요.

### 조건이 서로 다를 때

~~~caiman
stock = 3
qty = 5
message = pick:
    qty <= 0: "수량을 확인하세요"
    qty > stock: "재고 부족"
    else: "주문 가능"
print(message)
~~~

`pick:`만 쓰면 각 줄에서 조건을 처음부터 끝까지 적어요. 한 가지 조건만 확인할 때는 `when`을 쓸 수 있어요.

~~~caiman
n = 3
when n > 0: print("양수")

when n == 0:
    print("영")
else when n % 2 == 0:
    print("짝수")
else:
    print("홀수")
~~~

`when` 뒤에 조건을 바로 쓰세요. 추가 조건인 `else when`과 나머지 경우인 `else`는 생략해도 돼요. 같은지 비교할 때는 `==`를 사용해요. 범위 비교는 `0 <= score && score <= 100` 또는 `0 <= score <= 100`으로 써요.

### 값이 비어 있을 때

거짓으로 판단하는 값은 `false`, `null`, 숫자 0, 빈 문자열, 빈 배열, 빈 객체, 빈 튜플과 빈 집합 등이에요. 문자열 `"0"`과 `"false"`는 내용이 있으므로 참이에요.

~~~caiman
user = {name: "", points: 0}
print(user.nickname ?? "손님")  // 손님
print(user.name || "익명")      // 익명
print(user.points ?? 100)       // 0
print(user.points || 100)       // 100

when user.name && user.name.length > 1:
    print(user.name)
~~~

`a && b`는 a가 거짓이면 a를 돌려주고 그 밖에는 b를 평가해요. `a || b`는 a가 참이면 a를 돌려주고 그 밖에는 b를 평가해요. 결과가 숫자나 문자열일 수도 있어요. `??`는 0, false, 빈 문자열도 보존해요. 선언하지 않은 변수의 이름 자체를 `??`로 대신할 수는 없어요.

<a id="ch07"></a>

## 07 · 반복문과 범위

### repeat로 원하는 횟수만큼 실행하기

~~~caiman
repeat 3:
    print("안녕")

repeat 5 as i:
    print(i)
~~~

처음에는 `안녕`을 세 번 출력해요. 두 번째는 0, 1, 2, 3, 4를 한 줄씩 출력해요. `as i`에서 `i`는 0부터 세는 순서 번호예요. 이름은 바꿀 수 있어요. 번호가 필요 없다면 생략해요. 횟수에는 0 이상의 정수를 쓰고 0이면 한 번도 실행하지 않아요. `repeat count:`처럼 변수도 쓸 수 있어요.

### each로 항목 하나씩 꺼내기

~~~caiman
each ["사과", "배", "귤"] as fruit:
    print(fruit)

each "카이만" as ch: print(ch)

each 1..5 as n:
    print("★" * n)
~~~

`each` 뒤에는 목록, `as` 뒤에는 한 항목을 부를 이름을 써요. 배열, 문자열, 범위, 객체의 키와 반복할 수 있는 값을 순서대로 읽어요. 배열은 반복을 시작할 때의 항목을 사용해요. 중간에 새로 추가한 값은 이번 반복에 들어오지 않아요. `each`와 `repeat`의 반복 변수는 반복이 끝나면 이전 값으로 돌아가요. 새로 만든 반복 변수는 사라져요.

### where로 거르고 새 배열 만들기

~~~caiman
scores = [73, 85, 92, 66, 100]
each scores as n where n >= 80:
    print("통과", n)

passed = each scores as n where n >= 80: n
print(passed)  // [85, 92, 100]

squares = each 1..4 as n: n * n
print(squares)  // [1, 4, 9, 16]
~~~

`each`로 시작하면 항목마다 문장을 실행해요. `변수 = each ...`는 콜론 오른쪽 값을 새 배열에 모아요. `where`는 선택이에요. 원래 배열은 유지돼요. 값 하나를 만드는 식이 길면 다음 줄에 들여써도 돼요. [성적표 예제](examples/grades.cai)와 [결제 합계 예제](examples/filter.cai)에서 응용해 보세요.

~~~caiman
orders = [
    {price: 2500, qty: 2, paid: true},
    {price: 900, qty: 1, paid: false}
]
amounts = each orders as order where order.paid:
    order.price * order.qty
print(amounts.sum())  // 5000
~~~

### 반복을 건너뛰거나 끝내기

~~~caiman
each 1..10 as n:
    when n == 2: continue
    when n == 5: break
    print(n)
~~~

1, 3, 4가 한 줄씩 나와요. `continue`는 다음 항목으로 넘어가요. `break`는 가장 가까운 반복문 하나를 끝내요. 반복문과 같은 위치의 `else:`는 `break` 없이 끝났을 때 실행돼요.

### 조건이 맞을 때까지 반복하기

~~~caiman
n = 3
repeat until n == 0:
    print(n)
    n--
print("출발!")
~~~

`repeat until`은 조건이 참이 되면 멈춰요. `repeat while n > 0:`은 조건이 참인 동안 실행해요. 두 방식 모두 매번 시작하기 전에 조건을 확인해요. 반복 안에서 조건이 바뀌게 하거나 `break`를 사용하세요.

### 범위 사용하기

~~~caiman
r = 5..2
print(r.length)        // 4
print(r[0], r[-1])     // 5 2
print(r.toArray())     // [5, 4, 3, 2]
print((1..10).toArray().sum())  // 55
~~~

`1..3`은 1, 2, 3이에요. `3..1`은 3, 2, 1이에요. `2..2`는 2 한 번이에요. `0..-1`도 두 번 반복해요. 빈 배열일 수 있으면 `each items as item:` 또는 `repeat items.length as i:`를 쓰세요. `.toArray()`는 범위를 실제 배열로 만들어요. 간격을 2 이상으로 정하려면 `each range(1, 10, 2) as n:`처럼 쓸 수 있어요. `range`는 끝값 10을 제외해요.

<a id="ch08"></a>

## 08 · 문자열 다루기

~~~caiman
raw = "  Apple,Kiwi,Banana  "
fruits = raw.trim().toLowerCase().split(",")
print(fruits[0])             // apple
print(fruits.join(" / "))    // apple / kiwi / banana
print("카이만"[-1])           // 만
~~~

문자열은 직접 한 칸을 바꿀 수 없어요. 변환 결과를 계속 쓰려면 `text = text.trim()`처럼 다시 저장하세요. 길이와 위치는 유니코드 코드 포인트 단위예요. 눈에 하나로 보이는 이모지가 여러 칸인 경우도 있어요.

| 사용법 | 결과 또는 동작 |
|---|---|
| `"가나다".length` | 3. 괄호 없이 읽는 속성이에요. |
| `"가나다"[0]`, `"가나다"[-1]` | 첫 글자 가, 마지막 글자 다 |
| `" abc ".trim()` | 양쪽 공백을 지운 `"abc"` |
| `"KaI".toLowerCase()` | `"kai"` |
| `"KaI".toUpperCase()` | `"KAI"` |
| `"a,b,".split(",")` | `["a", "b", ""]` |
| `"a   b".words()` | 연속 공백을 건너뛰어 `["a", "b"]` |
| `"a\nb\n".lines()` | 줄 끝 문자를 뺀 `["a", "b"]` |
| `"caiman".includes("aim")` | true |
| `"caiman".startsWith("ca")` | true |
| `"main.cai".endsWith(".cai")` | true |
| `"abcd".slice(1, 3)` | 인덱스 1부터 3 직전까지인 `"bc"` |
| `"abcd".slice(-2)` | 뒤에서 두 글자인 `"cd"` |

`.slice(start, end)`의 end를 빼면 끝까지 가져와요. 음수 인덱스는 뒤에서 세고 양쪽 경계를 벗어난 slice 인자는 범위 안으로 조정해요. 단일 위치를 읽는 `text[i]`는 범위를 벗어나면 오류예요.

<a id="ch09"></a>

## 09 · 배열 다루기

~~~caiman
scores = [70, 80, 90]
scores[0] = 75
scores.push(100)
print(scores.length)                // 4
print(scores[-1])                    // 100
print(scores.sum() / scores.length)  // 86.25
last = scores.pop()
print(last, scores)                  // 100 [75, 80, 90]
~~~

| 사용법 | 동작 |
|---|---|
| `a.length` | 항목 수 |
| `a[0]`, `a[-1]` | 첫 항목, 마지막 항목. 범위 밖은 오류 |
| `a[i] = x` | 이미 있는 칸을 교체해요. 새 칸은 push로 추가해요. |
| `a.push(x)` | 원본 끝에 하나 추가하고 새 길이를 돌려줘요. |
| `a.pop()` | 원본 마지막 항목을 빼서 돌려줘요. 비어 있으면 null이에요. |
| `a.includes(x)` | 같은 내용의 항목이 있으면 true |
| `a.join(", ")` | 모든 항목이 문자열일 때 구분자로 이어요. 숫자 배열은 먼저 `a.map(string)`을 사용하세요. |
| `a.slice(start, end)` | 끝 위치를 제외한 새 배열. end를 빼면 마지막까지 복사해요. |
| `a.map(f)` | 항목마다 함수 f를 한 번씩 호출하고 결과를 새 배열에 담아요. |
| `a.filter(f)` | 함수 f의 결과가 참으로 판단되는 원래 항목만 새 배열에 담아요. |
| `a.sum()` | 모든 숫자를 더해요. 빈 배열은 0이에요. |
| `a + b` | 두 배열을 순서대로 이어 붙인 새 배열이에요. |

### 함수로 걸러 내고 변환하기

~~~caiman
even(n) = n % 2 == 0

square(n) = n * n

numbers = [1, 2, 3, 4, 5]
squares = numbers.filter(even).map(square)
print(squares)          // [4, 16]
print(squares.sum())    // 20
print(numbers.map(string).join("-"))  // 1-2-3-4-5
~~~

`.map(square)`는 함수 자체를 넘겨요. `.map(square())`는 인자 없이 square를 먼저 호출하므로 이 예제에서는 오류예요. map과 filter가 전달하는 인자는 현재 항목 한 개예요.

<a id="ch10"></a>

## 10 · 객체와 값 공유

~~~caiman
user = {name: "지우", points: 10, "home-city": "서울"}
user.points += 5
user.active = true
field = "name"
print(user[field], user["home-city"])  // 지우 서울
print(user.nickname ?? "손님")         // 손님

each keys(user) as key:
    print(key, user[key])
~~~

키와 값을 `:`로 나누고 필드 사이에 쉼표를 써요. 키가 이름 규칙에 맞으면 따옴표를 생략할 수 있어요. 키에 공백이나 하이픈이 있으면 문자열로 적어요. `obj.name`과 `obj["name"]`은 같은 필드를 찾아요. `obj[key]`는 변수 key의 문자열 값을 사용해요. 없는 필드의 값은 null이에요. 필드 수는 `keys(obj).length`로 구해요.

~~~caiman
a = [{qty: 1}]
b = a
b.push({qty: 2})
print(a.length)          // 2

c = a.slice(0)
c[0].qty = 7
print(a[0].qty)          // 7

base = {theme: "light", size: 16}
settings = base + {theme: "dark"}
print(settings.theme, base.theme)  // dark light
~~~

`b = a`는 같은 배열을 가리켜요. `a.slice(0)`은 바깥 배열을 복사하고 안쪽 객체는 공유해요. 객체끼리 더하면 새 객체가 생기며 같은 키에는 오른쪽 값이 들어가요. 안쪽 객체는 여전히 공유돼요.

<a id="ch11"></a>

## 11 · 함수, 반환값, 변수 범위

~~~caiman
discount(price, percent) = math.round(price * (100 - percent) / 100)

show(price):
    print("판매가", price, "원")

finalPrice = discount(10000, 10)
show(finalPrice)    // 판매가 9000 원
~~~

- `discount(price, percent) = 식`처럼 쓰면 함수를 호출할 때 오른쪽을 계산해 결과를 돌려줘요. `=` 다음에 `return`을 넣지 않아요.
- 여러 문장이 필요하면 `show(price):` 다음 줄에 본문을 들여써요. 함수 안에서 다른 함수를 정의할 수도 있어요. 매개변수가 없으면 괄호만 써요.
- 최상위의 단순한 함수는 파일에서 선언보다 위에 있는 코드도 부를 수 있어요. 매개변수 기본값, 데코레이터, 타입 표시가 있는 함수와 클래스는 먼저 정의하세요.
- `return 값`은 즉시 함수를 끝내고 결과를 돌려줘요. `return`만 쓰거나 끝까지 도달하면 null이에요. `return a, b`로 두 값을 튜플로 묶어 돌려줄 수 있어요.
- 함수 안에서 대입하면 기본적으로 지역 변수가 돼요. 매개변수, 지역 변수, 감싼 함수의 변수, 전역 변수, 내장 이름 순으로 값을 찾아요. 바깥 변수를 직접 변경하려면 21의 `nonlocal`과 `global`을 확인하세요.
- 함수에 배열이나 객체를 전달하면 그 안의 값을 바꿀 수 있어요. 함수 이름을 다른 변수에 저장하거나 함수의 인자로 넘길 수도 있어요.

~~~caiman
count = 1
change(box):
    count = 99
    box.value += 1
    return count

box = {value: 10}
print(change(box))    // 99
print(count)          // 1
print(box.value)      // 11
~~~

### 재귀

~~~caiman
factorial(n):
    when n <= 1:
        return 1
    return n * factorial(n - 1)
print(factorial(5))  // 120
~~~

자기 자신을 호출할 수 있어요. 무한히 내려가지 않도록 먼저 종료 조건을 두세요. 기본값, 인자 이름으로 호출하기, 익명 함수는 21에서 이어져요.

<a id="ch12"></a>

## 12 · 수학과 숫자

`math`는 처음부터 쓸 수 있어요. 별도 import가 필요 없어요.

| 함수 | 예와 결과 |
|---|---|
| `math.abs(x)` | `math.abs(-3)`은 3 |
| `math.floor(x)` | `math.floor(-1.2)`는 -2 |
| `math.ceil(x)` | `math.ceil(-1.2)`는 -1 |
| `math.round(x)` | 가장 가까운 정수로 반올림해요. 정확히 절반이면 0에서 멀어져요. `math.round(-2.5)`는 -3 |
| `math.sqrt(x)` | `math.sqrt(81)`은 9. 음수는 오류 |
| `math.min(a, b)` | 숫자 두 개 중 작은 값 |
| `math.max(a, b)` | 숫자 두 개 중 큰 값 |

정수는 메모리 범위에서 큰 값을 정확하게 다뤄요. `2 ** 100`도 정수로 유지돼요. 소수 계산에서는 반올림 오차가 생길 수 있어요. 정확한 십진 계산은 23의 `Decimal`을 참고하세요. `math.pi`, `math.sin`, `math.log`, `math.gcd` 등도 바로 쓸 수 있어요.

<a id="ch13"></a>

## 13 · 오류 처리

~~~caiman
parseQty(text):
    qty = number(text)
    when qty < 1 || qty % 1 != 0:
        throw "수량은 1 이상의 정수여야 해요."
    return qty

try:
    qty = parseQty(input("수량을 입력하세요. "))
    print("상품 합계", qty * 2500, "원")
catch (err):
    warn(err)
~~~

`try` 안에서 실행 오류가 나면 남은 문장을 건너뛰고 `catch (err)`로 가요. err는 메시지 문자열이에요. `throw 값`으로 직접 오류를 만들 수 있어요. 파일 읽기 실패, 잘못된 숫자 변환, 0으로 나누기 등도 처리할 수 있어요. 문법 오류는 실행 전에 걸러져요. 예외 종류별 처리와 정리 작업은 24를 보세요. 이미 실행된 대입이나 파일 쓰기는 자동으로 취소되지 않아요.

`warn(x)`는 표준 오류로 메시지를 보내고 실행을 계속해요. CLI를 실패로 끝내려면 본문에서 `exit(1)`을 호출하세요. 함수와 라우트 안에서는 `return`이나 `throw`를 사용하세요.

<a id="ch14"></a>

## 14 · 여러 파일로 나누기

같은 폴더에 아래 두 파일을 저장하세요. **실행할 파일은 두 번째 파일**이에요.

### prices.cai

~~~caiman
subtotal(price, qty) = price * qty

shipping(amount):
    when amount >= 5000:
        return 0
    return 3000
~~~

### order.cai

~~~caiman
import "prices.cai"

amount = subtotal(2500, 1)
print("상품 합계", amount)
print("배송비", shipping(amount))
print("결제 금액", amount + shipping(amount))
~~~

결제 금액은 5500이에요. `import "prices.cai"`는 가져오는 소스 파일이 있는 폴더를 기준으로 경로를 찾아요. 불러온 함수는 `subtotal(...)`처럼 직접 호출해요. 모듈 안에 상수와 클래스도 넣을 수 있어요. 같은 파일에서 서버를 바로 켜는 `listen`과 최상위 `await`는 가져올 모듈에 둘 수 없어요.

같은 경로는 한 번만 불러와요. A가 B를 가져오고 B가 다시 A를 가져오는 순환 관계나 직접 가져온 함수 이름 충돌은 오류예요. VS Code가 다른 파일의 함수 정의를 찾으려면 변경한 모듈을 먼저 저장하세요.

<a id="ch15"></a>

## 15 · 파일과 JSON

### UTF-8 텍스트 파일

~~~caiman
path = "practice-notes.txt"
when !fs.exists(path):
    fs.write(path, "카이만 연습장\n")
fs.append(path, "오늘 한 줄 작성\n")
print(fs.read(path).trim())
~~~

첫 실행에서 파일을 만들고, 이후 실행할 때마다 한 줄을 더해요. 예제에 쓸 파일 이름은 기존 작업과 겹치지 않게 고르세요.

| 함수 | 동작 |
|---|---|
| `fs.exists(path)` | 경로가 있으면 true, 없으면 false예요. 접근 오류가 생기면 예외가 날 수 있어요. |
| `fs.read(path)` | UTF-8 텍스트 전체를 문자열로 읽어요. 경로가 `"-"`이면 표준 입력을 읽어요. |
| `fs.write(path, text)` | 파일이 없으면 만들고 이미 있으면 내용을 **전부 교체**해요. |
| `fs.append(path, text)` | 파일 끝에 추가해요. 파일이 없으면 만들어요. 줄바꿈도 직접 넣으세요. |

경로와 쓸 내용은 문자열이에요. 쓰기와 추가의 반환값은 null이에요. 상위 디렉터리는 미리 있어야 해요. `fs`의 상대 경로는 현재 작업 폴더 기준이에요. 확장의 ▶로 실행하면 현재 파일이 들어 있는 폴더, 셸에서 실행하면 명령을 실행한 폴더예요.

### JSON 문자열과 카이만 값

~~~caiman
raw = '{"name":"Kai","paid":true,"prices":[2500,800]}'
order = json.parse(raw)
order.total = order.prices.sum()
print(order.name, order.total)  // Kai 3300
print(json.stringify(order, true))
~~~

- `json.parse(text)`는 JSON 문자열을 카이만 값으로 바꿔요. JSON 내부의 문자열과 키는 큰따옴표로 감싸요. 예제는 바깥에 작은따옴표를 써서 큰따옴표를 그대로 적었어요.
- `json.stringify(value)`는 한 줄의 JSON 문자열을 만들어요. `json.stringify(value, true)`는 두 칸 들여쓰기를 넣어요.
- 문자열, 숫자, bool, null, 배열, 객체를 담을 수 있어요. 범위는 먼저 `.toArray()`를 호출하세요. 함수와 모듈은 JSON으로 변환할 수 없어요.
- 저장은 `fs.write("data.json", json.stringify(order))`, 읽기는 `json.parse(fs.read("data.json"))`처럼 조합해요.

<a id="ch16"></a>

## 16 · 명령줄과 대화 모드

### Mac에서 명령 실행하기

**VS Code의 ▶를 쓸 때는 명령이 필요 없어요.** 셸에서는 배포본의 `caiman` 파일이 보이는 `Caiman-2.2` 폴더에 들어가세요. VS Code에서 이 폴더를 열고 **터미널 → 새 터미널**을 선택하면 돼요. 아래 명령은 한 줄씩 실행하세요.

~~~sh
./caiman --version
./caiman check examples/first.cai
./caiman examples/first.cai
./caiman -e 'print("안녕")'
./caiman
~~~

VS Code 확장은 시스템 전체의 명령 검색 경로를 바꾸지 않아요. 다른 프로젝트에서는 `caiman` 실행 파일 하나를 그 폴더에 복사해서 `./caiman main.cai`처럼 쓰거나 실행 파일의 절대 경로를 사용하세요. `python3 caiman.pyz main.cai`처럼 Python을 직접 골라도 돼요.

### 실행기의 전체 옵션

아래 표의 항목은 실행 파일 경로 뒤에 붙이는 부분이에요.

| 인자 | 작업 |
|---|---|
| `파일.cai` 또는 `파일.cai 인자1 인자2` | 파일 실행. 남은 인자는 문자열 배열 args로 전달 |
| `-e 'print(6 * 7)'` | 코드를 바로 실행. 뒤에 인자도 전달 가능 |
| `check 파일.cai`, `--check 파일.cai` | 파일과 import 대상의 문법, 알려진 함수의 인자 수 검사. 프로그램은 실행하지 않아요. |
| `check -` | 표준 입력의 소스 검사 |
| `check --stdin 경로` | 편집기용 검사. 입력으로 받은 소스를 해당 경로 기준으로 해석하고 Problem과 Symbols를 담은 JSON을 출력해요. |
| `-` | 표준 입력 전체를 소스 코드로 읽어 실행 |
| 인자 없음 | 터미널에서는 대화 모드, 파이프로 받은 입력은 소스로 실행 |
| `-i` | 대화 모드 시작 |
| `--version`, `-v` | 버전 표시 |
| `--help`, `-h` | 사용법 표시 |
| `-m 이름` | 패키지, 모듈, 도구 실행. `./caiman -m examples.cart` |
| `venv`, `doctor` | 현재 폴더에 가상환경 만들기, 현재 실행 환경 확인 |
| `add`, `install`, `list`, `freeze`, `remove`, `pip` | 프로젝트 패키지 관리. 28 참조 |
| `test [경로]`, `watch 파일.cai` | 자동 테스트, 파일 저장 시 재실행 |
| `fmt [--check 또는 --write] 파일.cai` | 코드 정리, 서식 검사, 파일에 적용 |

### 대화 모드

`cai>`가 보이면 카이만 코드를 한 줄씩 입력하세요. 프롬프트 자체는 입력하지 않아요. 변수와 함수가 같은 세션 동안 유지돼요. 파일 실행에서는 결과를 보려면 `print`를 써야 해요. 대화 모드에서는 최상위 식의 값도 바로 보여 줘요.

~~~text
cai> price = 2500
cai> qty = 2
cai> price * qty
5000
cai> :quit
~~~

`:help`는 도움말, `:cancel`은 작성 중인 블록 취소, `:quit` 또는 `:q`는 종료예요. 여러 줄을 입력하면 `...>`가 나와요. 대화 모드에서는 `else:`까지 모두 적고 빈 줄에서 Enter를 한 번 더 눌러 실행해요. 라우트처럼 여러 최상위 문장을 한꺼번에 선언해야 하는 프로그램은 파일로 실행하세요.

<a id="ch17"></a>

## 17 · CLI 도구 만들기

### 인자와 환경 변수

아래 코드를 `greet.cai`로 저장하세요. 편집기 우클릭 → **Caiman: 인자를 지정하여 실행**을 고르고 `"김 민수" 3`을 입력하면 이름과 횟수 두 개가 전달돼요. 인자 칸에는 파일 이름이나 실행 명령을 넣지 않아요.

~~~caiman
name = "손님"
count = 1
when args.length > 0:
    name = args[0]
when args.length > 1:
    count = number(args[1])

when count < 1 || count > 10 || count % 1 != 0:
    warn("횟수는 1부터 10 사이의 정수로 입력하세요.")
    exit(2)

greeting = env("GREETING") ?? "안녕"
each 1..count as i:
    print(greeting + ", " + name + "!")
~~~

실습 폴더의 일반 터미널에서도 실행할 수 있어요.

~~~sh
./caiman greet.cai "김 민수" 3
GREETING="반가워" ./caiman greet.cai 지우 2
~~~

`args[0]`은 첫 번째 인자예요. 인자가 없으면 빈 배열이라서 길이를 먼저 확인하세요. 원래 숫자로 입력해도 각 인자는 문자열이에요. `env`도 값이 있으면 문자열을 줘요.

### 다른 명령의 출력 받아서 처리하기

`words.cai`로 저장하세요. `stdin()`은 파일 실행 중에 표준 입력을 **데이터**로 받아요.

~~~caiman
text = stdin()
print("단어 수", text.words().length)
~~~

~~~sh
echo "하나 둘 셋" | ./caiman words.cai
~~~

출력은 `단어 수 3`이에요. VS Code의 ▶로 실행했다면 터미널에 단어를 쓰고 Enter를 누른 뒤 빈 줄에서 Ctrl+D를 눌러 입력이 끝났다고 알려 주세요.

### 실제 주문 파일 처리하기

배포 폴더에서 아래 명령을 실행하면 기존에 제공한 [report.cai](examples/report.cai)가 [orders.json](examples/orders.json)을 읽어요. 결제한 주문만 집계해요.

~~~sh
./caiman examples/report.cai examples/orders.json --pretty
~~~

~~~json
{"orders":3,"paid":2,"total":8000}
~~~

`--pretty`는 이 예제 프로그램에서 해석하는 옵션이에요. 실제로는 위 결과에 줄바꿈과 들여쓰기가 들어가요.

<a id="ch18"></a>

## 18 · HTTP 백엔드 만들기

아래 코드를 `server.cai`에 저장하고 ▶를 누르세요. 서버가 실행되는 동안에는 종료 코드가 바로 나오지 않아요. 브라우저 주소창에 `http://127.0.0.1:8080/hello/Kai?greeting=Hi`를 입력하면 JSON 응답을 볼 수 있어요.

~~~caiman
GET "/health":
    return {ok: true}

GET "/hello/:name":
    hello = req.query.greeting ?? "안녕"
    return {message: hello + ", " + req.params.name + "!"}

POST "/double":
    data = req.body
    when type(data) != "object" || type(data.n) != "number":
        return response(400, {error: "숫자 n이 필요해요."})
    return {result: data.n * 2}

listen(8080)
~~~

별도의 **일반 터미널**에서 다음 요청을 보낼 수 있어요. 첫 요청은 `{"ok":true}`, 두 번째는 `{"message":"Hi, Kai!"}`, 세 번째는 `{"result":42}`를 돌려줘요.

~~~sh
curl 'http://127.0.0.1:8080/health'
curl 'http://127.0.0.1:8080/hello/Kai?greeting=Hi'
curl 'http://127.0.0.1:8080/double' -H 'Content-Type: application/json' -d '{"n":21}'
~~~

### 라우트 규칙

- HTTP 메서드는 대문자 `GET`, `POST`, `PUT`, `PATCH`, `DELETE`, `HEAD`, `OPTIONS`를 지원해요. 메서드마다 경로를 따로 등록해요.
- 경로는 `/`로 시작하는 문자열이에요. 경로의 `:name`은 해당 위치의 값을 받는 변수예요. 쿼리 문자열은 경로 선언에 적지 말고 `req.query`에서 읽어요.
- 같은 메서드에서 `/users/:id`와 `/users/:name`은 중복이에요. `/users/me`처럼 고정된 부분이 많은 경로를 먼저 선택하고 고정 부분 수가 같으면 먼저 선언한 쪽을 선택해요. 마지막 슬래시 유무도 구별해요.
- 라우트는 파일 최상위에 선언하고 **마지막 문장**에 `listen(8080)`을 한 번 써요. 숫자를 주면 이 컴퓨터의 `127.0.0.1`에서 열려요. `listen("127.0.0.1:8090")`도 가능해요. 0을 쓰면 시스템이 빈 포트를 골라 터미널에 주소를 표시해요.
- 서버를 멈추려면 ■ 또는 Ctrl+C를 사용하세요. 코드를 고쳤다면 기존 서버를 중지하고 다시 실행하세요. `./caiman watch server.cai`로 시작하면 저장할 때 재시작해요.

### 요청에서 읽을 수 있는 값

| 필드 | 의미 |
|---|---|
| `req.method` | 요청 메서드 문자열 |
| `req.path` | 쿼리 부분을 제외한 경로 |
| `req.params.name` | 경로의 `:name`에 들어온 문자열 |
| `req.query.greeting` | `?greeting=Hi`의 값. 같은 키가 반복되면 첫 번째 값, 없으면 null |
| `req.headers["content-type"]` | 소문자 헤더 이름으로 읽는 값 |
| `req.text` | 원본 UTF-8 본문 문자열 |
| `req.body` | JSON 본문은 해석된 값, 그 밖에는 문자열, 비어 있으면 null |

JSON을 받으려면 `Content-Type: application/json` 또는 `+json`으로 끝나는 미디어 유형을 사용하세요. 라우트 안의 req를 다른 함수에서 써야 한다면 매개변수로 넘기세요. 요청 처리 중 터미널 입력을 기다리면 응답이 지연돼요. 입력 데이터는 요청으로 받으세요.

### 응답과 상태 코드

| 코드 | 효과 |
|---|---|
| `return "안녕"` | 200과 일반 텍스트 |
| `return {ok: true}` | 200과 JSON. 배열, 숫자, bool, null도 JSON으로 전달 |
| `return response(201, data)` | 지정한 상태와 본문. 상태 코드는 200~599 |
| `return` 또는 경로 끝에 도달 | 204와 빈 본문 |
| `return response(400, {error: "입력 확인"})` | 호출자에게 400과 JSON 오류 전달 |

204와 304는 본문을 보내지 않아요. 실제 서버는 HEAD 요청에서도 본문을 빼요. 없는 경로는 404, 지원하지 않는 메서드는 405, 잘못된 JSON은 400, 큰 본문은 413, 처리하지 못한 실행 오류는 500이에요.

**요청 사이의 상태**를 구분하세요. 시작 시점에 선언한 일반 배열과 객체, 집합은 요청마다 복사해요. 클래스 인스턴스와 가져온 모듈의 내부 상태는 공유될 수 있어요. 계속 보관할 내용은 29의 SQLite처럼 별도 저장소를 쓰세요.

<a id="ch19"></a>

## 19 · HTTP 클라이언트 만들기

18의 서버를 켜 둔 상태에서 다른 파일 `client.cai`를 열고 실행하세요. 실제 서버와 통신하므로 VS Code나 터미널에서 실행해요.

~~~caiman
base = "http://127.0.0.1:8080"
try:
    health = http.get(base + "/health")
    print(health.status, health.body.ok)

    result = http.post(base + "/double", {n: 21})
    print(result.status, result.body.result)

    custom = http.request({
        method: "GET",
        url: base + "/hello/Kai",
        headers: {"Accept": "application/json"}
    })
    print(custom.body.message)
catch (err):
    warn(err)
~~~

| 함수 또는 필드 | 설명 |
|---|---|
| `http.get(url)` | GET 요청을 보내요. |
| `http.post(url, data)` | POST 요청을 보내요. 문자열은 그대로, 그 밖의 값은 JSON으로 바꿔 보내요. |
| `http.request(options)` | 필수 url과 선택 사항인 method, headers, body, timeout를 받아요. method를 생략하면 GET이에요. 헤더 값은 문자열이에요. |
| `res.status` | 응답 상태 코드 숫자 |
| `res.headers` | 소문자 키를 가진 헤더 객체 |
| `res.body` | 비어 있지 않은 JSON 응답은 해석된 값, 그 밖에는 문자열 |
| `res.text` | 원본 본문 문자열 |
| `res.content` | 디코딩 전의 바이트열 |

응답이 400이나 500이어도 응답 객체를 받을 수 있어요. `res.status`를 확인하세요. 연결 실패, 응답 시간 초과, 유효하지 않은 JSON 해석 같은 실행 오류는 `try/catch`로 처리해요. 기본 대기 시간은 10초예요. `http.request({url: url, timeout: 3})`처럼 지정해도 돼요.


<a id="ch20"></a>

## 20 · 클래스와 상속

클래스는 같은 종류의 값이 갖는 데이터와 동작을 한곳에 모아요. 다음 코드를 실행하면 `노트 2권`과 `남은 수량 1`이 나와요.

~~~caiman
class Stock:
    init(name, count = 0):
        this.name = name
        this.count = count

    sell(qty = 1):
        when qty < 1 || qty > this.count:
            throw ValueError("수량을 확인하세요")
        this.count -= qty

    @property
    label() = f"{this.name} {this.count}권"

book = Stock("노트", 2)
print(book.label)
book.sell()
print("남은 수량", book.count)
~~~

- `Stock(...)`이 인스턴스를 만들고 `init`에 값을 넘겨요. `this`는 그 인스턴스예요. 메서드의 첫 인자로 따로 적을 필요가 없어요. 첫 인자 자리에 `self`나 `this`를 명시하면 그 이름도 사용할 수 있어요.
- `@property`를 붙이면 `book.label`처럼 읽어요. 쓰기를 허용하려면 같은 이름의 메서드에 `@label.setter`를 붙여 정의하세요.
- `@staticmethod`는 자동으로 받는 인자가 없어요. `@classmethod`는 지금 호출한 클래스를 `cls`로 받아요. 데코레이터를 적은 다음 줄에 함수를 정의하세요.
- `items = []`를 클래스 본문에 적으면 모든 인스턴스가 하나의 배열을 공유해요. 각각 따로 갖게 하려면 `init` 안에 `this.items = []`를 적으세요.

### 부모의 동작을 이어받기

~~~caiman
class Price:
    init(won):
        this.won = won

    total() = this.won

class MemberPrice extends Price:
    total() = math.round(super().total() * 0.9)

a = MemberPrice(5000)
print(a.total(), isinstance(a, Price))  // 4500 true
~~~

부모의 생성자를 부를 때는 `super().init(...)`, 부모의 메서드를 부를 때는 `super().메서드(...)`를 써요. `class A extends B, C`처럼 부모를 여럿 둘 수 있어요. `class A(B, C, metaclass=M)` 형태도 돼요.

| 원하는 동작 | 정의할 이름 |
|---|---|
| `str(x)`, `repr(x)` | `__str__`, `__repr__` |
| `len(x)`, `bool(x)` | `__len__`, `__bool__` |
| `x[k]` 읽기와 쓰기 | `__getitem__(k)`, `__setitem__(k, value)` |
| 반복, 다음 값 | `__iter__`, `__next__` |
| 호출과 덧셈 | `__call__`, `__add__` |
| `with` 진입과 종료 | `__enter__`, `__exit__(kind, error, trace)` |

이름은 Python에서 사용하는 특수 메서드와 같아요. 자주 쓰는 생성자 이름 `init`은 `__init__`으로 연결돼요. 여러 상품을 담아 할인받는 [cart.cai](examples/cart.cai)도 실행해 보세요.

<a id="ch21"></a>

## 21 · 함수 인자, 클로저, 데코레이터

### 호출 방법 정하기

~~~caiman
invoice(price, /, qty = 1, *extras, discount = 0, **info):
    amount = price * qty + sum(extras) - discount
    return info.get("name", "상품"), amount

name, won = invoice(2500, 2, 300, discount=100, name="노트")
print(name, won)  // 노트 5200
~~~

| 표기 | 뜻 |
|---|---|
| `price, /` | 슬래시 앞의 값은 위치로만 넘겨요. |
| `qty = 1` | 생략하면 1을 써요. 기본값은 함수가 정의될 때 한 번 계산해요. 호출마다 새 배열이 필요하다면 `null`을 기본값으로 두고 함수에서 생성하세요. |
| `*extras` | 남는 위치 인자를 튜플로 받아요. |
| `*, discount = 0` | 별표 뒤는 이름을 붙여 넘겨요. `*extras` 뒤에도 같은 규칙이에요. |
| `**info` | 남는 이름 있는 인자를 객체로 받아요. |

반대로 호출할 때 `fn(*values, **options)`는 목록을 위치 인자로, 객체를 이름 있는 인자로 펼쳐요. 여러 값을 돌려주면 `a, b = fn()`처럼 받을 수 있어요.

### 바깥의 값을 기억하는 함수

~~~caiman
counter(start = 0):
    count = start
    nextValue(step = 1):
        nonlocal count
        count += step
        return count
    return nextValue

nextId = counter(100)
print(nextId(), nextId(3))  // 101 104
~~~

`nonlocal count`는 감싸는 함수의 count를 수정해요. 파일 맨 바깥의 변수 값을 직접 수정하려면 함수 안에서 사용하기 전에 `global count`를 선언해요. 카이만 1과 같이 최상위에 `x = 5`가 있고 함수가 `x += 3`을 실행하면 그 함수의 지역 값이 8이 돼요. `global x`를 선언하면 전역 값이 8로 바뀌어요.

~~~caiman
double = lambda(n): n * 2
triple = function(n):
    return n * 3
print([1, 2, 3].map(double))
print(sorted(["배", "바나나", "사과"], key=lambda(s): len(s)))
print(triple(4))
~~~

한 식을 바로 돌려주려면 `lambda`를, 여러 문장이 필요하면 `function`을 쓰면 돼요.

### 데코레이터

~~~caiman
from functools import wraps

logged(fn):
    @wraps(fn)
    wrapped(*values, **options):
        print("호출", fn.__name__)
        return fn(*values, **options)
    return wrapped

@logged
add(a, b) = a + b

print(add(2, 3))
~~~

`@logged`가 `add`를 인자로 받아 새 함수를 돌려줘요. 여러 개를 붙이면 함수와 가장 가까운 것부터 적용돼요. [functions.cai](examples/functions.cai)에 여러 호출 방식이 들어 있어요.

<a id="ch22"></a>

## 22 · 튜플, 집합, 슬라이스, 컴프리헨션

~~~caiman
point = (3, 4)
x, y = point
first, *middle, last = [1, 2, 3, 4]
print(x, y, middle)          // 3 4 [2, 3]
print((42,))                 // 원소 하나인 튜플
print("가나다라마"[1:4])    // 나다라
print([1, 2, 3, 4][::2])     // [1, 3]
print("카이만"[::-1])       // 만이카
~~~

`[시작:끝:간격]`은 시작을 포함하고 끝은 제외해요. `a[1:3] = [7, 8]`처럼 배열 일부를 교체하거나 `del a[1:3]`으로 지울 수 있어요. 튜플은 항목을 바꿀 수 없어요. `(42)`는 숫자이고 `(42,)`가 튜플이에요.

~~~caiman
a = {"서울", "부산", "서울"}
b = {"서울", "제주"}
print(a & b)  // 교집합
print(a | b)  // 합집합
print(a - b)  // 차집합
print(a ^ b)  // 한쪽에만 있는 원소
print("서울" in a, "인천" not in b)
~~~

빈 집합은 `set()`이에요. `{}`는 빈 객체예요. `a.add(x)`, `a.discard(x)`로 집합을 바꾸고 `frozenset(a)`로 고정할 수 있어요. 집합의 순회 순서가 중요하면 `sorted(a)`를 사용하세요.

### 반복 결과 모으기

~~~caiman
even = [n * n for n of 1..6 if n % 2 == 0]
byId = {n: n * n for n of 1..3}
remainders = {n % 3 for n of 1..9}
pairs = [(x, y) for x of 1..2 for y of 3..4]
print(even, byId[2], remainders)
print(pairs)
~~~

왼쪽에는 담을 값, `for` 뒤에는 어디서 가져올지, `if` 뒤에는 어떤 값만 남길지 적어요. 일반 객체의 `{name: 1}`은 문자열 키 `"name"`을 만들어요. 계산한 키는 `{[name]: 1}`로 명확히 지정할 수 있어요. 위의 `byId`처럼 반복 변수 이름을 키로 쓴 컴프리헨션은 매번 그 값이 키가 돼요.

~~~caiman
book = {title: "카이만", price: 15000}
copy = {**book, price: 12000}
each copy.items() as key, value:
    print(key, value)
each enumerate(["가", "나"], start=1) as index, word:
    print(index, word)
print(list(zip(["a", "b"], [1, 2])))
~~~

`obj.items()`, `obj.keys()`, `obj.values()`, `obj.update(...)` 같은 원래 dict 메서드도 호출할 수 있어요. `items`라는 데이터가 실제로 있으면 그 필드가 먼저예요. 이런 경우 `dict.items(obj)`로 호출하세요. `keys(obj)`는 정렬을 시도하고, `obj.keys()`는 저장 순서대로 키를 보여줘요.

### 다양한 배열 메서드

| 목적 | 쓸 수 있는 함수 |
|---|---|
| 제자리에 넣고 빼기 | `a.append(x)`, `a.extend(xs)`, `a.insert(i, x)`, `a.remove(x)`, `a.pop(i)`, `a.clear()` |
| 찾기 | `a.index(x)`, `a.count(x)`, `x in a` |
| 순서 | `a.sort()`, `a.reverse()`는 원본 변경. `sorted(a, reverse=true)`는 새 배열 |
| 묶음 계산 | `len(a)`, `sum(a)`, `min(a)`, `max(a)`, `any(a)`, `all(a)` |
| 순회 | `enumerate(a)`, `zip(a, b)`, `reversed(a)`, `iter(a)`, `next(it)` |

[collections.cai](examples/collections.cai)에 결제된 상품을 골라 가격표를 만드는 예제가 있어요.

<a id="ch23"></a>

## 23 · 숫자, 연산자, 문자열 서식

~~~caiman
from decimal import Decimal
from fractions import Fraction

print(0b1010, 0o12, 0xA, 10_000)
print(2 ** 100)
print(abs(3 + 4j))
print(Decimal("0.1") + Decimal("0.2"))
print(Fraction(1, 3) + Fraction(1, 6))
print(floorDiv(7, 2), divmod(7, 2))
~~~

| 연산 | 의미 |
|---|---|
| `&`, `\|`, `^`, `~`, `<<`, `>>` | 비트 AND, OR, XOR, 반전, 왼쪽 이동, 오른쪽 이동 |
| `@` | 두 값이 지원하는 행렬 곱 |
| `is`, `is not` | 같은 대상인지 검사. 값 비교는 `==`, `!=` |
| `in`, `not in` | 원소나 키가 있는지 검사 |
| `x ??= y` | x에 이미 null이 들어 있으면 y를 저장 |
| `(n := len(a))` | 값을 저장하고 그 값을 식에서 사용 |
| `조건 ? a : b` | 조건이 참이면 a, 거짓이면 b만 계산 |

`//`는 줄 주석이에요. 내림 나눗셈은 `floorDiv(a, b)`로 써요. 정수 `-7 % 3`은 기존 카이만 규칙에 따라 -1이에요. Python의 나머지 계산이 필요하다면 `divmod(-7, 3)[1]`을 쓰면 2가 나와요.

### 값을 끼워 넣는 f 문자열

~~~caiman
name = "노트"
amount = 2500 * 3
ratio = 0.125
print(f"{name} {amount:,}원")
print(f"{ratio:.1%}", f"{7:04d}")
print(f"{{중괄호}} {amount=}")
print(r"c:\tmp\new")
print(b"ABC".decode("utf-8"))
print("가".encode("utf-8").hex())
~~~

`:,`는 천 단위 쉼표, `:.1%`는 백분율 소수 한 자리, `:04d`는 정수를 네 칸에 0으로 채우는 서식이에요. `!r`, `!s`, `!a`로 변환을 지정할 수 있어요. 여러 줄은 따옴표 세 개, 역슬래시를 그대로 두려면 `r"..."`, 바이트열은 `b"..."`를 써요. 일반 문자열도 `replace`, `splitlines`, `strip`, `casefold`, `format`, `join` 같은 메서드를 지원해요.

**Python 3.14 이상**에서는 `t` 문자열도 사용할 수 있어요. 템플릿은 텍스트, 값, 식, 서식을 따로 보관해요.

~~~caiman
item = {qty: 7}
label = t"수량 {item.qty:03d}"
field = label.interpolations[0]
print(field.value, field.expression, field.format_spec)
~~~

[stdlib.cai](examples/stdlib.cai)로 정규식, 날짜 계산, 난수, 십진수도 함께 연습해 보세요.


<a id="ch24"></a>

## 24 · 예외, with, 패턴 매칭

### 실패 종류에 따라 처리하기

~~~caiman
each ["20", "0", "오류"] as s:
    try:
        result = 100 / int(s)
    catch (ValueError as err):
        print("정수를 입력하세요", s)
    catch (ZeroDivisionError as err):
        print("0은 제외합니다")
    else:
        print(result)
    finally:
        print("처리 종료")
~~~

- `catch (err)`는 오류 설명을 문자열로 줘요. `catch (ValueError as err)`는 예외 객체를 받아 `err.args` 같은 정보에 접근할 수 있어요. 여러 종류를 함께 받으려면 `catch ((ValueError, TypeError) as err)`를 쓰세요.
- `throw ValueError("설명")`은 예외를 발생시켜요. 처리 도중 `throw`만 쓰면 현재 예외가 다시 전달돼요. `throw 새예외 from err`로 원인을 연결할 수도 있어요.
- `else`는 try가 정상적으로 끝나면 실행돼요. `finally`는 정상 종료, 예외, `return`, `continue` 중에도 정리 코드를 실행해요.
- `assert total > 0, "금액 확인"`으로 테스트의 예상 조건을 표현할 수 있어요. 사용자 입력에 대한 검사는 `when`으로 직접 처리하세요.

~~~caiman
try:
    throw ExceptionGroup("입력", [ValueError("값"), TypeError("종류")])
catch* (ValueError as group):
    print("값 오류", len(group.exceptions))
catch* (TypeError as group):
    print("타입 오류", len(group.exceptions))
~~~

여러 오류가 묶여 오면 `catch*`가 종류별로 나눠 처리해요. 하나의 try 안에 일반 catch와 catch*를 함께 쓰지 마세요.

### 자동으로 닫기

~~~caiman
from io import StringIO

with (StringIO("한 줄\n두 줄\n") as file):
    each file as line:
        print(line.trim())
print(file.closed)  // true
~~~

실제 파일은 `with (open("notes.txt", "r", encoding="utf-8") as file)`로 열어요. 여러 자원을 관리할 때 `with (a as x, b as y)`를 써요. 진입과 종료를 지원하는 객체에는 같은 방식을 적용할 수 있어요. [errors.cai](examples/errors.cai)를 확인하세요.

### 값의 구조에 따라 분기하기

~~~caiman
describe(event):
    match (event):
        case {kind: "order", qty: n} if (n > 0):
            return f"{n}개 주문"
        case ["move", x, y]:
            return f"이동 ({x}, {y})"
        case "stop" | "quit":
            return "종료"
        default:
            return "알 수 없음"

print(describe({kind: "order", qty: 2}))
print(describe(["move", 4, 8]))
~~~

먼저 맞는 case 하나가 실행돼요. 숫자나 문자열은 값이 맞아야 하고, `n` 같은 이름은 해당 값을 받아요. `_`는 값을 무시해요. 배열의 `[first, *rest]`, 객체의 `{id: n, **rest}`, 클래스의 `Point(x=a, y=b)` 같은 패턴도 돼요. [match.cai](examples/match.cai)에서 입력을 바꿔 보세요.

<a id="ch25"></a>

## 25 · 제너레이터와 비동기 작업

### 필요한 만큼 꺼내기

~~~caiman
numbers():
    yield 1
    yield from 2..5

it = numbers()
print(next(it))             // 1
print(list(it))             // [2, 3, 4, 5]
print(next(it, "끝"))       // 끝
print(sum(n * n for n of 1..10))  // 385
~~~

`yield`는 다음 값 하나를 주고 그 위치에서 멈춰요. `next`가 다시 호출되면 이어서 실행해요. `yield from`은 다른 반복 가능한 대상의 값을 차례대로 넘겨요. `(식 for n of 대상)`은 값을 한꺼번에 배열에 모으지 않아요. 한 번 소비한 제너레이터는 다시 생성해야 해요. [generator.cai](examples/generator.cai)에서 피보나치 수열을 만들어요.

### 기다리는 동안 다른 작업 하기

~~~caiman
import asyncio

async job(name, delay):
    await asyncio.sleep(delay)
    return name + " 완료"

results = await asyncio.gather(job("주문", 0.03), job("배송", 0.01))
print(results)
~~~

`async job(name, delay):`처럼 선언한 함수를 호출하면 기다릴 수 있는 코루틴이 만들어져요. `await`는 결과를 받아요. `asyncio.gather`는 여러 작업을 함께 실행하고 인자 순서로 결과를 모아요. `asyncio.sleep`은 초 단위예요.

~~~caiman
import asyncio

async stream():
    each 1..3 as i:
        await asyncio.sleep(0)
        yield i

async main():
    async with (asyncio.TaskGroup() as group):
        task = group.create_task(asyncio.sleep(0, result=42))
    print(task.result())
    async each stream() as item:
        print(item)

await main()
~~~

- 메인 파일에서는 맨 바깥에서 `await`를 쓸 수 있어요. 다른 파일이 가져가는 모듈에서는 비동기 함수 안에 넣으세요.
- `async each`는 비동기 반복자를, `async with`는 비동기 자원을 다뤄요. 두 문법은 이미 실행 중인 이벤트 루프 안에서 쓸 수 있어요.
- 일반 파일 읽기처럼 오래 걸릴 수 있는 동기 함수는 로컬에서 `await asyncio.to_thread(fn, arg)`처럼 별도 스레드에 맡길 수 있어요.
- `asyncio.run(main())`도 가능해요. 이미 `await`로 시작한 이벤트 루프 안에서 다시 run을 부르면 오류가 나요.

[async.cai](examples/async.cai)는 코루틴과 비동기 제너레이터를 함께 실행해요.

<a id="ch26"></a>

## 26 · 스레드와 프로세스

~~~caiman
from concurrent.futures import ThreadPoolExecutor

square(n) = n * n

with (ThreadPoolExecutor(max_workers=3) as pool):
    result = list(pool.map(square, 1..6))
    print(result, sum(result))
~~~

스레드는 한 프로세스에서 메모리를 공유해요. 공유 데이터를 여러 곳에서 수정할 때는 `threading.Lock()`을 만들고 `with (lock):` 다음에 보호할 코드를 들여쓰세요. 결과를 주고받을 때는 `queue.Queue`도 활용할 수 있어요.

~~~caiman
from concurrent.futures import ProcessPoolExecutor
import multiprocessing

square(n) = n * n

when __name__ == "__main__":
    with (ProcessPoolExecutor(max_workers=2, mp_context=multiprocessing.get_context("spawn")) as pool):
        print(list(pool.map(square, [1, 2, 3, 4])))
~~~

프로세스 예제는 **파일로 저장해서** 실행하세요. 자식 프로세스가 모듈의 정의를 다시 읽기 때문에 실행 부분은 `when __name__ == "__main__":` 안에 둬요. 작업 함수는 파일 최상위에 선언하고 다른 프로세스에 전달할 수 있는 인자를 사용하세요. [threads.cai](examples/threads.cai)와 [processes.cai](examples/processes.cai)는 VS Code나 터미널에서 실행해요.

<a id="ch27"></a>

## 27 · 타입 표시와 데이터 클래스

~~~caiman
from dataclasses import dataclass, asdict

@dataclass(frozen=true)
class Product:
    name: str
    price: int

    amount(qty: int = 1): int = this.price * qty

pen = Product("펜", 900)
print(pen.amount(3), asdict(pen))
~~~

`변수: 타입`, `인자: 타입 = 기본값`, `이름(...): 반환타입 = 식` 형태를 사용해요. 여러 줄 함수는 `이름(...): 반환타입:`처럼 타입 뒤에 블록을 여는 콜론을 붙여요. 타입 표시를 생략해도 돼요. 표시만으로 실행 시 값이 자동 변환되거나 모든 타입 오류가 차단되지는 않아요. `dataclass`는 표시한 필드로 초기화 메서드 등을 만들어요. `frozen=true`는 초기화 뒤 필드에 다시 대입하는 것을 막아요.

| 필요한 값 | 적는 방법 |
|---|---|
| 문자열 배열 | `list[str]` |
| 문자열에서 정수로 연결하는 객체 | `dict[str, int]` |
| 정수 두 개 | `tuple[int, int]` |
| 문자열 또는 값 없음 | `str | null` 또는 `from typing import Optional` 후 `Optional[str]` |
| 다른 모듈의 타입 | `from pathlib import Path` 후 `path: Path` |

이전에 선언하지 않은 타입은 `"Product"`처럼 따옴표로 적을 수 있어요. [typing.cai](examples/typing.cai)는 Python 3.11 이상에서 `Protocol`과 `TypeVar`를 써요. 다음 짧은 제네릭 선언은 **Python 3.12 이상**에서 돼요.

~~~caiman
type Pair[T] = tuple[T, T]
first[T](items: list[T]): T = items[0]

class Box[T]:
    init(value: T):
        this.value = value

print(first(["하나", "둘"]), Box[int](7).value)
~~~

`T: int`처럼 타입 범위를 정할 수 있어요. `T = int`처럼 타입 매개변수에 기본값을 주려면 Python 3.13 이상이 필요해요.

<a id="ch28"></a>

## 28 · Python 모듈과 패키지 설치

### 설치 없이 가져오기

~~~caiman
import os
import re
from pathlib import Path
from collections import Counter

words = re.findall(r"\w+", "hello 카이만 hello")
print(Counter(words).most_common(1))
print(Path.cwd().name, os.name)
~~~

표준 라이브러리는 해당 Python에 포함된 모듈을 사용해요. `import math as m`으로 별칭을 붙이거나 `from datetime import date, timedelta`로 필요한 이름만 가져올 수 있어요. `py`는 Python의 내장 함수 모듈이에요.

| 원하는 값 | 예 |
|---|---|
| 카이만 자료형 이름 | `type(42)`는 `"number"` |
| 실제 Python 타입 | `py.type(42)`는 int 클래스 |
| Python 객체 검사 | `isinstance(x, int)`, `hasattr(x, "name")`, `getattr(x, "name", null)` |
| 숫자·문자열 변환 | `int("42")`, `float("1.5")`, `str(42)`, `bool(x)` |
| 객체나 클래스의 이름들 | `dir(x)`, `vars(x)` |
| Python 내장 함수 전체 목록 | `print(sorted(dir(py)))` |

### 같은 프로젝트의 파일

- `import "pricing.cai" as pricing`은 그 파일을 기준으로 카이만 소스를 찾아요. `pricing.amount(1000, 3)`처럼 써요. `from "pricing.cai" import amount as total`도 돼요.
- 같은 폴더에 `tax.py`가 있다면 `from tax import including_tax`로 가져올 수 있어요. [bridge.cai](examples/bridge.cai)와 [tax.py](examples/tax.py)를 함께 보세요.
- 로컬 실행기에서는 `import pricing`처럼 모듈 이름으로 `pricing.cai`도 불러올 수 있어요. 같은 이름의 Python 모듈이 있으면 Python이 먼저예요. 확실히 카이만 파일을 고르려면 따옴표와 확장자를 써요. 같은 모듈을 두 방식으로 섞어 가져오면 따로 초기화될 수 있어요.
- `./caiman -m myapp`은 `myapp.cai` 또는 패키지의 `myapp/__main__.cai`를 실행해요. 패키지에서는 `from .helpers import run`처럼 상대 경로도 돼요. `./caiman -m 도구이름`으로 실행한 Python 도구도 프로젝트 안의 카이만 코드를 가져올 수 있어요.
- Python 프로젝트에서 직접 연결하려면 배포본의 `caiman.pyz` 파일을 Python 모듈 검색 경로에 넣고 아래 코드를 사용하세요. 아래 블록은 Python 프로그램이에요. 배포본 폴더에 `host.py`로 저장한 뒤 `python3 host.py`로 실행해 보세요.

~~~python
import sys
from pathlib import Path

root = Path(__file__).resolve().parent
sys.path.insert(0, str(root / "caiman.pyz"))
import caiman_lang
caiman_lang.enable_imports(root)
from examples.pricing import amount

print(amount(2500, 2))
~~~

### 외부 패키지

일반 터미널에서 **프로젝트 루트 폴더**로 이동한 다음 아래 명령을 실행하세요. `add`가 `.venv`를 자동으로 만들 수 있어요. 패키지 설치에는 인터넷이나 로컬 패키지 파일이 필요해요.

~~~sh
./caiman doctor
./caiman venv
./caiman add numpy pandas
./caiman examples/packages/analysis.cai
./caiman list
./caiman freeze > requirements-local.txt
~~~

| 작업 | 명령 |
|---|---|
| 외부 패키지를 쓰는 예제 전부 준비 | `./caiman install -r examples/packages/requirements.txt` |
| 저장한 버전으로 설치 | `./caiman install -r requirements-local.txt` |
| 설치한 패키지 제거 | `./caiman remove 패키지이름` |
| 패키지 의존성 검사 | `./caiman pip check` |
| VS Code에서 설치 | ⌘⇧P → **Caiman: 프로젝트에 패키지 설치** → `numpy pandas`처럼 입력 |

`./caiman`은 명시적으로 설정한 `CAIMAN_PYTHON`이 있으면 그 경로를 우선해요. 보통 실행 파일이 들어 있는 프로젝트의 `.venv`를 자동으로 찾아요. 탐색 범위는 스크립트 폴더, 상위 두 단계, 현재 작업 폴더예요. 그 뒤에 활성 가상환경과 설치된 Python을 확인해요. 셸에서 직접 고르려면 `CAIMAN_PYTHON="$PWD/.venv/bin/python" ./caiman doctor`처럼 써요. VS Code 설정은 `caiman.pythonPath`예요. 직접 `python3 caiman.pyz`로 실행하면 호출한 Python이 사용돼요.

가상환경은 프로젝트마다 따로 관리하세요. 카이만 파일과 Python 패키지는 실행한 사용자 권한으로 파일과 네트워크에 접근할 수 있어요. 신뢰하는 코드와 패키지만 실행하세요.


<a id="ch29"></a>

## 29 · SQLite와 실제 API 만들기

### 설치 없이 데이터 저장하기

~~~caiman
import sqlite3
from contextlib import closing

with (closing(sqlite3.connect(":memory:")) as db):
    with (db):
        db.execute("CREATE TABLE note (id INTEGER PRIMARY KEY, text TEXT)")
        db.execute("INSERT INTO note(text) VALUES (?)", ("카이만",))
    each db.execute("SELECT id, text FROM note") as id, text:
        print(id, text)
~~~

`":memory:"`는 연결을 닫으면 사라져요. 파일 이름을 주면 다음에 다시 읽을 수 있어요. `?` 자리에 들어갈 입력은 튜플로 넘겨요. `with (db)`는 쓰기 작업을 확정하거나 취소하고, `closing`은 마지막에 연결을 닫아요.

~~~sh
./caiman examples/sqlite.cai
./caiman examples/notes_api.cai notes.sqlite3 8080
~~~

두 번째 명령은 대기 상태가 정상이에요. 다른 터미널에서 아래 명령을 한 줄씩 실행하세요. 새 DB를 사용하면 처음 저장한 메모의 id는 1이에요. 이미 데이터가 있다면 생성 결과에서 받은 id로 바꾸세요. 마지막 요청은 해당 메모를 삭제해요.

~~~sh
curl -i -X POST http://127.0.0.1:8080/notes -H 'Content-Type: application/json' -d '{"text":"첫 메모"}'
curl http://127.0.0.1:8080/notes
curl http://127.0.0.1:8080/notes/1
curl -i -X DELETE http://127.0.0.1:8080/notes/1
~~~

[notes_api.cai](examples/notes_api.cai)에서는 요청별로 연결을 열고 닫아요. 저장된 메모를 확인하려면 삭제 전 서버를 Ctrl+C로 멈추고 같은 경로의 파일로 다시 시작해 보세요.

### 비동기 경로와 응답 헤더

~~~caiman
import asyncio

async GET "/status":
    await asyncio.sleep(0.01)
    return response(200, {ok: true}, {"Cache-Control": "no-store"})

listen(8080, log=true)
~~~

`listen(8080, certfile="cert.pem", keyfile="key.pem")`에는 준비한 인증서와 키 파일 경로를 함께 넘겨요. 반환값이 bytes이면 바이너리 응답을 보내요. 응답 길이와 연결 관련 헤더는 서버가 관리해요. 내장 서버는 로컬에서 기능을 개발하고 확인하기 위한 용도예요.

### FastAPI, Flask와 로그인

28의 예제 패키지를 설치한 다음 프로그램별로 실행하세요.

~~~sh
./caiman examples/packages/fastapi_app.cai
~~~

다른 터미널에서 `http://127.0.0.1:8090/docs`를 브라우저로 열거나 다음 명령을 입력하세요.

~~~sh
curl -X POST http://127.0.0.1:8090/orders -H 'Content-Type: application/json' -d '{"name":"펜","price":2500,"qty":3}'
~~~

[fastapi_app.cai](examples/packages/fastapi_app.cai)는 `@app.post("/orders")`와 타입 표시를 사용해요. 위 주문의 결제 금액은 7500이에요. 다음 명령으로 같은 앱을 Uvicorn에서 직접 불러올 수도 있어요. 먼저 같은 포트에 이미 띄운 서버를 종료하세요.

~~~sh
./caiman -m uvicorn examples.packages.fastapi_app:app --host 127.0.0.1 --port 8090
~~~

[session.cai](examples/packages/session.cai)는 Flask와 Flask-Login으로 만든 연습용 로그인 서버예요. 실행할 때마다 연습용 계정 guest의 임시 비밀번호가 달라져요. 실제 계정 정보를 사용하지 마세요. 비밀번호를 화면에 보여 주는 이 예제는 로컬 실습 전용이에요.

~~~sh
./caiman test examples/packages/web_checks.cai
./caiman examples/packages/session.cai
~~~

[web_checks.cai](examples/packages/web_checks.cai)는 인증 전 접근, 잘못된 비밀번호, 로그인, 로그인 후 내 정보 확인, 로그아웃을 자동으로 검사해요. 서버를 따로 띄우지 않고 첫 명령만 실행해도 돼요.

<a id="ch30"></a>

## 30 · CLI, 데이터 분석, 머신러닝, GUI

### 옵션이 있는 CLI

[sales.cai](examples/sales.cai)는 `argparse`로 명령줄 옵션을 읽고 [판매 자료](examples/sales.csv)를 `csv.DictReader`로 집계해요. 아래 명령으로 직접 써 보세요.

~~~sh
./caiman examples/sales.cai --help
./caiman examples/sales.cai
./caiman examples/sales.cai --min 2000 --json
~~~

마지막 명령은 매출이 2000원 이상인 두 품목을 `{"노트":5000,"볼펜":3200}`으로 출력해요. `name,price,qty` 열을 가진 CSV 경로를 첫 인자로 넣으면 다른 파일도 집계해요.

### 데이터 처리와 예측

아래 예제는 28에서 외부 패키지를 설치한 다음 실행하세요.

~~~sh
./caiman examples/packages/analysis.cai
./caiman examples/packages/plot.cai
./caiman examples/packages/iris.cai
~~~

- [analysis.cai](examples/packages/analysis.cai)는 pandas로 지역별 매출 합계를 계산하고 NumPy의 `@` 연산으로 행렬을 곱해요.
- [plot.cai](examples/packages/plot.cai)는 Matplotlib으로 월별 주문 그래프를 현재 작업 폴더의 `orders.png`에 저장해요. 같은 이름의 파일이 있으면 교체돼요.
- [iris.cai](examples/packages/iris.cai)는 scikit-learn에 들어 있는 붓꽃 데이터를 학습용과 평가용으로 나눠 결정 트리를 훈련해요. 분류 정확도와 예측한 꽃의 종류를 보여줘요.

### 데스크톱 창

~~~sh
./caiman doctor
./caiman examples/gui.cai
~~~

[gui.cai](examples/gui.cai)는 tkinter로 만든 버튼과 카운터예요. `command=add`에 함수 자체를 넘겨서 클릭될 때마다 값이 증가해요. 창을 닫으면 실행이 끝나요. 그래픽 화면과 Tk를 포함한 Python이 필요해요.

<a id="ch31"></a>

## 31 · 테스트, 서식, 디버깅

### 직접 테스트 만들기

아래 코드를 `test_price.cai`로 저장하세요.

~~~caiman
amount(price, count) = price * count

test_amount():
    assert amount(900, 2) == 1800, "합계가 달라요"

async test_async():
    import asyncio
    value = await asyncio.sleep(0, result=5)
    assert value == 5
~~~

~~~sh
./caiman test test_price.cai
./caiman test examples
~~~

폴더를 주면 `test_*.cai`와 `*_test.cai`를 찾아요. `test_`로 시작하는 인자 없는 함수와 `unittest.TestCase` 하위 클래스를 실행해요. [test_cart.cai](examples/test_cart.cai)에서 세 가지 방식을 한꺼번에 볼 수 있어요. 파일 최상위 코드도 실행하므로 테스트할 때 서버를 켜거나 실제 데이터를 바꾸는 코드는 분리하세요.

### 파일 저장과 검사

| 명령 | 역할 |
|---|---|
| `./caiman check main.cai` | 실행 없이 문법, 따옴표로 가져온 카이만 모듈, 알 수 있는 함수 인자 수 검사 |
| `./caiman fmt main.cai` | 정리한 코드를 터미널로 출력 |
| `./caiman fmt --check main.cai` | 서식을 적용할 부분이 있으면 종료 코드 1 |
| `./caiman fmt --write main.cai` | 지정한 파일을 정리한 내용으로 교체 |
| `./caiman watch main.cai` | 메인 파일이나 따옴표로 가져온 카이만 모듈이 바뀌면 프로그램 재실행 |

### VS Code에서 따라가기

1. [장바구니 예제](examples/cart.cai)를 열어요. `cart = MemberCart(10)` 줄의 번호 왼쪽을 클릭해서 빨간 점을 찍어요.
2. F5 또는 명령 팔레트의 **Caiman: 현재 파일 디버그**를 선택하세요. Mac에서 기능 키 설정에 따라 fn도 함께 눌러요.
3. F10은 다음 줄로 넘어가고, F11은 함수 안으로 들어가고, ⇧F11은 호출한 곳으로 돌아가요. F5를 누르면 다음 중단점까지 진행해요.
4. `cart`에 값이 들어간 뒤 **변수**에서 펼쳐 보세요. `cart.percent`, `cart.items[0]` 같은 항목은 값이 생긴 뒤 **조사식**에 넣어 확인하세요. 함수 호출을 포함하는 임의의 코드는 조사식에서 실행하지 않아요.
5. ⇧F5로 중지해요. 입력을 많이 받는 프로그램은 보통 실행 버튼으로 열면 전용 터미널을 쓸 수 있어요.

`caiman.diagnostics`는 실시간 검사, `caiman.pythonPath`는 Python 실행 파일, `caiman.executablePath`는 카이만 실행 파일의 설정이에요. 새 버전이 보이지 않으면 VS Code에서 **Developer: Reload Window**로 창을 다시 불러오세요.

<a id="ch32"></a>

## 32 · 브라우저에서 바로 실행하기

[Caiman.html](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman.html)을 브라우저로 열면 배송비 예제가 실행돼요. **예제 → 합격 판정**을 고르면 `pick`과 `repeat`를 함께 연습할 수 있어요. **성적표**에서는 `each`와 `where`를 써 보세요. `⌘Enter` 또는 실행 버튼을 누르면 결과가 보여요. Windows와 Linux에서는 `Ctrl+Enter`를 써요. 코드 저장 버튼은 `.cai` 파일을 내려받아요. 실행할 때마다 새 환경을 만들기 때문에 첫 출력까지 잠시 시간이 걸릴 수 있어요.

| 기능 | 브라우저에서의 동작 |
|---|---|
| `input` | 입력 칸에서 답하고 Enter를 눌러요. 브라우저 기능에 따라 이전 입력을 가지고 처음부터 다시 실행할 수 있어요. |
| `stdin`, `args` | 실행 옵션에서 표준 입력과 인자를 미리 정해요. |
| 파일, SQLite | 실행 중에만 유지되는 임시 파일 시스템을 써요. 실제 컴퓨터의 파일은 변경하지 않아요. |
| HTTP | 메서드, 경로, JSON 본문을 넣어 응답을 미리 봐요. 실제 포트를 열지 않아요. |
| 외부 패키지, 실제 네트워크, 스레드, 프로세스, 데스크톱 GUI | VS Code 또는 터미널로 옮겨 실행하세요. |

브라우저 파일은 카이만 문법 처리기와 실행 환경을 함께 담고 있어요. 기본적인 예제 실행에 인터넷 연결이 필요 없어요. 브라우저가 로컬 파일의 작업 스레드 실행을 차단하면 다른 최신 브라우저를 사용하거나 VS Code에서 실행하세요. 파일 여러 개를 함께 개발할 때도 VS Code가 편해요.

<a id="ch33"></a>

## 33 · 오류 메시지 해결하기

오류가 난 파일 이름, 줄 번호, 칸 번호, 표시된 코드를 먼저 확인해요. **문법 오류**는 실행하기 전, **실행 오류**는 프로그램을 돌리는 중에 발생해요. `CAIMAN_TRACE=1 ./caiman main.cai`는 더 자세한 Python 호출 기록을 함께 보여줘요.

| 증상 | 확인할 내용 |
|---|---|
| ▶가 보이지 않아요 | 파일 확장자가 `.cai`이고 언어가 Caiman인지 확인하세요. 제한 모드에서는 실행이 꺼져 있어요. |
| 명령을 입력할 수 없어요 | 전용 실행 터미널은 프로그램 입출력용이에요. 셸 명령은 **터미널 → 새 터미널**을 사용하세요. |
| 프로그램이 끝나지 않아요 | `input`은 한 줄, `stdin`은 입력 종료, `listen`은 요청을 기다려요. 무한 반복은 중지 버튼이나 Ctrl+C를 쓰세요. |
| 변수를 찾을 수 없어요 | 대소문자, 따옴표, 값을 처음 저장한 위치를 확인하세요. 함수에서 바깥 값을 바꾸려면 21을 확인하세요. |
| 값을 고르는 `pick`에서 오류가 나요 | 마지막 선택지로 `else: 기본값`을 써요. `print`는 결과를 고른 다음 줄에서 사용하세요. |
| `each`에 이름이 필요해요 | `each scores as n:`처럼 목록 뒤에 `as`와 항목 이름을 적어요. |
| `repeat`에 횟수 오류가 나요 | 숫자가 든 문자열이라면 `repeat number(text):`로 바꾸세요. 음수나 소수는 횟수로 쓸 수 없어요. |
| 조건식에 오류가 나요 | `when x == 3:`처럼 비교할 때 등호 두 개를 사용하고 마지막에 콜론을 붙이세요. |
| 들여쓰기가 맞지 않아요 | 바깥 줄은 맨 앞에, 안쪽은 공백 4칸씩 맞춰요. `when`의 `else:`는 `when`과, `pick`의 `else:`는 다른 선택지와, `catch (err):`는 `try:`와 같은 위치에 적으세요. |
| 배열 위치가 범위를 벗어나요 | 길이 n이면 0부터 n−1, 뒤에서 읽을 때는 −n부터 −1이에요. |
| 모듈이 없다고 해요 | Python 패키지는 `./caiman doctor`와 `./caiman list`를 확인해요. 카이만 모듈은 상대 경로와 저장 여부를 확인하세요. |
| 문법 검사에 통과했는데 실행 오류가 나요 | 문법 검사는 실제 입력, 설치된 패키지, 파일 내용, 모든 변수의 타입까지 알아내지 못해요. |
| 서버를 열 수 없어요 | 같은 포트의 다른 서버를 멈추거나 `listen`과 요청 주소의 포트 번호를 함께 바꾸세요. |
| POST 요청이 문자열로 보여요 | JSON 헤더를 지정하고 문자열 키와 값을 큰따옴표로 감싸세요. |
| Python을 찾지 못해요 | 설치된 CPython이 3.11 이상인지 확인하고 필요하면 `caiman.pythonPath`에 실제 실행 파일 경로를 넣으세요. |

<a id="ch34"></a>

## 34 · 호환 범위와 소스 코드

카이만 2.2에서는 함수 자체를 수식으로 만들고, 고른 값과 새 배열을 바로 변수에 담을 수 있어요. 2.0의 중괄호 블록과 2.1의 들여쓰기 코드도 실행할 수 있어요.

| 목적 | 카이만 2.2에서 시작하는 방법 |
|---|---|
| 수식 함수 | `add(a, b) = a + b` |
| 여러 줄 함수 | `greet(name):` 다음 줄부터 들여쓰기 |
| 값 하나 선택 | `result = pick score:` 아래에 비교할 조건과 결과 |
| 한 조건을 확인 | `when n < 0: return 0` |
| 횟수만큼 반복 | `repeat 5 as i:` 또는 `repeat 5:` |
| 항목 반복 | `each orders as order:` |
| 값 거르기와 변환 | `doubled = each nums as n where n > 0: n * 2` |

기존의 `function add(a, b):`, `if (조건):`, `for (n of items):`, `while (조건):`도 계속 읽을 수 있어요. 시작, 조건, 갱신을 직접 지정하는 `for (i = 0; i < 10; i += 2):`도 지원해요. 이 형식에서 `continue`는 갱신 문장을 거쳐 다음 차례로 가요. `range(5)`는 0부터 4까지이고 `1..5`는 1부터 5까지예요. `repeat 5`는 정확히 다섯 번 반복해요.

### 예전 코드 옮기기

VS Code에서 파일을 열고 ⌘⇧P → **Caiman: 중괄호를 들여쓰기로 변환**을 선택해요. 변환한 결과를 확인한 뒤 저장하세요. ⌘Z로 되돌릴 수도 있어요. 터미널에서는 `./caiman fmt --indent 파일.cai`로 먼저 결과를 확인하고, 파일에 반영하려면 `./caiman fmt --indent --write 파일.cai`를 써요. 객체, 집합, 문자열 속 중괄호는 유지해요. 변환 전후 프로그램 구조가 달라지면 변경을 적용하지 않아요.

로컬에서는 카이만이 문법을 읽어 CPython이 실행할 수 있는 구문 트리를 만들어요. CPython 3.11 이상이 필요해요.

### Python 코드를 옮길 때

| 하고 싶은 일 | 카이만에서 쓰는 방법 |
|---|---|
| 참, 거짓, 값 없음 | `true`, `false`, `null` |
| 블록과 줄 주석 | 줄 끝의 `:`와 들여쓰기, `//` 또는 `#` |
| 함수 정의와 반환 타입 | `add(a: int, b: int): int = a + b` |
| 논리 연산, 조건식 | `&&`, `\|\|`, `!`, `조건 ? 참 : 거짓` |
| 내림 나눗셈 | `floorDiv(a, b)` |
| 예외 | `throw`, `catch (오류종류 as 이름)` |
| 없는 객체 키 읽기 | 기본 객체에서 `obj.missing`과 `obj["missing"]`은 null. KeyError가 필요하면 `dict.__getitem__(obj, "missing")` |
| Python 내장 이름 | `py.type`, `py.print`처럼 내장 모듈로 접근 가능 |
| 기존 Python 코드 재사용 | `.py`로 유지한 뒤 `import 이름`으로 불러오기 |

정수 나머지, 출력 표기, 일부 비교와 객체 접근은 카이만 규칙을 따라요. Python 소스를 그대로 `.cai`에 붙여 넣으면 함수 선언과 조건식 등의 문법이 달라 오류가 나요. 앱이나 패키지가 Python 원본 코드를 직접 분석하거나 특정 인터프리터 버전, 운영체제, 외부 라이브러리에 의존하면 별도 설정이나 Python 파일이 필요할 수 있어요. Python의 모든 버전과 모든 외부 패키지의 완전한 호환을 보장하지 않아요.

### 실행 환경의 한도

| 항목 | 2.2 동작 |
|---|---|
| 소스 파일 | UTF-8, 한 파일 4 MiB, 토큰 40만 개, 괄호 중첩 최대 170단계 |
| 정적 카이만 모듈 | 메인 포함 256개, 합계 최대 33,554,432자. 지나치게 깊은 구문은 더 일찍 제한될 수 있어요. |
| 내장 HTTP | 기본 127.0.0.1, 요청 본문 최대 1 MiB, 동시 연결 32개, 사용 중이면 503. 내장 클라이언트 응답 본문 최대 16 MiB |
| 브라우저 | 출력 256 KiB, 실행 중 추적 이벤트와 대기 시간에 제한이 있어요. 장시간 작업은 터미널에서 실행하세요. |
| 운영체제 | 이 배포본과 확장은 macOS에서 검증했어요. 다른 환경에서는 Python으로 `caiman.pyz`를 실행할 수 있어요. |

### 소스 찾아보기

[어휘 분석](caiman_lang/lex.py) · [문장](caiman_lang/parser.py) · [선택과 반복](caiman_lang/flow.py) · [표현식](caiman_lang/expressions.py) · [컴파일](caiman_lang/compiler.py) · [내장 함수](caiman_lang/values.py) · [실행](caiman_lang/runtime.py) · [모듈](caiman_lang/imports.py) · [HTTP](caiman_lang/http_host.py) · [터미널](caiman_lang/cli.py) · [디버거](caiman_lang/debug.py) · [VS Code](vscode/extension.js) · [빌드와 검증](README.md)

<a id="appendix"></a>

## 심화 부록 · 문법 색인과 실습

한 줄씩 직접 바꿔 보고 `./caiman check practice.cai`로 검사한 뒤 `./caiman practice.cai`로 실행하세요. 각 예제는 새 파일에서 독립적으로 실행할 수 있어요.
| 문법 | 용도 | 찾을 장 |
|---|---|---|
| `=`, `+=`, `++`, `--`, `:=`, `del` | 대입, 갱신, 삭제 | [03](#ch03) · [05](#ch05) · [22](#ch22) |
| `!`, `&&`, `\|\|`, `??`, `??=`, `? :` | 조건 계산과 기본값 | [05](#ch05) · [06](#ch06) |
| `pick`, `when`, `else` | 선택과 분기 | [06](#ch06) |
| `repeat`, `until`, `while`, `break`, `continue` | 반복과 중단 | [07](#ch07) |
| `each`, `as`, `where`, `..` | 목록과 범위 | [07](#ch07) · [22](#ch22) |
| `return`, `lambda`, `*`, `**`, `/`, `@` | 함수와 인자 | [11](#ch11) · [21](#ch21) |
| `class`, `extends`, `init`, `this`, `super` | 클래스 | [20](#ch20) |
| `global`, `nonlocal` | 변수 범위 | [11](#ch11) · [21](#ch21) |
| `import`, `from`, `as`, `py` | 모듈과 패키지 | [14](#ch14) · [28](#ch28) |
| `GET`, `POST`, `req`, `response`, `listen` | 서버와 요청 | [18](#ch18) · [19](#ch19) · [29](#ch29) |
| `try`, `catch`, `catch*`, `throw`, `finally`, `with` | 예외와 정리 | [13](#ch13) · [24](#ch24) |
| `match`, `case`, `default`, `_` | 구조 분해 | [24](#ch24) |
| `yield`, `yield from`, `async`, `await` | 제너레이터와 비동기 | [25](#ch25) · [26](#ch26) |
| `type`, `[T]`, `@dataclass` | 타입 표시 | [27](#ch27) |
| `assert`, `test`, `check`, `fmt` | 검사와 서식 | [31](#ch31) |
| `if`, `for`, `of`, `function` | 이전 표기와 호환 | [34](#ch34) |
### 1. 값이 없을 때만 대입하기

`??=`은 이미 있는 변수 하나에만 써요. count가 0이라서 5로 바뀌지 않아요. 값이 없는 limit은 10이 돼요. `:=`는 식의 결과를 변수에 담으면서 그 값으로 비교도 해요.
~~~caiman
config = {count: 0}
count = config.count
count ??= 5
limit = config.limit ?? 10
when (size := len([1, 2, 3])) > 2:
    print(count, limit, size)  // 0 10 3
~~~

### 2. 대입과 삭제

연쇄 대입은 오른쪽을 한 번 계산해요. 두 값을 맞바꿀 때는 오른쪽 묶음을 먼저 계산해요. 슬라이스에 다른 길이의 배열을 넣으면 크기가 달라질 수 있어요. `del`은 변수, 배열 요소, 슬라이스나 객체 필드를 삭제해요.
~~~caiman
left = right = 2
left, right = right, left + 3
row = [left, right, 99]
row[1:2] = [7, 8]
del row[-1]
print(row)  // [2, 7, 8]
~~~

### 3. 분류한 결과를 다시 거르기

`pick`이 항목의 분류를 정해요. 첫 번째 `each`가 새 객체 배열을 만들고, 두 번째 `each`는 음수를 빼고 출력해요. `where` 뒤를 `row.label == "digit"`으로 바꾸면 3만 남아요.
~~~caiman
bucket(n) = pick n:
    < 0: "negative"
    0: "zero"
    1..9: "digit"
    else: "large"

rows = each [-2, 0, 3, 10] as n:
    {number: n, label: bucket(n)}

each rows as row where row.number >= 0:
    print(row.number, row.label)
~~~

### 4. 직접 만든 클래스를 len과 sum에 연결하기

`__len__`은 길이를, `__iter__`는 반복자를 제공해요. `@classmethod`는 전달받은 클래스 `cls`로 새 인스턴스를 만들어요. `@staticmethod`는 묵시적으로 받는 인자 없이 동작해요.
~~~caiman
class Bag:
    init(*items):
        this.items = list(items)

    __len__() = this.items.length

    __iter__():
        yield from this.items

    @classmethod
    empty() = cls()

    @staticmethod
    valid(x) = x >= 0

bag = Bag(2, 4, 6)
print(len(bag), sum(bag), len(Bag.empty()), Bag.valid(2))  // 3 12 0 true
~~~

### 5. 오류의 원인 보존하기

`throw 새오류 from 원인`은 오류를 다른 표현으로 바꾸면서 원래 오류도 보관해요. `catch (ValueError as err)`로 객체를 받아 `err.__cause__`를 확인하세요. 출력은 `invalid count true`예요.
~~~caiman
parse(text):
    try:
        return int(text)
    catch (ValueError as cause):
        throw ValueError("invalid count") from cause

try:
    parse("x")
catch (ValueError as err):
    print(str(err), isinstance(err.__cause__, ValueError))
~~~

### 6. 비동기 스트림에서 필요한 값만 모으기

`async each`가 다음 값을 기다리고 `where`가 짝수만 통과시켜요. 콜론 오른쪽에서 각 값을 제곱해 배열로 돌려줘요. 결과를 전부 보관할 필요가 없다면 대입을 빼고 반복문에서 한 건씩 처리하세요.
~~~caiman
import asyncio

async stream():
    each 1..4 as n:
        await asyncio.sleep(0)
        yield n

async squares():
    return async each stream() as n where n % 2 == 0: n * n

print(await squares())  // [4, 16]
~~~

### 7. 타입 별칭과 기본 타입 매개변수

이 예제는 **Python 3.13 이상**이 필요해요. `T = int`는 타입 인자를 생략했을 때의 기본값이고 `T: int`는 타입의 상한이에요. 타입 검사 도구를 위한 표시예요. 실행할 때 자료를 검사하려면 `isinstance(value, int)`처럼 따로 확인하세요.
~~~caiman
type Names = list[str]
type Table[T = int] = dict[str, T]
identity[T: int](x: T): T = x

print(identity(42))
~~~

### 8. 미니 프로젝트 · CLI와 서버가 공유하는 계산 함수

결제된 주문만 합산하고 합계가 0원이거나 5,000원 이상이면 배송비를 면제해요. `count`는 결제된 주문 행 수, `total`은 상품 합계, `due`는 배송비를 더한 값이에요. 입력은 0 이상의 정수 가격과 양의 정수 수량으로 검증됐다고 가정해요.
~~~caiman
summarize(rows):
    amounts = each rows as row where row.paid:
        row.price * row.qty
    total = amounts.sum()
    shipping = pick total:
        0: 0
        >= 5000: 0
        else: 3000
    return {count: amounts.length, total: total, due: total + shipping}

data = [
    {price: 2500, qty: 2, paid: true},
    {price: 500, qty: 1, paid: false}
]
print(json.stringify(summarize(data)))
assert summarize(data).due == 5000
assert summarize([]).due == 0
assert summarize([{price: 4999, qty: 1, paid: true}]).due == 7999
~~~

첫 줄은 `{"count":1,"due":5000,"total":5000}`이에요. 검사가 통과하면 assert는 아무것도 출력하지 않아요. 5000을 5001로 변경하고 어떤 경계값 검사가 실패하는지 확인해 보세요.

**다음 단계**로 `summarize` 정의만 `billing.cai`에 저장해 보세요. CLI는 `import "billing.cai" as bill`로 불러와 `print(json.stringify(bill.summarize(json.parse(stdin()))))`로 사용해요. 서버에서는 `POST "/summary":` 아래에 `return bill.summarize(req.body)`를 들여쓰고 마지막에 `listen(8080)`을 둬요. 요청값 검사는 [orders.cai](examples/orders.cai), CLI는 [report.cai](examples/report.cai), 서버는 [api.cai](examples/api.cai)에서 확인할 수 있어요. 이 세 배포 예제는 배송비를 더하기 전의 주문 합계를 다뤄요.

[목차로 돌아가기](#contents)
