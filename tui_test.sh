#!/bin/bash
# Prove della libreria tui (change libreria-tui) in piu' delle fixture di test/: sovrapposizioni e disposizioni a caso
# contro un modello, e Run in uno pseudo-terminale: make && ./tui_test.sh [<interprete>]     (SEME=2 GIRI=40 per altre)
# Serve python3. L'emulatore di terminale e' quello di term_test.py, fino alla riga "# --- i tasti ---".
# L'interprete dato deve avere accanto lib/; se no si aggiunge quella di qui con --path.
qui=$(cd "$(dirname "$0")" && pwd)
export INT=${1:-$qui/cpl2} LIB=$qui/lib
case $INT in /*) ;; *) INT=$PWD/$INT;; esac
export COMP=$qui/cpl2-comp
command -v python3 > /dev/null || { echo "tui_test: python3 not found" >&2; exit 1; }
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
{ sed '/^# --- i tasti ---/,$d; s/term_test: FAIL/tui_test: FAIL/' "$qui/term_test.py"; cat "$qui/tui_test.py"; } > "$tmp/prove.py"
cd "$tmp" && python3 -I prove.py
