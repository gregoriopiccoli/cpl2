#!/bin/bash
# Prove del modulo term con uno pseudo-terminale e un piccolo emulatore (change modulo-term): make && ./term_test.sh [<interprete>]
# Serve python3. Un interprete compilato con -fsanitize=address,undefined controlla anche la memoria.
qui=$(cd "$(dirname "$0")" && pwd)
export INT=${1:-$qui/interpreter}
case $INT in /*) ;; *) INT=$PWD/$INT;; esac
export COMP=$qui/compiler
command -v python3 > /dev/null || { echo "term_test: python3 not found" >&2; exit 1; }
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp "$qui/term_test.py" "$tmp/prove.py"
cd "$tmp" && python3 -I prove.py
