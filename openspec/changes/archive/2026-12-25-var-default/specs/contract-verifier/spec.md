## ADDED Requirements

### Requirement: Il valore di var default
Per `verify` un nome dichiarato `var default` SHALL valere, dopo la dichiarazione, `0` se il tipo e' `int`, `false` se e' `bool`, e un valore non nil di quel tipo negli altri
casi; un attributo `default` SHALL contare come uno con un valore iniziale letterale.

#### Scenario: una variabile locale
- **WHEN** una func esegue `var default int i` e poi `assert i = 0`
- **THEN** l'obbligo `assert` e' `proved`

#### Scenario: un attributo
- **WHEN** la classe `C` dichiara `var default int n` e una func esegue `var C c := C()` e `assert c.n = 0`
- **THEN** l'obbligo `assert` e' `proved`

### Requirement: L'obbligo default of x
Una dichiarazione `var default` SHALL dare l'obbligo `default of <nome>`: `refuted`, col messaggio dell'interprete, quando il tipo certamente non ha un valore vuoto, `not proved` quando
il tipo non e' noto; se il tipo ha un valore vuoto non c'e' niente da elencare.

#### Scenario: una classe del modulo
- **WHEN** il modulo dichiara la classe `punto` e una func esegue `var default punto p`
- **THEN** l'obbligo `default of p` e' `refuted`
