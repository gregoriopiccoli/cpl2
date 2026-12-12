## ADDED Requirements

### Requirement: I quantificatori sono approssimati
`verify` SHALL attraversare un quantificatore `all`/`exists` come un ciclo: il suo risultato SHALL
essere un bool sconosciuto su un percorso approssimato, e gli obblighi del predicato SHALL essere
verificati con la variabile del quantificatore come valore qualunque del suo tipo dichiarato. Un
quantificatore SHALL NOT fermare l'unità con `unsupported` e SHALL NOT far dichiarare `proved` o
`refuted` un obbligo che dipende dal suo risultato.

#### Scenario: post con all
- **WHEN** si verifica `func array[int] f(array[int] a)` con `post all int v in result : v > 0` e corpo `result := a`
- **THEN** l'obbligo `post` è `not proved` e `verify` termina senza `unsupported`

#### Scenario: obbligo nel predicato
- **WHEN** si verifica `func bool g(array[int!] a)` con corpo `result := all int! v in a : v + 1 > v`
- **THEN** l'obbligo `operand` di `v + 1` non compare fra i `not proved` (la variabile non è nil)
