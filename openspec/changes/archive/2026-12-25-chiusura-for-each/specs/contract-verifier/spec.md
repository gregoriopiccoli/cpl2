## ADDED Requirements

### Requirement: Gli invarianti quando un filtro salta un elemento

Per un `for each` con un filtro `with` e almeno un invariante, `verify` SHALL dare l'obbligo `invariant` anche per il ritorno alla testa di un elemento
saltato, con gli effetti della valutazione del filtro.

#### Scenario: filtro che modifica una variabile
- **WHEN** il filtro chiama una funzione che assegna `conta := 5` e l'invariante e' `conta = 0`
- **THEN** l'invariante non e' `proved` per quel ritorno

### Requirement: La chiusura anticipata di un for each

Dopo un `for each` con `while` o `until`, `verify` SHALL considerare anche le uscite anticipate, con quello che si sa della condizione su ciascuna.

#### Scenario: assert falso solo con l'uscita anticipata
- **WHEN** un corpo esegue `n := 1` in un ciclo con `until true`, preceduto da `n := 0`, e dopo il ciclo c'e' `assert n = 0`
- **THEN** l'`assert` non e' `proved`
