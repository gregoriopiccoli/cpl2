# value-text Specification

## Purpose

Definisce il metodo `Print`, che ogni valore non nil ha e che ne restituisce il testo, lo stesso di `Str` e
di `?`, senza stamparlo; quando vince un `Print` dichiarato dal programma, e che `Dict` non lo elenca.

## Requirements

### Requirement: Print restituisce il testo di un valore

`v.Print()` SHALL restituire, per ogni valore non nil, la stessa `str` di `Str(v)`, senza stampare. Vale anche per proc, func, metodi, built-in,
classi, istanze, tipi, enum e moduli. E' una func `pure`.

#### Scenario: numeri e contenitori
- **WHEN** si esegue `? (5).Print() + "!", " ", [1, 2].Print()`
- **THEN** stampa `5! [1,2]`

#### Scenario: una func e un modulo
- **WHEN** `f` e' una func e `q` un modulo importato che non dichiara `Print`
- **THEN** `f.Print() = Str(f)` e `q.Print() = Str(q)`

#### Scenario: nil
- **WHEN** `x` e' nil e si esegue `x.Print()`
- **THEN** e' un errore a runtime

### Requirement: Un Print dichiarato vince

Un nome `Print` dichiarato dal modulo, dalla classe o dall'enum SHALL avere la precedenza sul metodo comune.

#### Scenario: un modulo con la sua Print
- **WHEN** il modulo `q` dichiara `func str Print()` che restituisce `"mio"`
- **THEN** `q.Print()` e' `"mio"` e `Str(q)` e' `<module q>`

### Requirement: Print non e' elencato da Dict

`v.Dict` SHALL NOT contenere il metodo comune `Print`; SHALL contenere un `Print` dichiarato.

#### Scenario: un array
- **WHEN** si legge `[1].Dict`
- **THEN** `Print` non c'e'
