## MODIFIED Requirements

### Requirement: this nel corpo di una classe e' un errore di compilazione
Nel corpo di una classe, fuori da un metodo (inizializzatori dei campi, comandi del corpo),
`this` SHALL essere rifiutato dal compilatore con un messaggio su stderr che indica riga e colonna
di `this`, e SHALL contare come errore nel codice d'uscita.

#### Scenario: inizializzatore di un campo
- **WHEN** si compila `class C` con `var any me := this`
- **THEN** il compilatore scrive su stderr `<sorgente>:<riga>:<colonna>: this outside a method in a class body` ed esce con un codice diverso da 0

### Requirement: this e' una parola riservata
Fuori dai predicati `with` dei tipi, `this` SHALL NOT poter essere dichiarato come nome ne'
essere il destinatario di un assegnamento nudo: questi usi SHALL essere errori di sintassi.

#### Scenario: dichiarazione rifiutata
- **WHEN** si compila `var int this := 1`
- **THEN** il compilatore segnala `syntax error: unexpected reserved word 'this'` ed esce con un codice diverso da 0

#### Scenario: assegnamento nudo rifiutato
- **WHEN** un metodo contiene `this := nil`
- **THEN** il compilatore segnala un errore di sintassi
