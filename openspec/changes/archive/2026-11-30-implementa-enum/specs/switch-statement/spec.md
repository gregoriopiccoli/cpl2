# Spec Delta

## ADDED Requirements

### Requirement: Costanti enum nei case
Oltre alle costanti intere, stringa, booleane e `nil`, un `case` SHALL accettare un
riferimento qualificato con almeno un punto (`alfa.a1`, `C.colore.rosso`, `mod.alfa.a1`),
valutato quando il `case` viene provato. Un nome nudo (`case x`) SHALL restare un errore di
sintassi.

#### Scenario: Valore enum
- **WHEN** viene eseguito `switch a` con `a` uguale a `alfa.a2` e rami `case alfa.a1` e `case alfa.a2`, ognuno dei quali stampa il proprio valore
- **THEN** viene stampato solo `alfa.a2`

#### Scenario: Nome nudo rifiutato
- **WHEN** si compila `case x` in uno `switch`
- **THEN** il compilatore segnala un errore di sintassi
