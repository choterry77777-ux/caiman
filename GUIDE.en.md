# Caiman 2.2 for Python programmers

[Korean guide](GUIDE.ko.md) · [First program](examples/first.cai) · [Score example](examples/score.cai) · [Offline editor](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman.html) · [VS Code extension](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman-2.2.0.vsix)

If you cloned the repository, run `python3 scripts/build.py` once from its root. The [macOS bundle](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman-2.2.0-Mac.zip) already contains the executables.

Write UTF-8 source in a `.cai` file. Open the distribution folder in VS Code, install the included VSIX, and use **⌘⌥R** to run the active file. To preview this guide on macOS, press **⌘⇧V**. From a terminal in the distribution folder, run `./caiman examples/score.cai`. Native execution needs Python 3.11 or later. Python 3.14 covers all examples in this guide.

<a id="contents"></a>

## Contents

[Quick translation from Python](#quick) · [Syntax index and eight advanced exercises](#appendix)

- **Getting started and control flow** · [01 · First run, VS Code and AI suggestions](#ch01) · [02 · Output, quotes and blocks](#ch02) · [03 · Names, values and assignment](#ch03) · [04 · Input and conversion](#ch04) · [05 · Operators and evaluation](#ch05) · [06 · Choosing values and actions](#ch06) · [07 · Counting, traversing and collecting](#ch07)
- **Values and functions** · [08 · Working with text](#ch08) · [09 · Arrays](#ch09) · [10 · Objects, dictionaries and sharing](#ch10) · [11 · Functions, returns and scope](#ch11) · [12 · Math and rounding](#ch12) · [13 · Handling errors](#ch13)
- **Modules, CLI and HTTP** · [14 · Local modules](#ch14) · [15 · UTF-8 files and JSON](#ch15) · [16 · Terminal and interactive mode](#ch16) · [17 · Command-line programs](#ch17) · [18 · A small HTTP backend](#ch18) · [19 · HTTP clients](#ch19)
- **Classes and advanced expressions** · [20 · Classes and inheritance](#ch20) · [21 · Parameters, closures and decorators](#ch21) · [22 · Tuples, sets, slices and comprehensions](#ch22) · [23 · Numeric values and strings](#ch23) · [24 · Exceptions, resource management and patterns](#ch24)
- **Concurrency and Python integration** · [25 · Generators and asynchronous work](#ch25) · [26 · Threads and processes](#ch26) · [27 · Annotations, data classes and generics](#ch27) · [28 · Python modules, packages and environments](#ch28)
- **Projects and tooling** · [29 · SQLite and API projects](#ch29) · [30 · CLI, data analysis, machine learning and desktop apps](#ch30) · [31 · Tests, formatting and debugging](#ch31) · [32 · Offline browser editor](#ch32) · [33 · Diagnosis and common mistakes](#ch33) · [34 · Compatibility, limits and source map](#ch34)

<a id="quick"></a>

## Quick translation from Python

| Intent | Python | Caiman 2.2 |
|---|---|---|
| Assign and print | `x = 10`, `print("hi")` | `x = 10`, `print("hi")` |
| Truth and absence | `True, False, None` | `true, false, null` |
| Logic | `a and not b` | `a && !b` |
| Replace only a missing value | `x if x is not None else 10` | `x ?? 10` |
| Conditional value | `"Y" if ok else "N"` | `ok ? "Y" : "N"` |
| Equation | `def add(a,b): return a+b` | `add(a,b) = a+b` |
| Function body | `def show(x):` | `show(x):` |
| Guard | `if ok:` | `when ok:` |
| Choose a value | `if / elif / else` with assignments | `result = pick score:` followed by indented alternatives |
| Count | `for i in range(5):` | `repeat 5 as i:` |
| Traverse | `for item in items:` | `each items as item:` |
| Descending range | `range(5, 0, -1)` | `5..1` |
| Filter and map | `[n*n for n in nums if n > 0]` | `each nums as n where n > 0: n*n` |
| Wait for a condition | `while not done:` | `repeat until done:` |
| Optional field | `user.get("name")` | `user.name` or `user["name"]` |
| Floor division | `a // b` | `floorDiv(a, b)` |
| Throw an exception | `raise ValueError("x")` | `throw ValueError("x")` |
| Catch an exception | `except ValueError as e:` | `catch (ValueError as e):` |
| Constructor and receiver | `def __init__(self, x):`, `self.x` | `init(x):`, `this.x` |
| Async function | `async def load():` | `async load():` |
| Libraries | `import sqlite3` | `import sqlite3` |
| Native Python type | `type(x)` | `py.type(x)`. Caiman's `type(x)` returns a string. |

~~~caiman
add(a, b) = a + b
score = add(60, 25)
result = pick score:
    >= 80: "Pass"
    else: "Try again"
print(result)

repeat 5 as i:
    print(i)
~~~

Expect `Pass` followed by 0, 1, 2, 3 and 4 on separate lines. Replace 60 with 50 to exercise the other branch. A block begins with a colon and an indented line. Use four spaces per level. A dedent ends the block. Two slashes begin a comment. Both single and double quotes delimit strings.

<a id="ch01"></a>

## 01 · First run, VS Code and AI suggestions

Save each Caiman block as its own file unless the instructions connect two examples. Use a practice folder for exercises that create files. The command examples assume that you are in the extracted distribution directory. You can also copy the single `caiman` executable into your own project.

Open [first.cai](examples/first.cai). The extension identifies `.cai` files as Caiman. Use the top-right play button or **⌘⌥R**. If the commands are missing after an update, open the command palette with **⌘⇧P** and run **Developer: Reload Window**.

~~~caiman
total(price, qty) = price * qty

price = 2500
qty = 2
amount = total(price, qty)

shipping = pick amount:
    >= 5000: "Free shipping"
    else: "Shipping costs 3000 won"

print(shipping)
print('Subtotal', amount, 'won')
~~~

The first line of output says `Free shipping` and the second says `Subtotal 5000 won`. Change `qty` to 1. The displayed shipping cost becomes 3000 and the subtotal becomes 2500. The subtotal excludes shipping. The bundled sample uses Korean display strings.

| Action | VS Code control |
|---|---|
| Start a file | Command palette, `caiman.newFile`, then save with ⌘S |
| Execute | ⌘⌥R runs the file in its directory and saves edits |
| Pass arguments | Right-click in the editor and choose `caiman.runWithArgs` |
| Stop | Square stop button or Ctrl+C in the program terminal |
| Check syntax | `caiman.check` or hover over the red underline |
| Find a definition | F12 on the function name |
| Format or debug | ⇧⌥F or F5 |
| Expand a snippet | Type `fn`, `function`, `pick`, `when`, `repeat`, `each`, `where`, `api` or `cli`. Navigate fields with Tab. |

### Using an assistant that has never seen Caiman

The extension can suggest local syntax, symbols and methods with no model. For an external chat, use **`caiman.copyAIReference`** to copy the bundled reference, then paste it before your question. Only the reference is copied. You can also attach [the English AI reference](AI.en.md). A file in a folder is useful only if your assistant reads it.

For a one-time model suggestion in a trusted VS Code workspace, type these two lines. Put a single cursor at the end of a new line.

~~~caiman
scores = [73, 85, 92, 66, 100]
// Select scores of 80 or higher and print them together.
~~~

1. Run **`caiman.suggestAI`** and select a model. A compatible model provider in VS Code is required. If none is available, use the copy command.
2. Review the excerpt. The extension includes the syntax reference and up to 510 characters before the cursor and 170 after it. Cancel if the excerpt contains private data. The provider may require sign-in or charge usage.
3. Choose **Send once** for an inline proposal or **Send and review** for a dialog. Both choices authorize one request. The extension makes no model requests on ordinary keystrokes.
4. A local syntax check runs against the proposed whole file. Existing syntax errors can prevent the proposal from appearing. Accept a visible suggestion with Tab or dismiss with Esc. In the dialog choose **Insert code** to insert. A disabled inline setting also uses a dialog.

A useful completion is `print(each scores as n where n >= 80: n)`, which prints `[85, 92, 100]`. Read and test the suggestion before running it. Validation checks syntax. It cannot establish program behavior. [VS Code model API](https://code.visualstudio.com/api/extension-guides/ai/language-model)

<a id="ch02"></a>

## 02 · Output, quotes and blocks

~~~caiman
print("Text")
print('Single quotes work too')
print("Name", "Jiwon", "Age", 20)
print()
print("line one\nline two")
print('She said "Hello".')
~~~

`print` is a statement with parentheses. The arguments are formatted in order, separated by spaces and followed by a newline. Use `print()` for a blank line or `print(1, 2, sep="-", end="!")` for `1-2!`. It accepts `file=` and `flush=`. You cannot assign the result of the print statement. Use `string(value)` when you need display text.

Straight single and double quotes work. Use the other quote inside a string, escape a quote with a backslash, or use triple quotes for multiline text. Common escapes include `\n`, `\t`, `\r` and `\\`. Curly quotation marks do not delimit strings.

Put a statement on its own line. A semicolon can separate simple statements. A colon at the end of a block header starts an indented suite. Use Shift+Tab to return one level. Align `else` with `when` in a conditional and with the other arms inside `pick`. Blank lines and comments do not close a block. Write `pass` as a temporary empty body. Braces still delimit objects and sets. Both `//` and `#` comment out the rest of a line.

~~~caiman
// One expression over two lines
amount = (2500 * 2
    + 3000)
print(amount)  # 8000
~~~

Parentheses and brackets allow line breaks inside an expression. An explicit trailing backslash continues a physical line. Prefer grouping a long calculation in parentheses.

<a id="ch03"></a>

## 03 · Names, values and assignment

~~~caiman
userName = "Sky"
price = 2500
qty = 2
amount = price * qty
qty += 1

print(userName, amount)    // Sky 5000
print(price * qty)    // 7500
print(type(price))    // number
~~~

Assignment evaluates the right side once. Changing `qty` does not recompute `amount`. Use `a, b = b, a` to swap values or `a = b = 0` for a shared initial value. Assignment to a field or index mutates its container. Assigning a mutable value to two names shares the same object.

| Kind | Examples | Notes |
|---|---|---|
| number | `42`, `-0.25`, `1e6` | Integer or floating-point value |
| string | `"Kai"`, `'red'` | Immutable Unicode text |
| bool | `true`, `false` | Use lowercase literals |
| null | `null` | Absence of a value |
| array | `[1,2]` | A mutable list, zero-based |
| object | `{qty: 2}` | Dictionary with convenient field access |
| range | `5..1` | Inclusive, reversible integer span with constant storage |
| tuple, set, bytes | `(1,)`, `{1,2}`, `b"ok"` | Native Python values |
| function, class, module | `number`, a class, `import re` | First-class objects |

Identifiers are case-sensitive and may use Unicode letters and underscores. Digits can follow the first character. Avoid the internal prefix `_c_`. The runner provides `args` and `req`. Bind ordinary variables under different names.

Reserved syntax includes `print function return if else while for of break continue true false null try catch throw import listen exit with finally class async await yield assert del global nonlocal`. The words `pick when each where repeat until match case default as extends from in is pass` have special meanings in particular positions. Choose descriptive names to avoid ambiguity.

<a id="ch04"></a>

## 04 · Input and conversion

~~~caiman
name = input("Name? ").trim()
qty = number(input("Quantity? "))
print(name + ", your order costs", qty * 2500, "won.")
~~~

For example, enter `Kai` and then `3`. The total is 7500. `input(prompt)` returns a line of text. Trim surrounding whitespace before checking for an empty answer. End of input can raise `EOFError`. A bad conversion can raise `ValueError`.

| Expression | Effect |
|---|---|
| `number("2.5")` | Parse a finite decimal or floating-point number |
| `int("12")`, `float("2.0")` | Use Python conversion rules |
| `string(value)` | Format a value with Caiman's null, boolean and container spelling |
| `type(value)` | Return the Caiman type name |
| `py.type(value)` | Return the native Python class |
| `keys(obj)` | Return object keys, sorted when comparable |
| `stdin()` | Read all remaining standard input |
| `env("PORT", "8080")` | Read an environment variable with a fallback |
| `warn(message)` | Write a diagnostic to standard error |
| `exit(2)` | Terminate the main CLI program with a status from 0 to 255 |

<a id="ch05"></a>

## 05 · Operators and evaluation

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

| Operation | Syntax and behavior |
|---|---|
| Arithmetic | `+ - * / % **`. Division is true division. `floorDiv(a,b)` gives the floor quotient. |
| Matrix product | `a @ b` for values supporting matrix multiplication |
| Update | `+= -= *= /= %= **=` and the bitwise update forms. `n++` and `n--` are statements. |
| Comparison | `== != < <= > >=`. Chained comparisons such as `0 <= n <= 100` are valid. |
| Membership, identity | `in`, `not in`, `is`, `is not` |
| Bit operations | `~`, `&`, `\|`, `^`, `<<`, `>>` |
| Logic | `!x`, `a && b`, `a \|\| b`. The last two short-circuit and can return operands. |
| Defaulting | `x ?? y` evaluates y only when x is null. `x ??= y` updates an existing name. |
| Choice | `condition ? yes : no` evaluates only the selected result. |
| Assignment expression | `(size := len(items))` stores in a simple name and yields the value. |

High to low precedence runs from calls, attributes and indexing through `await`, power, unary operators, multiplication, addition, `..`, shifts, bitwise and/xor/or, comparisons, logical and/or, null coalescing, conditional choice and assignment expressions. Power associates right. `2 ** 3 ** 2` is 512 and `-2 ** 2` is -4. Use `!(x in items)` when negating a comparison.

String addition requires compatible values. Use `"Total " + string(n)` or a formatted string. With negative numbers the sign of Caiman's numeric remainder follows the dividend. `-7 % 3` is -1. Use `divmod(-7, 3)` for Python's quotient and remainder pair.

<a id="ch06"></a>

## 06 · Choosing values and actions

### Use a single subject

~~~caiman
add(a, b) = a + b

score = add(60, 25)
result = pick score:
    >= 80: "Pass"
    else: 'Try again'
print(result)
~~~

The subject is evaluated once. Choose the first matching arm from top to bottom. Later conditions and unselected results are skipped. A value-producing pick must finish with one `else`. Use a value for equality, a comparison such as `>= 80`, a closed integer span such as `80..89` or an explicit membership test such as `in ["A","B"]`.

~~~caiman
grade(score) = pick score:
    90..100: "A"
    80..89: "B"
    0..79: "C"
    else: "Invalid score"

print(grade(85))    // B
print(grade(101))   // Invalid score
~~~

The entire decision is the function's result. `grade(85)` yields B. The final fallback also handles scores outside the intended range.

### Run different statements

~~~caiman
command = "save"
pick command:
    "open": print("Open")
    "save":
        print("Saving")
        print("Done")
    else: print("Unknown command")
~~~

A standalone pick runs the selected action. An arm can contain one statement beside the colon or several indented lines. Omit the fallback when doing nothing is appropriate.

### Combine independent conditions

~~~caiman
stock = 3
qty = 5
message = pick:
    qty <= 0: "Check the quantity"
    qty > stock: "Out of stock"
    else: "Available"
print(message)
~~~

With no subject, each arm provides its own test. In this example the requested quantity exceeds stock. A single guard can be shorter.

~~~caiman
n = 3
when n > 0: print("Positive")

when n == 0:
    print("Zero")
else when n % 2 == 0:
    print("Even")
else:
    print("Odd")
~~~

Use `else when` for another test and `else` as a fallback. An empty string, empty container, zero, false and null are falsey. The strings `"0"` and `"false"` are truthy.

~~~caiman
user = {name: "", points: 0}
print(user.nickname ?? "Guest")  // Guest
print(user.name || "Anonymous")      // Anonymous
print(user.points ?? 100)       // 0
print(user.points || 100)       // 100

when user.name && user.name.length > 1:
    print(user.name)
~~~

A fallback with `??` preserves zero and an empty string. Logical or replaces either falsey value. Reading an undeclared variable still raises an error.

<a id="ch07"></a>

## 07 · Counting, traversing and collecting

~~~caiman
repeat 3:
    print("Hello")

repeat 5 as i:
    print(i)
~~~

The first loop prints a greeting three times. Use `as i` only when you need an index. A count of 5 gives indices 0 through 4. Zero executes no iterations. Negative and fractional counts are errors.

~~~caiman
each ["apple", "pear", "orange"] as fruit:
    print(fruit)

each "Caiman" as ch: print(ch)

each 1..5 as n:
    print("★" * n)
~~~

Put the source after `each` and the current item after `as`. Arrays, strings, spans, dictionary keys and other iterables work. An ordinary array traversal takes a shallow snapshot when the loop begins. Appending to the original array does not extend this iteration. A named loop binding is restored after a loop, even when you break out. A name introduced by the loop disappears.

~~~caiman
scores = [73, 85, 92, 66, 100]
each scores as n where n >= 80:
    print("Pass", n)

passed = each scores as n where n >= 80: n
print(passed)  // [85, 92, 100]

squares = each 1..4 as n: n * n
print(squares)  // [1, 4, 9, 16]
~~~

A standalone each executes a statement per selected item. After an assignment, each builds a new array from the result expression. `where` filters the source before computing that result. You can place the expression on one indented line.

~~~caiman
orders = [
    {price: 2500, qty: 2, paid: true},
    {price: 900, qty: 1, paid: false}
]
amounts = each orders as order where order.paid:
    order.price * order.qty
print(amounts.sum())  // 5000
~~~

Only the paid order contributes 5000. Inspect [filter.cai](examples/filter.cai) for a larger example. To unpack pairs, use `each pairs as key, value:`.

~~~caiman
each 1..10 as n:
    when n == 2: continue
    when n == 5: break
    print(n)
~~~

This prints 1, 3, 4. `continue` skips the current iteration and `break` exits the nearest loop. An optional loop `else` runs when a loop ends without a break.

~~~caiman
n = 3
repeat until n == 0:
    print(n)
    n--
print("Go!")
~~~

The test runs before each iteration. `repeat until condition:` stops once the condition becomes true. `repeat while n > 0:` continues while the condition is true. Make sure something can change the test or break the loop.

~~~caiman
r = 5..2
print(r.length)        // 4
print(r[0], r[-1])     // 5 2
print(r.toArray())     // [5, 4, 3, 2]
print((1..10).toArray().sum())  // 55
~~~

Both ends of a span are included. `2..2` contains one item. `0..-1` contains two, so use `repeat items.length as i:` or `each items as item:` if an array might be empty. For a different step, use `each range(1, 10, 2) as n:`. Python range excludes the endpoint.

<a id="ch08"></a>

## 08 · Working with text

~~~caiman
raw = "  Apple,Kiwi,Banana  "
fruits = raw.trim().toLowerCase().split(",")
print(fruits[0])             // apple
print(fruits.join(" / "))    // apple / kiwi / banana
print("Caiman"[-1])           // n
~~~

Strings are immutable. Transformations return new strings. Index zero is the first character and -1 is the last. Indices count Unicode code points. A displayed character made of multiple code points can span multiple positions.

| Caiman call | Purpose | Familiar Python expression |
|---|---|---|
| `s.length` | Count characters | `len(s)` |
| `s.trim()` | Strip outer whitespace | `s.strip()` |
| `s.toUpperCase()`, `s.toLowerCase()` | Change case | `s.upper()`, `s.lower()` |
| `s.startsWith(prefix)`, `s.endsWith(suffix)` | Test an edge | `s.startswith(prefix)`, `s.endswith(suffix)` |
| `s.includes(piece)` | Search for text | `piece in s` |
| `s.slice(1,4)` | Copy positions 1 through 3 | `s[1:4]` |
| `s.words()`, `s.lines()` | Split on whitespace or line boundaries | `s.split()`, `s.splitlines()` |
| `s.split(",")` | Split at a delimiter | `s.split(",")` |
| `s.split("")` | List of characters | `list(s)` |
| `s.replace(old, new)` | Replace matches | Same method |
| `parts.join(", ")` | Join strings | `", ".join(parts)` |

Use `parts.map(string).join(", ")` to join numbers. The format-string section covers alignment, thousands separators, bytes and raw strings.

<a id="ch09"></a>

## 09 · Arrays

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

`push(value)` adds one item and returns the new length. `pop()` removes and returns the last item. Popping an empty array with no index returns null. Ordinary invalid indexing raises an error. Negative indices count from the end. Test `scores.length > 0` before dividing by the length.

| Method or operation | Effect |
|---|---|
| `items.includes(x)` | Test membership with Caiman equality |
| `items.slice(a,b)` | Shallow copy with an exclusive upper bound |
| `items.sum()` | Add numeric items |
| `items.map(fn)` | Return the result of transforming each item |
| `items.filter(fn)` | Return items for which the predicate succeeds |
| `items + more` | Create a concatenated array |
| `items.extend(more)` | Append all values to the same array |
| `items.sort()`, `sorted(items)` | Sort in place or create a new sorted list |

~~~caiman
even(n) = n % 2 == 0

square(n) = n * n

numbers = [1, 2, 3, 4, 5]
squares = numbers.filter(even).map(square)
print(squares)          // [4, 16]
print(squares.sum())    // 20
print(numbers.map(string).join("-"))  // 1-2-3-4-5
~~~

Pass `square` to map. Writing `square()` would attempt to call it immediately without an argument. For a single filter and transformation, try `each numbers as n where even(n): square(n)`.

<a id="ch10"></a>

## 10 · Objects, dictionaries and sharing

~~~caiman
user = {name: "Jiwon", points: 10, "home-city": "Seoul"}
user.points += 5
user.active = true
field = "name"
print(user[field], user["home-city"])  // Jiwon Seoul
print(user.nickname ?? "Guest")         // Guest

each keys(user) as key:
    print(key, user[key])
~~~

An identifier key such as `name:` denotes the string `"name"`. Quote keys containing punctuation. To compute a key, write `{[field]: value}`. Field access and indexing read dictionary entries. A missing key in a plain dictionary returns null. Use `key in obj` to distinguish a missing key from an explicitly stored null. Use `dict.__getitem__(obj, key)` when the caller expects a missing-key exception.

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

Both names initially refer to the same array. A shallow copy separates the outer array but retains its nested objects, so changing `c[0].qty` also changes `a[0].qty`. For independent nested data use `from copy import deepcopy` and `deepcopy(a)`. Adding two plain objects produces a new merged object. The right side wins when a key is repeated.

Use `obj.items()` for key/value pairs and `obj.get("field", fallback)` for a default. A stored field called `items` takes precedence over a method. Use `dict.items(obj)` in that situation.

<a id="ch11"></a>

## 11 · Functions, returns and scope

~~~caiman
discount(price, percent) = math.round(price * (100 - percent) / 100)

show(price):
    print("Price", price, "won")

finalPrice = discount(10000, 10)
show(finalPrice)    // Price 9000 won
~~~

The first definition calculates an expression each time it is called. An equation can return a value, tuple, pick or collected array. The second definition has a body. Use `return result` for early completion and `return` for an empty result. Falling off the end of a function also returns null. A function that takes no arguments still uses `()`.

Plain top-level functions can be called before their declarations. Define classes, decorated functions and functions with defaults or annotations before their first use. Function objects can be assigned to names, passed to other functions and returned.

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

Assigning a local name does not ordinarily rebind the caller's name. Mutating a shared object is visible to the caller. This example prints 99, 1 and 11. Use `global` for a module variable and `nonlocal` for a variable in an enclosing function. For compatibility, when a function reads and writes a local that also exists as an assigned global, it may start with a copy of that global binding. Prefer explicit parameters when that distinction matters.

~~~caiman
factorial(n):
    when n <= 1:
        return 1
    return n * factorial(n - 1)
print(factorial(5))  // 120
~~~

Recursion needs a terminating path. For large workloads use an iterative loop or an explicit stack. A very deep call chain can exceed the host's recursion limit.

<a id="ch12"></a>

## 12 · Math and rounding

The built-in `math` namespace is available without an import. It includes `pi`, `sqrt`, `sin`, `cos`, `log` and `gcd`.

| Call | Result |
|---|---|
| `math.abs(-3)` | 3 |
| `math.floor(-1.2)` | -2 |
| `math.ceil(-1.2)` | -1 |
| `math.round(-2.5)` | -3. Halfway cases round away from zero. |
| `math.sqrt(81)` | 9 |
| `math.min(2,7)`, `math.max(2,7)` | 2 and 7. These helpers take two values. |
| `min([4,2,7])`, `max([4,2,7])` | 2 and 7 using a whole iterable |

Integers can grow as memory permits. Numeric literals include decimal, scientific, binary, octal, hexadecimal and complex forms. Use `decimal.Decimal` constructed from strings when decimal precision matters. Keep whole-unit amounts as integers when possible.

<a id="ch13"></a>

## 13 · Handling errors

~~~caiman
parseQty(text):
    qty = number(text)
    when qty < 1 || qty % 1 != 0:
        throw "Enter a positive integer."
    return qty

try:
    qty = parseQty(input("Quantity? "))
    print("Subtotal", qty * 2500, "won")
catch (err):
    warn(err)
~~~

Enter `3` to see a subtotal of 7500. Try `0` to follow the error path. `throw "message"` raises a Caiman exception. `catch (err)` catches ordinary exceptions and binds their display message as text. `warn` writes one value to standard error.

For structured failures, use `throw ValueError("invalid")` and `catch (ValueError as err)`. That form binds the exception object. Handle expected failures close to their cause. Use a bare `throw` while handling an exception to propagate it. Section 24 covers grouped exceptions and cleanup.

<a id="ch14"></a>

## 14 · Local modules

Create both files in the same directory. Import paths in quotes resolve relative to the importing file. The working directory of your terminal does not change how this local import is resolved.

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
print("Subtotal", amount)
print("Shipping", shipping(amount))
print("Total due", amount + shipping(amount))
~~~

Run `./caiman order.cai` to get 2500 for the items, 3000 for shipping and 5500 due. The following forms are available.

| Form | What it exposes |
|---|---|
| `import "prices.cai"` | Public bindings such as `subtotal` |
| `import "prices.cai" as pricing` | A namespace such as `pricing.subtotal` |
| `from "prices.cai" import shipping as fee` | One selected function under an alias |
| `import math` or `from pathlib import Path` | A Python module or symbol |

A local module is initialized once per runtime. Names beginning with an underscore stay private for bulk local imports. Avoid circular quoted imports and duplicate exported function names. Use a namespace alias for collisions. Put `listen` in the entry point. An imported module must put asynchronous startup work inside a function.

<a id="ch15"></a>

## 15 · UTF-8 files and JSON

~~~caiman
path = "practice-notes.txt"
when !fs.exists(path):
    fs.write(path, "Caiman notes\n")
fs.append(path, "A new entry\n")
print(fs.read(path).trim())
~~~

Use an empty practice directory. This example creates a file if absent and appends one entry on every execution. `fs.write(path, text)` replaces the file, `fs.append` adds to it and `fs.exists` tests for its presence. `fs.read("-")` reads standard input. Relative data files resolve from the current working directory. For paths next to a script use `Path(__file__).resolve().parent`.

~~~caiman
raw = '{"name":"Kai","paid":true,"prices":[2500,800]}'
order = json.parse(raw)
order.total = order.prices.sum()
print(order.name, order.total)  // Kai 3300
print(json.stringify(order, true))
~~~

The output includes `Kai 3300`. JSON requires double-quoted property names. JSON booleans and null convert to Caiman values. `json.stringify(value, true)` pretty-prints, while omitting the second parameter produces compact output. Convert sets, bytes or custom objects first. Use `import csv` for spreadsheets exported as CSV. For binary files use `open(path, "rb")` with a context manager.

<a id="ch16"></a>

## 16 · Terminal and interactive mode

~~~sh
./caiman --version
./caiman check examples/first.cai
./caiman examples/first.cai
./caiman -e 'print("Hello")'
./caiman
~~~

`./caiman` starts an interactive session when standard input is a terminal. Use `./caiman -i` to request it explicitly. End an indented block with a blank line. Type `:help` for shortcuts, `:cancel` to discard a partial entry or `:q` to leave.

~~~text
cai> price = 2500
cai> qty = 2
cai> price * qty
5000
cai> :quit
~~~

| Command | Function |
|---|---|
| `./caiman app.cai one two` | Run a file with two string arguments |
| `./caiman -e 'print("Hi")'` | Run source passed as one argument |
| `./caiman -` | Read a program from standard input |
| `./caiman -m package.module ...` | Execute an importable module or tool |
| `./caiman check app.cai` | Parse and compile locally without running program code |
| `./caiman check --stdin app.cai` | Check unsaved source from stdin and return JSON with Problem and Symbols |
| `./caiman fmt app.cai` | Print the formatted program |
| `./caiman fmt --check app.cai` | Return a nonzero status if formatting differs |
| `./caiman fmt --write app.cai` | Apply formatting to the file |
| `./caiman fmt --indent app.cai` | Preview a conversion of structural braces to indentation |
| `./caiman watch app.cai` | Restart as the file or quoted local dependencies change |
| `./caiman test examples` | Discover and run Caiman tests |
| `./caiman doctor` | Display the interpreter and selected modules |
| `./caiman --help`, `./caiman --version` | Display the command list or version |

The launcher looks for a project virtual environment. Set `CAIMAN_PYTHON` to an absolute interpreter path to select one explicitly. Run `python3.14 caiman.pyz --help` for the Python-launched variant. Package commands are covered in section 28.

<a id="ch17"></a>

## 17 · Command-line programs

Save this as `greet.cai`. The executable and script name are excluded from `args`. Each remaining argument is a string. Quote values with spaces in the shell.

~~~caiman
name = "Guest"
count = 1
when args.length > 0:
    name = args[0]
when args.length > 1:
    count = number(args[1])

when count < 1 || count > 10 || count % 1 != 0:
    warn("Count must be an integer from 1 to 10.")
    exit(2)

greeting = env("GREETING") ?? "Hello"
each 1..count as i:
    print(greeting + ", " + name + "!")
~~~

~~~sh
./caiman greet.cai "Min Kim" 3
GREETING="Hi" ./caiman greet.cai Jiwon 2
~~~

A CLI can write normal results to stdout, diagnostics to stderr and use exit status 0 for success. This example chooses status 2 for an out-of-range count. A malformed numeric string can raise a conversion error, which you can handle with `try`.

Save the following example as `words.cai`. The caller provides data through a pipe. When typing standard input manually in a Mac terminal, press Ctrl+D on a fresh line to signal the end.

~~~caiman
text = stdin()
print("Word count", text.words().length)
~~~

~~~sh
echo "one two three" | ./caiman words.cai
~~~

The output includes 3. For a practical project, the bundled [report.cai](examples/report.cai) and [api.cai](examples/api.cai) share [orders.cai](examples/orders.cai).

~~~sh
./caiman examples/report.cai examples/orders.json --pretty
~~~

The pretty-printed response has the following values.

~~~json
{"orders":3,"paid":2,"total":8000}
~~~

<a id="ch18"></a>

## 18 · A small HTTP backend

Save the next example as `server.cai` and run `./caiman server.cai`. It waits for requests. Leave that terminal open. Stop the server with Ctrl+C before starting another example on port 8080.

~~~caiman
GET "/health":
    return {ok: true}

GET "/hello/:name":
    hello = req.query.greeting ?? "Hello"
    return {message: hello + ", " + req.params.name + "!"}

POST "/double":
    data = req.body
    when type(data) != "object" || type(data.n) != "number":
        return response(400, {error: "Expected a number in n."})
    return {result: data.n * 2}

listen(8080)
~~~

In a second terminal, try the following requests.

~~~sh
curl 'http://127.0.0.1:8080/health'
curl 'http://127.0.0.1:8080/hello/Kai?greeting=Hi'
curl 'http://127.0.0.1:8080/double' -H 'Content-Type: application/json' -d '{"n":21}'
~~~

Expect a health object, a personalized greeting and a result of 42. Sending an object with a missing or non-numeric n produces a 400 response. In the offline editor use its simulated request controls.

### Routes and the request object

Supported verbs are `GET`, `POST`, `PUT`, `PATCH`, `DELETE`, `HEAD` and `OPTIONS`. Define each verb separately at the outermost level. A path starts with a slash. Each `:name` captures one path component. Put query parameters in the request. Distinct parameter names alone cannot distinguish two routes of the same shape. Literal segments receive priority and a trailing slash counts.

| Field | Meaning |
|---|---|
| `req.method` | Request method |
| `req.path` | Decoded path without the query |
| `req.params.name` | String captured by `:name` |
| `req.query.greeting` | First value of the query field, including a blank value |
| `req.headers["content-type"]` | A header by lowercase name |
| `req.text` | Raw request body as UTF-8 text |
| `req.body` | Parsed JSON for JSON content types, otherwise text or null for an empty body |

### Responses and lifetime

Return a plain object for JSON, a string for text or bytes for binary data. These responses default to status 200. Falling off the end or a bare return produces 204. An explicit `return null` sends a JSON null. Use `return response(201, data, {"Location": "/items/1"})` to choose the status, data and headers. Response status codes must lie between 200 and 599. Responses with status 204 or 304 have no body.

Place a single `listen` at the end of the entry file. `listen(8080)` binds to 127.0.0.1. Use `listen(0)` for an available port, `listen("127.0.0.1:8090")` for an explicit address or `listen(8080, log=true)` for request logging. The native server also accepts a matching `certfile` and `keyfile`. It is a development server. Use durable storage such as SQLite for shared data. Regular startup lists and objects are copied for each request, while module handles and external services may retain state.

<a id="ch19"></a>

## 19 · HTTP clients

Leave the server from section 18 running. Save this as `client.cai` and run it in a second terminal.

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

The first two lines are `200 true` and `200 42`. The final line is a greeting. Use `http.get(url)`, `http.post(url, data)` or `http.request(options)`. The general form accepts `method`, `url`, `headers`, `body` and `timeout` in seconds. The default timeout is 10 seconds. A structured body is JSON-encoded.

Read `res.status`, `res.headers`, `res.body`, `res.text` or `res.content` for raw bytes. HTTP error statuses can be normal responses. Test the status explicitly. Connection errors, timeouts and invalid JSON can raise exceptions. The bundled [client.cai](examples/client.cai) talks to the separate orders API in [api.cai](examples/api.cai).

<a id="ch20"></a>

## 20 · Classes and inheritance

~~~caiman
class Stock:
    init(name, count = 0):
        this.name = name
        this.count = count

    sell(qty = 1):
        when qty < 1 || qty > this.count:
            throw ValueError("Check the quantity")
        this.count -= qty

    @property
    label() = f"{this.name} {this.count} copies"

book = Stock("Notebook", 2)
print(book.label)
book.sell()
print("Remaining", book.count)
~~~

Call a class to create an instance. A method named `init` initializes it. Write `this.name` to read or store a field. An ordinary method receives `this` implicitly. An explicitly declared first parameter named `self`, `this` or `cls` is also recognized. A constructor should not return a value.

The `@property` decorator lets a method act as a computed attribute. Access `book.label` without calling it. The sample validates a sale before decrementing the count. Selling more copies than remain raises a ValueError.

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

`extends` introduces a base class. An overriding method can call the parent implementation with `super().total()`. For a parent constructor, use `super().init(...)`. The comparison prints `4500 true`. Multiple bases use `class Both extends Left, Right:`. Parenthesized Python-style base lists and class keywords are also available.

| Member | Declaration |
|---|---|
| Instance field | Set `this.name = value` in `init` |
| Class attribute | Write `count = 0` directly inside the class |
| Computed attribute | Put `@property` immediately above a method |
| Class method | Put `@classmethod` above the method. The implicit receiver is `cls`. |
| Static method | Put `@staticmethod` above a method with no implicit receiver |
| Protocol method | Define `__len__()`, `__str__()`, `__iter__()` or other Python protocol names |

Mutable class attributes are shared. Create per-instance arrays inside the constructor. The [shopping cart](examples/cart.cai) demonstrates a derived class and a discount.

<a id="ch21"></a>

## 21 · Parameters, closures and decorators

~~~caiman
invoice(price, /, qty = 1, *extras, discount = 0, **info):
    amount = price * qty + sum(extras) - discount
    return info.get("name", "Product"), amount

name, won = invoice(2500, 2, 300, discount=100, name="Notebook")
print(name, won)  // Notebook 5200
~~~

In the example, `price` precedes the slash and must be positional. `qty` has a default. Extra positional values become the tuple `extras`. A parameter after `*extras` is keyword-only. Extra named values go into `info`. A bare `*` starts keyword-only parameters without collecting extras.

Call a function with `f(*items, **options)` to unpack a sequence and a dictionary. Do not pass the same keyword twice. A default expression runs at definition time. To avoid sharing a mutable default, use `items = null` as the default and put `items ??= []` inside the function.

### Captured state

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

The returned function retains the count. Each call to `counter` creates an independent counter. `nonlocal count` allows changes to the enclosing function's variable. A module variable is handled by `global count`.

### Callbacks

~~~caiman
double = lambda(n): n * 2
triple = function(n):
    return n * 3
print([1, 2, 3].map(double))
print(sorted(["pear", "banana", "apple"], key=lambda(s): len(s)))
print(triple(4))
~~~

A short anonymous function uses `lambda(n): expression`. Use `function(n):` and an indented body when the callback needs multiple statements. Named equations make callbacks reusable and visible in function navigation.

### Decorators

~~~caiman
from functools import wraps

logged(fn):
    @wraps(fn)
    wrapped(*values, **options):
        print("Calling", fn.__name__)
        return fn(*values, **options)
    return wrapped

@logged
add(a, b) = a + b

print(add(2, 3))
~~~

A decorator receives the function at definition time. This wrapper prints its name and forwards all arguments. `wraps` preserves metadata used by tools. If several decorators are stacked, the one nearest the definition is applied first. Decorators also work with classes, asynchronous functions and equation-style definitions.

<a id="ch22"></a>

## 22 · Tuples, sets, slices and comprehensions

~~~caiman
point = (3, 4)
x, y = point
first, *middle, last = [1, 2, 3, 4]
print(x, y, middle)          // 3 4 [2, 3]
print((42,))                 // one-item tuple
print("abcde"[1:4])    // bcd
print([1, 2, 3, 4][::2])     // [1, 3]
print("Caiman"[::-1])       // namiaC
~~~

A comma creates a tuple. Use `(42,)` for a single item and `()` for none. A starred target collects the remaining items as a list. Slice syntax is `value[start:stop:step]`, where stop is excluded. Omitted limits extend to the relevant boundary. Index -1 is the last item. A zero step is invalid.

~~~caiman
a = {"Seoul", "Busan", "Seoul"}
b = {"Seoul", "Jeju"}
print(a & b)  // intersection
print(a | b)  // union
print(a - b)  // difference
print(a ^ b)  // symmetric difference
print("Seoul" in a, "Incheon" not in b)
~~~

Sets remove duplicates. Use `set()` for an empty set because `{}` creates an object. A set has no meaningful iteration order. Use `sorted(values)` when order matters and `frozenset(values)` for a hashable immutable set of hashable values.

~~~caiman
even = [n * n for n of 1..6 if n % 2 == 0]
byId = {n: n * n for n of 1..3}
remainders = {n % 3 for n of 1..9}
pairs = [(x, y) for x of 1..2 for y of 3..4]
print(even, byId[2], remainders)
print(pairs)
~~~

The source-first `each` form from section 7 handles common list transformations. A comprehension can also create a set, a dictionary or a list with nested loops. Write the result, the clauses introducing values and any filters. For an object comprehension a bare identifier matching an iteration variable can serve as the computed key. Use `{[expression]: value}` to make a calculated key explicit.

~~~caiman
book = {title: "Caiman", price: 15000}
copy = {**book, price: 12000}
each copy.items() as key, value:
    print(key, value)
each enumerate(["a", "b"], start=1) as index, word:
    print(index, word)
print(list(zip(["a", "b"], [1, 2])))
~~~

A spread such as `{**book, price: 12000}` builds a shallow copy and updates the price. Dictionary methods supply key/value pairs. `enumerate(items, start=1)` supplies a counter. `zip` stops at the shortest input unless you request strict checking.

Other useful native array operations include `append`, `extend`, `insert`, `remove`, `clear`, `index`, `count`, `reverse` and `copy`. Assignment to a slice can replace several elements. `del items[1:3]` removes them.

<a id="ch23"></a>

## 23 · Numeric values and strings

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

Use underscores for readable digits. Prefixes `0b`, `0o` and `0x` select bases 2, 8 and 16. `j` marks the imaginary component. The magnitude of `3 + 4j` is 5. A Decimal built from text preserves the input digits. A Fraction represents a rational number exactly. Use `abs`, `pow`, `round`, `bin`, `oct`, `hex` or `int(text, base)` as needed.

### Formatted strings

~~~caiman
name = "Notebook"
amount = 2500 * 3
ratio = 0.125
print(f"{name} {amount:,} won")
print(f"{ratio:.1%}", f"{7:04d}")
print(f"{{braces}} {amount=}")
print(r"c:\tmp\new")
print(b"ABC".decode("utf-8"))
print("a".encode("utf-8").hex())
~~~

In an f-string, braces evaluate expressions. A colon introduces a format specifier. `:,` groups digits, `:.1%` formats a percentage and `:04d` pads an integer with zeros. `!r` requests a representation and `!s` converts to a string. Double literal braces. Raw strings keep ordinary backslashes. A byte literal represents bytes. Convert with `encode("utf-8")` and `decode("utf-8")`.

### Template strings on Python 3.14 or newer

~~~caiman
item = {qty: 7}
label = t"Qty {item.qty:03d}"
field = label.interpolations[0]
print(field.value, field.expression, field.format_spec)
~~~

A t-string preserves values, expressions and format information for a consumer. An f-string immediately constructs display text. The example prints the integer 7, the source expression `item.qty` and the format specification `03d`.

<a id="ch24"></a>

## 24 · Exceptions, resource management and patterns

~~~caiman
each ["20", "0", "oops"] as s:
    try:
        result = 100 / int(s)
    catch (ValueError as err):
        print("Enter an integer", s)
    catch (ZeroDivisionError as err):
        print("0 is excluded")
    else:
        print(result)
    finally:
        print("Finished")
~~~

The `else` block runs when the try body finishes normally. `finally` runs during cleanup, including most early returns. Use one catch per type or `catch ((TypeError, ValueError) as err):` for several. `throw NewError(...) from err` records a cause. A bare `throw` rethrows the current error. Use `assert condition, "reason"` for tests. Validate user input with ordinary guards.

~~~caiman
try:
    throw ExceptionGroup("Input", [ValueError("value"), TypeError("type")])
catch* (ValueError as group):
    print("Value errors", len(group.exceptions))
catch* (TypeError as group):
    print("Type errors", len(group.exceptions))
~~~

`catch*` operates on matching subgroups of an exception group. The example handles one ValueError and one TypeError. A single try statement cannot mix `catch` and `catch*`.

~~~caiman
from io import StringIO

with (StringIO("first line\nsecond line\n") as file):
    each file as line:
        print(line.trim())
print(file.closed)  // true
~~~

A context manager pairs setup with cleanup. A file opened by `with (open(path, "r", encoding="utf-8") as f):` closes when the block exits. Use a comma in parentheses to acquire multiple managers. Context managers may also commit a transaction, release a lock or clean up a temporary directory.

### Match structured data

~~~caiman
describe(event):
    match (event):
        case {kind: "order", qty: n} if (n > 0):
            return f"{n} ordered"
        case ["move", x, y]:
            return f"Move ({x}, {y})"
        case "stop" | "quit":
            return "Stop"
        default:
            return "Unknown"

print(describe({kind: "order", qty: 2}))
print(describe(["move", 4, 8]))
~~~

Use `pick` for value comparisons and `match` when the shape of the data matters. The first matching pattern whose guard succeeds runs. A mapping pattern can name fields. A sequence pattern can unpack values. A bare name captures a value. Use a dotted constant to compare with a named constant. The wildcard `_` discards a value.

| Pattern | Meaning |
|---|---|
| `case [first, *rest]:` | At least one sequence item |
| `case {kind: "order", **other}:` | A particular field plus the remaining fields |
| `case Point(x, y):` | Positional class pattern using the class matching protocol |
| `case Point(x=n):` | Capture an attribute |
| `case "quit" \| "stop":` | Either literal |
| `case [x,y] as pair:` | Retain the original pair as well as its items |
| `default:` | Remaining values |

<a id="ch25"></a>

## 25 · Generators and asynchronous work

~~~caiman
numbers():
    yield 1
    yield from 2..5

it = numbers()
print(next(it))             // 1
print(list(it))             // [2, 3, 4, 5]
print(next(it, "end"))       // end
print(sum(n * n for n of 1..10))  // 385
~~~

A generator function pauses at `yield`. `next` resumes it and `yield from` delegates to another iterable. After the first item, `list(it)` consumes the rest. A default passed to next avoids a StopIteration exception. Parenthesized generator expressions feed values lazily to consumers such as `sum`.

~~~caiman
import asyncio

async job(name, delay):
    await asyncio.sleep(delay)
    return name + " Done"

results = await asyncio.gather(job("Order", 0.03), job("Shipping", 0.01))
print(results)
~~~

Calling an async function creates a coroutine. `await` obtains its result. `asyncio.gather` lets jobs overlap while returning their values in input order. The shorter delay may finish first. Both still appear in the call order. Delays are in seconds.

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

Use `async each stream() as item:` for an asynchronous iterator. Collect results with `values = async each stream() as n where n > 1: n * 2`. Use `async with` for an asynchronous context manager. A TaskGroup waits for its children when the block exits. Read a completed task with `task.result()`.

The main script may use top-level await. Imported modules should place it in an async function. Inside a running loop, await the operation directly. Native blocking I/O can run with `await asyncio.to_thread(fn, arg)`. Cancellation and timeouts should be handled by the library doing the work.

<a id="ch26"></a>

## 26 · Threads and processes

~~~caiman
from concurrent.futures import ThreadPoolExecutor

square(n) = n * n

with (ThreadPoolExecutor(max_workers=3) as pool):
    result = list(pool.map(square, 1..6))
    print(result, sum(result))
~~~

Threads can overlap blocking work. The executor context manager shuts the pool down on exit. `pool.map` returns an iterator in input order. This example prints the squares of 1 through 6 and their sum, 91. Protect shared mutable state with a lock or pass work through a queue.

~~~caiman
from concurrent.futures import ProcessPoolExecutor
import multiprocessing

square(n) = n * n

when __name__ == "__main__":
    with (ProcessPoolExecutor(max_workers=2, mp_context=multiprocessing.get_context("spawn")) as pool):
        print(list(pool.map(square, [1, 2, 3, 4])))
~~~

Save the process example as a file. The main guard prevents child processes from starting fresh pools while importing the module. Put worker functions at module level and limit arguments and results to serializable data. The spawn example produces `[1, 4, 9, 16]`. Use native execution for threads and processes.

<a id="ch27"></a>

## 27 · Annotations, data classes and generics

~~~caiman
from dataclasses import dataclass, asdict

@dataclass(frozen=true)
class Product:
    name: str
    price: int

    amount(qty: int = 1): int = this.price * qty

pen = Product("pen", 900)
print(pen.amount(3), asdict(pen))
~~~

Type annotations document intended values. They do not automatically convert or enforce inputs. Use `name: str` or `price: int = 0` for fields. An equation with a return annotation is `add(a: int, b: int): int = a + b`. With a block, add the final colon in `add(a: int, b: int): int:`. A frozen data class supplies a constructor, comparison and representation. `asdict` converts its fields to a dictionary.

~~~caiman
type Pair[T] = tuple[T, T]
first[T](items: list[T]): T = items[0]

class Box[T]:
    init(value: T):
        this.value = value

print(first(["one", "two"]), Box[int](7).value)
~~~

These type aliases and generic declarations require Python 3.12 or later. Use `T: Bound` to constrain a type variable, `*Ts` for a variadic type parameter and `**P` for a parameter specification. Type parameter defaults require Python 3.13 or later. Use `list[int]`, `dict[str, int]` or `str | null` in suitable annotations. Existing Python static analyzers generally need Python source or type stubs to understand an unfamiliar file extension.

<a id="ch28"></a>

## 28 · Python modules, packages and environments

### Use Python from Caiman

~~~caiman
import os
import re
from pathlib import Path
from collections import Counter

words = re.findall(r"\w+", "hello Caiman hello")
print(Counter(words).most_common(1))
print(Path.cwd().name, os.name)
~~~

The standard library comes with the selected interpreter. Import with `import module`, `import module as alias` or `from module import name`. Comma-separated names and parenthesized name lists are supported. To use an existing Python file, place it next to the main script and import it by module name. [bridge.cai](examples/bridge.cai) combines [tax.py](examples/tax.py) with [pricing.cai](examples/pricing.cai).

Values passed to a Python library are native Python objects. A dictionary key can mask an attribute, so use `dict.keys(obj)` or an equivalent unbound method if a field has the same name as a method.

### Use Caiman from Python

The next block is Python. Save it as `host.py` beside `caiman.pyz` and the `examples` folder. Run `python3.14 host.py`. It prints 5000.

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

The import hook looks under the supplied project root. Quoted Caiman imports are a separate mechanism. Modules imported from Python should expose reusable functions. Keep top-level await and server startup in the entry point.

### Manage dependencies

~~~sh
./caiman doctor
./caiman venv
./caiman add numpy pandas
./caiman examples/packages/analysis.cai
./caiman list
./caiman freeze > requirements-local.txt
~~~

Run these commands from the project root. `venv` creates `.venv`. The add command can also create the environment automatically. `./caiman install -r requirements.txt` installs a file of dependencies. `./caiman install` reads a local requirements.txt when present. Use `./caiman remove packageName` to uninstall, `./caiman pip show packageName` to inspect and `./caiman freeze` to record versions.

The shell launcher checks the script's directory and nearby project directories, then the working directory and activated environment. `CAIMAN_PYTHON` overrides discovery. The extension accepts a matching absolute `caiman.pythonPath`. Use `caiman.executablePath` only when selecting a separate Caiman launcher. The distribution does not contain a personal virtual environment.

Optional examples use [a requirements file](examples/packages/requirements.txt). Install only what you intend to run, or use `./caiman install -r examples/packages/requirements.txt`. Platform-specific libraries may require separate system components.

<a id="ch29"></a>

## 29 · SQLite and API projects

### Database basics

~~~caiman
import sqlite3
from contextlib import closing

with (closing(sqlite3.connect(":memory:")) as db):
    with (db):
        db.execute("CREATE TABLE note (id INTEGER PRIMARY KEY, text TEXT)")
        db.execute("INSERT INTO note(text) VALUES (?)", ("Caiman",))
    each db.execute("SELECT id, text FROM note") as id, text:
        print(id, text)
~~~

This in-memory database exists until the connection closes. The outer context closes it. The inner database context commits on success or rolls back on failure. Bind values through the `?` placeholder and pass a tuple such as `(text,)`. The trailing comma matters. Use a file path instead of `":memory:"` to persist rows between runs.

### A notes service

~~~sh
./caiman examples/sqlite.cai
./caiman examples/notes_api.cai notes.sqlite3 8080
~~~

The first command runs a local database example. The second starts [the notes service](examples/notes_api.cai) and writes to the named database. Use another terminal for the requests. With a fresh file, the first generated id is normally 1. If the response contains a different id, replace 1 in the last two requests with that id. Delete only the practice note you just created.

~~~sh
curl -i -X POST http://127.0.0.1:8080/notes -H 'Content-Type: application/json' -d '{"text":"first note"}'
curl http://127.0.0.1:8080/notes
curl http://127.0.0.1:8080/notes/1
curl -i -X DELETE http://127.0.0.1:8080/notes/1
~~~

The create endpoint validates nonempty text and returns 201 with a Location header. Reading a missing note gives 404. A successful deletion returns 204. Stop the server before continuing.

### Async routes and response headers

~~~caiman
import asyncio

async GET "/status":
    await asyncio.sleep(0.01)
    return response(200, {ok: true}, {"Cache-Control": "no-store"})

listen(8080, log=true)
~~~

Use `async` before the HTTP method to await a coroutine inside a handler. For a local smoke test, send GET to `/status` and check for an object with `ok` set to true and a `Cache-Control` response header.

### Framework examples

The [FastAPI example](examples/packages/fastapi_app.cai) uses a typed request model. Install its dependencies first. Start it directly, then send the request from a different terminal.

~~~sh
./caiman examples/packages/fastapi_app.cai
~~~

~~~sh
curl -X POST http://127.0.0.1:8090/orders -H 'Content-Type: application/json' -d '{"name":"pen","price":2500,"qty":3}'
~~~

Expect an amount of 7500. Alternatively, stop that server first and use the module launcher.

~~~sh
./caiman -m uvicorn examples.packages.fastapi_app:app --host 127.0.0.1 --port 8090
~~~

[web_checks.cai](examples/packages/web_checks.cai) exercises the FastAPI service and [the Flask session example](examples/packages/session.cai). These commands run tests and then start the local login exercise.

~~~sh
./caiman test examples/packages/web_checks.cai
./caiman examples/packages/session.cai
~~~

The Flask exercise prints a temporary practice password when launched directly. Its development settings and transient state are for local testing. Stop it with Ctrl+C.

<a id="ch30"></a>

## 30 · CLI, data analysis, machine learning and desktop apps

### CSV sales reports

~~~sh
./caiman examples/sales.cai --help
./caiman examples/sales.cai
./caiman examples/sales.cai --min 2000 --json
~~~

[sales.cai](examples/sales.cai) reads [sales.csv](examples/sales.csv), converts quantities and prices to integers and groups revenue by product name. Supply another CSV path as a positional argument. The minimum applies after grouping. Use `--json` to pipe the result into another tool. `argparse` handles the help text and option conversion.

### Scientific libraries

~~~sh
./caiman examples/packages/analysis.cai
./caiman examples/packages/plot.cai
./caiman examples/packages/iris.cai
~~~

- [analysis.cai](examples/packages/analysis.cai) multiplies price by quantity, groups a pandas table by region and calculates a NumPy matrix product with `@`.
- [plot.cai](examples/packages/plot.cai) saves `orders.png` in the working directory. Use a new directory if you already have a file with that name.
- [iris.cai](examples/packages/iris.cai) loads the bundled iris data, partitions it reproducibly, trains a shallow decision tree, measures held-out accuracy and predicts a label for one sample.

### Desktop application

~~~sh
./caiman doctor
./caiman examples/gui.cai
~~~

[gui.cai](examples/gui.cai) needs a graphical desktop and a Python installation with Tk. It creates a window with a counter. The button receives a function object so that it runs when clicked. The event loop continues until you close the window.

<a id="ch31"></a>

## 31 · Tests, formatting and debugging

Save the next file as `test_price.cai`.

~~~caiman
amount(price, count) = price * count

test_amount():
    assert amount(900, 2) == 1800, "Unexpected total"

async test_async():
    import asyncio
    value = await asyncio.sleep(0, result=5)
    assert value == 5
~~~

~~~sh
./caiman test test_price.cai
./caiman test examples
~~~

The test runner recognizes top-level names beginning with `test_`, asynchronous tests and `unittest.TestCase` subclasses. Directory discovery selects `test_*.cai` and `*_test.cai`. A specific file path also works. Write one test for the normal case and one for the edge that changes the result. Compare 79, 80 and 81 when testing a passing threshold of 80.

### Check before changing files

1. Run `./caiman check app.cai`. It checks syntax and certain argument counts across local imports. It does not detect every missing name or dependency ahead of execution.
2. Preview `./caiman fmt app.cai`. Add `--write` to update the file. In VS Code, use ⇧⌥F.
3. For an older file, preview `./caiman fmt --indent app.cai`. Add `--write` after reviewing. This changes structural braces only. It preserves object literals, sets and braces inside text. The converter refuses transformations that change the parsed tree.
4. Run the relevant tests and the program with realistic input. Format checks and passing syntax checks alone do not test behavior.

### Follow the program in VS Code

Set a breakpoint on `amount = total(price, qty)` in the first program. Press F5 and inspect price and qty. Step over with F10, enter a function with F11 and step out with Shift+F11. A watch can inspect names, members and fixed indexes. Move a breakpoint from a comment or a blank line to executable code. The extension uses the bundled executable unless you override it. Reload the window after an update if old commands are still visible.

<a id="ch32"></a>

## 32 · Offline browser editor

Open [Caiman.html](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman.html) locally. The first example runs automatically. The example chooser includes a score calculation, a grade list, a shopping cart and simulated API handlers. Press ⌘Enter on macOS or Ctrl+Enter on Windows and Linux to run. Use the save control to download the current source as a .cai file.

| Facility | Browser behavior |
|---|---|
| `input` | Enter answers in the result pane. Some sessions may replay earlier answers from the start. |
| `stdin`, `args` | Fill the run options before executing |
| Files and SQLite | Temporary in-memory storage for the current run |
| Routes | Simulated method, path and JSON body. No listening network port. |
| Packages, direct network access, desktop UI, processes and threads | Use the native launcher or VS Code |

A new run starts fresh. The browser limits output and execution. Download edited code before closing the page.

<a id="ch33"></a>

## 33 · Diagnosis and common mistakes

Caiman reports a filename, one-based line and column, category and source excerpt. Native diagnostics and the bundled extension use Korean messages. Start at the first reported location and also check the preceding line for an unclosed string or missing colon.

| Symptom | Fix |
|---|---|
| `Syntax error` | Check the syntax at the caret. Use `print("hello")` and straight quotes. |
| `Indentation` | Align sibling lines, avoid mixing tabs and spaces, and indent the first line after a block header. |
| `else` required | A pick that produces a value needs a final fallback. |
| Missing `as` | Write `each scores as n:` and put the filter after the binding. |
| Invalid count | Convert numeric text with `number` and check for a whole number of at least zero. |
| Unknown name or `NameError` | Check spelling, quotes, imports and whether a loop binding has already gone out of scope. |
| A calculation stops at two slashes | Use `floorDiv(a,b)` for floor division. |
| Unexpected null | A plain dictionary returns null for an absent key. Check spelling and membership. |
| `IndexError` | Check the length and remember zero-based indexing. |
| `Read error` | Check quoted module paths relative to the importing file, encoding and circular imports. |
| `ModuleNotFoundError` | Compare `./caiman doctor` with the project environment and install the package there. |
| No response from a server | Confirm the port in the startup line, method, path and whether another process owns the port. |
| The AI command cannot select a model | Use the syntax reference and a separate assistant, or connect an available VS Code model. |
| A program waits for input | Focus the program terminal. End standard input with Ctrl+D on an empty line. |

<a id="ch34"></a>

## 34 · Compatibility, limits and source map

Caiman compiles its own tokens and syntax tree into a CPython AST. It can call Python packages and share native values. Source-level tools that parse Python directly may need a Python wrapper. Compatibility depends on the selected interpreter, platform and package. Python source files retain their original syntax.

### Existing Caiman programs

The 2.0 brace style and 2.1 colon style remain readable. Existing `function add(a,b):`, `if (condition):`, `for (item of items):` and `while (test):` forms are supported. An old three-part loop such as `for (i = 0; i < 10; i += 2):` executes initialization once, tests before each iteration and updates before the next test, including after continue. The two separators are required even when one or more parts are omitted.

The VS Code command **`caiman.indentBlocks`** converts structural braces. Inspect the result before saving. You can undo it with ⌘Z. For new code, favor equations, pick, when, repeat and each.

### Limits

| Area | Limit or requirement |
|---|---|
| Source | UTF-8, at most 4 MiB per file, 400,000 tokens and up to 170 physical delimiter levels. Deep expressions may hit a lower recursion limit. |
| Local import graph | Up to 256 units including the main program and 32 Mi characters of source |
| Native server | Defaults to 127.0.0.1. Request bodies up to 1 MiB and up to 32 simultaneous connections. |
| HTTP client | Response body up to 16 MiB |
| Browser | Output bounded at 256 KiB and execution limited |
| Interpreter | Python 3.11+, generic syntax 3.12+, type defaults 3.13+, t-strings 3.14+ |

### Implementation map

[Tokens](caiman_lang/lex.py) · [Indentation](caiman_lang/blocks.py) · [Statements](caiman_lang/parser.py) · [Selection and iteration](caiman_lang/flow.py) · [Expressions](caiman_lang/expressions.py) · [Compiler](caiman_lang/compiler.py) · [Values](caiman_lang/values.py) · [Runtime](caiman_lang/runtime.py) · [Modules](caiman_lang/imports.py) · [Routing](caiman_lang/routes.py) · [CLI](caiman_lang/cli.py) · [Debugger](caiman_lang/debug.py) · [Formatter](caiman_lang/formatter.py) · [Tests](tests/)

<a id="appendix"></a>

## Advanced appendix · Syntax index and exercises

Change one expression at a time. Use `./caiman check practice.cai` to check syntax and `./caiman practice.cai` to run it. Each example is a separate runnable program.
| Syntax | Purpose | Chapters |
|---|---|---|
| `=`, `+=`, `++`, `--`, `:=`, `del` | Assignment, updates, deletion | [03](#ch03) · [05](#ch05) · [22](#ch22) |
| `!`, `&&`, `\|\|`, `??`, `??=`, `? :` | Logic and defaults | [05](#ch05) · [06](#ch06) |
| `pick`, `when`, `else` | Decisions | [06](#ch06) |
| `repeat`, `until`, `while`, `break`, `continue` | Iteration control | [07](#ch07) |
| `each`, `as`, `where`, `..` | Sources, filters, spans | [07](#ch07) · [22](#ch22) |
| `return`, `lambda`, `*`, `**`, `/`, `@` | Functions and parameters | [11](#ch11) · [21](#ch21) |
| `class`, `extends`, `init`, `this`, `super` | Classes | [20](#ch20) |
| `global`, `nonlocal` | Scope | [11](#ch11) · [21](#ch21) |
| `import`, `from`, `as`, `py` | Modules and packages | [14](#ch14) · [28](#ch28) |
| `GET`, `POST`, `req`, `response`, `listen` | HTTP services | [18](#ch18) · [19](#ch19) · [29](#ch29) |
| `try`, `catch`, `catch*`, `throw`, `finally`, `with` | Exceptions and cleanup | [13](#ch13) · [24](#ch24) |
| `match`, `case`, `default`, `_` | Patterns | [24](#ch24) |
| `yield`, `yield from`, `async`, `await` | Generators and async | [25](#ch25) · [26](#ch26) |
| `type`, `[T]`, `@dataclass` | Types and annotations | [27](#ch27) |
| `assert`, `test`, `check`, `fmt` | Verification and formatting | [31](#ch31) |
| `if`, `for`, `of`, `function` | Compatibility | [34](#ch34) |
### 1. Default only missing values

Use `??=` on an existing simple name. The existing zero survives. The missing limit becomes 10. The assignment expression `:=` stores the length and lets the comparison use it immediately.
~~~caiman
config = {count: 0}
count = config.count
count ??= 5
limit = config.limit ?? 10
when (size := len([1, 2, 3])) > 2:
    print(count, limit, size)  // 0 10 3
~~~

### 2. Assignment and deletion

A chained assignment evaluates the right side once. Tuple assignment computes the right side before storing it. Replacing a slice can change the length. Use `del` on a name, element, slice or object field.
~~~caiman
left = right = 2
left, right = right, left + 3
row = [left, right, 99]
row[1:2] = [7, 8]
del row[-1]
print(row)  // [2, 7, 8]
~~~

### 3. Classify first and filter later

The equation chooses a label. The first each builds an array of new objects. The second excludes negative numbers. Change the filter to `row.label == "digit"` to keep only the row for 3.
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

### 4. Make a class work with len and sum

The length protocol supplies a size. The iteration protocol supplies items to sum. The class method constructs an instance through its implicit receiver `cls`. The static method takes only its declared parameters.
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

### 5. Preserve an original exception

Use `throw newError from cause` to attach the original failure. Catch the typed exception to inspect `err.__cause__`. Expect `invalid count true`.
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

### 6. Collect filtered asynchronous results

The asynchronous loop waits for each item, filters for even numbers and squares those numbers. To process an unbounded stream one item at a time, use an async each statement without assigning the whole result to an array.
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

### 7. Type aliases, defaults and bounds

This example requires **Python 3.13 or later**. `T = int` supplies a default type argument. `T: int` expresses an upper bound. Type declarations describe expected usage. Use an explicit check such as `isinstance(value, int)` for runtime validation.
~~~caiman
type Names = list[str]
type Table[T = int] = dict[str, T]
identity[T: int](x: T): T = x

print(identity(42))
~~~

### 8. Project · Share one calculation between a CLI and a server

Add paid order lines only. Waive shipping for an empty total or a subtotal of at least 5,000. The output contains a paid line count, the subtotal and the final amount due. The example assumes validated rows with nonnegative integer prices and positive integer quantities.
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

The first line is `{"count":1,"due":5000,"total":5000}`. Successful assertions are silent. Raise the threshold to 5001 and observe which boundary test fails.

For the next step, put only the `summarize` function in `billing.cai`. Import it with `import "billing.cai" as bill`. A CLI can use `print(json.stringify(bill.summarize(json.parse(stdin()))))`. In a server, place `return bill.summarize(req.body)` under `POST "/summary":` and end the file with `listen(8080)`. The bundled [validation module](examples/orders.cai), [CLI](examples/report.cai) and [server](examples/api.cai) demonstrate the same project structure using totals before shipping.

[Back to contents](#contents)
