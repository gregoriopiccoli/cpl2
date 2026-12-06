## 1. Misure di partenza

- [x] 1.1 Misurare e annotare in fondo a questo file tempo e callgrind `Ir` di `fib(30)`, `cnt` (1M giri per `Ir`) e del ciclo di 1 000 000 di `Append`, con e senza `-c` (script `misura.sh` della change modello-dei-tipi, da ricreare se lo scratchpad e' stato pulito); verifica: i numeri sono scritti qui

## 2. Un solo punto di creazione

- [x] 2.1 `basetypes.h`/`basetypes.cpp`: costanti dell'intervallo (-1, 20), tabella `lockgc_ptr<intObj>` riempita all'avvio e `inline intObj* nuovoInt(int v)` (tabella con `(unsigned)v+1u <= 21u`, poi riciclo, poi `new`); commento su `intObj`: un intero non si modifica mai; verifica: `make` senza warning nuovi
- [x] 2.2 `plus`, `minus`, `uminus`, `mult`, `div`, `idiv`, `mod` in `basetypes.cpp` restituiscono `nuovoInt(...)` (spariscono le tre copie del riciclo); verifica: `make && ./runtest` verde, `test/int_div.cpl` invariato
- [x] 2.3 `interpreter.cpp`: via il `nuovoInt` statico; `pcodeIntConst`, `defaultBuiltin`, `RETURN_INT` usano `nuovoInt`; restano `new intObj` solo `theIntSonda` e `test_cc_translation`; verifica: `grep -n "new intObj" interpreter.cpp basetypes.cpp` mostra solo quelli
- [x] 2.4 `releaseSysObjs` azzera la tabella; verifica: `./interpreter --gc fib.pcd` non elenca oggetti bloccati in fondo, `./interpreter fib.pcd` stampa solo il risultato, `./runtest` verde

## 3. Verifica d'insieme

- [x] 3.1 Rimisurare i casi di 1.1 e annotarli; verifica: `fib(30)` migliora, `cnt` senza peggioramento oltre il rumore in `Ir`
- [x] 3.2 `./interpreter -t` (exit 0), `./interpreter -b fib.pcd` (tabella nanobench, exit 0), `c++ -std=c++17 -g -O2 jit_test.cpp -o jit_test && ./jit_test ./compiler`; verifica: tutti a buon fine
- [x] 3.3 `AGENTS.md`: gli interi si creano con `nuovoInt` (tabella -1..20, riciclo, `new`), sono immutabili e condivisi, la tabella si rilascia in `releaseSysObjs`; verifica: la frase c'e' e nessuna dice il contrario
- [x] 3.4 `openspec validate interi-piccoli --strict`; verifica: valido

## Workflow follow-up

- Commit a cura dell'utente.
- Archiviare la change dopo la revisione.

## Misure

Tempo = minimo di 3 esecuzioni; `Ir` = callgrind (`cnt` con 1M giri). `app` = 1 000 000 di
`Append` su un `array[int]`.

| caso | opz | prima: ms | prima: Ir | dopo: ms | dopo: Ir |
|---|---|---|---|---|---|
| fib | | 188 | 2 887 118 956 | 172 | 2 568 149 881 |
| fib | -c | 211 | 3 361 006 996 | 196 | 3 042 037 877 |
| cnt | | 330 | 524 851 353 | 337 | 526 916 151 |
| cnt | -c | 372 | 611 852 339 | 375 | 613 917 173 |
| app | | 142 | 2 230 762 437 | 145 | 2 230 604 551 |
| app | -c | 151 | 2 402 763 611 | 154 | 2 402 605 747 |

3.1: `fib(30)` -11,0% `Ir` (-10% ms): `n-1`/`n-2` vengono dalla tabella, niente `GC::add`, sweep
o riciclo. `cnt` +0,4% `Ir` (+2 istruzioni per intero fuori tabella: il confronto con
l'intervallo), tempo nel rumore. `app` invariato. Due correzioni durante la misura: senza
`always_inline` gcc faceva di `nuovoInt` una funzione a parte (`cnt` +1,9%); il test del riciclo
`size()>0` calcolava la dimensione del vettore, ora `vuoto()` confronta i puntatori (`cnt` da +1,0% a
+0,4%).
