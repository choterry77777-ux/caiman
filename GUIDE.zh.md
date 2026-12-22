# Caiman 3 指南

Caiman 是一门小巧的语言，用来编写脚本、命令行工具和 Web 服务。只要用任何语言写过一点代码，半天就能读完本指南。如果是第一次编程，请从第 1 章开始，亲手输入每个示例。

所有示例都用 Caiman 3.0.0 运行过，下方的方框就是实际输出。

[English](GUIDE.en.md) · [한국어](GUIDE.ko.md) · [日本語](GUIDE.ja.md) · [Русский](GUIDE.ru.md)

<a id="contents"></a>

## 目录

- [Caiman 一览](#quick)
- [01 · 第一个程序](#ch01)
- [02 · 值和名字](#ch02)
- [03 · 文本](#ch03)
- [04 · 数字和输入](#ch04)
- [05 · 条件](#ch05)
- [06 · 用 pick 选择](#ch06)
- [07 · 重复](#ch07)
- [08 · 列表](#ch08)
- [09 · 生成列表](#ch09)
- [10 · 映射](#ch10)
- [11 · 函数](#ch11)
- [12 · 自定义种类](#ch12)
- [13 · 处理失败](#ch13)
- [14 · 文件和 JSON](#ch14)
- [15 · 拆分成多个文件](#ch15)
- [16 · 命令行程序](#ch16)
- [17 · Web 服务](#ch17)
- [18 · 调用其他服务](#ch18)
- [19 · 测试和整理](#ch19)
- [20 · 需要知道的事](#ch20)
- [函数列表](#ref)
- [从 Caiman 2 迁移](#two)

<a id="quick"></a>

## Caiman 一览

~~~caiman
-- 购物车里的商品
let cart = [
    {name: "钢笔", price: 3, qty: 4},
    {name: "书", price: 20, qty: 1},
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
print("合计: {total + shipping}")
~~~

~~~text
钢笔: 12
书: 20
合计: 34
~~~

`let` 用来创建名字。代码块另起一行开始，以 `end` 结束。一行就能写完的内容放在 `=>` 后面。双引号中的 `{...}` 会换成对应的值。

| 想做的事 | 写法 |
|---|---|
| 注释 | `-- 备注` |
| 输出 | `print("你好", 1 + 2)` |
| 创建，再修改 | `let x = 1`，`x = 2` |
| 不变的值 | `const LIMIT = 10` |
| 在文本中放入值 | `"合计：{x}"` |
| 真、假、无值 | `true`、`false`、`null` |
| 并且、或者、取反 | `a && b`、`a \|\| b`、`!a` |
| 整除、余数、乘方 | `7 div 2`、`7 % 2`、`2 ^ 10` |
| 为 `null` 时改用别的值 | `name ?? "访客"` |
| 二选一 | `ok ? "是" : "否"` |
| 按条件执行 | `when x > 0` … `else` … `end` |
| 多选一 | `pick x` … `end` |
| 遍历列表 | `each items as item` … `end` |
| 按次数重复 | `repeat 5 as i` … `end` |
| 范围 | `1..5`、`0..<5`、`0..10 by 2` |
| 函数 | `fun add(a, b) => a + b` |
| 没有名字的函数 | `x => x * 2` |
| 返回结果 | `give value` |
| 自定义种类 | `kind Dog(name)` … `end` |
| 报告和处理失败 | `fail "原因"`，`try` … `rescue err` … `end` |
| 使用另一个文件 | `use "tools.cai" as tools` |
| Web 服务 | `serve 8080` … `end` |

<a id="ch01"></a>

## 01 · 第一个程序

最快的办法是打开[在线编辑器](https://caiman.cholab.kr/zh/play/)，无需安装，直接在浏览器里运行 Caiman。

在 Mac 上安装：

~~~sh
curl -fLO https://caiman.cholab.kr/files/caiman-3.0.0-macos.zip
unzip caiman-3.0.0-macos.zip
cd caiman-3.0.0
./caiman examples/hello.cai
~~~

在 Linux 上，请下载 `caiman-3.0.0-linux-x64.tar.gz` 或 `caiman-3.0.0-linux-arm64.tar.gz`，再用 `tar xzf` 解压。在 Windows 上，请在 WSL 的 Linux 中使用。Caiman 只有一个可执行文件，不需要安装其他东西。把它复制到 `/usr/local/bin` 等 `PATH` 中的文件夹，就能在任何位置用 `caiman` 运行。

把下面的内容保存为 `hello.cai`，然后运行 `caiman hello.cai`：

~~~caiman
print("你好，Caiman！")
~~~

~~~text
你好，Caiman！
~~~

想逐行尝试，可以不带文件直接运行 `caiman`。它会立即显示每一行的值。按 Ctrl+D 退出。

在 VS Code 中，通过 **扩展 → … → 从 VSIX 安装** 安装扩展。打开 `.cai` 文件，按 ⌘⌥R（Linux 上为 Ctrl+Alt+R）运行。输入时，有错误的地方会出现下划线。

消息会随系统语言显示为中文、英文、韩文、日文或俄文。要自己选择，请加上 `--lang zh`，或设置环境变量 `CAIMAN_LANG=zh`。

<a id="ch02"></a>

## 02 · 值和名字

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

`let` 创建名字，`=` 修改它的值。不应改变的值请用 `const`。`print` 输出时在各个值之间加一个空格。`+=`、`-=`、`*=`、`/=`、`%=` 直接在当前值上计算。

只有 `let` 能创建名字，所以写错名字时，程序还没开始运行就会得到提示：

~~~caiman
let count_of_apples = 3
count_of_aples = 5
~~~

~~~text
main.cai:2:1 - 语法错误
`count_of_aples` 尚未定义。你想写的是 `count_of_apples` 吗？
  2 | count_of_aples = 5
    | ^
~~~

基本的值有数字、文本、`true`、`false` 和 `null`。`null` 表示没有值。`typeof(x)` 告诉你 `x` 是什么。

名字只在创建它的代码块里有效，过了 `end` 就消失。名字可以用中文，例如 `let 价格 = 3`。

一个 `let` 可以拆开列表或映射。写成 `[first, ...others]` 时，剩下的元素会收集成列表。在 `=` 两边都写列表，就能交换值：

~~~caiman
let [first, second] = ["金", "银"]
let {city, zip} = {city: "Seoul", zip: "04524", country: "KR"}
print(first, second, city, zip)

[first, second] = [second, first]
print(first, second)

let [head, ...others] = [1, 2, 3]
print(head, others)
~~~

~~~text
金 银 Seoul 04524
银 金
1 [2, 3]
~~~

注释从 `--` 开始，到行尾结束。如果下一行以 `.`、`&&`、`||`、`??`、`?` 或 `:` 开头，它就接在上一行后面。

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

## 03 · 文本

~~~caiman
let item = "茶"
let price = 4.5
print("{item}: {price * 2}")
print('C:\new\{folder}')
print("第一行\n第二行")

let letter = """
    亲爱的{item}爱好者：
      这里保留两个空格。
    """
print(letter)
~~~

~~~text
茶: 9
C:\new\{folder}
第一行
第二行
亲爱的茶爱好者：
  这里保留两个空格。
~~~

- 双引号：`{...}` 放入值，`\n` 换行。要写符号本身，请用 `\"`、`\\`、`\{`。
- 单引号：内容与输入的完全一致。
- 三个双引号：可以写多行。每一行都会去掉与结束引号相同的缩进。

`+` 连接两段文本，但不能连接文本和数字。这时请写成 `"{n} 个"`。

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

第一个字符的位置是 0，`-1` 是最后一个字符。`4..8` 这样的范围会截取一段，包含两端。方法不会改变原来的文本，而是返回新的文本。全部方法见[函数列表](#ref)。

<a id="ch04"></a>

## 04 · 数字和输入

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

`/` 总是精确相除。`div` 得到向下取整的商，`%` 得到余数。`^` 是乘方。数字只有一种，精度约 16 位，所以 `0.1 + 0.2` 会有极小的误差。用于计算时用 `.round(2)`，用于显示时用 `.fixed(2)` 来控制位数。

`ask` 读取一行输入并返回文本。要用来计算，请用 `number` 转换：

~~~caiman
let celsius = number(ask("°C? "))
print("{celsius} °C = {(celsius * 9 / 5 + 32).fixed(1)} °F")
~~~

~~~text
°C? 12.5
12.5 °C = 54.5 °F
~~~

~~~caiman
let name = ask("你叫什么名字？ ")
print("很高兴认识你，{name}！")
~~~

~~~text
你叫什么名字？ 小米
很高兴认识你，小米！
~~~

**试一试。** 输入单价和数量，输出带千位逗号的合计。

<a id="ch05"></a>

## 05 · 条件

~~~caiman
let hour = 15

when hour < 12
    print("早上好")
else when hour < 18
    print("下午好")
else
    print("晚上好")
end

when hour == 15 => print("下午茶时间")
~~~

~~~text
下午好
下午茶时间
~~~

只执行第一个条件为真的 `when`，其余的都会跳过。`else` 可以省略。

~~~caiman
let age = 20
let member = false
print(age >= 18 && !member)
print(age < 13 || age > 64)
print(3 in [1, 2, 3], "z" !in "abc")
print(age >= 18 ? "成人" : "儿童")

let nickname = null
print(nickname ?? "访客")
~~~

~~~text
true
false
true true
成人
访客
~~~

用 `==`、`!=`、`<`、`<=`、`>`、`>=` 比较。`in` 检查某个值是否在列表、映射、范围或文本中，`!in` 相反。只有当 `a` 为 `null` 时，`a ?? b` 才得到 `b`。

条件必须是 `true` 或 `false`。Caiman 不会去猜空列表或 0 算不算假：

~~~caiman
let items = []
when items => print("不为空")
~~~

~~~text
main.cai:2:6 - 运行错误
条件必须是 true 或 false，而它是列表。请进行比较，例如 `x != null` 或 `count(x) > 0`。
  2 | when items => print("不为空")
    |      ^
~~~

这里应该写 `count(items) > 0`。

<a id="ch06"></a>

## 06 · 用 pick 选择

`pick` 把一个值依次与多种情况比较，采用第一个符合的。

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
    "sat", "sun" => print("周末")
    else
        print("工作日")
        print("九点见")
    end
end
~~~

~~~text
S A B C
周末
~~~

情况可以是一个值、用逗号分隔的多个值、`>= 90` 这样的比较、范围、`in 列表` 或 `is 种类`。`pick` 可以像 `grade` 那样返回值，也可以只执行代码。用来返回值的 `pick` 必须写 `else`，这样总会有结果。

省略要比较的值，就可以直接列出完整的条件：

~~~caiman
let temperature = 31
let windy = true
let advice = pick
    temperature > 30 && windy => "放风筝"
    temperature > 30 => "游泳"
    else => "看书"
end
print(advice)
~~~

~~~text
放风筝
~~~

<a id="ch07"></a>

## 07 · 重复

~~~caiman
each ["红", "绿"] as color, i
    print(i, color)
end

each 1..5 as n => write("{n} ")
print("")
each 10..0 by -5 as n => print(n)

repeat 3 => write("*")
print("")
~~~

~~~text
0 红
1 绿
1 2 3 4 5 
10
5
0
***
~~~

`each` 依次访问列表、映射、范围和文本。`as` 后面的第二个名字是从 0 开始的位置。`1..5` 包含 5，`1..<5` 到 5 之前为止。用 `by` 改变间隔，倒着数时用负数。

`repeat 5` 重复五次。`repeat 5 as i` 还会从 0 数到 4。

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

`while` 在条件为真时一直重复，`until` 重复到条件为真为止。`stop` 离开循环，`skip` 进入下一轮。

**试一试。** 输出 1 到 30，但把 3 的倍数换成 `fizz`。

<a id="ch08"></a>

## 08 · 列表

~~~caiman
let trees = ["橡树", "松树"]
trees.add("白桦")
print(count(trees), trees[0], trees[-1])
trees[1] = "枫树"
trees.insert(0, "榆树")
print(trees)
print(trees.remove(0), trees.pop())
print(trees)

let n = [10, 20, 30, 40, 50]
print(n[1..3], n[..<2], n[3..], n[-2..])
print([0, ...n, 60], 20 in n, n.index(30))
~~~

~~~text
3 橡树 白桦
["榆树", "橡树", "枫树", "白桦"]
榆树 白桦
["橡树", "枫树"]
[20, 30, 40] [10, 20] [40, 50] [40, 50]
[0, 10, 20, 30, 40, 50, 60] true 2
~~~

`add`、`insert`、`remove`、`pop`、`shift`、`drop` 和 `clear` 会改变列表本身。其他方法不改变它，而是返回新的列表。读取列表之外的位置会出错，除非写上替代的值：`trees[9] ?? "无"`。范围超出列表时，只返回已有的部分。

`...` 把一个列表的元素展开到另一个列表里。

名字并不装着列表，而是指向它。因此两个名字可能共用同一个列表：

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

## 09 · 生成列表

把 `each` 用 `=>` 写成一行，就得到由结果组成的列表。`where` 只留下需要的元素。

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

`p => p.score` 是一个没有名字的小函数。许多列表方法都接受这样的函数：

- `map` 转换每个元素，`keep` 筛选元素。
- `sort` 按函数返回的值排序。倒序时用 `-x`。
- `group` 按键把元素归类成映射。
- `find`、`any`、`all` 和 `count` 查找或计数。
- `fold` 把所有元素合并成一个值。

有两个参数的函数还会得到位置：`items.map((item, i) => ...)`。

<a id="ch10"></a>

## 10 · 映射

映射按键保存值。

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

键是普通名字时写 `map.key`，其他的键或存放在变量里的键写 `map["键"]`。没有的键得到 `null`。映射会记住添加键的顺序。变量名与键相同时，`{name: name}` 可以简写成 `{name}`。

统计单词只要几行：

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

列表里装的是映射时，`each` 可以直接把需要的键取成名字：

~~~caiman
let cart = [{name: "钢笔", price: 3, qty: 4}, {name: "杯子", price: 7, qty: 1}]
each cart as {name, price, qty} => print(name, price * qty)
~~~

~~~text
钢笔 12
杯子 7
~~~

`?.` 遇到 `null` 时会停下，而不会出错：

~~~caiman
let user = {name: "Ada", address: null}
print(user.address?.city)
print(user.address?.city ?? "未知")
~~~

~~~text
null
未知
~~~

<a id="ch11"></a>

## 11 · 函数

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

短函数用 `=>` 书写。较长的函数以 `end` 结束，用 `give` 返回结果。没有 `give` 时结果是 `null`。参数可以有默认值，`...values` 把剩下的值收集成列表。

文件最外层的函数可以按任意顺序互相调用。写在函数里面的函数必须先定义再使用。

函数也是值，可以保存、传递和返回。函数会记住它外面的名字：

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

## 12 · 自定义种类

`kind` 描述一类带有数据和方法的对象。

~~~caiman
kind Account(owner, balance = 0)
    let history = []

    fun deposit(amount)
        check amount > 0, "金额必须大于零"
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

参数会成为字段，用 `let` 可以再添加字段。在方法里，`my` 就是这个对象。定义了 `text()` 之后，`print` 会用它来显示对象。条件为假时，`check` 会报错并停止。

用 `from` 可以继承另一个种类。`base` 调用被替换之前的方法：

~~~caiman
kind Animal(name)
    let sound = "..."
    fun speak() => "{my.name}: {my.sound}"
end

kind Cat(name, color) from Animal(name)
    let sound = "喵"
    fun speak() => base.speak() + "!"
end

let pets = [Animal("小鱼"), Cat("咪咪", "grey")]
each pets as pet => print(pet.speak())
print(pets[1] is Animal, typeof(pets[1]))
~~~

~~~text
小鱼: ...
咪咪: 喵!
true Cat
~~~

对于 `Animal` 以及所有继承它的种类，`x is Animal` 都为真。

<a id="ch13"></a>

## 13 · 处理失败

`fail` 停止当前的工作并报告错误。用 `try` 和 `rescue` 来处理。

~~~caiman
fun half(value)
    let n = number(value)
    when n % 2 != 0 => fail "是奇数：{n}"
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
[fail] 是奇数：7
[value] 无法把 "abc" 转换为数字。
0
~~~

错误带有 `message`、`kind`、`line`、`file` 和 `value`。`try x else y` 是简短写法：`x` 失败时得到 `y`。也可以用 `fail {code: 7}` 传递映射，再从 `err.value` 取出。

无论有没有出错，甚至在 `give` 之后，`always` 都会执行：

~~~caiman
fun work()
    try
        print("工作中")
        give "完成"
    always
        print("清理中")
    end
end
print(work())
~~~

~~~text
工作中
清理中
完成
~~~

没有处理的错误会结束程序。消息会显示出错的位置，以及到达那里的调用过程：

~~~caiman
fun price_of(item) => item.price * 2

let items = [{price: 3}, {prise: 4}]
each items as item => print(price_of(item))
~~~

~~~text
6
main.cai:1:34 - 运行错误
`*` 需要两个数字，但得到null和数字。
  1 | fun price_of(item) => item.price * 2
    |                                  ^
  在 price_of 中 · 由 main.cai 第 4 行调用
~~~

第二个元素的键写错了，所以 `item.price` 是 `null`。

<a id="ch14"></a>

## 14 · 文件和 JSON

~~~caiman
file.folder("notes")
file.write("notes/today.txt", "买牛奶\n")
file.append("notes/today.txt", "给家里打电话\n")

each file.read("notes/today.txt").lines() as line, i
    print(i + 1, line)
end
print(file.list("notes"), file.exists("notes/none.txt"))
~~~

~~~text
1 买牛奶
2 给家里打电话
["today.txt"] false
~~~

路径从运行程序时所在的文件夹算起。文件以 UTF-8 读写。文件不存在或无法打开时，`file.read` 会失败，可能出现这种情况的地方请用 `try`。

`json.text` 把映射、列表、文本、数字、`true`、`false` 和 `null` 转换为 JSON，`json.parse` 再把它读回来：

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

## 15 · 拆分成多个文件

把要共用的函数放进单独的文件，例如 `shapes.cai`：

~~~caiman
const UNIT = "cm"
fun area(w, h) => _round(w * h)
fun _round(n) => n.round(1)
~~~

用 `use` 载入：

~~~caiman
use "shapes.cai" as shapes

print(shapes.area(3, 4.05), shapes.UNIT)
~~~

~~~text
12.1 cm
~~~

路径从写有 `use` 的文件所在的位置算起。即使被多个文件使用，每个文件也只运行一次。以 `_` 开头的名字在外部不可见。

<a id="ch16"></a>

## 16 · 命令行程序

~~~caiman
-- top.cai: 文件中最常见的单词
when count(args) == 0
    warn("用法: caiman top.cai FILE [N]")
    exit(2)
end
let limit = number(args[1] ?? 3)

let words = file.read(args[0]).lower().split()
let groups = words.group(w => w)
each groups.keys().sort(w => -count(groups[w]))[..<limit] as word
    print(word, count(groups[word]))
end
~~~

用 `caiman top.cai words.txt 5` 运行。`args` 保存文件名后面的各个参数。`warn` 写到错误输出，不会与结果混在一起。`exit(2)` 结束程序，并告诉 shell 出了问题。

`readall()` 读取通过管道传入的全部内容：`cat words.txt | caiman count.cai`。`env("HOME")` 读取环境变量。

`system.run` 启动另一个程序。命令写成列表，所以文件名里有空格或引号也没关系：

~~~caiman
let result = system.run(["git", "status", "--short"])
when result.code != 0 => fail result.err
print(result.out.lines().map(line => line[3..]))
~~~

想直接用文件名运行脚本，请把第一行写成 `#!/usr/bin/env caiman`，再执行 `chmod +x`。

<a id="ch17"></a>

## 17 · Web 服务

~~~caiman
let notes = ["给花浇水"]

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

运行这个文件，然后打开 `http://127.0.0.1:8080/notes`。在另一个终端里可以发送一条备忘：

~~~sh
curl -H 'Content-Type: application/json' -d '{"note": "打电话"}' http://127.0.0.1:8080/notes
~~~

- 路由由方法、路径和内容组成。第一个符合的路由负责回答。
- `:id` 匹配路径中的一段，存入 `req.params.id`。以 `*` 结尾的路径匹配后面的全部内容，存入 `req.params.rest`。
- `req` 带有 `method`、`path`、`params`、`query`、`headers` 和 `body`。JSON 正文会变成映射或列表。
- 映射和列表以 JSON 发送。文本以纯文本发送；以 `<!doctype html` 或 `<html` 开头时以 HTML 发送。`null` 发送状态码 204 的空响应。
- `reply(状态码, 正文, 标头)` 设置状态码和标头。

路由里出错时，访问者只会看到状态码 500 和 `internal error`。详细内容显示在你的终端里。

这个服务只接受来自本机的连接。要接受其他电脑的连接，请写 `serve 8080, "0.0.0.0"`；对互联网开放时，请在前面放一个支持 HTTPS 的 Web 服务器。请求是逐个处理的，所以每个路由都应尽快完成。

<a id="ch18"></a>

## 18 · 调用其他服务

~~~caiman
let res = http.get("https://api.github.com/repos/choterry77777-ux/caiman", {timeout: 10})
when res.status == 200
    let repo = json.parse(res.body)
    print(repo.full_name, repo.default_branch)
else
    warn("HTTP {res.status}")
end

http.post("http://127.0.0.1:8080/notes", {note: "来自 Caiman"})
~~~

`http.get` 返回带有 `status`、`headers` 和 `body` 的映射。404 这样的状态码也是正常的响应，只有完全得不到响应时才会出错。标头名称都是小写。`http` 使用 macOS 和大多数 Linux 自带的 `curl`。

<a id="ch19"></a>

## 19 · 测试和整理

测试可以写在代码旁边，也可以写在 `something_test.cai` 这样的文件里：

~~~caiman
fun slug(title) => title.trim().lower().split().join("-")

test "空格变成连字符"
    check slug("Hello Big World") == "hello-big-world"
    check slug("  A  B ") == "a-b"
end

test "空文本"
    check slug("") == ""
end
~~~

~~~text
  ok    空格变成连字符
  ok    空文本
通过 2 个，失败 0 个
~~~

`caiman test` 运行文件夹中的所有测试文件，`caiman test file.cai` 只运行一个。`check` 失败时会显示两边的值：

~~~caiman
test "价格"
    let price = 3 * 4
    check price == 13
end
~~~

~~~text
  FAIL  价格
main_test.cai:3:17 - 运行错误
check 失败
  左边：12
  右边：13
  3 |     check price == 13
    |                 ^
通过 0 个，失败 1 个
~~~

平时运行程序时会跳过 `test` 块。

还有两个有用的命令：

~~~sh
caiman check main.cai
caiman fmt --write main.cai
~~~

`check` 不运行程序，只查找错误。`fmt` 整理缩进并删除行尾的空格，不改动其他内容。

<a id="ch20"></a>

## 20 · 需要知道的事

~~~caiman
random.seed(7)
print(random.int(1, 6), random.pick(["a", "b"]), random.shuffle([1, 2, 3]))
print(time.text(), time.date().weekday)
~~~

- 使用 `random.seed` 后，每次得到的随机值都相同，便于测试。
- 数字的精度约为 16 位。整数在 9007199254740991 以内是精确的。
- `sort` 会保持相等元素的原有顺序。
- Caiman 一次只做一件事，没有线程，也没有 `async`。
- 目前还没有包管理器。请用 `.cai` 文件共享代码，用 `system.run` 调用其他工具。
- 在线编辑器不能访问文件、其他程序和网络。`serve` 会回答一个示例请求。
- 程序以你的权限运行。请只运行可信的代码。

<a id="ref"></a>

## 函数列表

带有 `= 值` 的参数可以省略。`->` 后面是返回的内容。

### 函数

| 写法 | 作用 |
|---|---|
| `print(value, ...)` | 显示各个值，中间加一个空格，然后换行。`print()` 输出空行。 |
| `ask(prompt = "") -> text` | 显示提示并读取一行。没有更多输入时出错。 |
| `number(value) -> number` | 把文本转换为数字。不是数字时出错。 |
| `text(value) -> text` | 把任何值转换为文本。 |
| `typeof(value) -> text` | "number"、"text"、"bool"、"null"、"list"、"map"、"range"、"fun" 或 kind 的名字。 |
| `count(value) -> number` | 字符、元素或键的数量。 |
| `write(value)` | 输出但不换行。 |
| `warn(value)` | 向错误输出写一行。 |
| `exit(code = 0)` | 立即结束程序。 |
| `list(value) -> list` | 由范围、文本或映射的键创建列表，或复制列表。 |
| `min(a, b, ...) -> value` | 最小值。也可以传入一个列表。 |
| `max(a, b, ...) -> value` | 最大值。也可以传入一个列表。 |
| `args -> list` | 命令行中文件名后面的参数。 |
| `env(name) -> text` | 环境变量，没有则为 null。 |
| `readall() -> text` | 标准输入的全部内容。 |
| `reply(status, body = null, headers = {}) -> reply` | 在 `serve` 路由中返回指定状态码或标头的响应。 |

### 数字的方法

| 写法 | 作用 |
|---|---|
| `round(places = 0) -> number` | 四舍五入，0.5 向远离零的方向取整。 |
| `floor() -> number` | 向下取整。 |
| `ceil() -> number` | 向上取整。 |
| `abs() -> number` | 绝对值。 |
| `sqrt() -> number` | 平方根。 |
| `whole() -> bool` | 是否为整数。 |
| `clamp(low, high) -> number` | 把值限制在两个界限之间。 |
| `fixed(places) -> text` | 小数位数固定的文本。 |
| `commas(places = as needed) -> text` | 带千位分隔逗号的文本。 |
| `char() -> text` | 该编码对应的字符。 |

### 文本的方法

| 写法 | 作用 |
|---|---|
| `upper() -> text` | 转换为大写。 |
| `lower() -> text` | 转换为小写。 |
| `trim() -> text` | 去掉两端的空白。 |
| `split(separator = spaces) -> list` | 切分成文本列表。 |
| `lines() -> list` | 各行组成的列表。 |
| `chars() -> list` | 各字符组成的列表。 |
| `has(text) -> bool` | 是否包含该文本。 |
| `starts(text) -> bool` | 是否以该文本开头。 |
| `ends(text) -> bool` | 是否以该文本结尾。 |
| `index(text) -> number` | 首次出现的位置，没有则为 null。 |
| `count(text) -> number` | 出现的次数。 |
| `replace(old, new) -> text` | 把所有 `old` 换成 `new`。 |
| `repeat(times) -> text` | 把文本重复若干次。 |
| `reverse() -> text` | 反转。 |
| `padleft(width, fill = " ") -> text` | 在左侧填充到指定宽度。 |
| `padright(width, fill = " ") -> text` | 在右侧填充到指定宽度。 |
| `code() -> number` | 第一个字符的编码。 |

### 列表和范围的方法

| 写法 | 作用 |
|---|---|
| `add(value, ...)` | 添加到末尾。 |
| `insert(index, value)` | 插入到该位置之前。 |
| `remove(index) -> value` | 取出该位置的元素。 |
| `pop() -> value` | 取出最后一个元素。 |
| `shift() -> value` | 取出第一个元素。 |
| `drop(value) -> bool` | 删除第一个相等的元素，并返回是否找到。 |
| `clear()` | 全部清空。 |
| `first() -> value` | 第一个元素，为空则为 null。 |
| `last() -> value` | 最后一个元素，为空则为 null。 |
| `has(value) -> bool` | 是否在列表中，与 `value in list` 相同。 |
| `index(value) -> number` | 首次出现的位置，没有则为 null。 |
| `copy() -> list` | 元素相同的独立列表。 |
| `reverse() -> list` | 顺序相反的新列表。 |
| `map(fun) -> list` | 对每个元素调用函数的结果。 |
| `keep(test) -> list` | 只保留条件为真的元素。 |
| `find(test) -> value` | 第一个符合条件的元素，没有则为 null。 |
| `any(test) -> bool` | 是否至少有一个符合。 |
| `all(test) -> bool` | 是否全部符合。 |
| `count(value or test) -> number` | 相等或符合条件的元素数量。 |
| `fold(start, fun) -> value` | 把所有元素合并为一个值：`fun(result, item)`。 |
| `sum() -> number` | 所有数字之和。 |
| `sort(key = the item) -> list` | 排序后的新列表。key 函数返回用于比较的值。 |
| `min() -> value` | 最小的元素。 |
| `max() -> value` | 最大的元素。 |
| `join(separator = "") -> text` | 把所有元素连成一个文本。 |
| `unique() -> list` | 相同的值只保留一个。 |
| `group(key) -> map` | 从每个键到其元素列表的映射。 |
| `zip(other) -> list` | 把相同位置的元素配对。 |
| `flat() -> list` | 展开一层内部列表。 |

### 映射的方法

| 写法 | 作用 |
|---|---|
| `keys() -> list` | 按添加顺序排列的键列表。 |
| `values() -> list` | 值的列表。 |
| `pairs() -> list` | 由 `[key, value]` 组成的列表。 |
| `has(key) -> bool` | 是否有该键，与 `key in map` 相同。 |
| `get(key, default = null) -> value` | 该键的值；没有该键时返回 default。 |
| `remove(key) -> value` | 删除该键并返回它的值。 |
| `clear()` | 全部清空。 |
| `copy() -> map` | 内容相同的独立映射。 |

### `math` 模块

| 写法 | 作用 |
|---|---|
| `math.sin(x)`, `math.cos(x)`, `math.tan(x)` | 角度使用弧度。 |
| `math.asin(x)`, `math.acos(x)`, `math.atan(x)`, `math.atan2(y, x)` | 反函数。 |
| `math.exp(x)`, `math.log(x)`, `math.log2(x)`, `math.log10(x)` | e 的幂和对数。 |
| `math.hypot(x, y)` | 直角三角形的斜边长。 |
| `math.pi`, `math.e` | 常数。 |

### `random` 模块

| 写法 | 作用 |
|---|---|
| `random.number() -> number` | 大于等于 0 且小于 1 的数。 |
| `random.int(low, high) -> number` | 包含两端的整数。 |
| `random.pick(list) -> value` | 随机选一个元素。 |
| `random.shuffle(list) -> list` | 打乱后的新列表。 |
| `random.seed(number)` | 每次产生相同的序列。 |

### `time` 模块

| 写法 | 作用 |
|---|---|
| `time.now() -> number` | 自 1970 年起的秒数。 |
| `time.clock() -> number` | 用于测量耗时的秒数。 |
| `time.text(seconds = now) -> text` | 本地日期和时间，如 `2026-01-31 09:30:00`。 |
| `time.date(seconds = now) -> map` | `year`、`month`、`day`、`hour`、`minute`、`second`、`weekday`（1 为星期一）。 |
| `time.sleep(seconds)` | 等待。 |

### `json` 模块

| 写法 | 作用 |
|---|---|
| `json.parse(text) -> value` | 解析 JSON。 |
| `json.text(value, pretty = false) -> text` | 生成 JSON。`true` 时分行缩进。 |

### `bit` 模块

| 写法 | 作用 |
|---|---|
| `bit.and(a, b)`, `bit.or(a, b)`, `bit.xor(a, b)`, `bit.not(a)` | 按 32 位整数计算。 |
| `bit.left(a, places)`, `bit.right(a, places)` | 移位。 |

### `file` 模块

| 写法 | 作用 |
|---|---|
| `file.read(path) -> text` | 整个 UTF-8 文件。 |
| `file.write(path, text)`, `file.append(path, text)` | 覆盖文件，或追加到末尾。 |
| `file.exists(path)`, `file.isfolder(path) -> bool` | 是否存在，是否为文件夹。 |
| `file.size(path) -> number` | 字节大小。 |
| `file.list(path) -> list` | 文件夹中名称的有序列表。 |
| `file.folder(path)` | 创建文件夹及其上级文件夹。 |
| `file.remove(path)` | 删除文件或空文件夹。 |

### `http` 模块

| 写法 | 作用 |
|---|---|
| `http.get(url, options = {}) -> map` | 返回 `{status, headers, body}`。选项：`headers`、以秒为单位的 `timeout`。 |
| `http.post(url, body, options = {}) -> map` | 发送文本；映射和列表以 JSON 发送。 |
| `http.request(method, url, options = {}) -> map` | 用于其他方法，正文放在 `body` 选项中。 |

### `system` 模块

| 写法 | 作用 |
|---|---|
| `system.run(command, input = "") -> map` | 运行以文本列表给出的程序，返回 `{code, out, err}`。 |

<a id="two"></a>

## 从 Caiman 2 迁移

Caiman 3 是一门新语言，有自己用 C 编写的运行程序。Caiman 2 的程序不能直接运行。Caiman 2.2 仍可在 [GitHub](https://github.com/choterry77777-ux/caiman/releases/tag/v2.2.0) 下载。

| Caiman 2 | Caiman 3 |
|---|---|
| `// 备注`、`# 备注` | `-- 备注` |
| 用 `x = 1` 创建名字 | `let x = 1` |
| `input("名字？")` | `ask("名字？")` |
| `:` 加缩进的代码块 | 以 `end` 结束的代码块，一行时用 `=>` |
| `add(a, b) = a + b` | `fun add(a, b) => a + b` |
| `return x` | `give x` |
| `when a:` … `else:` | `when a` … `else` … `end` |
| `pick n:` 和 `>= 90: "A"` | `pick n` 和 `>= 90 => "A"`、`end` |
| `each xs as x where c: value` | `each xs as x where c => value` |
| `repeat until done:` | `until done` |
| `break`、`continue` | `stop`、`skip` |
| `class Dog:`、`init(x):`、`this.x` | `kind Dog(x)`、`my.x` |
| `throw ValueError("x")` | `fail "x"` |
| `try:` … `catch (E as e):` | `try` … `rescue e` … `end` |
| `assert c` | `check c` |
| `f"{x}"`、`"a" + string(x)` | `"{x}"` |
| `floorDiv(a, b)`、`a ** b` | `a div b`、`a ^ b` |
| `GET "/x":` … `listen(8080)` | `serve 8080` 中的 `GET "/x"` … `end` |
| `import "tools.cai"` | `use "tools.cai" as tools` |

Caiman 2 中由 Python 提供的功能已经取消：Python 包和标准库、`async` 和生成器、装饰器、元组和集合、调试器，以及 SQLite。
