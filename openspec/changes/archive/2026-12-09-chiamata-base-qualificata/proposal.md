# Proposta: chiamata qualificata con la base (`d2.p(i)`)

## Why

Con l'ereditarietà multipla `inherited` non basta. In `q.cpl`, `ddd(derivata, d2)` riceve `p` da due
basi con metodi diversi, e `inherited(i)` si ferma con `inherited: p is ambiguous in q.ddd`. Non c'è
modo di dire quale versione chiamare, né di chiamarle tutte e due. La forma di C++ (`d2::p(1)`) e di
Python (`d2.p(self, 1)`) è la più naturale: il nome della base qualifica il metodo, senza parola
chiave.

## What Changes

- In un metodo della classe `C`, `X.m(args)` SHALL chiamare sull'istanza corrente la versione di `m`
  della base `X` quando:
  - `X` è scritto nell'elenco delle basi di `C`, anche con il punto (`class C(derivata, m.A)` →
    `derivata`, `m.A`);
  - `X` non è un nome locale del metodo (parametro, `var`, variabile di blocco, variabile di testa).

  ```
  class ddd(derivata, d2)
    proc p(int i)
      derivata.p(i)
      d2.p(i)
    end
  end
  ```
  `X.m` senza chiamata è il metodo legato all'istanza, come `inherited.m`.
- La decisione è **lessicale** e la prende il compilatore. `X.m` si compila come `inherited.m`
  ristretto alla base `X`: `LOAD_INHERITED "<C> <metodo> <k>"`, dove `k` è la posizione di `X`
  nell'elenco delle basi, seguito da `LOADX m`. A runtime si guarda solo quella base, quindi non c'è
  ambiguità.
- Fuori da questi casi `X.m` resta l'accesso alla classe di oggi. Questo vale nel modulo, in una classe
  che non ha `X` fra le basi dirette (un antenato non diretto non conta) e negli inizializzatori degli
  attributi.
- `inherited(args)` e `inherited.m(args)` restano invariati. L'errore di ambiguità suggerisce la forma
  qualificata: `inherited: p is ambiguous in q.ddd: call derivata.p or d2.p`.
- Con la base indicata, gli errori a runtime nominano la base: `inherited: <m>.d2 does not define q`
  (il metodo non c'è) e `inherited: x is not a method` (un attributo).
- Il p-code cambia solo dove un metodo scrive `Base.m` con `Base` fra le sue basi: oggi quel caso
  fallisce con `calling unbound method`.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `inherited-call`: la chiamata qualificata con la base, e il messaggio di ambiguità con il
  suggerimento.

## Impact

- `parser.c`:
  - lo scope di classe ricorda i nomi delle basi come sono scritti;
  - la catena di nomi di `ref` (`ref ::= ID`, `ref DOT ID`) ricorda testo e intervallo emesso;
  - `ref DOT ID` riscrive il prefisso (`LOAD X`, `LOAD m` + `LOADX A`) in `LOAD_INHERITED` quando
    valgono le due condizioni, e toglie `X` dai nomi usati della classe (niente `CLASSUSE X`).
- `cpl2.gram`: le azioni di `classinherit` e di `ref` (nessuna regola nuova); `cpl2.c` rigenerato.
- `interpreter.cpp`: terzo campo facoltativo di `LOAD_INHERITED`; `metodoDelleBasi` limitato a una base;
  il messaggio di ambiguità.
- `verify.cpp`: niente (`LOAD_INHERITED` è già opaco).
- Test: `q.cpl` diventa un caso del fixture `test/inherited.cpl`; casi nuovi per la base con il punto,
  il nome locale che nasconde la base, `X.m` come valore, il modulo e la classe non derivata,
  l'antenato non diretto. Errori in `test/inherited.cpl` e `test/inherited_err.cpl`.
- `AGENTS.md` (paragrafo su `inherited`) e `classi.cpl` (eccezione alla regola "niente accesso
  statico alla classe").
- Fuori: gli antenati non diretti come qualificatori (`base.p(i)` in `ddd`), la scrittura `X.m :=`,
  `X.Dict`.
