## REMOVED Requirements

### Requirement: L'intestazione dichiara la versione 0.0.2
**Reason**: `CONST` e `STORE_INIT` cambiano significato (const profondo): la versione diventa `0.0.3`.
**Migration**: sostituito da "L'intestazione dichiara la versione 0.0.3"; i `.pcd` `0.0.2` si eseguono ancora.

### Requirement: Un p-code di un'altra versione non si esegue
**Reason**: l'interprete ora esegue anche la versione precedente.
**Migration**: sostituito da "L'interprete esegue le versioni 0.0.2 e 0.0.3".

### Requirement: verify rifiuta un p-code di un'altra versione
**Reason**: `verify` ora accetta anche la versione precedente.
**Migration**: sostituito da "verify accetta le versioni 0.0.2 e 0.0.3".

## ADDED Requirements

### Requirement: L'intestazione dichiara la versione 0.0.3
Ogni `.pcd` prodotto dal compilatore SHALL iniziare con la riga `#cpl20.0.3`. Compilatore,
interprete, `verify` e `--jit` SHALL prendere la versione corrente da `PCODE_VERSIONE`.

#### Scenario: compilazione di un sorgente
- **WHEN** si compila `fib.cpl` con `./compiler fib.cpl`
- **THEN** la prima riga di `fib.pcd` e' `#cpl20.0.3`

### Requirement: L'interprete esegue le versioni 0.0.2 e 0.0.3
L'interprete SHALL eseguire un `.pcd` `0.0.3` e un `.pcd` `0.0.2`, senza ricompilare e senza
`--jit`, con il comportamento con cui e' stato compilato: in un `0.0.2` `CONST` e `STORE_INIT` di un
attributo costante SHALL essere tradotti a load time nelle forme superficiali, che non congelano il
valore.

#### Scenario: un programma 0.0.2 con un const modificato
- **WHEN** `test/pcd_vecchi/const_0_0_2.pcd`, compilato prima della change da un sorgente che esegue `const array[int] a := [1,2]`, `a[0] := 9`, `? a`, viene eseguito con `./interpreter`
- **THEN** stampa `[9,2]` come quando e' stato compilato

#### Scenario: un modulo 0.0.2 importato da un programma 0.0.3
- **WHEN** il programma `0.0.3` `u` esegue `import q1` e `q1.pcd` e' `0.0.2`
- **THEN** `q1` si carica e le sue costanti restano superficiali, quelle di `u` sono profonde

### Requirement: Le altre versioni si rifiutano
Ogni versione diversa da `0.0.2` e `0.0.3` con l'intestazione `#cpl2` SHALL essere rifiutata
dall'interprete senza eseguire nulla: `<file>: p-code version <v>, expected 0.0.3`, codice 1
(`import failed` per un modulo). Un file che non inizia con `#cpl2` SHALL restare `<file>: not a
compiled cpl2 file`.

#### Scenario: la versione 0.0.1
- **WHEN** `vecchio.pcd` inizia con `#cpl20.0.1` e l'utente esegue `./interpreter vecchio.pcd`
- **THEN** su stderr compare `vecchio.pcd: p-code version 0.0.1, expected 0.0.3` e il codice d'uscita e' 1

### Requirement: verify accetta le versioni 0.0.2 e 0.0.3
`verify` SHALL verificare un `.pcd` `0.0.2` o `0.0.3` e SHALL rifiutare ogni altra versione con
`verify: <file>: p-code version <v>, expected 0.0.3`, codice 2. Un file che non e' p-code resta
`verify: <file> is not cpl2 p-code`.

#### Scenario: verify su un p-code 0.0.2
- **WHEN** l'utente esegue `./verify` su un `.pcd` `0.0.2`
- **THEN** la verifica gira come su un `0.0.3`

#### Scenario: verify sulla versione 0.0.1
- **WHEN** `vecchio.pcd` inizia con `#cpl20.0.1` e l'utente esegue `./verify vecchio.pcd`
- **THEN** su stderr compare `verify: vecchio.pcd: p-code version 0.0.1, expected 0.0.3` e il codice d'uscita e' 2
