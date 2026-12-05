## ADDED Requirements

### Requirement: Un modulo gia' in cache non si ricarica

Quando si chiede di caricare un modulo il cui nome e' gia' nella cache, anche per il programma
principale, l'interprete SHALL restituire il modulo esistente senza leggere il file, senza
ricompilarlo con `--jit` e senza eseguirlo di nuovo. Un modulo in cache SHALL NOT essere
sostituito da un altro con lo stesso nome finche' la cache non viene svuotata.

#### Scenario: il programma principale importa se stesso
- **WHEN** il programma `p.pcd` stampa `1` e contiene `import p`
- **THEN** `1` compare una sola volta e l'esecuzione termina senza errori

#### Scenario: nessun modulo orfano
- **WHEN** lo stesso file viene caricato due volte come programma principale senza svuotare la cache
- **THEN** la seconda richiesta restituisce il modulo della prima, che non viene rieseguito, e a fine processo nessun modulo resta bloccato
