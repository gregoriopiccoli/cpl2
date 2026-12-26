#!/bin/bash
# Prove del modulo os e di file.Pipe che un solo programma non puo' fare (change modulo-os): make && ./os_test.sh [<interprete>]
# Serve python3. Un interprete compilato con -fsanitize=address,undefined controlla anche la memoria.
qui=$(cd "$(dirname "$0")" && pwd)
export INT=${1:-$qui/interpreter}
case $INT in /*) ;; *) INT=$PWD/$INT;; esac
export COMP=$qui/compiler
command -v python3 > /dev/null || { echo "os_test: python3 not found" >&2; exit 1; }
tmp=$(mktemp -d)
trap 'chmod -R u+w "$tmp"; rm -rf "$tmp"' EXIT
cp "$qui/os_test.py" "$tmp/prove.py"
cd "$tmp" && python3 -I prove.py
