#!/bin/sh
# Installs dist/caiman-*.vsix in a temporary profile and runs tests/vscode/test.js in VS Code.
set -eu
cd "$(dirname "$0")/../.."
: "${CODE:=/Applications/Visual Studio Code.app/Contents/Resources/app/bin/code}"
T="$(cd "$(mktemp -d /tmp/caiman-XXXX)" && pwd -P)"
trap 'rm -rf "$T"' EXIT
mkdir -p "$T/extensions" "$T/work"
export CAIMAN_TEST_ROOT="$T"
"$CODE" --user-data-dir="$T/profile" --extensions-dir="$T/extensions" --install-extension "$PWD"/dist/caiman-*.vsix --force > "$T/install.log" 2>&1 || { cat "$T/install.log"; exit 1; }
"$CODE" --user-data-dir="$T/profile" --extensions-dir="$T/extensions" --extensionDevelopmentPath="$PWD/tests/vscode" --extensionTestsPath="$PWD/tests/vscode/test.js" \
  --skip-welcome --skip-release-notes --disable-updates --disable-telemetry --disable-workspace-trust --new-window --wait "$T/work" > "$T/run.log" 2>&1 || true
cat "$T/results.log" 2>/dev/null || tail -20 "$T/run.log"
grep -q "ALL PASSED" "$T/results.log"
