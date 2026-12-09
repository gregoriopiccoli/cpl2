## MODIFIED Requirements

### Requirement: Un blocco senza chiusura ha una nota a fine file

Lo scanner SHALL tenere la pila dei blocchi aperti dalle parole che iniziano un'istruzione (`if`,
`for`, `while`, `switch`, `try`, `func`, `proc`, `class`, `begin`, chiusi da `end`; `repeat`, chiuso
da `until`), con riga e colonna; una dichiarazione `abstract` SHALL NOT restare aperta. Quando
l'errore avviene sulla fine del file con almeno un blocco aperto, SHALL seguire la nota
`<sorgente>:<riga>:<colonna>: note: '<parola>' opened here has no matching '<chiusura>'` per il
piu' interno.

#### Scenario: if senza end
- **WHEN** il sorgente e' `var int x := 1`, `if x > 0`, `  ? x` e finisce
- **THEN** l'errore `unexpected end of file` e' seguito dalla nota `<sorgente>:2:1: note: 'if' opened here has no matching 'end'`

#### Scenario: func senza end
- **WHEN** il sorgente e' `func int f(int a)`, `  result := a` e finisce
- **THEN** la nota e' `<sorgente>:1:1: note: 'func' opened here has no matching 'end'`

#### Scenario: metodo astratto
- **WHEN** una classe dichiara `func int area() abstract` e il resto del sorgente e' corretto
- **THEN** non compare nessuna nota e la compilazione riesce

#### Scenario: begin senza end
- **WHEN** il sorgente e' `begin "x"`, `  ? 1` e finisce
- **THEN** la nota e' `<sorgente>:1:1: note: 'begin' opened here has no matching 'end'`
