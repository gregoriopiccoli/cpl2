# Spec Delta

## MODIFIED Requirements

### Requirement: Esecuzione di un test

Per ogni test `runtest` SHALL compilare il file `.cpl` con il binario `compiler`, come farebbe
l'utente dalla command line, e SHALL eseguire con il binario `interpreter` il p-code prodotto dal
compilatore, con il check di tipo nelle assegnazioni acceso (opzione `--typecheck`) e la
ricompilazione dei moduli importati (opzione `--jit`). `runtest` SHALL catturare l'output
dell'esecuzione per confrontarlo con il file `.out`.

#### Scenario: Compilazione del sorgente

- **WHEN** `runtest` esegue il test `parm_default`
- **THEN** invoca `compiler` sul file `.cpl` del test e ottiene il `.pcd` corrispondente

#### Scenario: Esecuzione del p-code prodotto

- **WHEN** la compilazione di un test e' riuscita
- **THEN** `runtest` esegue con `interpreter` il `.pcd` appena prodotto dal compilatore, non un `.pcd` preesistente ne' un altro file

#### Scenario: Output catturato

- **WHEN** `runtest` esegue il p-code di un test
- **THEN** l'output dell'esecuzione viene catturato per il confronto, senza essere mostrato come output del giro di test

#### Scenario: Check di tipo acceso

- **WHEN** `runtest` esegue il p-code di un test completo
- **THEN** l'interprete gira con il check di tipo acceso, esattamente come `./interpreter --typecheck --jit` sul `.pcd` del test, senza che l'utente debba passare alcuna opzione a `runtest`

#### Scenario: Assegnazione rifiutata dal check di tipo

- **WHEN** il programma di un test completo assegna a una variabile `int` un valore `str`
- **THEN** l'esecuzione si interrompe con l'errore di tipo, il test e' contato fra quelli falliti e gli altri test vengono eseguiti comunque

#### Scenario: Assegnazioni compatibili con il check acceso

- **WHEN** `runtest` esegue `type_check.cpl`, le cui assegnazioni sono tutte compatibili con i tipi dichiarati
- **THEN** l'output catturato coincide con `type_check.out` e il test e' superato

## ADDED Requirements

### Requirement: I moduli importati si compilano dal sorgente
Un modulo importato da un test SHALL essere eseguito dal p-code compilato durante il giro dal suo
`.cpl`, qualunque sia il suo nome e che abbia o no un `.out`; un `.pcd` presente nella directory dei
test SHALL NOT essere letto.

#### Scenario: modulo di sola compilazione
- **WHEN** il test completo `q` importa `q1`, che non ha un `.out`, e nella directory dei test non c'e' `q1.pcd`
- **THEN** `q` e' superato

#### Scenario: .pcd vecchio nella directory dei test
- **WHEN** nella directory dei test c'e' un `q1.pcd` compilato da un sorgente diverso da `q1.cpl`
- **THEN** `q` esegue il p-code di `q1.cpl` e l'esito non cambia
