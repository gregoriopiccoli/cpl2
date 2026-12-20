## ADDED Requirements

### Requirement: Lunghezza dei contenitori

`verify` SHALL dare a ogni array, tupla e dict con un'identita' nota una lunghezza simbolica, la
stessa finche' lo stato degli oggetti non cambia: `a.Len` SHALL essere quella lunghezza, e un
letterale appena costruito SHALL avere la lunghezza dei suoi elementi.

#### Scenario: due letture di Len
- **WHEN** una `proc p(array[int]! a)` esegue `assert a.Len = a.Len` e si verifica con `--all`
- **THEN** l'`assert` e' `proved`

### Requirement: L'obbligo index

A ogni `a[i]` e `a[i] := v` su un array o una tupla `verify` SHALL dare l'obbligo `index`: `i` e' un
intero, non negativo e minore della lunghezza. Su un valore di genere noto che non si puo'
indicizzare (una stringa, un intero, `nil`) l'obbligo SHALL essere falso.

#### Scenario: indice protetto
- **WHEN** una `proc q(array[int]! a, int! i)` esegue `if i >= 0 and i < a.Len` e dentro `? a[i]`, e si verifica con `--all`
- **THEN** l'obbligo `index` e' `proved`

#### Scenario: indice qualunque
- **WHEN** una `proc r(array[int]! a, int! i)` esegue `? a[i]`
- **THEN** il rapporto contiene `index refuted` (con `i` negativo)

#### Scenario: letterale corto
- **WHEN** una `proc s()` esegue `var array[int] b := [1, 2]` e `? b[2]`
- **THEN** il rapporto contiene `index refuted`

#### Scenario: indice non intero
- **WHEN** una `proc t(array[int]! a)` esegue `? a["x"]`
- **THEN** il rapporto contiene `index refuted`

#### Scenario: una stringa
- **WHEN** una `proc u(str! s)` esegue `? s[0]`
- **THEN** il rapporto contiene `index refuted`

### Requirement: L'obbligo key

A ogni lettura `d[k]` su un dict `verify` SHALL dare l'obbligo `key`: la chiave c'e'. SHALL essere
dimostrato quando `d.Has(k)` e' vero sullo stesso dict senza effetti in mezzo, o dopo `d[k] := v`;
SHALL essere `refuted` solo su un dict scritto nel codice senza quella chiave costante.

#### Scenario: chiave controllata
- **WHEN** una `proc v(dict[int]! d, str! k)` esegue `if d.Has(k)` e dentro `? d[k]`, e si verifica con `--all`
- **THEN** l'obbligo `key` e' `proved`

#### Scenario: chiave qualunque
- **WHEN** una `proc w(dict[int]! d, str! k)` esegue `? d[k]`
- **THEN** il rapporto contiene `key not proved`

#### Scenario: chiave assente da un letterale
- **WHEN** una `proc x()` esegue `var dict[int] e := {"a": 1}` e `? e["b"]`
- **THEN** il rapporto contiene `key refuted`
