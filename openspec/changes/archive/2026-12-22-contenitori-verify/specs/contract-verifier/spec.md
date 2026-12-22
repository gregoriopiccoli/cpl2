## ADDED Requirements

### Requirement: Il tipo degli elementi scritti in un contenitore marcato
Una scrittura di un elemento (`a[i] := v`, `d[k] := v`, `Append`, `Insert`) su un array o un dict di
marchio noto SHALL dare l'obbligo `type of element`, vero quando il valore entra nel tipo degli elementi
del marchio, con la promozione int -> float; su un contenitore aperto SHALL non dare l'obbligo.

#### Scenario: un elemento del tipo sbagliato
- **WHEN** una proc esegue `var array[int] a := [1]` e `a[0] := "x"`
- **THEN** il rapporto contiene `type of element refuted`, e l'interprete con `-c` si ferma con `array[int]: value x is not compatible with type int`

#### Scenario: Append su un contenitore marcato
- **WHEN** una proc esegue `var array[int] a := [1]` e `a.Append("y")`
- **THEN** il rapporto contiene `type of element refuted`

#### Scenario: un letterale aperto
- **WHEN** una proc esegue `var any a := [1]` e `a[0] := "x"`
- **THEN** il rapporto non contiene `type of element` per quella riga

### Requirement: Il marchio di un contenitore letto da uno slot
Per un contenitore letto da uno slot `array[T]`/`dict[T]` senza marchio esatto noto, un valore che non
entra in `T` SHALL rendere `type of element` `refuted`; uno che entra SHALL renderlo `proved assuming
containers` (l'ipotesi: il marchio è quello dichiarato), mai `proved`.

#### Scenario: un parametro tipizzato
- **WHEN** una proc ha il parametro `array[int]! a` ed esegue `a[0] := 5`
- **THEN** con `--all` l'obbligo `type of element` è `proved assuming containers`

### Requirement: La scrittura in un valore costante
Una scrittura in un contenitore (`a[i] := v`, `Append`, `Insert`, `Remove`, `Clear`) o in un attributo
di un'istanza SHALL dare l'obbligo `modifiable`: `refuted` quando il valore viene da una costante
(congelato dal `const` profondo), ovvio quando è stato costruito nell'unità senza passare da una
costante, `proved assuming containers` quando non si sa.

#### Scenario: Append su una costante
- **WHEN** una proc esegue `const array[int] k := [1, 2]` e `k.Append(3)`
- **THEN** il rapporto contiene `modifiable refuted`, e l'interprete si ferma con `Append: the value is constant and cannot be modified`

#### Scenario: un elemento di una costante
- **WHEN** una proc esegue `const array[array[int]] m := [[1]]` e `m[0][0] := 2`
- **THEN** il rapporto contiene `modifiable refuted`

### Requirement: Il riepilogo conta le ipotesi sui contenitori
Le righe `proved assuming containers` SHALL essere nascoste senza `--all` come le altre ipotesi, e il
riepilogo SHALL contarle come `<c> assuming containers` fra le parentesi dei `proved` quando c > 0.

#### Scenario: il riepilogo
- **WHEN** un programma ha un solo obbligo, `proved assuming containers`
- **THEN** l'ultima riga è `verify: 1 proved (1 assuming containers), 0 refuted, 0 not proved`
