#!/bin/bash
# Prove delle opzioni di controllo dell'interprete (change opzioni-check): --typecheck, --contracts, --laws/-l, --check/-c.
#   make && ./check_test.sh [<interprete>]
qui=$(cd "$(dirname "$0")" && pwd)
I=${1:-$qui/cpl2}
case $I in /*) ;; *) I=$PWD/$I;; esac
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
cd "$tmp" || exit 1
passati=0; falliti=0
# caso <nome> <codice> <stdout+stderr attesi> <opzioni e programma...>
caso(){
  local nome=$1 rc=$2 atteso=$3; shift 3
  local out; out=$("$I" "$@" 2>&1 < /dev/null); local r=$?
  if [ "$out" = "$atteso" ] && [ $r = "$rc" ]; then passati=$((passati+1))
  else falliti=$((falliti+1)); printf 'FAILED %s (exit %s)\n--- expected\n%s\n--- got\n%s\n' "$nome" $r "$atteso" "$out" >&2; fi
}
cat > m.cpl <<'F'
proc prova(str! cosa, any f, any a ...)
  try
    f(a!)
    ? cosa, " no"
  catch (error e)
    ? cosa, " si"
  end
end
proc tipo(int n)
end
proc conPre(int n)
  pre n > 0
end
proc indice()
  var array[int] a := [1, 2]
  ? a[5]
end
func int! doppio(int! n)
  result := n + n
end
law doppio.corpo(int! n)
  post doppio(n) = 0
end
prova("tipi", tipo, "x")
prova("contratti", conPre, 0)
prova("operazioni", indice)
test doppio(2) = 4
F
cat > falla.cpl <<'F'
func int! doppio(int! n)
  result := n + n
end
law doppio.corpo(int! n)
  post n = 0
end
test doppio for each [1]
F
cat > ferma.cpl <<'F'
assert 1 = 2
? "fine"
F
"$qui/cpl2-comp" m.cpl falla.cpl ferma.cpl || exit 1
nl=$'\n'
caso "senza opzioni" 0 "tipi no${nl}contratti no${nl}operazioni si" m
caso "--typecheck" 0 "tipi si${nl}contratti no${nl}operazioni si" --typecheck m
caso "--contracts" 0 "tipi no${nl}contratti si${nl}operazioni si" --contracts m
caso "--laws" 0 "tipi no${nl}contratti si${nl}operazioni si${nl}test: 1 passed, 0 failed" --laws m
caso "--check" 0 "tipi si${nl}contratti si${nl}operazioni si${nl}test: 1 passed, 0 failed" --check m
caso "-c" 0 "tipi si${nl}contratti si${nl}operazioni si${nl}test: 1 passed, 0 failed" -c m
caso "--typecheck --contracts" 0 "tipi si${nl}contratti si${nl}operazioni si" --typecheck --contracts m
caso "un assert falso senza opzioni" 0 "fine" ferma
caso "un assert falso con --contracts" 1 "ferma:1: assert failed" --contracts ferma
caso "una legge con un corpo" 1 "falla:7: law doppio.corpo failed for doppio: n = 1${nl}  post failed${nl}test: 0 passed, 1 failed" -l falla
caso "la stessa senza test" 0 "" falla
caso "-c con -i: niente test" 0 "" -c -i falla
usoDi=$("$I" --help)
caso "-l con -i" 1 "-l and -i cannot be combined${nl}$usoDi" -l -i falla
caso "-c non prende un valore" 1 "option -c does not take a value: on${nl}$usoDi" -c=on m
# -c con -b: si misura, senza test
if out=$("$I" -c -b falla 2>&1 | grep -c "test:"); [ "$out" = 0 ]; then passati=$((passati+1)); else falliti=$((falliti+1)); echo "FAILED -c con -b" >&2; fi
# un .pcd di prima controlla sempre i contratti
caso ".pcd di prima" 0 "$(cat "$qui/test/pcd_vecchi/contratti_0_0_4.out")" "$qui/test/pcd_vecchi/contratti_0_0_4.pcd"
# tutti i generi di contratto, compilati oggi: spenti e accesi
cp "$qui/test/pcd_vecchi/contratti_0_0_4.cpl" .; "$qui/cpl2-comp" contratti_0_0_4.cpl
caso "contratti spenti" 0 "$(for k in 1 2 3 4 5 6 7 8; do echo "NON FALLITO"; done)" contratti_0_0_4
caso "contratti accesi" 0 "$(cat "$qui/test/pcd_vecchi/contratti_0_0_4.out")" --contracts contratti_0_0_4
# change attributi-per-nome: StoreAttr controlla il tipo anche senza opzioni, o.x := v no
cat > nome.cpl <<'F'
class C
  var int x := 1
end
var C c := C()
c.x := "a"
? c.x
c.StoreAttr("x", "b")
F
"$qui/cpl2-comp" nome.cpl
caso "StoreAttr senza opzioni" 1 "a${nl}nome:7: x: value b is not compatible with type int" nome
# la sessione interattiva segue le opzioni
[ "$(echo 'assert 1 = 2' | "$I" -i 2>&1)" = "" ] && [ "$(echo 'assert 1 = 2' | "$I" -c -i 2>&1)" = "stdin:1: assert failed" ] &&
  passati=$((passati+1)) || { falliti=$((falliti+1)); echo "FAILED sessione" >&2; }
echo "check_test: $passati passed, $falliti failed"
[ $falliti -eq 0 ]
