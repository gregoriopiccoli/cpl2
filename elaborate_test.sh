#!/bin/bash
# prove di elaborate (change elaborazione) con assistenti finti: nessuna rete, nessun assistente vero.
# make && ./elaborate_test.sh     (serve z3, come verify_test.sh; circa 15 s: un caso aspetta il limite di tempo)
# Ogni caso e' una funzione, gira nella sua cartella e tutti insieme.
RADICE="$(cd "$(dirname "$0")" && pwd)"
T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
unset CPL2_ASSISTANT
E="$RADICE/elaborate"

# l'assistente finto: la prima richiesta (descrivi) riceve una frase; le altre r1, r2, r3 (l'ultima si ripete).
# Le richieste restano in q1, q2... e d1, d2...
cat > "$T/finto" <<'A'
#!/bin/bash
q="$(cat)"
if [[ "$q" == "You read code"* ]]; then n=$(ls d[0-9]* 2>/dev/null | wc -l); printf '%s\n' "$q" > d$((n+1)); echo "It does something."; exit 0; fi
n=$(ls q[0-9]* 2>/dev/null | wc -l); n=$((n+1)); printf '%s\n' "$q" > q$n
[ -f durante ] && bash ./durante
while [ ! -f r$n ] && [ $n -gt 1 ]; do n=$((n-1)); done
cat r$n
A
chmod +x "$T/finto"

uguale(){ if [ "$2" = "$3" ]; then echo ok; else echo "FAILED  $CASO: $1"; echo "  expected: $2"; echo "  found:    $3"; fi; }
contiene(){ if [[ "$3" == *"$2"* ]]; then echo ok; else echo "FAILED  $CASO: $1"; echo "  missing: $2"; echo "  in:      $3"; fi; }
manca(){ if [[ "$3" != *"$2"* ]]; then echo ok; else echo "FAILED  $CASO: $1"; echo "  unexpected: $2"; fi; }
el(){ out="$("$E" --assistant "$T/finto" "$@" 2>err)"; rc=$?; err="$(cat err)"; }
senza_impronte(){ sed -E 's/#[0-9a-f]{8}/#H/' "$1"; }

massimo='-- massimo
func int trovaMax(array[int]! a) pure
  =? "restituisce il massimo di a"   -- nota mia
  result := 0
  for each int v in a
    if v > result
      result := v
    end
  end
end

? trovaMax([1, 5, 3])'

caso_smentito(){
  printf '%s\n' "$massimo" > m.cpl; cp m.cpl prima.cpl
  printf 'verdict ko\ncomment con soli negativi restituisce 0\nafter test trovaMax([-3, -1]) = -1\n' > r1
  el m.cpl
  uguale rc 0 $rc
  uguale sorgente '-- massimo
func int trovaMax(array[int]! a) pure
  =? "restituisce il massimo di a" ko #H  -- nota mia
  -- con soli negativi restituisce 0
  result := 0
  for each int v in a
    if v > result
      result := v
    end
  end
end
test trovaMax([-3, -1]) = -1

? trovaMax([1, 5, 3])' "$(senza_impronte m.cpl)"
  contiene rapporto 'm.cpl:3: =? "restituisce il massimo di a" ko
  checks: 0 post, 1 test (run)
  m:12: test trovaMax failed' "$out"
  contiene fallito 'test trovaMax failed: expected -1, got 0' "$out"
  manca "la descrizione non vede la frase" "restituisce il massimo" "$(cat d1)"
  manca "la descrizione non vede i commenti" "nota mia" "$(cat d1)"
  contiene "la richiesta ha la frase" "restituisce il massimo di a" "$(cat q1)"
  contiene "la richiesta ha la descrizione" "It does something." "$(cat q1)"
  # l'esito e' valido: niente da fare
  rm -f q1 d1; cp m.cpl m2; el m.cpl; uguale "di nuovo rc" 0 $rc; uguale "di nuovo" "elaborate: nothing to do" "$out"
  uguale "nessuna richiesta" "" "$(ls q1 d1 2>/dev/null)"; uguale "file identico" "$(cat m2)" "$(cat m.cpl)"
  # corretto il codice, l'esito e' scaduto; il test che c'e' basta per ok
  sed -i 's/result := 0/result := iif(a.Len > 0, a[0], nil)/' m.cpl
  out="$("$E" --list m.cpl)"; contiene scaduto '"restituisce il massimo di a" outdated' "$out"
  printf 'verdict ok\ncomment con soli negativi restituisce 0\nafter law trovaMax.presente(array[int]! a, int! i) i >= 0 and i < a.Len implies trovaMax(a) >= a[i]\nafter test trovaMax for each [[1, 2], [-3, -1], [0, 1]]\n' > r1
  el m.cpl; uguale "ok rc" 0 $rc
  contiene "ok" '=? "restituisce il massimo di a" ok #' "$(cat m.cpl)"
  uguale "commento non ripetuto" 1 "$(grep -c 'con soli negativi' m.cpl)"
  contiene "le prove dopo il test" 'test trovaMax([-3, -1]) = -1
law trovaMax.presente' "$(cat m.cpl)"
  out="$("$RADICE/compiler" m.cpl && "$RADICE/interpreter" -c -l m 2>&1)"; contiene "i test passano" ", 0 failed" "$out"
  out="$("$E" --list m.cpl)"; contiene "valido" '" ok' "$out"
}
caso_ask(){
  printf '%s\n' "$massimo" > m.cpl; cp m.cpl prima
  printf 'verdict ask\n' > r1; el m.cpl
  uguale "senza commento rc" 1 $rc; uguale "senza commento" "$(cat prima)" "$(cat m.cpl)"
  rm q*; printf 'verdict ask\ncomment che cosa deve dare con un array vuoto?\n' > r1; el m.cpl
  uguale rc 0 $rc; contiene esito '" ask #' "$(cat m.cpl)"; contiene commento '-- che cosa deve dare con un array vuoto?' "$(cat m.cpl)"
}
rifiuto(){  # nome, risposta, motivo
  printf '%s\n' "$massimo" > m.cpl; cp m.cpl prima; rm -f q* d*
  printf '%b\n' "$2" > r1; el m.cpl
  uguale "$1 rc" 1 $rc; uguale "$1 file" "$(cat prima)" "$(cat m.cpl)"; contiene "$1 motivo" "$3" "$out"; uguale "$1 richieste" 3 "$(ls q* | wc -l)"
}
caso_rifiuti1(){
  rifiuto codice 'verdict ko\ncode\nresult := 1\nend code' "'code' is not allowed for =?"
  contiene "motivo all'assistente" "=== IT WAS REJECTED ===
'code' is not allowed" "$(cat q2)"
  rifiuto "senza verdetto" 'comment boh' "no 'verdict'"
  rifiuto "verdetto strano" 'verdict yes' "must be ok, ko or ask"
  rifiuto "riga sconosciuta" 'verdict ok\nIl codice va bene.' "unknown line in the answer"
}
caso_rifiuti2(){
  rifiuto "ok senza prove" 'verdict ok' "needs at least a post, or a test"
  rifiuto "legge mai eseguita" 'verdict ok\nafter law trovaMax.x(array[int]! a) trovaMax(a) >= 0' "a law counts when"
  rifiuto "ko che non fallisce" 'verdict ko\nafter test trovaMax([1]) = 1' "nothing fails"
  rifiuto "ok che fallisce" 'verdict ok\nafter test trovaMax([-1]) = -1' "laws or tests fail"
}
caso_rifiuti3(){
  rifiuto "due istruzioni" 'verdict ok\nhead post result >= 0; result := 7' "needs one post or pre statement"
  rifiuto "assume" 'verdict ok\nat 4 assume false' "needs one assert or invariant statement"
  rifiuto "altra funzione" 'verdict ok\nafter test Str(1) = "1"' "must be about trovaMax"
  rifiuto "riga fuori" 'verdict ok\nat 12 assert true' "not the first line of a statement of this body"
  rifiuto "non un ciclo" 'verdict ok\nat 4 invariant true' "not the head of a loop"
  rifiuto "non compila" 'verdict ok\nhead post pippo(' "not closed"
  rifiuto "non compila 2" 'verdict ok\nhead post result >= >= 1' "does not compile"
}
caso_secondo_tentativo(){
  printf '%s\n' "$massimo" > m.cpl
  echo 'verdict ok' > r1; printf 'verdict ok\nhead post result >= 0\nat 6 assert v <> nil\nat 5 invariant result >= 0\n' > r2
  el m.cpl; uguale rc 0 $rc; uguale richieste 2 "$(ls q* | wc -l)"
  uguale sorgente '  =? "restituisce il massimo di a" ok #H  -- nota mia
  post result >= 0
  result := 0
  for each int v in a
    invariant result >= 0
    assert v <> nil
    if v > result' "$(senza_impronte m.cpl | sed -n 3,9p)"
  contiene rapporto "checks: 1 post" "$out"
}
caso_metodo(){
  cat > m.cpl <<'X'
class conto
  var int! saldo := 0
  proc versa(int! n)
    =? "aggiunge n al saldo"
    saldo := saldo + n
  end
end
var int! x := 1
begin "blocco"
  =? "x diventa 3"
  x := 2
end
X
  cp m.cpl prima
  printf 'verdict ok\nafter law versa.x(int n) true\n' > r1
  el --line 4 m.cpl; uguale "legge rc" 1 $rc; contiene legge "need a func or proc of the module" "$out"; uguale "legge file" "$(cat prima)" "$(cat m.cpl)"
  rm q*; printf 'verdict ok\nhead post saldo = old.saldo + n\n' > r1
  el --line 4 m.cpl; uguale rc 0 $rc; contiene metodo '=? "aggiunge n al saldo" ok #' "$(cat m.cpl)"
  contiene "solo una riga" '=? "x diventa 3"
  x := 2' "$(cat m.cpl)"
  contiene "dimostrato" "(1 proved)" "$out"
  rm q*; printf 'verdict ko\nhead post x = 3\n' > r1
  el m.cpl; uguale "blocco rc" 0 $rc; contiene blocco '=? "x diventa 3" ko #' "$(cat m.cpl)"; contiene confutato "post refuted" "$out"
}
caso_svolgi(){
  cat > m.cpl <<'X'
func int! doppio(int! n)
  pre n < 1000
  -? "il doppio di n"
end
func int! altro(int! n)
  var int! k := 1
  -? "metti in k il quadrato di n"
  result := k
end
var int z := 1
? altro(3), " ", doppio(4)
X
  printf 'code\nif n > 0\n  k := n * n\nelse\n  k := n * n\nend\nend code\n' > r1
  printf 'code\n    result := n * 2\nend code\nhead post result = n + n\nafter test doppio(4) = 8\n' > r2
  el m.cpl; uguale rc 0 $rc
  uguale sorgente 'func int! doppio(int! n)
  =? "il doppio di n"
  post result = n + n
  pre n < 1000
  result := n * 2
end
test doppio(4) = 8
func int! altro(int! n)
  var int! k := 1
  begin
    =? "metti in k il quadrato di n"
    if n > 0
      k := n * n
    else
      k := n * n
    end
  end
  result := k
end
var int z := 1
? altro(3), " ", doppio(4)' "$(cat m.cpl)"
 uguale "rapporto con le righe finali" 'm.cpl:2: -? "il doppio di n" written: now an open =?
  checks: 1 post (1 proved), 1 test (run)
  m:5: overflow refuted
m.cpl:11: -? "metti in k il quadrato di n" written: now an open =?
  m:13: overflow refuted
  m:15: overflow refuted
  the program stops before the end: m:5: program not implemented: ToDo il doppio di n' "$out"
  out="$("$E" --list m.cpl)"; uguale "restano aperte" 'm.cpl:2: =? "il doppio di n" open
m.cpl:11: =? "metti in k il quadrato di n" open' "$out"
}
caso_assume(){
  printf 'func int! f(int! n)\n  -? "n"\nend\n' > m.cpl; cp m.cpl prima
  printf 'code\nassume n > 0\nresult := n\nend code\n' > r1
  el m.cpl; uguale rc 1 $rc; uguale file "$(cat prima)" "$(cat m.cpl)"; contiene motivo "'assume' is not allowed" "$out"; uguale tentativi 3 "$(ls q* | wc -l)"
  rm q*; printf 'code\nresult := n\nend\n? "fuori"\nfunc int g()\nend code\n' > r1
  el m.cpl; uguale "end in piu' rc" 1 $rc; uguale "end in piu'" "$(cat prima)" "$(cat m.cpl)"
}
caso_espressione(){
  printf 'var int x := 1\nx := -? "la media"\n' > m.cpl; cp m.cpl prima; echo > r1
  el m.cpl; uguale rc 1 $rc; contiene rapporto 'm.cpl:2: -? "la media" left: inside an expression' "$out"; uguale file "$(cat prima)" "$(cat m.cpl)"
  uguale "nessuna richiesta" "" "$(ls q1 2>/dev/null)"
}
caso_opzioni(){
  printf '%s\n' "$massimo" > m.cpl; cp m.cpl prima
  out="$("$E" m.cpl 2>&1)"; uguale "senza assistente rc" 2 $?; uguale "senza assistente" "elaborate: no assistant: use --assistant or set CPL2_ASSISTANT" "$out"
  out="$("$E" --list m 2>&1)"; uguale "list rc" 0 $?; uguale list 'm:3: =? "restituisce il massimo di a" open' "$out"
  printf 'verdict ok\nhead post result >= 0\n' > r1
  el --dry-run m.cpl; uguale "dry rc" 0 $rc; contiene "dry stdout" 'post result >= 0' "$out"; contiene "dry rapporto" '" ok' "$err"; uguale "dry file" "$(cat prima)" "$(cat m.cpl)"
  out="$(CPL2_ASSISTANT="$T/finto" "$E" m.cpl 2>&1)"; uguale "variabile rc" 0 $?; contiene variabile '" ok #' "$(cat m.cpl)"
  "$E" --line 99 m.cpl 2>err; uguale "riga senza segno rc" 2 $?; contiene "riga senza segno" "no mark on line 99" "$(cat err)"
  "$E" -z m.cpl 2>err; uguale "opzione rc" 2 $?; contiene opzione "unknown option: -z" "$(cat err)"
  "$E" manca.cpl 2>err; uguale "manca rc" 2 $?; contiene manca "cannot open source: manca.cpl" "$(cat err)"
  echo 'var int x = 3' > e.cpl; "$E" --list e.cpl 2>err; uguale "errori rc" 2 $?; contiene errori "e.cpl does not compile" "$(cat err)"
  out="$("$E" --assistant false prima.cpl 2>&1)"; cp prima p.cpl; out="$("$E" --assistant false p.cpl 2>&1)"; uguale "assistente fallito rc" 1 $?; contiene "assistente fallito" "the assistant failed (exit 1)" "$out"
  uguale "niente resta" "" "$(ls *.elaborate *.pcd 2>/dev/null)"
}
caso_cambiato(){
  printf '%s\n' "$massimo" > m.cpl; echo 'echo "-- salvato" >> m.cpl' > durante
  printf 'verdict ok\nhead post result >= 0\n' > r1
  el m.cpl; uguale rc 1 $rc; contiene errore "has changed in the meantime: not written" "$err"
  uguale file "$massimo
-- salvato" "$(cat m.cpl)"
}
caso_infinito(){
  printf 'func int! f(int! n)\n  -? "n"\nend\n? f(1)\n' > m.cpl
  printf 'code\nwhile true\n  n := 1\nend\nresult := n\nend code\n' > r1; printf 'code\nresult := n\nend code\n' > r2
  el m.cpl; uguale rc 0 $rc; contiene motivo "did not finish in 10 seconds" "$(cat q2)"; contiene file "result := n" "$(cat m.cpl)"; manca file "while" "$(cat m.cpl)"
}
caso_file(){
  mkdir geo; printf 'import file\nproc scrivi()\n  var file.File f := file.File()\n  f.Open("scritto.txt", "w")\n  f.WriteLine("a")\n  f.Close()\nend\n' > geo/base.cpl
  printf 'import geo.base\nbase.scrivi()\nfunc int! f(int! n)\n  =? "n piu uno"\n  result := n + 1\nend\n' > m.cpl; cp m.cpl prima
  printf 'verdict ok\nafter test f(1) = 2\n' > r1
  el m.cpl; uguale rc 1 $rc; contiene motivo "not run: the program uses the module file" "$out"; uguale file "$(cat prima)" "$(cat m.cpl)"
  rm q*; el --run m.cpl; uguale "run rc" 0 $rc; contiene run '" ok #' "$(cat m.cpl)"; uguale "scritto altrove" "" "$(ls scritto.txt 2>/dev/null)"
  uguale "nessun pcd" "" "$(find . -name '*.pcd')"
}
caso_chiamante(){  # un post aggiunto a f fa cambiare l'impronta di g, elaborata prima: deve essere scritta quella finale
  printf 'func int! f(int! n)\n  =? "uno"\n  result := n\nend\nfunc int! g(int! n)\n  =? "due"\n  result := f(n)\nend\n' > m.cpl
  printf 'verdict ok\nhead post result = n\n' > r1
  el m.cpl; uguale rc 0 $rc; out="$("$E" --list m.cpl)"
  uguale "tutte valide" 2 "$(printf '%s\n' "$out" | grep -c '" ok$')"
}
caso_risposta(){  # --answer e --code (change skill-elaborate): nessun assistente, un tentativo
  { printf '%s\n' "$massimo"; printf 'test trovaMax([2]) = 2\nlaw trovaMax.zero(int n) trovaMax([]) = 0\n'; } > m.cpl; cp m.cpl prima
  export CPL2_ASSISTANT="touch $PWD/chiamato; false"
  a(){ out="$("$E" "$@" 2>err)"; rc=$?; err="$(cat err)"; }
  a --line 3 --code m.cpl; uguale "code rc" 0 $rc
  uguale code 'func int trovaMax(array[int]! a) pure
  result := 0
  for each int v in a
    if v > result
      result := v
    end
  end
end' "$out"
  printf 'verdict ok\nafter test trovaMax([-1]) = -1\n' > r
  a --line 3 --answer r m.cpl; uguale "rifiutata rc" 1 $rc
  uguale rifiutata "m.cpl:3: =? \"restituisce il massimo di a\" rejected: 'verdict ok', but laws or tests fail:
  m:11: test trovaMax failed: expected -1, got 0" "$out"
  uguale "rifiutata file" "$(cat prima)" "$(cat m.cpl)"
  a --answer r m.cpl; uguale "senza line rc" 2 $rc; uguale "senza line" "elaborate: --answer needs --line" "$err"
  a --code m.cpl; uguale "code senza line" "elaborate: --code needs --line" "$err"
  a --line 3 --answer manca m.cpl; uguale "manca rc" 2 $rc; uguale manca "elaborate: cannot open answer: manca" "$err"
  a --line 3 --answer r --assistant x m.cpl; uguale "con assistant rc" 2 $rc; uguale "con assistant" "elaborate: --answer and --assistant cannot be combined" "$err"
  a --line 3 --answer r --list m.cpl; uguale "con list" "elaborate: --answer and --list cannot be combined" "$err"
  a --line 3 --answer r --code m.cpl; uguale "con code" "elaborate: --answer and --code cannot be combined" "$err"
  a --line 4 --answer r m.cpl; uguale "riga senza segno" "elaborate: no mark on line 4" "$err"
  printf 'verdict ko\nafter test trovaMax([-1]) = -1\n' > r
  a --line 3 --answer r --dry-run m.cpl; uguale "dry rc" 0 $rc; contiene dry '" ko #' "$out"; uguale "dry file" "$(cat prima)" "$(cat m.cpl)"
  out="$("$E" --line 3 --answer - m.cpl < r)"; uguale "stdin rc" 0 $?; contiene stdin '" ko #' "$(cat m.cpl)"; contiene test 'test trovaMax([-1]) = -1' "$(cat m.cpl)"
  a --line 3 --answer r m.cpl; uguale "di nuovo rc" 0 $rc; uguale "test non ripetuto" 1 "$(grep -c 'trovaMax(\[-1\])' m.cpl)"
  printf 'func int! f(int! n)\n  -? "n piu uno"\nend\n' > s.cpl; printf 'code\nresult := n + 1\nend code\n' > r
  a --line 2 --code s.cpl; uguale "code di -? rc" 2 $rc; uguale "code di -?" "elaborate: line 2 is a -?: there is no code yet" "$err"
  a --line 2 --answer r s.cpl; uguale "svolto rc" 0 $rc; uguale svolto 'func int! f(int! n)
  =? "n piu uno"
  result := n + 1
end' "$(cat s.cpl)"
  uguale "assistente mai chiamato" "" "$(ls chiamato 2>/dev/null)"
}
caso_continuazione(){  # '\' in fondo alla riga: testata e codice su due righe
  printf 'func int! f(int! n) \\\n  n > 0 >> \n  =? "n piu uno"\n  result := n + \\\n    1\nend\n' > m.cpl
  printf 'verdict ok\nhead post result = n + 1\n' > r
  out="$("$E" --line 3 --answer r m.cpl 2>&1)"; uguale rc 0 $?
  uguale sorgente 'func int! f(int! n) \
  n > 0 >> 
  =? "n piu uno" ok #H
  post result = n + 1
  result := n + \
    1
end' "$(senza_impronte m.cpl)"
}
caso_formato(){  # CRLF e ultima riga senza fine riga restano; il collegamento resta un collegamento
  mkdir vero; printf 'func int! f(int! n)\r\n  =? "n"\r\n  result := n\r\nend\r\n? 1' > vero/m.cpl; chmod 640 vero/m.cpl; ln -s vero/m.cpl m.cpl
  printf 'verdict ok\nhead post result = n\n' > r1
  el m.cpl; uguale rc 0 $rc; uguale collegamento "vero/m.cpl" "$(readlink m.cpl)"; uguale permessi 640 "$(stat -c %a vero/m.cpl)"
  uguale "fine riga" 5 "$(grep -c $'\r$' vero/m.cpl)"; uguale "ultima riga" "? 1" "$(tail -c 3 vero/m.cpl)"
}

casi="$(declare -F | sed -n 's/^declare -f caso_//p')"
for c in $casi; do mkdir "$T/$c"; (cd "$T/$c" && CASO=$c && caso_$c > "$T/$c.esito" 2>&1) & done
wait
ok=0; no=0
for c in $casi; do
  ok=$((ok+$(grep -c '^ok$' "$T/$c.esito"))); no=$((no+$(grep -c '^FAILED' "$T/$c.esito"))); grep -v '^ok$' "$T/$c.esito"
done
echo "elaborate_test: $ok passed, $no failed"
[ $no -eq 0 ]
