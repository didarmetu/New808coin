#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -ne 2 ]; then
    echo "Usage: $0 DAEMON QT_WALLET"
    exit 1
fi

DAEMON="$1"
WALLET="$2"

test -f "$DAEMON"
test -f "$WALLET"

TEMP="$(mktemp -d)"
trap 'rm -rf "$TEMP"' EXIT

strings "$DAEMON" > "$TEMP/daemon.txt"
strings "$WALLET" > "$TEMP/wallet.txt"

for CMD in multimasterstatus multimasterreload masternodereload
do
    grep -Fx "$CMD" "$TEMP/daemon.txt" >/dev/null
    echo "PASS: $CMD"
done

grep -F 'on_ReloadButton_clicked' \
    "$TEMP/wallet.txt" >/dev/null

echo "PASS: Controller GUI Reload slot."

echo "========== SOURCE COMMIT =========="
git rev-parse HEAD

echo "PASS: Unified binary capability checks."
