# Proposta: `sqlite` in `lib/`, con `DB`, `Connection` e `ResultSet[T]`

## Why

Il modulo di `docs/web/` e' una prova: `Query` torna un array con tutte le righe (un milione di righe: 952 MB), ognuna un `dict[any]` in cui un nome di colonna sbagliato si scopre solo quando la si
legge. Serve una libreria come `tui`: righe una alla volta, con un tipo.

## What Changes

- **`lib/sqlite.cpl`** con il suo C++, trovata da `import sqlite`:
  - **`DB`**: le caratteristiche del database (file, sola lettura, attesa, chiavi esterne); `Connect()` da' una connessione;
  - **`Connection`**: `Query[T](sql, valori...)`, `Exec(sql, valori...)`, `Uses(sql)`, `Close()`;
  - **`ResultSet[T]`**: una riga alla volta, ognuna un oggetto nuovo di classe `T`: `Eof()`, `Next()`, `Rows()` per il `for each`, `Close()`.
- Colonne e attributi si corrispondono **per nome**. Una colonna senza attributo e' un errore gia' alla `Query`, anche con zero righe; i valori sono controllati sempre, anche senza `-c`.
- `Query[dict[any]]` per chi non ha una classe.
- **`make`** compila anche la libreria nativa, se c'e' il pacchetto di sviluppo; altrimenti lo dice e va avanti.
- **BREAKING** `docs/web/sqlite.*` si toglie, e gli esempi in `docs/web`, `docs/documenti` e `docs/concetti` passano alla libreria.

## Impact

- `lib/sqlite.cpl`, `lib/sqlite.cpp`, `Makefile`, `.gitignore`, una suite nuova, `docs/sqlite in cpl2.md`. Linguaggio, compilatore, interprete e `verify` non cambiano.
- **P-code gia' compilato:** il formato non cambia. Un programma che ha un suo `sqlite.cpl` nella propria cartella continua a trovare quello.
