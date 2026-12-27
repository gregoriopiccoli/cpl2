## ADDED Requirements

### Requirement: Un evento nella descrizione di una classe

In una classe di un `builtin module` SHALL essere permessa la dichiarazione di un evento, `event nome(parametri) native`. `nativi/time.cpl` SHALL descrivere cosi' la classe `Timer`, e la prova delle descrizioni SHALL confrontarla con quella dell'interprete.

#### Scenario: la descrizione di time
- **WHEN** si compila `nativi/time.cpl`
- **THEN** il compilatore non segnala errori e non scrive p-code
