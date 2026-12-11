# Spec Delta

## ADDED Requirements

### Requirement: I vincoli si controllano alla dichiarazione
Alla dichiarazione di una classe generica un vincolo, anche come alternativa di un'unione o dentro un
`T!`, SHALL essere un errore a runtime sulla riga della dichiarazione, prima che il nome sia
dichiarato, quando è un template (`class <modulo>.<template> is generic: give its type arguments`),
un valore che non è un tipo (`class <modulo>.<nome>: <valore> is not a type`) o un tipo `with`
(`class <modulo>.<nome>: a with type cannot be a constraint`).

#### Scenario: template come vincolo
- **WHEN** si esegue il modulo `m` con `class [T] pila`, `end`, `class [T<pila>] lista`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:3: class m.pila is generic: give its type arguments`

#### Scenario: vincolo che non è un tipo
- **WHEN** si esegue il modulo `m` con `var int k := 3`, `class [T<k>] lista`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:2: class m.lista: 3 is not a type`

#### Scenario: vincolo with
- **WHEN** si esegue il modulo `m` con `class s`, `end`, `type s with this <> nil pieno`, `class [T<pieno>] lista`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:4: class m.lista: a with type cannot be a constraint`

#### Scenario: vincolo istanziato
- **WHEN** si esegue `class [T] pila`, `end`, `class pi(pila[int])`, `end`, `class [T<pila[int]>] lista`, `end`, `? lista[pi]`
- **THEN** stampa `<class m.lista[m.pi]>`
