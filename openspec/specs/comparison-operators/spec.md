# comparison-operators Specification

## Purpose
Definisce gli operatori di confronto `=` e `<>`: il confronto con `nil` è sempre definito, `<>`
vale `not =`, i tipi incompatibili non nil restano un errore, e i messaggi d'errore dei confronti
fra int nominano l'operatore scritto; un `nil` negli altri operatori dice quale operando è `nil`.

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
Quando l'operando destro di un confronto con un int a sinistra non è un numero e non è `nil`, il
messaggio SHALL nominare l'operatore scritto: `int op = with a non int`, `int op <> with a non
int`, `int op < with a non int`, `int op <= with a non int`, `int op >= with a non int`, `int op >
with a non int`. Con `nil` a destra valgono `=`/`<>` definiti e, per gli altri, il requisito "nil a
destra di un operatore".

#### Scenario: <> con una stringa
- **WHEN** viene eseguito `? 1 <> "a"`
- **THEN** il programma si ferma con `int op <> with a non int`

#### Scenario: <=, >=, >
- **WHEN** vengono eseguiti, ciascuno in un `try`, `? 1 <= "a"`, `? 1 >= "a"` e `? 1 > "a"`
- **THEN** i messaggi sono `int op <= with a non int`, `int op >= with a non int` e `int op > with a non int`

#### Scenario: >= con nil
- **WHEN** viene eseguito `? 1 >= nil` con `nil` in una variabile
- **THEN** il messaggio è `the right operand of >= is nil`

### Requirement: nil a sinistra di un operatore
Un `nil` come operando sinistro di `+`, `-`, `*`, `/`, `div`, `mod`, `<`, `<=`, `>`, `>=` SHALL
fermare il programma con l'errore runtime `the left operand of <op> is nil`, dove `<op>` è
l'operatore scritto; `-` unario su `nil` SHALL dare `the operand of unary - is nil`. `=` e `<>`
restano definiti.

#### Scenario: un pre su un parametro non passato
- **WHEN** `proc p(int i)` ha `pre i>=0` alla riga 31 e il programma chiama `p()`
- **THEN** il programma si ferma con `q:31: the left operand of >= is nil`

#### Scenario: operatori aritmetici
- **WHEN** con `var any vn := nil` vengono eseguiti, ciascuno in un `try`, `? vn + 1`, `? vn div 2` e `? vn mod 2`
- **THEN** i messaggi sono `the left operand of + is nil`, `the left operand of div is nil` e `the left operand of mod is nil`

#### Scenario: meno unario
- **WHEN** con `var any vn := nil` viene eseguito `? -vn`
- **THEN** il messaggio è `the operand of unary - is nil`

#### Scenario: confronto concatenato
- **WHEN** con `var any vn := nil` viene eseguito `? vn < 1 < 2`
- **THEN** il messaggio è `the left operand of < is nil`

### Requirement: nil a destra di un operatore
Con un int, un float, una str, una date, un datetime o un clocktime a sinistra, un `nil` come
operando destro di un operatore che il tipo sinistro definisce (diverso da `=` e `<>`) SHALL
fermare il programma con `the right operand of <op> is nil`. Un operando destro non `nil` del tipo
sbagliato SHALL dare il messaggio del tipo sinistro, come prima.

#### Scenario: int e float
- **WHEN** con `var any vn := nil` vengono eseguiti, ciascuno in un `try`, `? 1 + vn` e `? 1.5 < vn`
- **THEN** i messaggi sono `the right operand of + is nil` e `the right operand of < is nil`

#### Scenario: str e date
- **WHEN** con `var any vn := nil` vengono eseguiti, ciascuno in un `try`, `? "a" + vn` e `? #2026-01-01# < vn`
- **THEN** i messaggi sono `the right operand of + is nil` e `the right operand of < is nil`

#### Scenario: operando non nil del tipo sbagliato
- **WHEN** viene eseguito `? 1 + true`
- **THEN** il messaggio è `integer + with a non integer`

### Requirement: Un'istanza a sinistra di = e <>
Con un'istanza come operando sinistro e un operando destro non `nil`, `=` e `<>` SHALL seguire le
regole di `class-special-methods` (`Eq`, o l'identita' senza `Eq`). Decide l'operando sinistro: con
un valore non istanza a sinistra e un'istanza a destra SHALL valere la regola del tipo sinistro, per
cui `1 = p` SHALL restare l'errore `int op = with a non int`. Il confronto con `nil` resta quello del
requisito "Il confronto con nil è sempre definito" e non chiama `Eq`.

#### Scenario: int a sinistra di un'istanza
- **WHEN** viene eseguito `? 1 = C()`
- **THEN** il programma si ferma con `int op = with a non int`

#### Scenario: nil non chiama Eq
- **WHEN** la classe `P` ha un `Eq` che stampa `"chiamato"` e il programma esegue `? P() = nil, " ", nil = P()`
- **THEN** stampa `false false` e non stampa `chiamato`
