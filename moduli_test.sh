#!/bin/bash
# moduli_test.sh: i moduli nelle sottocartelle (change identita-moduli): il nome completo, due file con lo
# stesso nome, lo stesso file con due nomi, Save/Retrieve, verify. A parte: runtest non copia le sottocartelle.
#   make && ./moduli_test.sh        (verify solo se c'e' z3)
# Lavora su una copia di test/moduli; stampa ogni caso fallito ed esce con 1 se ce n'e' uno.

RADICE=$(cd "$(dirname "$0")" && pwd)
I="$RADICE/cpl2"
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
cp -r "$RADICE/test/moduli" "$T/m m" && cd "$T/m m" || exit 1
passati=0 falliti=0
# caso <nome> <codice> <uscita attesa, stdout e poi stderr> -- comando...
caso(){
  local nome=$1 rcAtteso=$2 atteso=$3; shift 4
  "$@" > "$T/out" 2> "$T/err" < /dev/null
  local rc=$? out; out=$(cat "$T/out"; grep -v 'is a built-in module' "$T/err")
  if [ "$rc" = "$rcAtteso" ] && [ "$out" = "$atteso" ]; then passati=$((passati+1))
  else echo "FAILED  $nome: rc=$rc (expected $rcAtteso)"; diff <(echo "$atteso") <(echo "$out"); falliti=$((falliti+1)); fi
}
base='eseguo <module geo.base>'
giro='eseguo <module geo.sub.giro> che vede <module geo.sub.fondo>'
prog="$base
$giro
5 4 7 <instance of geo.base.punto> true
<module geo.base> <class geo.base.punto> <func <class geo.base.punto> geo.api.nuovo() -- pcode>
geo.base:8: integer division by zero"

caso "due file con lo stesso nome" 0 "a/uno: a <module a.util>
b/due: b <module b.util>
<instance of a.util.dato> <instance of b.util.dato> 3" -- "$I" --jit -c util_due
caso "lo stesso file con due nomi" 0 "$prog" -- "$I" --jit -c prog
caso "p-code gia' compilato, senza --jit" 0 "$prog" -- "$I" -c prog.pcd
caso "percorso con ./" 0 "$prog" -- "$I" -c ./prog.pcd
caso "percorso assoluto" 0 "$prog" -- "$I" -c "$PWD/prog"
caso "da un'altra cartella" 0 "$prog" -- bash -c 'cd / && "$1" -c "$2/prog"' - "$I" "$PWD"
caso "errore non preso" 1 "$base
$giro
geo.base:8: integer division by zero" -- "$I" --jit errore
caso "import failed: il nome scritto" 1 "cannot open p-code file: geo/nonce.pcd (nor geo/nonce.cpl, $RADICE/lib/nonce.pcd)
geo.manca:1: import failed: nonce" -- "$I" --jit manca
caso "programma con il nome di un nativo" 0 "true <module time>" -- "$I" --jit time
caso "import incrociato col programma" 0 "1
<instance of ciclo.c>" -- "$I" --jit -c ciclo
caso "--laws: solo i test del programma" 0 "eseguo <module geo.omonimo>
<module omonimo> <module geo.omonimo>
test: 1 passed, 0 failed" -- "$I" --jit --laws omonimo

caso "Save da una sottocartella" 0 "$base" -- "$I" --jit -c scrivi
caso "il file: nomi completi" 0 "[
i geo.base.punto
x=3
I
e geo.base.colore.verde
]
*--*" -- cat dati.txt
caso "Retrieve da un altro programma" 0 "$base
[<instance of geo.base.punto>,colore.verde]" -- "$I" --jit -c rileggi
caso "Retrieve mentre si carica un modulo" 0 "$base
[<instance of geo.base.punto>,colore.verde]" -- "$I" --jit -c avvio
printf 'i base.punto\nx=8\nI\n*--*\n' > corto.txt
caso "nome corto di prima" 0 "$base
<instance of geo.base.punto> true" -- "$I" --jit -c corto
printf 'i util.dato\nx=8\nI\n*--*\n' > ambiguo.txt
caso "nome corto ambiguo" 1 "a/uno: a <module a.util>
b/due: b <module b.util>
ambiguo:6: Retrieve: ambiguo.txt:1: module util is ambiguous: a.util, b.util" -- "$I" --jit -c ambiguo

sessione(){ printf 'import geo.base\nimport geo.api\ngeo.base.x := 6\n? geo.api.leggi(), " ", geo.base\n' | "$I" --jit "$@"; }
caso "sessione interattiva" 0 "$base
$giro
6 <module geo.base>" -- sessione -i
caso "sessione dopo un programma" 0 "eseguo <module geo.omonimo>
<module omonimo> <module geo.omonimo>
$base
$giro
6 <module geo.base>" -- sessione -i omonimo

# ogni giro della misura riparte da zero: base si riesegue
misura(){ "$I" -b prog.pcd 2>/dev/null | grep -c '^eseguo <module geo.base>' | awk '{print ($1>1)?"si":"no"}'; }
caso "--bench" 0 "si" -- misura

caso "libreria nativa: senza" 0 "8" -- "$I" --jit nativo
if command -v "${CXX:-c++}" > /dev/null; then
  caso "libreria nativa: --build" 0 "" -- "$RADICE/cpl2-comp" --build geo/veloce.cpl
  caso "libreria nativa: con" 0 "8" -- "$I" nativo
fi

# --- import con i punti (change import-con-punti): geo.base e' il modulo base dentro geo
punti="<module pun> <module pun.altro> <module pun.sub> <module pun.sub.c>
[altro,sub,v,e,suona,C][c]
8 9 4 4 2.0
11 true
ev 5
e 6
411
nascosto is local to module pun
altro: a constant cannot be assigned
k name not found
punti:51: import pun.v: module pun already has a name 'v'"
caso "con i punti: il modulo e la cartella insieme" 1 "$punti" -- "$I" --jit -c punti
caso "con i punti: la cartella, poi il modulo" 1 "14[altro,v,e,suona,C]
punti2:4: module pun.base is local to pun" -- "$I" --jit -c punti2
caso "con i punti: un nome che il modulo ha gia'" 1 "punti3:2: import pun: module pun already has a name 'v'" -- "$I" --jit -c punti3
sulPosto(){ printf "$1" | "$I" --jit -i; }
caso "con i punti: nella sessione" 0 "a/uno: a <module a.util>
b/due: b <module b.util>
<module a> <module a.uno> [uno]
[due]
stdin:1: uno name not found
stdin:1: no module a.altro has been imported
stdin:1: uno: a constant cannot be assigned
stdin:1: uno: name already in context" -- sulPosto 'import a.uno, b.due\n? a, " ", a.uno, " ", a.Dict\n? b.Dict\n? uno\n? a.altro\na.uno := 1\nimport a.uno\n'
"$RADICE/cpl2-comp" util_due.cpl; sed '1s/.*/#cpl20.0.4/' util_due.pcd > di_prima.pcd
caso "con i punti: un .pcd di prima" 1 "di_prima.pcd: compiled when 'import a.b' defined 'b' instead of 'a.b': recompile the source" -- "$I" di_prima
cp di_prima.pcd util_due.pcd; touch util_due.pcd
caso "con i punti: --jit lo ricompila" 0 "a/uno: a <module a.util>
b/due: b <module b.util>
<instance of a.util.dato> <instance of b.util.dato> 3" -- "$I" --jit util_due

# --- moduli interni (change moduli-locali)
uso="eseguo base
8 6 11
<instance of zona.base.punto> 2.0 true <module zona.base>
false true"
vietato="module zona.base is local to zona"
caso "interno: facciata e stessa cartella" 0 "$uso" -- "$I" --jit -c loc_uso
caso "interno: senza --jit" 0 "$uso" -- "$I" -c loc_uso
caso "interno: import dal programma, non eseguito" 1 "loc_import:1: $vietato" -- "$I" --jit loc_import
caso "interno: from dal programma" 1 "loc_from:1: $vietato" -- "$I" --jit loc_from
caso "interno: gia' in cache" 1 "eseguo base
loc_cache:2: $vietato" -- "$I" --jit loc_cache
caso "interno: con il punto dalla facciata" 1 "eseguo base
loc_punto:2: base is local to module zona" -- "$I" --jit loc_punto
caso "interno: from dalla facciata" 1 "eseguo base
loc_from2:2: from zona: name 'base' not found" -- "$I" --jit loc_from2
caso "interno: cartella nella cartella" 1 "zona.male:1: module zona.sub.x is local to zona.sub" -- "$I" --jit loc_male
caso "interno: programma dentro la cartella" 0 "eseguo base
10 <module base>" -- "$I" --jit zona/prova
caso "interno: come programma" 0 "eseguo base" -- "$I" --jit zona/base
caso "interno: la facciata come programma" 0 "eseguo base" -- "$I" --jit zona
caso "interno: Save" 0 "eseguo base" -- "$I" --jit loc_salva
caso "interno: Retrieve" 0 "eseguo base
<instance of zona.base.punto>" -- "$I" --jit loc_rileggi
riga(){ printf '%s\n' "$1" | "$I" --jit -i $2; }
caso "interno: sessione" 0 "stdin:1: $vietato" -- riga 'import zona.base'
caso "interno: sessione della facciata" 0 "eseguo base
<module zona.base>" -- riga '? zona.base' zona
caso "interno tradotto: senza libreria" 1 "49
loc_nativo:3: module nat.motore is local to nat" -- "$I" --jit loc_nativo
if command -v "${CXX:-c++}" > /dev/null; then
  caso "interno tradotto: --build" 0 "" -- "$RADICE/cpl2-comp" --build nat/motore.cpl
  caso "interno tradotto: con la libreria" 1 "49
loc_nativo:3: module nat.motore is local to nat" -- "$I" loc_nativo
fi
primo(){ printf '%b' "$1" > e.cpl; "$RADICE/cpl2-comp" $2 e.cpl 2>&1 | head -1; }
caso "module local non in testa" 0 "e.cpl:2:1: 'module local' must be the first statement" -- primo 'var int x\nmodule local\n'
caso "module local due volte" 0 "e.cpl:2:1: 'module local' must be the first statement" -- primo 'module local\nmodule local\n'
caso "module local native altro" 0 "e.cpl:1:21: after 'native' only 'auto' is allowed here, not 'x'" -- primo 'module local native x\n'
caso "module altro" 0 "e.cpl:1:8: syntax error: unexpected name 'x', expected 'native' or 'local'" -- primo 'module x\n'
caso "module local nella sessione" 0 "1:1: 'module local' is not allowed in the interactive session" -- bash -c 'echo "module local" | "$1" --repl 2>&1 >/dev/null | head -1' - "$RADICE/cpl2-comp"

if command -v z3 > /dev/null; then
  "$RADICE/cpl2-comp" verifica.cpl
  caso "verify: ogni util la sua pre" 1 "verifica:9: pre of b.due.prova refuted
verifica:12: pre of a.uno.prova refuted
verifica:15: name nonce of geo.base refuted
verify: 8 proved, 3 refuted, 0 not proved" -- "$RADICE/cpl2-verify" verifica
  moduli(){ VERIFY_UNITA=1 "$RADICE/cpl2-verify" "$1" 2>&1 | grep '^module '; }
  caso "verify: i moduli letti, una volta ognuno" 0 "module a.uno: ./a/uno.pcd
module a.util: ./a/util.pcd
module b.due: ./b/due.pcd
module b.util: ./b/util.pcd
module geo.api: ./geo/api.pcd
module geo.base: ./geo/base.pcd
module geo.sub.fondo: ./geo/sub/fondo.pcd
module geo.sub.giro: ./geo/sub/giro.pcd" -- moduli verifica
  caso "verify: import incrociato col programma" 0 "module ciclo2: ./ciclo2.pcd" -- moduli ciclo
  v(){ "$RADICE/cpl2-verify" "$1" | head -${2:-3}; }
  caso "verify: import vietato" 0 "loc_import:1: import zona.base refuted
  error: $vietato
verify: 0 proved, 1 refuted, 0 not proved" -- v loc_import
  caso "verify: from vietato" 0 "loc_from:1: import zona.base refuted
  error: $vietato" -- v loc_from 2
  caso "verify: simbolo della facciata" 0 "loc_punto:2: name base of zona refuted
verify: 1 proved, 1 refuted, 0 not proved" -- v loc_punto
  caso "verify: facciata e stessa cartella" 0 "" -- bash -c '"$1" zona | grep import; "$1" zona/prova | grep import; true' - "$RADICE/cpl2-verify"
  "$RADICE/cpl2-comp" punti.cpl punti2.cpl punti3.cpl
  caso "verify: con i punti" 1 "punti:5: name v of pun refuted
punti:9: operand not proved
punti:9: overflow not proved
punti:9: type of result not proved
  found any, expected int
punti:23: type of result not proved
  found nil, expected int!
punti:28: name nascosto of pun not proved
punti:33: name altro of pun not proved
punti:38: name k of pun not proved
punti:43: name niente of pun refuted
  counterexample: n = 0
punti:44: name altro of pun refuted
  counterexample: n = 0
punti:45: name zz of pun.sub refuted
  counterexample: n = 0
punti:46: type of y refuted
  found str, expected int
  counterexample: n = 0
punti:48: reads of h refuted
  error: not in the list: pun.altro.y (line 49)
punti:49: type of result not proved
  found nil, expected int!
  possible counterexample: n = 0
punti:51: import pun.v refuted
  error: import pun.v: module pun already has a name 'v'
verify: 10 proved, 7 refuted, 8 not proved" -- "$RADICE/cpl2-verify" punti
  caso "verify: con i punti, modulo interno" 1 "punti2:4: import pun.base refuted
  error: module pun.base is local to pun
verify: 2 proved, 1 refuted, 0 not proved" -- "$RADICE/cpl2-verify" punti2
  caso "verify: un nome che il modulo ha gia'" 1 "punti3:2: import pun refuted
  error: import pun: module pun already has a name 'v'
verify: 1 proved, 1 refuted, 0 not proved" -- "$RADICE/cpl2-verify" punti3
  caso "verify: un .pcd di prima" 2 "verify: di_prima.pcd: compiled when 'import a.b' defined 'b' instead of 'a.b': recompile the source" -- "$RADICE/cpl2-verify" di_prima
else echo "moduli_test: z3 not found: verify cases skipped"; fi

echo "moduli_test: $passati passed, $falliti failed"
[ $falliti = 0 ]
