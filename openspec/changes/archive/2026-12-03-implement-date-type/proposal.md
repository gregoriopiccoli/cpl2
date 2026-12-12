# Proposal

## Why

Il tipo `date` e' gia' nella grammatica (`btype ::= DATE` emette `DATE_TYPE`) e i p-code
`DATE_CONST` (27) e `DATE_TYPE` (49) sono gia' definiti in `pcodes.h`/`pcodes.c`, ma
l'interprete non li esegue: `var date d1 := #20261011` compila in `DATE_TYPE` + `LOAD
"#20261011"` (il `#` non e' un separatore dello scanner, quindi il letterale diventa un
identificatore) e poi si ferma con `pcode not implemented: DATE_TYPE`. L'esempio di riferimento
`datetime.cpl`, nelle sue prime quattro righe, deve funzionare:

```
var date     d1 := #20261011
? d1
```

Serve quindi il tipo di base `date` a runtime, il letterale `#YYYYMMDD` riconosciuto dal
compilatore e i due p-code eseguiti dall'interprete.

## What Changes

- Lo scanner riconosce il letterale **`#YYYYMMDD`** (esattamente otto cifre) come
  `DATE_CONST`; la grammatica emette `DATE_CONST <otto cifre>` e valida la data di calendario
  (mese 1-12, giorno valido per mese e anno bisestile) contando l'errore nel codice di uscita.
- Un valore `date` stampa la forma **ISO** `YYYY-MM-DD` con zeri di riempimento
  (`#20261011` -> `2026-10-11`, `#00010101` -> `0001-01-01`).
- Confronti fra date: `= <> < <= > >=`, con ordine per anno, mese, giorno. Un operando che non
  e' una data interrompe il programma con un errore di runtime.
- `DATE_CONST` spinge un valore data costruito una volta al caricamento e condiviso (immutabile);
  `DATE_TYPE` spinge l'oggetto tipo `date`. Nessuno dei due ricade piu' su `pcodeNotImpl`.
- Il tipo `date` entra nelle regole esistenti: `var date d`, parametri/risultati, unioni e `not`;
  `(e is date)` e `is(e, date)`; con `--typecheck` un tipo `date` accetta solo valori data (e
  `nil` se il tipo non e' `not`).
- Nuovo test completo `test/date.cpl` + `test/date.out`, ricavato dalle prime righe di
  `datetime.cpl` ed esteso a stampa, confronti, `is` e `--typecheck`.
- `AGENTS.md`: le date escono dall'elenco dei costrutti che compilano e poi esplodono; si
  documentano letterale, p-code, stampa e confronti.

Fuori perimetro: `datetime` e `time` (le righe commentate di `datetime.cpl` restano da fare), le
forme di letterale con separatori (`#2026-10-11`, `#2026/10/11`, `#2026.10.11`), l'aritmetica e la
conversione da/verso `str` o `int`, `date` come costante di un `case`, fusi orari e formati
localizzati. `P_DATE_CONST` e `P_DATE_TYPE` esistono gia': nessun numero di p-code nuovo e nessuna
modifica a `pcodes.h`/`pcodes.c` o `asm.c`.

## Capabilities

### New Capabilities

- `date-type`: letterale `#YYYYMMDD`, rappresentazione e stampa ISO del valore data, confronti
  fra date e regole di errore degli altri operatori.

### Modified Capabilities

- `interpreter-pcodes`: esecuzione dei p-code `DATE_TYPE` e `DATE_CONST` (uno dei due non e'
  piu' `pcode not implemented`), effetto sullo stack e rappresentazione leggibile.
- `is-operator`: `date` fra i tipi semplici verificati da `is`.
- `type-checking`: un tipo `date` accetta solo valori data (e `nil` se non e' `not`).

## Impact

- `parser.c`: ramo `#` dello scanner, copia del token `DATE_CONST`, validazione della data
  nell'azione della grammatica.
- `cpl2.gram`: `fact ::= DATE_CONST` (nuovo token `TOK_DATE_CONST`); rigenerare e committare
  `cpl2.c`, `cpl2.h` e `cpl2.out`.
- `interpreter.cpp`: `dateType`/`theDateType`, `pcodeDateConst`, `pcodeDateType`, rami data in
  `tipoCompatibile`/`tipoIs`, rilascio del singleton.
- `basetypes.h`/`basetypes.cpp`: `dateObj` (anno, mese, giorno), `print()` ISO, confronti.
- `pcodeinterp.h`: dichiarazione di `pcodeDateConst` e `pcodeDateType`.
- Test: `test/date.cpl` + `test/date.out`; i casi d'errore restano verificati a mano.
- `AGENTS.md`: sezione "Don't assume a construct runs" e conteggio dei p-code implementati.
