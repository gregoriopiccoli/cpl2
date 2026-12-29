## ADDED Requirements

### Requirement: for each su un'istanza in verify

`verify` SHALL dimostrare `for each` su un'istanza di una classe che conosce e che dichiara `Iterable`, e confutarlo su un'istanza esatta di una classe che non la dichiara. A ogni giro SHALL valere quello che vale dopo una chiamata a codice
sconosciuto.

#### Scenario: dichiarata
- **WHEN** `Conta` dichiara `<Iterable[int]>` e una proc scorre `Conta()`
- **THEN** il rapporto non contiene un `for each` da dimostrare o confutato

#### Scenario: non dichiarata
- **WHEN** `P` non dichiara `Iterable` e una proc esegue `for each any x in P()`
- **THEN** il rapporto contiene `for each refuted`
