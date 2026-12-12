# Spec Delta

## ADDED Requirements

### Requirement: Dict non elenca i nomi local
Su un'istanza, su una classe e su un modulo `Dict` SHALL NOT contenere i nomi dichiarati `local`
(attributi, metodi, variabili, costanti, func e proc), propri o ereditati, anche quando `Dict` e'
letto dal codice della classe o del modulo stesso (`this.Dict`, `thismodule.Dict`).

#### Scenario: istanza
- **WHEN** si esegue `class C`, `var int a`, `var int b local`, `proc p() local`, `end`, `end`, `? C().Dict.Len`, `? C().Dict[0]`
- **THEN** stampa `1` e poi `a`

#### Scenario: modulo
- **WHEN** il modulo `q1` dichiara `var int x local`, `var int y`, e il programma esegue `import q1`, `? q1.Dict.Len`
- **THEN** stampa `1`
