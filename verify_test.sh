#!/bin/sh
# Prova di verify (change verificatore-contratti): per ogni test/verifica/<x>.cpl con <x>.ver
# compila in una directory temporanea, esegue ./verify --all e confronta byte per byte; controlla
# il codice d'uscita (1 se c'e' un "refuted", altrimenti 0) e che senza --all restino solo i non
# dimostrati. Poi esegue controesempi.cpl con l'interprete (-c --jit) contro controesempi.out:
# ogni obbligo confutato deve fallire davvero. Senza il solver esce con 2.
# Uso: make && ./verify_test.sh
qui=$(cd "$(dirname "$0")" && pwd)
dir="$qui/test/verifica"
if ! command -v z3 >/dev/null 2>&1; then
  echo "verify_test: z3 not found: the verifier tests need it" >&2
  exit 2
fi
tmp=$(mktemp -d) || exit 2
trap 'rm -rf "$tmp"' EXIT
cp "$dir"/*.cpl "$tmp"/
falliti=0
passati=0
fallito() { echo "verify_test: FAIL $1" >&2; falliti=$((falliti+1)); }
for ver in "$dir"/*.ver; do
  b=$(basename "$ver" .ver)
  if ! (cd "$tmp" && "$qui/compiler" "$b.cpl"); then fallito "$b (compilation)"; continue; fi
  (cd "$tmp" && "$qui/verify" --all "$b") > "$tmp/$b.tutti"
  rc=$?
  if ! cmp -s "$ver" "$tmp/$b.tutti"; then
    fallito "$b (--all output)"; diff "$ver" "$tmp/$b.tutti" >&2; continue
  fi
  atteso=0
  grep -Eq '^verify: [0-9]* proved( \([0-9]* assuming laws\))?, [1-9][0-9]* refuted' "$ver" && atteso=1
  if [ $rc -ne $atteso ]; then fallito "$b (exit $rc, expected $atteso)"; continue; fi
  (cd "$tmp" && "$qui/verify" "$b") > "$tmp/$b.breve"
  # senza --all: le righe "proved" e "proved assuming laws" (che non hanno controesempio) spariscono
  awk '/: .* proved( assuming laws)?$/ && !/ not proved$/ {next} {print}' "$ver" > "$tmp/$b.atteso"
  if ! cmp -s "$tmp/$b.atteso" "$tmp/$b.breve"; then
    fallito "$b (output without --all)"; diff "$tmp/$b.atteso" "$tmp/$b.breve" >&2; continue
  fi
  passati=$((passati+1))
done
# i controesempi contro l'interprete
(cd "$tmp" && "$qui/compiler" controesempi.cpl && "$qui/interpreter" -c --jit controesempi) > "$tmp/controesempi.uscita" 2>&1
if cmp -s "$dir/controesempi.out" "$tmp/controesempi.uscita"; then passati=$((passati+1))
else fallito "controesempi"; diff "$dir/controesempi.out" "$tmp/controesempi.uscita" >&2; fi
# l'assert di modulo di rifiutato.cpl
(cd "$tmp" && "$qui/interpreter" -c rifiutato) > /dev/null 2> "$tmp/rifiutato.err"
rc=$?
if [ $rc -eq 1 ] && [ "$(cat "$tmp/rifiutato.err")" = "rifiutato:9: assert failed" ]; then passati=$((passati+1))
else fallito "rifiutato (exit $rc: $(cat "$tmp/rifiutato.err"))"; fi
# il pre di un blocco begin di modulo di blocchi_modulo.cpl
(cd "$tmp" && "$qui/interpreter" -c blocchi_modulo) > /dev/null 2> "$tmp/blocchi_modulo.err"
rc=$?
if [ $rc -eq 1 ] && [ "$(cat "$tmp/blocchi_modulo.err")" = "blocchi_modulo:5: pre failed" ]; then passati=$((passati+1))
else fallito "blocchi_modulo (exit $rc: $(cat "$tmp/blocchi_modulo.err"))"; fi
# l'obbligo class (change verifica-dichiarazioni-classi): ogni caso di dichiarazioni/ ha una classe
# che l'interprete rifiuta; verify deve confutarla con la stessa riga e lo stesso messaggio
mkdir "$tmp/dich"
cp "$dir"/dichiarazioni/*.cpl "$tmp/dich"/
for f in "$tmp"/dich/*.cpl; do
  b=$(basename "$f" .cpl)
  (cd "$tmp/dich" && "$qui/compiler" "$b.cpl") || { fallito "dichiarazioni/$b (compilation)"; continue; }
  int=$(cd "$tmp/dich" && "$qui/interpreter" "$b" 2>&1)
  ver=$(cd "$tmp/dich" && "$qui/verify" "$b" | awk '/: class .* refuted$/ {r=$1; getline; sub(/^  error: /,""); print r " " $0; exit}')
  if [ -n "$int" ] && [ "$int" = "$ver" ]; then passati=$((passati+1))
  else fallito "dichiarazioni/$b (interpreter: $int; verify: $ver)"; fi
done
# un .pcd scritto con errori di compilazione (PCODEEND 1) e' rifiutato come dall'interprete
printf 'var int k := 1\nfunc int f(int i) pure\n  result := k\nend\n' > "$tmp/puro_err.cpl"
(cd "$tmp" && "$qui/compiler" puro_err.cpl) 2>/dev/null
(cd "$tmp" && "$qui/verify" puro_err) > "$tmp/puro_err.out" 2> "$tmp/puro_err.err"
rc=$?
if [ $rc -eq 2 ] && [ ! -s "$tmp/puro_err.out" ] && [ "$(cat "$tmp/puro_err.err")" = "verify: puro_err.pcd has errors" ]; then passati=$((passati+1))
else fallito "puro_err (exit $rc: $(cat "$tmp/puro_err.err"))"; fi
echo "verify_test: $passati passed, $falliti failed" >&2
[ $falliti -eq 0 ]
