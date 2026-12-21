#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
: "${CODE:=/Applications/Visual Studio Code.app/Contents/Resources/app/bin/code}"
: "${CAIMAN_TEST_ROOT:=$(mktemp -d)}"
export CAIMAN_TEST_ROOT
mkdir -p "$CAIMAN_TEST_ROOT"
CAIMAN_TEST_ROOT="$(cd "$CAIMAN_TEST_ROOT" && pwd -P)"
p="$CAIMAN_TEST_ROOT"
mkdir -p "$p/extensions" "$p/profile" "$p/test workspace"
echo "Test log: $p/results.log"
"$CODE" --user-data-dir="$p/installer" --extensions-dir="$p/extensions" --install-extension "$PWD/Caiman-2.2.0.vsix" --force >"$p/install.log" 2>&1
"$CODE" --user-data-dir="$p/profile" --extensions-dir="$p/extensions" --extensionDevelopmentPath="$PWD/tests/vscode" --extensionTestsPath="$PWD/tests/vscode/test.js" --skip-welcome --skip-release-notes --disable-updates --disable-telemetry --disable-workspace-trust --verbose --new-window "$p/test workspace" > "$p/run.log" 2>&1 || { cat "$p/results.log"; exit 1; }
cat "$p/results.log"
grep -q "ALL PASSED" "$p/results.log"
