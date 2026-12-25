## ADDED Requirements

### Requirement: Un'istanza con Call sta in un tipo firma

Un'istanza la cui classe ha `Call` SHALL appartenere a un tipo firma se la firma di `Call` gli appartiene, per il check di tipo, `is`, `switch type` e `catch`. Fra tipi dichiarati una classe non SHALL
essere un sottotipo di una firma.

#### Scenario: callback
- **WHEN** con `-c` si passa a `proc p((int: int) f)` un'istanza con `func int Call(int x)`
- **THEN** la chiamata e' accettata e `f(2)` esegue `Call`

#### Scenario: firma diversa
- **WHEN** `Call` ha un parametro `str`
- **THEN** `(i is (int: int))` e' `false` e con `-c` il passaggio e' un errore di tipo
