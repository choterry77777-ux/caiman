# Caiman

[English](README.md) · [한국어](README.ko.md) · [日本語](README.ja.md) · [Русский](README.ru.md)

Caiman 是一门小巧的语言，用来编写脚本、命令行工具和 Web 服务。它和 Python 一样容易学，语法则自成一体。运行程序是一个用 C 编写的可执行文件，不需要安装其他东西。

[网站](https://caiman.cholab.kr/zh/) · [在浏览器中试用](https://caiman.cholab.kr/zh/play/) · [下载](https://caiman.cholab.kr/zh/download/) · [指南](GUIDE.zh.md)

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

输出：

~~~text
Ada: excellent
Lin: try again
Kai: pass
Best score: 91
~~~

## 特点

- 写错名字、漏写 `end`、值的类型不对时，会指出代码中的位置，并用简单的话说明。消息支持中文、英文、韩文、日文和俄文。
- 文本中可以直接放入值：`"{name}: {price * 2}"`。还有列表、映射、范围、函数、自定义种类和错误处理。
- 内置文件、JSON、HTTP 请求、运行其他程序、日期和随机数。
- Web 服务是语言的一部分：在 `serve 8080` 中编写 `GET` 和 `POST`。
- 自带 `caiman test`、`caiman check`、`caiman fmt` 和 VS Code 扩展。
- [单个 HTML 文件的编辑器](https://caiman.cholab.kr/files/caiman-3.0.0.html)：可离线使用，同样支持五种语言。

## 安装

Mac：

~~~sh
curl -fLO https://caiman.cholab.kr/files/caiman-3.0.0-macos.zip
unzip caiman-3.0.0-macos.zip
./caiman-3.0.0/caiman caiman-3.0.0/examples/hello.cai
~~~

Linux 请从[下载页面](https://caiman.cholab.kr/zh/download/)获取 `caiman-3.0.0-linux-x64.tar.gz` 或 `caiman-3.0.0-linux-arm64.tar.gz`。Windows 请使用 WSL。VS Code 扩展是 `caiman-3.0.0.vsix`，请选择 **扩展 → … → 从 VSIX 安装**。

从源代码构建需要 C 编译器（clang 或 gcc）和 `make`：

~~~sh
git clone https://github.com/choterry77777-ux/caiman.git
cd caiman
make
./caiman examples/cart.cai
sudo make install
~~~

## 示例

- [greet.cai](examples/greet.cai): 输入，以及随时间变化的问候
- [guess.cai](examples/guess.cai): 猜数字游戏
- [words.cai](examples/words.cai): 文件中最常见的单词
- [sales.cai](examples/sales.cai): 汇总 CSV 文件
- [todo.cai](examples/todo.cai): 保存为 JSON 的待办清单
- [shapes.cai](examples/shapes.cai): 对象的种类，附[测试](examples/shapes_test.cai)
- [notes.cai](examples/notes.cai): 使用 JSON 文件的 Web 服务

## 开发 Caiman

运行程序的源代码在 [src](src)：`lex.c` 和 `parse.c` 读取代码，`compile.c` 把它转换成字节码，`vm.c` 负责执行。浏览器版本在 [wasm](wasm)。`make test` 运行全部测试，包括指南中的每个示例。`make test-asan` 开启内存检查后再运行一遍，`make test-server` 测试 HTTP 服务器和命令行。

## Caiman 2

Caiman 3 是一门新语言。原先运行在 Python 上的 Caiman 2 程序需要修改，请参阅[从 Caiman 2 迁移](GUIDE.zh.md#two)。Caiman 2.2 仍可从[发布页面](https://github.com/choterry77777-ux/caiman/releases/tag/v2.2.0)下载。

MIT 许可证，见 [LICENSE](LICENSE)。
