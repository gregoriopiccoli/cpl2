# Proposta: il modulo nativo `ipc`

## Why

Il vecchio cpl aveva `ipc`: un programma offre i suoi oggetti, un altro ne chiama i metodi come se fossero suoi. Funzionava con i messaggi fra finestre di Windows. Ora che c'e' `socket` si puo' rifare ovunque. E'
anche il primo caso concreto per i thread: `ipc.Serve()` sara' la prima istruzione da mettere in un thread (`parllelism.cpl` 12).

## What Changes

- **Modulo nativo `ipc`**, con i nomi del vecchio cpl: `Register`, `Object`, `Servers`, i tipi `ipc.Server` (con `Unregister`) e `ipc.Proxy`.

  ```
  ipc.Register("conto", conto())                     -- chi offre
  ipc.Register("calc1", calcolo(), "calcoli")        -- in un gruppo
  ipc.Serve()

  var ipc.Proxy c := ipc.Object("conto")             -- chi usa, in un altro programma
  ? c.versa(50)
  ? ipc.Servers(group := "calcoli")                  -- [calc1]
  ```

- **`ipc.Serve()`**, nuova: risponde per tutti gli oggetti registrati e finisce quando non ce ne sono piu'. `ipc.Serve(0)` serve le chiamate gia' arrivate e torna subito, `ipc.Serve(n)` dopo n millisecondi.
- **Gruppi**, nuovi: il terzo parametro di `Register`, `group`, e il parametro `group` di `Servers`.
- **`verify`** sa che durante una `Serve` o una chiamata remota puo' girare altro codice del programma. **`elaborate`** non esegue da solo un programma che usa `ipc`.

## Differenze dal vecchio cpl

- Le chiamate si servono solo dove il programma aspetta (`Serve`, o la risposta di un'altra chiamata `ipc`), non quando torna ad aspettare i messaggi della finestra.
- L'oggetto resta registrato fino a `Unregister` o alla fine del programma, anche se non si conserva il `Server`.
- Il terzo parametro di `Register` era `multithread`; ora e' `group`. Una vecchia chiamata con `true` da' un errore di tipo chiaro.
- Ogni server e' visibile solo all'utente che lo ha avviato, su questa macchina.
- Non ci sono: altre macchine (seconda change), `activate` (faceva eseguire un comando), `RemoteCall`, i server senza nome, un `Proxy` passato come argomento o risultato.

## Impact

- `rete.h`/`rete.cpp` (attesa su piu' connessioni, letture e scritture che non bloccano), un file nuovo `ipc.cpp` incluso da `interpreter.cpp`, `verify.cpp`, `elaborate.cpp`, `parser.c` (nome del modulo),
  `runtest.c`, `nativi/ipc.cpl`, test, manuali. Nessun pcode nuovo, nessuna grammatica nuova.
- **P-code gia' compilato**: un modulo dell'utente chiamato `ipc` non si importa piu', come per `socket`. Eccezione confermata dal proprietario del progetto (2026-12-25).
