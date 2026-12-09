# Tasks

## 1. Preparazione

- [x] 1.1 Salvare il p-code di riferimento di `test/*.cpl` e `test/verifica/*.cpl` in una directory temporanea. Verifica: un `.pcd` per ogni sorgente che compila

## 2. Compilatore

- [x] 2.1 `cpl2.gram` + `parser.c`: `base_list`/`base_nome`, `catenaTesto` in `dottedid`, `scope::basi` (copie liberate in `scopeChiudi`) (D1); `cpl2.c`/`cpl2.h` rigenerati. Verifica: lemon esce con 0 senza conflitti; `cmp` dei fixture esistenti: nessuna differenza
- [x] 2.2 `parser.c`: la catena di `ref` (`ref ::= ID`, `ref DOT ID`, invalidata dalle altre regole di `ref`) e la riscrittura in `LOAD_INHERITED "<C> <metodo> <k>"` + `LOADX`, con i nomi usati della classe riportati indietro (D2). Verifica: `./asm` su `q.cpl` con `d2.p(i)` mostra `LOAD_INHERITED ddd p 1` e `LOADX p`, e nessun `CLASSUSE d2`; un nome locale `A`, un antenato non diretto, una func del modulo e un inizializzatore danno il p-code di prima; `cmp` dei fixture esistenti: nessuna differenza

## 3. Interprete

- [x] 3.1 `interpreter.cpp`: terzo campo di `LOAD_INHERITED`, `metodoDelleBasi` con una base sola e i suoi errori (D3), il messaggio di ambiguità con il suggerimento (D4). Verifica: `q.cpl` modificato stampa le quattro righe dello scenario "due basi"; i messaggi a mano

## 4. Test

- [x] 4.1 `test/inherited.cpl` + `.out`: gli scenari nuovi (due basi, func della base, `m.A.f()` con `test/inherited_mod.cpl`, il metodo come valore, la base nascosta da un locale, l'antenato non diretto in `try`), gli errori nuovi in `try`/`catch` in fondo, il messaggio di ambiguità aggiornato. Verifica: `make && ./runtest` passa
- [x] 4.2 `test/inherited_err.cpl`: aggiornare il commento se cambia un messaggio. Verifica: prova a mano e `./runtest` passa

## 5. Documentazione

- [x] 5.1 `AGENTS.md`: il paragrafo su `inherited` con la forma qualificata; `classi.cpl`: l'eccezione alla regola "niente accesso statico alla classe". Verifica: rilettura contro le specs; `./compiler classi.cpl` esce con 0

## 6. Integrazione

- [x] 6.1 `make && ./runtest`, `./repl_test.sh`, `./verify_test.sh`. Verifica: tutti escono con 0
- [x] 6.2 `cmp` finale del p-code dei fixture esistenti con il riferimento di 1.1. Verifica: nessuna differenza
- [x] 6.3 Ogni scenario delle specs ha una riga di fixture o una prova a mano annotata. Verifica: elenco scenario -> riga, controllato

## Workflow follow-up

- Il commit lo fa l'utente.
- Archiviare la change (`openspec archive chiamata-base-qualificata`) dopo la revisione.
