#!/bin/sh
# The rest of this executable is a Python zip application.
set -e
action=$1
pick_caiman_python() {
    if [ -n "$CAIMAN_PYTHON" ]; then
        test -x "$CAIMAN_PYTHON" || { echo "CAIMAN_PYTHON 경로를 확인하세요." >&2; return 2; }
        printf '%s\n' "$CAIMAN_PYTHON"
        return
    fi
    for candidate in python3.14 python3.13 python3.12 python3.15 python3.11 python3; do
        path=$(command -v "$candidate" || true)
        if [ -n "$path" ] && [ -x "$path" ] && "$path" -I -B -S -c 'import sys;sys.exit(sys.version_info[:2] < (3,11))' </dev/null >/dev/null 2>&1; then
            printf '%s\n' "$path"
            return
        fi
    done
    echo "Caiman에는 Python 3.11 이상이 필요해요. 절대 경로를 CAIMAN_PYTHON으로 지정할 수 있어요." >&2
    return 2
}
case "$action" in
    check|--check|fmt|--help|--version|-v|-h)
        test -n "$CAIMAN_PYTHON" || PATH=/opt/homebrew/bin:/usr/local/bin:/usr/bin:/bin:$PATH
        py=$(pick_caiman_python)
        exec "$py" -B -I -S -u "$0" "$@" ;;
esac
if [ -z "$CAIMAN_PYTHON" ]; then
    dir=$PWD
    if [ "$action" = "watch" ] || [ "$action" = "debug-adapter" ]; then
        script=$2
    else
        script=$action
    fi
    if [ -f "$script" ] && [ "$script" != "-" ]; then
        dir=$(cd -P -- "$(dirname -- "$script")" && pwd)
    fi
    # Detect project environments next to the script or in its project root.
    for root in "$dir" "$dir/.." "$dir/../.." "$PWD"; do
        if [ -f "$root/.venv/pyvenv.cfg" ] && [ -x "$root/.venv/bin/python" ]; then
            CAIMAN_PYTHON="$root/.venv/bin/python"
            break
        fi
    done
    if [ -z "$CAIMAN_PYTHON" ] && [ -n "$VIRTUAL_ENV" ] && [ -x "$VIRTUAL_ENV/bin/python" ]; then
        CAIMAN_PYTHON="$VIRTUAL_ENV/bin/python"
    fi
fi
PATH=$PATH:/opt/homebrew/bin:/usr/local/bin
py=$(pick_caiman_python)
exec "$py" -B -I -u "$0" "$@"
exit 2
