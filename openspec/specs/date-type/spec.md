# date-type Specification

## Purpose

Definisce il tipo di base `date` di cpl2: il letterale `#...#`, la rappresentazione e la stampa del valore, i confronti fra date e le operazioni che restano rifiutate.

## Requirements

### Requirement: Letterale data `#...#` in quattro forme

Il compilatore SHALL riconoscere come costante data un letterale compreso fra un `#` iniziale e un `#` finale obbligatorio. Il contenuto SHALL essere una delle quattro forme a larghezza fissa `YYYYMMDD`, `YYYY-MM-DD`, `YYYY/MM/DD`, `YYYY.MM.DD`, con anno di quattro cifre e mese e giorno di due, e con un solo separatore uniforme. Il p-code emesso SHALL essere `DATE_CONST` con le otto cifre canoniche, senza separatori e senza `#`.

#### Scenario: Letterale valido

- **WHEN** viene compilato `var date d := #20261011#`
- **THEN** la compilazione riesce e il p-code contiene `DATE_CONST 20261011`

#### Scenario: Le tre forme con separatore

- **WHEN** vengono compilati `? #2026-10-11#`, `? #2026/10/11#` e `? #2026.10.11#`
- **THEN** la compilazione riesce e ciascuna produce `DATE_CONST 20261011`

#### Scenario: `#` finale mancante

- **WHEN** viene compilato `? #20261011` (senza `#` di chiusura)
- **THEN** il compilatore segnala un errore sulla costante data e il codice di uscita non e' 0

#### Scenario: Separatore misto

- **WHEN** viene compilato `? #2026-10/11#`
- **THEN** il compilatore segnala un errore sulla costante data e il codice di uscita non e' 0

#### Scenario: Numero di cifre sbagliato

- **WHEN** viene compilato `? #2026101#` (sette cifre) o `? #202610110#` (nove cifre)
- **THEN** il compilatore segnala un errore sulla costante data e il codice di uscita non e' 0

### Requirement: Validazione di calendario del letterale data

Un letterale data SHALL essere rifiutato dal compilatore se il mese e' fuori da 1-12 o se il giorno non esiste in quel mese. Il 29 febbraio SHALL essere accettato negli anni bisestili (regola gregoriana: multipli di 4, esclusi i multipli di 100 non multipli di 400) e rifiutato negli altri. La diagnostica SHALL andare su stderr con il percorso del sorgente come prefisso e SHALL contare nel codice di uscita del compilatore.

#### Scenario: Data di calendario non valida

- **WHEN** viene compilato `? #20261301#` (mese 13) o `? #20230229#` (29 febbraio di un anno non bisestile)
- **THEN** il compilatore segnala un errore sulla costante data e il codice di uscita non e' 0

#### Scenario: Anno bisestile

- **WHEN** viene compilato `? #20240229#`
- **THEN** la compilazione riesce

### Requirement: Rappresentazione stampabile di una data

La stampa di un valore `date` SHALL essere la forma ISO `YYYY-MM-DD`, con anno a quattro cifre, mese e giorno a due cifre e zeri di riempimento: `#20261011#` stampa `2026-10-11`, `#00010101#` stampa `0001-01-01`. La costante SHALL restare invariata a ogni esecuzione dello stesso p-code.

#### Scenario: Stampa di un letterale

- **WHEN** viene eseguito `? #20261011#`
- **THEN** l'output e' `2026-10-11`

#### Scenario: Zeri di riempimento

- **WHEN** viene eseguito `? #00010101#` e poi `? #20260105#`
- **THEN** l'output e' `0001-01-01` seguito da `2026-01-05`

#### Scenario: Variabile date

- **WHEN** viene eseguito `var date d1 := #20261011#` seguito da `? d1`
- **THEN** l'output e' `2026-10-11`

#### Scenario: La costante non cambia fra un giro e l'altro

- **WHEN** un ciclo esegue tre volte `? #20261011#`
- **THEN** l'output e' `2026-10-11` per tutte e tre le iterazioni

### Requirement: Confronti fra date

Due valori `date` SHALL potersi confrontare con `=`, `<>`, `<`, `<=`, `>` e `>=`. L'ordine SHALL essere per anno, poi mese, poi giorno (ordine cronologico). Il risultato SHALL essere un `bool` usabile come ogni altra espressione. Il confronto SHALL NOT richiedere `--typecheck`.

#### Scenario: Uguaglianza e disuguaglianza

- **WHEN** viene eseguito `? (#20261011# = #20261011#)`, `? (#20261011# <> #20261012#)` e `? (#20261011# = #20251011#)`
- **THEN** l'output e' `true`, `true`, `false`

#### Scenario: Ordine cronologico

- **WHEN** viene eseguito `? (#20260111# < #20260211#)`, `? (#20261011# > #20251011#)`, `? (#20261011# <= #20261011#)` e `? (#20261011# >= #20261012#)`
- **THEN** l'output e' `true`, `true`, `true`, `false`

#### Scenario: Variabili date

- **WHEN** vengono dichiarate `var date a := #20240229#` e `var date b := #20240301#` e viene eseguito `? a < b`
- **THEN** l'output e' `true`

#### Scenario: Confronto in una condizione

- **WHEN** `var date d := #20261011#` e un `if d = #20261011#` stampa `si`, con un `else` che stampa `no`
- **THEN** l'output e' `si`

### Requirement: Un confronto con un operando non data e' un errore

Un operatore di confronto applicato a una data e a un valore che non e' una data ne' un
`datetime` SHALL interrompere il programma con un errore di runtime, senza produrre un valore
booleano. Con un `datetime` la data vale la sua mezzanotte. Fa eccezione `nil` (vedi
`comparison-operators`): `=` e `<>` con `nil` a destra SHALL valere `false` e `true`, gli altri
confronti con `nil` a destra SHALL fallire con `the right operand of <op> is nil`.

#### Scenario: Confronto con nil

- **WHEN** viene eseguito `? (#20261011# = nil), " ", (#20261011# <> nil)` e poi `? (#20261011# < nil)`
- **THEN** l'output e' `false true` e poi l'esecuzione fallisce con `the right operand of < is nil`

#### Scenario: Data a sinistra

- **WHEN** viene eseguito `? (#20261011# = 20261011)`
- **THEN** l'esecuzione fallisce con un errore di runtime e non stampa un valore per quella riga

#### Scenario: Data a destra

- **WHEN** viene eseguito `? (20261011 = #20261011#)`
- **THEN** l'esecuzione fallisce con un errore di runtime e non stampa un valore per quella riga

### Requirement: Aritmetica e altri operatori restano rifiutati

Somma, sottrazione, moltiplicazione, divisione, modulo, divisione intera, meno unario e `not` su una data SHALL interrompere il programma con un errore di runtime, come per gli altri tipi che non li implementano.

#### Scenario: Somma di date

- **WHEN** viene eseguito `? #20261011# + #20261012#`
- **THEN** l'esecuzione fallisce con un errore di runtime

#### Scenario: Meno unario e not

- **WHEN** viene eseguito `? -#20261011#` e poi `? not #20261011#`
- **THEN** l'esecuzione fallisce con un errore di runtime senza stampare un valore
