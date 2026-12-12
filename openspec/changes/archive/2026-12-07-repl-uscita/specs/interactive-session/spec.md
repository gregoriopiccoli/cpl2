# Spec Delta

## MODIFIED Requirements

### Requirement: Fine della sessione

La sessione SHALL terminare con codice di uscita 0 alla fine dello standard input o con il comando
`:quit`. Un pezzo ancora incompleto alla fine dell'input SHALL essere compilato come tale, cosi' che
il suo errore venga stampato su stderr, e la sessione SHALL terminare con codice 0.

#### Scenario: blocco non chiuso alla fine
- **WHEN** lo standard input contiene solo `if true`
- **THEN** su stderr compare l'errore di sintassi con la nota `'if' opened here has no matching 'end'` e il codice di uscita e' 0

#### Scenario: quit
- **WHEN** lo standard input contiene `? 1`, `:quit` e `? 2`
- **THEN** lo standard output e' `1` e il codice di uscita e' 0

## ADDED Requirements

### Requirement: I comandi della sessione

Una riga letta a pezzo vuoto il cui primo carattere diverso da spazio o tabulazione e' `:` SHALL
essere un comando della sessione e SHALL NOT essere compilata. `:quit`, con spazi o tabulazioni
prima o dopo, SHALL chiudere la sessione. Ogni altro comando SHALL stampare su stderr
`unknown session command: <comando>` (il comando senza gli spazi ai lati) e la sessione SHALL
continuare. Una riga che continua un pezzo SHALL andare al compilatore anche se inizia con `:`.

#### Scenario: comando sconosciuto
- **WHEN** lo standard input contiene `:help` e `? 1`
- **THEN** su stderr compare `unknown session command: :help`, lo standard output e' `1` e il codice di uscita e' 0

#### Scenario: due punti dentro un pezzo
- **WHEN** lo standard input contiene `var any d := {"a"`, `: 1}` e `? d["a"]`
- **THEN** lo standard output e' `1` e stderr e' vuoto

### Requirement: Ctrl-C nella sessione

Su Linux e macOS, un'interruzione (SIGINT, Ctrl-C) ricevuta mentre la sessione aspetta una riga o
mentre compila un pezzo SHALL scartare il pezzo e SHALL tornare al prompt `cpl2> ` senza stampare
errori; lo stato del modulo SHALL restare. Un'interruzione ricevuta mentre un pezzo e' in esecuzione
SHALL rimuovere la directory temporanea della sessione e SHALL terminare l'interprete con codice di
uscita 130. Su Windows ogni interruzione SHALL rimuovere la directory temporanea e terminare con 130.

#### Scenario: pezzo in esecuzione
- **WHEN** lo standard input contiene `while true` e `end`, e dopo un secondo l'interprete riceve SIGINT
- **THEN** il codice di uscita e' 130 e nella directory temporanea non resta la directory della sessione

#### Scenario: al prompt
- **WHEN** su un terminale l'utente scrive `var int x := 5`, poi `if x > 0`, preme Ctrl-C al prompt `...> ` e scrive `? x`
- **THEN** compare di nuovo il prompt `cpl2> ` e poi lo standard output contiene `5`

### Requirement: Il benvenuto su un terminale

Quando lo standard input e' un terminale la sessione SHALL stampare all'avvio, su stderr, la riga
`cpl2 interactive session: type :quit or Ctrl-D to exit` (`Ctrl-Z` al posto di `Ctrl-D` su
Windows). Quando lo standard input non e' un terminale SHALL NOT stamparla.

#### Scenario: input da file
- **WHEN** l'utente esegue `./interpreter -i < script.cpl`
- **THEN** stderr non contiene `interactive session`
