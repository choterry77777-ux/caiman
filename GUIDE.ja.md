# Caiman 3 ガイド

Caiman は、スクリプト、コマンドラインツール、Web サービスを作るための小さな言語です。ほかの言語で少しでもコードを書いたことがあれば、半日ほどで読み終えられます。初めての方は、1 章から例を実際に入力しながら進めてください。

例はすべて Caiman 3.0.0 で実行しました。すぐ下の枠が実際の出力です。

[English](GUIDE.en.md) · [한국어](GUIDE.ko.md) · [简体中文](GUIDE.zh.md) · [Русский](GUIDE.ru.md)

<a id="contents"></a>

## 目次

- [ひと目でわかる Caiman](#quick)
- [01 · 最初のプログラム](#ch01)
- [02 · 値と名前](#ch02)
- [03 · 文字列](#ch03)
- [04 · 数値と入力](#ch04)
- [05 · 条件](#ch05)
- [06 · pick で選ぶ](#ch06)
- [07 · 繰り返し](#ch07)
- [08 · リスト](#ch08)
- [09 · リストを作る](#ch09)
- [10 · マップ](#ch10)
- [11 · 関数](#ch11)
- [12 · 自分の種類を作る](#ch12)
- [13 · 失敗を扱う](#ch13)
- [14 · ファイルと JSON](#ch14)
- [15 · 複数のファイルに分ける](#ch15)
- [16 · コマンドラインのプログラム](#ch16)
- [17 · Web サービス](#ch17)
- [18 · ほかのサービスを呼ぶ](#ch18)
- [19 · テストと整形](#ch19)
- [20 · 知っておくとよいこと](#ch20)
- [関数一覧](#ref)
- [Caiman 2 からの移行](#two)

<a id="quick"></a>

## ひと目でわかる Caiman

~~~caiman
-- 買い物かごの中身
let cart = [
    {name: "ペン", price: 3, qty: 4},
    {name: "本", price: 20, qty: 1},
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
print("合計: {total + shipping}")
~~~

~~~text
ペン: 12
本: 20
合計: 34
~~~

`let` で名前を作ります。ブロックは改行して始め、`end` で閉じます。1 行で済む内容は `=>` の後に書きます。二重引用符の中の `{...}` には値が入ります。

| やりたいこと | 書き方 |
|---|---|
| コメント | `-- メモ` |
| 出力 | `print("こんにちは", 1 + 2)` |
| 作る、変える | `let x = 1`、`x = 2` |
| 変えない値 | `const LIMIT = 10` |
| 文字列に値を入れる | `"合計: {x}"` |
| 真、偽、値なし | `true`、`false`、`null` |
| かつ、または、否定 | `a && b`、`a \|\| b`、`!a` |
| 商、余り、累乗 | `7 div 2`、`7 % 2`、`2 ^ 10` |
| `null` のときの代わりの値 | `name ?? "ゲスト"` |
| 2 つから選ぶ | `ok ? "はい" : "いいえ"` |
| 条件で実行する | `when x > 0` … `else` … `end` |
| 多くの中から選ぶ | `pick x` … `end` |
| リストを順に見る | `each items as item` … `end` |
| 回数を決めて繰り返す | `repeat 5 as i` … `end` |
| 範囲 | `1..5`、`0..<5`、`0..10 by 2` |
| 関数 | `fun add(a, b) => a + b` |
| 名前のない関数 | `x => x * 2` |
| 結果を返す | `give value` |
| 自分の種類を作る | `kind Dog(name)` … `end` |
| 失敗を知らせる、受け止める | `fail "理由"`、`try` … `rescue err` … `end` |
| 別のファイルを使う | `use "tools.cai" as tools` |
| Web サービス | `serve 8080` … `end` |

<a id="ch01"></a>

## 01 · 最初のプログラム

いちばん早いのは[プレイグラウンド](https://caiman.cholab.kr/ja/play/)です。インストールせずにブラウザで Caiman を実行できます。

Mac に入れるには、次のようにします。

~~~sh
curl -fLO https://caiman.cholab.kr/files/caiman-3.0.0-macos.zip
unzip caiman-3.0.0-macos.zip
cd caiman-3.0.0
./caiman examples/hello.cai
~~~

Linux では `caiman-3.0.0-linux-x64.tar.gz` か `caiman-3.0.0-linux-arm64.tar.gz` をダウンロードし、`tar xzf` で展開します。Windows では WSL の Linux で使ってください。Caiman は 1 つの実行ファイルで、ほかに必要なものはありません。`/usr/local/bin` のような `PATH` にあるフォルダーへコピーすると、どこからでも `caiman` で実行できます。

次の内容を `hello.cai` として保存し、`caiman hello.cai` を実行してください。

~~~caiman
print("こんにちは、Caiman！")
~~~

~~~text
こんにちは、Caiman！
~~~

1 行ずつ試すには、ファイルを付けずに `caiman` を実行します。入力した行の値がすぐに表示されます。Ctrl+D で終わります。

VS Code では **拡張機能 → … → VSIX からのインストール** で拡張機能を入れます。`.cai` ファイルを開いて ⌘⌥R（Linux は Ctrl+Alt+R）を押すと実行されます。入力中、誤りのある場所には下線が付きます。

メッセージはシステムの言語に合わせて、日本語、英語、韓国語、中国語、ロシア語で表示されます。自分で選ぶには `--lang ja` を付けるか、環境変数 `CAIMAN_LANG=ja` を設定してください。

<a id="ch02"></a>

## 02 · 値と名前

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

`let` で名前を作り、`=` で値を変えます。変えてはいけない値には `const` を使います。`print` は値の間に空白を 1 つ入れて出力します。`+=`、`-=`、`*=`、`/=`、`%=` は今の値に計算を加えます。

名前を作れるのは `let` だけなので、つづりを間違えるとプログラムが始まる前に知らせてくれます。

~~~caiman
let count_of_apples = 3
count_of_aples = 5
~~~

~~~text
main.cai:2:1 - 文法エラー
`count_of_aples` は定義されていません。`count_of_apples` のことですか？
  2 | count_of_aples = 5
    | ^
~~~

基本の値は、数値、文字列、`true`、`false`、`null` です。`null` は値がないことを表します。`typeof(x)` で `x` が何かを調べられます。

名前は作ったブロックの中だけで使え、`end` を過ぎると消えます。日本語の名前も使えるので、`let 価格 = 3` とも書けます。

1 つの `let` でリストやマップを分けて受け取れます。`[first, ...others]` と書くと、残りの要素がリストに集まります。`=` の両側にリストを書くと、値を入れ替えられます。

~~~caiman
let [first, second] = ["金", "銀"]
let {city, zip} = {city: "Seoul", zip: "04524", country: "KR"}
print(first, second, city, zip)

[first, second] = [second, first]
print(first, second)

let [head, ...others] = [1, 2, 3]
print(head, others)
~~~

~~~text
金 銀 Seoul 04524
銀 金
1 [2, 3]
~~~

コメントは `--` から行末までです。次の行が `.`、`&&`、`||`、`??`、`?`、`:` で始まると、前の行の続きになります。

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

## 03 · 文字列

~~~caiman
let item = "お茶"
let price = 4.5
print("{item}: {price * 2}")
print('C:\new\{folder}')
print("1 行目\n2 行目")

let letter = """
    {item}好きの方へ、
      ここは 2 文字分が残ります。
    """
print(letter)
~~~

~~~text
お茶: 9
C:\new\{folder}
1 行目
2 行目
お茶好きの方へ、
  ここは 2 文字分が残ります。
~~~

- 二重引用符: `{...}` に値が入り、`\n` で改行します。記号そのものは `\"`、`\\`、`\{` と書きます。
- 一重引用符: 書いたままの文字列です。
- 二重引用符 3 つ: 複数行を書けます。閉じる引用符と同じ字下げが各行から除かれます。

`+` は文字列どうしをつなぎます。文字列と数値はつなげないので、`"{n} 個"` のように書いてください。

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

最初の文字の位置は 0、`-1` は最後の文字です。`4..8` のような範囲は両端を含めて切り出します。メソッドは元の文字列を変えず、新しい文字列を返します。すべてのメソッドは[関数一覧](#ref)にあります。

<a id="ch04"></a>

## 04 · 数値と入力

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

`/` は小数まで割ります。`div` は切り捨てた商、`%` は余りです。`^` は累乗です。数値は 1 種類で、精度は約 16 桁です。そのため `0.1 + 0.2` にはわずかな誤差が見えます。計算に使う値は `.round(2)`、表示する値は `.fixed(2)` で桁をそろえてください。

`ask` は 1 行の入力を文字列で返します。計算するには `number` で変えます。

~~~caiman
let celsius = number(ask("°C? "))
print("{celsius} °C = {(celsius * 9 / 5 + 32).fixed(1)} °F")
~~~

~~~text
°C? 12.5
12.5 °C = 54.5 °F
~~~

~~~caiman
let name = ask("お名前は？ ")
print("はじめまして、{name}！")
~~~

~~~text
お名前は？ ミナ
はじめまして、ミナ！
~~~

**やってみよう。** 値段と個数を入力してもらい、合計をコンマ付きで出力してください。

<a id="ch05"></a>

## 05 · 条件

~~~caiman
let hour = 15

when hour < 12
    print("おはよう")
else when hour < 18
    print("こんにちは")
else
    print("こんばんは")
end

when hour == 15 => print("お茶の時間")
~~~

~~~text
こんにちは
お茶の時間
~~~

条件が真になった最初の `when` だけが実行され、残りは飛ばされます。`else` は省略できます。

~~~caiman
let age = 20
let member = false
print(age >= 18 && !member)
print(age < 13 || age > 64)
print(3 in [1, 2, 3], "z" !in "abc")
print(age >= 18 ? "大人" : "子ども")

let nickname = null
print(nickname ?? "ゲスト")
~~~

~~~text
true
false
true true
大人
ゲスト
~~~

比較には `==`、`!=`、`<`、`<=`、`>`、`>=` を使います。`in` はリスト、マップ、範囲、文字列に含まれるかを調べ、`!in` はその逆です。`a ?? b` は `a` が `null` のときだけ `b` になります。

条件は `true` か `false` でなければなりません。空のリストや 0 を偽とみなすような推測はしません。

~~~caiman
let items = []
when items => print("空ではない")
~~~

~~~text
main.cai:2:6 - 実行エラー
条件は true か false でなければなりませんが、これはリストです。`x != null` や `count(x) > 0` のように比較してください。
  2 | when items => print("空ではない")
    |      ^
~~~

この場合は `count(items) > 0` と書きます。

<a id="ch06"></a>

## 06 · pick で選ぶ

`pick` は 1 つの値を順に比べ、最初に合ったものを使います。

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
    "sat", "sun" => print("週末")
    else
        print("平日")
        print("9 時に会いましょう")
    end
end
~~~

~~~text
S A B C
週末
~~~

比べる相手には、値、コンマで区切った複数の値、`>= 90` のような比較、範囲、`in リスト`、`is 種類` を書けます。`grade` のように値を返すことも、コードを実行するだけにすることもできます。値を返す `pick` には、必ず結果が決まるように `else` が必要です。

比べる値を省くと、条件をそのまま並べられます。

~~~caiman
let temperature = 31
let windy = true
let advice = pick
    temperature > 30 && windy => "凧あげ"
    temperature > 30 => "水泳"
    else => "読書"
end
print(advice)
~~~

~~~text
凧あげ
~~~

<a id="ch07"></a>

## 07 · 繰り返し

~~~caiman
each ["赤", "緑"] as color, i
    print(i, color)
end

each 1..5 as n => write("{n} ")
print("")
each 10..0 by -5 as n => print(n)

repeat 3 => write("*")
print("")
~~~

~~~text
0 赤
1 緑
1 2 3 4 5 
10
5
0
***
~~~

`each` はリスト、マップ、範囲、文字列を順に見ます。`as` の後の 2 つ目の名前は、0 から数えた位置です。`1..5` は 5 を含み、`1..<5` は 5 の手前で止まります。間隔を変えるには `by` を使い、逆に数えるには負の数を書きます。

`repeat 5` は 5 回繰り返します。`repeat 5 as i` とすると 0 から 4 まで数えます。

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

`while` は条件が真の間、`until` は条件が真になるまで繰り返します。`stop` で繰り返しを抜け、`skip` で次の回へ進みます。

**やってみよう。** 1 から 30 までを出力し、3 の倍数だけ `fizz` にしてください。

<a id="ch08"></a>

## 08 · リスト

~~~caiman
let trees = ["オーク", "松"]
trees.add("白樺")
print(count(trees), trees[0], trees[-1])
trees[1] = "楓"
trees.insert(0, "楡")
print(trees)
print(trees.remove(0), trees.pop())
print(trees)

let n = [10, 20, 30, 40, 50]
print(n[1..3], n[..<2], n[3..], n[-2..])
print([0, ...n, 60], 20 in n, n.index(30))
~~~

~~~text
3 オーク 白樺
["楡", "オーク", "楓", "白樺"]
楡 白樺
["オーク", "楓"]
[20, 30, 40] [10, 20] [40, 50] [40, 50]
[0, 10, 20, 30, 40, 50, 60] true 2
~~~

`add`、`insert`、`remove`、`pop`、`shift`、`drop`、`clear` はリスト自体を変えます。ほかのメソッドは元のリストを変えず、新しいリストを返します。リストの外の位置を読むとエラーになりますが、`trees[9] ?? "なし"` のように代わりの値を書けば大丈夫です。範囲がはみ出したときは、ある分だけが返ります。

`...` はリストの要素を別のリストの中に並べます。

名前はリストそのものではなく、リストを指しています。そのため、2 つの名前が同じリストを共有することがあります。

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

## 09 · リストを作る

`each` を `=>` で 1 行に書くと、結果のリストになります。`where` で必要な要素だけを残せます。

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

`p => p.score` は名前のない小さな関数です。多くのメソッドがこうした関数を受け取ります。

- `map` は要素を変え、`keep` は絞り込みます。
- `sort` は関数が返す値で並べ替えます。逆順にするには `-x` を使います。
- `group` は要素をキーごとにまとめたマップを作ります。
- `find`、`any`、`all`、`count` は要素を探したり数えたりします。
- `fold` はすべての要素を 1 つの値にまとめます。

引数が 2 つの関数は位置も受け取ります: `items.map((item, i) => ...)`。

<a id="ch10"></a>

## 10 · マップ

マップはキーごとに値を保存します。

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

キーが普通の名前なら `map.key`、それ以外のキーや変数に入ったキーは `map["キー"]` と書きます。ないキーは `null` です。マップはキーを追加した順を覚えています。変数とキーの名前が同じなら、`{name: name}` を `{name}` と短く書けます。

単語を数えるのも数行です。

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

リストの中身がマップなら、`each` で必要なキーをそのまま名前として受け取れます。

~~~caiman
let cart = [{name: "ペン", price: 3, qty: 4}, {name: "カップ", price: 7, qty: 1}]
each cart as {name, price, qty} => print(name, price * qty)
~~~

~~~text
ペン 12
カップ 7
~~~

`?.` は `null` に出会うと、エラーにせずそこで止まります。

~~~caiman
let user = {name: "Ada", address: null}
print(user.address?.city)
print(user.address?.city ?? "不明")
~~~

~~~text
null
不明
~~~

<a id="ch11"></a>

## 11 · 関数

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
report("奇数", 1, 3, 5)
~~~

~~~text
16 20
42
奇数: 1, 3, 5
~~~

短い関数は `=>` で書きます。長い関数は `end` で閉じ、`give` で結果を返します。`give` がなければ結果は `null` です。引数には既定値を付けられ、`...values` は残りの値をリストに集めます。

ファイルのいちばん外側にある関数は、順番に関係なく互いに呼び出せます。関数の中の関数は、使う前に定義してください。

関数も値です。保存したり、渡したり、返したりできます。関数は自分の外側の名前を覚えています。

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

## 12 · 自分の種類を作る

`kind` は、データとメソッドを持つオブジェクトの作り方を決めます。

~~~caiman
kind Account(owner, balance = 0)
    let history = []

    fun deposit(amount)
        check amount > 0, "金額は正の数にしてください"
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

引数はフィールドになり、`let` でフィールドを追加できます。メソッドの中の `my` はそのオブジェクトです。`text()` を作ると、`print` がオブジェクトを表示するときに使います。`check` は条件が偽ならエラーで止まります。

`from` で別の種類を引き継げます。`base` は置き換える前のメソッドを呼びます。

~~~caiman
kind Animal(name)
    let sound = "..."
    fun speak() => "{my.name}: {my.sound}"
end

kind Cat(name, color) from Animal(name)
    let sound = "ニャー"
    fun speak() => base.speak() + "!"
end

let pets = [Animal("さかな"), Cat("タマ", "grey")]
each pets as pet => print(pet.speak())
print(pets[1] is Animal, typeof(pets[1]))
~~~

~~~text
さかな: ...
タマ: ニャー!
true Cat
~~~

`x is Animal` は、`Animal` とそれを引き継いだすべての種類で真になります。

<a id="ch13"></a>

## 13 · 失敗を扱う

`fail` は処理を止めてエラーを知らせます。`try` と `rescue` で受け止めます。

~~~caiman
fun half(value)
    let n = number(value)
    when n % 2 != 0 => fail "奇数です: {n}"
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
[fail] 奇数です: 7
[value] "abc" を数値に変換できません。
0
~~~

エラーには `message`、`kind`、`line`、`file`、`value` があります。`try x else y` は短い書き方で、`x` が失敗すると `y` になります。`fail {code: 7}` のようにマップを渡し、`err.value` で取り出すこともできます。

`always` は、エラーの有無に関係なく、`give` の後でも実行されます。

~~~caiman
fun work()
    try
        print("作業中")
        give "完了"
    always
        print("片付け中")
    end
end
print(work())
~~~

~~~text
作業中
片付け中
完了
~~~

受け止められなかったエラーはプログラムを終わらせます。メッセージには、エラーの場所とそこまでの呼び出しが表示されます。

~~~caiman
fun price_of(item) => item.price * 2

let items = [{price: 3}, {prise: 4}]
each items as item => print(price_of(item))
~~~

~~~text
6
main.cai:1:34 - 実行エラー
`*` には数値が 2 つ必要ですが、nullと数値でした。
  1 | fun price_of(item) => item.price * 2
    |                                  ^
  price_of の中 · main.cai の 4 行目から呼び出し
~~~

2 番目の要素はキーのつづりが違うため、`item.price` が `null` になっています。

<a id="ch14"></a>

## 14 · ファイルと JSON

~~~caiman
file.folder("notes")
file.write("notes/today.txt", "牛乳を買う\n")
file.append("notes/today.txt", "家に電話\n")

each file.read("notes/today.txt").lines() as line, i
    print(i + 1, line)
end
print(file.list("notes"), file.exists("notes/none.txt"))
~~~

~~~text
1 牛乳を買う
2 家に電話
["today.txt"] false
~~~

パスはプログラムを実行したフォルダーから始まります。ファイルは UTF-8 で読み書きします。ファイルがない、または開けないとき `file.read` は失敗するので、その可能性がある場所では `try` を使ってください。

`json.text` はマップ、リスト、文字列、数値、`true`、`false`、`null` を JSON に変え、`json.parse` はそれを読み戻します。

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

## 15 · 複数のファイルに分ける

共有したい関数は `shapes.cai` のような別のファイルに書きます。

~~~caiman
const UNIT = "cm"
fun area(w, h) => _round(w * h)
fun _round(n) => n.round(1)
~~~

`use` で読み込みます。

~~~caiman
use "shapes.cai" as shapes

print(shapes.area(3, 4.05), shapes.UNIT)
~~~

~~~text
12.1 cm
~~~

パスは `use` を書いたファイルの場所から始まります。何度読み込まれても、各ファイルが実行されるのは 1 回だけです。`_` で始まる名前は外から見えません。

<a id="ch16"></a>

## 16 · コマンドラインのプログラム

~~~caiman
-- top.cai: ファイルでよく使われている単語
when count(args) == 0
    warn("使い方: caiman top.cai FILE [N]")
    exit(2)
end
let limit = number(args[1] ?? 3)

let words = file.read(args[0]).lower().split()
let groups = words.group(w => w)
each groups.keys().sort(w => -count(groups[w]))[..<limit] as word
    print(word, count(groups[word]))
end
~~~

`caiman top.cai words.txt 5` で実行します。`args` にはファイル名の後に書いた言葉が入ります。`warn` はエラー出力に書くので、結果に混ざりません。`exit(2)` はプログラムを終え、問題があったことをシェルに伝えます。

`readall()` はパイプで渡された内容をすべて読みます: `cat words.txt | caiman count.cai`。`env("HOME")` は環境変数を読みます。

`system.run` は別のプログラムを実行します。コマンドはリストで書くので、ファイル名に空白や引用符があっても問題ありません。

~~~caiman
let result = system.run(["git", "status", "--short"])
when result.code != 0 => fail result.err
print(result.out.lines().map(line => line[3..]))
~~~

ファイル名だけで実行したいときは、1 行目に `#!/usr/bin/env caiman` と書き、`chmod +x` を実行してください。

<a id="ch17"></a>

## 17 · Web サービス

~~~caiman
let notes = ["花に水をやる"]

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

ファイルを実行して `http://127.0.0.1:8080/notes` を開いてください。別の端末からメモを送れます。

~~~sh
curl -H 'Content-Type: application/json' -d '{"note": "電話をかける"}' http://127.0.0.1:8080/notes
~~~

- ルートはメソッド、パス、内容からなります。最初に合ったルートが答えます。
- `:id` はパスの 1 区切りに合い、`req.params.id` に入ります。`*` で終わるパスは残りすべてに合い、`req.params.rest` に入ります。
- `req` には `method`、`path`、`params`、`query`、`headers`、`body` があります。JSON の本文はマップかリストとして届きます。
- マップとリストは JSON で送られます。文字列はプレーンテキストで、`<!doctype html` か `<html` で始まるときは HTML で送られます。`null` はステータス 204 の空の応答です。
- `reply(ステータス, 本文, ヘッダー)` でステータスとヘッダーを決めます。

ルートの中でエラーが起きると、利用者にはステータス 500 と `internal error` だけが見えます。詳しい内容は端末に表示されます。

このサービスは自分のコンピューターからの接続だけを受け付けます。ほかからも受け付けるには `serve 8080, "0.0.0.0"` と書き、インターネットに公開するときは手前に HTTPS の Web サーバーを置いてください。リクエストは 1 つずつ処理されるので、各ルートの処理は短くしましょう。

<a id="ch18"></a>

## 18 · ほかのサービスを呼ぶ

~~~caiman
let res = http.get("https://api.github.com/repos/choterry77777-ux/caiman", {timeout: 10})
when res.status == 200
    let repo = json.parse(res.body)
    print(repo.full_name, repo.default_branch)
else
    warn("HTTP {res.status}")
end

http.post("http://127.0.0.1:8080/notes", {note: "Caiman から"})
~~~

`http.get` は `status`、`headers`、`body` を持つマップを返します。404 のようなステータスも通常の応答です。応答をまったく受け取れなかったときだけエラーになります。ヘッダー名は小文字です。`http` は、macOS とほとんどの Linux に入っている `curl` を使います。

<a id="ch19"></a>

## 19 · テストと整形

テストはコードの隣か、`something_test.cai` のような名前のファイルに書きます。

~~~caiman
fun slug(title) => title.trim().lower().split().join("-")

test "空白はハイフンに"
    check slug("Hello Big World") == "hello-big-world"
    check slug("  A  B ") == "a-b"
end

test "空のテキスト"
    check slug("") == ""
end
~~~

~~~text
  ok    空白はハイフンに
  ok    空のテキスト
成功 2 件、失敗 0 件
~~~

`caiman test` はフォルダー内のテストファイルをすべて実行し、`caiman test file.cai` は 1 つだけ実行します。`check` が失敗すると両側の値が表示されます。

~~~caiman
test "価格"
    let price = 3 * 4
    check price == 13
end
~~~

~~~text
  FAIL  価格
main_test.cai:3:17 - 実行エラー
check 失敗
  左: 12
  右: 13
  3 |     check price == 13
    |                 ^
成功 0 件、失敗 1 件
~~~

普段の実行では `test` ブロックは飛ばされます。

作業に役立つコマンドがあと 2 つあります。

~~~sh
caiman check main.cai
caiman fmt --write main.cai
~~~

`check` は実行せずに誤りを探します。`fmt` は字下げをそろえ、行末の空白を消します。ほかは変えません。

<a id="ch20"></a>

## 20 · 知っておくとよいこと

~~~caiman
random.seed(7)
print(random.int(1, 6), random.pick(["a", "b"]), random.shuffle([1, 2, 3]))
print(time.text(), time.date().weekday)
~~~

- `random.seed` を使うと乱数が毎回同じになります。テストに便利です。
- 数値の精度は約 16 桁です。整数は 9007199254740991 まで正確です。
- `sort` は、等しい要素の順番を保ちます。
- Caiman は一度に 1 つの処理だけを行います。スレッドと `async` はありません。
- パッケージマネージャーはまだありません。コードは `.cai` ファイルで分け、ほかのツールは `system.run` で呼び出してください。
- プレイグラウンドでは、ファイル、ほかのプログラム、ネットワークは使えません。`serve` はサンプルのリクエスト 1 件に答えます。
- プログラムはあなたの権限で動きます。信頼できるコードだけを実行してください。

<a id="ref"></a>

## 関数一覧

`= 値` が付いた引数は省略できます。`->` の後は返ってくるものです。

### 関数

| 書き方 | 働き |
|---|---|
| `print(value, ...)` | 値の間に空白を入れて表示し、改行します。`print()` は空行です。 |
| `ask(prompt = "") -> text` | 案内を表示して 1 行読みます。入力がもうなければエラーです。 |
| `number(value) -> number` | 文字列を数値に変えます。数値でなければエラーです。 |
| `text(value) -> text` | どんな値も文字列に変えます。 |
| `typeof(value) -> text` | "number"、"text"、"bool"、"null"、"list"、"map"、"range"、"fun"、または kind の名前です。 |
| `count(value) -> number` | 文字、要素、キーの数です。 |
| `write(value)` | 改行せずに出力します。 |
| `warn(value)` | エラー出力に 1 行書きます。 |
| `exit(code = 0)` | プログラムをすぐに終えます。 |
| `list(value) -> list` | 範囲、文字列、マップのキーからリストを作るか、リストをコピーします。 |
| `min(a, b, ...) -> value` | 最小の値です。リスト 1 つでも使えます。 |
| `max(a, b, ...) -> value` | 最大の値です。リスト 1 つでも使えます。 |
| `args -> list` | コマンドラインでファイル名の後に書いた言葉です。 |
| `env(name) -> text` | 環境変数です。なければ null です。 |
| `readall() -> text` | 標準入力の内容すべてです。 |
| `reply(status, body = null, headers = {}) -> reply` | `serve` のルートで、状態コードやヘッダーを指定して返します。 |

### 数値のメソッド

| 書き方 | 働き |
|---|---|
| `round(places = 0) -> number` | 四捨五入します。0.5 は 0 から遠い方へ丸めます。 |
| `floor() -> number` | 切り捨てです。 |
| `ceil() -> number` | 切り上げです。 |
| `abs() -> number` | 絶対値です。 |
| `sqrt() -> number` | 平方根です。 |
| `whole() -> bool` | 整数かどうかを返します。 |
| `clamp(low, high) -> number` | 値を 2 つの限界の間に収めます。 |
| `fixed(places) -> text` | 小数の桁数をそろえた文字列です。 |
| `commas(places = as needed) -> text` | 3 桁ごとにコンマを入れた文字列です。 |
| `char() -> text` | その番号の文字です。 |

### 文字列のメソッド

| 書き方 | 働き |
|---|---|
| `upper() -> text` | 大文字にします。 |
| `lower() -> text` | 小文字にします。 |
| `trim() -> text` | 両端の空白を取ります。 |
| `split(separator = spaces) -> list` | 区切って文字列のリストにします。 |
| `lines() -> list` | 行のリストです。 |
| `chars() -> list` | 文字のリストです。 |
| `has(text) -> bool` | その文字列を含みますか。 |
| `starts(text) -> bool` | その文字列で始まりますか。 |
| `ends(text) -> bool` | その文字列で終わりますか。 |
| `index(text) -> number` | 最初に現れる位置です。なければ null です。 |
| `count(text) -> number` | 何回現れるかを数えます。 |
| `replace(old, new) -> text` | すべての `old` を `new` に変えます。 |
| `repeat(times) -> text` | 文字列を繰り返してつなげます。 |
| `reverse() -> text` | 逆順にします。 |
| `padleft(width, fill = " ") -> text` | 幅に合わせて左側を埋めます。 |
| `padright(width, fill = " ") -> text` | 幅に合わせて右側を埋めます。 |
| `code() -> number` | 最初の文字の番号です。 |

### リストと範囲のメソッド

| 書き方 | 働き |
|---|---|
| `add(value, ...)` | 末尾に追加します。 |
| `insert(index, value)` | その位置の前に入れます。 |
| `remove(index) -> value` | その位置の要素を取り出します。 |
| `pop() -> value` | 最後の要素を取り出します。 |
| `shift() -> value` | 最初の要素を取り出します。 |
| `drop(value) -> bool` | 同じ値を 1 つ消し、あったかどうかを返します。 |
| `clear()` | すべて消します。 |
| `first() -> value` | 最初の要素です。空なら null です。 |
| `last() -> value` | 最後の要素です。空なら null です。 |
| `has(value) -> bool` | リストにありますか。`value in list` と同じです。 |
| `index(value) -> number` | 最初に現れる位置です。なければ null です。 |
| `copy() -> list` | 同じ要素を持つ別のリストです。 |
| `reverse() -> list` | 逆順の新しいリストです。 |
| `map(fun) -> list` | 各要素に関数を適用した結果です。 |
| `keep(test) -> list` | 条件が真の要素だけを残します。 |
| `find(test) -> value` | 条件に合う最初の要素です。なければ null です。 |
| `any(test) -> bool` | 1 つでも条件に合いますか。 |
| `all(test) -> bool` | すべて条件に合いますか。 |
| `count(value or test) -> number` | 等しい、または条件に合う要素の数です。 |
| `fold(start, fun) -> value` | 要素を 1 つにまとめます: `fun(result, item)`。 |
| `sum() -> number` | 数値をすべて足します。 |
| `sort(key = the item) -> list` | 並べ替えた新しいリストです。key 関数は比較する値を返します。 |
| `min() -> value` | 最小の要素です。 |
| `max() -> value` | 最大の要素です。 |
| `join(separator = "") -> text` | 要素をつなげて 1 つの文字列にします。 |
| `unique() -> list` | 同じ値は 1 つだけ残します。 |
| `group(key) -> map` | キーごとに要素のリストを持つマップです。 |
| `zip(other) -> list` | 同じ位置の要素を組にします。 |
| `flat() -> list` | 内側のリストを 1 段ほどきます。 |

### マップのメソッド

| 書き方 | 働き |
|---|---|
| `keys() -> list` | 追加した順のキーのリストです。 |
| `values() -> list` | 値のリストです。 |
| `pairs() -> list` | `[key, value]` のリストです。 |
| `has(key) -> bool` | そのキーがありますか。`key in map` と同じです。 |
| `get(key, default = null) -> value` | 値です。キーがなければ default です。 |
| `remove(key) -> value` | キーを消して、その値を返します。 |
| `clear()` | すべて消します。 |
| `copy() -> map` | 同じ内容の別のマップです。 |

### `math` モジュール

| 書き方 | 働き |
|---|---|
| `math.sin(x)`, `math.cos(x)`, `math.tan(x)` | 角度はラジアンです。 |
| `math.asin(x)`, `math.acos(x)`, `math.atan(x)`, `math.atan2(y, x)` | 逆関数です。 |
| `math.exp(x)`, `math.log(x)`, `math.log2(x)`, `math.log10(x)` | e の累乗と対数です。 |
| `math.hypot(x, y)` | 直角三角形の斜辺の長さです。 |
| `math.pi`, `math.e` | 定数です。 |

### `random` モジュール

| 書き方 | 働き |
|---|---|
| `random.number() -> number` | 0 以上 1 未満の数です。 |
| `random.int(low, high) -> number` | 両端を含む整数です。 |
| `random.pick(list) -> value` | 要素を 1 つ選びます。 |
| `random.shuffle(list) -> list` | 混ぜた新しいリストです。 |
| `random.seed(number)` | 毎回同じ並びになります。 |

### `time` モジュール

| 書き方 | 働き |
|---|---|
| `time.now() -> number` | 1970 年からの秒数です。 |
| `time.clock() -> number` | かかった時間を測るための秒数です。 |
| `time.text(seconds = now) -> text` | `2026-01-31 09:30:00` のような現地の日時です。 |
| `time.date(seconds = now) -> map` | `year`、`month`、`day`、`hour`、`minute`、`second`、`weekday`（1 が月曜日）。 |
| `time.sleep(seconds)` | 待ちます。 |

### `json` モジュール

| 書き方 | 働き |
|---|---|
| `json.parse(text) -> value` | JSON を読みます。 |
| `json.text(value, pretty = false) -> text` | JSON を作ります。`true` で改行と字下げを付けます。 |

### `bit` モジュール

| 書き方 | 働き |
|---|---|
| `bit.and(a, b)`, `bit.or(a, b)`, `bit.xor(a, b)`, `bit.not(a)` | 32 ビット整数で計算します。 |
| `bit.left(a, places)`, `bit.right(a, places)` | ビットをずらします。 |

### `file` モジュール

| 書き方 | 働き |
|---|---|
| `file.read(path) -> text` | UTF-8 のファイル全体です。 |
| `file.write(path, text)`, `file.append(path, text)` | ファイルを書き換えるか、末尾に追加します。 |
| `file.exists(path)`, `file.isfolder(path) -> bool` | ありますか。フォルダーですか。 |
| `file.size(path) -> number` | バイト数です。 |
| `file.list(path) -> list` | フォルダー内の名前を並べたリストです。 |
| `file.folder(path)` | フォルダーと、その上のフォルダーを作ります。 |
| `file.remove(path)` | ファイルか空のフォルダーを消します。 |

### `http` モジュール

| 書き方 | 働き |
|---|---|
| `http.get(url, options = {}) -> map` | `{status, headers, body}` を返します。オプションは `headers` と秒単位の `timeout` です。 |
| `http.post(url, body, options = {}) -> map` | 文字列を送ります。マップとリストは JSON で送ります。 |
| `http.request(method, url, options = {}) -> map` | ほかのメソッドに使います。本文は `body` オプションに入れます。 |

### `system` モジュール

| 書き方 | 働き |
|---|---|
| `system.run(command, input = "") -> map` | 文字列のリストで書いたプログラムを実行し、`{code, out, err}` を返します。 |

<a id="two"></a>

## Caiman 2 からの移行

Caiman 3 は、C で書かれた専用の実行環境を持つ新しい言語です。Caiman 2 のプログラムはそのままでは動きません。Caiman 2.2 は引き続き [GitHub](https://github.com/choterry77777-ux/caiman/releases/tag/v2.2.0) から入手できます。

| Caiman 2 | Caiman 3 |
|---|---|
| `// メモ`、`# メモ` | `-- メモ` |
| `x = 1` で名前を作る | `let x = 1` |
| `input("名前? ")` | `ask("名前? ")` |
| `:` と字下げのブロック | `end` で閉じるブロック、1 行なら `=>` |
| `add(a, b) = a + b` | `fun add(a, b) => a + b` |
| `return x` | `give x` |
| `when a:` … `else:` | `when a` … `else` … `end` |
| `pick n:` と `>= 90: "A"` | `pick n` と `>= 90 => "A"`、`end` |
| `each xs as x where c: value` | `each xs as x where c => value` |
| `repeat until done:` | `until done` |
| `break`、`continue` | `stop`、`skip` |
| `class Dog:`、`init(x):`、`this.x` | `kind Dog(x)`、`my.x` |
| `throw ValueError("x")` | `fail "x"` |
| `try:` … `catch (E as e):` | `try` … `rescue e` … `end` |
| `assert c` | `check c` |
| `f"{x}"`、`"a" + string(x)` | `"{x}"` |
| `floorDiv(a, b)`、`a ** b` | `a div b`、`a ^ b` |
| `GET "/x":` … `listen(8080)` | `serve 8080` の中の `GET "/x"` … `end` |
| `import "tools.cai"` | `use "tools.cai" as tools` |

Caiman 2 で Python が提供していた機能はなくなりました。Python のパッケージと標準ライブラリ、`async` とジェネレーター、デコレーター、タプルと集合、デバッガー、SQLite です。
