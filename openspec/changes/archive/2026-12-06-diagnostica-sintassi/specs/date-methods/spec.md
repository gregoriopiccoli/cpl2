## MODIFIED Requirements

### Requirement: Un letterale data come ricevente

Il compilatore SHALL accettare un letterale data come ricevente di `.Nome`, con la stessa
validazione di calendario del letterale da solo.

#### Scenario: letterale
- **WHEN** il programma esegue `? #2026/10/11#.Year()`
- **THEN** il sorgente compila senza errori e stampa `2026`

#### Scenario: letterale non valido
- **WHEN** il sorgente contiene `? #2026-02-30#.Year()`
- **THEN** il compilatore segnala `invalid date: #2026-02-30#` e termina con un codice d'uscita diverso da 0
