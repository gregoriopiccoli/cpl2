## MODIFIED Requirements

### Requirement: Membri vincolati e membri aperti
Un membro di una classe SHALL essere vincolato, a meno che la classe sia dichiarata `not liskov`, il membro non sia dichiarato `liskov`, e il membro sia aperto in ogni base e in ogni interfaccia della classe che lo ha. Una derivata SHALL poter restringere solo un membro aperto.

#### Scenario: la regola normale
- **WHEN** `class Animal` ha `proc Mangia(Cibo c)` e `class Mucca(Animal)` ha `proc Mangia(Erba c)`
- **THEN** la dichiarazione di `Mucca` fallisce, anche senza `-c`

#### Scenario: una classe aperta
- **WHEN** nello stesso programma si scrive `class Animal not liskov`
- **THEN** `Mucca` si dichiara, e dare della carne a una mucca fallisce solo con `-c`

#### Scenario: la derivata chiude di nuovo
- **WHEN** `Animal` e' `not liskov`, `Mucca(Animal)` no, e `class Frisona(Mucca)` ha `proc Mangia(Trifoglio c)`
- **THEN** la dichiarazione di `Frisona` fallisce e il messaggio nomina `m.Mucca`

#### Scenario: aprire sotto una classe normale
- **WHEN** `class A` ha `proc p(int a)`, `class B(A) not liskov` aggiunge `proc q(int a)`, e una derivata di `B` cambia il tipo di `a`
- **THEN** per `q` e' ammesso, per `p` la dichiarazione fallisce

## ADDED Requirements

### Requirement: Un metodo promesso in una classe aperta
In una classe `not liskov` un metodo dichiarato `liskov`, fra i modificatori della firma, SHALL essere vincolato in tutte le derivate, a ogni livello, anche se le derivate sono `not liskov` e non ripetono la parola.

#### Scenario: un metodo promesso e uno aperto
- **WHEN** `class Documento not liskov` ha `proc Numera(int! n) liskov` e `proc Aggiungi(Riga! r)`, e `class Fattura(Documento)` ha `proc Aggiungi(RigaPrezzo! r)`
- **THEN** `Fattura` si dichiara

#### Scenario: la promessa non mantenuta
- **WHEN** `Fattura` ha anche `proc Numera(str! n)`
- **THEN** l'errore e' `class m.Fattura: Numera does not keep the signature of m.Documento.Numera: parameter n is str!, not int! (Numera is 'liskov' in m.Documento)`

#### Scenario: due livelli sotto
- **WHEN** `class Nota(Documento) not liskov` non ridefinisce `Numera`, e `class NotaCredito(Nota)` ha `proc Numera(str! n)`
- **THEN** la dichiarazione di `NotaCredito` fallisce

### Requirement: Un attributo promesso
In una classe `not liskov` un `var` o `const` con `liskov` dopo la lista dei nomi SHALL vincolare tutti gli attributi della lista: nessuna derivata puo' restringerli con `redef`.

#### Scenario: redef vietato
- **WHEN** `class A not liskov` ha `var int x, y liskov` e `class B(A)` ha `redef int! x`
- **THEN** l'errore e' `class m.B: redef x: x is 'liskov' in m.A`

### Requirement: liskov su un membro di una classe normale
In una classe che non e' `not liskov` la parola su un membro SHALL essere ammessa e, senza un motivo, dare lo stesso p-code della dichiarazione senza la parola.

#### Scenario: stesso p-code
- **WHEN** si compilano `class A` con `proc p() liskov` e con `proc p()`, con lo stesso corpo
- **THEN** i due `.pcd` sono identici

### Requirement: Dove si scrive liskov su un membro
La parola SHALL essere ammessa una volta sola, in qualsiasi ordine fra i modificatori di un metodo (prima della freccia) o di una lista di attributi. Negli altri casi SHALL essere un errore di compilazione: `'liskov' is repeated`, `Init cannot be 'liskov'`, `'liskov' is allowed only on a member of a class`.

#### Scenario: con altri modificatori e la freccia
- **WHEN** una classe `not liskov` contiene `proc Close() liskov modifies this Opened >> Closed`
- **THEN** compila, `Close` e' vincolato e la freccia vale

#### Scenario: Init
- **WHEN** una classe contiene `proc Init(int a) liskov`
- **THEN** la compilazione da' `Init cannot be 'liskov'`

#### Scenario: una func di modulo
- **WHEN** un modulo contiene `func int f() liskov`
- **THEN** la compilazione da' `'liskov' is allowed only on a member of a class`

### Requirement: liskov resta un nome
Fuori dai modificatori di un membro `liskov` SHALL restare un nome qualunque, anche di un attributo, di un parametro o di una variabile in una lista `modifies`.

#### Scenario: un attributo di nome liskov
- **WHEN** una classe contiene `var int liskov` e un metodo `proc p(int liskov) modifies this.liskov`
- **THEN** compila, e `liskov` e' un attributo

### Requirement: Membri promessi di un'interfaccia
In `class C <I>` con `I` `not liskov`, dei membri di `I` dichiarati `liskov` SHALL essere controllata la firma o il tipo come per un'interfaccia normale; degli altri SHALL bastare il nome.

#### Scenario: uno si', uno no
- **WHEN** `class I not liskov` ha `proc p(int a) liskov` e `proc q(int a)`, e `class C <I>` ha `proc p(int a)` e `proc q(str a)`
- **THEN** `C` si dichiara; con `proc p(str a)` la dichiarazione fallisce

### Requirement: Il motivo
Dopo `liskov` e dopo `not liskov`, nell'intestazione di una classe, e dopo `liskov` su un membro, SHALL poter seguire `: "testo"`, una costante stringa. Il motivo SHALL NOT cambiare che cosa e' ammesso.

#### Scenario: nei quattro posti
- **WHEN** un programma contiene `class A not liskov : "si esplora"`, `class B liskov : "deciso"`, e in `A` `proc p() liskov : "serve" local` e `var int x liskov : "chiave"`
- **THEN** compila

#### Scenario: non un'espressione
- **WHEN** un programma contiene `class A not liskov : testo`
- **THEN** e' un errore di sintassi

### Requirement: Il motivo nell'errore
Quando una derivata non mantiene un membro vincolato, l'errore SHALL contenere il motivo del membro promesso o, se non c'e', quello della classe che lo vincola.

#### Scenario: motivo del metodo
- **WHEN** `Documento`, `not liskov`, ha `proc Numera(int! n) liskov : "il numero e' fiscale"` e `Fattura` scrive `proc Numera(str! n)`
- **THEN** l'errore finisce con `(Numera is 'liskov' in m.Documento: il numero e' fiscale)`

#### Scenario: motivo della classe
- **WHEN** `class A liskov : "la usano tutti"` ha `proc p(int a)` e una derivata scrive `proc p(str a)`
- **THEN** l'errore finisce con `(allowed only if m.A is 'not liskov'; m.A is 'liskov': la usano tutti)`
