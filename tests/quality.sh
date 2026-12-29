#!/usr/bin/env bash
# Exercise the real check command without modifying the developer's checkout.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/tools"
cp tools/quality.py "$tmp/tools/"
cp ruff.toml .clang-format "$tmp/"
cd "$tmp"
git init -q
printf 'int value;\n' >sample.cpp
printf 'print(unknown_variable)\n' >sample.py
git add sample.cpp sample.py
if python3 tools/quality.py >result.log 2>&1 || ! grep -q 'F821' result.log; then
    cat result.log
    exit 1
fi
echo 'The check rejected the undefined Python name (F821).'
