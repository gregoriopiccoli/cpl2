## ADDED Requirements

### Requirement: Le chiamate in un assume sono pure

Ogni chiamata scritta nella condizione o nel messaggio di un `assume` SHALL controllare il
chiamato come in un `assert`: un chiamato non puro SHALL essere l'errore a runtime `<nome> is not
pure` alla riga dell'`assume`.

#### Scenario: assume con una funzione non pura
- **WHEN** si esegue `assume f() = 1`, con `f` func senza `pure`
- **THEN** è l'errore a runtime `f is not pure`
