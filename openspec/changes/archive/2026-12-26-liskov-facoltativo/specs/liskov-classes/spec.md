## ADDED Requirements

### Requirement: La parola liskov facoltativa
`liskov` nell'intestazione di una classe, nello stesso punto di `not liskov`, SHALL essere facoltativo e dare lo stesso p-code della classe senza la parola. Un altro nome in quel punto SHALL essere l'errore di compilazione `only 'liskov' or 'not liskov' is allowed here, not '<x>'`.

#### Scenario: stesso p-code
- **WHEN** si compilano `class C(A) <I> liskov` e `class C(A) <I>`, con lo stesso corpo
- **THEN** i due `.pcd` sono identici

#### Scenario: una derivata di una classe aperta
- **WHEN** `A` e' `not liskov` e `class B(A) liskov` restringe un parametro di un metodo di `A`
- **THEN** la dichiarazione di `B` e' accettata, e una derivata di `B` deve tenere la firma di `B`

#### Scenario: una parola sbagliata
- **WHEN** un programma contiene `class A liskow`
- **THEN** la compilazione da' `only 'liskov' or 'not liskov' is allowed here, not 'liskow'`
