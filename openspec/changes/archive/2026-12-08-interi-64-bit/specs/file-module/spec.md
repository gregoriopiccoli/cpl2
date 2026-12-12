# Spec Delta

## MODIFIED Requirements

### Requirement: Exist e Size

`file.Exist(name)` SHALL valere `true` se `name` e' un file regolare e `false` altrimenti (anche per
una directory). `file.Size(name)` SHALL restituire la dimensione in byte di un file regolare e `-1`
per un nome che non e' un file regolare; la dimensione e' un `int` a 64 bit, quindi non ha un limite
pratico.

#### Scenario: file esistente
- **WHEN** `a.txt` contiene `uno\n` e il programma esegue `? file.Exist("a.txt"), " ", file.Size("a.txt")`
- **THEN** stampa `true 4`

#### Scenario: nome assente e directory
- **WHEN** il programma esegue `? file.Exist("manca.txt"), " ", file.Size("manca.txt"), " ", file.Exist(".")`
- **THEN** stampa `false -1 false`
