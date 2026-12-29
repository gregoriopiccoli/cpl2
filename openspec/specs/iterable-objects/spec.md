# iterable-objects Specification

## Purpose
L'interfaccia predefinita `Iterable[T]`: come deve essere fatta una classe per usarla in un `for each`, quali valori nativi le appartengono e che cosa succede quando un ciclo
si interrompe o si chiude prima.

## Requirements

### Requirement: L'interfaccia Iterable

`Iterable[T]` SHALL essere un'interfaccia predefinita con `func T Next()`, `func bool Eof()` e `proc Close()`. Un nome `Iterable` dichiarato dal programma SHALL vincere.

#### Scenario: una classe che la dichiara
- **WHEN** `class Conta <Iterable[int]>` ha `Next`, `Eof` e `Close`
- **THEN** la dichiarazione riesce e `is(Conta(), Iterable[int])` e' `true`

#### Scenario: manca Close
- **WHEN** una classe del modulo `m` dichiara `<Iterable[int]>` senza `Close`
- **THEN** la dichiarazione e' l'errore che nomina `Close`

### Requirement: for each su un'istanza Iterable

`for each`, comprehension e quantificatori SHALL accettare un'istanza di una classe che dichiara `Iterable`, chiamando a ogni giro `Eof()` e, se e' falso, `Next()`.

#### Scenario: un ciclo
- **WHEN** `Conta` da' `1`, `2`, `3` e si esegue `? [x * 2 for each int! x in Conta()]`
- **THEN** stampa `[2,4,6]`

#### Scenario: senza dichiararla
- **WHEN** una classe ha `Next` ed `Eof` ma non dichiara `Iterable`
- **THEN** il ciclo e' l'errore `for each on a non-iterable value`

#### Scenario: due variabili
- **WHEN** si esegue `for each int! x, any k in Conta()`
- **THEN** e' un errore: non c'e' una chiave

### Requirement: Un ciclo interrotto si riprende

Il ciclo SHALL NOT riportare l'oggetto all'inizio ne' chiamare `Close`, nemmeno quando esce prima della fine: un ciclo seguente SHALL proseguire da dove l'oggetto e' arrivato.

#### Scenario: due cicli
- **WHEN** `c` da' `1`, `2`, `3`, un primo ciclo esce con `until x = 1` e un secondo scorre `c`
- **THEN** il secondo riceve `2` e `3`

### Requirement: Close nel corpo del ciclo

`Close()` chiamata nel corpo di un `for each` sull'oggetto che si scorre SHALL far finire il ciclo dopo quel giro, senza errori, per file, pipe e generatori, e per ogni classe il cui `Eof()` e' `true` dopo `Close()`.

#### Scenario: un file
- **WHEN** un file ha tre righe e il corpo del `for each` lo chiude alla prima
- **THEN** il corpo gira una volta sola e il programma prosegue dopo il ciclo

### Requirement: Valori nativi Iterable

Un `generator[T]` SHALL appartenere a `Iterable[T]`, e un `File`, un `MemFile` e un `Pipe` a `Iterable[str]`, in `is`, nei parametri e nell'inferenza dei tipi.

#### Scenario: una proc per tutti
- **WHEN** `proc stampa(Iterable[str]! r)` riceve un file aperto in lettura, un generatore di stringhe e un'istanza di una classe `<Iterable[str]>`
- **THEN** le accetta tutte con `-c`

#### Scenario: un altro tipo
- **WHEN** si esegue `is(g, Iterable[str])` con `g` un generatore di `int`
- **THEN** il risultato e' `false`
