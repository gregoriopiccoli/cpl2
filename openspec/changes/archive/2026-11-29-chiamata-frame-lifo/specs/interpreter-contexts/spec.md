# Spec Delta

## ADDED Requirements

### Requirement: Il frame di una chiamata vive solo durante la chiamata
Il frame di una chiamata di func, proc o metodo SHALL esistere, con i suoi nomi e valori, solo
dall'inizio della chiamata al suo ritorno, anche quando la chiamata termina con un errore. I
frame SHALL essere riusati in ordine di annidamento delle chiamate; un frame inattivo NON SHALL
contenere valori, e alla fine del programma nessun frame SHALL risultare ancora bloccato.

#### Scenario: ricorsione profonda
- **WHEN** si esegue una func ricorsiva fino a profondita' 500 che a ogni livello somma il proprio parametro al risultato della chiamata interna
- **THEN** il risultato e' lo stesso di oggi

#### Scenario: chiamate annidate di tipi diversi
- **WHEN** un metodo chiama una func, che chiama una proc, che chiama un altro metodo, e ognuno ha parametri e `var` propri
- **THEN** ogni livello legge e assegna solo i propri nomi e, al ritorno, il chiamante ritrova i suoi valori invariati

#### Scenario: default che chiama una funzione
- **WHEN** `proc p(int a, int b:=f(a))` e' chiamata con un solo argomento e `f` dichiara un proprio `var`
- **THEN** `b` vale `f(a)` e `a` non viene alterato dalla chiamata di `f`

#### Scenario: nessun frame bloccato alla fine
- **WHEN** si esegue un programma con chiamate ricorsive usando `--gc`
- **THEN** l'elenco finale degli oggetti ancora bloccati non contiene frame
