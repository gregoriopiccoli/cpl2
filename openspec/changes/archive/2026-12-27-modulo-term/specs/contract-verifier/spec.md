## ADDED Requirements

### Requirement: Le funzioni di term non cambiano il programma

Per `verify` una funzione del modulo `term` SHALL lasciare com'erano variabili dei moduli, attributi e contenitori. I risultati di `Key`, `Width`, `Height`, `MouseRow` e `MouseCol` SHALL poter essere `nil`.

#### Scenario: variabile del modulo
- **WHEN** una proc esegue `n := 1`, poi `term.Key()`, poi `assert n = 1`, con `n` variabile del modulo
- **THEN** l'`assert` e' `proved`

#### Scenario: risultato che puo' mancare
- **WHEN** una proc esegue `var str! k := term.Key(100)`
- **THEN** `type of k` e' `not proved`

### Requirement: Le condizioni delle funzioni di term

`verify` SHALL dare `pre of term.Fit`, `pre of term.Key` e `pre of term.Style` per una larghezza o un tempo negativi e per un nome di stile che non e' un solo carattere. SHALL non dare obblighi sul terminale aperto o chiuso.

#### Scenario: larghezza negativa
- **WHEN** una proc esegue `term.Fit("a", n)` con `n` un parametro `int!`
- **THEN** `pre of term.Fit` e' `refuted` con un `n` negativo
