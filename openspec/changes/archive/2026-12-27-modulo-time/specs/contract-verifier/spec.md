## ADDED Requirements

### Requirement: Le attese con un Timer eseguono codice

Se il programma o un modulo letto usa `time.Timer`, `verify` SHALL trattare `time.Sleep` e `term.Key` come codice sconosciuto. Altrimenti SHALL considerarle senza effetti.

#### Scenario: con un timer
- **WHEN** l'osservatore di un timer modifica la variabile `n` del modulo, e il programma esegue `n := 1`, `time.Sleep(500)`, `assert n = 1`
- **THEN** l'`assert` non e' `proved`

#### Scenario: senza timer
- **WHEN** nessun modulo usa `time.Timer` e il programma esegue `n := 1`, `time.Sleep(500)`, `assert n = 1`
- **THEN** l'`assert` e' `proved`

### Requirement: La condizione di Sleep e di Timer

`verify` SHALL dare l'obbligo `pre of time.Sleep` sul tempo non negativo, e lo stesso controllo su `interval` alla creazione di un `time.Timer`.

#### Scenario: tempo negativo
- **WHEN** il programma esegue `time.Sleep(-1)`
- **THEN** l'esito e' `pre of time.Sleep refuted`
