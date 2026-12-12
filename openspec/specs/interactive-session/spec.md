# interactive-session Specification

## Purpose
Definisce la sessione interattiva dell'interprete (`--interactive`/`-i`): la lettura del sorgente a
pezzi, la loro esecuzione in un unico modulo che conserva lo stato, gli errori che non chiudono la
sessione, i prompt e la fine della sessione.

## Requirements

### Requirement: La sessione esegue un pezzo alla volta nello stesso modulo

Con `-i` l'interprete SHALL leggere lo standard input un pezzo alla volta e SHALL eseguire ogni pezzo,
appena completo, nel contesto di un unico modulo. Un pezzo SHALL essere completo quando le sue righe
non lasciano aperto nessun blocco ne' alcuna parentesi. I nomi dichiarati da un pezzo (variabili,
func, proc, classi, enum, type, import) e i valori assegnati SHALL restare visibili ai pezzi
successivi.

#### Scenario: stato fra due pezzi
- **WHEN** lo standard input di `./interpreter -i` contiene le righe `var int x := 3` e `? x + 1`
- **THEN** lo standard output e' `4` e il codice di uscita e' 0

#### Scenario: pezzo su piu' righe
- **WHEN** lo standard input contiene `func int doppio(int n)`, `  result := n * 2`, `end` e `? doppio(21)`
- **THEN** lo standard output e' `42`

#### Scenario: parentesi aperta
- **WHEN** lo standard input contiene `? 1 + (2` e `+ 3)`
- **THEN** lo standard output e' `6`

### Requirement: Nessuna eco e regole del linguaggio invariate

La sessione SHALL NOT stampare il valore di un'espressione: si stampa con `?`. Un pezzo SHALL seguire
le regole di un sorgente compilato: un nome gia' dichiarato nel modulo dichiarato di nuovo SHALL
essere l'errore a runtime `name already in context`.

#### Scenario: espressione nuda
- **WHEN** lo standard input contiene `1 + 2`
- **THEN** lo standard output e' vuoto

#### Scenario: ridichiarazione
- **WHEN** lo standard input contiene `var int x := 1`, `var int x := 2` e `? x`
- **THEN** su stderr compare `name already in context` e lo standard output e' `1`

### Requirement: Un errore di compilazione non chiude la sessione

Un errore di compilazione di un pezzo SHALL essere stampato su stderr come in modalita' standard
input del compilatore (`<riga>:<colonna>: <messaggio>`, con la riga e il segno), il pezzo SHALL NOT
essere eseguito e la sessione SHALL continuare con il pezzo successivo.

#### Scenario: errore di sintassi
- **WHEN** lo standard input contiene `var int y = 3` e `? 5`
- **THEN** su stderr compare un errore che inizia con `1:11: syntax error: `, lo standard output e' `5` e il codice di uscita e' 0

### Requirement: Un errore a runtime non chiude la sessione

Un errore a runtime SHALL essere stampato su stderr come `<modulo>:<riga>: <messaggio>`, con la riga
contata dall'inizio del pezzo. Gli effetti del pezzo precedenti all'errore SHALL restare e la
sessione SHALL continuare. Il codice di uscita della sessione SHALL restare 0.

#### Scenario: errore a runtime con effetti
- **WHEN** lo standard input contiene `var int a := 1`, la riga `a := 2; ? 1 div 0` e poi `? a`
- **THEN** su stderr compare `stdin:1: integer division by zero` e lo standard output e' `2`

### Requirement: Prompt solo su un terminale

Quando lo standard input e' un terminale la sessione SHALL stampare sullo standard output il prompt
`cpl2> ` prima di ogni pezzo e `...> ` prima di ogni riga che continua un pezzo. Quando lo standard
input non e' un terminale SHALL NOT stampare alcun prompt.

#### Scenario: input da file
- **WHEN** l'utente esegue `./interpreter -i < script.cpl` con `script.cpl` che contiene `? "ciao"`
- **THEN** lo standard output e' esattamente `ciao` seguito da un a capo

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

### Requirement: Sessione dopo un programma

Con `-i` e un percorso l'interprete SHALL eseguire il programma come senza `-i` e SHALL poi aprire la
sessione nel contesto del modulo del programma, con il suo nome di modulo. Un errore a runtime del
programma SHALL essere stampato su stderr come oggi e la sessione SHALL aprirsi comunque, con lo
stato raggiunto. Un file che non si carica SHALL essere riportato come oggi, con codice 1 e nessuna
sessione.

#### Scenario: ispezione dopo il programma
- **WHEN** `prog.cpl` dichiara `var int totale := 10`, e' compilato, e lo standard input di `./interpreter -i prog.pcd` contiene `? totale * 2`
- **THEN** lo standard output e' `20`

#### Scenario: programma che fallisce
- **WHEN** `prog.cpl` contiene `var int a := 7` e `? 1 div 0`, e lo standard input di `./interpreter -i prog.pcd` contiene `? a`
- **THEN** su stderr compare `prog:2: integer division by zero`, lo standard output e' `7` e il codice di uscita e' 0

### Requirement: Gli import della sessione

Gli `import` della sessione SHALL cercare i moduli relativi alla directory del programma indicato
con `-i`; senza programma, relativi alla directory corrente.

#### Scenario: modulo accanto al programma
- **WHEN** `dir/prog.pcd` e `dir/m.pcd` esistono, `m` dichiara `var int v := 5`, e lo standard input di `./interpreter -i dir/prog.pcd` contiene `import m` e `? m.v`
- **THEN** lo standard output e' `5`

### Requirement: La sessione trova il compilatore accanto all'interprete

La sessione SHALL compilare ogni pezzo con il compilatore che sta nella directory dell'interprete,
trovato come per `--jit`. Se il compilatore non c'e', la sessione SHALL stampare su stderr
`jit: compiler not found: <percorso>` e SHALL terminare con codice di uscita 1 prima di leggere input.

#### Scenario: interprete senza compilatore
- **WHEN** l'interprete e' copiato da solo in un'altra directory e l'utente esegue `./interpreter -i`
- **THEN** su stderr compare `jit: compiler not found: ` seguito dal percorso cercato e il codice di uscita e' 1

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
