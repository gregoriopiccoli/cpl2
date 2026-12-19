## ADDED Requirements

### Requirement: Una costante letta da una funzione pura e' stabile
Poiche' `const` congela il valore, una funzione `pure` che legge una costante di modulo SHALL vedere
lo stesso contenuto a ogni chiamata: due chiamate con gli stessi argomenti danno lo stesso risultato
anche quando la costante e' un array, un dict o un'istanza.

#### Scenario: tabella costante
- **WHEN** il modulo dichiara `const array[int] tabella := [10, 20]` e `func int voce(int i) pure` con `result := tabella[i]`, e il programma esegue `? voce(1)`, poi `tabella[1] := 99` dentro un `try`, poi `? voce(1)`
- **THEN** stampa `20`, l'errore `array: the value is constant and cannot be modified`, e di nuovo `20`
