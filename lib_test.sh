#!/bin/bash
# Prove di --path e della cartella lib/ (change cartella-lib): make && ./lib_test.sh [<interprete>]
# Installa cpl2 in una cartella temporanea e ci lavora. Serve python3; verify ed elaborate solo se c'e' z3.
qui=$(cd "$(dirname "$0")" && pwd)
export QUI=$qui INT=${1:-$qui/interpreter}
case $INT in /*) ;; *) export INT=$PWD/$INT;; esac
command -v python3 > /dev/null || { echo "lib_test: python3 not found" >&2; exit 1; }
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp "$qui/lib_test.py" "$tmp/prove.py"
cd "$tmp" && python3 -I prove.py
