# Spec Delta

## ADDED Requirements

### Requirement: I vincoli delle funzioni si controllano alla dichiarazione
Alla dichiarazione di una func, una proc o un metodo generico ogni vincolo SHALL seguire le regole
dei vincoli delle classi generiche (un template, un valore che non è un tipo, un tipo `with`, anche
come alternativa di un'unione o dentro un `T!`), con `func` o `proc` e il nome della funzione nel
messaggio (qualificato dalla classe per un metodo); il nome SHALL non essere dichiarato.

#### Scenario: vincolo che non è un tipo
- **WHEN** si esegue il modulo `m` con `var int k := 3`, `proc [T<k>] f()`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:2: proc m.f: 3 is not a type`

#### Scenario: template come vincolo di un metodo
- **WHEN** si esegue il modulo `m` con `class [T] pila`, `end`, `class C`, `func [U<pila>] int g()`, `result := 0`, `end`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:4: class m.pila is generic: give its type arguments`

#### Scenario: with in un'unione
- **WHEN** si esegue il modulo `m` con `class s`, `end`, `type s with this <> nil pieno`, `type pieno|int misto`, `func [T<misto>] int f()`, `result := 0`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:5: func m.f: a with type cannot be a constraint`

#### Scenario: vincoli validi
- **WHEN** si esegue `class s`, `end`, `type s|int si`, `proc [T<s, si>] f()`, `? T`, `end`, `f[s]()`
- **THEN** stampa `<class m.s>`
