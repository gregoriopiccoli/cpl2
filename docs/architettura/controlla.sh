#!/bin/sh
# tutti i controlli di un'architettura, uno dopo l'altro: docs/Guida controlli.md
#   controlla.sh <file.arch> <cartella dei sorgenti> [database SQLite]
# Guarda anche nelle sottocartelle: geo/base.cpl e' il modulo geo.base
# Esce con 1 se almeno un controllo trova qualcosa da correggere, con 2 se e' chiamato male
if [ $# -lt 2 ] || [ $# -gt 3 ]; then
  echo "uso: controlla.sh <file.arch> <cartella dei sorgenti> [database SQLite]" >&2; exit 2
fi
qui=$(cd "$(dirname "$0")" && pwd); cpl2=$(cd "$qui/../.." && pwd)
arch=$1; cartella=${2%/}; db=$3; male=""
[ -f "$arch" ] || { echo "non trovo $arch" >&2; exit 2; }
[ -d "$cartella" ] || { echo "non trovo la cartella $cartella" >&2; exit 2; }
strumento() { s=$1; shift; "$cpl2/cpl2" -c --jit "$qui/$s" "$@"; }

echo "== compilazione"
if [ -z "$(find "$cartella" -name '*.cpl' -type f | head -n 1)" ]; then
  echo "nessun sorgente in $cartella"; male="$male compilazione"
else
  find "$cartella" -name '*.cpl' -type f -exec "$cpl2/cpl2-comp" {} + || male="$male compilazione"
fi
echo "== leggi: l'architettura da sola"
strumento leggi "$arch" || male="$male leggi"
if [ -n "$db" ]; then
  echo "== schema: le tabelle"
  strumento schema "$arch" "$db" || male="$male schema"
fi
echo "== verifica: le regole sul codice"
uscita=$(strumento verifica "$arch" "$cartella" 2>&1) || male="$male verifica"
[ -z "$uscita" ] || printf '%s\n' "$uscita"
dubbi=$(printf '%s\n' "$uscita" | grep -c '^   ?  ')

echo "== in tutto"
[ "$dubbi" -eq 0 ] || echo "verifica non ha potuto decidere $dubbi regole (?)"
if [ -n "$male" ]; then echo "da correggere:$male"; exit 1; fi
if [ "$dubbi" -eq 0 ]; then echo "tutto a posto"; else echo "nient'altro da correggere"; fi
