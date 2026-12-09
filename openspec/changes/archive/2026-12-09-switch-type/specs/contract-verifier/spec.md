## ADDED Requirements

### Requirement: Il test di tipo di switch type
`verify` SHALL modellare `CASE_TYPE` come `IS`: con i tipi `int`, `int!`, `bool`, `bool!` e `any` il
ramo di un `case` SHALL sapere che il selettore ha quel tipo (e i rami successivi che non lo ha); con
gli altri tipi il test SHALL essere un valore booleano sconosciuto e il percorso approssimato. Quando il
selettore è la lettura di una variabile, il fatto vale per la variabile finché non viene riassegnata.

#### Scenario: ramo int di un int|bool
- **WHEN** si verifica `func int f(int|bool v)` con corpo `switch type v`, `case int`, `result := v + 0`, `else`, `result := 0`, `end`
- **THEN** l'obbligo `operand` di `v + 0` è `proved`

#### Scenario: tipo non modellato
- **WHEN** lo stesso `switch type` ha `case str` al posto di `case int`, e nel ramo `result := 1`
- **THEN** `verify` termina senza errori e gli obblighi del ramo sono verificati su un percorso approssimato
