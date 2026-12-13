# Proposal

## Why

Le condizioni che cpl2 valuta per controllare un programma (`pre`, `post`, `assert`, `assume`, le
condizioni dei `with` nelle classi) possono oggi chiamare qualunque funzione: una chiamata con
effetti cambia il comportamento del programma a ogni controllo, e `verify` non può fidarsi di
niente di quello che passa per una chiamata. La change stati-classi ha lasciato aperta proprio
questa regola (`stati.cpl` 5.8 proposta 2, 8.k): "si potranno chiamare solo funzioni pure, indicate
da un modificatore come `local`". `purefunctions.cpl` (sezioni 3, 4, 10) descrive l'idea più
ampia; qui se ne implementa il primo passo, solo la parola `pure`.

## What Changes

- Un nuovo modificatore **`pure`** dopo i parametri di una func o di una proc, nella stessa
  posizione di `local` (anche insieme, in qualunque ordine): `func int quadrato(int n) pure`.
  `pure` diventa una parola riservata.
- Il **compilatore controlla il corpo** di una funzione pura:
  - nessun parametro per referenza (`int@ x`) e nessun `@v` passato a una chiamata;
  - i nomi nudi letti sono parametri, variabili del corpo (blocchi, `old.x`, `result`
    compresi) o nomi di modulo **costanti** (func, proc, class, enum, type, const, simboli di
    `import`) o built-in; una variabile di modulo non si legge;
  - i nomi nudi scritti sono solo parametri e variabili del corpo;
  - niente `?` (stampa) e niente `thismodule`.
  Un nome usato prima della sua dichiarazione nel modulo (ricorsione mutua) si controlla alla
  fine del sorgente.
- In un **metodo** `pure` `this` vale come un parametro in sola lettura (scelta di oggi, l'"reads
  self" di `purefunctions.cpl` 10): i campi si leggono, nudi o con `this.x`, ma non si scrivono.
- **Le chiamate in un contesto puro sono marcate** con il nuovo flag `P` della `CALL` (`CALL 1 P`,
  `CALL 3 NP`): ogni chiamata nel corpo di una funzione pura, in un `pre`, `post`, `assert`,
  `assume` (ovunque siano, anche in funzioni non pure e al livello di modulo) e nella condizione di
  un `with` di una classe. L'`invariant`, quando verrà implementato, seguirà la stessa regola.
- **Controllo a runtime**: una `CALL` con `P` controlla, prima della chiamata, che il chiamato sia
  puro: una func/proc/metodo dichiarato `pure` (flag nella testata, il nuovo pcode `PURE` in testa
  al corpo), un built-in puro, un costruttore di contenitore tipizzato, una classe senza `Init` né
  inizializzatori o con `Init` puro. Altrimenti errore a runtime `<f> is not pure`. Così il
  controllo vale anche per chiamati non noti al compilatore (parametri di tipo funzione, metodi,
  moduli importati). Le chiamate senza `P` non cambiano.
- **Built-in**: puri per default; non puri quelli con effetti esterni o letture di stato globale:
  `typecheck`, i moduli `time` e `file` e i metodi di `File`.
- **Ridefinizioni**: un metodo `pure` ridefinito da uno non `pure` è un errore a `ENDCLASS`.
- **BREAKING (piccolo)**: un `assert`/`pre`/`post`/`assume` o una condizione di `with` che chiama
  una funzione non `pure` ora fallisce a runtime. Le fixture che lo fanno (4 `assert` in
  `test/verifica/`, i test degli stati) vanno aggiornate aggiungendo `pure`.
- Fuori da questa change (nessun costo per le funzioni normali è possibile senza un'analisi in
  più): la modifica di oggetti ricevuti (`a[i] :=`, `o.x :=`, `a.Append(...)` su un parametro),
  la lettura di variabili di un altro modulo con `q.x`, `pure` nei tipi funzione scritti
  (`(int: int x) pure`), le clausole `reads`/`modifies`/`uses`, la deduzione degli effetti, i
  predicati dei tipi `with`.

## Capabilities

### New Capabilities
- `pure-functions`: il modificatore `pure`, i controlli del compilatore sul corpo, il flag `P`
  della `CALL` e il controllo a runtime della purezza del chiamato, i built-in puri, la regola
  sulle ridefinizioni.

### Modified Capabilities
- `class-states`: la condizione di un `with` può chiamare solo funzioni e metodi puri (la
  requisito "La condizione può chiamare funzioni e metodi" diceva "nessun controllo di purezza").
- `function-contracts`: le chiamate in `pre` e `post` sono marcate pure.
- `assert-statement`: le chiamate nella condizione e nel messaggio di un `assert` sono marcate pure.
- `assume-statement`: come `assert`.
- `pcode-format`: il flag `P` dell'operando di `CALL`.
- `contract-verifier`: `verify` accetta `PURE` e il flag `P`.

## Impact

- `cpl2.gram` (modificatore, apertura dei contesti di `pre`/`assert`/`assume`), `cpl2.c`/`cpl2.h`
  rigenerati; `parser.c` (parola riservata, scope puro, controlli dei nomi, `emitCall` con lo
  stato, controllo differito a fine sorgente).
- `pcodes.h`/`pcodes.c`: pcode `PURE` (152, `MAX_PCODE` 152). Nessun cambio di versione del
  p-code: un `.pcd` 0.0.2 vecchio non contiene né `PURE` né `P` e si esegue come prima.
- `pcodeinterp.h` (`leggiOperandoCall` con `P`), `interpreter.cpp` (`procObj::pura`, virtuale
  `chiamataPura`, `pcodeCallPura`, built-in non puri, regola nelle ridefinizioni).
- `verify.cpp`: `PURE` no-op, `P` non conta come `N`/`S`.
- Test: `test/funzioni_pure.cpl` (+`.out`), `test/funzioni_pure_err.cpl`, aggiornamento di
  `test/stati_classi.cpl` e di `test/verifica/` dove serve.
- `AGENTS.md`, `stati.cpl` (5.8 proposta 2, 8.k), `purefunctions.cpl` (nota sullo stato).
