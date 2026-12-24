## ADDED Requirements

### Requirement: Una classe generica come soggetto

`test C for each [<campioni>]` SHALL eseguire le leggi di una classe generica `C` del modulo. Dentro la legge `C` SHALL essere la classe generica, che la legge
istanzia con gli argomenti che scrive.

#### Scenario: legge che istanzia la classe
- **WHEN** `law fvector.scrive(int! i, float! x)` costruisce `fvector[3]()`, scrive `a[i] := x` e ha `post a[i] = x`, e si esegue con `--laws` `test fvector for each [0, 2, 1.5]`
- **THEN** la legge e' provata sulle due combinazioni e il test passa

#### Scenario: classe generica senza leggi
- **WHEN** si esegue `test fvector for each [0]` e `fvector` non ha leggi
- **THEN** il messaggio e' `test fvector: no laws` e il test fallisce
