# Caiman

[한국어](README.ko.md) · [日本語](README.ja.md) · [简体中文](README.zh.md) · [Русский](README.ru.md)

Caiman is a small language for scripts, command-line tools and web services. It is about as easy to learn as Python, with a syntax of its own. The interpreter is one program written in C, with nothing else to install.

[Website](https://caiman.cholab.kr/) · [Try it in the browser](https://caiman.cholab.kr/play/) · [Download](https://caiman.cholab.kr/download/) · [Guide](GUIDE.en.md)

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

This prints:

~~~text
Ada: excellent
Lin: try again
Kai: pass
Best score: 91
~~~

## What you get

- Mistakes in names, missing `end`s and wrong types are explained in plain words, with the place in your code. Messages come in English, Korean, Japanese, Chinese and Russian.
- Text with values inside: `"{name}: {price * 2}"`. Lists, maps, ranges, functions, your own kinds of objects, and errors you can handle.
- Files, JSON, HTTP requests, other programs, dates and random numbers are built in.
- A web service is part of the language: `serve 8080` with `GET` and `POST`.
- `caiman test`, `caiman check` and `caiman fmt` come with it, and so does a VS Code extension.
- [Editor in one HTML file](https://caiman.cholab.kr/files/caiman-3.0.0.html): works offline, in the same five languages.

## Install

On a Mac:

~~~sh
curl -fLO https://caiman.cholab.kr/files/caiman-3.0.0-macos.zip
unzip caiman-3.0.0-macos.zip
./caiman-3.0.0/caiman caiman-3.0.0/examples/hello.cai
~~~

For Linux, take `caiman-3.0.0-linux-x64.tar.gz` or `caiman-3.0.0-linux-arm64.tar.gz` from the [downloads](https://caiman.cholab.kr/download/). On Windows, use WSL. The VS Code extension is `caiman-3.0.0.vsix`: choose **Extensions → … → Install from VSIX**.

From source, you need a C compiler (clang or gcc) and `make`:

~~~sh
git clone https://github.com/choterry77777-ux/caiman.git
cd caiman
make
./caiman examples/cart.cai
sudo make install
~~~

## Examples

- [greet.cai](examples/greet.cai): Input and the time of day
- [guess.cai](examples/guess.cai): A guessing game
- [words.cai](examples/words.cai): The most common words in a file
- [sales.cai](examples/sales.cai): Sums from a CSV file
- [todo.cai](examples/todo.cai): A to-do list saved as JSON
- [shapes.cai](examples/shapes.cai): Kinds of objects, with [tests](examples/shapes_test.cai)
- [notes.cai](examples/notes.cai): A web service with a JSON file

## Working on Caiman

The interpreter is in [src](src): `lex.c` and `parse.c` read the code, `compile.c` turns it into bytecode, and `vm.c` runs it. [wasm](wasm) has the browser version. `make test` runs the tests, including every example in the guides. `make test-asan` repeats them with memory checks, and `make test-server` tests the HTTP server and the command line.

## Caiman 2

Caiman 3 is a new language. Programs for Caiman 2, which ran on Python, need changes: see [Moving from Caiman 2](GUIDE.en.md#two). Caiman 2.2 stays available as a [release](https://github.com/choterry77777-ux/caiman/releases/tag/v2.2.0).

MIT license. See [LICENSE](LICENSE).
