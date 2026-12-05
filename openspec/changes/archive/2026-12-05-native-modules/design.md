# Design

## Context

Vedi `proposal.md` per il perché. Stato attuale:

- `BUILTIN_FUNC(...)` ... `END_BUILTIN(fn)` genera la classe `builtin_<fn>` (derivata da
  `cppFunc`) e, con `END_BUILTIN`, la crea e la aggiunge a `theBuiltIn` durante
  l'inizializzazione statica. `theBuiltIn` è il superlivello di ogni contesto.
- `sys::loadModule(name)` cerca in `modules` (cache per nome), altrimenti deriva il percorso
  `.pcd`, crea un `moduleObj(name, prg)` con `theBuiltIn` come superlivello, lo blocca, lo mette
  in cache ed esegue il p-code. `pcodeImport` crea il simbolo locale (first-wins).
- `moduleObj` è un `contextObj` posizionale: `contestoPosizionale()` restituisce `this`, quindi la
  cache in linea di `STOREX` assegna lo slot con `storeSlot` senza passare da `store()`.
- Il GC può raccogliere a ogni `new` (`GC::add`), salvo quando è in pausa.
- `intObj::value` è un `int` a 32 bit.

## Goals / Non-Goals

**Goals:**
- Una sola macro di chiusura (`END_BUILTIN`) per i built-in sempre presenti e per quelli di un
  modulo nativo: il modulo si decide da dove la macro è scritta.
- Il modulo nativo si crea solo al primo `import`.
- Nessun cambiamento a compilatore, grammatica, p-code.

**Non-Goals:**
- Valori diversi dalle funzioni esportati da un modulo nativo.
- Nomi puntati (`import sys.time`) per i moduli nativi.

## Decisions

### D1. Il modulo di un built-in si decide lessicalmente

A livello di file c'è `static const char* const bi_modulo = "builtin";`. Un modulo nativo è un
namespace che ridichiara il nome:

```cpp
NATIVE_MODULE(time)            // namespace nativo_time { static const char* const bi_modulo="time";
BUILTIN_FUNC(date, Date, (P_NOTBOOL_DEF(utc, false)))
  ...
END_BUILTIN(Date)
BUILTIN_FUNC(int, Milliseconds, ())
  ...
END_BUILTIN(Milliseconds)
END_NATIVE_MODULE              // }
```

Sia il costruttore generato da `BI_CLASSE` (che salva il modulo in `cppFunc`, per la stampa) sia
`END_BUILTIN` leggono `bi_modulo`: dentro il namespace vede `"time"`, fuori `"builtin"`. Il
namespace evita anche le collisioni fra classi `builtin_<fn>` omonime in moduli diversi.

`END_BUILTIN` chiama `registraBuiltin(bi_modulo, "<fn>", fabbrica)`: per `"builtin"` crea subito
l'oggetto e lo aggiunge a `theBuiltIn` (com'è oggi); per un altro modulo aggiunge la fabbrica
(`[]{return new builtin_<fn>();}`) al registro. Il registro è una mappa
modulo -> elenco (nome, fabbrica) restituita da una funzione con una `static` locale, così non
dipende dall'ordine di inizializzazione statica.

Alternative scartate: `END_BUILTIN_IN(time, Date)` (il modulo andrebbe ripetuto a ogni funzione
e non risolve le collisioni di nome delle classi); registrare oggetti già creati (sarebbero
oggetti GC non raggiungibili da nessuna radice fino all'`import`).

### D2. Il contesto di un modulo nativo

`nativeModuleObj` deriva da `moduleObj` con `prg` nullo (`release()` lo gestisce già). Lo crea
`sys::loadModule` **prima** di derivare il percorso del file: se il nome è nel registro, crea il
contesto (superlivello `theBuiltIn`), con il GC in pausa chiama ogni fabbrica e aggiunge il
built-in con `add(nome, theNil, oggetto)`, lo blocca e lo mette in `modules` come un modulo
`.pcd`. Da lì in avanti `pcodeImport` e la cache valgono per entrambi.

Override:
- `store()` lancia `domain_error("<modulo>: i nomi di un modulo nativo non si assegnano")`;
- `contestoPosizionale()` restituisce `nullptr` (regola di `AGENTS.md`: un contenitore il cui
  `store` non è "lo slot dichiarato" deve farlo, altrimenti la cache in linea di `STOREX`
  assegnerebbe lo slot scavalcando `store()`). `LOADX` perde la cache su questi moduli: le
  chiamate a `time` non sono sul percorso caldo.

### D3. La stampa nomina il modulo

`cppFunc` tiene il nome del modulo (`bi_modulo` al momento della costruzione) e `print()` scrive
`<modulo>.<nome>` dove oggi scrive `<nome>`. I messaggi d'errore di `builtinArgs` continuano a
usare il nome semplice.

### D4. Date

`BI_RIT_date` -> `theDateType`. Il corpo legge `time(nullptr)` e lo converte con `localtime_r`
o `gmtime_r` secondo `utc`, poi `new dateObj(tm_year+1900, tm_mon+1, tm_mday)`.

### D5. Milliseconds

Una `static const std::chrono::steady_clock::time_point` a livello di file, inizializzata
all'avvio del processo; il corpo restituisce
`duration_cast<milliseconds>(steady_clock::now()-avvio).count()` convertito in `int`. Dopo circa
24,8 giorni il valore non sta più in un `int`: limite documentato, non gestito.

## Risks / Trade-offs

- [Un file `time.pcd` scritto dall'utente diventa irraggiungibile] → è la precedenza voluta; il
  nome nativo è di fatto riservato agli `import`.
- [Test con valori che cambiano a ogni esecuzione] → i fixture stampano solo invarianti (tipo,
  monotonia, firma); la data esatta e la durata di un'attesa si verificano a mano.
- [La precedenza sui file non è verificabile con `runtest`] → `runtest` copia tutti i `.cpl` del
  test nella stessa directory e compila `time.cpl` solo nei test di sola compilazione, dopo
  quelli completi; la prova si fa a mano in una directory di appoggio.
