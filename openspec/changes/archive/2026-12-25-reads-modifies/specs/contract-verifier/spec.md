## ADDED Requirements

### Requirement: Gli obblighi reads of f e modifies of f

Per ogni clausola scritta `verify` SHALL dare l'obbligo `reads of f` o `modifies of f`, deciso senza risolutore: `proved` se la lista contiene tutto cio'
che `f` e le funzioni che chiama possono leggere o modificare; `refuted`, con una riga `error:`, se manca una variabile; altrimenti `not proved` con una
riga `reason:`. Cio' che e' in `modifies` SHALL potersi anche leggere.

#### Scenario: modifica in una funzione chiamata
- **WHEN** `proc azzera() modifies totale` chiama `leggi`, che alla riga 5 assegna `letti`
- **THEN** `modifies of azzera refuted`, `error: not in the list: letti (line 5 of leggi)`

#### Scenario: chiamata sconosciuta
- **WHEN** una proc con `modifies totale` chiama alla riga 70 il valore di una variabile `any`
- **THEN** `not proved`, `reason: line 70: a call that verify does not follow`

### Requirement: Che cosa e' una modifica

SHALL contare come modifica di una variabile del modulo l'assegnazione, il passaggio con `@`, e il cambiamento del contenuto attraverso il suo nome (`x[i]
:=`, `x.a :=`, i metodi che modificano un contenitore o un `File`). Le modifiche attraverso un altro nome dello stesso oggetto SHALL non contare. Una
modifica in un altro modulo SHALL essere coperta dal nome di un modulo importato che lo e' o lo importa.

#### Scenario: contenuto
- **WHEN** `proc c() modifies conti` esegue `conti["a"] := 1`
- **THEN** `modifies of c proved`

#### Scenario: altro modulo
- **WHEN** `proc f() modifies q` chiama `q.cresci`, che assegna una variabile di `q`
- **THEN** `modifies of f proved`

### Requirement: Le variabili dopo una chiamata risolta

Dopo una chiamata risolta SHALL diventare sconosciute solo le variabili del modulo che il chiamato puo' modificare, anche se non ha clausole; tutte, se il
chiamato contiene codice che `verify` non segue. Il contenuto degli oggetti SHALL restare sconosciuto.

#### Scenario: la variabile resta
- **WHEN** `leggi` modifica solo `letti`, e una proc esegue `totale := 10`, `leggi()`, `assert totale = 10`
- **THEN** `assert proved`

#### Scenario: passata con @
- **WHEN** una proc esegue `totale := 10`, `azzera(@totale)`, `assert totale = 10`, e `azzera` assegna il suo parametro
- **THEN** l'`assert` non e' `proved`

### Requirement: L'opzione --effects

`verify --effects` SHALL stampare per ogni func, proc e metodo con un corpo le righe `<modulo>:<riga>: reads of <f>: <lista>` e `modifies of`, con `nil` per
la lista vuota e `not known: <motivo>` se una parte del codice non si segue, senza verificare niente e con uscita 0.

#### Scenario: funzione senza clausole
- **WHEN** `proc leggi()` alla riga 4 assegna solo `letti`
- **THEN** l'output contiene `m:4: modifies of leggi: letti` e `m:4: reads of leggi: nil`
