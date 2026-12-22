# Руководство по Caiman 3

Caiman - небольшой язык для скриптов, консольных утилит и веб-сервисов. Если вы хоть немного писали код на любом языке, на это руководство уйдёт полдня. Если нет, начните с главы 1 и набирайте каждый пример сами.

Все примеры выполнены в Caiman 3.0.0. В рамке под примером показан настоящий вывод.

[English](GUIDE.en.md) · [한국어](GUIDE.ko.md) · [日本語](GUIDE.ja.md) · [简体中文](GUIDE.zh.md)

<a id="contents"></a>

## Содержание

- [Caiman с первого взгляда](#quick)
- [01 · Первая программа](#ch01)
- [02 · Значения и имена](#ch02)
- [03 · Текст](#ch03)
- [04 · Числа и ввод](#ch04)
- [05 · Условия](#ch05)
- [06 · Выбор с помощью pick](#ch06)
- [07 · Повторение](#ch07)
- [08 · Списки](#ch08)
- [09 · Создание списков](#ch09)
- [10 · Словари](#ch10)
- [11 · Функции](#ch11)
- [12 · Свои виды объектов](#ch12)
- [13 · Обработка ошибок](#ch13)
- [14 · Файлы и JSON](#ch14)
- [15 · Программа из нескольких файлов](#ch15)
- [16 · Консольные программы](#ch16)
- [17 · Веб-сервисы](#ch17)
- [18 · Обращение к другим сервисам](#ch18)
- [19 · Тесты и порядок в коде](#ch19)
- [20 · Полезно знать](#ch20)
- [Список функций](#ref)
- [Переход с Caiman 2](#two)

<a id="quick"></a>

## Caiman с первого взгляда

~~~caiman
-- Товары в корзине
let cart = [
    {name: "ручка", price: 3, qty: 4},
    {name: "книга", price: 20, qty: 1},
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
print("Итого: {total + shipping}")
~~~

~~~text
ручка: 12
книга: 20
Итого: 34
~~~

`let` создаёт имя. Блок начинается с новой строки и закрывается словом `end`. Если тело помещается в одну строку, оно пишется после `=>`. Внутри двойных кавычек `{...}` подставляет значение.

| Что нужно | Как написать |
|---|---|
| Комментарий | `-- заметка` |
| Вывод | `print("привет", 1 + 2)` |
| Создать и изменить | `let x = 1`, `x = 2` |
| Неизменное значение | `const LIMIT = 10` |
| Значение внутри текста | `"Итого: {x}"` |
| Истина, ложь, нет значения | `true`, `false`, `null` |
| И, или, не | `a && b`, `a \|\| b`, `!a` |
| Целая часть, остаток, степень | `7 div 2`, `7 % 2`, `2 ^ 10` |
| Замена для `null` | `name ?? "гость"` |
| Одно из двух | `ok ? "да" : "нет"` |
| Выполнить по условию | `when x > 0` … `else` … `end` |
| Выбрать из многих | `pick x` … `end` |
| Пройти по списку | `each items as item` … `end` |
| Повторить несколько раз | `repeat 5 as i` … `end` |
| Диапазон | `1..5`, `0..<5`, `0..10 by 2` |
| Функция | `fun add(a, b) => a + b` |
| Функция без имени | `x => x * 2` |
| Вернуть результат | `give value` |
| Свой вид объектов | `kind Dog(name)` … `end` |
| Сообщить об ошибке и обработать её | `fail "причина"`, `try` … `rescue err` … `end` |
| Подключить другой файл | `use "tools.cai" as tools` |
| Веб-сервис | `serve 8080` … `end` |

<a id="ch01"></a>

## 01 · Первая программа

Быстрее всего начать в [песочнице](https://caiman.cholab.kr/ru/play/). Она выполняет Caiman прямо в браузере, устанавливать ничего не нужно.

Установка на Mac:

~~~sh
curl -fLO https://caiman.cholab.kr/files/caiman-3.0.0-macos.zip
unzip caiman-3.0.0-macos.zip
cd caiman-3.0.0
./caiman examples/hello.cai
~~~

Для Linux скачайте `caiman-3.0.0-linux-x64.tar.gz` или `caiman-3.0.0-linux-arm64.tar.gz` и распакуйте командой `tar xzf`. В Windows используйте Linux внутри WSL. Caiman - это один исполняемый файл, больше ничего не требуется. Скопируйте его в папку из `PATH`, например в `/usr/local/bin`, чтобы запускать командой `caiman` откуда угодно.

Сохраните этот текст как `hello.cai` и выполните `caiman hello.cai`:

~~~caiman
print("Привет, Caiman!")
~~~

~~~text
Привет, Caiman!
~~~

Чтобы пробовать по одной строке, запустите `caiman` без файла. Он сразу показывает значение каждой строки. Для выхода нажмите Ctrl+D.

В VS Code установите расширение через **Расширения → … → Установить из VSIX**. Откройте файл `.cai` и нажмите ⌘⌥R (в Linux - Ctrl+Alt+R), чтобы запустить его. Ошибки подчёркиваются прямо во время ввода.

Сообщения выводятся на языке системы: русском, английском, корейском, японском или китайском. Чтобы выбрать язык самому, добавьте `--lang ru` или задайте переменную окружения `CAIMAN_LANG=ru`.

<a id="ch02"></a>

## 02 · Значения и имена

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

`let` создаёт имя, а `=` меняет значение. Для того, что меняться не должно, используйте `const`. `print` печатает значения через пробел. `+=`, `-=`, `*=`, `/=` и `%=` изменяют значение на месте.

Имена создаёт только `let`, поэтому об опечатке вы узнаете ещё до запуска программы:

~~~caiman
let count_of_apples = 3
count_of_aples = 5
~~~

~~~text
main.cai:2:1 - синтаксическая ошибка
Имя `count_of_aples` не определено. Возможно, вы имели в виду `count_of_apples`?
  2 | count_of_aples = 5
    | ^
~~~

Основные значения - числа, тексты, `true`, `false` и `null`. `null` означает, что значения нет. `typeof(x)` сообщает, что такое `x`.

Имя живёт в том блоке, где создано, и исчезает после `end`. Имена можно писать и кириллицей: `let цена = 3`.

Одним `let` можно разобрать список или словарь. Запись `[first, ...others]` собирает остальные элементы в список. А если поставить списки с обеих сторон `=`, значения поменяются местами:

~~~caiman
let [first, second] = ["золото", "серебро"]
let {city, zip} = {city: "Seoul", zip: "04524", country: "KR"}
print(first, second, city, zip)

[first, second] = [second, first]
print(first, second)

let [head, ...others] = [1, 2, 3]
print(head, others)
~~~

~~~text
золото серебро Seoul 04524
серебро золото
1 [2, 3]
~~~

Комментарий начинается с `--` и идёт до конца строки. Строка продолжает предыдущую, если начинается с `.`, `&&`, `||`, `??`, `?` или `:`.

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

## 03 · Текст

~~~caiman
let item = "чай"
let price = 4.5
print("{item}: {price * 2}")
print('C:\new\{folder}')
print("строка один\nстрока два")

let letter = """
    Любителю напитка {item}:
      здесь остаются два пробела.
    """
print(letter)
~~~

~~~text
чай: 9
C:\new\{folder}
строка один
строка два
Любителю напитка чай:
  здесь остаются два пробела.
~~~

- Двойные кавычки: `{...}` подставляет значение, `\n` переносит строку, а сами символы пишутся как `\"`, `\\`, `\{`.
- Одинарные кавычки: всё остаётся так, как набрано.
- Три двойные кавычки: текст в несколько строк. Из каждой строки убирается отступ закрывающих кавычек.

`+` соединяет два текста, но не текст с числом. Вместо этого пишите `"{n} шт."`.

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

Первый символ стоит на позиции 0, а `-1` - последний. Диапазон вроде `4..8` вырезает часть, включая оба конца. Методы не меняют исходный текст, а возвращают новый. Все методы есть в [списке функций](#ref).

<a id="ch04"></a>

## 04 · Числа и ввод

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

`/` всегда делит точно. `div` даёт целую часть с округлением вниз, `%` - остаток. `^` - степень. Тип чисел один, точность около 16 цифр, поэтому в `0.1 + 0.2` видна крошечная погрешность. Для вычислений округляйте через `.round(2)`, а для вывода - через `.fixed(2)`.

`ask` читает строку ввода и возвращает текст. Чтобы считать, превратите его в число с помощью `number`:

~~~caiman
let celsius = number(ask("°C? "))
print("{celsius} °C = {(celsius * 9 / 5 + 32).fixed(1)} °F")
~~~

~~~text
°C? 12.5
12.5 °C = 54.5 °F
~~~

~~~caiman
let name = ask("Как вас зовут? ")
print("Приятно познакомиться, {name}!")
~~~

~~~text
Как вас зовут? Мина
Приятно познакомиться, Мина!
~~~

**Попробуйте.** Спросите цену и количество и выведите сумму с запятыми между тысячами.

<a id="ch05"></a>

## 05 · Условия

~~~caiman
let hour = 15

when hour < 12
    print("Доброе утро")
else when hour < 18
    print("Добрый день")
else
    print("Добрый вечер")
end

when hour == 15 => print("Пора пить чай")
~~~

~~~text
Добрый день
Пора пить чай
~~~

Выполняется первый `when` с истинным условием, остальные пропускаются. `else` можно не писать.

~~~caiman
let age = 20
let member = false
print(age >= 18 && !member)
print(age < 13 || age > 64)
print(3 in [1, 2, 3], "z" !in "abc")
print(age >= 18 ? "взрослый" : "ребёнок")

let nickname = null
print(nickname ?? "гость")
~~~

~~~text
true
false
true true
взрослый
гость
~~~

Для сравнения служат `==`, `!=`, `<`, `<=`, `>` и `>=`. `in` проверяет, есть ли значение в списке, словаре, диапазоне или тексте, `!in` - наоборот. `a ?? b` даёт `b`, только когда `a` равно `null`.

Условие должно быть `true` или `false`. Caiman не гадает, считать ли пустой список или ноль ложью:

~~~caiman
let items = []
when items => print("не пусто")
~~~

~~~text
main.cai:2:6 - ошибка выполнения
Условие должно быть true или false, а это список. Сравните значение, например `x != null` или `count(x) > 0`.
  2 | when items => print("не пусто")
    |      ^
~~~

Здесь нужно написать `count(items) > 0`.

<a id="ch06"></a>

## 06 · Выбор с помощью pick

`pick` по очереди сравнивает значение с вариантами и берёт первый подходящий.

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
    "sat", "sun" => print("выходной")
    else
        print("рабочий день")
        print("увидимся в девять")
    end
end
~~~

~~~text
S A B C
выходной
~~~

Вариантом может быть значение, несколько значений через запятую, сравнение вроде `>= 90`, диапазон, `in список` или `is вид`. `pick` может вернуть значение, как в `grade`, или просто выполнить код. Если `pick` возвращает значение, в нём обязателен `else`: тогда результат есть всегда.

Без сравниваемого значения можно перечислить обычные условия:

~~~caiman
let temperature = 31
let windy = true
let advice = pick
    temperature > 30 && windy => "запустить змея"
    temperature > 30 => "поплавать"
    else => "почитать"
end
print(advice)
~~~

~~~text
запустить змея
~~~

<a id="ch07"></a>

## 07 · Повторение

~~~caiman
each ["красный", "зелёный"] as color, i
    print(i, color)
end

each 1..5 as n => write("{n} ")
print("")
each 10..0 by -5 as n => print(n)

repeat 3 => write("*")
print("")
~~~

~~~text
0 красный
1 зелёный
1 2 3 4 5 
10
5
0
***
~~~

`each` проходит по спискам, словарям, диапазонам и текстам. Второе имя после `as` - позиция, счёт идёт с 0. `1..5` включает 5, а `1..<5` останавливается перед ним. Шаг задаёт `by`; для счёта назад возьмите отрицательный шаг.

`repeat 5` выполняет тело пять раз. `repeat 5 as i` ещё и считает от 0 до 4.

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

`while` повторяет, пока условие истинно, а `until` - пока оно не станет истинным. `stop` выходит из цикла, `skip` переходит к следующему повтору.

**Попробуйте.** Выведите числа от 1 до 30, но вместо кратных 3 печатайте `fizz`.

<a id="ch08"></a>

## 08 · Списки

~~~caiman
let trees = ["дуб", "сосна"]
trees.add("берёза")
print(count(trees), trees[0], trees[-1])
trees[1] = "клён"
trees.insert(0, "вяз")
print(trees)
print(trees.remove(0), trees.pop())
print(trees)

let n = [10, 20, 30, 40, 50]
print(n[1..3], n[..<2], n[3..], n[-2..])
print([0, ...n, 60], 20 in n, n.index(30))
~~~

~~~text
3 дуб берёза
["вяз", "дуб", "клён", "берёза"]
вяз берёза
["дуб", "клён"]
[20, 30, 40] [10, 20] [40, 50] [40, 50]
[0, 10, 20, 30, 40, 50, 60] true 2
~~~

`add`, `insert`, `remove`, `pop`, `shift`, `drop` и `clear` меняют сам список. Остальные методы его не трогают и возвращают новый. Обращение к позиции за пределами списка - ошибка, если не указать замену: `trees[9] ?? "нет"`. Диапазон, который выходит за край, просто даёт меньше элементов.

`...` вставляет элементы одного списка в другой.

Имя не хранит список, а указывает на него. Поэтому два имени могут указывать на один список:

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

## 09 · Создание списков

`each` с `=>` в одной строке даёт список результатов. `where` оставляет только нужные элементы.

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

`p => p.score` - маленькая функция без имени. Такие функции принимают многие методы:

- `map` преобразует элементы, `keep` отбирает.
- `sort` сортирует по значению, которое вернула функция. Для обратного порядка используйте `-x`.
- `group` собирает элементы в словарь по ключу.
- `find`, `any`, `all` и `count` ищут и считают элементы.
- `fold` сводит все элементы к одному значению.

Функция с двумя параметрами получает и позицию: `items.map((item, i) => ...)`.

<a id="ch10"></a>

## 10 · Словари

Словарь хранит значения по ключам.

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

Если ключ - обычное имя, пишите `map.key`; для остальных ключей и для ключа в переменной - `map["ключ"]`. Отсутствующий ключ даёт `null`. Словарь помнит порядок добавления ключей. Если переменная называется так же, как ключ, вместо `{name: name}` можно написать `{name}`.

Подсчёт слов занимает несколько строк:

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

Если в списке лежат словари, `each` может сразу взять нужные ключи как имена:

~~~caiman
let cart = [{name: "ручка", price: 3, qty: 4}, {name: "чашка", price: 7, qty: 1}]
each cart as {name, price, qty} => print(name, price * qty)
~~~

~~~text
ручка 12
чашка 7
~~~

`?.` останавливается на `null` и не вызывает ошибку:

~~~caiman
let user = {name: "Ada", address: null}
print(user.address?.city)
print(user.address?.city ?? "неизвестно")
~~~

~~~text
null
неизвестно
~~~

<a id="ch11"></a>

## 11 · Функции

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
report("нечётные", 1, 3, 5)
~~~

~~~text
16 20
42
нечётные: 1, 3, 5
~~~

Короткая функция пишется через `=>`. Длинная закрывается словом `end` и возвращает результат через `give`. Без `give` результат равен `null`. У параметра может быть значение по умолчанию, а `...values` собирает остальные значения в список.

Функции на верхнем уровне файла могут вызывать друг друга в любом порядке. Функцию внутри другой функции нужно определить до использования.

Функции - тоже значения: их можно хранить, передавать и возвращать. Функция помнит имена, которые её окружают:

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

## 12 · Свои виды объектов

`kind` описывает объекты с данными и методами.

~~~caiman
kind Account(owner, balance = 0)
    let history = []

    fun deposit(amount)
        check amount > 0, "сумма должна быть больше нуля"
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

Параметры становятся полями, `let` добавляет новые. Внутри метода `my` - это сам объект. Если определить `text()`, `print` будет показывать объект с его помощью. `check` останавливает работу с ошибкой, если условие ложно.

С помощью `from` вид строится на основе другого. `base` вызывает прежнюю версию метода:

~~~caiman
kind Animal(name)
    let sound = "..."
    fun speak() => "{my.name}: {my.sound}"
end

kind Cat(name, color) from Animal(name)
    let sound = "мяу"
    fun speak() => base.speak() + "!"
end

let pets = [Animal("Рыбка"), Cat("Мурка", "grey")]
each pets as pet => print(pet.speak())
print(pets[1] is Animal, typeof(pets[1]))
~~~

~~~text
Рыбка: ...
Мурка: мяу!
true Cat
~~~

`x is Animal` истинно для `Animal` и для всех видов, которые от него происходят.

<a id="ch13"></a>

## 13 · Обработка ошибок

`fail` прерывает работу и сообщает об ошибке. `try` и `rescue` её обрабатывают.

~~~caiman
fun half(value)
    let n = number(value)
    when n % 2 != 0 => fail "нечётное число: {n}"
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
[fail] нечётное число: 7
[value] Нельзя превратить "abc" в число.
0
~~~

У ошибки есть `message`, `kind`, `line`, `file` и `value`. `try x else y` - краткая форма: если `x` не удалось, получится `y`. Можно передать и словарь, например `fail {code: 7}`, а потом прочитать его из `err.value`.

`always` выполняется в любом случае, даже после `give`:

~~~caiman
fun work()
    try
        print("работаю")
        give "готово"
    always
        print("убираю")
    end
end
print(work())
~~~

~~~text
работаю
убираю
готово
~~~

Необработанная ошибка завершает программу. В сообщении видно место ошибки и вызовы, которые к нему привели:

~~~caiman
fun price_of(item) => item.price * 2

let items = [{price: 3}, {prise: 4}]
each items as item => print(price_of(item))
~~~

~~~text
6
main.cai:1:34 - ошибка выполнения
Для `*` нужны два числа. Получено: null и число.
  1 | fun price_of(item) => item.price * 2
    |                                  ^
  в price_of, вызвано из main.cai, строка 4
~~~

Во втором элементе опечатка в ключе, поэтому `item.price` равно `null`.

<a id="ch14"></a>

## 14 · Файлы и JSON

~~~caiman
file.folder("notes")
file.write("notes/today.txt", "купить молоко\n")
file.append("notes/today.txt", "позвонить домой\n")

each file.read("notes/today.txt").lines() as line, i
    print(i + 1, line)
end
print(file.list("notes"), file.exists("notes/none.txt"))
~~~

~~~text
1 купить молоко
2 позвонить домой
["today.txt"] false
~~~

Пути отсчитываются от папки, в которой запущена программа. Файлы читаются и пишутся в UTF-8. Если файла нет или его нельзя открыть, `file.read` завершится ошибкой, поэтому в таких местах используйте `try`.

`json.text` превращает словари, списки, тексты, числа, `true`, `false` и `null` в JSON, а `json.parse` читает его обратно:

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

## 15 · Программа из нескольких файлов

Общие функции вынесите в отдельный файл `shapes.cai`:

~~~caiman
const UNIT = "cm"
fun area(w, h) => _round(w * h)
fun _round(n) => n.round(1)
~~~

Подключите его через `use`:

~~~caiman
use "shapes.cai" as shapes

print(shapes.area(3, 4.05), shapes.UNIT)
~~~

~~~text
12.1 cm
~~~

Путь отсчитывается от файла, в котором написано `use`. Каждый файл выполняется один раз, даже если его подключают несколько файлов. Имена, начинающиеся с `_`, снаружи не видны.

<a id="ch16"></a>

## 16 · Консольные программы

~~~caiman
-- top.cai: самые частые слова в файле
when count(args) == 0
    warn("использование: caiman top.cai FILE [N]")
    exit(2)
end
let limit = number(args[1] ?? 3)

let words = file.read(args[0]).lower().split()
let groups = words.group(w => w)
each groups.keys().sort(w => -count(groups[w]))[..<limit] as word
    print(word, count(groups[word]))
end
~~~

Запуск: `caiman top.cai words.txt 5`. В `args` лежат слова после имени файла. `warn` пишет в поток ошибок и не смешивается с результатом. `exit(2)` завершает программу и сообщает оболочке, что что-то пошло не так.

`readall()` читает всё, что пришло через конвейер: `cat words.txt | caiman count.cai`. `env("HOME")` читает переменную окружения.

`system.run` запускает другую программу. Команда записывается списком, поэтому пробелы и кавычки в именах файлов не мешают:

~~~caiman
let result = system.run(["git", "status", "--short"])
when result.code != 0 => fail result.err
print(result.out.lines().map(line => line[3..]))
~~~

Чтобы запускать скрипт по имени, напишите в первой строке `#!/usr/bin/env caiman` и выполните `chmod +x`.

<a id="ch17"></a>

## 17 · Веб-сервисы

~~~caiman
let notes = ["полить цветы"]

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

Запустите файл и откройте `http://127.0.0.1:8080/notes`. Из другого терминала можно отправить заметку:

~~~sh
curl -H 'Content-Type: application/json' -d '{"note": "позвонить Аде"}' http://127.0.0.1:8080/notes
~~~

- Маршрут состоит из метода, пути и тела. Отвечает первый подходящий маршрут.
- `:id` соответствует одной части пути и попадает в `req.params.id`. Путь, который кончается на `*`, соответствует всему остатку и попадает в `req.params.rest`.
- В `req` есть `method`, `path`, `params`, `query`, `headers` и `body`. Тело в формате JSON приходит словарём или списком.
- Словарь или список отправляется как JSON. Текст отправляется как обычный текст, а если начинается с `<!doctype html` или `<html` - как HTML. `null` даёт пустой ответ с кодом 204.
- `reply(код, тело, заголовки)` задаёт код ответа и заголовки.

Если в маршруте произошла ошибка, посетитель увидит только код 500 и `internal error`. Подробности появятся в вашем терминале.

Сервис принимает подключения только с вашего компьютера. Чтобы принимать и другие, напишите `serve 8080, "0.0.0.0"`, а в интернете поставьте перед ним веб-сервер с HTTPS. Запросы обрабатываются по одному, поэтому маршруты должны отвечать быстро.

<a id="ch18"></a>

## 18 · Обращение к другим сервисам

~~~caiman
let res = http.get("https://api.github.com/repos/choterry77777-ux/caiman", {timeout: 10})
when res.status == 200
    let repo = json.parse(res.body)
    print(repo.full_name, repo.default_branch)
else
    warn("HTTP {res.status}")
end

http.post("http://127.0.0.1:8080/notes", {note: "из Caiman"})
~~~

`http.get` возвращает словарь с `status`, `headers` и `body`. Код вроде 404 - обычный ответ. Ошибка возникает, только если ответа нет совсем. Имена заголовков пишутся строчными буквами. `http` использует программу `curl`, которая есть в macOS и почти во всех системах Linux.

<a id="ch19"></a>

## 19 · Тесты и порядок в коде

Пишите тесты рядом с кодом или в файле с именем вроде `something_test.cai`:

~~~caiman
fun slug(title) => title.trim().lower().split().join("-")

test "пробелы становятся дефисами"
    check slug("Hello Big World") == "hello-big-world"
    check slug("  A  B ") == "a-b"
end

test "пустой текст"
    check slug("") == ""
end
~~~

~~~text
  ok    пробелы становятся дефисами
  ok    пустой текст
пройдено: 2, не пройдено: 0
~~~

`caiman test` выполняет все файлы тестов в папке, а `caiman test file.cai` - один. Если `check` не прошёл, видны обе стороны:

~~~caiman
test "цены"
    let price = 3 * 4
    check price == 13
end
~~~

~~~text
  FAIL  цены
main_test.cai:3:17 - ошибка выполнения
check не пройден
  слева:  12
  справа: 13
  3 |     check price == 13
    |                 ^
пройдено: 0, не пройдено: 1
~~~

При обычном запуске блоки `test` пропускаются.

Есть ещё две полезные команды:

~~~sh
caiman check main.cai
caiman fmt --write main.cai
~~~

`check` ищет ошибки, не запуская программу. `fmt` выравнивает отступы и убирает пробелы в конце строк. Больше он ничего не меняет.

<a id="ch20"></a>

## 20 · Полезно знать

~~~caiman
random.seed(7)
print(random.int(1, 6), random.pick(["a", "b"]), random.shuffle([1, 2, 3]))
print(time.text(), time.date().weekday)
~~~

- После `random.seed` случайные значения каждый раз одинаковы. Это удобно в тестах.
- Точность чисел - около 16 цифр. Целые числа точны до 9007199254740991.
- `sort` сохраняет порядок равных элементов.
- Caiman делает одно дело за раз. Потоков и `async` нет.
- Менеджера пакетов пока нет. Делитесь кодом в файлах `.cai`, а другие программы вызывайте через `system.run`.
- В песочнице недоступны файлы, другие программы и сеть. `serve` отвечает на один пробный запрос.
- Программы выполняются с вашими правами. Запускайте только код, которому доверяете.

<a id="ref"></a>

## Список функций

Параметр с пометкой `= значение` можно не указывать. После `->` показано, что вернётся.

### Функции

| Запись | Что делает |
|---|---|
| `print(value, ...)` | Показывает значения через пробел и переводит строку. `print()` даёт пустую строку. |
| `ask(prompt = "") -> text` | Показывает подсказку и читает строку. Если ввода больше нет, возникает ошибка. |
| `number(value) -> number` | Превращает текст в число. Если это не число, возникает ошибка. |
| `text(value) -> text` | Превращает любое значение в текст. |
| `typeof(value) -> text` | "number", "text", "bool", "null", "list", "map", "range", "fun" или имя kind. |
| `count(value) -> number` | Количество символов, элементов или ключей. |
| `write(value)` | Печатает без перевода строки. |
| `warn(value)` | Печатает строку в поток ошибок. |
| `exit(code = 0)` | Сразу завершает программу. |
| `list(value) -> list` | Создаёт список из диапазона, текста или ключей словаря либо копирует список. |
| `min(a, b, ...) -> value` | Наименьшее значение. Можно передать один список. |
| `max(a, b, ...) -> value` | Наибольшее значение. Можно передать один список. |
| `args -> list` | Слова после имени файла в командной строке. |
| `env(name) -> text` | Переменная окружения или null. |
| `readall() -> text` | Всё содержимое стандартного ввода. |
| `reply(status, body = null, headers = {}) -> reply` | Ответ маршрута `serve` со своим кодом или заголовками. |

### Методы чисел

| Запись | Что делает |
|---|---|
| `round(places = 0) -> number` | Округляет. Половина округляется от нуля. |
| `floor() -> number` | Округляет вниз. |
| `ceil() -> number` | Округляет вверх. |
| `abs() -> number` | Модуль числа. |
| `sqrt() -> number` | Квадратный корень. |
| `whole() -> bool` | Целое ли это число. |
| `clamp(low, high) -> number` | Удерживает значение между двумя границами. |
| `fixed(places) -> text` | Текст с заданным числом знаков после запятой. |
| `commas(places = as needed) -> text` | Текст с запятыми между тысячами. |
| `char() -> text` | Символ с этим кодом. |

### Методы текста

| Запись | Что делает |
|---|---|
| `upper() -> text` | Заглавными буквами. |
| `lower() -> text` | Строчными буквами. |
| `trim() -> text` | Без пробелов по краям. |
| `split(separator = spaces) -> list` | Делит на список текстов. |
| `lines() -> list` | Список строк. |
| `chars() -> list` | Список символов. |
| `has(text) -> bool` | Содержит ли этот текст. |
| `starts(text) -> bool` | Начинается ли с этого текста. |
| `ends(text) -> bool` | Заканчивается ли этим текстом. |
| `index(text) -> number` | Первая позиция этого текста или null. |
| `count(text) -> number` | Сколько раз встречается. |
| `replace(old, new) -> text` | Меняет каждое `old` на `new`. |
| `repeat(times) -> text` | Текст, повторённый несколько раз. |
| `reverse() -> text` | В обратном порядке. |
| `padleft(width, fill = " ") -> text` | Дополняет слева до нужной ширины. |
| `padright(width, fill = " ") -> text` | Дополняет справа до нужной ширины. |
| `code() -> number` | Код первого символа. |

### Методы списков и диапазонов

| Запись | Что делает |
|---|---|
| `add(value, ...)` | Добавляет в конец. |
| `insert(index, value)` | Вставляет перед этой позицией. |
| `remove(index) -> value` | Извлекает элемент с этой позиции. |
| `pop() -> value` | Извлекает последний элемент. |
| `shift() -> value` | Извлекает первый элемент. |
| `drop(value) -> bool` | Удаляет первый равный элемент и сообщает, нашёлся ли он. |
| `clear()` | Удаляет всё. |
| `first() -> value` | Первый элемент или null. |
| `last() -> value` | Последний элемент или null. |
| `has(value) -> bool` | Есть ли в списке. То же, что `value in list`. |
| `index(value) -> number` | Первая позиция значения или null. |
| `copy() -> list` | Отдельный список с теми же элементами. |
| `reverse() -> list` | Список в обратном порядке. |
| `map(fun) -> list` | Результаты функции для каждого элемента. |
| `keep(test) -> list` | Элементы, для которых условие истинно. |
| `find(test) -> value` | Первый подходящий элемент или null. |
| `any(test) -> bool` | Подходит ли хотя бы один. |
| `all(test) -> bool` | Подходят ли все. |
| `count(value or test) -> number` | Сколько элементов равны значению или проходят проверку. |
| `fold(start, fun) -> value` | Сворачивает элементы в одно значение: `fun(result, item)`. |
| `sum() -> number` | Сумма чисел. |
| `sort(key = the item) -> list` | Отсортированный список. Функция key даёт значение для сравнения. |
| `min() -> value` | Наименьший элемент. |
| `max() -> value` | Наибольший элемент. |
| `join(separator = "") -> text` | Один текст из всех элементов. |
| `unique() -> list` | Каждое значение один раз. |
| `group(key) -> map` | Словарь: ключ и список его элементов. |
| `zip(other) -> list` | Пары элементов с одинаковой позицией. |
| `flat() -> list` | Раскрывает вложенные списки на один уровень. |

### Методы словарей

| Запись | Что делает |
|---|---|
| `keys() -> list` | Список ключей в порядке добавления. |
| `values() -> list` | Список значений. |
| `pairs() -> list` | Список пар `[key, value]`. |
| `has(key) -> bool` | Есть ли такой ключ. То же, что `key in map`. |
| `get(key, default = null) -> value` | Значение или default, если ключа нет. |
| `remove(key) -> value` | Удаляет ключ и возвращает его значение. |
| `clear()` | Удаляет всё. |
| `copy() -> map` | Отдельный словарь с тем же содержимым. |

### Модуль `math`

| Запись | Что делает |
|---|---|
| `math.sin(x)`, `math.cos(x)`, `math.tan(x)` | Углы в радианах. |
| `math.asin(x)`, `math.acos(x)`, `math.atan(x)`, `math.atan2(y, x)` | Обратные функции. |
| `math.exp(x)`, `math.log(x)`, `math.log2(x)`, `math.log10(x)` | Степень e и логарифмы. |
| `math.hypot(x, y)` | Гипотенуза прямоугольного треугольника. |
| `math.pi`, `math.e` | Константы. |

### Модуль `random`

| Запись | Что делает |
|---|---|
| `random.number() -> number` | От 0 включительно до 1. |
| `random.int(low, high) -> number` | Целое число, включая обе границы. |
| `random.pick(list) -> value` | Один элемент. |
| `random.shuffle(list) -> list` | Перемешанная копия. |
| `random.seed(number)` | Каждый раз одна и та же последовательность. |

### Модуль `time`

| Запись | Что делает |
|---|---|
| `time.now() -> number` | Секунды с 1970 года. |
| `time.clock() -> number` | Секунды для измерения длительности. |
| `time.text(seconds = now) -> text` | Местные дата и время, например `2026-01-31 09:30:00`. |
| `time.date(seconds = now) -> map` | `year`, `month`, `day`, `hour`, `minute`, `second`, `weekday` (1 - понедельник). |
| `time.sleep(seconds)` | Ждёт. |

### Модуль `json`

| Запись | Что делает |
|---|---|
| `json.parse(text) -> value` | Читает JSON. |
| `json.text(value, pretty = false) -> text` | Создаёт JSON. С `true` - с переносами и отступами. |

### Модуль `bit`

| Запись | Что делает |
|---|---|
| `bit.and(a, b)`, `bit.or(a, b)`, `bit.xor(a, b)`, `bit.not(a)` | Работают с 32-битными целыми. |
| `bit.left(a, places)`, `bit.right(a, places)` | Сдвигают биты. |

### Модуль `file`

| Запись | Что делает |
|---|---|
| `file.read(path) -> text` | Весь файл в UTF-8. |
| `file.write(path, text)`, `file.append(path, text)` | Перезаписывает файл или дописывает в конец. |
| `file.exists(path)`, `file.isfolder(path) -> bool` | Существует ли, папка ли это. |
| `file.size(path) -> number` | Размер в байтах. |
| `file.list(path) -> list` | Имена в папке по порядку. |
| `file.folder(path)` | Создаёт папку и все папки над ней. |
| `file.remove(path)` | Удаляет файл или пустую папку. |

### Модуль `http`

| Запись | Что делает |
|---|---|
| `http.get(url, options = {}) -> map` | Даёт `{status, headers, body}`. Параметры: `headers`, `timeout` в секундах. |
| `http.post(url, body, options = {}) -> map` | Отправляет текст, а словарь или список - как JSON. |
| `http.request(method, url, options = {}) -> map` | Любой метод. Тело передаётся в параметре `body`. |

### Модуль `system`

| Запись | Что делает |
|---|---|
| `system.run(command, input = "") -> map` | Запускает программу, заданную списком текстов. Даёт `{code, out, err}`. |

<a id="two"></a>

## Переход с Caiman 2

Caiman 3 - новый язык с собственным интерпретатором на C. Программы для Caiman 2 в нём не работают. Caiman 2.2 по-прежнему доступен на [GitHub](https://github.com/choterry77777-ux/caiman/releases/tag/v2.2.0).

| Caiman 2 | Caiman 3 |
|---|---|
| `// заметка`, `# заметка` | `-- заметка` |
| `x = 1` создаёт имя | `let x = 1` |
| `input("Имя? ")` | `ask("Имя? ")` |
| Блок с `:` и отступом | Блок с `end` или одна строка с `=>` |
| `add(a, b) = a + b` | `fun add(a, b) => a + b` |
| `return x` | `give x` |
| `when a:` … `else:` | `when a` … `else` … `end` |
| `pick n:` и `>= 90: "A"` | `pick n` и `>= 90 => "A"`, `end` |
| `each xs as x where c: value` | `each xs as x where c => value` |
| `repeat until done:` | `until done` |
| `break`, `continue` | `stop`, `skip` |
| `class Dog:`, `init(x):`, `this.x` | `kind Dog(x)`, `my.x` |
| `throw ValueError("x")` | `fail "x"` |
| `try:` … `catch (E as e):` | `try` … `rescue e` … `end` |
| `assert c` | `check c` |
| `f"{x}"`, `"a" + string(x)` | `"{x}"` |
| `floorDiv(a, b)`, `a ** b` | `a div b`, `a ^ b` |
| `GET "/x":` … `listen(8080)` | `serve 8080` и внутри `GET "/x"` … `end` |
| `import "tools.cai"` | `use "tools.cai" as tools` |

Исчезло то, что в Caiman 2 давал Python: пакеты и стандартная библиотека Python, `async` и генераторы, декораторы, кортежи и множества, отладчик и SQLite.
