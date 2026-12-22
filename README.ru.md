# Caiman

[English](README.md) · [한국어](README.ko.md) · [日本語](README.ja.md) · [简体中文](README.zh.md)

Caiman - небольшой язык для скриптов, консольных утилит и веб-сервисов. Выучить его не сложнее, чем Python, а синтаксис у него свой. Интерпретатор - это одна программа на C, больше ничего устанавливать не нужно.

[Сайт](https://caiman.cholab.kr/ru/) · [Попробовать в браузере](https://caiman.cholab.kr/ru/play/) · [Скачать](https://caiman.cholab.kr/ru/download/) · [Руководство](GUIDE.ru.md)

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

Вывод:

~~~text
Ada: excellent
Lin: try again
Kai: pass
Best score: 91
~~~

## Что внутри

- Об опечатке в имени, забытом `end` или неподходящем значении Caiman сообщает простыми словами и показывает место в коде. Сообщения есть на русском, английском, корейском, японском и китайском.
- Значения прямо в тексте: `"{name}: {price * 2}"`. Списки, словари, диапазоны, функции, свои виды объектов и обработка ошибок.
- Файлы, JSON, HTTP-запросы, запуск других программ, даты и случайные числа встроены в язык.
- Веб-сервис - часть языка: `serve 8080`, а внутри `GET` и `POST`.
- В комплекте `caiman test`, `caiman check`, `caiman fmt` и расширение для VS Code.
- [Редактор в одном файле HTML](https://caiman.cholab.kr/files/caiman-3.0.0.html): работает без интернета, на тех же пяти языках.

## Установка

На Mac:

~~~sh
curl -fLO https://caiman.cholab.kr/files/caiman-3.0.0-macos.zip
unzip caiman-3.0.0-macos.zip
./caiman-3.0.0/caiman caiman-3.0.0/examples/hello.cai
~~~

Для Linux возьмите `caiman-3.0.0-linux-x64.tar.gz` или `caiman-3.0.0-linux-arm64.tar.gz` на странице [загрузок](https://caiman.cholab.kr/ru/download/). В Windows используйте WSL. Расширение для VS Code - `caiman-3.0.0.vsix`: выберите **Расширения → … → Установить из VSIX**.

Для сборки из исходного кода нужны компилятор C (clang или gcc) и `make`:

~~~sh
git clone https://github.com/choterry77777-ux/caiman.git
cd caiman
make
./caiman examples/cart.cai
sudo make install
~~~

## Примеры

- [greet.cai](examples/greet.cai): Ввод и приветствие по времени суток
- [guess.cai](examples/guess.cai): Игра «Угадай число»
- [words.cai](examples/words.cai): Самые частые слова в файле
- [sales.cai](examples/sales.cai): Суммы из файла CSV
- [todo.cai](examples/todo.cai): Список дел в JSON
- [shapes.cai](examples/shapes.cai): Виды объектов и [тесты](examples/shapes_test.cai)
- [notes.cai](examples/notes.cai): Веб-сервис с файлом JSON

## Разработка Caiman

Интерпретатор лежит в [src](src): `lex.c` и `parse.c` читают код, `compile.c` превращает его в байт-код, `vm.c` выполняет. Версия для браузера - в [wasm](wasm). `make test` запускает тесты, включая все примеры из руководств. `make test-asan` повторяет их с проверкой памяти, а `make test-server` проверяет HTTP-сервер и командную строку.

## Caiman 2

Caiman 3 - новый язык. Программы для Caiman 2, который работал на Python, нужно переделать: см. [Переход с Caiman 2](GUIDE.ru.md#two). Caiman 2.2 по-прежнему доступен в [релизах](https://github.com/choterry77777-ux/caiman/releases/tag/v2.2.0).

Лицензия MIT, см. [LICENSE](LICENSE).
