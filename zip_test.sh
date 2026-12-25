#!/bin/bash
# Prove del modulo zip con un altro programma (change modulo-zip): make && ./zip_test.sh [<interprete>]
# Serve python3 (modulo zipfile). Un interprete compilato con -fsanitize=address,undefined controlla anche la memoria.
# GRUPPI=n cambia quanti gruppi di 100 archivi alterati a caso si provano (12). GRANDE=1 aggiunge l'archivio da 500 MB con 100.000 file e quello con un file oltre 4 GB (circa 10 GB di disco in
# TMPDIR, qualche minuto)
qui=$(cd "$(dirname "$0")" && pwd)
export INT=${1:-$qui/interpreter}
case $INT in /*) ;; *) INT=$PWD/$INT;; esac
export COMP=$qui/compiler GRANDE
command -v python3 > /dev/null || { echo "zip_test: python3 not found" >&2; exit 1; }
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp "$qui/zip_test.py" "$tmp/prove.py"
cd "$tmp" && python3 -I prove.py
