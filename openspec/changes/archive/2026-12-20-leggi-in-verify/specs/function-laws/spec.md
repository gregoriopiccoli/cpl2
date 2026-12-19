## ADDED Requirements

### Requirement: verify usa le leggi a una riga
Una legge a una riga di una func pura o di un'astratta pura del modulo, con risultato del soggetto
`int`/`bool` e parametri `int`, `bool`, `any` o classi del modulo, SHALL essere usata da `verify` come
ipotesi (`contract-verifier`); le altre leggi (con il corpo, di classi, di soggetti non puri) SHALL
restare solo test, senza effetto su `verify`.

#### Scenario: una legge con il corpo
- **WHEN** l'astratta `distanza` ha solo una legge con il corpo che dice la simmetria
- **THEN** `verify` lascia `not proved` l'`assert d(x, y) = d(y, x)`
