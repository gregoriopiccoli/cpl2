## ADDED Requirements

### Requirement: Ciclo sugli elementi di un generatore

`for each`, le comprensioni e i quantificatori SHALL accettare un generatore, chiedendo un elemento per giro. Un generatore contenuto in una variabile SHALL riprendere da dov'era e non
SHALL essere chiuso alla fine del ciclo.

#### Scenario: generatore infinito
- **WHEN** viene valutato `[v for each int v in pari() while v < 7]`
- **THEN** il risultato e' `[0,2,4,6]`

#### Scenario: due cicli sullo stesso generatore
- **WHEN** `g` e' `pari()`, viene eseguito `for each int v in g until v = 2` e poi `? g.Next()`
- **THEN** viene stampato `4`

### Requirement: I generatori non hanno chiave

Una seconda variabile su un generatore SHALL essere l'errore a runtime `<k>: generators have no key`.

#### Scenario: due variabili
- **WHEN** viene eseguito `for each int v, int k in pari()`
- **THEN** l'errore e' `k: generators have no key`
