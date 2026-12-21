# Caiman Language for VS Code

Run, check, format, and debug `.cai` files in VS Code. The extension includes a launcher and requires CPython 3.11 or later. The 2.2 release has been tested on macOS.

## First program

1. Download the VSIX from [Caiman releases](https://github.com/choterry77777-ux/caiman/releases).
2. Open **Extensions → Install from VSIX** and select the file.
3. Save the following program as `main.cai`.
4. Use the play button or press **⌘⌥R**. Enter any input in the Caiman terminal.

~~~caiman
add(a, b) = a + b
result = pick add(60, 25):
    >= 80: "Pass"
    else: "Try again"
print(result)
~~~

## Editing and debugging

- Start a block with a colon and indent the next line by four spaces. Shift+Tab ends a level of indentation.
- Use completion suggestions for functions, symbols, `pick`, `repeat`, and `each`. Press F12 to go to a definition or ⇧⌥F to format a document.
- Click beside a line number to place a breakpoint. Press F5 to debug and use F10, F11, or ⇧F11 to step through calls. Watch variables, fields, and constant indexes.
- To pass arguments, select `caiman.runWithArgs` from the editor context menu. Programs run in the active file's directory.
- `caiman.test` runs test functions and `unittest.TestCase` suites. `caiman.doctor` checks the local interpreter and project environment.

The release uses Korean command labels. The command IDs above also appear in Keyboard Shortcuts.

## AI suggestions

Local syntax suggestions work without an AI account. To give another assistant a syntax reference, use `caiman.copyAIReference`. The copy command copies the bundled guide and does not send the current document.

For an optional suggestion, place one cursor in a Caiman file, run `caiman.suggestAI`, and select a model. Review the excerpt before approving a request. The extension can send the reference, up to 510 preceding characters, and up to 170 following characters to your chosen model. Your provider may require a sign-in or charge for usage.

The extension checks the proposed document locally. Review and test any insertion. Press Tab to accept an inline suggestion or Escape to dismiss it.

## Settings

`caiman.pythonPath` selects an absolute Python path. `caiman.executablePath` selects a separate launcher. `caiman.diagnostics` controls live syntax checks. Running programs, debugging, and installing packages require a trusted workspace. Local code runs with your operating system permissions.
