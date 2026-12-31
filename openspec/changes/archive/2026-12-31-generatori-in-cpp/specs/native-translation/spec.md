## REMOVED Requirements

### Requirement: I generatori non si traducono
**Reason**: i generatori si traducono come le altre func.
**Migration**: nessuna; un modulo gia' compilato con la sua libreria continua a funzionare.

## ADDED Requirements

### Requirement: Generatori tradotti
Un generatore `native auto`, dalla firma, dal modulo o dalla classe, SHALL essere tradotto in C++ e SHALL consegnare gli stessi elementi, nello stesso momento, del corpo cpl2. Le variabili, i cicli
aperti e gli oggetti SHALL restare com'erano da uno `yield` al successivo.

#### Scenario: module native auto
- **WHEN** un modulo `native auto` ha un generatore con `yield` in due `for` annidati e una func che lo scorre con `for each`
- **THEN** la libreria contiene tutti e due, e l'uscita e' la stessa con la libreria e con `--no-native`

#### Scenario: due generatori della stessa func
- **WHEN** si chiedono elementi a turno a `scala(1, 10)` e a `scala(100, -1)`
- **THEN** ognuno continua dal suo punto: `1`, `100`, `11`, `99`

### Requirement: Errori di un generatore tradotto
Un errore nel corpo tradotto di un generatore SHALL arrivare a chi consuma con la riga del corpo e SHALL finire il generatore. Il tipo di `yield` SHALL essere controllato anche senza `-c`.

#### Scenario: divisione per zero dopo il primo elemento
- **WHEN** il corpo consegna 7 e poi esegue `yield 10 div (n - n)`
- **THEN** il secondo `Next()` da' `integer division by zero` alla riga di quello `yield`, e poi `Eof()` e' `true`

### Requirement: Memoria di un generatore tradotto
Le variabili C++ di un generatore sospeso SHALL essere liberate quando finisce, quando si chiude con `Close` e quando non e' piu' raggiungibile.

#### Scenario: lasciato a meta'
- **WHEN** un programma crea molti generatori, ne chiede due elementi e li abbandona
- **THEN** la memoria delle loro variabili viene liberata
