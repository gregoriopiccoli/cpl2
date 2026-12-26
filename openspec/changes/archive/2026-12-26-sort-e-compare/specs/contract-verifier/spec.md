## ADDED Requirements

### Requirement: Sort in verify
Per `a.Sort(f)` `verify` SHALL dare l'obbligo `argument order of array.Sort`: `proved` se `f` e' `nil` o una func del modulo che dichiara `<Compare[X]>` con `X` adatto agli elementi, `refuted` se certamente non lo e', altrimenti `not proved`. Dopo la chiamata SHALL conservare la lunghezza dell'array e trattare gli elementi come sconosciuti, con il risultato uguale all'array.

#### Scenario: confronto non dichiarato
- **WHEN** una func ha `a.Sort(altra)` e `altra` non dichiara `<Compare[int]>`
- **THEN** l'obbligo e' `refuted`

#### Scenario: la lunghezza
- **WHEN** una proc riceve `array[int]! a` ed esegue `var int! n := a.Len`, `a.Sort()`, `assert a.Len = n`
- **THEN** l'`assert` e' `proved`

### Requirement: Leggi generiche in verify
`verify` SHALL accettare le leggi generiche senza verificarne il corpo e SHALL NOT usarle come ipotesi.

#### Scenario: modulo con leggi generiche
- **WHEN** si verifica un modulo con `law [T] compare.opposti(T a, T b) ...`
- **THEN** nessun obbligo riguarda la legge
