# integer-overflow Specification

## Purpose
Definisce cosa succede quando un'operazione intera esce dai 64 bit: l'errore runtime
`integer overflow`, mai il giro, e l'intervallo dei letterali interi controllato dal compilatore
e dal caricamento del p-code.

## Requirements

### Requirement: L'aritmetica intera non trabocca
`+`, `-` e `*` fra due interi e il meno unario su un intero SHALL interrompere il programma con
l'errore runtime `integer overflow` quando il risultato non sta in
`-9223372036854775808..9223372036854775807`. L'errore si cattura con `try`/`catch` come gli altri
errori runtime.

#### Scenario: somma oltre il massimo
- **WHEN** un programma esegue `var int x := 9223372036854775807` e `? x + 1` in un `try`
- **THEN** il `catch` riceve `integer overflow` alla riga della somma

#### Scenario: sottrazione sotto il minimo
- **WHEN** un programma esegue `var int x := -9223372036854775807` e `? x - 2` in un `try`
- **THEN** il `catch` riceve `integer overflow`

#### Scenario: prodotto
- **WHEN** un programma esegue `? 4294967296 * 4294967296` in un `try`
- **THEN** il `catch` riceve `integer overflow`

#### Scenario: meno unario del minimo
- **WHEN** un programma esegue `var int m := -9223372036854775807 - 1` e `? -m` in un `try`
- **THEN** il `catch` riceve `integer overflow`

#### Scenario: ai bordi non è un errore
- **WHEN** un programma esegue `? 9223372036854775806 + 1`, `? -9223372036854775807 - 1` e `? 3037000499 * 3037000499`
- **THEN** stampa `9223372036854775807`, `-9223372036854775808` e `9223372030926249001`

#### Scenario: non catturato
- **WHEN** un programma `p` esegue alla riga 2 `? 9223372036854775807 + 1` fuori da un `try`
- **THEN** su stderr compare `p:2: integer overflow` e il codice di uscita è 1

### Requirement: Le operazioni con un float non cambiano
Un'operazione fra un intero e un float SHALL restare un'operazione fra float, senza controllo
dell'intervallo intero.

#### Scenario: intero grande per un float
- **WHEN** un programma esegue `? 9223372036854775807 * 2.0`
- **THEN** stampa `18446744073709551616.0`

### Requirement: Il for non trabocca in silenzio
L'incremento della variabile di un `for` SHALL seguire la regola della somma: se porterebbe la
variabile fuori intervallo, il programma si ferma con `integer overflow`.

#### Scenario: for fino al massimo
- **WHEN** un programma esegue `var int i` e `for i := 9223372036854775806 to 9223372036854775807` con `? i` nel corpo, in un `try`
- **THEN** stampa `9223372036854775806` e `9223372036854775807`, poi il `catch` riceve `integer overflow`

### Requirement: I letterali interi stanno in un int
Il compilatore SHALL rifiutare un letterale intero maggiore di `9223372036854775807` con
`integer constant out of range: <letterale>`, contato nel codice d'uscita, tranne
`9223372036854775808` come operando del meno unario, che SHALL compilare a
`INT_CONST -9223372036854775808` senza `UMINUS`.

#### Scenario: letterale troppo grande
- **WHEN** si compila `? 99999999999999999999`
- **THEN** il compilatore segnala `1:3: integer constant out of range: 99999999999999999999` e il codice d'uscita è 1

#### Scenario: il massimo più uno
- **WHEN** si compila `var int x := 9223372036854775808`
- **THEN** il compilatore segnala `integer constant out of range: 9223372036854775808`

#### Scenario: il minimo
- **WHEN** si compila ed esegue `? -9223372036854775808`
- **THEN** il p-code contiene `INT_CONST -9223372036854775808` senza `UMINUS` e il programma stampa `-9223372036854775808`

#### Scenario: il minimo in un case
- **WHEN** si compila ed esegue uno `switch` su `-9223372036854775807 - 1` con `case -9223372036854775808`
- **THEN** il ramo viene scelto

#### Scenario: meno binario
- **WHEN** si compila `? 0 - 9223372036854775808`
- **THEN** il compilatore segnala `integer constant out of range: 9223372036854775808`

### Requirement: L'interprete rifiuta un INT_CONST fuori intervallo
Il caricamento di un `.pcd` SHALL fallire, con il messaggio `<file> has errors!` e niente
eseguito, quando un `INT_CONST` ha un operando che non sta in un `int`.

#### Scenario: p-code scritto a mano
- **WHEN** si carica un `.pcd` con `INT_CONST 99999999999999999999`
- **THEN** l'interprete stampa `<file> has errors!` ed esce con 1

### Requirement: Il costo delle operazioni intere
Le istruzioni eseguite (`Ir` di callgrind) per `fib(22)` SHALL essere misurate prima e dopo e la
differenza SHALL essere riportata in `AGENTS.md`.

#### Scenario: callgrind
- **WHEN** si misura `fib(22)` con callgrind prima e dopo la change
- **THEN** la differenza per chiamata è annotata in `AGENTS.md`
