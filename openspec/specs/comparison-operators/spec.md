# comparison-operators Specification

## Purpose
Definisce gli operatori di confronto `=` e `<>`: il confronto con `nil` è sempre definito, `<>`
vale `not =`, i tipi incompatibili non nil restano un errore, e i messaggi d'errore dei confronti
fra int nominano l'operatore scritto.

## Requirements

### Requirement: Il confronto con nil è sempre definito
`EQ` e `NE` SHALL, quando almeno uno dei due operandi è `nil`, dare il risultato senza chiedere
l'operazione al valore: `x = y` è `true` solo se entrambi sono `nil`, e `x <> y` è il contrario.
Vale per ogni tipo dell'altro operando, e non è mai un errore.

#### Scenario: un int confrontato con nil
- **WHEN** viene eseguito `var int x := 5` seguito da `? x = nil, " ", x <> nil, " ", nil = x, " ", nil <> x`
- **THEN** l'output è `false true false true`

#### Scenario: nil confrontato con nil
- **WHEN** viene eseguito `var int x := nil` seguito da `? x = nil, " ", x <> nil`
- **THEN** l'output è `true false`

#### Scenario: altri tipi
- **WHEN** vengono eseguiti `? "a" = nil`, `? #2026-01-01# <> nil`, `? [1] = nil`, `? true <> nil` e, per una classe `C`, `? C() = nil`
- **THEN** stampano `false`, `true`, `false`, `true`, `false`, senza errori

### Requirement: Il default di <> è not =
Per un valore che non definisce un proprio `<>`, `x <> y` SHALL valere `not (x = y)`: stesso
risultato quando `x = y` ha un valore, stesso errore quando `x = y` è un errore. I tipi con un `<>`
proprio danno sempre il risultato di `not (x = y)`.

#### Scenario: coerenza fra = e <>
- **WHEN** per le coppie `1,1`, `1,2`, `1,1.0`, `"a","a"`, `true,false`, `#2026-01-01#,#2026-01-02#` si stampa `(a <> b) = not (a = b)`
- **THEN** ogni riga stampa `true`

### Requirement: Tipi incompatibili restano un errore
Fra due valori non `nil` che il tipo dell'operando sinistro non sa confrontare, `=` e `<>` SHALL
restare un errore runtime.

#### Scenario: int e stringa
- **WHEN** viene eseguito `? 1 = "1"`
- **THEN** il programma si ferma con `int op = with a non int`

#### Scenario: stringa e int con <>
- **WHEN** viene eseguito `? "a" <> 1`
- **THEN** il programma si ferma con `str <> with a non str`

### Requirement: I messaggi dei confronti fra int nominano l'operatore
Quando l'operando destro di un confronto con un int a sinistra non è un numero, il messaggio SHALL
nominare l'operatore scritto: `int op = with a non int`, `int op <> with a non int`, `int op <
with a non int`, `int op <= with a non int`, `int op >= with a non int`, `int op > with a non int`.

#### Scenario: <> con una stringa
- **WHEN** viene eseguito `? 1 <> "a"`
- **THEN** il programma si ferma con `int op <> with a non int`

#### Scenario: <=, >=, >
- **WHEN** vengono eseguiti, ciascuno in un `try`, `? 1 <= "a"`, `? 1 >= "a"` e `? 1 > "a"`
- **THEN** i messaggi sono `int op <= with a non int`, `int op >= with a non int` e `int op > with a non int`
