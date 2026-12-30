#!/bin/bash
# prove di elaborate (change elaborazione) con assistenti finti: nessuna rete, nessun assistente vero.
# make && ./elaborate_test.sh     (serve z3, come verify_test.sh; circa 15 s: un caso aspetta il limite di tempo)
# Ogni caso e' una funzione, gira nella sua cartella e tutti insieme.
RADICE="$(cd "$(dirname "$0")" && pwd)"
T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
unset CPL2_ASSISTANT
E="$RADICE/cpl2-elaborate"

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
  out="$("$RADICE/cpl2-comp" m.cpl && "$RADICE/cpl2" -c -l m 2>&1)"; contiene "i test passano" ", 0 failed" "$out"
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
  printf 'import geo.base\ngeo.base.scrivi()\nfunc int! f(int! n)\n  =? "n piu uno"\n  result := n + 1\nend\n' > m.cpl; cp m.cpl prima
  printf 'verdict ok\nafter test f(1) = 2\n' > r1
  el m.cpl; uguale rc 1 $rc; contiene motivo "not run: the program uses the module file" "$out"; uguale file "$(cat prima)" "$(cat m.cpl)"
  rm q*; el --run m.cpl; uguale "run rc" 0 $rc; contiene run '" ok #' "$(cat m.cpl)"; uguale "scritto altrove" "" "$(ls scritto.txt 2>/dev/null)"
  uguale "nessun pcd" "" "$(find . -name '*.pcd')"
}
caso_socket(){   # change modulo-socket: come un file, anche se lo importa un altro modulo
  printf 'import socket\nfunc str Nome()\n  result := socket.GetHost()\nend\n' > base.cpl
  printf 'import base\nfunc int! f(int! n)\n  =? "n piu uno"\n  result := n + 1\nend\n' > m.cpl; cp m.cpl prima
  printf 'verdict ok\nafter test f(1) = 2\n' > r1
  el m.cpl; uguale rc 1 $rc; contiene motivo "not run: the program uses the module socket" "$out"; uguale file "$(cat prima)" "$(cat m.cpl)"
  rm q*; el --run m.cpl; uguale "run rc" 0 $rc; contiene run '" ok #' "$(cat m.cpl)"
}
caso_zip(){      # change modulo-zip: legge e scrive file, anche se lo importa un altro modulo
  printf 'import zip\nfunc int Quanti()\n  result := zip.Zip().Name.Len\nend\n' > base.cpl
  printf 'import base\nfunc int! f(int! n)\n  =? "n piu uno"\n  result := n + 1\nend\n' > m.cpl; cp m.cpl prima
  printf 'verdict ok\nafter test f(1) = 2\n' > r1
  el m.cpl; uguale rc 1 $rc; contiene motivo "not run: the program uses the module zip" "$out"; uguale file "$(cat prima)" "$(cat m.cpl)"
  rm q*; el --run m.cpl; uguale "run rc" 0 $rc; contiene run '" ok #' "$(cat m.cpl)"
}
caso_os(){       # change modulo-os: lancia programmi e cancella file, anche se lo importa un altro modulo
  printf 'import os\nfunc int Quanti()\n  result := os.Wait(0, 0)\nend\n' > base.cpl
  printf 'import base\nfunc int! f(int! n)\n  =? "n piu uno"\n  result := n + 1\nend\n' > m.cpl; cp m.cpl prima
  printf 'verdict ok\nafter test f(1) = 2\n' > r1
  el m.cpl; uguale rc 1 $rc; contiene motivo "not run: the program uses the module os" "$out"; uguale file "$(cat prima)" "$(cat m.cpl)"
  rm q*; el --run m.cpl; uguale "run rc" 0 $rc; contiene run '" ok #' "$(cat m.cpl)"
}
caso_ipc(){      # change modulo-ipc: i metodi li chiamerebbero anche gli altri programmi
  printf 'import ipc\nfunc int! f(int! n)\n  =? "n piu uno"\n  result := n + 1\nend\n? ipc.Serve(0)\n' > m.cpl; cp m.cpl prima
  printf 'verdict ok\nafter test f(1) = 2\n' > r1
  el m.cpl; uguale rc 1 $rc; contiene motivo "not run: the program uses the module ipc" "$out"; uguale file "$(cat prima)" "$(cat m.cpl)"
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

# --- classi (change domande-classi)
vettore='class [int dim] fvector
  -? "vettore di float a zero"
end
var any v := fvector[3]()
v[1] := 2.5
? v[0], " ", v[1]'
membri='code
    var array[float]! v := []
    proc Init()
      for int i := 1 to dim
        v.Append(0.0)
      end
    end
    func float! Slice(int! i)
      result := v[i]
    end
    proc Storeslice(int! i, float! x)
      v[i] := x
    end
end code'
legge='after law fvector.scrive(int! i, float! x)
var fvector[3] a := fvector[3]()
a[i] := x
post a[i] = x
end law'
caso_classe_svolta(){
  printf '%s\n' "$vettore" > m.cpl; printf '%s\n%s\nafter test fvector for each [0, 2, 1.5]\n' "$membri" "$legge" > r1
  el m.cpl; uguale rc 0 $rc
  uguale sorgente 'class [int dim] fvector
  =? "vettore di float a zero"
  var array[float]! v := []
  proc Init()
    for int i := 1 to dim
      v.Append(0.0)
    end
  end
  func float! Slice(int! i)
    result := v[i]
  end
  proc Storeslice(int! i, float! x)
    v[i] := x
  end
end
law fvector.scrive(int! i, float! x)
  var fvector[3] a := fvector[3]()
  a[i] := x
  post a[i] = x
end
test fvector for each [0, 2, 1.5]
var any v := fvector[3]()
v[1] := 2.5
? v[0], " ", v[1]' "$(cat m.cpl)"
  contiene "la richiesta parla di una classe" "You write the body of a class" "$(cat q1)"
  # l'esame: la legge che c'e' gia' basta; quella nuova va dopo le altre
  rm q1; printf 'verdict ok\nhead invariant v.Len = dim\nat 9 post result = v[i]\nafter law fvector.zero(int! i)\n  post fvector[4]()[i] = 0.0\nend law\n' > r1
  el m.cpl; uguale "esame rc" 0 $rc; contiene esame '=? "vettore di float a zero" ok #' "$(cat m.cpl)"
  contiene invariante '" ok #H
  invariant v.Len = dim
  var array' "$(senza_impronte m.cpl)"
  contiene "post nel metodo" 'Slice(int! i)
    post result = v[i]
    result := v[i]' "$(cat m.cpl)"
  contiene "legge dopo il test" 'test fvector for each [0, 2, 1.5]
law fvector.zero(int! i)
  post fvector[4]()[i] = 0.0
end
var any v' "$(cat m.cpl)"
  contiene conti "checks: 1 post (0 proved), 1 invariant, 1 test (run)" "$out"
  manca "la descrizione non vede la frase" "vettore di float" "$(cat d1)"; contiene "la descrizione vede i metodi" "Storeslice" "$(cat d1)"
  out="$("$E" --list m.cpl)"; contiene valido '" ok' "$out"
}
no_classe(){  # nome, risposta, motivo (il sorgente e' in prima)
  cp prima m.cpl; printf '%b\n' "$2" > r; out="$("$E" --line 2 --answer r m.cpl 2>&1)"
  uguale "$1 rc" 1 $?; uguale "$1 file" "$(cat prima)" "$(cat m.cpl)"; contiene "$1 motivo" "$3" "$out"
}
caso_classe_rifiuti1(){
  printf '%s\n' "$vettore" > prima
  no_classe classe 'code\nvar int x\nend\nclass altra\nend code' "an 'end' without its block"
  no_classe import 'code\nimport math\nend code' "can only contain its members, not: import"
  no_classe legge 'code\nvar int x\nlaw fvector.a() true\nend code' "can only contain its members, not: law"
  no_classe assume 'code\nproc p()\nassume false\nend\nend code' "'assume' is not allowed"
  no_classe native 'code\nproc p() native\nend code' "'native' is not allowed"
  no_classe domanda 'code\nproc p()\n=? "p"\nend\nend code' "cannot contain =?"
  no_classe vuota 'code\n-- niente\nend code' "the code is empty"
  no_classe pre 'code\nvar int x\nend code\nhead pre true' "needs one invariant statement"
}
caso_classe_rifiuti2(){
  printf 'class conto\n  =? "un conto"\n  var int! s := 0\n  proc versa(int! n)\n    s := s + n\n  end\nend\n' > prima
  no_classe "senza test" 'verdict ok\nhead invariant s >= s\nat 4 post s = old.s + n' "needs laws run by a 'test ... for each"
  no_classe "test senza leggi" 'verdict ok\nafter test conto for each [1]' "test conto: no laws"
  no_classe "test di costruzione" 'verdict ok\nafter test conto()' "needs laws run by a 'test ... for each"
  no_classe "legge saltata" 'verdict ok\nafter law conto.a(str! t)\npost t = t\nend law\nafter test conto for each [1]' "some laws never run"
  no_classe "legge falsa" 'verdict ok\nafter law conto.a(int! n)\nvar conto c := conto()\nc.versa(n)\npost c.s = 0\nend law\nafter test conto for each [1]' "laws or tests fail"
  no_classe "assume nella legge" 'verdict ok\nafter law conto.a(int! n)\nassume false\npost true\nend law' "'assume' is not allowed"
  no_classe "legge aperta" 'verdict ok\nafter law conto.a(int! n)\npost true' "needs its body and 'end law'"
  no_classe "altro soggetto" 'verdict ok\nafter law altro.a(int! n)\npost true\nend law' "must be about conto"
  no_classe "post fuori da un metodo" 'verdict ok\nat 3 post true' "not the first line of a method of conto"
  no_classe codice 'verdict ok\ncode\nvar int x\nend code' "'code' is not allowed for =?"
  sed -i 's/s := s + n/s := n/' prima       # senza overflow: un refuted qualunque basta per ko
  no_classe "ko che non fallisce" 'verdict ko\nafter law conto.a(int! n)\npost true\nend law\nafter test conto for each [1]' "nothing fails"
}
caso_classe_ko(){  # un metodo sbagliato, con la sua domanda e un corpo separato
  printf 'class conto\n  =? "un conto"\n  var int! s := 0\n  proc versa(int! n)\n    =? "aggiunge n"\n    s := s - n\n  end\n  func int! saldo() ...\nend\n... func conto.saldo\n  result := s\nend\n' > m.cpl; cp m.cpl prima
  printf 'verdict ko\nafter law conto.somma(int! n)\n  var conto c := conto()\n  c.versa(n)\n  post c.saldo() = n\nend law\nafter test conto for each [1, 2]\n' > r
  out="$("$E" --line 2 --answer r m.cpl 2>&1)"; uguale rc 0 $?; contiene esito '=? "un conto" ko #' "$(cat m.cpl)"; contiene fallito 'law conto.somma failed for conto: n = 1' "$out"
  contiene "la domanda del metodo resta" '=? "aggiunge n"
' "$(cat m.cpl)"
  out="$("$E" --line 2 --code m.cpl)"; manca "code senza domande" "=?" "$out"; contiene "code con il corpo separato" "... func conto.saldo" "$out"
  cp prima m.cpl; printf 'verdict ko\nat 4 post s = old.s + n\n' > r
  out="$("$E" --line 2 --answer r m.cpl 2>&1)"; uguale "post rc" 0 $?; contiene "post dopo la domanda" '=? "aggiunge n"
    post s = old.s + n' "$(cat m.cpl)"; contiene confutato "post refuted" "$out"
}
caso_legge_con_corpo(){  # vale anche per una func, e la seconda non entra nella prima
  printf 'func int! f(int! n) pure\n  =? "n piu uno"\n  result := n + 1\nend\nlaw f.a(int! n)\n  post f(n) > n\nend\n? 1\n' > m.cpl
  printf 'verdict ok\nafter law f.b(int! n)\npost f(n) = n + 1\nend law\nafter test f for each [1]\n' > r
  out="$("$E" --line 2 --answer r m.cpl 2>&1)"; uguale rc 0 $?
  contiene sorgente 'law f.a(int! n)
  post f(n) > n
end
law f.b(int! n)
  post f(n) = n + 1
end
test f for each [1]
? 1' "$(cat m.cpl)"
  printf 'func int! f(int! n)\n  =? "n"\n  result := n\nend\n' > m.cpl; printf 'verdict ok\nafter test f for each [1]\n' > r
  out="$("$E" --line 2 --answer r m.cpl 2>&1)"; uguale "senza leggi rc" 1 $?; contiene "senza leggi" "test f: no laws" "$out"
}

caso_tipi(){       # change deduzione-tipi: var ? x := e prende il tipo di e, senza assistente
  # punto e' not liskov: una derivata potrebbe cambiare il risultato di area, quindi il tipo di a non e' dimostrato
  printf 'class punto not liskov\n  var ? x := 1\n  const ? K := "k"\n  func int! area()\n    var ? a := x\n    result := iif(a = nil, 0, a)\n  end\nend\nproc p(punto v, int|str u, any boh)\n  var ? a := v.area()\n  var ? b := u\n  var ? c := boh\nend\nvar ? i := 1, j := 2  -- ? resta nel commento\nvar ?! f := 2.5\nvar any q := 3\nvar ? l := [1, 2]; var ? m := {"a": [punto()]}\nvar ? n\nvar ? r := 1, s := "a"\nvar ? d := [k * 2 for each ? k in l]\nfor ? z := 1 to 2\n  ? z\nend\nfor each int e, ? k in l\n  ? e, k\nend\nfor each ? e, ? k in m\n  ? k\nend\nvar ? t := [\n  1.5\n]\n' > m.cpl; cp m.cpl prima
  out="$("$E" --list m.cpl)"; uguale "list non scrive" "$(cat prima)" "$(cat m.cpl)"; contiene list 'm.cpl:2: ? x: int' "$out"
  out="$("$E" --types m.cpl 2>&1)"; uguale rc 1 $?
  uguale sorgente 'class punto not liskov
  var int x := 1
  const str K := "k"
  func int! area()
    var int a := x
    result := iif(a = nil, 0, a)
  end
end
proc p(punto v, int|str u, any boh)
  var int a := v.area()
  var int|str b := u
  var ? c := boh
end
var int i := 1, j := 2  -- ? resta nel commento
var float! f := 2.5
var any q := 3
var array[int] l := [1, 2]; var dict[array[punto]] m := {"a": [punto()]}
var ? n
var ? r := 1, s := "a"
var array[int] d := [k * 2 for each int k in l]
for int z := 1 to 2
  ? z
end
for each int e, int k in l
  ? e, k
end
for each array[punto] e, str k in m
  ? k
end
var array[float] t := [
  1.5
]' "$(cat m.cpl)"
  contiene "senza valore" 'm.cpl:18: ? n left: no initial value' "$out"
  contiene "tipi diversi" 'm.cpl:19: ? r, s left: the values have different types' "$out"
  contiene ignoto 'm.cpl:12: ? c left: the type of the value is not known' "$out"
  contiene "non dimostrato" 'm:10: type of a not proved' "$out"
  "$RADICE/cpl2-comp" m.cpl; "$RADICE/cpl2" -c m > esce 2>&1; uguale "gira con -c" 0 $?
}
caso_tipi_rifiutati(){   # una scrittura successiva non va d'accordo: resta ?, gli altri cambiano
  printf 'var ? a := 1\na := "x"\nvar ? b := 2.5\nvar ? c := []\nvar ? n := nil\n? a, b, c, n\n' > m.cpl
  out="$("$E" m.cpl 2>&1)"; uguale rc 1 $?
  uguale sorgente 'var ? a := 1
a := "x"
var float b := 2.5
var ? c := []
var ? n := nil
? a, b, c, n' "$(cat m.cpl)"
  contiene perche '? a left: with int: m:2: type of a refuted' "$out"
  # dopo un ciclo verify non confuta (il cammino e' approssimato), ma il valore non puo' mai andare bene
  printf 'var ? k := 0\nfor each ? s in ["a"]\n  ? s\nend\nk := "uno"\nvar ? z := 1\nz := 2.5\nvar ? w := 2.5\nw := 1\n' > m.cpl
  out="$("$E" m.cpl 2>&1)"; uguale "dopo un ciclo rc" 1 $?
  contiene "dopo un ciclo" '? k left: with int: m:5: type of k: mismatch' "$out"; contiene "float in int" 'var ? z := 1' "$(cat m.cpl)"
  contiene "int in float va bene" 'var float w := 2.5' "$(cat m.cpl)"
}
caso_tipi_opzioni(){
  printf 'var ? a := 1\r\nvar ? b := "b"\r\n? a, b' > m.cpl; cp m.cpl prima
  out="$("$E" --dry-run m.cpl 2>/dev/null)"; uguale "dry-run rc" 0 $?; contiene "dry-run" 'var str b' "$out"; cmp -s prima m.cpl; uguale "dry-run non scrive" 0 $?
  out="$("$E" --line 2 m.cpl 2>&1)"; uguale "line rc" 0 $?; printf 'var ? a := 1\r\nvar str b := "b"\r\n? a, b' > atteso; cmp -s atteso m.cpl; uguale "una riga sola, CRLF e fine senza a capo" 0 $?
  out="$("$E" --types --code m.cpl 2>&1)"; uguale "types e code" 2 $?
  printf 'var any a := 1\n? a\n' > m.cpl; out="$("$E" m.cpl 2>&1)"; uguale "any resta" "elaborate: nothing to do" "$out"
  printf 'var default ? x\n? x\n' > m.cpl; out="$("$E" --types m.cpl 2>&1)"; contiene "default senza tipo" '? x left: no initial value' "$out"; contiene "default non cambia" 'var default ? x' "$(cat m.cpl)"   # change var-default
}
caso_tipi_e_segni(){     # i tipi prima dei segni; un esito gia' scritto scade
  printf 'func int! f(int! n) pure\n  =? "n piu uno"\n  var ? x := n + 1\n  result := x\nend\n? f(1)\n' > m.cpl
  printf 'verdict ok\nafter law f.a(int! n) f(n) = n + 1\nafter test f for each [1, 2]\n' > r1
  out="$("$E" m.cpl 2>&1)"; uguale "senza assistente" 2 $?; contiene suggerimento "--types only deduces the types" "$out"; contiene "non scritto" 'var ? x' "$(cat m.cpl)"
  sed 's/var ? x/var any x/' m.cpl > n.cpl; el n.cpl; uguale "ok con any" 0 $rc
  sed 's/var any x/var ? x/' n.cpl > m.cpl
  out="$("$E" --types m.cpl)"; uguale "types rc" 0 $?; contiene scaduto '=? "n piu uno" is now outdated' "$out"
  rm -f q[0-9]* d[0-9]*; printf 'func int! f(int! n) pure\n  =? "n piu uno"\n  var ? x := n + 1\n  result := x\nend\n? f(1)\n' > m.cpl
  el m.cpl; uguale "insieme rc" 0 $rc; contiene "insieme tipo" 'var int x := n + 1' "$(cat m.cpl)"; contiene "insieme esito" '=? "n piu uno" ok #' "$(cat m.cpl)"
  contiene "la richiesta ha gia' il tipo" 'var int x' "$(cat q1)"
  el m.cpl; uguale "poi niente" "elaborate: nothing to do" "$out"
}

caso_liste(){       # change reads-modifies: reads ? e modifies ? si riempiono senza assistente
  printf 'import q\nvar int! variabile_uno := 0, variabile_due := 0, variabile_tre := 0, variabile_quattro := 0\nvar any f := nil\nproc tutte(int! n) modifies ? reads ? local  -- firma\n  variabile_uno := n\n  variabile_due := n\n  variabile_tre := n\n  variabile_quattro := variabile_uno\nend\nfunc int! legge() reads ? modifies ?\n  var ? s := variabile_uno\n  result := s\nend\nproc fuori() modifies ? reads variabile_uno\n  q.cambia()\nend\nproc boh() modifies ?\n  f()\nend\n' > m.cpl
  printf 'var int! x := 0\nproc cambia()\n  x := 1\nend\n' > q.cpl; cp m.cpl prima
  out="$("$E" --list m.cpl)"; uguale "list non scrive" "$(cat prima)" "$(cat m.cpl)"; contiene list 'm.cpl:10: reads of legge: variabile_uno' "$out"
  out="$("$E" --effects m.cpl 2>&1)"; uguale rc 1 $?
  uguale firma 'proc tutte(int! n) modifies variabile_due, variabile_quattro, variabile_tre, variabile_uno reads variabile_uno local  -- firma' "$(sed -n 4p m.cpl)"
  contiene legge 'func int! legge() reads variabile_uno modifies nil' "$(cat m.cpl)"
  contiene "--effects non tocca i tipi" 'var ? s' "$(cat m.cpl)"
  contiene modulo 'proc fuori() modifies q reads variabile_uno' "$(cat m.cpl)"
  contiene resta 'proc boh() modifies ?' "$(cat m.cpl)"; contiene motivo 'modifies ? of boh left: line 18: a call that verify does not follow' "$out"
}
caso_liste_attributi(){   # change attributi-negli-effetti
  printf 'var int yyy\nvar int xxx\nclass S\n  var int zzz\n  func int! add1(int! i) reads ? modifies ?\n    result:=i+1\n    xxx:=yyy\n    zzz:=xxx\n  end\nend\n' > m.cpl
  out="$("$E" m.cpl 2>&1)"; uguale rc 0 $?
  uguale firma '  func int! add1(int! i) reads xxx, yyy modifies this.zzz, xxx' "$(sed -n 5p m.cpl)"
  "$(dirname "$E")/cpl2-comp" m.cpl; contiene verify 'modifies of S.add1 proved' "$("$(dirname "$E")/cpl2-verify" --all m.pcd)"
}
caso_liste_righe(){  # una lista lunga va a capo con \; le righe del rapporto sono quelle del risultato
  { printf 'var int! '; for i in 1 2 3 4 5 6; do printf 'una_variabile_lunga_%s := 0%s' $i "$([ $i -lt 6 ] && echo ', ')"; done; printf '\nvar any f := nil\nproc p() modifies ?\n'; for i in 1 2 3 4 5 6; do printf '  una_variabile_lunga_%s := 1\n' $i; done; printf 'end\nproc boh() modifies ?\n  p()\n  f()\nend\n'; } > m.cpl
  out="$("$E" m.cpl 2>&1)"; uguale rc 1 $?
  uguale firma 'proc p() modifies una_variabile_lunga_1, una_variabile_lunga_2, una_variabile_lunga_3, \
    una_variabile_lunga_4, una_variabile_lunga_5, una_variabile_lunga_6' "$(sed -n 3,4p m.cpl)"
  contiene "righe spostate" 'm.cpl:12: modifies ? of boh left: line 14: ' "$out"
}
caso_liste_opzioni(){
  printf 'var int! a := 0\r\nproc p() modifies ?\r\n  a := 1\r\nend\r\nproc r() modifies ?\r\nend' > m.cpl; cp m.cpl prima
  out="$("$E" --dry-run m.cpl 2>/dev/null)"; uguale "dry-run rc" 0 $?; contiene dry-run 'proc p() modifies a' "$out"; cmp -s prima m.cpl; uguale "dry-run non scrive" 0 $?
  out="$("$E" --line 5 m.cpl 2>&1)"; uguale "line rc" 0 $?; printf 'var int! a := 0\r\nproc p() modifies ?\r\n  a := 1\r\nend\r\nproc r() modifies nil\r\nend' > atteso; cmp -s atteso m.cpl; uguale "una firma sola, CRLF" 0 $?
  out="$("$E" --types m.cpl 2>&1)"; contiene "--types non riempie le liste" 'nothing to do' "$out"
  out="$("$E" --effects --code m.cpl 2>&1)"; uguale "effects e code" 2 $?; contiene messaggio '--effects and --code cannot be combined' "$out"
}
caso_liste_e_segni(){   # riempire una lista non fa scadere una domanda
  printf 'var int! a := 0\nproc p(int! n) modifies ?\n  =? "mette n in a"\n  post a = n\n  a := n\nend\nclass C\n  =? "una classe"\n  proc m() modifies ?\n    a := 2\n  end\nend\n' > m.cpl
  "$(dirname "$E")/cpl2-comp" m.cpl; "$(dirname "$E")/cpl2-asm" m.pcd | grep '^ *QUESTION' > q1
  "$E" --effects m.cpl > /dev/null 2>&1; uguale rc 0 $?; "$(dirname "$E")/cpl2-comp" m.cpl; "$(dirname "$E")/cpl2-asm" m.pcd | grep '^ *QUESTION' > q2
  uguale "impronte" "$(cat q1)" "$(cat q2)"; contiene metodo 'proc m() modifies a' "$(cat m.cpl)"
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
