# Caiman 2.2 code generation reference

Write UTF-8 Caiman source for a .cai file. Use the syntax below. Prefer equations, pick, when, repeat and each. Ordinary assignment is =. Output must use print(...) as its own statement. Strings may use single or double straight quotes. A colon begins a block with four spaces of indentation.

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

## Example of filtering and collecting

~~~caiman
grade(score) = pick score:
    >= 90: "A"
    >= 80: "B"
    else: "C"

scores = [70, 81, 92]
passed = each scores as n where n >= 80: n
print(passed)
~~~

## CLI and HTTP

Use args, stdin(), env("NAME"), fs.read(path), json.parse(text) and json.stringify(data). Use try and catch (err) for exceptions. Import Python modules by name and local modules in quotes. Declare HTTP routes at the top level with one listen call at the end.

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

Verify a saved file with ./caiman check main.cai. Do not claim to have run a command unless you ran it.
