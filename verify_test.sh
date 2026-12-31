#!/bin/sh
# Prova di verify (change verificatore-contratti): per ogni test/verifica/<x>.cpl con <x>.ver
# compila in una directory temporanea, esegue ./cpl2-verify --all e confronta byte per byte; controlla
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
export CPL2_IPC_DIR="$tmp/ipc"     # change modulo-ipc: un elenco dei server solo per questa prova
trap 'rm -rf "$tmp"' EXIT
cp "$dir"/*.cpl "$tmp"/
falliti=0
passati=0
fallito() { echo "verify_test: FAIL $1" >&2; falliti=$((falliti+1)); }
# i moduli importati da un test (change moduli-verify): verify legge il loro .pcd, quindi si compila
# tutto prima (chi non compila, apposta, lascia un .pcd con errori: lo ritrova il suo test)
(cd "$tmp" && for f in *.cpl; do "$qui/cpl2-comp" "$f"; done) >/dev/null 2>&1
for ver in "$dir"/*.ver; do
  b=$(basename "$ver" .ver)
  if ! (cd "$tmp" && "$qui/cpl2-comp" "$b.cpl"); then fallito "$b (compilation)"; continue; fi
  (cd "$tmp" && "$qui/cpl2-verify" --all "$b") > "$tmp/$b.tutti"
  rc=$?
  if ! cmp -s "$ver" "$tmp/$b.tutti"; then
    fallito "$b (--all output)"; diff "$ver" "$tmp/$b.tutti" >&2; continue
  fi
  atteso=0
  grep -Eq '^verify: [0-9]* proved( \([^)]*\))?, [1-9][0-9]* refuted' "$ver" && atteso=1
  if [ $rc -ne $atteso ]; then fallito "$b (exit $rc, expected $atteso)"; continue; fi
  (cd "$tmp" && "$qui/cpl2-verify" "$b") > "$tmp/$b.breve"
  # senza --all: le righe "proved" e "proved assuming ..." (che non hanno controesempio) spariscono
  awk '/: .* proved( assuming .*)?$/ && !/ not proved$/ {next} /: question ".*" ok$/ {next} {print}' "$ver" > "$tmp/$b.atteso"
  if ! cmp -s "$tmp/$b.atteso" "$tmp/$b.breve"; then
    fallito "$b (output without --all)"; diff "$tmp/$b.atteso" "$tmp/$b.breve" >&2; continue
  fi
  passati=$((passati+1))
done
# i controesempi contro l'interprete
(cd "$tmp" && "$qui/cpl2-comp" controesempi.cpl && "$qui/cpl2" -c --jit controesempi) > "$tmp/controesempi.uscita" 2>&1
if cmp -s "$dir/controesempi.out" "$tmp/controesempi.uscita"; then passati=$((passati+1))
else fallito "controesempi"; diff "$dir/controesempi.out" "$tmp/controesempi.uscita" >&2; fi
# l'assert di modulo di rifiutato.cpl
(cd "$tmp" && "$qui/cpl2" -c rifiutato) > /dev/null 2> "$tmp/rifiutato.err"
rc=$?
if [ $rc -eq 1 ] && [ "$(cat "$tmp/rifiutato.err")" = "rifiutato:9: assert failed" ]; then passati=$((passati+1))
else fallito "rifiutato (exit $rc: $(cat "$tmp/rifiutato.err"))"; fi
# la scrittura di modulo di tipi_with_modulo.cpl (change with-verify)
(cd "$tmp" && "$qui/cpl2" -c tipi_with_modulo) > /dev/null 2> "$tmp/tipi_with_modulo.err"
rc=$?
if [ $rc -eq 1 ] && [ "$(cat "$tmp/tipi_with_modulo.err")" = "tipi_with_modulo:5: s: value 7 is not compatible with type int! with(...)" ]; then passati=$((passati+1))
else fallito "tipi_with_modulo (exit $rc: $(cat "$tmp/tipi_with_modulo.err"))"; fi
# la lettura di modulo di uso_prima_modulo.cpl (change uso-prima-assegnazione)
(cd "$tmp" && "$qui/cpl2" -c uso_prima_modulo) > /dev/null 2> "$tmp/uso_prima_modulo.err"
rc=$?
if [ $rc -eq 1 ] && [ "$(cat "$tmp/uso_prima_modulo.err")" = "uso_prima_modulo:8: dopo: used before being assigned" ]; then passati=$((passati+1))
else fallito "uso_prima_modulo (exit $rc: $(cat "$tmp/uso_prima_modulo.err"))"; fi
# il nome che moduli_import.cpl prende con from e il modulo non dichiara (change moduli-verify)
(cd "$tmp" && "$qui/cpl2" -c moduli_import) > /dev/null 2> "$tmp/moduli_import.err"
rc=$?
if [ $rc -eq 1 ] && [ "$(cat "$tmp/moduli_import.err")" = "moduli_import:4: from moduli_q: name 'zz' not found" ]; then passati=$((passati+1))
else fallito "moduli_import (exit $rc: $(cat "$tmp/moduli_import.err"))"; fi
# il pre di un blocco begin di modulo di blocchi_modulo.cpl
(cd "$tmp" && "$qui/cpl2" -c blocchi_modulo) > /dev/null 2> "$tmp/blocchi_modulo.err"
rc=$?
if [ $rc -eq 1 ] && [ "$(cat "$tmp/blocchi_modulo.err")" = "blocchi_modulo:5: pre failed" ]; then passati=$((passati+1))
else fallito "blocchi_modulo (exit $rc: $(cat "$tmp/blocchi_modulo.err"))"; fi
# il primo errore certo di chiamate_builtin_modulo.cpl (change argomenti-builtin-verify)
(cd "$tmp" && "$qui/cpl2" -c chiamate_builtin_modulo) > /dev/null 2> "$tmp/cbm.err"
rc=$?
if [ $rc -eq 1 ] && [ "$(cat "$tmp/cbm.err")" = "chiamate_builtin_modulo:4: too many parameters calling At" ]; then passati=$((passati+1))
else fallito "chiamate_builtin_modulo (exit $rc: $(cat "$tmp/cbm.err"))"; fi
# --no-overflow: no_overflow.cpl senza gli obblighi overflow (i suoi .ver li ha), il resto uguale
(cd "$tmp" && "$qui/cpl2-verify" --no-overflow --all no_overflow) > "$tmp/no_overflow.nov"
rc=$?
cat > "$tmp/no_overflow.atteso" <<'FINE'
no_overflow:15: assert proved
no_overflow:19: division by zero refuted
  counterexample: a = -9223372036854775808, b = 0
verify: 1 proved, 1 refuted, 0 not proved
FINE
if [ $rc -eq 1 ] && cmp -s "$tmp/no_overflow.atteso" "$tmp/no_overflow.nov"; then passati=$((passati+1))
else fallito "no_overflow (--no-overflow, exit $rc)"; diff "$tmp/no_overflow.atteso" "$tmp/no_overflow.nov" >&2; fi
# l'obbligo class (change verifica-dichiarazioni-classi): ogni caso di dichiarazioni/ ha una classe
# che l'interprete rifiuta; verify deve confutarla con la stessa riga e lo stesso messaggio
mkdir "$tmp/dich"
cp "$dir"/dichiarazioni/*.cpl "$tmp/dich"/
for f in "$tmp"/dich/*.cpl; do
  b=$(basename "$f" .cpl)
  (cd "$tmp/dich" && "$qui/cpl2-comp" "$b.cpl") || { fallito "dichiarazioni/$b (compilation)"; continue; }
  int=$(cd "$tmp/dich" && "$qui/cpl2" "$b" 2>&1)
  ver=$(cd "$tmp/dich" && "$qui/cpl2-verify" "$b" | awk '/: class .* refuted$/ {r=$1; getline; sub(/^  error: /,""); print r " " $0; exit}')
  if [ -n "$int" ] && [ "$int" = "$ver" ]; then passati=$((passati+1))
  else fallito "dichiarazioni/$b (interpreter: $int; verify: $ver)"; fi
done
# l'obbligo arguments of (change argomenti-nome-verify): ogni caso di argomenti/ ha una chiamata che
# l'interprete rifiuta abbinando gli argomenti; verify deve confutarla con la stessa riga e lo stesso messaggio
mkdir "$tmp/arg"
cp "$dir"/argomenti/*.cpl "$tmp/arg"/
for f in "$tmp"/arg/*.cpl; do
  b=$(basename "$f" .cpl)
  (cd "$tmp/arg" && "$qui/cpl2-comp" "$b.cpl") || { fallito "argomenti/$b (compilation)"; continue; }
  int=$(cd "$tmp/arg" && "$qui/cpl2" "$b" 2>&1)
  ver=$(cd "$tmp/arg" && "$qui/cpl2-verify" "$b" | awk '/: arguments of .* refuted$/ {r=$1; getline; sub(/^  error: /,""); print r " " $0; exit}')
  if [ -n "$int" ] && [ "$int" = "$ver" ]; then passati=$((passati+1))
  else fallito "argomenti/$b (interpreter: $int; verify: $ver)"; fi
done
# gli obblighi constraint T of f e type arguments of f (change vincoli-verify): ogni caso di vincoli/
# ha un'istanziazione che l'interprete rifiuta; verify deve confutarla con la stessa riga e lo stesso messaggio
mkdir "$tmp/vinc"
cp "$dir"/vincoli/*.cpl "$tmp/vinc"/
for f in "$tmp"/vinc/*.cpl; do
  b=$(basename "$f" .cpl)
  (cd "$tmp/vinc" && "$qui/cpl2-comp" "$b.cpl") || { fallito "vincoli/$b (compilation)"; continue; }
  int=$(cd "$tmp/vinc" && "$qui/cpl2" "$b" 2>&1)
  ver=$(cd "$tmp/vinc" && "$qui/cpl2-verify" "$b" | awk '/: (constraint|type arguments) .* refuted$/ {r=$1; getline; sub(/^  error: /,""); print r " " $0; exit}')
  if [ -n "$int" ] && [ "$int" = "$ver" ]; then passati=$((passati+1))
  else fallito "vincoli/$b (interpreter: $int; verify: $ver)"; fi
done
# un .pcd scritto con errori di compilazione (PCODEEND 1) e' rifiutato come dall'interprete
printf 'var int k := 1\nfunc int f(int i) pure\n  result := k\nend\n' > "$tmp/puro_err.cpl"
(cd "$tmp" && "$qui/cpl2-comp" puro_err.cpl) 2>/dev/null
(cd "$tmp" && "$qui/cpl2-verify" puro_err) > "$tmp/puro_err.out" 2> "$tmp/puro_err.err"
rc=$?
if [ $rc -eq 2 ] && [ ! -s "$tmp/puro_err.out" ] && [ "$(cat "$tmp/puro_err.err")" = "verify: puro_err.pcd has errors" ]; then passati=$((passati+1))
else fallito "puro_err (exit $rc: $(cat "$tmp/puro_err.err"))"; fi
# la tabella dei built-in di verify (change argomenti-builtin-verify) contro l'interprete: ogni firma
# deve essere quella stampata dall'interprete, e ogni nome dei Dict deve essere nella tabella
mkdir "$tmp/firme"
VERIFY_FIRME=1 "$qui/cpl2-verify" > "$tmp/firme/tabella.txt"
awk '
function espr(c,n) {
  if (c=="builtin") return n
  if (c=="value") return "(1)." n
  if (c=="instance") return "Offerta()." n
  if (c=="str") return "\"\"." n
  if (c=="array") return "[1]." n
  if (c=="dict") return "{\"a\":1}." n
  if (c=="tuple") return "|1,2|." n
  if (c=="date") return "#2026-01-01#." n
  if (c=="datetime") return "#2026-01-01 10:00#." n
  if (c=="clocktime") return "#10:00#." n
  if (c=="generator") return "gen()." n
  if (c=="thread") return "fil()." n
  if (c=="channel") return "channel[int](1)." n
  if (c=="File") return "(file.File())." n
  if (c=="MemFile") return "(file.MemFile())." n
  if (c=="Socket") return "(socket.Socket())." n
  if (c=="Zip") return "(zip.Zip())." n
  if (c=="Pipe") return "(file.Pipe())." n
  if (c=="Server") return "server." n
  return c "." n
}
BEGIN { print "import math"; print "import file"; print "import time"; print "import socket"; print "import ipc"; print "import param"; print "import zip"; print "import os"; print "import term"; print "class Offerta"; print "end"; print "var any server := ipc.Register(\"firme\", Offerta())"; print "func int gen() generator"; print "  yield 1"; print "end"; print "proc niente()"; print "end"; print "func thread fil()"; print "  result := start niente()"; print "end" }
{ if ($1=="error") { print "try"; print "  raise(1)"; print "catch (error e)"; print "  ? e." $2; print "end" }
  else print "? " espr($1,$2) }
END {
  print "? \"D builtin \", builtin.Dict"; print "? \"D str \", \"\".Dict"; print "? \"D array \", [1].Dict"
  print "? \"D dict \", {\"a\":1}.Dict"; print "? \"D tuple \", |1,2|.Dict"; print "? \"D date \", #2026-01-01#.Dict"
  print "? \"D datetime \", #2026-01-01 10:00#.Dict"; print "? \"D clocktime \", #10:00#.Dict"
  print "? \"D generator \", gen().Dict"
  print "? \"D thread \", fil().Dict"
  print "? \"D channel \", channel[int](1).Dict"
  print "? \"D File \", file.File().Dict"; print "? \"D MemFile \", file.MemFile().Dict"
  print "? \"D Socket \", socket.Socket().Dict"; print "? \"D socket \", socket.Dict"
  print "? \"D Pipe \", file.Pipe().Dict"; print "? \"D os \", os.Dict"; print "? \"D term \", term.Dict"
  print "? \"D Zip \", zip.Zip().Dict"; print "? \"D zip \", zip.Dict"
  print "? \"D Server \", server.Dict"; print "? \"D ipc \", ipc.Dict"
  print "? \"D math \", math.Dict"; print "? \"D file \", file.Dict"; print "? \"D time \", time.Dict"
  print "try"; print "  raise(1)"; print "catch (error e)"; print "  ? \"D error \", e.Dict"; print "end"
}' "$tmp/firme/tabella.txt" > "$tmp/firme/firme.cpl"
if (cd "$tmp/firme" && "$qui/cpl2-comp" firme.cpl && "$qui/cpl2" firme) > "$tmp/firme/uscita.txt" 2>&1; then
  # le firme: nell'ordine della tabella
  cut -d' ' -f3- "$tmp/firme/tabella.txt" > "$tmp/firme/attese.txt"
  grep -v '^D ' "$tmp/firme/uscita.txt" > "$tmp/firme/stampate.txt"
  mancanti=$(awk '
    FNR==NR { t[$1 " " $2]=1; next }
    $1!="D" { next }
    { c=$2; l=$3; gsub(/[][]/,"",l); n=split(l,v,",")
      for (i=1;i<=n;i++) {
        x=v[i]
        if (c=="builtin" && (x=="error" || x=="Compare" || x=="Iterable" || x=="channel")) continue
        if (c=="math" && (x=="Pi" || x=="PI" || x=="E" || x=="Inf")) continue
        if (c=="file" && (x=="File" || x=="MemFile" || x=="Pipe")) continue
        if (c=="MemFile" && t["File " x]) continue
        if (c=="socket" && x=="Socket") continue
        if (c=="zip" && (x=="Zip" || x ~ /_ZIP/)) continue
        if (c=="os" && (x=="SLASH" || x=="NEW_LINE" || x ~ /^PLATFORM_/)) continue
        if (c=="ipc" && (x=="Server" || x=="Proxy")) continue
        if (c=="time" && x=="Timer") continue
        if (!t[c " " x]) printf "%s.%s ", c, x
      } }' "$tmp/firme/tabella.txt" "$tmp/firme/uscita.txt")
  if cmp -s "$tmp/firme/attese.txt" "$tmp/firme/stampate.txt" && [ -z "$mancanti" ]; then passati=$((passati+1))
  else
    fallito "firme dei built-in (not in verify's table: $mancanti)"
    diff "$tmp/firme/attese.txt" "$tmp/firme/stampate.txt" >&2
  fi
else fallito "firme dei built-in (the interpreter failed)"; cat "$tmp/firme/uscita.txt" >&2; fi
# change write-a-capo: in un .pcd fino alla 0.0.3 Write ha ancora un parametro solo, come nell'interprete
cp "$qui/test/pcd_vecchi/write_0_0_3.pcd" "$tmp/"
vecchio=$("$qui/cpl2-verify" "$tmp/write_0_0_3.pcd")
case $vecchio in *"arguments of File.Write refuted"*"error: too many parameters calling Write"*) passati=$((passati+1));;
  *) fallito "write_0_0_3.pcd"; echo "$vecchio" >&2;; esac
# change generatori: programmi casuali contro il modello in Python; nessun obbligo proved e' la riga di un errore
mkdir "$tmp/casuali"
if casuali=$(python3 "$qui/uso_prima_casuali.py" 1 60 "$tmp/usoprima" "$qui/cpl2" "$qui/cpl2-verify"); then passati=$((passati+1))   # change uso-prima-assegnazione
else fallito "uso_prima_casuali.py: $casuali"; fi
if casuali=$(python3 "$qui/generatori_casuali.py" 1 25 "$tmp/casuali" --verify); then passati=$((passati+1))
else fallito "generatori_casuali"; echo "$casuali" >&2; fi
mkdir "$tmp/iterable"                                    # change iterable
if casuali=$(python3 "$qui/iterable_casuali.py" 1 60 "$tmp/iterable" "$qui/cpl2" "$qui/cpl2-verify"); then passati=$((passati+1))
else fallito "iterable_casuali"; echo "$casuali" >&2; fi
# change done-e-call: programmi casuali con dei Done, eseguiti raccogliendo la memoria a ogni allocazione
mkdir "$tmp/done"
if ! c++ -g -O1 -DGC_MIN_OBJS=1 -DGC_PERCENT=0 "$qui/interpreter.cpp" "$qui/rete.cpp" "$qui/archivio.cpp" "$qui/sistema.cpp" "$qui/terminale.cpp" "$qui/zlib/libzcpl2.a" -pthread -o "$tmp/igc" 2>/dev/null; then fallito "done_casuali (interpreter.cpp)"
elif casuali=$(python3 "$qui/done_casuali.py" 1 60 "$tmp/done" "$tmp/igc"); then passati=$((passati+1))
else fallito "done_casuali"; echo "$casuali" >&2; fi
# change istruzione-state: programmi casuali con file, stati, switch state e risultati con uno stato
mkdir "$tmp/stati"
if [ -x "$tmp/igc" ]; then
  if casuali=$(python3 "$qui/stati_casuali.py" 1 60 "$tmp/stati" "$tmp/igc"); then passati=$((passati+1))
  else fallito "stati_casuali"; echo "$casuali" >&2; fi
fi
# change modulo-socket: lo stesso con i socket
mkdir "$tmp/socket"
if [ -x "$tmp/igc" ]; then
  if casuali=$(python3 "$qui/socket_casuali.py" 1 25 "$tmp/socket" "$tmp/igc"); then passati=$((passati+1))
  else fallito "socket_casuali"; echo "$casuali" >&2; fi
fi
# change modulo-ipc: programmi che servono le chiamate di un altro, che intanto cambia quello che puo'
mkdir "$tmp/casuali_ipc"
if [ -x "$tmp/igc" ]; then
  if casuali=$(python3 "$qui/ipc_casuali.py" 1 25 "$tmp/casuali_ipc" "$tmp/igc"); then passati=$((passati+1))
  else fallito "ipc_casuali"; echo "$casuali" >&2; fi
fi
# change modulo-os: Pipe aperti da os.Exec in tutti i modi, quello che dice verify contro l'interprete
mkdir "$tmp/casuali_os"
if [ -x "$tmp/igc" ]; then
  if casuali=$(python3 "$qui/os_casuali.py" 1 40 "$tmp/casuali_os" "$tmp/igc"); then passati=$((passati+1))
  else fallito "os_casuali"; echo "$casuali" >&2; fi
fi
# change redef-e-liskov: classi casuali; dichiarazioni, chiamate e scritture come dice l'interprete
mkdir "$tmp/casuali_liskov"
if casuali=$(python3 "$qui/liskov_casuali.py" 300 120 "$tmp/casuali_liskov"); then passati=$((passati+1))
else fallito "liskov_casuali"; echo "$casuali" >&2; fi
# change contratti-ereditati: gerarchie casuali con pre, post e inherited contro un modello in Python
mkdir "$tmp/casuali_contratti"
if casuali=$(python3 "$qui/contratti_casuali.py" 100 25 "$tmp/casuali_contratti" "$qui/cpl2-verify"); then passati=$((passati+1))
else fallito "contratti_casuali"; echo "$casuali" >&2; fi
# change init-e-valori-enum-verify: enum, costruttori con Init e chiamate che modificano attributi, contro l'interprete
mkdir "$tmp/casuali_enum"
if casuali=$(python3 "$qui/enum_casuali.py" 1 60 "$tmp/casuali_enum" "$qui/cpl2" "$qui/cpl2-verify"); then passati=$((passati+1))
else fallito "enum_casuali"; echo "$casuali" >&2; fi
# change delega: decoratori annidati, derivate, get_x e set_x contro un modello in Python
mkdir "$tmp/casuali_delega"
if casuali=$(python3 "$qui/delega_casuali.py" 215 30 "$tmp/casuali_delega" "$qui/cpl2" "$qui/cpl2-verify"); then passati=$((passati+1))
else fallito "delega_casuali"; echo "$casuali" >&2; fi
# change attributi-negli-effetti: le liste di cpl2-verify --effects contro quello che i metodi leggono e modificano davvero
mkdir "$tmp/casuali_effetti"
if casuali=$(python3 "$qui/effetti_casuali.py" 1 300 "$tmp/casuali_effetti" "$qui/cpl2" "$qui/cpl2-verify"); then passati=$((passati+1))
else fallito "effetti_casuali"; echo "$casuali" >&2; fi
# change eventi: emittenti, osservatori che si collegano e scollegano, contro un modello in Python; i "proved" eseguiti
mkdir "$tmp/casuali_eventi"
if casuali=$(python3 "$qui/eventi_casuali.py" 1 150 "$tmp/casuali_eventi" "$qui/cpl2" "$qui/cpl2-verify"); then passati=$((passati+1))
else fallito "eventi_casuali"; echo "$casuali" >&2; fi
# change attributi-per-nome: lo stesso programma con il punto, con LoadAttr/StoreAttr e un nome costante, e con un nome qualunque
mkdir "$tmp/casuali_attributi"
if casuali=$(python3 "$qui/attributi_casuali.py" 1 60 "$tmp/casuali_attributi" "$qui/cpl2" "$qui/cpl2-verify"); then passati=$((passati+1))
else fallito "attributi_casuali"; echo "$casuali" >&2; fi
# change libreria-tui: gli esiti sulla libreria, senza valori e senza righe (cambiano a ogni ritocco): nessun refuted, e nessun
# "not proved" in piu' di quelli gia' letti uno per uno. Per rifarlo dopo averli letti: lo stesso comando > test/verifica/lib_tui.esiti
"$qui/cpl2-verify" "$qui/lib/tui.pcd" 2>&1 | grep -E "^tui:.* (refuted|not proved)$" | sed 's/^tui:[0-9]*: //' | LC_ALL=C sort | uniq -c > "$tmp/lib_tui.esiti"
if diff "$qui/test/verifica/lib_tui.esiti" "$tmp/lib_tui.esiti" >&2; then passati=$((passati+1))
else fallito "lib/tui"; fi
# change libreria-sqlite: lo stesso per lib/sqlite
"$qui/cpl2-verify" "$qui/lib/sqlite.pcd" 2>&1 | grep -E "^sqlite:.* (refuted|not proved)$" | sed 's/^sqlite:[0-9]*: //' | LC_ALL=C sort | uniq -c > "$tmp/lib_sqlite.esiti"
if diff "$qui/test/verifica/lib_sqlite.esiti" "$tmp/lib_sqlite.esiti" >&2; then passati=$((passati+1))
else fallito "lib/sqlite"; fi
echo "verify_test: $passati passed, $falliti failed" >&2
[ $falliti -eq 0 ]
