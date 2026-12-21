# Caiman

[Website](https://caiman.cholab.kr/) · [Download 2.2.0](https://github.com/choterry77777-ux/caiman/releases/tag/v2.2.0) · [English guide](GUIDE.en.md) · [Korean guide](GUIDE.ko.md) · [MIT license](LICENSE)

Caiman is a programming language for command-line tools and HTTP services. Use `pick` to choose a value, `each` to work through a collection, and `GET` or `POST` to define an HTTP route.

~~~caiman
grade(score) = pick score:
    >= 90: "A"
    >= 80: "B"
    else: "C"

scores = [73, 85, 92]
each scores as score where score >= 80:
    print(score, grade(score))
~~~

This prints `85 B` and `92 A`. Change the cutoff to 70 to include the third grade.

## Try Caiman

- [Open the playground](https://caiman.cholab.kr/play/) to edit a program in your browser.
- [Download the macOS bundle](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman-2.2.0-Mac-r2.zip) for the CLI, VS Code extension, offline editor, examples, and documentation.
- [Install the VS Code extension](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman-2.2.0-r2.vsix) with **Extensions → Install from VSIX**. Open a `.cai` file and press **⌘⌥R** on macOS. See the [extension guide](vscode/README.md) for debugging and code completion.
- [Download the standalone editor](https://github.com/choterry77777-ux/caiman/releases/download/v2.2.0/Caiman.html) and open it in a modern browser for offline use.

Local execution requires CPython 3.11 or newer. We recommend Python 3.14 for all examples in the guides. The browser editor includes its own Python runtime.

## Build and run

The compiler turns indented `.cai` files into CPython syntax trees. The compiler and command-line tools use the Python standard library. Run these commands on macOS or Linux.

~~~sh
git clone https://github.com/choterry77777-ux/caiman.git
cd caiman
python3 scripts/build.py
./caiman -e 'print("Hello, Caiman!")'
./caiman test examples
~~~

The build produces a POSIX executable called `caiman` and a Python zip application called `caiman.pyz`. To select an interpreter explicitly, run `python3.14 caiman.pyz --help`. If you downloaded the macOS bundle, both executables are ready to use in the extracted folder.

## Write an HTTP service

Save this as `hello.cai` and run `./caiman hello.cai`.

~~~caiman
GET "/hello/:name":
    greeting = req.query.greeting ?? "Hello"
    return {message: greeting + ", " + req.params.name + "!"}

listen(8080)
~~~

In another terminal, run `curl http://127.0.0.1:8080/hello/Alex` to get a JSON greeting. Try adding `?greeting=Hi` to the URL. Stop the local development server with Ctrl+C.

## Explore the language

| Goal | Source | Run from the repository root |
| --- | --- | --- |
| Process CSV input | [sales.cai](examples/sales.cai) | `./caiman examples/sales.cai --min 2000 --json` |
| Call a Python module | [bridge.cai](examples/bridge.cai) and [tax.py](examples/tax.py) | `./caiman examples/bridge.cai` |
| Test orders, stock, retries, and refunds | [test_shop.cai](examples/test_shop.cai) | `./caiman test examples/test_shop.cai` |
| Build an API backed by SQLite | [notes_api.cai](examples/notes_api.cai) | `./caiman examples/notes_api.cai notes.sqlite3 8080` |
| Run concurrent tasks | [async.cai](examples/async.cai) | `./caiman examples/async.cai` |
| Check your environment | [CLI](caiman_lang/cli.py) | `./caiman doctor` |

The [guide](GUIDE.en.md) covers syntax, modules, testing, debugging, async functions, and Python integration. The [AI reference](AI.md) has short examples for code assistants. [Optional examples](examples/packages/) use third-party packages in a local virtual environment.

## Develop and test

| Command | Requirements and result |
| --- | --- |
| `make test` | Rebuild the CLI and run compiler, HTTP, debugger, and example tests. The HTTP tests use temporary local ports. |
| `node --test tests/ai.test.js` | Exercise suggestions with a simulated provider on Node.js 20 or later. |
| `make extension` | Package the extension with Node.js and `vsce` from `@vscode/vsce`. |
| `make test-editor` | Run VS Code integration tests on macOS using a temporary profile. |
| `npm ci --ignore-scripts`, then `make web` | Build the standalone HTML editor from the pinned Pyodide package. |
| `make guide` | Build the offline Korean HTML guide using `markdown-it-py` 4. |
| `make check-guide` | Run the English guide examples with Python 3.14. Pass `GUIDE.ko.md` to `scripts/check-guide.py` to check the Korean edition. |

The [parser](caiman_lang/parser.py), [compiler](caiman_lang/compiler.py), [runtime](caiman_lang/runtime.py), [development tools](scripts/), and [test suite](tests/) are included in this repository.

## Execution and licensing

Local programs run with your operating system permissions. Only run code and dependencies you trust. Browser sessions use temporary files and simulate HTTP requests.

Caiman's original code, documentation, and examples are available under the [MIT License](LICENSE). Python and Pyodide retain their own licenses. See [third-party notices](THIRD_PARTY.md).
