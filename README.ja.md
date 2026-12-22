# Caiman

[English](README.md) · [한국어](README.ko.md) · [简体中文](README.zh.md) · [Русский](README.ru.md)

Caiman は、スクリプト、コマンドラインツール、Web サービスを作るための小さな言語です。Python と同じくらい学びやすく、文法は独自のものです。実行環境は C で書かれた 1 つのプログラムで、ほかに必要なものはありません。

[Web サイト](https://caiman.cholab.kr/ja/) · [ブラウザで試す](https://caiman.cholab.kr/ja/play/) · [ダウンロード](https://caiman.cholab.kr/ja/download/) · [ガイド](GUIDE.ja.md)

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

出力:

~~~text
Ada: excellent
Lin: try again
Kai: pass
Best score: 91
~~~

## 特長

- 名前の間違い、`end` の書き忘れ、種類の違う値などを、コードの場所とともにわかりやすく説明します。メッセージは日本語、英語、韓国語、中国語、ロシア語で表示されます。
- 文字列に値を直接入れられます: `"{name}: {price * 2}"`。リスト、マップ、範囲、関数、自分で定義する種類、エラー処理もあります。
- ファイル、JSON、HTTP リクエスト、ほかのプログラムの実行、日時、乱数が最初から使えます。
- Web サービスは言語の一部です: `serve 8080` の中に `GET` や `POST` を書きます。
- `caiman test`、`caiman check`、`caiman fmt` と VS Code 拡張機能が付いています。
- [1 つの HTML ファイルのエディター](https://caiman.cholab.kr/files/caiman-3.0.0.html): オフラインでも動き、同じ 5 つの言語で使えます。

## インストール

Mac:

~~~sh
curl -fLO https://caiman.cholab.kr/files/caiman-3.0.0-macos.zip
unzip caiman-3.0.0-macos.zip
./caiman-3.0.0/caiman caiman-3.0.0/examples/hello.cai
~~~

Linux では[ダウンロード](https://caiman.cholab.kr/ja/download/)から `caiman-3.0.0-linux-x64.tar.gz` か `caiman-3.0.0-linux-arm64.tar.gz` を入手してください。Windows では WSL を使います。VS Code 拡張機能は `caiman-3.0.0.vsix` です。**拡張機能 → … → VSIX からのインストール** を選んでください。

ソースから作るには、C コンパイラー（clang か gcc）と `make` が必要です。

~~~sh
git clone https://github.com/choterry77777-ux/caiman.git
cd caiman
make
./caiman examples/cart.cai
sudo make install
~~~

## サンプル

- [greet.cai](examples/greet.cai): 入力と時間に合わせたあいさつ
- [guess.cai](examples/guess.cai): 数当てゲーム
- [words.cai](examples/words.cai): ファイルでよく使われている単語
- [sales.cai](examples/sales.cai): CSV ファイルの集計
- [todo.cai](examples/todo.cai): JSON に保存する ToDo リスト
- [shapes.cai](examples/shapes.cai): オブジェクトの種類と[テスト](examples/shapes_test.cai)
- [notes.cai](examples/notes.cai): JSON ファイルを使う Web サービス

## Caiman の開発

実行環境は [src](src) にあります。`lex.c` と `parse.c` がコードを読み、`compile.c` がバイトコードに変え、`vm.c` が実行します。ブラウザ版は [wasm](wasm) にあります。`make test` は、ガイドのすべての例を含むテストを実行します。`make test-asan` はメモリ検査を付けて繰り返し、`make test-server` は HTTP サーバーとコマンドラインを確かめます。

## Caiman 2

Caiman 3 は新しい言語です。Python 上で動いていた Caiman 2 のプログラムは書き換えが必要です。[Caiman 2 からの移行](GUIDE.ja.md#two)をご覧ください。Caiman 2.2 は引き続き[リリース](https://github.com/choterry77777-ux/caiman/releases/tag/v2.2.0)から入手できます。

MIT ライセンスです。[LICENSE](LICENSE) をご覧ください。
