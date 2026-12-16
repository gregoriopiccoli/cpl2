# Spec Delta

## MODIFIED Requirements

### Requirement: Dove si dichiara local
`local` SHALL essere ammesso dopo una dichiarazione `var`/`const` (vale per tutti i nomi della lista)
e dopo i parametri di una func o proc, solo al livello di modulo fuori dai blocchi e nel corpo di una
classe. Altrove SHALL essere l'errore di compilazione contato `'local' is allowed only at module
level and in a class body`. Il p-code dei sorgenti che non usano `local` SHALL restare identico.
Dopo una dichiarazione `var`, `local` e `const` in coda SHALL essere ammessi in qualunque ordine.

#### Scenario: local in una funzione
- **WHEN** si compila `func int f()`, `var int y := 1 local`, `result := y`, `end`
- **THEN** il compilatore esce con codice 1 e riporta alla riga 2 `'local' is allowed only at module level and in a class body`

#### Scenario: local in un blocco
- **WHEN** si compila `if true`, `var int y := 1 local`, `end`
- **THEN** il compilatore esce con codice 1 e riporta alla riga 2 lo stesso errore

#### Scenario: lista di nomi
- **WHEN** si esegue il modulo `m` con `class C`, `var int a, b := 2 local`, `end`, `? C().a`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:4: a is local to class m.C`

#### Scenario: local e const in coda
- **WHEN** si compilano `var int a := 1 local const` e `var int a := 1 const local` al livello del modulo
- **THEN** entrambi compilano con codice 0 e producono lo stesso `.pcd` di `const int a := 1 local`

#### Scenario: local con const in coda in una funzione
- **WHEN** si compila `func int f()`, `var int y := 1 const local`, `result := y`, `end`
- **THEN** il compilatore esce con codice 1 e riporta alla riga 2 `'local' is allowed only at module level and in a class body`
