## Why
Per decorare un oggetto (una scrollbar attorno a una finestra) oggi si riscrivono a mano tutti i metodi e tutti gli attributi della sua classe, anche quelli che non cambiano, e si rifa' il lavoro ogni volta che la classe ne acquista uno. Il vecchio `cpl` aveva `Delegate(obj)`: un nome non trovato nell'istanza si cercava nel delegato. (Chiesto dal proprietario, 2026-12-26.)

## What Changes
- Un attributo di una classe puo' essere un **delegato**: `var Finestra! f delegate`. In una classe `<Finestra>` i membri di `Finestra` che la classe non ha, **metodi e attributi**, sono inoltrati a `f`.
- `<Finestra>` va **scritto**: dice quali membri si inoltrano, e rende l'oggetto una `Finestra` per `-c`, `is` e i parametri.
- La classe decorata non si tocca e non deve prevedere niente. Un suo membro nuovo e' inoltrato da solo.
- I delegati possono essere piu' d'uno; lo stesso membro in due delegati e' un errore, se la classe non lo scrive.
- `get_x`/`set_x` nella classe che delega sostituiscono l'attributo `x` del delegato.
- **`verify`**: un oggetto ricevuto da fuori puo' essere un decoratore di un altro, quindi una scrittura su un oggetto diverso puo' cambiare i suoi attributi.

- Dipende dalla change `interfaccia-esposta`: `<I>` chiede solo i membri esposti.

## Capabilities

### New Capabilities
- `class-delegation`: la dichiarazione, quali membri si inoltrano e a chi, `this`, gli errori, contratti e invarianti.

### Modified Capabilities
- `contract-verifier`: il valore di un attributo di un oggetto che puo' delegare; la tabella dei membri di una classe con delegati.

## Impact
- `cpl2.gram`, `parser.c`, `pcodes.*` (`DELEGATE`, nel numero libero 4: nessuna versione nuova), `interpreter.cpp`, `oggetti.cpp`, `domande.c`, `traduci.c`/`misto.c`, `verify.cpp`.
- Manuali `classi`, `verify`, `cpl2 per LLM`; `verify.cpl`, `AGENTS.md`.
- I programmi senza `delegate` hanno lo stesso p-code e lo stesso comportamento. In `verify` qualche `refuted` diventa `not proved` (2 nella misura descritta nel design).
- Fuori: `Delegate(obj)` su un oggetto qualunque senza dichiararlo, un delegato `any`, `this` che resta il decoratore nei metodi inoltrati.
