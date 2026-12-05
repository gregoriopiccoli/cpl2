## MODIFIED Requirements

### Requirement: Derivazione del percorso da caricare
Il percorso caricato SHALL essere derivato dal nome di base del solo percorso indicato: se il
nome di base non contiene alcun punto, ad esso SHALL essere accodato `.pcd`; se ne contiene
uno, il percorso indicato SHALL essere usato invariato.

#### Scenario: Nome senza estensione
- **WHEN** l'utente esegue `./interpreter fib` e il file `fib.pcd` esiste
- **THEN** l'interprete carica ed esegue `fib.pcd`

#### Scenario: Nome gia' con estensione
- **WHEN** l'utente esegue `./interpreter fib.pcd`
- **THEN** l'interprete usa il percorso `fib.pcd` come indicato, senza appendere nulla

#### Scenario: Estensione diversa da `.pcd`
- **WHEN** l'utente esegue `./interpreter fib.cpl`
- **THEN** l'interprete tenta di caricare `fib.cpl` e segnala che il file non e' un p-code compilato, senza cercare `fib.pcd` al suo posto

#### Scenario: Punto nella directory e non nel nome di base
- **WHEN** l'utente esegue `./interpreter dir.d/x`
- **THEN** l'interprete carica `dir.d/x.pcd`, considerando il punto della directory come parte della directory

#### Scenario: File in una sottodirectory
- **WHEN** l'utente esegue `./interpreter test/simple_class` e `test/simple_class.pcd` esiste
- **THEN** l'interprete carica ed esegue `test/simple_class.pcd`

#### Scenario: Nome senza estensione per file accanto al sorgente
- **WHEN** l'utente esegue `./interpreter q` e il file `q.pcd` esiste nella directory corrente
- **THEN** l'interprete lo carica ed esegue correttamente

#### Scenario: estensione qualunque usata invariata
- **WHEN** l'utente esegue `./interpreter y.txt` e `y.txt` non esiste
- **THEN** su stderr compare `cannot open p-code file: y.txt`, senza cercare `y.pcd`, e il codice di uscita e' 1

#### Scenario: nome di base corto con estensione
- **WHEN** l'utente esegue `./interpreter x.pc` e `x.pc` contiene un p-code valido
- **THEN** l'interprete carica ed esegue `x.pc`

#### Scenario: file con il nome di un modulo nativo
- **WHEN** l'utente esegue `./interpreter time.pcd` e `time.pcd` e' un programma che stampa `sono il file`
- **THEN** l'interprete esegue il file e stampa `sono il file`, invece di caricare il modulo nativo `time`

## ADDED Requirements

### Requirement: Il nome di modulo del programma principale
Il programma principale SHALL avere come nome di modulo il nome di base del percorso caricato
senza l'estensione, cioe' senza la parte dall'ultimo punto in poi; senza punto, il nome di base
intero. Il nome SHALL comparire nei messaggi d'errore runtime e nella stampa di `thismodule`.

#### Scenario: nome da un percorso con estensione
- **WHEN** l'utente esegue `./interpreter dir/prog.pcd` e il programma esegue `? thismodule`
- **THEN** stampa `<module prog>`

#### Scenario: nome da un'estensione corta
- **WHEN** l'utente esegue `./interpreter -c pp.pc` e il programma assegna `"a"` a un `var int i` alla riga 2
- **THEN** su stderr compare `pp:2: i: il valore a non e' compatibile con il tipo int`
