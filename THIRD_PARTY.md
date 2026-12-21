# Third-party components

Caiman's own code is available under the [MIT License](LICENSE). Third-party components retain their own terms.

## Offline browser editor

`Caiman.html` embeds the JavaScript loader, WebAssembly runtime, Python standard-library archive, and package metadata from Pyodide 314.0.8. The upstream runtime assets are encoded without changes. The [worker](web/worker.js) and [Python host](web/runner.py) provide the Caiman integration.

- [Pyodide 314.0.8 source](https://github.com/pyodide/pyodide/tree/314.0.8) and [Mozilla Public License 2.0](licenses/PYODIDE.txt).
- [CPython source](https://github.com/python/cpython) and [Python license and historical notices](licenses/PYTHON.txt).

The generated HTML includes these notices in the `licenses` data block. The CLI, Python zip application, and VS Code extension use the Python interpreter installed on the user's machine.

## Integration references

- [Pyodide JavaScript API](https://pyodide.org/en/stable/usage/api/js-api.html)
- [VS Code debugger extension guide](https://code.visualstudio.com/api/extension-guides/debugger-extension) and [Debug Adapter Protocol](https://microsoft.github.io/debug-adapter-protocol/overview)
- Optional examples use separately installed [Python packages](examples/packages/requirements.txt), including [FastAPI](https://fastapi.tiangolo.com/) and [Flask-Login](https://flask-login.readthedocs.io/en/latest/).
