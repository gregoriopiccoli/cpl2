# Proposta: `native link`, le librerie da collegare scritte nel modulo

## Why

Un modulo nativo che usa una libreria C (`zlib`, SQLite) si compila solo se chi lancia `--build` sa quali opzioni mettere in `CPL2_CXXFLAGS`: l'informazione
non e' nel sorgente. `docs/web/sqlite.cpl` ha bisogno per questo di uno script a parte, `crea.sh`.

## What Changes

- **`native link "sqlite3"`**, un'istruzione a livello di modulo: `cpl2-comp --build` collega quella libreria. Una riga per libreria, o piu' nomi separati da virgole.
- Il nome e' quello di `-l`: `"z"` e' `-lz`. Chi compila il modulo ha il pacchetto di sviluppo della libreria; chi lo usa no.
- `CPL2_CXXFLAGS` resta, per le cartelle (`-L`, `-I`) e le altre opzioni.
- `docs/web/sqlite.cpl` usa la riga nuova e `crea.sh` diventa `cpl2-comp --build sqlite.cpl`.

## Impact

- `cpl2.gram` (una regola, nessun conflitto: provato), `parser.c`, `costruisci.c`, test, manuali, `AGENTS.md`.
- Nessun p-code nuovo: il `.pcd` e' lo stesso con o senza la riga, quindi nessuna questione di compatibilita'. Interprete e `verify` non cambiano.
