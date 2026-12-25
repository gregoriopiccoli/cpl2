## ADDED Requirements

### Requirement: Gli invarianti di un for each chiuso con until

Gli invarianti di un `for each` SHALL essere valutati anche quando il ciclo finisce per `until`, dopo la condizione, una volta sola per giro.

#### Scenario: invariante falso all'ultimo giro
- **WHEN** un `for each int v in [1,2] until v = 1` ha `invariant s = 0` e il corpo esegue `s := 1`
- **THEN** il programma si interrompe con `invariant failed`
