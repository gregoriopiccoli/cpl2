## 1. Misure di partenza

- [x] 1.1 Prima di toccare il codice misurare e annotare (in fondo a questo file) tempo e callgrind `Ir` di `fib(30)`, `cnt10000000.pcd` e di un ciclo di 1 000 000 di `Append` su un `array[int]`, con e senza `-c`; verifica: i sei numeri sono scritti qui

## 2. Interfaccia `tipo` e relazione, comportamento invariato

- [x] 2.1 `interpreter.cpp`: interfaccia `tipo` (D1: `genere`, `ammetteNil`, `contieneValore`, `accettaSottotipo`) e `obj::comeTipo()`; i tipi di oggi (`intType` ... `clocktimeType`, `arrayType`, `dictType`, `tupleType`, `orType`, `notType`, `withType`, `procType`/`funcType`, `enumType`) la implementano con le regole di oggi; verifica: `make` compila senza warning nuovi
- [x] 2.2 `tipoDi()` su `obj` al posto di `getBaseType()` (D2), anche per `strObj` ed `enumVal`; l'aritmetica (`check_int`, `check_num`, `is_int`, `to_float`) usa `tipoDi()`; verifica: `make && ./runtest` verde
- [x] 2.3 `staIn`/`sottotipo` con `verifica` (D3); `tipoCompatibile`, `tipoIs`, `adattaTipo` ("richiede float" = un float qualsiasi sta nel tipo e l'int no, chiesto a `staIn`) e `tipoAdattabile` diventano involucri; nessun `dynamic_cast` resta nei percorsi del check; verifica: `grep dynamic_cast` nelle funzioni del check vuoto, `make && ./runtest` verde, output di `test/type_check_err.cpl` e `test/with_types_err.cpl` con `-c` identico a prima (a mano)
- [x] 2.4 Rimisurare i casi di 1.1; verifica: senza `-c` nessun peggioramento oltre il rumore (callgrind `Ir`), i numeri annotati

## 3. Classi come tipi

- [x] 3.1 `classObj` implementa `tipo` con `derivaDa` (D4: basi, `implementClasses`, transitivo); `instanceObj::tipoDi()` restituisce la classe; verifica: gli scenari delle classi di `specs/subtyping` e di `type-checking` girano a mano con `-c`
- [x] 3.2 Fixture `test/class_types.cpl` + `.out` (derivate, conformita' `<a>`, conformita' ereditata, stessa forma senza dichiarazione, `is` con classi, nil in una variabile di classe) e `test/class_types_err.cpl` (sola compilazione: `var Px x := 5`, base in variabile derivata; rifiuti verificati a mano con `-c`, messaggio con `<class modulo.Nome>`); verifica: `./runtest` verde
- [x] 3.3 `AGENTS.md`: le classi come tipo (check e `is`), togliere "tipo non riconosciuto" per le classi; verifica: il paragrafo descrive gli scenari del fixture

## 4. Firma condivisa e tipi funzione

- [x] 4.1 `firma` e `firmaType` al posto di `procType`/`funcType` (D5), stampa invariata; `PROC_TYPE`/`FUNC_TYPE` lo costruiscono; verifica: `test/type_print.cpl` invariato, `./runtest` verde
- [x] 4.2 `PARMNAME` (pcode 82): marcatore `parametroNominato` consumato da `PROC_TYPE`/`FUNC_TYPE`, nome nella stampa (`(int: int x)`); verifica: `var (int: int x) h := f` non da' piu' `pcode not implemented`
- [x] 4.3 `makeProcOrFunc` costruisce il `firmaType` di ogni proc/func (nomi, tipi, `haDefault` da `getDefaultExp`, risultato); `methObj`/`methFuncObj` lo condividono; `cppFunc` lo costruisce alla registrazione; `tipoDi()` di proc/func, metodi legati, built-in e `metodoLegato` lo restituisce; verifica: `? (f is (int:int))` e `? (At is (int: str!, str!))` stampano `true`
- [x] 4.4 `firmaType::accettaSottotipo` con arita'/default, controvarianza, covarianza, nomi, func al posto di proc; verifica: tutti gli scenari dei tipi funzione di `specs/subtyping` girano a mano con `-c`
- [x] 4.5 Fixture `test/func_types.cpl` + `.out` (casi accettati e `is`) e `test/func_types_err.cpl` (sola compilazione, rifiuti verificati a mano con `-c`); aggiornare in `test/is.cpl`/`.out` il caso proc/func se cambia; verifica: `./runtest` verde
- [x] 4.6 `AGENTS.md`: firma condivisa, regole dei tipi funzione, `PARMNAME`; verifica: il paragrafo cita le regole del fixture

## 5. Contenitori marcati

- [x] 5.1 `arrayObj`/`dictObj` con `marchio` (traced, `nullptr` = aperto) e `tipoDi()`; `contieneValore` di `arrayType`/`dictType`: marcato -> `sottotipo`, aperto -> elementi con `visita`; `accettaSottotipo` covariante; verifica: `make`, `./runtest` verde (nessun contenitore e' ancora marcato)
- [x] 5.2 Marcatura in `adattaTipo` (D6), ricorsiva sugli annidati, prima alternativa contenitore in un'unione, `visita` per i cicli; `tipoAdattabile` vero per i tipi contenitore; rifiuto con `-c` = errore dello slot e contenitore che resta aperto; verifica: scenari "La marcatura per assegnazione" e "Un contenitore marcato in uno slot" a mano
- [x] 5.3 Controllo e promozione nelle scritture: `storeslice` di array e dict, `Append`, `Insert`, `COMPR_APPEND`; salto se aperto o elemento any; messaggio `array[int]: il valore x non e' compatibile con il tipo int`; verifica: scenari delle scritture e della promozione a mano, con e senza `-c`
- [x] 5.4 `Keys()` marcato `array[str]`, `Values()`/`ToArray()` marcati `array[any]`; verifica: scenario "Keys e' marcato array di str"
- [x] 5.5 Aggiornare i fixture toccati dal nuovo comportamento: in `test/is.cpl` il caso del ciclo passa a `var any a`; `.out` e sorgenti di `array_methods`/`float` (o dove compaiono `Append` estranei e `var array[float] a := [1,2]`); verifica: `./runtest` verde e ogni `.out` cambiato motivato da uno scenario delle spec
- [x] 5.6 Fixture `test/typed_containers.cpl` + `.out` (marcatura vuota e profonda, alias, `array[any]`, annidati, covarianza, promozione, senza `-c` in un commento verificato a mano) e `test/typed_containers_err.cpl` (sola compilazione: letterale incompatibile, scrittura per indice, dict, alias covariante, parametro); verifica: `./runtest` verde, rifiuti verificati a mano con `-c`
- [x] 5.7 `AGENTS.md`: contenitori marcati (stati, regola, scritture, promozione, built-in), aggiornare i paragrafi su `is`, sui metodi di array/dict ("Elements are **not** checked" non vale piu') e sulla promozione; verifica: nessuna frase contraddice le spec

## 6. Costruttore tipizzato

- [x] 6.1 `arrayType::call` e `dictType::call` (D7) passando dalle scritture di 5.3; verifica: `type array[int] ia` poi `? ia(1,2)` stampa `[1,2]`
- [x] 6.2 `cpl2.gram`: `fact ::= ARRAY LSQ type RSQ LPAR ... RPAR` e `fact ::= DICT LSQ type RSQ LPAR ... RPAR` (vuoti compresi), commenti in italiano; rigenerare `cpl2.c`/`cpl2.h` con lemon; verifica: lemon senza conflitti, `make`, il p-code dei fixture esistenti invariato (`./asm` su due fixture prima e dopo)
- [x] 6.3 Fixture `test/typed_ctor.cpl` + `.out` (array, vuoto, dict, promozione, argomenti come elementi, alias) e un caso di elemento incompatibile in `test/typed_containers_err.cpl`; verifica: `./runtest` verde
- [x] 6.4 `AGENTS.md`: costruttore tipizzato e nuove regole della grammatica; verifica: gli esempi del paragrafo girano

## 7. Verifica d'insieme

- [x] 7.1 Rimisurare i casi di 1.1 e annotarli; verifica: senza `-c` nessun peggioramento oltre il rumore su `fib(30)` e `cnt10000000`; il ciclo di `Append` peggiora al massimo del test del marchio
- [x] 7.2 `make && ./runtest`, `c++ -std=c++17 -g -O2 jit_test.cpp -o jit_test && ./jit_test ./compiler`, `./interpreter -t`; verifica: tutti a buon fine
- [x] 7.3 `openspec validate modello-dei-tipi --strict`; verifica: valido

## Workflow follow-up

- Commit a cura dell'utente.
- Archiviare la change dopo la revisione.

## Misure

Script: `misura.sh` nello scratchpad della sessione. Tempo = minimo di 3 esecuzioni; `Ir` =
callgrind. `fib` = `fib(30)`; `cnt` = `cnt10000000.pcd` per il tempo, la stessa cosa con
1 000 000 di giri per `Ir` (10M sotto callgrind supera i 2 minuti); `app` = 1 000 000 di
`Append` su un `array[int]`.

| caso | opz | base: ms | base: Ir | 2.4: ms | 2.4: Ir | fine: ms | fine: Ir |
|---|---|---|---|---|---|---|---|
| fib | | 186 | 2 889 257 146 | 193 | 2 886 689 281 | 190 | 2 887 118 939 |
| fib | -c | 425 | 8 112 782 690 | 213 | 3 333 651 866 | 219 | 3 361 006 935 |
| cnt | | 335 | 530 688 336 | 336 | 524 743 031 | 339 | 524 851 301 |
| cnt | -c | 764 | 1 499 691 705 | 374 | 606 744 048 | 378 | 611 852 323 |
| app | | 150 | 2 225 215 408 | 143 | 2 206 281 714 | 156 | 2 230 762 392 |
| app | -c | 196 | 3 194 218 357 | 150 | 2 288 282 856 | 156 | 2 402 763 588 |

2.4: senza `-c` nessun peggioramento (Ir -0,1% / -1,1% / -0,8%; i ms entro il rumore). Con
`-c` il costo scende da circa 2,5x a circa 1,15x: erano i `dynamic_cast`. Un primo tentativo
dava +0,6% su `cnt`: la `verifica` (con un vector) dentro `adattaTipo` appesantiva il percorso
veloce; la parte lenta e' passata in `promuoviSeFloat` (noinline).

7.1 (a change finita): `fib` e `cnt` senza `-c` invariati (Ir -0,1% / -1,1% sulla base). Con
`-c` restano circa 1,16x / 1,17x (erano 2,8x): un poco sopra il 2.4 per la marcatura e il check
degli elementi. Il ciclo di `Append` su un `array[int]` ora marcato: +0,25% sulla base senza
`-c` (+22 Ir per `Append` rispetto allo stesso ciclo su un array aperto: la chiamata di
`elemento()` e il test del marchio). Per arrivarci il check e il messaggio di `scriviElemento`
sono passati fuori linea (`controllaElemento`, -9 Ir) e `int` salta `adattaTipo` (-7 Ir).
