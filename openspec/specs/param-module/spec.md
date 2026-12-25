# param-module Specification

## Purpose
Il modulo nativo `param`: gli argomenti scritti nella riga di comando dopo il nome del programma, le sue opzioni con i loro valori, il percorso dell'interprete e la cartella del programma.

## Requirements

### Requirement: Gli argomenti del programma
Dopo `import param`, `param.Args()` SHALL dare un `array[str]` nuovo con gli argomenti scritti dopo il nome del programma, nell'ordine e senza modifiche, comprese le opzioni; vuoto se non ce ne sono.

#### Scenario: argomenti e opzioni
- **WHEN** si esegue `./interpreter -c conta dati.txt -v` e `conta` stampa `param.Args()`
- **THEN** stampa `[dati.txt,-v]`

#### Scenario: nessun argomento
- **WHEN** si esegue `./interpreter conta` e `conta` stampa `param.Args().Len`
- **THEN** stampa `0`

### Requirement: Param e Count numerano come il vecchio cpl
`param.Param(n, full)` SHALL dare l'interprete per `0`, il programma com'e' scritto nella riga per `1`, e da `2` gli argomenti; `nil` se `n` non c'e'. `param.Count(full)` SHALL dare quanti sono, programma compreso e interprete escluso. Con `full` falso, il default, gli argomenti che cominciano con `-` SHALL essere saltati.

#### Scenario: senza le opzioni
- **WHEN** si esegue `./interpreter conta dati.txt -v altro` e il programma stampa `param.Count(), " ", param.Param(1), " ", param.Param(2), " ", param.Param(3), " ", param.Param(9)`
- **THEN** stampa `3 conta dati.txt altro nil`

#### Scenario: con le opzioni
- **WHEN** nella stessa esecuzione stampa `param.Count(true), " ", param.Param(3, true)`
- **THEN** stampa `4 -v`

### Requirement: Opt dice se c'e' un'opzione
`param.Opt(name)` SHALL essere vero se un argomento e' uguale a `name`; se `name` non comincia con `-`, se e' uguale a `-name` o `--name`. Un nome vuoto SHALL essere l'errore `Opt: name cannot be empty`.

#### Scenario: opzioni presenti e assenti
- **WHEN** si esegue `./interpreter conta -v --tutto` e il programma stampa `param.Opt("v"), " ", param.Opt("-v"), " ", param.Opt("tutto"), " ", param.Opt("x")`
- **THEN** stampa `true true true false`

### Requirement: Val da' il valore di un'opzione
`param.Val(name)` SHALL dare il testo dopo `=` nell'argomento `-name=...`, `""` per `-name` da solo e, se nessuno dei due c'e', il testo attaccato al nome (`-n5`); `nil` se l'opzione manca. Il trattino in `name` si puo' omettere, come in `Opt`, anche per la forma `--name`. Un nome vuoto SHALL essere l'errore `Val: name cannot be empty`.

#### Scenario: le forme
- **WHEN** si esegue `./interpreter conta -output=x -o=y -n5 -v` e il programma stampa `param.Val("o"), "|", param.Val("n"), "|", param.Val("v"), "|", param.Val("z")`
- **THEN** stampa `y|5||nil`

### Requirement: I percorsi dell'interprete e del programma
`param.RunningProgram()` SHALL dare il percorso assoluto dell'interprete in esecuzione. `param.WorkingPath()` SHALL dare la directory assoluta del programma principale con la barra finale, o quella corrente in una sessione senza programma.

#### Scenario: directory del programma
- **WHEN** da un'altra directory si esegue il programma `/tmp/prova/p.pcd`
- **THEN** `param.WorkingPath()` e' `/tmp/prova/`

### Requirement: Le funzioni di param sono pure
Le funzioni di `param` SHALL poter essere chiamate in un contesto puro.

#### Scenario: in una func pura
- **WHEN** una func `pure` contiene `result := param.Opt("v")`
- **THEN** la chiamata non e' un errore
