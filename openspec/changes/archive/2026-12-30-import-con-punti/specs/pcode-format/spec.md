## ADDED Requirements

### Requirement: Gli import puntati di prima si ricompilano

Un `.pcd` fino alla `0.0.4` con un `import` di un nome puntato SHALL essere rifiutato, dall'interprete e da `verify`, con `<file>: compiled when
'import a.b' defined 'b' instead of 'a.b': recompile the source`. Con `--jit` e il sorgente accanto SHALL essere ricompilato. `from a.b import x`
SHALL restare valido.

#### Scenario: senza --jit
- **WHEN** un `.pcd` `0.0.4` contiene `import a.b` e si esegue
- **THEN** non si esegue niente, il messaggio e' quello e il codice d'uscita e' 1

#### Scenario: con --jit
- **WHEN** lo stesso file ha il suo `.cpl` accanto e si esegue con `--jit`
- **THEN** si ricompila e gira

## MODIFIED Requirements

### Requirement: L'intestazione dichiara la versione corrente
Ogni `.pcd` prodotto dal compilatore SHALL iniziare con la riga `#cpl20.0.5`. Compilatore,
interprete, `verify` e `--jit` SHALL prendere la versione corrente da `PCODE_VERSIONE`.

#### Scenario: compilazione di un sorgente
- **WHEN** si compila `fib.cpl` con `./cpl2-comp fib.cpl`
- **THEN** la prima riga di `fib.pcd` e' `#cpl20.0.5`

### Requirement: L'interprete esegue le versioni precedenti
L'interprete SHALL eseguire un `.pcd` `0.0.5`, `0.0.4`, `0.0.3` o `0.0.2` (tranne quelli con un import puntato), senza ricompilare e senza
`--jit`, con il comportamento con cui e' stato compilato: in un `0.0.2` `CONST` e `STORE_INIT` di un
attributo costante SHALL essere tradotti a load time nelle forme superficiali, che non congelano il
valore.

#### Scenario: un programma 0.0.2 con un const modificato
- **WHEN** `test/pcd_vecchi/const_0_0_2.pcd`, compilato prima della change da un sorgente che esegue `const array[int] a := [1,2]`, `a[0] := 9`, `? a`, viene eseguito con `./cpl2`
- **THEN** stampa `[9,2]` come quando e' stato compilato

#### Scenario: un modulo 0.0.2 importato da un programma 0.0.3
- **WHEN** il programma `0.0.5` `u` esegue `import q1` e `q1.pcd` e' `0.0.2`
- **THEN** `q1` si carica e le sue costanti restano superficiali, quelle di `u` sono profonde

### Requirement: Le altre versioni si rifiutano
Ogni versione diversa da `0.0.2`, `0.0.3`, `0.0.4` e `0.0.5` con l'intestazione `#cpl2` SHALL essere rifiutata
dall'interprete senza eseguire nulla: `<file>: p-code version <v>, expected 0.0.5`, codice 1
(`import failed` per un modulo). Un file che non inizia con `#cpl2` SHALL restare `<file>: not a
compiled cpl2 file`.

#### Scenario: la versione 0.0.1
- **WHEN** `vecchio.pcd` inizia con `#cpl20.0.1` e l'utente esegue `./cpl2 vecchio.pcd`
- **THEN** su stderr compare `vecchio.pcd: p-code version 0.0.1, expected 0.0.5` e il codice d'uscita e' 1

### Requirement: verify accetta le versioni precedenti
`verify` SHALL verificare un `.pcd` `0.0.2`, `0.0.3`, `0.0.4` o `0.0.5` e SHALL rifiutare ogni altra versione con
`verify: <file>: p-code version <v>, expected 0.0.5`, codice 2. Un file che non e' p-code resta
`verify: <file> is not cpl2 p-code`.

#### Scenario: verify su un p-code 0.0.2
- **WHEN** l'utente esegue `./cpl2-verify` su un `.pcd` `0.0.2`
- **THEN** la verifica gira come su un `0.0.5`

#### Scenario: verify sulla versione 0.0.1
- **WHEN** `vecchio.pcd` inizia con `#cpl20.0.1` e l'utente esegue `./cpl2-verify vecchio.pcd`
- **THEN** su stderr compare `verify: vecchio.pcd: p-code version 0.0.1, expected 0.0.5` e il codice d'uscita e' 2
