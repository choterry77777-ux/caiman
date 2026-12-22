# Caiman 3 Guide

Caiman is a small language for scripts, command-line tools and web services. If you have written a little code in any language, you can read this guide in an afternoon. If you have not, start at chapter 1 and type each example yourself.

Every example here was run with Caiman 3.0.0, and the box below it shows what it printed.

[한국어](GUIDE.ko.md) · [日本語](GUIDE.ja.md) · [简体中文](GUIDE.zh.md) · [Русский](GUIDE.ru.md)

<a id="contents"></a>

## Contents

- [Caiman at a glance](#quick)
- [01 · Your first program](#ch01)
- [02 · Values and names](#ch02)
- [03 · Text](#ch03)
- [04 · Numbers and input](#ch04)
- [05 · Conditions](#ch05)
- [06 · Choosing with pick](#ch06)
- [07 · Repeating](#ch07)
- [08 · Lists](#ch08)
- [09 · Building lists](#ch09)
- [10 · Maps](#ch10)
- [11 · Functions](#ch11)
- [12 · Your own kinds](#ch12)
- [13 · When something fails](#ch13)
- [14 · Files and JSON](#ch14)
- [15 · Programs in several files](#ch15)
- [16 · Command-line programs](#ch16)
- [17 · Web services](#ch17)
- [18 · Calling other services](#ch18)
- [19 · Testing and tidying](#ch19)
- [20 · Good to know](#ch20)
- [Function list](#ref)
- [Moving from Caiman 2](#two)

<a id="quick"></a>

## Caiman at a glance

~~~caiman
-- Prices of things in a shopping cart
let cart = [
    {name: "pen", price: 3, qty: 4},
    {name: "book", price: 20, qty: 1},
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
print("Total: {total + shipping}")
~~~

~~~text
pen: 12
book: 20
Total: 34
~~~

`let` creates a name. A block starts on a new line and closes with `end`. A body that fits on one line comes after `=>`. `{...}` inside double quotes puts a value into the text.

| To do this | Write this |
|---|---|
| Comment | `-- a note` |
| Print | `print("hi", 1 + 2)` |
| Create, then change | `let x = 1`, `x = 2` |
| Never change | `const LIMIT = 10` |
| Put a value in text | `"Total: {x}"` |
| True, false, nothing | `true`, `false`, `null` |
| And, or, not | `a && b`, `a \|\| b`, `!a` |
| Whole division, remainder, power | `7 div 2`, `7 % 2`, `2 ^ 10` |
| Use another value for `null` | `name ?? "guest"` |
| Choose between two values | `ok ? "yes" : "no"` |
| Do something on a condition | `when x > 0` … `else` … `end` |
| Choose from many | `pick x` … `end` |
| Go through a list | `each items as item` … `end` |
| Count | `repeat 5 as i` … `end` |
| Range | `1..5`, `0..<5`, `0..10 by 2` |
| Function | `fun add(a, b) => a + b` |
| Function without a name | `x => x * 2` |
| Give a result back | `give value` |
| Your own kind of object | `kind Dog(name)` … `end` |
| Report and handle a failure | `fail "why"`, `try` … `rescue err` … `end` |
| Load another file | `use "tools.cai" as tools` |
| Web service | `serve 8080` … `end` |

<a id="ch01"></a>

## 01 · Your first program

The quickest way is the [playground](https://caiman.cholab.kr/play/). It runs Caiman in your browser with nothing to install.

To install Caiman on a Mac:

~~~sh
curl -fLO https://caiman.cholab.kr/files/caiman-3.0.0-macos.zip
unzip caiman-3.0.0-macos.zip
cd caiman-3.0.0
./caiman examples/hello.cai
~~~

On Linux, download `caiman-3.0.0-linux-x64.tar.gz` or `caiman-3.0.0-linux-arm64.tar.gz` and unpack it with `tar xzf`. On Windows, use Linux inside WSL. Caiman is a single program with no other requirements. Copy it to a folder on your `PATH`, such as `/usr/local/bin`, to run it from anywhere as `caiman`.

Save this as `hello.cai` and run `caiman hello.cai`:

~~~caiman
print("Hello, Caiman!")
~~~

~~~text
Hello, Caiman!
~~~

To try single lines, run `caiman` without a file. It prints the value of each line you enter. Press Ctrl+D to leave.

In VS Code, install the extension with **Extensions → … → Install from VSIX**. Open a `.cai` file and press ⌘⌥R (Ctrl+Alt+R on Linux) to run it. Mistakes are underlined while you type.

Messages appear in English, Korean, Japanese, Chinese or Russian, following your system language. To choose one, add `--lang en` or set the environment variable `CAIMAN_LANG=en`.

<a id="ch02"></a>

## 02 · Values and names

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

`let` creates a name and `=` changes it. Use `const` for a value that must stay the same. `print` prints its values with a space between them. `+=`, `-=`, `*=`, `/=` and `%=` change a value in place.

Because only `let` creates names, Caiman notices a typing mistake before the program starts:

~~~caiman
let count_of_apples = 3
count_of_aples = 5
~~~

~~~text
main.cai:2:1 - syntax error
`count_of_aples` is not defined. Did you mean `count_of_apples`?
  2 | count_of_aples = 5
    | ^
~~~

The basic values are numbers, texts, `true`, `false` and `null`. `null` means that there is no value. `typeof(x)` tells you what `x` is.

A name belongs to the block where it was created. It is gone after `end`. Names may use any letters, so `let 가격 = 3` works too.

One `let` can take apart a list or a map. `[first, ...others]` collects the remaining items in a list. With a list on both sides of `=`, you can swap values:

~~~caiman
let [first, second] = ["gold", "silver"]
let {city, zip} = {city: "Seoul", zip: "04524", country: "KR"}
print(first, second, city, zip)

[first, second] = [second, first]
print(first, second)

let [head, ...others] = [1, 2, 3]
print(head, others)
~~~

~~~text
gold silver Seoul 04524
silver gold
1 [2, 3]
~~~

A comment starts with `--` and runs to the end of the line. A long line can continue on the next one if that line starts with `.`, `&&`, `||`, `??`, `?` or `:`.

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

## 03 · Text

~~~caiman
let item = "tea"
let price = 4.5
print("{item}: {price * 2}")
print('C:\new\{folder}')
print("line one\nline two")

let letter = """
    Dear {item} lover,
      two spaces stay here.
    """
print(letter)
~~~

~~~text
tea: 9
C:\new\{folder}
line one
line two
Dear tea lover,
  two spaces stay here.
~~~

- Double quotes: `{...}` inserts a value, `\n` starts a new line, and `\"`, `\\`, `\{` write the characters themselves.
- Single quotes: everything stays exactly as you typed it.
- Three double quotes: text over several lines. The indentation of the closing quotes is removed from each line.

`+` joins two texts. It does not join a text and a number. Write `"{n} items"` for that.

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

The first character is at position 0, and `-1` is the last. A range such as `4..8` takes a part, with both ends included. Methods never change the original text. They give you a new one. All methods are in the [function list](#ref).

<a id="ch04"></a>

## 04 · Numbers and input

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

`/` always divides exactly. `div` gives the whole part, rounded down, and `%` gives the remainder. `^` is a power. There is one number type with about 16 digits of precision, so `0.1 + 0.2` shows a tiny error. Use `.round(2)` to calculate with fewer digits and `.fixed(2)` to print them.

`ask` waits for a line of input and gives you text. Use `number` to calculate with it:

~~~caiman
let celsius = number(ask("°C? "))
print("{celsius} °C = {(celsius * 9 / 5 + 32).fixed(1)} °F")
~~~

~~~text
°C? 12.5
12.5 °C = 54.5 °F
~~~

~~~caiman
let name = ask("Your name? ")
print("Nice to meet you, {name}!")
~~~

~~~text
Your name? Mina
Nice to meet you, Mina!
~~~

**Try it.** Ask for a price and a quantity, then print the total with commas.

<a id="ch05"></a>

## 05 · Conditions

~~~caiman
let hour = 15

when hour < 12
    print("Good morning")
else when hour < 18
    print("Good afternoon")
else
    print("Good evening")
end

when hour == 15 => print("Tea time")
~~~

~~~text
Good afternoon
Tea time
~~~

The first `when` whose condition is true runs, and the rest are skipped. `else` is optional.

~~~caiman
let age = 20
let member = false
print(age >= 18 && !member)
print(age < 13 || age > 64)
print(3 in [1, 2, 3], "z" !in "abc")
print(age >= 18 ? "adult" : "child")

let nickname = null
print(nickname ?? "guest")
~~~

~~~text
true
false
true true
adult
guest
~~~

Compare with `==`, `!=`, `<`, `<=`, `>` and `>=`. `in` checks whether something is in a list, map, range or text, and `!in` checks the opposite. `a ?? b` gives `b` only when `a` is `null`.

A condition must be `true` or `false`. Caiman does not guess whether an empty list or a zero counts as false:

~~~caiman
let items = []
when items => print("not empty")
~~~

~~~text
main.cai:2:6 - error
A condition must be true or false, but this is a list. Compare it, as in `x != null` or `count(x) > 0`.
  2 | when items => print("not empty")
    |      ^
~~~

Write `count(items) > 0` instead.

<a id="ch06"></a>

## 06 · Choosing with pick

`pick` compares one value with several cases and uses the first that fits.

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
    "sat", "sun" => print("weekend")
    else
        print("workday")
        print("see you at nine")
    end
end
~~~

~~~text
S A B C
weekend
~~~

A case can be a value, several values with commas, a comparison such as `>= 90`, a range, `in list` or `is Kind`. `pick` can give a value, as in `grade`, or just run code. A `pick` that gives a value needs an `else`, so there is always a result.

Leave out the value to list full conditions:

~~~caiman
let temperature = 31
let windy = true
let advice = pick
    temperature > 30 && windy => "fly a kite"
    temperature > 30 => "swim"
    else => "read"
end
print(advice)
~~~

~~~text
fly a kite
~~~

<a id="ch07"></a>

## 07 · Repeating

~~~caiman
each ["red", "green"] as color, i
    print(i, color)
end

each 1..5 as n => write("{n} ")
print("")
each 10..0 by -5 as n => print(n)

repeat 3 => write("*")
print("")
~~~

~~~text
0 red
1 green
1 2 3 4 5 
10
5
0
***
~~~

`each` goes through lists, maps, ranges and texts. The second name after `as` is the position, starting at 0. `1..5` includes 5, and `1..<5` stops before it. Add `by` for another step. To count down, use a negative step.

`repeat 5` runs the body five times. `repeat 5 as i` also counts from 0 to 4.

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

`while` runs as long as the condition is true, and `until` runs until it becomes true. `stop` leaves the loop, and `skip` goes to the next round.

**Try it.** Print the numbers from 1 to 30, but print `fizz` for multiples of 3.

<a id="ch08"></a>

## 08 · Lists

~~~caiman
let trees = ["oak", "pine"]
trees.add("birch")
print(count(trees), trees[0], trees[-1])
trees[1] = "maple"
trees.insert(0, "elm")
print(trees)
print(trees.remove(0), trees.pop())
print(trees)

let n = [10, 20, 30, 40, 50]
print(n[1..3], n[..<2], n[3..], n[-2..])
print([0, ...n, 60], 20 in n, n.index(30))
~~~

~~~text
3 oak birch
["elm", "oak", "maple", "birch"]
elm birch
["oak", "maple"]
[20, 30, 40] [10, 20] [40, 50] [40, 50]
[0, 10, 20, 30, 40, 50, 60] true 2
~~~

`add`, `insert`, `remove`, `pop`, `shift`, `drop` and `clear` change the list itself. All other methods leave it alone and give you a new list. A position outside the list is an error, unless you give a replacement: `trees[9] ?? "none"`. A range outside it simply gives fewer items.

`...` puts the items of one list into another.

A name does not hold the list itself. It points to it, so two names can share one list:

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

## 09 · Building lists

`each` with `=>` on one line gives a list of results. `where` keeps only the items you want.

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

`p => p.score` is a small function without a name. Many list methods take one:

- `map` changes each item, and `keep` filters.
- `sort` orders by the value the function gives. Use `-x` for the reverse order.
- `group` collects the items in a map by key.
- `find`, `any`, `all` and `count` look for items.
- `fold` combines all items into one value.

A function with two parameters also gets the position: `items.map((item, i) => ...)`.

<a id="ch10"></a>

## 10 · Maps

A map stores values under keys.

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

Use `map.key` for a key that is a plain name and `map["any key"]` for others or for a key in a variable. A missing key gives `null`. A map remembers the order in which keys were added. When a variable has the same name as the key, write `{name}` instead of `{name: name}`.

Counting words takes a few lines:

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

`each` can take the keys of each map straight into names:

~~~caiman
let cart = [{name: "pen", price: 3, qty: 4}, {name: "cup", price: 7, qty: 1}]
each cart as {name, price, qty} => print(name, price * qty)
~~~

~~~text
pen 12
cup 7
~~~

`?.` stops at `null` instead of failing:

~~~caiman
let user = {name: "Ada", address: null}
print(user.address?.city)
print(user.address?.city ?? "unknown")
~~~

~~~text
null
unknown
~~~

<a id="ch11"></a>

## 11 · Functions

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
report("odd", 1, 3, 5)
~~~

~~~text
16 20
42
odd: 1, 3, 5
~~~

Write a short function with `=>`. A longer one ends with `end` and returns its result with `give`. Without `give`, the result is `null`. A parameter can have a default value, and `...values` collects the rest in a list.

Functions at the top of a file can call each other in any order. A function inside another function has to be defined before you use it.

Functions are values. You can store them, pass them on and return them. A function remembers the names around it:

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

## 12 · Your own kinds

A `kind` describes objects that hold data and have methods.

~~~caiman
kind Account(owner, balance = 0)
    let history = []

    fun deposit(amount)
        check amount > 0, "the amount must be positive"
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

The parameters become fields, and `let` adds more. Inside a method, `my` is the object. If you define `text()`, `print` uses it to show the object. `check` stops with an error when its condition is false.

A kind can build on another one with `from`. `base` calls the version of the method that was replaced:

~~~caiman
kind Animal(name)
    let sound = "..."
    fun speak() => "{my.name}: {my.sound}"
end

kind Cat(name, color) from Animal(name)
    let sound = "meow"
    fun speak() => base.speak() + "!"
end

let pets = [Animal("Fish"), Cat("Nabi", "grey")]
each pets as pet => print(pet.speak())
print(pets[1] is Animal, typeof(pets[1]))
~~~

~~~text
Fish: ...
Nabi: meow!
true Cat
~~~

`x is Animal` is true for an `Animal` and for every kind that comes from it.

<a id="ch13"></a>

## 13 · When something fails

`fail` stops the work and reports an error. `try` with `rescue` handles it.

~~~caiman
fun half(value)
    let n = number(value)
    when n % 2 != 0 => fail "odd number: {n}"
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
[fail] odd number: 7
[value] Cannot turn "abc" into a number.
0
~~~

The error has `message`, `kind`, `line`, `file` and `value`. `try x else y` is the short form: it gives `y` when `x` fails. You can also `fail` with a map, such as `fail {code: 7}`, and read it from `err.value`.

`always` runs whether or not there was an error, even after `give`:

~~~caiman
fun work()
    try
        print("working")
        give "done"
    always
        print("cleaning up")
    end
end
print(work())
~~~

~~~text
working
cleaning up
done
~~~

An error that nobody handles ends the program. The message shows the place and the calls that led there:

~~~caiman
fun price_of(item) => item.price * 2

let items = [{price: 3}, {prise: 4}]
each items as item => print(price_of(item))
~~~

~~~text
6
main.cai:1:34 - error
`*` needs two numbers, but got null and a number.
  1 | fun price_of(item) => item.price * 2
    |                                  ^
  in price_of, called from main.cai line 4
~~~

The second item has a typing mistake in its key, so `item.price` is `null`.

<a id="ch14"></a>

## 14 · Files and JSON

~~~caiman
file.folder("notes")
file.write("notes/today.txt", "buy milk\n")
file.append("notes/today.txt", "call home\n")

each file.read("notes/today.txt").lines() as line, i
    print(i + 1, line)
end
print(file.list("notes"), file.exists("notes/none.txt"))
~~~

~~~text
1 buy milk
2 call home
["today.txt"] false
~~~

Paths start from the folder where you run the program. Files are read and written as UTF-8. If a file is missing or cannot be opened, `file.read` fails, so use `try` when that can happen.

`json.text` turns maps, lists, texts, numbers, `true`, `false` and `null` into JSON, and `json.parse` reads it back:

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

## 15 · Programs in several files

Put functions you want to share in their own file, `shapes.cai`:

~~~caiman
const UNIT = "cm"
fun area(w, h) => _round(w * h)
fun _round(n) => n.round(1)
~~~

Load it with `use`:

~~~caiman
use "shapes.cai" as shapes

print(shapes.area(3, 4.05), shapes.UNIT)
~~~

~~~text
12.1 cm
~~~

The path starts from the file that contains `use`. Each file runs once, even if several files use it. Names that start with `_` stay private.

<a id="ch16"></a>

## 16 · Command-line programs

~~~caiman
-- top.cai: the most common words in a file
when count(args) == 0
    warn("usage: caiman top.cai FILE [N]")
    exit(2)
end
let limit = number(args[1] ?? 3)

let words = file.read(args[0]).lower().split()
let groups = words.group(w => w)
each groups.keys().sort(w => -count(groups[w]))[..<limit] as word
    print(word, count(groups[word]))
end
~~~

Run it with `caiman top.cai words.txt 5`. `args` holds the words after the file name. `warn` writes to the error output, so it does not mix with the results. `exit(2)` ends the program and tells the shell that something was wrong.

`readall()` reads everything that is piped in: `cat words.txt | caiman count.cai`. `env("HOME")` reads an environment variable.

`system.run` starts another program. The command is a list, so spaces and quotes in file names cause no trouble:

~~~caiman
let result = system.run(["git", "status", "--short"])
when result.code != 0 => fail result.err
print(result.out.lines().map(line => line[3..]))
~~~

To start a script by its name, make `#!/usr/bin/env caiman` its first line and run `chmod +x` on it.

<a id="ch17"></a>

## 17 · Web services

~~~caiman
let notes = ["water the plants"]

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

Run the file and open `http://127.0.0.1:8080/notes`. Send a note from another terminal:

~~~sh
curl -H 'Content-Type: application/json' -d '{"note": "call Ada"}' http://127.0.0.1:8080/notes
~~~

- A route is a method, a path and a body. The first route that fits answers.
- `:id` matches one part of the path and lands in `req.params.id`. A path ending in `*` matches everything after it, in `req.params.rest`.
- `req` has `method`, `path`, `params`, `query`, `headers` and `body`. A JSON body arrives as a map or list.
- A map or list is sent as JSON. Text is sent as plain text, or as HTML when it starts with `<!doctype html` or `<html`. `null` sends an empty answer with status 204.
- `reply(status, body, headers)` sets the status and headers.

If a route fails, the visitor sees only `internal error` with status 500. The details appear in your terminal.

The service accepts connections from your own computer only. To accept others, write `serve 8080, "0.0.0.0"`, and put a web server with HTTPS in front of it on the internet. Requests are handled one after another, so keep each route short.

<a id="ch18"></a>

## 18 · Calling other services

~~~caiman
let res = http.get("https://api.github.com/repos/choterry77777-ux/caiman", {timeout: 10})
when res.status == 200
    let repo = json.parse(res.body)
    print(repo.full_name, repo.default_branch)
else
    warn("HTTP {res.status}")
end

http.post("http://127.0.0.1:8080/notes", {note: "from Caiman"})
~~~

`http.get` gives a map with `status`, `headers` and `body`. A status such as 404 is a normal answer. It is an error only when there is no answer at all. Header names are in small letters. `http` uses the `curl` program, which comes with macOS and most Linux systems.

<a id="ch19"></a>

## 19 · Testing and tidying

Write tests next to your code or in a file named `something_test.cai`:

~~~caiman
fun slug(title) => title.trim().lower().split().join("-")

test "spaces become dashes"
    check slug("Hello Big World") == "hello-big-world"
    check slug("  A  B ") == "a-b"
end

test "empty text"
    check slug("") == ""
end
~~~

~~~text
  ok    spaces become dashes
  ok    empty text
2 passed, 0 failed
~~~

`caiman test` runs all test files in the folder, and `caiman test file.cai` runs one. When a `check` fails, you see both sides:

~~~caiman
test "prices"
    let price = 3 * 4
    check price == 13
end
~~~

~~~text
  FAIL  prices
main_test.cai:3:17 - error
check failed
  left:  12
  right: 13
  3 |     check price == 13
    |                 ^
0 passed, 1 failed
~~~

A normal run skips `test` blocks.

Two more commands help while you work:

~~~sh
caiman check main.cai
caiman fmt --write main.cai
~~~

`check` looks for mistakes without running the program. `fmt` fixes the indentation and removes spaces at the end of lines. It changes nothing else.

<a id="ch20"></a>

## 20 · Good to know

~~~caiman
random.seed(7)
print(random.int(1, 6), random.pick(["a", "b"]), random.shuffle([1, 2, 3]))
print(time.text(), time.date().weekday)
~~~

- `random.seed` makes random values repeat, which is useful in tests.
- Numbers have about 16 digits. Whole numbers are exact up to 9007199254740991.
- `sort` keeps the order of equal items.
- Caiman does one thing at a time. There are no threads and no `async`.
- There is no package manager yet. Share code as `.cai` files, and use `system.run` to work with other tools.
- The playground cannot reach files, other programs or the network. It answers one sample request for `serve`.
- Programs run with your rights. Run only code you trust.

<a id="ref"></a>

## Function list

`= value` marks a parameter you can leave out. `->` shows what you get back.

### Functions

| Write | What it does |
|---|---|
| `print(value, ...)` | Shows the values with a space between them and starts a new line. `print()` leaves an empty line. |
| `ask(prompt = "") -> text` | Shows the prompt and reads one line. Fails when there is no more input. |
| `number(value) -> number` | Turns text into a number. Fails if it is not one. |
| `text(value) -> text` | Turns any value into text. |
| `typeof(value) -> text` | "number", "text", "bool", "null", "list", "map", "range", "fun", or the name of a kind. |
| `count(value) -> number` | Number of characters, items, or keys. |
| `write(value)` | Prints without a line break. |
| `warn(value)` | Prints a line to the error output. |
| `exit(code = 0)` | Ends the program at once. |
| `list(value) -> list` | Makes a list from a range, text, or map keys, or copies a list. |
| `min(a, b, ...) -> value` | The smallest value. Also takes one list. |
| `max(a, b, ...) -> value` | The largest value. Also takes one list. |
| `args -> list` | The words after the file name on the command line. |
| `env(name) -> text` | An environment variable, or null. |
| `readall() -> text` | Everything on the standard input. |
| `reply(status, body = null, headers = {}) -> reply` | An answer from a `serve` route with its own status or headers. |

### Methods of numbers

| Write | What it does |
|---|---|
| `round(places = 0) -> number` | Rounds. A half goes away from zero. |
| `floor() -> number` | The whole number below. |
| `ceil() -> number` | The whole number above. |
| `abs() -> number` | The value without its sign. |
| `sqrt() -> number` | The square root. |
| `whole() -> bool` | Is it a whole number? |
| `clamp(low, high) -> number` | Keeps the value between two limits. |
| `fixed(places) -> text` | Text with exactly that many decimals. |
| `commas(places = as needed) -> text` | Text with a comma between thousands. |
| `char() -> text` | The character with this code. |

### Methods of text

| Write | What it does |
|---|---|
| `upper() -> text` | In capital letters. |
| `lower() -> text` | In small letters. |
| `trim() -> text` | Without spaces at both ends. |
| `split(separator = spaces) -> list` | Cuts into a list of texts. |
| `lines() -> list` | A list of the lines. |
| `chars() -> list` | A list of the characters. |
| `has(text) -> bool` | Is this text inside? |
| `starts(text) -> bool` | Does it start with this text? |
| `ends(text) -> bool` | Does it end with this text? |
| `index(text) -> number` | First position of this text, or null. |
| `count(text) -> number` | How many times it appears. |
| `replace(old, new) -> text` | Changes every `old` to `new`. |
| `repeat(times) -> text` | The text several times in a row. |
| `reverse() -> text` | From the end to the start. |
| `padleft(width, fill = " ") -> text` | Fills the left side up to the width. |
| `padright(width, fill = " ") -> text` | Fills the right side up to the width. |
| `code() -> number` | The number of the first character. |

### Methods of lists and ranges

| Write | What it does |
|---|---|
| `add(value, ...)` | Adds at the end. |
| `insert(index, value)` | Puts a value before this position. |
| `remove(index) -> value` | Takes out the item at this position. |
| `pop() -> value` | Takes out the last item. |
| `shift() -> value` | Takes out the first item. |
| `drop(value) -> bool` | Removes the first item equal to this. Tells if there was one. |
| `clear()` | Removes everything. |
| `first() -> value` | The first item, or null. |
| `last() -> value` | The last item, or null. |
| `has(value) -> bool` | Is it in the list? The same as `value in list`. |
| `index(value) -> number` | First position of the value, or null. |
| `copy() -> list` | A separate list with the same items. |
| `reverse() -> list` | A list in reverse order. |
| `map(fun) -> list` | What the function gives for each item. |
| `keep(test) -> list` | The items for which the test is true. |
| `find(test) -> value` | The first item that passes the test, or null. |
| `any(test) -> bool` | Does at least one item pass? |
| `all(test) -> bool` | Do all items pass? |
| `count(value or test) -> number` | How many items are equal to it or pass the test. |
| `fold(start, fun) -> value` | Combines all items: `fun(result, item)`. |
| `sum() -> number` | All numbers added together. |
| `sort(key = the item) -> list` | A sorted list. The key function gives the value to compare. |
| `min() -> value` | The smallest item. |
| `max() -> value` | The largest item. |
| `join(separator = "") -> text` | One text from all items. |
| `unique() -> list` | Each value once. |
| `group(key) -> map` | A map from each key to a list of its items. |
| `zip(other) -> list` | Pairs of items at the same position. |
| `flat() -> list` | Takes the items out of inner lists. |

### Methods of maps

| Write | What it does |
|---|---|
| `keys() -> list` | A list of the keys, in the order they were added. |
| `values() -> list` | A list of the values. |
| `pairs() -> list` | A list of `[key, value]`. |
| `has(key) -> bool` | Is there such a key? The same as `key in map`. |
| `get(key, default = null) -> value` | The value, or the default when the key is missing. |
| `remove(key) -> value` | Removes the key and gives its value. |
| `clear()` | Removes everything. |
| `copy() -> map` | A separate map with the same content. |

### Module `math`

| Write | What it does |
|---|---|
| `math.sin(x)`, `math.cos(x)`, `math.tan(x)` | Angles are in radians. |
| `math.asin(x)`, `math.acos(x)`, `math.atan(x)`, `math.atan2(y, x)` | The inverse functions. |
| `math.exp(x)`, `math.log(x)`, `math.log2(x)`, `math.log10(x)` | Powers of e and logarithms. |
| `math.hypot(x, y)` | The long side of a right triangle. |
| `math.pi`, `math.e` | The constants. |

### Module `random`

| Write | What it does |
|---|---|
| `random.number() -> number` | From 0 up to, but not including, 1. |
| `random.int(low, high) -> number` | A whole number, both ends included. |
| `random.pick(list) -> value` | One item. |
| `random.shuffle(list) -> list` | A shuffled copy. |
| `random.seed(number)` | Makes the same sequence every time. |

### Module `time`

| Write | What it does |
|---|---|
| `time.now() -> number` | Seconds since 1970. |
| `time.clock() -> number` | Seconds for measuring how long something takes. |
| `time.text(seconds = now) -> text` | Local date and time, such as `2026-01-31 09:30:00`. |
| `time.date(seconds = now) -> map` | `year`, `month`, `day`, `hour`, `minute`, `second`, `weekday` (1 is Monday). |
| `time.sleep(seconds)` | Waits. |

### Module `json`

| Write | What it does |
|---|---|
| `json.parse(text) -> value` | Reads JSON. |
| `json.text(value, pretty = false) -> text` | Writes JSON. `true` puts each item on its own line. |

### Module `bit`

| Write | What it does |
|---|---|
| `bit.and(a, b)`, `bit.or(a, b)`, `bit.xor(a, b)`, `bit.not(a)` | Work on 32-bit whole numbers. |
| `bit.left(a, places)`, `bit.right(a, places)` | Move the bits. |

### Module `file`

| Write | What it does |
|---|---|
| `file.read(path) -> text` | The whole file, in UTF-8. |
| `file.write(path, text)`, `file.append(path, text)` | Replace the file, or add at its end. |
| `file.exists(path)`, `file.isfolder(path) -> bool` | Is it there? Is it a folder? |
| `file.size(path) -> number` | Size in bytes. |
| `file.list(path) -> list` | Names in a folder, sorted. |
| `file.folder(path)` | Creates a folder and the folders above it. |
| `file.remove(path)` | Deletes a file or an empty folder. |

### Module `http`

| Write | What it does |
|---|---|
| `http.get(url, options = {}) -> map` | Gives `{status, headers, body}`. Options: `headers`, `timeout` in seconds. |
| `http.post(url, body, options = {}) -> map` | Sends text, or a map or list as JSON. |
| `http.request(method, url, options = {}) -> map` | Any method. The body goes in the `body` option. |

### Module `system`

| Write | What it does |
|---|---|
| `system.run(command, input = "") -> map` | Runs a program given as a list of texts. Gives `{code, out, err}`. |

<a id="two"></a>

## Moving from Caiman 2

Caiman 3 is a new language with its own interpreter written in C. Programs for Caiman 2 do not run in it. Caiman 2.2 stays available on [GitHub](https://github.com/choterry77777-ux/caiman/releases/tag/v2.2.0).

| Caiman 2 | Caiman 3 |
|---|---|
| `// note` or `# note` | `-- note` |
| `x = 1` creates a name | `let x = 1` |
| `input("Name? ")` | `ask("Name? ")` |
| Block with `:` and indentation | Block with `end`, or one line with `=>` |
| `add(a, b) = a + b` | `fun add(a, b) => a + b` |
| `return x` | `give x` |
| `when a:` … `else:` | `when a` … `else` … `end` |
| `pick n:` with `>= 90: "A"` | `pick n` with `>= 90 => "A"` and `end` |
| `each xs as x where c: value` | `each xs as x where c => value` |
| `repeat until done:` | `until done` |
| `break`, `continue` | `stop`, `skip` |
| `class Dog:`, `init(x):`, `this.x` | `kind Dog(x)`, `my.x` |
| `throw ValueError("x")` | `fail "x"` |
| `try:` … `catch (E as e):` | `try` … `rescue e` … `end` |
| `assert c` | `check c` |
| `f"{x}"`, `"a" + string(x)` | `"{x}"` |
| `floorDiv(a, b)`, `a ** b` | `a div b`, `a ^ b` |
| `GET "/x":` … `listen(8080)` | `serve 8080` with `GET "/x"` … `end` |
| `import "tools.cai"` | `use "tools.cai" as tools` |

These parts of Caiman 2 came from Python and are gone: Python packages and the Python standard library, `async` and generators, decorators, tuples and sets, the debugger, and SQLite.
