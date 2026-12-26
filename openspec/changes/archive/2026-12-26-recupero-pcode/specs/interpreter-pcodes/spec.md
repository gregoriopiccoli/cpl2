## ADDED Requirements

### Requirement: Un codice libero non si carica
Un `.pcd` che contiene un codice non assegnato a nessun pcode SHALL NOT essere eseguito: l'interprete SHALL scrivere su stderr `<file>: unknown pcode <n>: recompile the source` e terminare con codice 1; `verify` SHALL rifiutarlo.

#### Scenario: la vecchia divisione
- **WHEN** si esegue un `.pcd` di prima della change divisione-float, che contiene il codice 4
- **THEN** su stderr compare `unknown pcode 4: recompile the source` e non si esegue niente

## MODIFIED Requirements

### Requirement: Aritmetica fra float

L'interprete SHALL eseguire `PLUS`, `MINUS`, `MULT` e `FDIV` quando entrambi gli operandi sono
float, sostituendo i due operandi in cima allo stack con un nuovo float che vale la somma, la
differenza, il prodotto o il quoziente in precisione doppia. La profondità dello stack SHALL
diminuire di 1 e gli operandi SHALL restare invariati.

#### Scenario: Somma di due float

- **WHEN** viene eseguito il programma `? 1.5 + 1.5`
- **THEN** l'output è `3.0`

#### Scenario: Differenza, prodotto e quoziente

- **WHEN** viene eseguito il programma `? 2.5 - 0.5` seguito da `? 1.5 * 2.0` e da `? 1.0 / 4.0`
- **THEN** l'output è `2.0` seguito da `3.0` e da `0.25`

#### Scenario: Risultato in precisione doppia

- **WHEN** viene eseguito il programma `? 0.1 + 0.2`
- **THEN** l'output è `0.30000000000000004`

#### Scenario: Il risultato è un float

- **WHEN** viene eseguito il programma `? (1.5 + 1.5 is float)`
- **THEN** l'output è `true`

#### Scenario: Gli operandi non cambiano

- **WHEN** viene eseguito il programma `var float a:=1.5` seguito da `? a + a`, `? a * a` e `? a`
- **THEN** l'output è `3.0` seguito da `2.25` e da `1.5`

#### Scenario: La costante non cambia fra un giro e l'altro

- **WHEN** un ciclo esegue tre volte `? 0.5 + 0.25`
- **THEN** l'output è `0.75` per tutte e tre le iterazioni

### Requirement: Promozione a float negli operandi misti

Quando uno degli operandi di `PLUS`, `MINUS`, `MULT`, `FDIV`, `EQ`, `LT`, `LE`, `GE`, `GT` o `NE`
è un float e l'altro è un intero, in qualunque ordine, l'intero SHALL essere convertito in float
e l'operazione SHALL essere eseguita come fra due float: l'aritmetica produce un float, i
confronti `true`/`false`.

#### Scenario: Intero a sinistra e a destra

- **WHEN** viene eseguito il programma `? 1 + 0.5` seguito da `? 0.5 + 1`
- **THEN** l'output è `1.5` seguito da `1.5`

#### Scenario: Il risultato misto è un float anche quando è intero

- **WHEN** viene eseguito il programma `? 2 * 1.5` seguito da `? (2 * 1.5 is float)`
- **THEN** l'output è `3.0` seguito da `true`

#### Scenario: Divisione mista

- **WHEN** viene eseguito il programma `? 1 / 2.0` seguito da `? 3.0 / 2`
- **THEN** l'output è `0.5` seguito da `1.5`

#### Scenario: Confronti misti

- **WHEN** viene eseguito il programma `? 1 < 1.5`, `? 2.5 > 3`, `? 1 = 1.0` e `? 1.0 <> 1`
- **THEN** l'output è `true`, `false`, `true` e `false`

### Requirement: Le operazioni fra interi non cambiano

Quando entrambi gli operandi sono interi, `PLUS`, `MINUS`, `MULT`, `MOD` e `IDIV` SHALL produrre un intero.

#### Scenario: Divisione fra interi

- **WHEN** viene eseguito il programma `? 7 div 2` seguito da `? (7 div 2 is int)`
- **THEN** l'output è `3` seguito da `true`

#### Scenario: Somma fra interi

- **WHEN** viene eseguito il programma `? 1 + 2` seguito da `? (1 + 2 is float)`
- **THEN** l'output è `3` seguito da `false`

### Requirement: Float con un operando non numerico

L'esecuzione di `PLUS`, `MINUS`, `MULT`, `FDIV`, `EQ`, `LT`, `LE`, `GE`, `GT` o `NE` con un
operando float e l'altro che non è né un intero né un float (stringa, bool, nil, array, dict,
tuple, tipo, procedura, modulo) SHALL interrompere il programma con un errore di runtime, senza
produrre un valore. Fa eccezione `nil` come operando di `EQ` o `NE`: il confronto con `nil` è
sempre definito e vale `false` per `=` e `true` per `<>`.

#### Scenario: Float più stringa

- **WHEN** viene eseguito il programma `? 1.5 + 'a'`
- **THEN** l'esecuzione termina con un errore di runtime e non stampa alcun valore per quella
  riga

#### Scenario: Stringa confrontata con un float

- **WHEN** viene eseguito il programma `? 'a' < 1.5`
- **THEN** l'esecuzione termina con un errore di runtime e non stampa alcun valore per quella
  riga

#### Scenario: Float uguale a nil

- **WHEN** viene eseguito il programma `? 1.5 = nil` seguito da `? 1.5 <> nil`
- **THEN** l'output è `false` seguito da `true`, senza errori

#### Scenario: Float minore di nil

- **WHEN** viene eseguito il programma `? 1.5 < nil`
- **THEN** l'esecuzione termina con l'errore `the right operand of < is nil` e non stampa alcun
  valore per quella riga

### Requirement: Divisione intera per zero

Quando entrambi gli operandi sono interi e il divisore e' `0`, `FDIV` (`/`), `IDIV` (`div`) e
`MOD` (`mod`) SHALL interrompere il programma con l'errore runtime `integer division by zero`,
riportato su stderr come `<modulo>:<riga>: integer division by zero` con codice di uscita 1.
Con un operando float la divisione SHALL restare quella IEEE.

#### Scenario: barra fra interi
- **WHEN** il programma `p` esegue `? 1` e alla riga 2 `? 1 / 0`
- **THEN** l'output e' `1`, su stderr compare `p:2: integer division by zero` e il codice di uscita e' 1

#### Scenario: div e mod
- **WHEN** il programma esegue `var int z := 0` e poi `? 7 div z`, oppure `? 7 mod z`
- **THEN** l'esecuzione fallisce con `integer division by zero`

#### Scenario: divisore float
- **WHEN** il programma esegue `? 1 / 0.0`
- **THEN** stampa `inf` senza errori

### Requirement: La barra fra interi da' un float
`a / b` SHALL compilarsi in `FDIV`, che fra due `int` da' il quoziente reale come `float`, anche quando e' intero, e con gli altri operandi converte l'eventuale `int` in `float`.

#### Scenario: quoziente
- **WHEN** si esegue `? 7 / 2, " ", 6 / 2, " ", 7 div 2`
- **THEN** stampa `3.5 3.0 3`

#### Scenario: assegnato a un int
- **WHEN** si esegue con `-c` `var int x := 7 / 2`
- **THEN** e' l'errore `x: value 3.5 is not compatible with type int`

## REMOVED Requirements

### Requirement: Il p-code di prima divide fra interi
**Reason**: il pcode `DIV` non esiste piu'.
**Migration**: ricompilare il sorgente; `--jit` non lo fa da solo, perche' la versione del p-code non cambia.
