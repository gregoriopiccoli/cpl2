# liskov-classes Specification

## Purpose
Di regola la ridefinizione di un metodo tiene la firma della base o dell'interfaccia; una classe `not liskov` lascia che le derivate restringano i membri che dichiara.

## Requirements

### Requirement: Membri vincolati e membri aperti
Un membro di una classe SHALL essere vincolato, a meno che la classe sia dichiarata `not liskov` e il membro sia aperto in ogni base e in ogni interfaccia della classe che lo ha. Una derivata SHALL poter restringere solo un membro aperto.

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

### Requirement: La scritta not liskov
`not liskov` SHALL stare nell'intestazione della classe dopo le basi e `<I>`, prima di `native auto`. `liskov` non e' una parola riservata.

#### Scenario: tutte le parti
- **WHEN** un programma contiene `class C(A) <I> not liskov native auto`
- **THEN** compila

#### Scenario: un nome liskov
- **WHEN** un programma contiene `var int liskov := 1` e `? liskov`
- **THEN** stampa `1`

### Requirement: Stessa firma
La ridefinizione di un metodo vincolato SHALL essere dello stesso genere (proc o func) e avere tutti i parametri della base, nello stesso ordine, con lo stesso nome, tipo e modo, e con un default dove la base ne ha uno. `Init` SHALL essere escluso.

#### Scenario: parametro piu' stretto
- **WHEN** `Mucca.Mangia` prende `Erba c` e `Animal.Mangia`, vincolato, prende `Cibo c`
- **THEN** l'errore e' `class m.Mucca: Mangia does not keep the signature of m.Animal.Mangia: parameter c is m.Erba, not m.Cibo (allowed only if m.Animal is 'not liskov')`

#### Scenario: parametro piu' largo
- **WHEN** la derivata scrive `proc Mangia(any c)`
- **THEN** la dichiarazione fallisce: il tipo deve essere lo stesso

#### Scenario: Init
- **WHEN** la base ha `proc Init(int a)` e la derivata `proc Init(str a, int! b)`
- **THEN** la dichiarazione riesce

### Requirement: Il risultato puo' essere piu' stretto
Il tipo del risultato di una func vincolata, quando si ridefinisce, SHALL essere un sottotipo di quello della base.

#### Scenario: risultato piu' stretto
- **WHEN** la base ha `func Cibo! f()` e la derivata `func Erba! f()`
- **THEN** la dichiarazione riesce

#### Scenario: un altro tipo
- **WHEN** la base ha `func int f()` e la derivata `func str f()`
- **THEN** il motivo dell'errore e' `the result is str, not a subtype of int`

### Requirement: Parametri aggiunti
La ridefinizione di un metodo vincolato SHALL poter aggiungere parametri dopo quelli della base, se ognuno ha un default, e' variadico o ha un tipo che accetta `nil`.

#### Scenario: ammessi
- **WHEN** la base ha `proc p(int a)` e tre derivate hanno `p(int a, int! b := 7)`, `p(int a, str r ...)` e `p(int a, int b)`
- **THEN** le tre dichiarazioni riescono, e `x.p(1)` attraverso la base funziona per tutte

#### Scenario: obbligatorio
- **WHEN** una derivata ha `proc p(int a, int! b)`
- **THEN** il motivo dell'errore e' `the added parameter b needs a default value`

### Requirement: redef solo di attributi aperti
`redef` di un attributo vincolato SHALL essere un errore alla dichiarazione della classe.

#### Scenario: vietato
- **WHEN** `class Person` ha `var Person roommate` e `class Man(Person)` ha `redef Man roommate`
- **THEN** l'errore e' `class m.Man: redef roommate: allowed only if m.Person is 'not liskov'`

#### Scenario: ammesso una volta sola
- **WHEN** `Person` e' `not liskov`, `Man` ha `redef Man roommate` e `class Boy(Man)` ha `redef Boy roommate`
- **THEN** `Man` si dichiara e `Boy` fallisce, nominando `m.Man`

### Requirement: Le firme delle interfacce
In `class C <I>` ogni metodo vincolato di `I` SHALL avere in `C` una firma che rispetta le regole di una ridefinizione, e ogni attributo vincolato di `I` lo stesso tipo. Se `I` e' `not liskov` SHALL bastare che i nomi ci siano.

#### Scenario: firma diversa
- **WHEN** `class I` ha `proc p(int a)` e `class C <I>` ha `proc p(str a)`
- **THEN** la dichiarazione di `C` fallisce con il motivo `parameter a is str, not int`

#### Scenario: interfaccia aperta
- **WHEN** `I` e' `not liskov`
- **THEN** la dichiarazione di `C` riesce

### Requirement: I programmi gia' compilati non cambiano
Una classe di un `.pcd` compilato prima della change SHALL essere aperta e SHALL NOT essere sottoposta a queste regole, qualunque sia la sua base. La versione del p-code SHALL restare la stessa.

#### Scenario: un .pcd che restringe
- **WHEN** si esegue senza ricompilare un `.pcd` di prima in cui `Mucca.Mangia` prende `Erba c` e `Animal.Mangia` prende `Cibo c`
- **THEN** il programma da' la stessa uscita di allora

#### Scenario: base ricompilata
- **WHEN** il modulo di `Animal` viene ricompilato e quello di `Mucca` no
- **THEN** `Mucca` si dichiara come prima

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
