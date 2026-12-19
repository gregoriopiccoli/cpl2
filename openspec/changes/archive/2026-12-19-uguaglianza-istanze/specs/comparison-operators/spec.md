## ADDED Requirements

### Requirement: Un'istanza a sinistra di = e <>
Con un'istanza come operando sinistro e un operando destro non `nil`, `=` e `<>` SHALL seguire le
regole di `class-special-methods` (`Eq`, o l'identita' senza `Eq`). Decide l'operando sinistro: con
un valore non istanza a sinistra e un'istanza a destra SHALL valere la regola del tipo sinistro, per
cui `1 = p` SHALL restare l'errore `int op = with a non int`. Il confronto con `nil` resta quello del
requisito "Il confronto con nil è sempre definito" e non chiama `Eq`.

#### Scenario: int a sinistra di un'istanza
- **WHEN** viene eseguito `? 1 = C()`
- **THEN** il programma si ferma con `int op = with a non int`

#### Scenario: nil non chiama Eq
- **WHEN** la classe `P` ha un `Eq` che stampa `"chiamato"` e il programma esegue `? P() = nil, " ", nil = P()`
- **THEN** stampa `false false` e non stampa `chiamato`
