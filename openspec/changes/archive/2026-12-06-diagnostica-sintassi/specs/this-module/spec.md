## MODIFIED Requirements

### Requirement: thismodule e' una parola riservata
`thismodule` SHALL essere una parola chiave: SHALL NOT poter essere dichiarato come nome
(variabile, parametro, func/proc, classe, membro) ne' essere il destinatario di un
assegnamento nudo. Questi usi SHALL essere errori di sintassi del compilatore.

#### Scenario: dichiarazione rifiutata
- **WHEN** si compila un sorgente che contiene `var int thismodule := 1`
- **THEN** il compilatore segnala su stderr `syntax error: unexpected reserved word 'thismodule'` ed esce con un codice diverso da 0

#### Scenario: assegnamento nudo rifiutato
- **WHEN** si compila un sorgente che contiene `thismodule := 1`
- **THEN** il compilatore segnala un errore di sintassi
