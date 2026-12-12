## 1. Riferimenti prima di cominciare

- [x] 1.1 Salvare nello scratchpad il p-code di tutti i `test/*.cpl` (`./compiler < x.cpl`) e lo stderr attuale del compilatore sui sorgenti sbagliati di prova (le righe `var int y = 3`, `x := (1 + 2`, `? 1)`, `if` senza `end`, func senza `end`, `var int class := 1`, `var x := 1`, `? f(1,)`, `? (1]`, `? "abc`, `? #20261301#`, `? #24:00#`, `? #1961-02-30 10:00#`, `this` in un corpo di classe, `var int this := 1`, `var int thismodule := 1`); verifica: i file ci sono

## 2. Posizione e forma delle diagnostiche

- [x] 2.1 Scanner: indice d'inizio di ogni token; `parse()` copia in `parserState` riga e indice del token prima di ogni `Parse()` (`EOL`: fine della riga senza `\r\n`), il testo della riga corrente, gli ultimi due token, la posizione dell'ultimo `DATE_CONST` e dell'ultimo `THIS` (D2); verifica: `make` senza warning nuovi, p-code dei fixture identico a 1.1
- [x] 2.2 `diagPos(riga, colonna, ...)` e `mostraRiga` (D1): prefisso `sorgente:riga:colonna: ` o `riga:colonna: `, colonna in caratteri UTF-8, riga con `N | ` e segno `^` che ricopia le tabulazioni; verifica: a mano su una riga con un tab e una con una lettera accentata prima dell'errore
- [x] 2.3 Messaggi del compilatore in inglese con posizione: `unterminated string`, `malformed date literal`, `malformed number`, `invalid date: ...`, `invalid time: ...`, `invalid date and time: ...`, `this outside a method in a class body`; senza posizione: `cannot open source: ...`, `cannot open p-code: ...`; verifica: i casi di 1.1 danno i nuovi testi con riga e colonna giuste, i codici d'uscita sono quelli di prima

## 3. Il messaggio di errore di sintassi

- [x] 3.1 `%syntax_error` chiama `erroreSintassi(sState, yymajor, TOKEN)`; rigenerare `cpl2.c` con lemon (nessun conflitto, `cpl2.h` invariato); `erroreSintassi` scrive `syntax error: unexpected <token>` (D4: simboli, `end of line`, `end of file`, `reserved word`, `name`, `number`, `string`, `date literal`) e la riga con il segno; verifica: gli scenari "posizione", "riga e segno", "token trovato" di `specs/syntax-diagnostics` a mano
- [x] 3.2 Tabella `codice -> testo` di tutti i token; verifica: un controllo (scratchpad) che percorre i codici `TOK_*` di `cpl2.h` e trova un testo per ciascuno
- [x] 3.3 Copia degli stati della pila prima di ogni `Parse()` e simulazione sulle tabelle di lemon (D3), sotto il controllo delle macro; lista degli attesi con categorie, ordine fisso, al piu' sei voci (D4); verifica: `var int y = 3` elenca `':='`, `var int x := 1 +` da' `unexpected end of line, expected an expression`, `? f(1,)` elenca `an expression`; il p-code dei fixture identico a 1.1
- [x] 3.4 Ripiego: con le macro di D3 tolte a mano (un `#undef` provvisorio) il messaggio si ferma al token trovato e compila; verifica: provato e tolto

## 4. Parentesi, blocchi, suggerimenti

- [x] 4.1 Pila delle parentesi al posto di `nPar` (D5) e note `still open` / `closed by`; una chiusura senza apertura non cambia la pila; verifica: scenari delle parentesi di `specs/syntax-diagnostics` (`? 1)` + `? 2` + `var int y = 3` da' due errori e codice d'uscita 2)
- [x] 4.2 Pila dei blocchi (D6) e nota `has no matching 'end'`/`'until'` sull'errore a fine file; verifica: scenari dei blocchi; nessuna nota compilando tutti i `test/*.cpl` corretti (`./compiler test/*.cpl` esce 0 e stderr vuoto)
- [x] 4.3 Suggerimenti (D7): `use ':='`, parola riservata, `var` senza tipo; verifica: scenari dei suggerimenti
- [x] 4.4 Conteggio (D9): ogni errore riportato conta uno, note e suggerimenti no; verifica: lo scenario del codice d'uscita, e `./runtest` verde

## 5. Messaggi sulle opzioni

- [x] 5.1 `cliMessaggioErrore` in `cli.c` (D8), usato da `parser.c`, `interpreter.cpp`, `asm.c`, `runtest.c`; un controllo in `cli_test.c` per i tre testi; verifica: `compiler -x a.cpl`, `./interpreter -z fib.pcd`, `./interpreter -c=on fib.pcd`, `./asm -b fib.pcd`, `./runtest -z` danno i testi inglesi e i codici d'uscita di prima; `cc -g -O2 cli_test.c -o cli_test && ./cli_test` e la stessa con `-x c++` verdi

## 6. Documenti e verifica d'insieme

- [x] 6.1 Commenti dei fixture che citano i messaggi del compilatore (`test/date_methods_err.cpl`, `test/datetime_err.cpl`); verifica: `grep` dei vecchi testi italiani del compilatore in `test/` vuoto
- [x] 6.2 `AGENTS.md`: forma delle diagnostiche, token attesi e ripiego, pile di parentesi e blocchi, tabella dei testi dei token da aggiornare quando si aggiunge un token, testi delle opzioni in `cli.c`, lingua; verifica: nessuna frase cita piu' `syntax error at line N!` o i vecchi testi
- [x] 6.3 `make && ./runtest`, `c++ -std=c++17 -g -O2 jit_test.cpp -o jit_test && ./jit_test ./compiler`, `./interpreter -t`, p-code di tutti i fixture identico a 1.1; verifica: tutti a buon fine
- [x] 6.4 `openspec validate diagnostica-sintassi --strict`; verifica: valido

## Workflow follow-up

- Commit a cura dell'utente.
- Archiviare la change dopo la revisione.
- Change successiva: il recupero dopo un errore (simbolo `error`, una segnalazione per riga
  sbagliata, la finestra di tre token di lemon).
