# Spec Delta

## MODIFIED Requirements

### Requirement: Il nome di modulo del programma principale
Il programma principale SHALL avere come nome di modulo il nome di base del percorso caricato
senza l'estensione, cioe' senza la parte dall'ultimo punto in poi; senza punto, il nome di base
intero. Il nome SHALL comparire nei messaggi d'errore runtime e nella stampa di `thismodule`.

#### Scenario: nome da un percorso con estensione
- **WHEN** l'utente esegue `./interpreter dir/prog.pcd` e il programma esegue `? thismodule`
- **THEN** stampa `<module prog>`

#### Scenario: nome da un'estensione corta
- **WHEN** l'utente esegue `./interpreter -c pp.pc` e il programma assegna `"a"` a un `var int i` alla riga 2
- **THEN** su stderr compare `pp:2: i: value a is not compatible with type int`

### Requirement: I messaggi sulle opzioni dell'interprete sono in inglese
Un errore nella riga di comando dell'interprete SHALL essere segnalato su stderr, prima delle
istruzioni d'uso, con uno dei messaggi `unknown option: <opzione>`,
`option <opzione> requires a value`, `option <opzione> does not take a value: <value>`, gli stessi
del compilatore. Le istruzioni d'uso e gli altri messaggi dell'interprete non cambiano.

#### Scenario: opzione sconosciuta
- **WHEN** l'utente esegue `./interpreter -z fib.pcd`
- **THEN** su stderr compare `unknown option: -z` seguito dalle istruzioni d'uso, e il codice di uscita e' 1

#### Scenario: valore non accettato
- **WHEN** l'utente esegue `./interpreter -c=on fib.pcd`
- **THEN** su stderr compare `option -c does not take a value: on` e il codice di uscita e' 1
