#!/bin/bash
# Prove di array.Sort, di Compare e delle leggi generiche (change sort-e-compare): predefiniti.h aggiornato, errori di
# compilazione, array casuali contro Python.   make && ./sort_test.sh [<interprete>]
qui=$(cd "$(dirname "$0")" && pwd)
I=${1:-$qui/interpreter}
case $I in /*) ;; *) I=$PWD/$I;; esac
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
passati=0; falliti=0
esito(){ if [ "$1" = 0 ]; then passati=$((passati+1)); else falliti=$((falliti+1)); echo "FAILED $2" >&2; fi; }

# il p-code incluso nell'interprete e' quello di predefiniti.cpl
"$qui/compiler" < "$qui/predefiniti.cpl" | od -An -v -tu1 | tr -s ' \n' '\n\n' | sed '/^$/d' > "$tmp/nuovo"
sed '1,2d' "$qui/predefiniti.h" | tr ',' '\n' | sed '/^$/d;/}/d' > "$tmp/incluso"
[ -s "$tmp/nuovo" ] && cmp -s "$tmp/nuovo" "$tmp/incluso"; esito $? "predefiniti.h is not the p-code of predefiniti.cpl: run make"

# errore <messaggio> <legge>
errore(){
  printf 'func int f(int a) pure abstract\nfunc [T] T g(T a) pure abstract\nclass [T] C\nend\n%s\n' "$2" > "$tmp/e.cpl"
  out=$("$qui/compiler" "$tmp/e.cpl" 2>&1); rc=$?
  [ $rc = 1 ] && [[ $out = *": $1"* ]]; esito $? "$2 (exit $rc): $out"
}
errore "law f.x: 'f' is not a generic func or proc" 'law [T] f.x(T a) true'
errore "law C.x: 'C' is not a generic func or proc" 'law [T] C.x(T a) true'
errore "law g.x takes 2 type parameters, 'g' takes 1" 'law [T, U] g.x(T a, U b) true'
errore "law Compare.x: 'Compare' is not a func, proc or class of this module" 'law [T] Compare.x(T a) true'
errore "'T' is a constant and cannot be assigned" $'law [T] g.x(T a)\n  T := 1\n  post true\nend'

cp "$qui/test/ordinamento_err.cpl" "$tmp/" && "$qui/compiler" "$tmp/ordinamento_err.cpl"
out=$(cd "$tmp" && "$I" ordinamento_err 2>&1); rc=$?
[ $rc = 1 ] && [ "$out" = $'prima\nordinamento_err:13: func ordinamento_err.uno: builtin.Compare[int] is pure, so its implementation must be pure' ]
esito $? "ordinamento_err: $out"

# un confronto che non e' un confronto: i test lo trovano
cat > "$tmp/rotta.cpl" <<'F'
func int! rotta(int a, int b) <Compare[int]> pure
  result := iif(a > b, 1, 0)
end
test rotta for each [1, 2]
test rotta for each ["a"]
F
"$qui/compiler" "$tmp/rotta.cpl"
out=$(cd "$tmp" && "$I" -c rotta 2>&1); rc=$?
[ $rc = 1 ] && [[ $out = *"law Compare.opposti failed for rotta: a = 1, b = 2"*"law Compare.opposti skipped: no sample of type int for a"* ]]
esito $? "rotta: $out"
# -b esegue il programma tante volte: Compare e le sue istanziazioni restano buone
printf 'func int! r(int a, int b) <Compare[int]> pure\n  result := iif(a > b, -1, iif(a < b, 1, 0))\nend\nvar any x := [1, 2].Sort(r)\n' > "$tmp/giri.cpl"
"$qui/compiler" "$tmp/giri.cpl"
(cd "$tmp" && "$I" -b giri > giri.txt 2>&1); esito $? "giri: $(head -3 "$tmp/giri.txt")"

out=$(python3 "$qui/ordina_casuali.py" 1 40 "$tmp" "$I"); esito $? "$out"
echo "sort_test: $passati passed, $falliti failed"
[ $falliti = 0 ]
