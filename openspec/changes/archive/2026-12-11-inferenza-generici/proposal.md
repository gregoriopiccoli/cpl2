# Proposal

## Why

Func, proc e metodi generici girano, ma solo con gli argomenti di tipo scritti: `primo[int]([7, 8])`.
Nei casi comuni l'argomento si legge dai valori passati, e scriverlo è ripetitivo; senza argomenti di
tipo oggi la chiamata è sempre l'errore `is generic: give its type arguments`.

## What Changes

- **Chiamare un template senza argomenti di tipo li inferisce** dai valori degli argomenti, a
  runtime: `primo([7, 8])` è `primo[int]([7, 8])`, `c.m("a")` è `c.m[str]("a")`. Poi la chiamata è
  identica a quella esplicita (cache, vincoli, adattamento, `-c`).
- **Regola:**
  - un valore dà il suo tipo (`tipoDi()`: `int`, la classe di un'istanza, il marchio di un array
    marcato, `array[any]` per uno aperto legato direttamente a `T`; una tupla, tipo per posizione);
  - un parametro `array[T]`/`dict[T]` con un contenitore aperto prende `T` dagli elementi, `tuple[T, U]`
    da una tupla per posizione, `pila[T]` da un'istanza di `pila[x]`, `T ...` da ogni valore raccolto;
  - `nil`, un contenitore vuoto, un parametro non passato non danno informazione; unioni, firme e
    `with` nei parametri non ne danno;
  - i legami di uno stesso parametro devono coincidere; `int` con `float` dà `float`; ogni altro
    conflitto è `cannot infer T of m.f: int and str`;
  - un parametro senza informazione (solo nel risultato, solo da `nil`) è `cannot infer T of m.f:
    give its type arguments`;
  - con `@v` conta il tipo dichiarato della variabile.
- **Tutto o niente:** `f[int](...)` resta com'è; senza argomenti di tipo si inferiscono tutti.
- **Metodi:** `o.m(x)`, `m(x)` nel corpo (ricorsione dinamica), `inherited.m(x)`, `A.m(x)` e
  `inherited(x)` fuori da un metodo generico inferiscono; in un metodo generico istanziato
  `inherited(x)` continua a riusare gli argomenti correnti.
- **Invariato:** compilatore, grammatica e p-code; le chiamate esplicite e quelle normali (nessun
  costo); il costruttore delle classi generiche (`pila(1)` resta un errore).

## Capabilities

### New Capabilities
- `generic-inference`: inferenza degli argomenti di tipo nelle chiamate di func, proc e metodi
  generici: regola di confronto fra i tipi dei parametri e i valori, conflitti, errori.

### Modified Capabilities
- `generic-functions`: "Errori di istanziazione" non ha più l'errore del template chiamato senza
  argomenti (ora inferisce), e ha gli errori di inferenza.
- `generic-methods`: "Nel corpo la ricorsione passa dall'istanza" (`m(x)` inferisce) ed "Errori di
  istanziazione dei metodi" (lo scenario del template chiamato).

## Impact

- `interpreter.cpp`: `templateObj` (schema della firma con i segnaposti, `call`/`callPerNome` che
  inferiscono), un tipo segnaposto `variabileTipo`, `istanzia` che con un segnaposto dà un modello
  senza toccare vincoli e cache, `templateLegato::call`/`callPerNome`, `inheritedObj` fuori da un
  metodo generico.
- Nessuna modifica a `parser.c`, `cpl2.gram`, `pcodes.*`, `verify.cpp` (le chiamate a un template
  sono già opache).
- Test: nuovi fixture `test/inferenza_generici*.cpl`; aggiornare i casi "is generic" di
  `test/funzioni_generiche.cpl` e `test/metodi_generici.cpl`.
- Documentazione: `AGENTS.md`, `docs/tipi in cpl2.md` (6.1, "Cosa non c'è ancora"), `docs/classi in
  cpl2.md` (7.1).
