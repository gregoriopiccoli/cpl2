## ADDED Requirements

### Requirement: I tipi dedotti

`./verify --types prog.pcd` SHALL stampare, per ogni variabile dichiarata con `?` o `any`, `<modulo>:<riga>: type of <nome>: <tipo>`, il tipo del valore
scritto come nel sorgente o `unknown`, senza verificare gli obblighi. L'uscita SHALL essere 0.

#### Scenario: un'istanza di una classe generica
- **WHEN** alla riga 5 c'e' `var ? v := vec[int, 10]()`
- **THEN** e' stampato `m:5: type of v: vec[int, 10]`

### Requirement: Le scritture che non possono riuscire

`./verify --types` SHALL stampare `<modulo>:<riga>: type of <nome>: mismatch` quando nessun valore non nil assegnato in quel punto puo' stare nel tipo
dichiarato, anche su un cammino approssimato.

#### Scenario: dopo un ciclo
- **WHEN** dopo un `for each` c'e' `k := "uno"` e `k` e' dichiarata `int`
- **THEN** e' stampato `type of k: mismatch` per quella riga

### Requirement: Gli elementi di una comprensione

Il contenitore di una comprensione SHALL avere elementi sconosciuti: metterlo in uno slot tipizzato SHALL non essere mai `proved` solo perche' il
letterale di partenza e' vuoto.

#### Scenario: elementi del tipo sbagliato
- **WHEN** il programma ha `var array[str] a := [x for each int x in [1, 2]]`
- **THEN** `type of a` e' `not proved`

### Requirement: I valori di un tipo unione

Un parametro dichiarato con un'unione SHALL avere come valore una delle alternative o, se ammesso, nil: un controesempio non SHALL dargliene altri.

#### Scenario: int o str
- **WHEN** `proc p(int|str u)` contiene `var int|str c := u`
- **THEN** `type of c` e' `proved`
