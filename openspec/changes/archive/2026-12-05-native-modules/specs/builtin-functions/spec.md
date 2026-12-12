## MODIFIED Requirements

### Requirement: La stampa di un built-in mostra la sua firma

Il valore di un built-in stampato con `?` SHALL mostrare la firma nella forma delle func pcode,
qualificata col modulo:
`<func <tipo ritorno> <modulo>.<nome>(<tipo> <parametro>[:=<default>], ...) -- built-in>`, con i
tipi scritti come li stampa una func pcode e il default scritto come letterale cpl2. Il modulo
dei built-in sempre presenti si stampa `builtin`; è solo il nome stampato, non un riferimento
utilizzabile nel sorgente.

#### Scenario: firma con parametri obbligatori e un default
- **WHEN** il programma esegue `? At`
- **THEN** stampa `<func int builtin.At(not str find, not str source, not int occurrence:=1) -- built-in>`

#### Scenario: firma di RAt
- **WHEN** il programma esegue `? RAt`
- **THEN** stampa `<func int builtin.RAt(not str find, not str source, not int occurrence:=1) -- built-in>`

#### Scenario: firma con un parametro che accetta nil
- **WHEN** il programma esegue `? typecheck`
- **THEN** stampa `<func bool builtin.typecheck(bool on) -- built-in>`

#### Scenario: firma di un built-in di un modulo nativo
- **WHEN** il programma esegue `import time` e poi `? time.Milliseconds`
- **THEN** stampa `<func int time.Milliseconds() -- built-in>`

#### Scenario: i messaggi d'errore usano il nome semplice
- **WHEN** il programma esegue `At(1, "casa")`
- **THEN** l'esecuzione fallisce con `At: find: il valore 1 non e' compatibile con il tipo not str`
