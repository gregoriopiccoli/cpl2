# integer-width Specification

## Purpose
Definisce l'intero di cpl2: un solo tipo `int`, con segno a 64 bit, i suoi letterali, il
comportamento fuori intervallo, i parametri interi dei built-in e la conversione verso float.

## Requirements

### Requirement: int è a 64 bit
Un `int` SHALL contenere ogni intero da `-9223372036854775808` a `9223372036854775807`, e le
operazioni fra interi SHALL dare il risultato esatto quando sta in questo intervallo.

#### Scenario: oltre i 32 bit
- **WHEN** un programma esegue `? 2147483647 + 1`, `? 4294967296 * 2147483647` e `? -2147483647 - 2`
- **THEN** stampa `2147483648`, `9223372032559808512` e `-2147483649`

#### Scenario: gli estremi
- **WHEN** un programma esegue `? 9223372036854775807` e `? -9223372036854775807 - 1`
- **THEN** stampa `9223372036854775807` e `-9223372036854775808`

### Requirement: Il giro a 64 bit è definito
Finché il trabocco non è un errore (change `interi-senza-trabocco`), un risultato fuori intervallo
SHALL fare il giro modulo 2^64, calcolato senza comportamento indefinito in C++.

#### Scenario: massimo più uno
- **WHEN** un programma esegue `var int x := 9223372036854775807` e `? x + 1`
- **THEN** stampa `-9223372036854775808`

### Requirement: I letterali interi sono a 64 bit
Un letterale intero fino a `9223372036854775807` SHALL compilare e caricarsi con il suo valore
esatto; `INT_CONST` si legge con `strtoll`.

#### Scenario: letterale oltre i 32 bit
- **WHEN** un programma esegue `var int x := 5000000000` e `? x`
- **THEN** stampa `5000000000`

### Requirement: I built-in ricevono interi a 64 bit
I parametri `int` dei built-in e dei metodi built-in SHALL ricevere il valore a 64 bit, e ogni
built-in SHALL controllare gli intervalli che gli servono con i propri messaggi, senza troncare a
32 bit.

#### Scenario: Chr
- **WHEN** un programma esegue `? Chr(4294967361)` in un `try`
- **THEN** il `catch` riceve `Chr: invalid code: 4294967361` (non la `A` del valore troncato)

#### Scenario: AddDays
- **WHEN** un programma esegue `? #2026-01-01#.AddDays(9223372036854775807)` in un `try`
- **THEN** il `catch` riceve `AddDays: date out of range 0000-9999`

#### Scenario: Left
- **WHEN** un programma esegue `? "abc".Left(4294967296)`
- **THEN** stampa `abc`

#### Scenario: indice
- **WHEN** un programma esegue `var array[int] a := [1]` e `? a[4294967296]` in un `try`
- **THEN** il `catch` riceve `array: index 4294967296 out of range`

### Requirement: Con un float l'intero diventa double
In un'operazione con un float l'intero SHALL convertirsi in `double`, con l'arrotondamento del
`double` oltre 2^53.

#### Scenario: oltre 2^53
- **WHEN** un programma esegue `? 9007199254740993 * 1.0`
- **THEN** stampa `9007199254740992.0`

### Requirement: Il costo degli interi a 64 bit
`sizeof(intObj)` e le istruzioni eseguite (`Ir` di callgrind) per `fib(22)` SHALL essere misurati
prima e dopo, e le differenze SHALL essere riportate in `AGENTS.md`.

#### Scenario: misure
- **WHEN** si misurano `sizeof(intObj)` e `fib(22)` prima e dopo la change
- **THEN** le due differenze sono annotate in `AGENTS.md`
