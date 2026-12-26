#!/bin/bash
# repl_test.sh: verifica la sessione interattiva (./interpreter -i) e l'opzione --repl del
# compilatore. A parte, come cli_test.c e jit_test.cpp: runtest non fornisce standard input.
#   make && ./repl_test.sh
# Lavora in una directory temporanea; stampa ogni caso fallito ed esce con 1 se ce n'e' uno.

RADICE=$(cd "$(dirname "$0")" && pwd)
I="$RADICE/interpreter"
C="$RADICE/compiler"
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
cd "$T" || exit 1
falliti=0

# caso <nome> <codice atteso> <stdout atteso> <stderr atteso (sottostringa, "" = vuoto)> -- comando...
# lo standard input del comando e' il file in.txt preparato prima
caso(){
  local nome=$1 rcAtteso=$2 outAtteso=$3 errAtteso=$4; shift 5
  "$@" < in.txt > out.txt 2> err.txt
  local rc=$?
  local out; out=$(cat out.txt)
  local err; err=$(cat err.txt)
  local ok=1
  [ "$rc" = "$rcAtteso" ] || ok=0
  [ "$out" = "$outAtteso" ] || ok=0
  if [ -z "$errAtteso" ]; then [ -z "$err" ] || ok=0
  else [[ "$err" == *"$errAtteso"* ]] || ok=0; fi
  if [ $ok = 1 ]; then echo "ok      $nome"
  else
    echo "FAILED  $nome: rc=$rc (expected $rcAtteso)"
    echo "        stdout: [$out] expected [$outAtteso]"
    echo "        stderr: [$err] expected [$errAtteso]"
    falliti=$((falliti+1))
  fi
}
input(){ printf '%s\n' "$@" > in.txt; }

# --- compilatore --repl (il p-code parziale di un pezzo non compilato non interessa: si scarta)
replSenzaPcode(){ "$C" --repl > /dev/null; }
input 'if true';               caso "repl: blocco aperto" 2 "" "" -- replSenzaPcode
input '? (1 +';                caso "repl: parentesi aperta" 2 "" "" -- replSenzaPcode
input 'var int y = 3';         caso "repl: errore vero" 1 "" "syntax error" -- replSenzaPcode
input '? 1'
"$C" < in.txt > senza.pcd
caso "repl: pezzo completo" 0 "$(cat senza.pcd)" "" -- "$C" --repl

input 'func int f() ...' '? 1';  caso "repl: corpo separato mancante" 2 "" "" -- replSenzaPcode

# --- sessione
input 'func int f(int i) ...' '... func f' '  result := i' 'end' '? f(2)'
                                                                 caso "corpo separato" 0 "2" "" -- "$I" -i
input 'func int f() ...';                                        caso "corpo separato mai scritto" 0 "" "f has no body" -- "$I" -i
input 'var int x := 3' '? x + 1';                                caso "stato fra due pezzi" 0 "4" "" -- "$I" -i
input 'func int doppio(int n)' '  result := n * 2' 'end' '? doppio(21)'
                                                                 caso "pezzo su piu' righe" 0 "42" "" -- "$I" -i
input '? 1 + (2' '+ 3)';                                         caso "parentesi aperta" 0 "6" "" -- "$I" -i
input '1 + 2';                                                   caso "nessuna eco" 0 "" "" -- "$I" -i
input 'var int x := 1' 'var int x := 2' '? x';                   caso "ridichiarazione" 0 "1" "stdin:1: x: name already in context" -- "$I" -i
input 'const int k := 1' 'k := 2' '? k';                         caso "costante di un pezzo precedente" 0 "1" "stdin:1: k: a constant cannot be assigned" -- "$I" -i
input 'var int y = 3' '? 5';                                     caso "errore di sintassi" 0 "5" "1:11: syntax error: " -- "$I" -i
input 'var int a := 1' 'a := 2; ? 1 div 0' '? a';                caso "errore a runtime con effetti" 0 "2" "stdin:1: integer division by zero" -- "$I" -i
input 'begin "b"' '  ? 7' 'end';                                  caso "begin su piu' righe" 0 "7" "" -- "$I" -i
input '? "ciao"';                                                caso "input da file, niente prompt" 0 "ciao" "" -- "$I" -i
input 'if true';                                                 caso "blocco non chiuso alla fine" 0 "" "'if' opened here has no matching 'end'" -- "$I" -i
: > in.txt;                                                      caso "input vuoto" 0 "" "" -- "$I" -i

# --- '\' in fondo alla riga (change continuazione-riga)
input '? 1 + \' '  2' '? 5';                                     caso "continuazione" 0 $'3\n5' "" -- "$I" -i
input '? 3 \' '' '? 4';                                          caso "continuazione chiusa da una riga vuota" 0 $'3\n4' "" -- "$I" -i
input '? 1 + \';                                                 caso "compiler --repl: continuazione incompleta" 2 "" "" -- bash -c "'$C' --repl > /dev/null"
input '? 1 \ + 2' '? 4';                                         caso "'\' non in fondo" 0 "4" "'\' must be at the end of the line" -- "$I" -i

# --- uscita, comandi, Ctrl-C (change repl-uscita)
input '? 1' '  :quit  ' '? 2';                                   caso "quit" 0 "1" "" -- "$I" -i
input ':help' '? 1';                                             caso "comando sconosciuto" 0 "1" "unknown session command: :help" -- "$I" -i
input 'var any d := {"a"' ': 1}' '? d["a"]';                     caso "due punti dentro un pezzo" 0 "1" "" -- "$I" -i
input '? 1';                                                     caso "niente benvenuto senza terminale" 0 "1" "" -- "$I" -i
export TMPDIR="$T/tmpdir"; mkdir -p "$TMPDIR"
( printf 'while true\nend\n'; sleep 2 ) | timeout --preserve-status -s INT 1 "$I" -i > /dev/null 2>&1
rc=$?; rimaste=$(ls -A "$TMPDIR" | wc -l)
if [ $rc = 130 ] && [ $rimaste = 0 ]; then echo "ok      Ctrl-C su un pezzo in esecuzione"
else echo "FAILED  Ctrl-C su un pezzo in esecuzione: rc=$rc (expected 130), directory rimaste $rimaste"; falliti=$((falliti+1)); fi
if command -v script > /dev/null; then
  # un terminale vero (pseudo-terminale): \003 e' Ctrl-C, che al prompt scarta il pezzo
  out=$( (printf 'var int x := 5\n'; sleep 0.5; printf 'if x > 0\n'; sleep 0.5; printf '\003'; sleep 0.5
          printf '? x\n'; sleep 0.5; printf ':quit\n'; sleep 0.5) | script -qec "$I -i" /dev/null | tr -d '\r')
  if [[ "$out" == *"cpl2 interactive session: type :quit or Ctrl-D to exit"* ]] && [[ "$out" == *$'^C\ncpl2> ? x\n5'* ]]
  then echo "ok      Ctrl-C al prompt e benvenuto su terminale"
  else echo "FAILED  Ctrl-C al prompt e benvenuto su terminale: [$out]"; falliti=$((falliti+1)); fi
  rimaste=$(ls -A "$TMPDIR" | wc -l)
  [ $rimaste = 0 ] || { echo "FAILED  directory della sessione rimaste: $rimaste"; falliti=$((falliti+1)); }
fi
unset TMPDIR

# --- sessione dopo un programma
printf 'var int totale := 10\n' > prog.cpl
printf 'var int a := 7\n? 1 div 0\n' > progf.cpl
mkdir -p dir; printf 'var int x := 1\n' > dir/prog.cpl; printf 'var int v := 5\n' > dir/m.cpl
"$C" prog.cpl progf.cpl dir/prog.cpl dir/m.cpl
input '? totale * 2';                                            caso "ispezione dopo il programma" 0 "20" "" -- "$I" -i prog.pcd
input '? a';                                                     caso "programma che fallisce" 0 "7" "progf:2: integer division by zero" -- "$I" -i progf.pcd
input 'import m' '? m.v';                                        caso "import relativi al programma" 0 "5" "" -- "$I" -i dir/prog.pcd
input '? 1';                                                     caso "programma che non si carica" 1 "" "cannot open p-code file: manca.pcd" -- "$I" -i manca.pcd

input 'var int s := 0' 'for each int v in [1, 2, 3] while v < 3 until s > 0' '  s := s + v' 'end' '? s'; caso "while e until nella testa di un for each" 0 "1" "" -- "$I" -i
input 'func int p() generator' '  yield 1' '  yield 2' 'end' 'var any g := p()' '? g.Next()' '? g.Next(), g.Eof()'; caso "un generatore fra piu' pezzi" 0 $'1\n2true' "" -- "$I" -i
input 'class C' '  proc Done()' '    ? "via"' '  end' 'end' 'var C c := C()' 'var C d := C()' 'd.Done()' '? 1'; caso "Done alla fine della sessione" 0 $'via\n1\nvia' "" -- "$I" -i
input 'var any state := 1' '? state' 'import file' 'var file.MemFile m := file.MemFile()' 'state m.Opened, \' ' m.Readable' 'switch state m' 'case Opened' '? "aperto"' 'end' 'state m.Closed'; caso "state, il nome e il comando" 0 $'1\naperto' "stdin:1: state: m is not in state file.MemFile.Closed" -- "$I" -i --contracts
# --- opzioni
input 'var int n := "a"' '? 3';                                  caso "con il check di tipo" 0 "3" "is not compatible with type int" -- "$I" -i -c
input '';                                                        caso "con la misura" 1 "" "-i and -b cannot be combined" -- "$I" -i -b prog.pcd
# dopo il programma gli argomenti sono suoi (change modulo-param)
input 'import param' '? param.Args()';                            caso "argomenti del programma" 0 "[prog.pcd,-b]" "" -- "$I" -i prog.pcd prog.pcd -b
"$I" --help | grep -q -- "--interactive, -i" && echo "ok      uso con --interactive, -i" || { echo "FAILED  uso con --interactive, -i"; falliti=$((falliti+1)); }
mkdir -p solo; cp "$I" solo/
input '? 1';                                                     caso "interprete senza compilatore" 1 "" "jit: compiler not found: " -- solo/interpreter -i

if [ $falliti = 0 ]; then echo "repl_test: all passed"; exit 0; fi
echo "repl_test: $falliti failed"; exit 1
