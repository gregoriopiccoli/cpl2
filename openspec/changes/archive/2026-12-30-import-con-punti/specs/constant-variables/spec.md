## MODIFIED Requirements

### Requirement: I nomi dichiarati sono costanti
I nomi dichiarati da `func`, `proc`, `class`, `type` e `enum`, e il simbolo che `import` aggiunge
(il primo componente del nome importato), SHALL essere costanti con le regole di `const`: il
compilatore rifiuta le assegnazioni che vede e l'interprete quelle che il compilatore non vede.

#### Scenario: assegnare una func
- **WHEN** si compila `func int f()`, `result := 1`, `end` seguito da `f := nil`
- **THEN** il compilatore segnala `'f' is a constant and cannot be assigned` e il codice d'uscita è 1

#### Scenario: assegnare un alias di tipo
- **WHEN** si compila `type int with this>0 positivo` seguito da `positivo := nil`
- **THEN** il compilatore segnala `'positivo' is a constant and cannot be assigned`

#### Scenario: assegnare il simbolo di un import
- **WHEN** si compila `import q` seguito da `q := 1`
- **THEN** il compilatore segnala `'q' is a constant and cannot be assigned`

#### Scenario: una proc come variabile di un for
- **WHEN** si compila `proc p()`, `end` seguito da `for p := 1 to 3`, `end`
- **THEN** il compilatore segnala `'p' is a constant and cannot be assigned`

#### Scenario: una classe per referenza
- **WHEN** si compila `class c`, `end`, `proc r(any@ x)`, `end` e `r(@c)`
- **THEN** il compilatore segnala `'c' is a constant and cannot be passed by reference`

#### Scenario: assegnamento qualificato da un altro modulo
- **WHEN** il modulo `m` dichiara `func int f()` e un programma esegue `import m` e `m.f := nil` in un `try`
- **THEN** il `catch` riceve `f: a constant cannot be assigned` e `m.f()` funziona ancora

#### Scenario: uso prima della dichiarazione
- **WHEN** un programma dichiara `proc p()`, `g := nil`, `end`, poi `func int g()`, `result := 1`, `end`, poi chiama `p()` in un `try`
- **THEN** il `catch` riceve `g: a constant cannot be assigned`

#### Scenario: enum
- **WHEN** un programma dichiara `enum colore rosso, verde` e un `try` esegue `thismodule.colore := nil` da una proc compilata prima dell'enum
- **THEN** il `catch` riceve `colore: a constant cannot be assigned`

#### Scenario: from copia la costanza
- **WHEN** il modulo `m` dichiara `func int f()` e un programma esegue `from m import f` e `f := nil` in un `try`
- **THEN** il programma compila, il `catch` riceve `f: a constant cannot be assigned` e `f()` funziona ancora
