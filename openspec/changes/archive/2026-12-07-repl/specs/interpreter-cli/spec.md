# Spec Delta

## MODIFIED Requirements

### Requirement: Senza un solo percorso l'interprete non esegue niente
Senza percorsi (salvo con l'opzione interattiva), con piu' di un percorso, o con l'opzione di
misura senza percorsi, l'interprete SHALL produrre le istruzioni d'uso su stderr e terminare con codice di uscita 1, senza eseguire
ne' misurare alcun programma, a meno che sia presente l'opzione di help: in quel caso vale il
requisito sull'opzione di help.

#### Scenario: solo un'opzione
- **WHEN** l'utente esegue `./interpreter -c`
- **THEN** l'interprete stampa le istruzioni d'uso su stderr, non esegue nessun programma e termina con codice di uscita 1

#### Scenario: help con due percorsi
- **WHEN** l'utente esegue `./interpreter -h primo.pcd fib.pcd`
- **THEN** l'interprete stampa le istruzioni d'uso su stdout e termina con codice di uscita 0, senza eseguire nessun programma

#### Scenario: interattivo senza percorso
- **WHEN** l'utente esegue `./interpreter -i` con lo standard input vuoto
- **THEN** l'interprete non stampa le istruzioni d'uso e termina con codice di uscita 0

## ADDED Requirements

### Requirement: Opzione interattiva `--interactive` e `-i`

L'interprete SHALL riconoscere l'opzione interattiva con le grafie `--interactive` e `-i`, in
qualunque posizione della command line, senza valore. Con l'opzione e nessun percorso SHALL aprire
la sessione interattiva; con l'opzione e un percorso SHALL eseguire il programma e poi aprire la
sessione nel suo modulo. Le istruzioni d'uso SHALL elencare l'opzione.

#### Scenario: uso
- **WHEN** l'utente esegue `./interpreter --help`
- **THEN** le istruzioni d'uso riportano l'opzione con le grafie `--interactive` e `-i`

### Requirement: L'opzione interattiva con le altre opzioni

L'opzione interattiva SHALL combinarsi con `--typecheck`/`-c`, `--jit` e `--gc`. Con
`--bench`/`-b` SHALL essere un errore di command line, `-i and -b cannot be combined`, seguito dalle
istruzioni d'uso su stderr e dal codice di uscita 1.

#### Scenario: con il check di tipo
- **WHEN** lo standard input di `./interpreter -i -c` contiene `var int n := "a"`
- **THEN** su stderr compare l'errore del check di tipo e la sessione continua

#### Scenario: con la misura
- **WHEN** l'utente esegue `./interpreter -i -b fib.pcd`
- **THEN** su stderr compare `-i and -b cannot be combined` seguito dalle istruzioni d'uso, nulla viene eseguito e il codice di uscita e' 1

