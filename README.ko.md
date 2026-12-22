# Caiman

[English](README.md) · [日本語](README.ja.md) · [简体中文](README.zh.md) · [Русский](README.ru.md)

카이만은 스크립트, 터미널 도구, 웹 서비스를 만드는 작은 언어예요. 파이썬만큼 쉽게 배울 수 있고 문법은 카이만만의 것이에요. 실행기는 C로 만든 프로그램 하나이고 따로 설치할 것이 없어요.

[웹사이트](https://caiman.cholab.kr/ko/) · [브라우저에서 실행](https://caiman.cholab.kr/ko/play/) · [다운로드](https://caiman.cholab.kr/ko/download/) · [설명서](GUIDE.ko.md)

~~~caiman
let scores = {Ada: 91, Lin: 68, Kai: 84}

each scores as name, score
    let result = pick score
        >= 90 => "excellent"
        >= 70 => "pass"
        else => "try again"
    end
    print("{name}: {result}")
end

let best = scores.values().max()
print("Best score: {best}")
~~~

출력:

~~~text
Ada: excellent
Lin: try again
Kai: pass
Best score: 91
~~~

## 들어 있는 것

- 이름을 잘못 쓰거나 `end`를 빠뜨리거나 종류가 다른 값을 쓰면, 코드의 위치와 함께 쉬운 말로 알려 줘요. 안내문은 한국어, 영어, 일본어, 중국어, 러시아어로 나와요.
- 문자열에 값을 바로 넣어요: `"{name}: {price * 2}"`. 목록, 맵, 범위, 함수, 나만의 객체, 오류 처리도 있어요.
- 파일, JSON, HTTP 요청, 다른 프로그램 실행, 날짜, 무작위 수가 기본으로 들어 있어요.
- 웹 서비스가 언어의 일부예요: `serve 8080` 안에 `GET`과 `POST`를 써요.
- `caiman test`, `caiman check`, `caiman fmt`와 VS Code 확장이 함께 있어요.
- [HTML 파일 하나로 된 편집기](https://caiman.cholab.kr/files/caiman-3.0.0.html): 인터넷 없이도 되고, 같은 다섯 언어로 쓸 수 있어요.

## 설치

Mac:

~~~sh
curl -fLO https://caiman.cholab.kr/files/caiman-3.0.0-macos.zip
unzip caiman-3.0.0-macos.zip
./caiman-3.0.0/caiman caiman-3.0.0/examples/hello.cai
~~~

Linux는 [다운로드](https://caiman.cholab.kr/ko/download/)에서 `caiman-3.0.0-linux-x64.tar.gz`나 `caiman-3.0.0-linux-arm64.tar.gz`를 받으세요. Windows는 WSL에서 쓰세요. VS Code 확장은 `caiman-3.0.0.vsix`예요. **확장 → … → VSIX에서 설치**를 고르세요.

소스에서 만들려면 C 컴파일러(clang이나 gcc)와 `make`가 필요해요.

~~~sh
git clone https://github.com/choterry77777-ux/caiman.git
cd caiman
make
./caiman examples/cart.cai
sudo make install
~~~

## 예제

- [greet.cai](examples/greet.cai): 입력과 시간에 맞는 인사
- [guess.cai](examples/guess.cai): 숫자 맞히기 게임
- [words.cai](examples/words.cai): 파일에서 가장 많이 나온 단어
- [sales.cai](examples/sales.cai): CSV 파일 합계
- [todo.cai](examples/todo.cai): JSON에 저장하는 할 일 목록
- [shapes.cai](examples/shapes.cai): 객체의 종류와 [테스트](examples/shapes_test.cai)
- [notes.cai](examples/notes.cai): JSON 파일을 쓰는 웹 서비스

## 카이만 개발하기

실행기는 [src](src)에 있어요. `lex.c`와 `parse.c`가 코드를 읽고, `compile.c`가 바이트코드로 바꾸고, `vm.c`가 실행해요. 브라우저판은 [wasm](wasm)에 있어요. `make test`는 설명서의 모든 예제를 포함한 테스트를 실행해요. `make test-asan`은 메모리 검사를 켜고 반복하고, `make test-server`는 HTTP 서버와 명령줄을 시험해요.

## 카이만 2

카이만 3은 새 언어예요. 파이썬 위에서 돌던 카이만 2의 프로그램은 고쳐야 해요. [카이만 2에서 옮기기](GUIDE.ko.md#two)를 보세요. 카이만 2.2는 [릴리스](https://github.com/choterry77777-ux/caiman/releases/tag/v2.2.0)로 계속 받을 수 있어요.

MIT 라이선스예요. [LICENSE](LICENSE)를 보세요.
