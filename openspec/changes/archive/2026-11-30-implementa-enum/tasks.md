# Tasks

## 1. Base di confronto

- [x] 1.1 `make && ./runtest` verde; copiare `compiler`/`interpreter` attuali e salvare i `.pcd` di tutte le fixture di `test/` per il confronto byte per byte del punto 4.2

## 2. Interprete

- [x] 2.1 `pcodes.h`/`pcodes.c`: `P_ENUM 125`, `MAX_PCODE 125`, testo `ENUM`; `make`; verificare con un listing scritto a mano (`ENUM alfa a1 a2 a3`) il giro binario -> testo -> binario identico
- [x] 2.2 `interpreter.cpp`: `enumType`, `enumVal` (D2) e `pcodeEnum` (D1) con `case` in `makePCode`; verificare con `.pcd` scritti a mano: `? alfa`, `? alfa.a1`, `alfa.a1=alfa.a1`, `alfa.a1<>alfa.a2`, valore ripetuto, `alfa.a4`, `alfa.a1 := 3`, `alfa.a1<alfa.a2` (errori con i messaggi di D1/D2)
- [x] 2.3 Rami enum in `tipoCompatibile`, `tipoIs` e `nuovoIter` (`enumIter`, D3); verificare con `.pcd` a mano `--typecheck` (accettato/rifiutato, `not`, unione), `is`, `for each` con e senza chiave; `./runtest` verde

- [x] 2.4 `procParm` con superlevel il contesto della dichiarazione e ripristino di `i.context` su eccezione in `procObj::procObj` (D5); verificare `proc p(Px o)` con una classe, `proc p(alfa v)` con un'enum e `proc p(Nessuno o)` (errore su una riga, exit 1, nessun segfault); `./runtest` verde

## 3. Compilatore

- [x] 3.1 `cpl2.gram`: `enum_list` che accumula i nomi, azione di `enum` (emette `ENUM`, `scopeDichiara`), `case_const ::= dottedid DOT ID.`; `lemon` a exit 0 senza conflitti, `make`; con `./asm` verificare l'`ENUM` al livello del modulo e nel corpo di classe, `LOAD_LOCAL`/`LOAD_MODULE` sul nome dell'enum, `case alfa.a1` (`LOAD alfa`/`LOADX a1`/`CASE`), e che `case x` sia un errore di sintassi
- [x] 3.2 Eseguire `enum.cpl` della radice: con `--typecheck` stampa `a=alfa.a1` e poi fallisce sull'ultima riga con `a: il valore beta.b3 non e' compatibile con il tipo alfa`

## 4. Test e documentazione

- [x] 4.1 `enum.cpl` della radice diventa `test/enum.cpl` + `.out`, esteso nello stile valore `=atteso` con tutti gli scenari della spec che girano senza errori (stampe di tipo e valore, identita', enum diverse, `--typecheck` accettato, parametro, `is`, `switch` con piu' valori ed `else`, `for each`, comprehension con filtro, enum in classe da classe/istanza/metodo/derivata, nome dell'enum letto da una func del modulo); l'ultima riga (errore di tipo) passa al punto 4.3; rimuovere `enum.cpl`/`enum.pcd` dalla radice; `./runtest` verde
- [x] 4.2 Ricompilare le fixture e confrontarle (`cmp`) con i `.pcd` del punto 1.1: identiche
- [x] 4.3 Casi d'errore verificati a mano uno alla volta e aggiunti a `test/type_check_err.cpl` (compile-only) con l'atteso nel commento: `a := beta.b3`, parametro `p(1)`, `not` con `nil`, valore ripetuto, `alfa.a4`, `alfa.a1 := 3`, `alfa.a1<alfa.a2`, `for each v,k in alfa`
- [x] 4.4 `AGENTS.md`: paragrafo sulle enum (pcode `ENUM` 125, `enumType`/`enumVal`, `--typecheck`, `is`, `case` qualificato, `for each`, enum di classe), `enum` tolto dall'elenco dei costrutti non eseguiti, conteggi dei pcode (125 definiti, 90 implementati); aggiornare le spec principali solo tramite l'archiviazione

## 5. Verifica complessiva

- [x] 5.1 Build pulita dei quattro binari, `./runtest` verde, `fib(32)` contro il riferimento (entro il rumore), `--gc` sulla nuova fixture senza oggetti bloccati in piu'

## Workflow follow-up

- Archiviare il change (sync di `enum-types`, `switch-statement`, `foreach-statement`, `type-checking`) e committare aggiungendo i file esplicitamente.
