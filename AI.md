# Caiman 3 reference for AI assistants

Caiman is a small dynamic language with its own interpreter. It is not Python or JavaScript: use only what is listed here. Files end in `.cai`.

## Rules that differ from other languages

- Comment: `-- text`. There is no `#`, `//` or `/* */` comment.
- `let x = 1` creates, `x = 2` changes, `const X = 1` never changes. Using a name without `let` is an error.
- Blocks start on a new line and close with `end`. A one-line body follows `=>` on the same line and has no `end`. There are no colons or braces around blocks.
- Conditions must be `true` or `false`: write `count(xs) > 0`, `x != null`.
- `text + number` is an error: write `"{n} items"`. `"..."` inserts `{expr}`; write `\{` for a brace. `'...'` is raw. `"""` spans lines.
- Print with `print(a, b)`. Return with `give x`. Length is `count(x)`.
- `/` is exact, `7 div 2` is 3, `7 % 2` is 1, `2 ^ 10` is a power.
- Missing map key: `null`. Position outside a list: error, except in `xs[9] ?? other`.
- Not in the language: classes, `import`, `async`, `switch`, `for`, `elif`, `return`, `break`, `i++`, `**`, comparison chains such as `1 < x < 5`, packages, regular expressions.

## Syntax

~~~caiman
let [n, x, score, line] = [5, 3, 85, "12"]
let [items, ages, pairs] = [["a", "b"], {Ada: 36}, [[1, 2], [3, 4]]]

when n > 0
    print("positive")
else when n == 0
    print("zero")
else
    print("negative")
end
when n > 3 => print("big")           -- one line, no end
else => print("small")

let grade = pick score            -- a value from pick needs else
    >= 90, 100 => "A"             -- values, comparisons, ranges, `in list`, `is Kind`
    80..<90 => "B"
    else => "C"
end
let size = pick                   -- without a subject: full conditions
    n > 100 => "big"
    else => "small"
end

each items as item => print(item)
each items as item, i             -- position from 0
    when item == null => skip     -- next round
    when i > 10 => stop           -- leave the loop
end
each ages as name, age => print(name, age)
each pairs as [a, b] => print(a + b)
each items as {name, price} => print(name, price)
let squares = each 1..5 as n where n != 3 => n ^ 2     -- builds a list
repeat 3 as i => print(i)
while x > 0 => x -= 1
until x == 3 => x += 1

fun add(a, b = 1) => a + b
fun total(...numbers)
    let sum = 0
    each numbers as n => sum += n
    give sum
end
let double = x => x * 2           -- also (a, b) => a + b
let f = fun (x)
    give x + 1
end

kind Animal(name)                 -- parameters become fields
    let sound = "..."
    fun speak() => "{my.name}: {my.sound}"
end
kind Dog(name) from Animal(name)
    let sound = "Woof"
    fun speak() => base.speak() + "!"
    fun text() => "Dog {my.name}" -- how print shows it
end
let d = Dog("Rex")                -- d is Animal == true

try
    fail "broken"                 -- or fail {code: 7}
rescue err
    print(err.message, err.kind, err.line, err.value)
always
    print("runs in every case")
end
let parsed = try number(line) else 0

test "adding"                     -- run with: caiman test file.cai
    check add(2, 3) == 5, "optional message"
end

serve 8080                        -- serve 8080, "0.0.0.0" for other computers
    GET "/hello/:name" => {hello: req.params.name}
    POST "/notes"
        when typeof(req.body) != "map" => give reply(400, {error: "send JSON"})
        give reply(201, req.body)
    end
end
~~~

- Files: `use "tools.cai" as tools`, then `tools.name`. The path starts from the file with `use`. Names starting with `_` are private.
- Ranges: `1..5` includes 5, `0..<5` does not, `10..0 by -2`. Parts: `xs[1..3]`, `xs[..<2]`, `xs[2..]`, `xs[-1]`, also for text.
- Maps: `{name: "Ada", "two words": 1, [key]: 2, ...other}`, `m.name`, `m["two words"]`, `key in m`. `{name}` means `{name: name}`.
- Lists: `[1, ...more]`, `a + b`, `x in xs`, `x !in xs`.
- Unpacking: `let [a, b] = xs`, `let [first, ...others] = xs`, `let {name, age} = m`, swap with `[a, b] = [b, a]`.
- Operators: `&& || !`, `a ?? b` (when null), `c ? a : b`, `a?.b`, `== != < <= > >=`, `x is Dog`, `+= -= *= /= %=`.
- A line that starts with `.`, `&&`, `||`, `??`, `?` or `:` continues the line before it.
- `req` has `method`, `path`, `params`, `query`, `headers`, `body`. JSON bodies are already parsed. A map or list is answered as JSON, text as plain text or HTML, `null` as 204.

## Built in

**Functions**

- `print(value, ...)`: Shows the values with a space between them and starts a new line. `print()` leaves an empty line.
- `ask(prompt = "") -> text`: Shows the prompt and reads one line. Fails when there is no more input.
- `number(value) -> number`: Turns text into a number. Fails if it is not one.
- `text(value) -> text`: Turns any value into text.
- `typeof(value) -> text`: "number", "text", "bool", "null", "list", "map", "range", "fun", or the name of a kind.
- `count(value) -> number`: Number of characters, items, or keys.
- `write(value)`: Prints without a line break.
- `warn(value)`: Prints a line to the error output.
- `exit(code = 0)`: Ends the program at once.
- `list(value) -> list`: Makes a list from a range, text, or map keys, or copies a list.
- `min(a, b, ...) -> value`: The smallest value. Also takes one list.
- `max(a, b, ...) -> value`: The largest value. Also takes one list.
- `args -> list`: The words after the file name on the command line.
- `env(name) -> text`: An environment variable, or null.
- `readall() -> text`: Everything on the standard input.
- `reply(status, body = null, headers = {}) -> reply`: An answer from a `serve` route with its own status or headers.

**Methods of numbers**

- `round(places = 0) -> number`: Rounds. A half goes away from zero.
- `floor() -> number`: The whole number below.
- `ceil() -> number`: The whole number above.
- `abs() -> number`: The value without its sign.
- `sqrt() -> number`: The square root.
- `whole() -> bool`: Is it a whole number?
- `clamp(low, high) -> number`: Keeps the value between two limits.
- `fixed(places) -> text`: Text with exactly that many decimals.
- `commas(places = as needed) -> text`: Text with a comma between thousands.
- `char() -> text`: The character with this code.

**Methods of text**

- `upper() -> text`: In capital letters.
- `lower() -> text`: In small letters.
- `trim() -> text`: Without spaces at both ends.
- `split(separator = spaces) -> list`: Cuts into a list of texts.
- `lines() -> list`: A list of the lines.
- `chars() -> list`: A list of the characters.
- `has(text) -> bool`: Is this text inside?
- `starts(text) -> bool`: Does it start with this text?
- `ends(text) -> bool`: Does it end with this text?
- `index(text) -> number`: First position of this text, or null.
- `count(text) -> number`: How many times it appears.
- `replace(old, new) -> text`: Changes every `old` to `new`.
- `repeat(times) -> text`: The text several times in a row.
- `reverse() -> text`: From the end to the start.
- `padleft(width, fill = " ") -> text`: Fills the left side up to the width.
- `padright(width, fill = " ") -> text`: Fills the right side up to the width.
- `code() -> number`: The number of the first character.

**Methods of lists and ranges**

- `add(value, ...)`: Adds at the end.
- `insert(index, value)`: Puts a value before this position.
- `remove(index) -> value`: Takes out the item at this position.
- `pop() -> value`: Takes out the last item.
- `shift() -> value`: Takes out the first item.
- `drop(value) -> bool`: Removes the first item equal to this. Tells if there was one.
- `clear()`: Removes everything.
- `first() -> value`: The first item, or null.
- `last() -> value`: The last item, or null.
- `has(value) -> bool`: Is it in the list? The same as `value in list`.
- `index(value) -> number`: First position of the value, or null.
- `copy() -> list`: A separate list with the same items.
- `reverse() -> list`: A list in reverse order.
- `map(fun) -> list`: What the function gives for each item.
- `keep(test) -> list`: The items for which the test is true.
- `find(test) -> value`: The first item that passes the test, or null.
- `any(test) -> bool`: Does at least one item pass?
- `all(test) -> bool`: Do all items pass?
- `count(value or test) -> number`: How many items are equal to it or pass the test.
- `fold(start, fun) -> value`: Combines all items: `fun(result, item)`.
- `sum() -> number`: All numbers added together.
- `sort(key = the item) -> list`: A sorted list. The key function gives the value to compare.
- `min() -> value`: The smallest item.
- `max() -> value`: The largest item.
- `join(separator = "") -> text`: One text from all items.
- `unique() -> list`: Each value once.
- `group(key) -> map`: A map from each key to a list of its items.
- `zip(other) -> list`: Pairs of items at the same position.
- `flat() -> list`: Takes the items out of inner lists.

**Methods of maps**

- `keys() -> list`: A list of the keys, in the order they were added.
- `values() -> list`: A list of the values.
- `pairs() -> list`: A list of `[key, value]`.
- `has(key) -> bool`: Is there such a key? The same as `key in map`.
- `get(key, default = null) -> value`: The value, or the default when the key is missing.
- `remove(key) -> value`: Removes the key and gives its value.
- `clear()`: Removes everything.
- `copy() -> map`: A separate map with the same content.

**Module math**

- `math.sin(x), math.cos(x), math.tan(x)`: Angles are in radians.
- `math.asin(x), math.acos(x), math.atan(x), math.atan2(y, x)`: The inverse functions.
- `math.exp(x), math.log(x), math.log2(x), math.log10(x)`: Powers of e and logarithms.
- `math.hypot(x, y)`: The long side of a right triangle.
- `math.pi, math.e`: The constants.

**Module random**

- `random.number() -> number`: From 0 up to, but not including, 1.
- `random.int(low, high) -> number`: A whole number, both ends included.
- `random.pick(list) -> value`: One item.
- `random.shuffle(list) -> list`: A shuffled copy.
- `random.seed(number)`: Makes the same sequence every time.

**Module time**

- `time.now() -> number`: Seconds since 1970.
- `time.clock() -> number`: Seconds for measuring how long something takes.
- `time.text(seconds = now) -> text`: Local date and time, such as `2026-01-31 09:30:00`.
- `time.date(seconds = now) -> map`: `year`, `month`, `day`, `hour`, `minute`, `second`, `weekday` (1 is Monday).
- `time.sleep(seconds)`: Waits.

**Module json**

- `json.parse(text) -> value`: Reads JSON.
- `json.text(value, pretty = false) -> text`: Writes JSON. `true` puts each item on its own line.

**Module bit**

- `bit.and(a, b), bit.or(a, b), bit.xor(a, b), bit.not(a)`: Work on 32-bit whole numbers.
- `bit.left(a, places), bit.right(a, places)`: Move the bits.

**Module file**

- `file.read(path) -> text`: The whole file, in UTF-8.
- `file.write(path, text), file.append(path, text)`: Replace the file, or add at its end.
- `file.exists(path), file.isfolder(path) -> bool`: Is it there? Is it a folder?
- `file.size(path) -> number`: Size in bytes.
- `file.list(path) -> list`: Names in a folder, sorted.
- `file.folder(path)`: Creates a folder and the folders above it.
- `file.remove(path)`: Deletes a file or an empty folder.

**Module http**

- `http.get(url, options = {}) -> map`: Gives `{status, headers, body}`. Options: `headers`, `timeout` in seconds.
- `http.post(url, body, options = {}) -> map`: Sends text, or a map or list as JSON.
- `http.request(method, url, options = {}) -> map`: Any method. The body goes in the `body` option.

**Module system**

- `system.run(command, input = "") -> map`: Runs a program given as a list of texts. Gives `{code, out, err}`.

## Example

~~~caiman
-- The total amount for each region in a CSV file
when count(args) != 1
    warn("usage: caiman sales.cai FILE")
    exit(2)
end
let [header, ...rows] = file.read(args[0]).trim().lines().map(line => line.split(","))
let region = header.index("region")
let amount = header.index("amount")
let groups = rows.group(row => row[region])
each groups.keys().sort() as name
    let total = groups[name].map(row => number(row[amount])).sum()
    print(name.padright(10), total.commas())
end
~~~
