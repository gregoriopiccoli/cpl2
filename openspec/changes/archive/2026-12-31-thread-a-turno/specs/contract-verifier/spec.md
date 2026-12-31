## ADDED Requirements

### Requirement: Le variabili di un thread
Per ogni `start f(...)` di una func nota `verify` SHALL dare l'obbligo `start of f`: `refuted` quando `f`, anche attraverso le chiamate, usa una variabile di modulo che non e' ne' costante ne' `shared`, `not proved` quando chiama codice sconosciuto.

#### Scenario: attraverso una chiamata
- **WHEN** `f` chiama `g`, e `g` legge la variabile `n` non `shared`
- **THEN** `start of f` e' `refuted` e il messaggio nomina `n`

### Requirement: Le variabili shared nella verifica
All'inizio di un `own` le variabili elencate SHALL avere un valore qualunque del loro tipo, e la condizione di `when` SHALL essere un'ipotesi del corpo. `verify` SHALL NOT ricordare il loro valore dopo la fine di `own`.

#### Scenario: la condizione
- **WHEN** il corpo di `own coda when coda.Len > 0` esegue `coda.Remove(0)`
- **THEN** `pre of array.Remove` e' `proved`

#### Scenario: due own di seguito
- **WHEN** un `own n` esegue `n := 1` e quello dopo `assert n = 1`
- **THEN** l'`assert` e' `not proved`

### Requirement: I valori ceduti nella verifica
Dopo uno `start` `verify` SHALL NOT dare per provato un obbligo che dipende dal contenuto di un oggetto ceduto.

#### Scenario: un array ceduto
- **WHEN** `a` e' `[1, 2]`, si esegue `start f(a)` e poi `? a[0]`
- **THEN** l'obbligo `index` non e' `proved`
