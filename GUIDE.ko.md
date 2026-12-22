# 카이만 3 설명서

카이만은 스크립트, 터미널 도구, 웹 서비스를 만드는 작은 언어예요. 어떤 언어든 코드를 조금 써 봤다면 반나절이면 끝까지 읽을 수 있어요. 처음이라면 1장부터 예제를 직접 입력하면서 따라오세요.

여기 있는 예제는 모두 카이만 3.0.0으로 실행했고, 바로 아래 상자가 실제 출력이에요.

[English](GUIDE.en.md) · [日本語](GUIDE.ja.md) · [简体中文](GUIDE.zh.md) · [Русский](GUIDE.ru.md)

<a id="contents"></a>

## 목차

- [한눈에 보는 카이만](#quick)
- [01 · 첫 프로그램](#ch01)
- [02 · 값과 이름](#ch02)
- [03 · 문자열](#ch03)
- [04 · 숫자와 입력](#ch04)
- [05 · 조건](#ch05)
- [06 · pick으로 고르기](#ch06)
- [07 · 반복](#ch07)
- [08 · 목록](#ch08)
- [09 · 목록 만들기](#ch09)
- [10 · 맵](#ch10)
- [11 · 함수](#ch11)
- [12 · 나만의 종류](#ch12)
- [13 · 실패 다루기](#ch13)
- [14 · 파일과 JSON](#ch14)
- [15 · 여러 파일로 나누기](#ch15)
- [16 · 터미널 프로그램](#ch16)
- [17 · 웹 서비스](#ch17)
- [18 · 다른 서비스 부르기](#ch18)
- [19 · 테스트와 정리](#ch19)
- [20 · 알아 두면 좋은 것](#ch20)
- [함수 목록](#ref)
- [카이만 2에서 옮기기](#two)

<a id="quick"></a>

## 한눈에 보는 카이만

~~~caiman
-- 장바구니에 담은 물건
let cart = [
    {name: "펜", price: 3, qty: 4},
    {name: "책", price: 20, qty: 1},
]

fun cost(item) => item.price * item.qty

each cart as item
    print("{item.name}: {cost(item)}")
end

let total = cart.map(cost).sum()
let shipping = pick total
    >= 50 => 0
    >= 30 => 2
    else => 5
end
print("합계: {total + shipping}")
~~~

~~~text
펜: 12
책: 20
합계: 34
~~~

`let`은 이름을 만들어요. 블록은 줄을 바꿔 시작하고 `end`로 닫아요. 한 줄로 끝나는 내용은 `=>` 뒤에 써요. 큰따옴표 안의 `{...}`에는 값이 들어가요.

| 하고 싶은 일 | 쓰는 법 |
|---|---|
| 설명 달기 | `-- 메모` |
| 출력 | `print("안녕", 1 + 2)` |
| 만들고 바꾸기 | `let x = 1`, `x = 2` |
| 바뀌지 않는 값 | `const LIMIT = 10` |
| 문자열에 값 넣기 | `"합계: {x}"` |
| 참, 거짓, 값 없음 | `true`, `false`, `null` |
| 그리고, 또는, 아님 | `a && b`, `a \|\| b`, `!a` |
| 몫, 나머지, 거듭제곱 | `7 div 2`, `7 % 2`, `2 ^ 10` |
| `null`일 때 대신 쓸 값 | `name ?? "손님"` |
| 둘 중 하나 고르기 | `ok ? "예" : "아니요"` |
| 조건에 따라 실행 | `when x > 0` … `else` … `end` |
| 여럿 중에 고르기 | `pick x` … `end` |
| 목록 훑기 | `each items as item` … `end` |
| 횟수만큼 반복 | `repeat 5 as i` … `end` |
| 범위 | `1..5`, `0..<5`, `0..10 by 2` |
| 함수 | `fun add(a, b) => a + b` |
| 이름 없는 함수 | `x => x * 2` |
| 결과 돌려주기 | `give value` |
| 나만의 종류 | `kind Dog(name)` … `end` |
| 실패 알리고 처리하기 | `fail "이유"`, `try` … `rescue err` … `end` |
| 다른 파일 쓰기 | `use "tools.cai" as tools` |
| 웹 서비스 | `serve 8080` … `end` |

<a id="ch01"></a>

## 01 · 첫 프로그램

가장 빠른 방법은 [실행기](https://caiman.cholab.kr/ko/play/)예요. 설치 없이 브라우저에서 카이만을 실행해요.

Mac에 설치하려면 이렇게 하세요.

~~~sh
curl -fLO https://caiman.cholab.kr/files/caiman-3.0.0-macos.zip
unzip caiman-3.0.0-macos.zip
cd caiman-3.0.0
./caiman examples/hello.cai
~~~

Linux에서는 `caiman-3.0.0-linux-x64.tar.gz`나 `caiman-3.0.0-linux-arm64.tar.gz`를 받아 `tar xzf`로 풀어요. Windows에서는 WSL의 Linux에서 쓰세요. 카이만은 실행 파일 하나이고 따로 설치할 것이 없어요. `/usr/local/bin`처럼 `PATH`에 있는 폴더로 복사하면 어디서든 `caiman`으로 실행돼요.

아래 내용을 `hello.cai`로 저장하고 `caiman hello.cai`를 실행하세요.

~~~caiman
print("안녕, 카이만!")
~~~

~~~text
안녕, 카이만!
~~~

한 줄씩 시험해 보려면 파일 없이 `caiman`만 실행하세요. 입력한 줄의 값을 바로 보여 줘요. Ctrl+D를 누르면 끝나요.

VS Code에서는 **확장 → … → VSIX에서 설치**로 확장을 설치하세요. `.cai` 파일을 열고 ⌘⌥R(Linux는 Ctrl+Alt+R)을 누르면 실행돼요. 입력하는 동안 틀린 곳에 밑줄이 생겨요.

안내문은 시스템 언어에 따라 한국어, 영어, 일본어, 중국어, 러시아어로 나와요. 직접 고르려면 `--lang ko`를 붙이거나 환경 변수 `CAIMAN_LANG=ko`를 설정하세요.

<a id="ch02"></a>

## 02 · 값과 이름

~~~caiman
let apples = 3
let price = 0.5
apples = apples + 2
apples += 1
print(apples, apples * price)

const LIMIT = 10
print(apples < LIMIT)
~~~

~~~text
6 3
true
~~~

`let`은 이름을 만들고 `=`는 값을 바꿔요. 바뀌면 안 되는 값에는 `const`를 쓰세요. `print`는 값 사이에 한 칸을 띄워 출력해요. `+=`, `-=`, `*=`, `/=`, `%=`는 지금 값에 바로 계산해요.

이름은 `let`으로만 만들어지기 때문에, 이름을 잘못 쓰면 프로그램이 시작되기 전에 알려 줘요.

~~~caiman
let count_of_apples = 3
count_of_aples = 5
~~~

~~~text
main.cai:2:1 - 문법 오류
`count_of_aples`라는 이름이 없어요. 혹시 `count_of_apples`인가요?
  2 | count_of_aples = 5
    | ^
~~~

기본 값은 숫자, 문자열, `true`, `false`, `null`이에요. `null`은 값이 없다는 뜻이에요. `typeof(x)`는 `x`가 무엇인지 알려 줘요.

이름은 만들어진 블록 안에서만 쓸 수 있고 `end`를 지나면 사라져요. 한글로도 지을 수 있어서 `let 가격 = 3`도 돼요.

`let` 하나로 목록이나 맵을 나눠 담을 수 있어요. `[first, ...others]`라고 쓰면 남은 항목을 목록으로 모아요. `=` 양쪽에 목록을 쓰면 값을 맞바꿔요.

~~~caiman
let [first, second] = ["금", "은"]
let {city, zip} = {city: "Seoul", zip: "04524", country: "KR"}
print(first, second, city, zip)

[first, second] = [second, first]
print(first, second)

let [head, ...others] = [1, 2, 3]
print(head, others)
~~~

~~~text
금 은 Seoul 04524
은 금
1 [2, 3]
~~~

설명은 `--`부터 줄 끝까지예요. 다음 줄이 `.`, `&&`, `||`, `??`, `?`, `:`로 시작하면 앞줄에 이어져요.

~~~caiman
let ok = 3 > 2
    && 5 > 4
let word = "a,b,c"
    .split(",")
    .reverse()
    .join("")
print(ok, word)
~~~

~~~text
true cba
~~~

<a id="ch03"></a>

## 03 · 문자열

~~~caiman
let item = "차"
let price = 4.5
print("{item}: {price * 2}")
print('C:\new\{folder}')
print("첫 줄\n둘째 줄")

let letter = """
    {item}를 좋아하는 분께,
      여기는 두 칸이 남아요.
    """
print(letter)
~~~

~~~text
차: 9
C:\new\{folder}
첫 줄
둘째 줄
차를 좋아하는 분께,
  여기는 두 칸이 남아요.
~~~

- 큰따옴표: `{...}`에 값이 들어가고, `\n`은 줄을 바꿔요. 기호 자체를 쓰려면 `\"`, `\\`, `\{`로 적어요.
- 작은따옴표: 적은 그대로예요.
- 큰따옴표 세 개: 여러 줄을 써요. 닫는 따옴표만큼의 들여쓰기는 각 줄에서 빠져요.

`+`는 문자열끼리 이어요. 문자열과 숫자는 이을 수 없으니 `"{n}개"`처럼 쓰세요.

~~~caiman
let title = "  The Quiet River  ".trim()
print(title.upper(), count(title))
print(title.split())
print(title.has("Quiet"), title.starts("The"), title.index("River"))
print(title.replace("Quiet", "Loud"))
print(title[0], title[-1], title[4..8], title[4..])
print("7".padleft(3, "0"), "ab".repeat(3), "a-b-c".split("-").join("/"))
~~~

~~~text
THE QUIET RIVER 15
["The", "Quiet", "River"]
true true 10
The Loud River
T r Quiet Quiet River
007 ababab a/b/c
~~~

첫 글자의 위치는 0이고 `-1`은 마지막 글자예요. `4..8` 같은 범위는 양 끝을 포함해서 잘라요. 메서드는 원래 문자열을 바꾸지 않고 새 문자열을 돌려줘요. 전체 메서드는 [함수 목록](#ref)에 있어요.

<a id="ch04"></a>

## 04 · 숫자와 입력

~~~caiman
print(7 / 2, 7 div 2, 7 % 2)
print(-7 div 2, -7 % 2)
print(2 ^ 10, 9 ^ 0.5)
print(1_000_000, 0xff, 0b1010)
print(0.1 + 0.2, (0.1 + 0.2).round(2))
print((1234567.891).commas(2), (2 / 3).fixed(3))
print(min(4, 9, 2), (-3).abs(), (3.7).floor(), (3.2).ceil())
~~~

~~~text
3.5 3 1
-4 1
1024 3
1000000 255 10
0.30000000000000004 0.3
1,234,567.89 0.667
2 3 3 4
~~~

`/`는 소수점까지 나눠요. `div`는 내림한 몫, `%`는 나머지예요. `^`는 거듭제곱이에요. 숫자는 한 종류이고 약 16자리까지 정확해서 `0.1 + 0.2`에는 아주 작은 오차가 보여요. 계산할 값은 `.round(2)`로, 출력할 값은 `.fixed(2)`로 자릿수를 맞추세요.

`ask`는 한 줄을 입력받아 문자열로 돌려줘요. 계산하려면 `number`로 바꾸세요.

~~~caiman
let celsius = number(ask("°C? "))
print("{celsius} °C = {(celsius * 9 / 5 + 32).fixed(1)} °F")
~~~

~~~text
°C? 12.5
12.5 °C = 54.5 °F
~~~

~~~caiman
let name = ask("이름이 뭐예요? ")
print("반가워요, {name}!")
~~~

~~~text
이름이 뭐예요? 민아
반가워요, 민아!
~~~

**해 보기.** 가격과 개수를 입력받아, 쉼표를 넣은 합계를 출력해 보세요.

<a id="ch05"></a>

## 05 · 조건

~~~caiman
let hour = 15

when hour < 12
    print("좋은 아침")
else when hour < 18
    print("좋은 오후")
else
    print("좋은 저녁")
end

when hour == 15 => print("차 마실 시간")
~~~

~~~text
좋은 오후
차 마실 시간
~~~

조건이 참인 첫 번째 `when`만 실행되고 나머지는 건너뛰어요. `else`는 없어도 돼요.

~~~caiman
let age = 20
let member = false
print(age >= 18 && !member)
print(age < 13 || age > 64)
print(3 in [1, 2, 3], "z" !in "abc")
print(age >= 18 ? "성인" : "어린이")

let nickname = null
print(nickname ?? "손님")
~~~

~~~text
true
false
true true
성인
손님
~~~

비교는 `==`, `!=`, `<`, `<=`, `>`, `>=`로 해요. `in`은 목록, 맵, 범위, 문자열에 들어 있는지 보고 `!in`은 그 반대예요. `a ?? b`는 `a`가 `null`일 때만 `b`가 돼요.

조건은 `true`나 `false`여야 해요. 빈 목록이나 0이 거짓인지 카이만은 짐작하지 않아요.

~~~caiman
let items = []
when items => print("비어 있지 않음")
~~~

~~~text
main.cai:2:6 - 실행 오류
조건은 true나 false여야 하는데 이 값은 목록이에요. `x != null`이나 `count(x) > 0`처럼 비교하세요.
  2 | when items => print("비어 있지 않음")
    |      ^
~~~

이럴 때는 `count(items) > 0`으로 쓰세요.

<a id="ch06"></a>

## 06 · pick으로 고르기

`pick`은 값 하나를 여러 경우와 차례로 비교해서 처음 맞는 것을 써요.

~~~caiman
fun grade(score) => pick score
    100 => "S"
    >= 90 => "A"
    80..<90 => "B"
    else => "C"
end
print(grade(100), grade(93), grade(85), grade(12))

let day = "sun"
pick day
    "sat", "sun" => print("주말")
    else
        print("평일")
        print("9시에 봐요")
    end
end
~~~

~~~text
S A B C
주말
~~~

경우에는 값 하나, 쉼표로 나눈 여러 값, `>= 90` 같은 비교, 범위, `in 목록`, `is 종류`를 쓸 수 있어요. `grade`처럼 값을 돌려줄 수도 있고 코드만 실행할 수도 있어요. 값을 돌려주는 `pick`에는 결과가 늘 있도록 `else`를 꼭 써야 해요.

비교할 값을 빼면 조건을 그대로 늘어놓을 수 있어요.

~~~caiman
let temperature = 31
let windy = true
let advice = pick
    temperature > 30 && windy => "연날리기"
    temperature > 30 => "수영"
    else => "독서"
end
print(advice)
~~~

~~~text
연날리기
~~~

<a id="ch07"></a>

## 07 · 반복

~~~caiman
each ["빨강", "초록"] as color, i
    print(i, color)
end

each 1..5 as n => write("{n} ")
print("")
each 10..0 by -5 as n => print(n)

repeat 3 => write("*")
print("")
~~~

~~~text
0 빨강
1 초록
1 2 3 4 5 
10
5
0
***
~~~

`each`는 목록, 맵, 범위, 문자열을 하나씩 훑어요. `as` 뒤의 두 번째 이름은 0부터 세는 위치예요. `1..5`는 5를 포함하고 `1..<5`는 5 앞에서 멈춰요. 간격을 바꾸려면 `by`를 쓰고, 거꾸로 세려면 음수를 쓰세요.

`repeat 5`는 다섯 번 반복해요. `repeat 5 as i`는 0부터 4까지 세기도 해요.

~~~caiman
let left = 10
while left > 0
    left -= 3
    when left == 4 => skip
    when left < 0 => stop
    print(left)
end

let tries = 0
until tries == 3 => tries += 1
print(tries)
~~~

~~~text
7
1
3
~~~

`while`은 조건이 참인 동안, `until`은 조건이 참이 될 때까지 반복해요. `stop`은 반복을 끝내고 `skip`은 다음 차례로 넘어가요.

**해 보기.** 1부터 30까지 출력하되 3의 배수는 `fizz`로 바꿔 보세요.

<a id="ch08"></a>

## 08 · 목록

~~~caiman
let trees = ["참나무", "소나무"]
trees.add("자작나무")
print(count(trees), trees[0], trees[-1])
trees[1] = "단풍나무"
trees.insert(0, "느릅나무")
print(trees)
print(trees.remove(0), trees.pop())
print(trees)

let n = [10, 20, 30, 40, 50]
print(n[1..3], n[..<2], n[3..], n[-2..])
print([0, ...n, 60], 20 in n, n.index(30))
~~~

~~~text
3 참나무 자작나무
["느릅나무", "참나무", "단풍나무", "자작나무"]
느릅나무 자작나무
["참나무", "단풍나무"]
[20, 30, 40] [10, 20] [40, 50] [40, 50]
[0, 10, 20, 30, 40, 50, 60] true 2
~~~

`add`, `insert`, `remove`, `pop`, `shift`, `drop`, `clear`는 목록 자체를 바꿔요. 나머지 메서드는 그대로 두고 새 목록을 돌려줘요. 목록 밖의 위치를 읽으면 오류가 나요. `trees[9] ?? "없음"`처럼 대신 쓸 값을 적으면 괜찮아요. 범위가 목록을 벗어나면 있는 만큼만 나와요.

`...`는 목록의 항목을 다른 목록 안에 풀어 넣어요.

이름은 목록을 담고 있지 않고 가리키고 있어요. 그래서 두 이름이 같은 목록을 함께 쓸 수 있어요.

~~~caiman
let a = [1, 2]
let b = a
let c = a.copy()
a.add(3)
print(b, c)
~~~

~~~text
[1, 2, 3] [1, 2]
~~~

<a id="ch09"></a>

## 09 · 목록 만들기

`each`를 `=>`로 한 줄에 쓰면 결과의 목록이 돼요. `where`는 원하는 항목만 남겨요.

~~~caiman
let prices = [12, 5, 30, 8]
print(each prices as p where p >= 8 => p * 2)
print(each 1..3 as n => "#{n}")

let people = [
    {name: "Ada", team: "red", score: 91},
    {name: "Lin", team: "blue", score: 78},
    {name: "Kai", team: "red", score: 84},
]
print(people
    .keep(p => p.score > 80)
    .sort(p => p.score)
    .map(p => p.name))
print(people.map(p => p.score).max())
print(people.group(p => p.team).red.count(p => p.score > 90))
print(prices.fold(0, (sum, p) => sum + p), prices.sum())
~~~

~~~text
[24, 60, 16]
["#1", "#2", "#3"]
["Kai", "Ada"]
91
1
55 55
~~~

`p => p.score`는 이름 없는 작은 함수예요. 이런 함수를 받는 목록 메서드가 많아요.

- `map`은 항목을 바꾸고 `keep`은 걸러요.
- `sort`는 함수가 돌려준 값으로 정렬해요. 거꾸로 정렬하려면 `-x`를 쓰세요.
- `group`은 항목을 키별로 모아 맵으로 만들어요.
- `find`, `any`, `all`, `count`는 항목을 찾거나 세요.
- `fold`는 모든 항목을 값 하나로 합쳐요.

매개변수가 둘인 함수는 위치도 받아요: `items.map((item, i) => ...)`.

<a id="ch10"></a>

## 10 · 맵

맵은 키마다 값을 저장해요.

~~~caiman
let stock = {apple: 3, "dried fig": 12}
stock.pear = 7
stock["dried fig"] -= 2
print(stock)
print(stock.apple, stock["dried fig"], stock.melon)
print("pear" in stock, count(stock), stock.keys())
stock.remove("apple")

each stock as name, amount
    print("{name}: {amount}")
end

let more = {...stock, melon: 1}
print(more.get("kiwi", 0), more.melon)
~~~

~~~text
{apple: 3, "dried fig": 10, pear: 7}
3 10 null
true 3 ["apple", "dried fig", "pear"]
dried fig: 10
pear: 7
0 1
~~~

키가 평범한 이름이면 `map.key`로, 그 밖의 키나 변수에 든 키는 `map["키"]`로 써요. 없는 키는 `null`이에요. 맵은 키를 추가한 순서를 기억해요. 변수 이름과 키가 같으면 `{name: name}` 대신 `{name}`으로 줄여 써요.

단어 세기도 몇 줄이면 돼요.

~~~caiman
let line = "the cat and the dog and the bird"
let seen = {}
each line.split() as word
    seen[word] = seen.get(word, 0) + 1
end
each seen.pairs().sort(p => -p[1]) as [word, times] where times > 1
    print("{word.padright(5)}{"*".repeat(times)}")
end
~~~

~~~text
the  ***
and  **
~~~

목록에 맵이 들어 있으면 `each`에서 필요한 키를 바로 이름으로 받을 수 있어요.

~~~caiman
let cart = [{name: "펜", price: 3, qty: 4}, {name: "컵", price: 7, qty: 1}]
each cart as {name, price, qty} => print(name, price * qty)
~~~

~~~text
펜 12
컵 7
~~~

`?.`는 `null`을 만나면 오류를 내지 않고 멈춰요.

~~~caiman
let user = {name: "Ada", address: null}
print(user.address?.city)
print(user.address?.city ?? "모름")
~~~

~~~text
null
모름
~~~

<a id="ch11"></a>

## 11 · 함수

~~~caiman
fun area(width, height = width)
    let result = width * height
    give result
end
print(area(4), area(4, 5))

fun double(n) => n * 2
print(double(21))

fun report(title, ...values)
    print("{title}: {values.join(", ")}")
end
report("홀수", 1, 3, 5)
~~~

~~~text
16 20
42
홀수: 1, 3, 5
~~~

짧은 함수는 `=>`로 써요. 긴 함수는 `end`로 닫고 `give`로 결과를 돌려줘요. `give`가 없으면 결과는 `null`이에요. 매개변수에 기본값을 줄 수 있고, `...values`는 남은 값을 목록으로 모아요.

파일 맨 바깥의 함수는 순서와 상관없이 서로 부를 수 있어요. 함수 안에 만든 함수는 쓰기 전에 먼저 정의해야 해요.

함수도 값이에요. 저장하고, 넘기고, 돌려줄 수 있어요. 함수는 자기 바깥의 이름을 기억해요.

~~~caiman
let twice = f => x => f(f(x))
let add3 = x => x + 3
print(twice(add3)(10))

fun counter()
    let n = 0
    fun next()
        n += 1
        give n
    end
    give next
end
let ticket = counter()
ticket()
print(ticket(), ticket())
~~~

~~~text
16
2 3
~~~

<a id="ch12"></a>

## 12 · 나만의 종류

`kind`는 데이터를 담고 메서드를 가진 객체를 설명해요.

~~~caiman
kind Account(owner, balance = 0)
    let history = []

    fun deposit(amount)
        check amount > 0, "금액은 0보다 커야 해요"
        my.balance += amount
        my.history.add(amount)
    end

    fun text() => "{my.owner}: {my.balance}"
end

let acc = Account("Mina")
acc.deposit(50)
acc.deposit(20)
print(acc)
print(acc.owner, acc.history, acc is Account)
~~~

~~~text
Mina: 70
Mina [50, 20] true
~~~

매개변수는 필드가 되고 `let`으로 필드를 더 만들어요. 메서드 안에서 `my`는 그 객체예요. `text()`를 만들면 `print`가 객체를 보여 줄 때 써요. `check`는 조건이 거짓이면 오류를 내고 멈춰요.

`from`으로 다른 종류를 이어받을 수 있어요. `base`는 바꾸기 전의 메서드를 불러요.

~~~caiman
kind Animal(name)
    let sound = "..."
    fun speak() => "{my.name}: {my.sound}"
end

kind Cat(name, color) from Animal(name)
    let sound = "야옹"
    fun speak() => base.speak() + "!"
end

let pets = [Animal("물고기"), Cat("나비", "grey")]
each pets as pet => print(pet.speak())
print(pets[1] is Animal, typeof(pets[1]))
~~~

~~~text
물고기: ...
나비: 야옹!
true Cat
~~~

`x is Animal`은 `Animal`과 그것을 이어받은 모든 종류에서 참이에요.

<a id="ch13"></a>

## 13 · 실패 다루기

`fail`은 하던 일을 멈추고 오류를 알려요. `try`와 `rescue`로 처리해요.

~~~caiman
fun half(value)
    let n = number(value)
    when n % 2 != 0 => fail "홀수예요: {n}"
    give n / 2
end

each ["8", "7", "abc"] as value
    try
        print(half(value))
    rescue err
        print("[{err.kind}] {err.message}")
    end
end

print(try half("x") else 0)
~~~

~~~text
4
[fail] 홀수예요: 7
[value] "abc"를 숫자로 바꿀 수 없어요.
0
~~~

오류에는 `message`, `kind`, `line`, `file`, `value`가 있어요. `try x else y`는 짧은 형태로, `x`가 실패하면 `y`가 돼요. `fail {code: 7}`처럼 맵을 넣고 `err.value`로 꺼낼 수도 있어요.

`always`는 오류가 나든 안 나든, `give`를 한 뒤에도 실행돼요.

~~~caiman
fun work()
    try
        print("일하는 중")
        give "끝"
    always
        print("정리하는 중")
    end
end
print(work())
~~~

~~~text
일하는 중
정리하는 중
끝
~~~

아무도 처리하지 않은 오류는 프로그램을 끝내요. 안내문은 오류가 난 곳과 거기까지 부른 순서를 보여 줘요.

~~~caiman
fun price_of(item) => item.price * 2

let items = [{price: 3}, {prise: 4}]
each items as item => print(price_of(item))
~~~

~~~text
6
main.cai:1:34 - 실행 오류
`*` 계산에는 숫자 두 개가 필요한데 null과 숫자가 왔어요.
  1 | fun price_of(item) => item.price * 2
    |                                  ^
  price_of 안에서 · main.cai 4번째 줄에서 부름
~~~

두 번째 항목은 키 이름이 틀려서 `item.price`가 `null`이에요.

<a id="ch14"></a>

## 14 · 파일과 JSON

~~~caiman
file.folder("notes")
file.write("notes/today.txt", "우유 사기\n")
file.append("notes/today.txt", "집에 전화\n")

each file.read("notes/today.txt").lines() as line, i
    print(i + 1, line)
end
print(file.list("notes"), file.exists("notes/none.txt"))
~~~

~~~text
1 우유 사기
2 집에 전화
["today.txt"] false
~~~

경로는 프로그램을 실행한 폴더에서 시작해요. 파일은 UTF-8로 읽고 써요. 파일이 없거나 열 수 없으면 `file.read`가 실패하니, 그럴 수 있는 곳에는 `try`를 쓰세요.

`json.text`는 맵, 목록, 문자열, 숫자, `true`, `false`, `null`을 JSON으로 바꾸고 `json.parse`는 다시 읽어요.

~~~caiman
let saved = {name: "Ada", tags: ["a", "b"], active: true}
file.write("user.json", json.text(saved, true))

let loaded = json.parse(file.read("user.json"))
print(loaded.name, loaded.tags[1], loaded == saved)
print(json.text(loaded))
~~~

~~~text
Ada b true
{"name":"Ada","tags":["a","b"],"active":true}
~~~

<a id="ch15"></a>

## 15 · 여러 파일로 나누기

함께 쓸 함수는 `shapes.cai`처럼 따로 저장하세요.

~~~caiman
const UNIT = "cm"
fun area(w, h) => _round(w * h)
fun _round(n) => n.round(1)
~~~

`use`로 불러와요.

~~~caiman
use "shapes.cai" as shapes

print(shapes.area(3, 4.05), shapes.UNIT)
~~~

~~~text
12.1 cm
~~~

경로는 `use`를 쓴 파일이 있는 곳에서 시작해요. 여러 파일이 불러도 각 파일은 한 번만 실행돼요. `_`로 시작하는 이름은 밖에서 보이지 않아요.

<a id="ch16"></a>

## 16 · 터미널 프로그램

~~~caiman
-- top.cai: 파일에서 가장 많이 나온 단어
when count(args) == 0
    warn("사용법: caiman top.cai FILE [N]")
    exit(2)
end
let limit = number(args[1] ?? 3)

let words = file.read(args[0]).lower().split()
let groups = words.group(w => w)
each groups.keys().sort(w => -count(groups[w]))[..<limit] as word
    print(word, count(groups[word]))
end
~~~

`caiman top.cai words.txt 5`로 실행해요. `args`에는 파일 이름 뒤에 쓴 말들이 들어 있어요. `warn`은 오류 출력에 써서 결과와 섞이지 않아요. `exit(2)`는 프로그램을 끝내면서 문제가 있었다고 셸에 알려요.

`readall()`은 파이프로 들어온 내용을 모두 읽어요: `cat words.txt | caiman count.cai`. `env("HOME")`은 환경 변수를 읽어요.

`system.run`은 다른 프로그램을 실행해요. 명령을 목록으로 적기 때문에 파일 이름에 공백이나 따옴표가 있어도 괜찮아요.

~~~caiman
let result = system.run(["git", "status", "--short"])
when result.code != 0 => fail result.err
print(result.out.lines().map(line => line[3..]))
~~~

파일 이름만으로 실행하려면 첫 줄에 `#!/usr/bin/env caiman`을 쓰고 `chmod +x`를 하세요.

<a id="ch17"></a>

## 17 · 웹 서비스

~~~caiman
let notes = ["화분에 물 주기"]

serve 8080
    GET "/" => "<!doctype html><h1>{count(notes)}</h1>"
    GET "/notes" => {notes: notes}

    GET "/notes/:id"
        let i = number(req.params.id)
        when i !in 0..<count(notes) => give reply(404, {error: "no such note"})
        give {id: i, note: notes[i]}
    end

    POST "/notes"
        notes.add(req.body.note)
        give reply(201, {count: count(notes)})
    end
end
~~~

파일을 실행하고 `http://127.0.0.1:8080/notes`를 열어 보세요. 다른 터미널에서 메모를 보낼 수 있어요.

~~~sh
curl -H 'Content-Type: application/json' -d '{"note": "민아에게 전화"}' http://127.0.0.1:8080/notes
~~~

- 경로 하나는 메서드, 주소, 내용으로 이뤄져요. 처음 맞는 경로가 답해요.
- `:id`는 주소의 한 칸과 맞고 `req.params.id`에 들어가요. `*`로 끝나는 주소는 뒤의 전부와 맞고 `req.params.rest`에 들어가요.
- `req`에는 `method`, `path`, `params`, `query`, `headers`, `body`가 있어요. JSON 본문은 맵이나 목록으로 들어와요.
- 맵이나 목록은 JSON으로 보내요. 문자열은 일반 텍스트로 보내고, `<!doctype html`이나 `<html`로 시작하면 HTML로 보내요. `null`은 상태 204의 빈 응답이에요.
- `reply(상태, 본문, 헤더)`로 상태 코드와 헤더를 정해요.

경로에서 오류가 나면 방문자에게는 상태 500과 `internal error`만 보여요. 자세한 내용은 터미널에 나와요.

이 서비스는 내 컴퓨터에서 오는 연결만 받아요. 다른 컴퓨터도 받으려면 `serve 8080, "0.0.0.0"`으로 쓰고, 인터넷에 공개할 때는 앞에 HTTPS 웹 서버를 두세요. 요청은 한 번에 하나씩 처리하니 경로 하나가 오래 걸리지 않게 하세요.

<a id="ch18"></a>

## 18 · 다른 서비스 부르기

~~~caiman
let res = http.get("https://api.github.com/repos/choterry77777-ux/caiman", {timeout: 10})
when res.status == 200
    let repo = json.parse(res.body)
    print(repo.full_name, repo.default_branch)
else
    warn("HTTP {res.status}")
end

http.post("http://127.0.0.1:8080/notes", {note: "카이만에서 보냄"})
~~~

`http.get`은 `status`, `headers`, `body`가 든 맵을 돌려줘요. 404 같은 상태도 정상적인 응답이에요. 응답을 아예 받지 못했을 때만 오류가 나요. 헤더 이름은 소문자예요. `http`는 macOS와 대부분의 Linux에 들어 있는 `curl`을 사용해요.

<a id="ch19"></a>

## 19 · 테스트와 정리

테스트는 코드 옆이나 `something_test.cai` 같은 파일에 써요.

~~~caiman
fun slug(title) => title.trim().lower().split().join("-")

test "공백은 줄표로"
    check slug("Hello Big World") == "hello-big-world"
    check slug("  A  B ") == "a-b"
end

test "빈 글"
    check slug("") == ""
end
~~~

~~~text
  ok    공백은 줄표로
  ok    빈 글
통과 2개, 실패 0개
~~~

`caiman test`는 폴더의 테스트 파일을 모두 실행하고, `caiman test file.cai`는 하나만 실행해요. `check`가 실패하면 양쪽 값을 보여 줘요.

~~~caiman
test "가격"
    let price = 3 * 4
    check price == 13
end
~~~

~~~text
  FAIL  가격
main_test.cai:3:17 - 실행 오류
check 실패
  왼쪽:   12
  오른쪽: 13
  3 |     check price == 13
    |                 ^
통과 0개, 실패 1개
~~~

평소에 실행할 때는 `test` 블록을 건너뛰어요.

작업할 때 도움이 되는 명령이 두 개 더 있어요.

~~~sh
caiman check main.cai
caiman fmt --write main.cai
~~~

`check`는 실행하지 않고 틀린 곳을 찾아요. `fmt`는 들여쓰기를 맞추고 줄 끝의 공백을 지워요. 다른 것은 바꾸지 않아요.

<a id="ch20"></a>

## 20 · 알아 두면 좋은 것

~~~caiman
random.seed(7)
print(random.int(1, 6), random.pick(["a", "b"]), random.shuffle([1, 2, 3]))
print(time.text(), time.date().weekday)
~~~

- `random.seed`를 쓰면 무작위 값이 매번 똑같이 나와요. 테스트할 때 편해요.
- 숫자는 약 16자리까지 정확해요. 정수는 9007199254740991까지 정확해요.
- `sort`는 값이 같은 항목의 순서를 지켜요.
- 카이만은 한 번에 한 가지 일만 해요. 스레드와 `async`는 없어요.
- 패키지 관리자는 아직 없어요. 코드는 `.cai` 파일로 나누고, 다른 도구는 `system.run`으로 부르세요.
- 브라우저 실행기에서는 파일, 다른 프로그램, 네트워크를 쓸 수 없어요. `serve`는 예시 요청 하나에 답해요.
- 프로그램은 내 권한으로 실행돼요. 믿을 수 있는 코드만 실행하세요.

<a id="ref"></a>

## 함수 목록

`= 값`이 붙은 매개변수는 생략할 수 있어요. `->` 뒤는 돌려주는 값이에요.

### 함수

| 쓰는 법 | 하는 일 |
|---|---|
| `print(value, ...)` | 값 사이에 한 칸을 띄워 보여 주고 줄을 바꿔요. `print()`는 빈 줄이에요. |
| `ask(prompt = "") -> text` | 안내 문구를 보여 주고 한 줄을 읽어요. 입력이 더 없으면 오류예요. |
| `number(value) -> number` | 문자열을 숫자로 바꿔요. 숫자가 아니면 오류예요. |
| `text(value) -> text` | 어떤 값이든 문자열로 바꿔요. |
| `typeof(value) -> text` | "number", "text", "bool", "null", "list", "map", "range", "fun" 또는 kind의 이름이에요. |
| `count(value) -> number` | 글자, 항목, 키의 개수예요. |
| `write(value)` | 줄을 바꾸지 않고 출력해요. |
| `warn(value)` | 오류 출력에 한 줄을 써요. |
| `exit(code = 0)` | 프로그램을 바로 끝내요. |
| `list(value) -> list` | 범위, 문자열, 맵의 키로 목록을 만들거나 목록을 복사해요. |
| `min(a, b, ...) -> value` | 가장 작은 값이에요. 목록 하나를 넣어도 돼요. |
| `max(a, b, ...) -> value` | 가장 큰 값이에요. 목록 하나를 넣어도 돼요. |
| `args -> list` | 명령줄에서 파일 이름 뒤에 쓴 말들이에요. |
| `env(name) -> text` | 환경 변수예요. 없으면 null이에요. |
| `readall() -> text` | 표준 입력의 내용 전체예요. |
| `reply(status, body = null, headers = {}) -> reply` | `serve` 경로에서 상태 코드나 헤더를 정해 답해요. |

### 숫자 메서드

| 쓰는 법 | 하는 일 |
|---|---|
| `round(places = 0) -> number` | 반올림해요. 0.5는 0에서 먼 쪽으로 가요. |
| `floor() -> number` | 내림이에요. |
| `ceil() -> number` | 올림이에요. |
| `abs() -> number` | 절댓값이에요. |
| `sqrt() -> number` | 제곱근이에요. |
| `whole() -> bool` | 정수인지 알려 줘요. |
| `clamp(low, high) -> number` | 값을 두 한계 사이로 맞춰요. |
| `fixed(places) -> text` | 소수 자릿수를 맞춘 문자열이에요. |
| `commas(places = as needed) -> text` | 천 단위마다 쉼표를 넣은 문자열이에요. |
| `char() -> text` | 그 번호의 글자예요. |

### 문자열 메서드

| 쓰는 법 | 하는 일 |
|---|---|
| `upper() -> text` | 대문자로 바꿔요. |
| `lower() -> text` | 소문자로 바꿔요. |
| `trim() -> text` | 양 끝의 공백을 없애요. |
| `split(separator = spaces) -> list` | 잘라서 문자열의 목록으로 만들어요. |
| `lines() -> list` | 줄의 목록이에요. |
| `chars() -> list` | 글자의 목록이에요. |
| `has(text) -> bool` | 그 문자열이 들어 있나요? |
| `starts(text) -> bool` | 그 문자열로 시작하나요? |
| `ends(text) -> bool` | 그 문자열로 끝나나요? |
| `index(text) -> number` | 그 문자열이 처음 나오는 위치예요. 없으면 null이에요. |
| `count(text) -> number` | 몇 번 나오는지 세요. |
| `replace(old, new) -> text` | `old`를 모두 `new`로 바꿔요. |
| `repeat(times) -> text` | 문자열을 여러 번 이어 붙여요. |
| `reverse() -> text` | 거꾸로 뒤집어요. |
| `padleft(width, fill = " ") -> text` | 폭에 맞게 왼쪽을 채워요. |
| `padright(width, fill = " ") -> text` | 폭에 맞게 오른쪽을 채워요. |
| `code() -> number` | 첫 글자의 번호예요. |

### 목록과 범위 메서드

| 쓰는 법 | 하는 일 |
|---|---|
| `add(value, ...)` | 끝에 더해요. |
| `insert(index, value)` | 그 위치 앞에 넣어요. |
| `remove(index) -> value` | 그 위치의 항목을 빼서 돌려줘요. |
| `pop() -> value` | 마지막 항목을 빼서 돌려줘요. |
| `shift() -> value` | 첫 항목을 빼서 돌려줘요. |
| `drop(value) -> bool` | 같은 값을 하나 지워요. 있었는지 알려 줘요. |
| `clear()` | 모두 지워요. |
| `first() -> value` | 첫 항목이에요. 비었으면 null이에요. |
| `last() -> value` | 마지막 항목이에요. 비었으면 null이에요. |
| `has(value) -> bool` | 목록에 있나요? `value in list`와 같아요. |
| `index(value) -> number` | 값이 처음 나오는 위치예요. 없으면 null이에요. |
| `copy() -> list` | 항목이 같은 별개의 목록이에요. |
| `reverse() -> list` | 순서를 뒤집은 새 목록이에요. |
| `map(fun) -> list` | 항목마다 함수를 적용한 결과예요. |
| `keep(test) -> list` | 조건이 참인 항목만 남겨요. |
| `find(test) -> value` | 조건에 맞는 첫 항목이에요. 없으면 null이에요. |
| `any(test) -> bool` | 하나라도 맞나요? |
| `all(test) -> bool` | 모두 맞나요? |
| `count(value or test) -> number` | 같거나 조건에 맞는 항목의 개수예요. |
| `fold(start, fun) -> value` | 항목을 하나로 합쳐요: `fun(result, item)`. |
| `sum() -> number` | 숫자를 모두 더해요. |
| `sort(key = the item) -> list` | 정렬한 새 목록이에요. key 함수는 비교할 값을 돌려줘요. |
| `min() -> value` | 가장 작은 항목이에요. |
| `max() -> value` | 가장 큰 항목이에요. |
| `join(separator = "") -> text` | 항목을 이어 문자열 하나로 만들어요. |
| `unique() -> list` | 같은 값은 하나만 남겨요. |
| `group(key) -> map` | 키마다 해당하는 항목의 목록을 담은 맵이에요. |
| `zip(other) -> list` | 같은 위치의 항목끼리 짝지어요. |
| `flat() -> list` | 안쪽 목록을 한 겹 풀어요. |

### 맵 메서드

| 쓰는 법 | 하는 일 |
|---|---|
| `keys() -> list` | 추가한 순서대로 키의 목록이에요. |
| `values() -> list` | 값의 목록이에요. |
| `pairs() -> list` | `[key, value]`의 목록이에요. |
| `has(key) -> bool` | 그 키가 있나요? `key in map`과 같아요. |
| `get(key, default = null) -> value` | 값이에요. 키가 없으면 default예요. |
| `remove(key) -> value` | 키를 지우고 그 값을 돌려줘요. |
| `clear()` | 모두 지워요. |
| `copy() -> map` | 내용이 같은 별개의 맵이에요. |

### `math` 모듈

| 쓰는 법 | 하는 일 |
|---|---|
| `math.sin(x)`, `math.cos(x)`, `math.tan(x)` | 각도는 라디안이에요. |
| `math.asin(x)`, `math.acos(x)`, `math.atan(x)`, `math.atan2(y, x)` | 역함수예요. |
| `math.exp(x)`, `math.log(x)`, `math.log2(x)`, `math.log10(x)` | e의 거듭제곱과 로그예요. |
| `math.hypot(x, y)` | 직각삼각형의 빗변 길이예요. |
| `math.pi`, `math.e` | 상수예요. |

### `random` 모듈

| 쓰는 법 | 하는 일 |
|---|---|
| `random.number() -> number` | 0 이상 1 미만의 수예요. |
| `random.int(low, high) -> number` | 양 끝을 포함한 정수예요. |
| `random.pick(list) -> value` | 항목 하나를 골라요. |
| `random.shuffle(list) -> list` | 섞은 새 목록이에요. |
| `random.seed(number)` | 매번 같은 순서가 나오게 해요. |

### `time` 모듈

| 쓰는 법 | 하는 일 |
|---|---|
| `time.now() -> number` | 1970년부터 지난 초예요. |
| `time.clock() -> number` | 걸린 시간을 잴 때 쓰는 초예요. |
| `time.text(seconds = now) -> text` | `2026-01-31 09:30:00` 같은 현지 날짜와 시각이에요. |
| `time.date(seconds = now) -> map` | `year`, `month`, `day`, `hour`, `minute`, `second`, `weekday` (1이 월요일). |
| `time.sleep(seconds)` | 기다려요. |

### `json` 모듈

| 쓰는 법 | 하는 일 |
|---|---|
| `json.parse(text) -> value` | JSON을 읽어요. |
| `json.text(value, pretty = false) -> text` | JSON을 만들어요. `true`면 줄을 나눠 써요. |

### `bit` 모듈

| 쓰는 법 | 하는 일 |
|---|---|
| `bit.and(a, b)`, `bit.or(a, b)`, `bit.xor(a, b)`, `bit.not(a)` | 32비트 정수로 계산해요. |
| `bit.left(a, places)`, `bit.right(a, places)` | 비트를 옮겨요. |

### `file` 모듈

| 쓰는 법 | 하는 일 |
|---|---|
| `file.read(path) -> text` | UTF-8 파일 전체예요. |
| `file.write(path, text)`, `file.append(path, text)` | 파일을 새로 쓰거나 끝에 더해요. |
| `file.exists(path)`, `file.isfolder(path) -> bool` | 있나요? 폴더인가요? |
| `file.size(path) -> number` | 바이트 크기예요. |
| `file.list(path) -> list` | 폴더 안의 이름을 정렬한 목록이에요. |
| `file.folder(path)` | 폴더와 그 위 폴더를 만들어요. |
| `file.remove(path)` | 파일이나 빈 폴더를 지워요. |

### `http` 모듈

| 쓰는 법 | 하는 일 |
|---|---|
| `http.get(url, options = {}) -> map` | `{status, headers, body}`를 돌려줘요. 옵션은 `headers`와 초 단위 `timeout`이에요. |
| `http.post(url, body, options = {}) -> map` | 문자열을 보내요. 맵과 목록은 JSON으로 보내요. |
| `http.request(method, url, options = {}) -> map` | 다른 메서드에 써요. 본문은 `body` 옵션에 넣어요. |

### `system` 모듈

| 쓰는 법 | 하는 일 |
|---|---|
| `system.run(command, input = "") -> map` | 문자열의 목록으로 적은 프로그램을 실행해요. `{code, out, err}`를 돌려줘요. |

<a id="two"></a>

## 카이만 2에서 옮기기

카이만 3은 C로 만든 전용 실행기를 쓰는 새 언어예요. 카이만 2 프로그램은 그대로 실행되지 않아요. 카이만 2.2는 [GitHub](https://github.com/choterry77777-ux/caiman/releases/tag/v2.2.0)에서 계속 받을 수 있어요.

| 카이만 2 | 카이만 3 |
|---|---|
| `// 메모`, `# 메모` | `-- 메모` |
| `x = 1`로 이름 만들기 | `let x = 1` |
| `input("이름? ")` | `ask("이름? ")` |
| `:`와 들여쓰기 블록 | `end`로 닫는 블록, 한 줄이면 `=>` |
| `add(a, b) = a + b` | `fun add(a, b) => a + b` |
| `return x` | `give x` |
| `when a:` … `else:` | `when a` … `else` … `end` |
| `pick n:`과 `>= 90: "A"` | `pick n`과 `>= 90 => "A"`, `end` |
| `each xs as x where c: value` | `each xs as x where c => value` |
| `repeat until done:` | `until done` |
| `break`, `continue` | `stop`, `skip` |
| `class Dog:`, `init(x):`, `this.x` | `kind Dog(x)`, `my.x` |
| `throw ValueError("x")` | `fail "x"` |
| `try:` … `catch (E as e):` | `try` … `rescue e` … `end` |
| `assert c` | `check c` |
| `f"{x}"`, `"a" + string(x)` | `"{x}"` |
| `floorDiv(a, b)`, `a ** b` | `a div b`, `a ^ b` |
| `GET "/x":` … `listen(8080)` | `serve 8080` 안의 `GET "/x"` … `end` |
| `import "tools.cai"` | `use "tools.cai" as tools` |

카이만 2에서 파이썬이 제공하던 기능은 없어졌어요. 파이썬 패키지와 표준 라이브러리, `async`와 제너레이터, 데코레이터, 튜플과 집합, 디버거, SQLite예요.
