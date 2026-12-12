# message-language Specification

## Purpose
Fissa la lingua dei messaggi che gli strumenti di cpl2 mostrano all'utente: compilatore,
interprete, `asm` e `runtest` scrivono in inglese, mentre il codice sorgente resta commentato in
italiano.

## Requirements

### Requirement: I messaggi degli strumenti sono in inglese

Ogni messaggio che `compiler`, `interpreter`, `asm` e `runtest` scrivono per l'utente (errori di
compilazione e a runtime, messaggi di `--jit`, testo d'uso e descrizioni delle opzioni, esito dei
test e differenze) SHALL essere in inglese. I nomi propri del linguaggio (parole riservate, nomi
dei built-in, dei parametri e dei tipi) SHALL restare quelli del linguaggio. Il testo che il
programma stesso stampa o passa a `raise`/`assert`/`pre`/`post` SHALL restare quello scritto
dall'utente.

#### Scenario: errore a runtime
- **WHEN** un programma esegue `? 1 div 0`
- **THEN** l'errore riportato e' `<modulo>:<riga>: integer division by zero`

#### Scenario: errore di tipo
- **WHEN** con `--typecheck` un programma esegue `var int i := "a"`
- **THEN** l'errore riportato e' `<modulo>:<riga>: i: value a is not compatible with type int`

#### Scenario: uso dell'interprete
- **WHEN** l'utente esegue `./interpreter --help`
- **THEN** il testo d'uso, descrizioni delle opzioni comprese, e' in inglese e comincia con `usage: interpreter`

#### Scenario: esito di runtest
- **WHEN** `runtest` termina un giro con 3 test superati e 1 fallito
- **THEN** stampa `FAILED <nome>: ...` per quello fallito, `PASSED <nome>` per gli altri e alla fine `runtest: 3 passed, 1 failed`

#### Scenario: testo dell'utente invariato
- **WHEN** un programma esegue `assert false : "conto negativo"`
- **THEN** il messaggio riportato e' `assert: conto negativo`, senza traduzione
