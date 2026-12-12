# Design

## Context

- Gli errori a runtime sono eccezioni C++ (`domain_error`, `out_of_range`, ...). `interp::run()` ha
  un `try` **fuori** da `ciclo()` (noinline: un `try` dentro il ciclo rallentava `fib(32)` del
  2,5%) che registra la posizione in `thePosizioneErrore` (il primo vince) e rilancia; `main` stampa
  `<modulo>:<riga>: <messaggio>`.
- Ogni chiamata è un livello C++ (`procObj::chiama` -> `run()` -> `ciclo()`); `guardiaChiamata`
  ripristina `pc`/`prg`/`context`/`stop` e rilascia il frame anche durante lo srotolamento.
- `return` e `break` sono esclusi dal linguaggio **per disegno** (non arriveranno mai): da un blocco
  si esce solo per caduta o per eccezione.
- I `for`/`for each` aperti tengono fine/passo/iteratore sullo stack dell'interprete.
- Il layout del frame si costruisce in `makeProcOrFunc` dai `VAR`/`VAR_STORE` del corpo.

## Goals / Non-Goals

**Goals:** try/catch/finally e raise di qualsiasi valore, tipo `error`, costo nullo senza `try`.

**Non-Goals:** catch con
condizione (`catch (T e) with ...`), stack trace (catena delle chiamate), costruire un `error` dal
sorgente senza lanciarlo, `catch` senza variabile.

## Decisions

### D1. Il p-code di un blocco

```
TRY "Lc Lf"             ; il corpo gira in un ciclo() annidato dentro un try C++
  <corpo>
ENDTRY Lf               ; uscita normale: ferma il ciclo annidato (nessuna eccezione in sospeso: nil)
LABEL Lc                ; arrivo di un'eccezione: in cima c'e' l'error
  <T1> CATCH "e1 Ln1"   ; consuma il tipo; se l'error sta in T1 lega e1 e prosegue (l'error resta
                        ; sullo stack), altrimenti salta
    <corpo catch 1>
  ENDCATCH Lf           ; l'error non e' piu' in sospeso (diventa nil), ferma il ciclo annidato
LABEL Ln1
  ...                   ; nessun catch adatto: si arriva a FINALLY con l'error in cima (in sospeso)
LABEL Lf
FINALLY                 ; raggiunto solo nei catch: ferma il ciclo annidato
  <corpo finally>       ; (vuoto se non c'e' finally: serve comunque a rilanciare)
ENDFINALLY              ; toglie il valore in sospeso; se non e' nil lo rilancia
```

Il `finally` si emette una volta sola: le sole uscite sono la caduta e l'eccezione, e resta vero
per sempre perché `return`/`break` sono esclusi dal linguaggio. Le etichette vengono da una pila dei
`try` in `parserState` (`tryApri`, `catchApri`, ... in `parser.c`). `TRY` e `CATCH` hanno un
operando stringa con due parti, come `LOAD_LOCAL`.

### D2. Il try annidato in un ciclo() C++
`pcodeTry::exec` esegue il corpo con `interp::ciclo()` dentro un `try` C++, fino a `ENDTRY` (che
mette `stop`), e poi spinge `nil`. Se dal ciclo esce un'eccezione (anche da chiamate a qualsiasi
profondità: lo srotolamento C++ attraversa le `run()` interne, che registrano la posizione come
oggi, e le `guardiaChiamata`, che ripristinano lo stato) costruisce l'`error` (`erroreDaEccezione`:
`eccezioneCpl` dà il suo, un `std::exception` diventa un `error` senza valore con `what()` e la
posizione di `thePosizioneErrore`, o di `prg`/`pc` se nessuna `run()` interna l'ha registrata; poi
azzera `thePosizioneErrore`), taglia lo stack allo `sp` del `TRY`, ripristina `context`/`prg`, spinge
l'`error` e esegue i catch da `Lc` in un secondo `ciclo()` annidato dentro un altro `try`, fino a
`ENDCATCH` o a `FINALLY`; un'eccezione nei catch sostituisce l'`error` sullo stack. Infine mette `pc`
su `FINALLY` e `stop=false`: il ciclo di fuori prosegue con il corpo del `finally`.

Così `run()`, le chiamate e `pcodejump[]` non cambiano: un programma senza `try` non paga niente.
La prima versione (una pila di gestori nell'interprete, un contatore delle `run()` annidate e la
ripresa nel `catch` di `run()`) costava circa 6 istruzioni per chiamata per il contatore e, con il
ciclo di ripresa in `run()`, gcc smetteva di inlinare `run()` in `procObj::call` (+17 per chiamata):
scartata dopo la misura.

### D3. I valori
- `eccezioneCpl : std::exception` tiene un `lockgc_ptr<erroreObj>` (il GC non lo libera mentre
  vola); `what()` dà il messaggio.
- `erroreObj : obj` con `obj* valore` (tracciato, `nullptr` = errore a runtime), `string
  messaggio`, `string modulo`, `int riga`; `tipoDi()` = `theErrorType`, `print()` = messaggio.
- `theErrorType`: un `baseType` come `theDateType` (genere proprio), registrato in `theBuiltIn`
  come `error` senza tipo dichiarato (così `catch (error e)` è `LOAD error`, nessuna parola
  riservata). Metodi con `NATIVE_METHODS(error)` (`BI_SELF_error`): `Value`, `Message`, `Module`,
  `Line`.
- Il "valore dell'eccezione" per un `catch (T e)` con `T` diverso da `error` è `valore`, o l'`error`
  stesso se `valore` è `nullptr`.

### D4. CATCH
Consuma il tipo; `T == theErrorType` prende sempre e lega l'`error`; altrimenti prende se
`staIn(T, valore)` con le regole di `is` (`verifica.regolaIs`, interprete corrente per i `with`).
Il legame: se `e` non è dichiarato nel contesto corrente lo dichiara (`add(e, T, v)`), altrimenti
riassegna valore **e** tipo dello slot (un metodo `contextObj::ridichiara(pos, tipo, valore)`)
senza check (il valore sta già nel tipo). `makeProcOrFunc` aggiunge al layout anche il nome di
`CATCH` (prima parte dell'operando), così il frame resta pre-dimensionato; il compilatore dichiara
`e` nello scope al `catch`.

### D5. RAISE
`RAISE 1`: valore in cima, messaggio = `print()`; `RAISE 2`: valore e messaggio; un `error` senza
messaggio si rilancia invariato. Posizione: `interpreter.prg->nome` e la riga del primo `LINE` a
ritroso da `pc` (come `posizioneErrore::riga`). `RAISE 0` rilancia l'ultimo di
`interp::erroriCatch`, gli `error` dei catch in esecuzione (`pcodeTry` lo spinge e lo toglie con una
guardia RAII). Il compilatore rifiuta `raise` nudo fuori da un `catch` (profondità dei catch in
`parserState`); `raise` diventa parola riservata (prima il lexer non la riconosceva).

### D6. main
Nel `catch` di `main`, un `eccezioneCpl` si stampa con modulo e riga del suo `error` (non con
`thePosizioneErrore`), così un `error` rilanciato conserva la posizione d'origine; gli altri come
oggi.

### D7. Compilatore
`try` senza `catch` e senza `finally`: errore `'try' needs a catch or a finally` (nell'azione di
`try_catch_stm`, posizione del `try` registrata in `passaToken`). `raise_stm ::= RAISE LPAR expr
COMMA expr RPAR` sostituisce la forma con la virgola finale.

## Risks / Trade-offs

- [Un `try` annida un `ciclo()` C++] → profondità C++ pari ai `try` annidati lessicalmente, non alle
  iterazioni: un `try` in un ciclo rientra a ogni giro.
- [Un `catch` riassegna il tipo della variabile] → osservabile solo sotto `-c` su assegnazioni
  successive a `e`; documentato.
- [Errori interni dell'interprete (asserzioni, `bad_alloc`)] → presi come `error`: accettabile.
