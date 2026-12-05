# time-module Specification

## Purpose

Definisce il modulo nativo `time`, che fornisce la data corrente e un contatore di millisecondi
per misurare i tempi di esecuzione.

## Requirements

### Requirement: time non è una parola riservata

`time` SHALL essere un identificatore normale, usabile come nome di modulo in `import time` e in
`time.<nome>`. Il tipo orario, non implementato, SHALL usare la parola riservata `clocktime`.

#### Scenario: import time compila
- **WHEN** il compilatore riceve un sorgente con `import time` e `? time.Date()`
- **THEN** compila senza errori di sintassi

#### Scenario: clocktime è riservata
- **WHEN** il compilatore riceve `var int clocktime`
- **THEN** segnala un errore di sintassi

### Requirement: Date restituisce la data corrente

`time.Date(not bool utc:=false)` SHALL restituire un valore `date` con la data corrente: quella
del fuso orario locale del processo quando `utc` è `false`, quella UTC quando `utc` è `true`.

#### Scenario: data locale
- **WHEN** il programma esegue `import time` e poi `? (time.Date() is date)`
- **THEN** stampa `true`, e la data è quella che `date +%Y-%m-%d` dà nello stesso momento

#### Scenario: data UTC
- **WHEN** il programma esegue `import time` e poi `? time.Date(utc:=true)`
- **THEN** stampa la data che `date -u +%Y-%m-%d` dà nello stesso momento

#### Scenario: utc non può essere nil
- **WHEN** il programma esegue `import time` e poi `time.Date(nil)`
- **THEN** l'esecuzione fallisce con `Date: utc: il valore nil non e' compatibile con il tipo not bool`

#### Scenario: firma
- **WHEN** il programma esegue `import time` e poi `? time.Date`
- **THEN** stampa `<func date time.Date(not bool utc:=false) -- built-in>`

### Requirement: Milliseconds misura il tempo trascorso

`time.Milliseconds()` SHALL restituire un `int`: i millisecondi trascorsi da un istante fisso
vicino all'avvio del processo, misurati con un orologio monotono, che non arretra quando cambia
l'ora di sistema. Due chiamate successive SHALL dare valori non decrescenti.

#### Scenario: valori non decrescenti
- **WHEN** il programma esegue `import time`, `var int a := time.Milliseconds()`,
  `var int b := time.Milliseconds()` e `? (b >= a)`
- **THEN** stampa `true`

#### Scenario: misura di un'attesa
- **WHEN** il programma legge `time.Milliseconds()` prima e dopo un ciclo che dura circa un
  secondo e stampa la differenza
- **THEN** la differenza è vicina a `1000`

#### Scenario: firma
- **WHEN** il programma esegue `import time` e poi `? time.Milliseconds`
- **THEN** stampa `<func int time.Milliseconds() -- built-in>`
