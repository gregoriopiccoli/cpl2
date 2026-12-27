# liskov-classes Specification

## Purpose
Di regola la ridefinizione di un metodo tiene la firma della base o dell'interfaccia; una classe `not liskov` lascia che le derivate restringano i membri che dichiara.

## Requirements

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
