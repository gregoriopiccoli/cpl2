# Una variabile T! usata prima di avere un valore

## Why
`var int! i` senza valore iniziale vale `nil`, un valore che il suo tipo esclude. `-c` controlla le scritture, non la dichiarazione ne' le letture: `? i` stampa `nil`, `var any x := i` lo copia, e ne' `cpl2 -c` ne' `verify` dicono niente. Lo stesso per un attributo `T!` che `Init` non assegna.

## What Changes
- **`cpl2 -c`, letture:** leggere un nome il cui tipo esclude `nil` e che vale ancora `nil` e' l'errore `i: used before being assigned`, sulla riga della lettura. Variabili, attributi, nomi di modulo (`q.x`), parametri `@`.
- **`cpl2 -c`, costruzione:** finita la costruzione (dopo `Init`, o dopo gli inizializzatori se non c'e'), ogni attributo `T!` deve avere un valore: `C: attribute x has no value`, sulla riga della costruzione. Esclusi gli attributi dentro un `with` di classe. Vale anche dopo `Retrieve`.
- **`verify`:** gli obblighi `use of i` e `value of C.x`, e di conseguenza un attributo `T!` letto da un'istanza costruita non e' nil.
- `native auto` da' gli stessi errori.
- Senza `-c` non cambia niente.

## Capabilities

### New Capabilities
Nessuna.

### Modified Capabilities
- `type-checking`: letture prima dell'assegnazione, attributi alla fine della costruzione.
- `contract-verifier`: i due obblighi nuovi.
- `native-translation`: gli stessi errori nel codice tradotto.
- `value-serialization`: il controllo dopo `Retrieve`.

## Impact
`interpreter.cpp`, `verify.cpp`, `traduci.c`, `misto.c` e i loro header. Nessun pcode nuovo, formato del p-code invariato. Un vecchio `.pcd` eseguito con `-c` ha anche lui i nuovi errori (deciso dal proprietario, 2026-12-27).

Misurato con un interprete di prova che segnala i casi senza fermarsi, su 501 programmi (`test/`, `test/verifica/`, i blocchi dei manuali): 3 programmi toccati. `delega.cpl` e `liskov.cpl` costruiscono oggetti con attributi `T!` che riempiono dopo; `controesempi.cpl` ha due classi con un attributo `T!` mai assegnato, messo apposta. `lib/tui` e `docs/commander con tui.cpl` assegnano tutti i loro attributi `T!` in `Init`. Quanti obblighi nuovi avranno i `.ver` non e' ancora misurato.
