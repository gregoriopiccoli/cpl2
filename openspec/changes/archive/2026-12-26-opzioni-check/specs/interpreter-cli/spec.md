## ADDED Requirements

### Requirement: Opzione per controllare tutto
L'interprete SHALL riconoscere `--check` e `-c`, prima del percorso, senza valore: equivalgono a `--typecheck --contracts --laws`. Con `-b` o `-i` SHALL accendere tipi e contratti senza i test.

#### Scenario: tutto
- **WHEN** si esegue `./interpreter -c m`
- **THEN** si controllano tipi e contratti e girano i test di `m`

#### Scenario: con la misura
- **WHEN** si esegue `./interpreter -b -c fib`
- **THEN** `fib` e' misurato con tipi e contratti controllati, senza test e senza errori

### Requirement: Le opzioni dei singoli controlli
L'interprete SHALL riconoscere `--typecheck` e `--contracts`, solo con il nome lungo, e `--laws` o `-l`, che SHALL accendere anche i contratti. Le istruzioni d'uso SHALL elencarle.

#### Scenario: solo i tipi
- **WHEN** si esegue `./interpreter --typecheck m` e `m` ha un `assert` falso
- **THEN** l'`assert` non si valuta

#### Scenario: una legge con un corpo
- **WHEN** si esegue `./interpreter -l m` e un `post` di una legge e' falso
- **THEN** il test fallisce

## REMOVED Requirements

### Requirement: Opzione di tipo-check `--typecheck` e `-c`
**Reason**: `-c` controlla tutto, non solo i tipi.
**Migration**: `--typecheck` per i soli tipi; si vedano `Opzione per controllare tutto` e `Le opzioni dei singoli controlli`.

## MODIFIED Requirements

### Requirement: L'opzione interattiva con le altre opzioni

L'opzione interattiva SHALL combinarsi con `--check`/`-c`, `--typecheck`, `--contracts`, `--jit` e `--gc`. Con
`--bench`/`-b` SHALL essere un errore di command line, `-i and -b cannot be combined`, seguito dalle
istruzioni d'uso su stderr e dal codice di uscita 1.

#### Scenario: con il check di tipo
- **WHEN** lo standard input di `./interpreter -i -c` contiene `var int n := "a"`
- **THEN** su stderr compare l'errore del check di tipo e la sessione continua

#### Scenario: con la misura
- **WHEN** l'utente esegue `./interpreter -i -b fib.pcd`
- **THEN** su stderr compare `-i and -b cannot be combined` seguito dalle istruzioni d'uso, nulla viene eseguito e il codice di uscita e' 1

### Requirement: Con quali opzioni si combina l'opzione dei test
L'opzione dei test SHALL combinarsi con `--check`/`-c`, `--typecheck`, `--contracts`, `--jit` e `--gc`. Con `--bench`/`-b` o
con `--interactive`/`-i` SHALL essere un errore di command line, `-l and -b cannot be combined` o
`-l and -i cannot be combined`, seguito dalle istruzioni d'uso, con codice di uscita 1.

#### Scenario: con il tipo-check
- **WHEN** viene eseguito `./interpreter -l -c prog.pcd`
- **THEN** il programma gira con il controllo di tipo acceso e i suoi test girano

#### Scenario: con la misura
- **WHEN** viene eseguito `./interpreter -l -b prog.pcd`
- **THEN** su stderr compare `-l and -b cannot be combined` seguito dalle istruzioni d'uso, e il codice di uscita e' 1
