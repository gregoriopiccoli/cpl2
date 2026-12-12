# Proposal

## Why

Le classi generiche girano (change classi-generiche), ma `func [T]` e `proc [T]` compilano ancora in
un `COMMENT` e si fermano a runtime con `pcode not implemented`. Una funzione che lavora su un
contenitore di qualunque tipo (`max`, `filtra`, `scambia`) oggi si scrive solo con `any`: si perdono
il controllo di tipo con `-c`, la promozione `int -> float` e la marcatura dei contenitori. Questa
change fa funzionare le func e le proc generiche **del modulo**, con argomenti di tipo espliciti.

## What Changes

- **`func [T, U] R f(...)` e `proc [T] p(...)` del modulo girano.**
  - Alla dichiarazione la firma **non** viene valutata e il corpo non gira: il nome `f` è legato a un
    **template** (costante), che si stampa `<generic func m.f[T, U]>`.
  - Ogni istanziazione `f[int, str]` esegue la dichiarazione **una volta**, in un contesto in cui ogni
    parametro di tipo vale il suo argomento: tipo del risultato, tipi e default dei parametri, layout.
    Il risultato è una func normale, che si stampa `<func int m.f[int, str](array[int] a) -- pcode>`.
  - Le istanziazioni sono in cache: `f[int]` scritto due volte è la stessa func. Gli argomenti si
    confrontano con `sottotipo` nei due sensi, come per le classi.
- **Argomenti espliciti obbligatori.** Si istanzia nelle espressioni con le regole già esistenti:
  `max[int](a)`, `max[punto](a)`, `scambia[int, str](x, y)`, `var (int: array[int]) g := max[int]`.
  Niente inferenza: `max(a)` è un errore.
- **`T` nel corpo** si legge per nome e vale l'argomento dell'istanziazione: `var T x`, `(v is T)`,
  `array[T]()`. Non si può assegnare.
- **Ricorsione.** Nel corpo il nome della funzione è **la stessa istanziazione**: `max(resto)` dentro
  `max[int]` chiama `max[int]`, senza scrivere gli argomenti.
- **Vincoli.** `[T<ordinabile>]` si controlla all'istanziazione, come per le classi.
- **Errori a runtime:**
  - il template chiamato senza argomenti di tipo: `func m.max is generic: give its type arguments`;
  - il numero di argomenti sbagliato, un argomento che non è un tipo, un vincolo violato (gli stessi
    messaggi delle classi, con `func`/`proc` al posto di `class`);
  - argomenti di tipo a una func normale: `func m.f is not generic`.
- **Invariato:**
  - i **metodi** generici (`func [U] m()` in una classe) restano un `COMMENT` (`pcode not
    implemented`);
  - il p-code dei sorgenti senza func o proc generiche non cambia;
  - nessun costo sulle chiamate di func normali.

## Capabilities

### New Capabilities
- `generic-functions`: semantica delle func e proc generiche del modulo: template, istanziazione
  esplicita e cache, il parametro di tipo nel corpo, ricorsione, vincoli, errori e stampa.

### Modified Capabilities
- `generic-syntax`: il requisito "Le forme generiche compilano ma non girano" vale ora solo per i
  metodi con parametri di tipo.

## Impact

- `cpl2.gram`: `funcname`/`procname` passano i parametri di tipo a un'azione che emette
  `GENERIC_FUNC` (al modulo) o il `COMMENT` di oggi (in una classe); va rigenerato `cpl2.c`/`cpl2.h`.
- `parser.c`: i parametri di tipo nello scope della funzione come nomi costanti senza posizione.
- `pcodes.h`/`pcodes.c`: `GENERIC_FUNC` (148).
- `interpreter.cpp`:
  - il template di funzione (accanto a `templateObj` delle classi) e la sua istanziazione;
  - `GENERIC_INST` e `SLICE` su un template di funzione;
  - `moduloPerPosizione` salta il contesto dei parametri di tipo, per non perdere `LOAD_MODULE` nel
    corpo di una funzione generica.
- `verify.cpp`: `GENERIC_FUNC` nella divisione in unità; l'unità della funzione con `T` sconosciuto.
- Test: nuovi fixture `test/funzioni_generiche*.cpl`; si aggiorna `test/generici_vincoli.cpl`.
- Documentazione: `AGENTS.md`, `docs/tipi in cpl2.md` (e un cenno in `docs/classi in cpl2.md`).
