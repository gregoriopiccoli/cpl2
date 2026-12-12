## MODIFIED Requirements

### Requirement: thismodule si comporta come un riferimento
`thismodule` SHALL essere usabile ovunque e' ammesso un riferimento: qualificato in lettura o
scrittura, seguito da una chiamata (`thismodule.f(1)`), memorizzato in una variabile, passato
come argomento, stampato. Un nome assente SHALL dare lo stesso errore dell'accesso qualificato
al modulo per nome e i builtin SHALL restare raggiungibili come da un modulo importato.

#### Scenario: chiamata qualificata
- **WHEN** il modulo dichiara `func int doppio(int n) result := 2*n end` e una func con un parametro `doppio` esegue `result := thismodule.doppio(21)`
- **THEN** la func restituisce `42`

#### Scenario: valore memorizzato e passato
- **WHEN** il modulo dichiara `var int x := 7` e `func int leggi(any m) result := m.x end`, e il programma esegue `var any m := thismodule` e poi `? leggi(m)`
- **THEN** stampa `7`

#### Scenario: builtin
- **WHEN** il programma esegue `? thismodule.typecheck`
- **THEN** stampa `<func bool builtin.typecheck(bool on) -- built-in>`

#### Scenario: nome assente
- **WHEN** il modulo non dichiara `k` e il programma esegue `? thismodule.k`
- **THEN** l'esecuzione fallisce con lo stesso messaggio che si ottiene leggendo `k` per nome nel modulo

