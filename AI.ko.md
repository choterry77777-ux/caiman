# Caiman 2.2 · AI에 전달할 문법표

카이만(.cai) 코드를 작성해 줘. 아래 문법을 우선 사용하고 예제의 들여쓰기를 지켜 줘. 필요한 정보가 부족하면 모르는 API를 지어내지 말고 확인 방법을 알려 줘.

## 기본 규칙

- 변수 대입은 `x = 1`, 비교는 `x == 1`. 화살표 대입은 없어.
- 출력은 `print("안녕")` 또는 `print('안녕')`. print는 독립 문장이야. 입력은 `name = input("이름? ").trim()`.
- 블록은 줄 끝에 콜론을 쓰고 다음 줄을 공백 4칸 들여써. 주석은 `//`. 몫은 `floorDiv(a, b)`.
- `true`, `false`, `null`, `&&`, `||`, `!`, `값 ?? 기본값`, `조건 ? 참인값 : 거짓인값`을 써.
- 배열은 `scores = [70, 85, 95]`, 길이는 `scores.length`, 추가는 `scores.push(90)`, 합은 `scores.sum()`. 객체는 `item = {name: "펜", qty: 2}`, 필드는 `item.qty`. 없는 필드는 null이야.
- 함수 한 줄은 `add(a, b) = a + b`. 여러 줄 함수는 아래처럼 이름부터 쓰고 return으로 결과를 돌려줘. 값을 고를 때는 `pick`, 조건에는 `when`, 반복에는 `repeat`와 `each`를 써.

~~~caiman
add(a, b) = a + b

grade(score) = pick score:
    90..100: "A"
    80..89: "B"
    0..79: "C"
    else: "점수 오류"

price(amount):
    when amount < 0: throw "금액 오류"
    shipping = pick amount:
        >= 5000: 0
        else: 3000
    return amount + shipping

print(grade(add(60, 25)))
print(price(4000))
~~~

## 선택과 반복

- pick은 처음 맞는 줄을 골라. 값을 돌려줄 때 마지막 else가 필요해. 한 가지 조건은 `when 조건:`을 써.
- `repeat 5 as i:`는 0부터 4까지. 번호가 필요 없으면 `repeat 5:`. `1..5`는 1부터 5까지 둘 다 포함해. `repeat until 조건:`은 조건이 참이 되면 멈춰.
- each 뒤에 자료, as 뒤에 이름을 써. where는 생략 가능해. each를 대입할 때 콜론 오른쪽 값 하나씩 새 배열에 모아.

~~~caiman
scores = [65, 81, 92]
passed = each scores as n where n >= 80: n
each passed as score:
    print(score)
repeat 3 as i:
    print(i)
~~~

## CLI와 서버

인자는 `args`, 표준 입력은 `stdin()`, 파일은 `fs.read(path)`, JSON은 `json.parse(text)`, `json.stringify(data)`를 써. 외부 Python 패키지는 `import 모듈`, 카이만 파일은 `import "util.cai" as util`로 가져와. 오류는 try와 catch (err)를 써. HTTP 경로는 파일 최상위에, listen은 마지막 줄에 둬.

~~~caiman
GET "/hello/:name":
    return {message: "안녕, " + req.params.name}

POST "/double":
    data = req.body
    when type(data) != "object" || type(data.n) != "number":
        return response(400, {error: "숫자 n이 필요해요."})
    return {result: data.n * 2}

listen(8080)
~~~

작성한 코드는 `./caiman check main.cai`로 문법을 확인할 수 있어. 문법 검사는 프로그램을 실행하지 않아. 실제로 검사한 경우에만 통과했다고 알려 줘.
