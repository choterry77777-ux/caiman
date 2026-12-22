# Caiman for VS Code

Run, check, format and test [Caiman](https://caiman.cholab.kr/) programs. The extension contains the interpreter for macOS and Linux, so there is nothing else to install.

- **Run** the open file with the play button or ⌘⌥R (Ctrl+Alt+R on Linux). Type input in the terminal. Stop with ⌘⌥. (Ctrl+Alt+.).
- **Mistakes** are underlined while you type.
- **Format Document** (⇧⌥F) fixes the indentation.
- **Completion and hover** describe all built-in functions, modules and methods.
- **Run Tests in File** runs the `test` blocks.
- **Go to Definition** and the outline work within a file.
- **Copy Language Reference for AI** copies a short description of Caiman to paste before a question to an AI assistant.

Menus and messages appear in English, Korean, Japanese, Chinese or Russian, following the language of VS Code.

## Install

Download the `.vsix` file from [caiman.cholab.kr](https://caiman.cholab.kr/download/) or [GitHub](https://github.com/choterry77777-ux/caiman/releases). In VS Code open **Extensions**, choose **… → Install from VSIX** and select the file.

## Settings

| Setting | Meaning |
|---|---|
| `caiman.path` | Program used to run files. Leave it empty to use the one in the extension. |
| `caiman.diagnostics` | Show mistakes while typing. On by default. |

On Windows, open the folder in WSL to run programs. Checking and formatting work everywhere.

Programs run with your rights, so running needs a trusted workspace. Checking and formatting use a separate WebAssembly build that cannot reach your files.
