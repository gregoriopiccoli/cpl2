# Tasks

## 1. Compilatore: letterale e p-code

- [x] 1.1 In `parser.c` aggiungi il ramo `#` in `tokenize()`: consuma il `#` e le cifre successive,
      mette in `s.token` solo `YYYYMMDD`, assegna `TOK_DATE_CONST`, non tocca `separators`.
      Aggiungi `TOK_DATE_CONST` all'elenco dei token copiati con `malloc` in `parse()` (D1).
      Verifica: `make` completa; con `./compiler` su un file scritto a mano contenente
      `? #20261011` il listing `./asm` mostra `DATE_CONST 20261011` e non `LOAD`.
- [x] 1.2 In `cpl2.gram` aggiungi `fact ::= DATE_CONST(value).` che emette `P_DATE_CONST` e fa
      `dispose(&value)` (D1). Rigenera con `lemon cpl2.gram` e committa `cpl2.c`, `cpl2.h` e
      `cpl2.out` cosi' come li produce il lemon installato. Verifica: `lemon` esce 0 senza
      conflitti, `make` ricompila il compilatore, `./asm` sul p-code del punto 1.1 mostra
      `DATE_CONST 20261011`.
- [x] 1.3 In `parser.c` aggiungi l'helper C di validazione della data (otto cifre, mese 1-12,
      giorno valido, bisestile gregoriano, anno 0000 ammesso) e chiamalo dall'azione della
      grammatica: diagnostica unica `data non valida: #<testo>` con `diag()`, `sState->errors++`,
      `emit_s(P_DATE_CONST,value)` comunque (D2). Verifica: a mano `? #2026101`, `? #202610110`,
      `? #20261301`, `? #20230229` danno exit 1 e la diagnostica con prefisso del file;
      `? #20240229`, `? #00010101` e `? #20261011` danno exit 0.

## 2. Interprete: valore e p-code

- [x] 2.1 Dichiara `dateObj` in `basetypes.h` e definiscilo in `basetypes.cpp`: tre `int`
      (anno/mese/giorno), `print()` con `snprintf("%04d-%02d-%02d")`, `eq/ne/lt/le/ge/gt` per
      anno/mese/giorno con `domain_error("date <op> with a non date")` se l'altro operando non
      e' una data, `getBaseType()` dichiarato (definizione al punto 3.1), nessun `trace` (D3).
      Verifica: `make` completa senza warning nuovi.
- [x] 2.2 Aggiungi `pcodeDateType` e `pcodeDateConst` in `pcodeinterp.h` (quest'ultimo `spcode`
      con `lockgc_ptr<obj>` azzerato nel distruttore); in `interpreter.cpp` definisci i due
      `exec()`, il costruttore che analizza e valida l'operando di otto cifre, e i `case` in
      `makePCode()`. Non toccare `pcodes.h`/`pcodes.c`, `asm.c`, `MAX_PCODE` o `pcodejump[]`.
      Verifica: `make` completa; con un `.pcd` scritto a mano `DATE_CONST 20261301` l'interprete
      fallisce con un errore riportato su una riga di stderr ed exit 1, senza `pcode not
      implemented`.
- [x] 2.3 Verifica a mano con `./asm` e `./interpreter` che `DATE_TYPE` e `DATE_CONST 20261011`
      compaiano nel listing e che `? #20261011`, `? #00010101`, `? #20240229` stampino
      `2026-10-11`, `0001-01-01`, `2024-02-29`; verifica i sei confronti su costanti e variabili
      e gli errori di `#20261011 + #20261012`, `? -#20261011`, `? not #20261011`,
      `? (#20261011 = 20261011)`, `? (20261011 = #20261011)`.

## 3. Integrazione nel sistema dei tipi

- [x] 3.1 Aggiungi `dateType` (`print() -> "date"`) e `theDateType` accanto agli altri singleton
      in `interpreter.cpp`, definisci `dateObj::getBaseType()`, aggiungi il ramo date a
      `tipoCompatibile()` e `tipoIs()` (sia nel ramo `riconosciuto` sia nell'uguaglianza finale),
      azzera `theDateType` in `releaseSysObjs()` (D4). Verifica: `make` completa e `./interpreter
      --gc` su un programma con date non elenca il tipo fra gli oggetti bloccati.
- [x] 3.2 Verifica a mano con `--typecheck`: `var date d := #20261011` e `d := #20261012`
      accettati, `var date d := 20261011` rifiutato con il messaggio che nomina valore e tipo,
      `proc p(date x)` chiamata con `1` rifiutata, `func date f()` con `result := "2026-10-11"`
      rifiutata, `var date not nd := #20261011` poi `nd := nil` rifiutata,
      `var date|int u := 1` poi `u := #20261011` accettata; `? (#20261011 is date)`,
      `? (1 is date)`, `? (#20261011 is int)` danno `true`, `false`, `false`; verifica anche
      `? is(#20261011,date)`.

## 4. Test e documentazione

- [x] 4.1 Crea `test/date.cpl` + `test/date.out` partendo dalle prime righe di `datetime.cpl`
      (lascia il file della radice invariato): copri illetterale e stampa ISO, zeri di
      riempimento, bisestile, i sei confronti, `is`, variabile date, parametro `date`, unione,
      tipo `not` e la costante ri-eseguita tre volte in un ciclo; scrivi l'`.out` a mano dai
      valori attesi delle spec. Verifica: `make && ./runtest` esce 0 e riporta `date` fra i test
      completi passati.
- [x] 4.2 In `AGENTS.md`, sezione "Don't assume a construct runs": togli le costanti e il tipo
      `date` dall'elenco dei costrutti che compilano e poi esplodono, porta il conteggio da 93 a
      95 p-code implementati su 128 (33 a `pcodeNotImpl`) e aggiungi un paragrafo con
      `#YYYYMMDD`, stampa `YYYY-MM-DD`, confronti e `is`/`--typecheck`. Verifica: il testo non
      contraddice le spec e il conteggio corrisponde ai `case P_` di `makePCode()`.

## 5. Verifica complessiva

- [x] 5.1 Ricompila le fixture di `test/` e confronta con `cmp` i `.pcd` prodotti prima del
      change: quelli che non usano date sono byte-identici. Verifica: nessuna differenza e
      `git status` mostra solo i sorgenti modificati piu' la cartella del change (mai
      `git add -A`).

## Workflow follow-up

- Commit in italiano aggiungendo esplicitamente i sorgenti, le fixture, `AGENTS.md` e la cartella
  del change (mai `git add -A`); i file generati `cpl2.c`/`cpl2.h`/`cpl2.out` vanno committati
  insieme alla grammatica.
- Archiviare il change con `/opsx:archive` dopo la revisione (sincronizza `date-type`,
  `interpreter-pcodes`, `is-operator` e `type-checking`).
