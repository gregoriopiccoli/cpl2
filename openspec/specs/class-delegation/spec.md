# class-delegation Specification

## Purpose
La delega fra oggetti: una classe che dichiara un'interfaccia `<I>` e un attributo `delegate` riceve da quell'attributo i metodi, gli attributi, gli enum e gli stati di `I` che non scrive.

## Requirements

### Requirement: La dichiarazione di un delegato

Nel corpo di una classe un attributo SHALL poter essere un delegato: `delegate` dopo la lista di un `var`, con gli altri modificatori in qualunque ordine. Il suo tipo SHALL essere una classe, con o senza `!`. Una classe SHALL poter avere piu' delegati. `delegate` non e' una parola riservata.

#### Scenario: un decoratore
- **WHEN** `class ConScrollbar <Finestra>` dichiara `var Finestra! f delegate`
- **THEN** la classe si dichiara senza errori anche se non scrive nessun membro di `Finestra`

#### Scenario: un delegato any
- **WHEN** una classe dichiara `var any f delegate`
- **THEN** la dichiarazione della classe fallisce con un errore che nomina `f`

#### Scenario: fuori da una classe
- **WHEN** a livello di modulo si scrive `var int x delegate`
- **THEN** il compilatore dice `'delegate' is allowed only in a class body`

### Requirement: Le derivate di una classe che delega

Una derivata SHALL inoltrare i membri che la base inoltra. SHALL poter ridefinire un metodo inoltrato, che `inherited()` raggiunge; ridefinire un attributo inoltrato SHALL far fallire la dichiarazione.

#### Scenario: un metodo ridefinito
- **WHEN** `ConScrollbar` inoltra `ridisegna()` e `class Spessa(ConScrollbar)` scrive un `ridisegna()` che chiama `inherited()`
- **THEN** si esegue quello di `Finestra` e poi il resto

### Requirement: Un'interfaccia generica

Un'interfaccia generica istanziata (`<Cella[int]>`) SHALL poter essere inoltrata: il parametro di tipo `T` SHALL valere quello dell'interfaccia.

#### Scenario: una cella decorata
- **WHEN** `class Contata <Cella[int]>` ha `var Cella[int]! dentro delegate` e non scrive `valore`
- **THEN** `ct.valore := 4` scrive nella cella contenuta

### Requirement: L'interfaccia va dichiarata

Una classe con un delegato SHALL dichiarare almeno una classe in `<...>`; altrimenti la dichiarazione SHALL fallire. Si inoltrano solo i membri delle classi scritte li'.

#### Scenario: senza interfaccia
- **WHEN** `class Dec` senza `<...>` dichiara `var Finestra! f delegate`
- **THEN** la dichiarazione della classe fallisce

#### Scenario: un membro fuori dall'interfaccia
- **WHEN** `Speciale` deriva da `Finestra` e aggiunge `proc chiudi()`, e `class Dec <Finestra>` ha `var Speciale! f delegate`
- **THEN** `d.chiudi()` e' un errore a runtime e `d.f.chiudi()` esegue il metodo

### Requirement: I metodi inoltrati

Un metodo dell'interfaccia che la classe non ha, proprio o ereditato, SHALL essere inoltrato al delegato: `s.m(args)` vale `s.f.m(args)`, con gli stessi argomenti e lo stesso risultato. Un metodo che la classe ha SHALL essere il suo.

#### Scenario: un metodo non scritto
- **WHEN** `ConScrollbar` non scrive `sposta(int! dx)` di `Finestra` e si esegue `s.sposta(5)`
- **THEN** si sposta la finestra contenuta in `f`

#### Scenario: un metodo scritto
- **WHEN** `ConScrollbar` scrive `disegna()`, che chiama `f.disegna()` e poi stampa la barra
- **THEN** `s.disegna()` disegna la finestra e poi la barra

### Requirement: Gli attributi inoltrati

Un attributo dell'interfaccia che la classe non ha SHALL essere quello del delegato, in lettura e in scrittura. La classe che delega SHALL NOT averne una copia.

#### Scenario: lettura e scrittura
- **WHEN** `Finestra` ha `var int! width := 100`, `w` e' una `Finestra`, `s` e' `ConScrollbar(w)` e si esegue `s.width := 200`
- **THEN** `w.width` e `s.width` valgono 200

#### Scenario: un altro delegato
- **WHEN** si assegna a `s.f` un'altra finestra con `width` 30
- **THEN** `s.width` vale 30

### Requirement: Gli accessori al posto di un attributo inoltrato

Se la classe scrive `get_x` o `set_x` per un attributo `x` dell'interfaccia, `s.x` SHALL usare l'accessore; la meta' che la classe non scrive SHALL andare al delegato.

#### Scenario: una larghezza diversa
- **WHEN** `ConScrollbar` scrive `func int! get_width()` con `result := f.width + 10` e la finestra e' larga 100
- **THEN** `s.width` vale 110, e `s.width := 50` porta la finestra a 50

### Requirement: Il tipo di un oggetto che delega

Un'istanza di una classe che delega SHALL appartenere alle classi di `<...>`, per `-c`, `is` e `switch type`, e SHALL poter essere a sua volta il delegato di un'altra.

#### Scenario: decoratori annidati
- **WHEN** si esegue `var Finestra! w := ConBordo(ConScrollbar(Finestra()))` con `-c`, e poi `w.width := 7`
- **THEN** l'assegnazione e' accettata e la finestra piu' interna e' larga 7

### Requirement: this nei metodi inoltrati

Nei metodi scritti nella classe che delega `this` SHALL essere la sua istanza. In un metodo inoltrato `this` SHALL essere il delegato.

#### Scenario: un metodo che ne chiama un altro
- **WHEN** `Finestra.ridisegna()` chiama `this.disegna()`, `ConScrollbar` scrive `disegna()` e non `ridisegna()`, e si esegue `s.ridisegna()`
- **THEN** si esegue il `disegna()` di `Finestra`, senza la barra

### Requirement: Lo stesso membro in due delegati

Un membro dell'interfaccia che la classe non ha e che si trova nelle classi di due delegati SHALL far fallire la dichiarazione, con un messaggio che nomina il membro e i due delegati. Se la classe lo scrive non SHALL esserci errore.

#### Scenario: due candidati
- **WHEN** `class C <Lettore>` ha `var Lettore! a delegate` e `var Lettore! b delegate`, e non scrive `leggi()`
- **THEN** la dichiarazione fallisce con un errore che nomina `leggi`, `a` e `b`

#### Scenario: interfacce diverse
- **WHEN** `class Canale <Lettore, Scrittore>` ha `var Lettore! da delegate` e `var Scrittore! verso delegate`
- **THEN** `k.leggi()` va a `da` e `k.scrivi("a")` a `verso`

### Requirement: Un membro che nessuno ha

Un membro dell'interfaccia che non c'e' ne' nella classe ne' nella classe di un delegato SHALL far fallire la dichiarazione con l'errore di oggi. La firma e il tipo di un membro inoltrato SHALL rispettare le stesse regole di uno scritto nella classe.

#### Scenario: un metodo mancante
- **WHEN** `I` ha `proc p()` e ne' `class C <I>` ne' la classe del suo delegato lo hanno
- **THEN** l'errore e' `class m.C does not implement m.I.p`

### Requirement: I metodi speciali inoltrati

`Eq`, `Slice`, `Storeslice`, `Multislice`, `Multistoreslice` e `Call` SHALL essere inoltrati come gli altri metodi. `Init`, `Done`, `Clone` e `Print` SHALL NOT essere inoltrati.

#### Scenario: un indice
- **WHEN** `Lista` ha `func any Slice(int! i)` e `class Vista <Lista>` ha `var Lista! l delegate`
- **THEN** `v[0]` vale `v.l[0]`

#### Scenario: la stampa
- **WHEN** `Finestra` scrive `Print()` e `ConScrollbar` no
- **THEN** `? s` stampa il testo di default di `ConScrollbar`

### Requirement: Gli stati di un oggetto che delega

Uno stato con nome dell'interfaccia che la classe non dichiara SHALL valere quando vale per il delegato, letto come predicato e usato come tipo. Un metodo o un attributo protetto SHALL essere controllato sul delegato.

#### Scenario: uno stato
- **WHEN** `Finestra` ha `with width > 0 Visibile` e la finestra di `s` e' larga 100
- **THEN** `s.Visibile` e `s is Finestra.Visibile` sono `true`

### Requirement: Contratti e invarianti con un delegato

Una chiamata inoltrata SHALL controllare i contratti del metodo del delegato. I nomi del corpo e dei contratti SHALL essere quelli del modulo del metodo, qualunque sia il numero di delegati attraversati. I `post` dell'interfaccia SHALL valere anche per il decoratore, con gli attributi letti come `s.x`. Una chiamata inoltrata o una scrittura inoltrata da fuori SHALL controllare anche gli invarianti del decoratore.

#### Scenario: un accessore che non mantiene il post
- **WHEN** `Finestra.allarga(int! n)` ha `post width = old.width + n`, il decoratore scrive un `get_width` che da' sempre 5, e si esegue `s.allarga(3)` con `-c`
- **THEN** la chiamata fallisce perche' il `post` di `Finestra.allarga` non vale

#### Scenario: un invariante del decoratore
- **WHEN** il decoratore ha `invariant f.width >= 10` e si esegue da fuori `s.width := 3` con `-c`
- **THEN** la scrittura fallisce con l'invariante del decoratore

### Requirement: Un delegato che non si puo' usare

Usare un membro inoltrato quando il delegato e' `nil`, o quando i delegati formano un ciclo, SHALL essere un errore a runtime che nomina il membro.

#### Scenario: un delegato non assegnato
- **WHEN** `Init` non assegna `f` e si legge `s.width`
- **THEN** il programma si ferma con un errore che nomina `width` e `f`

#### Scenario: un ciclo
- **WHEN** si esegue `s.f := s` e poi si legge `s.width`
- **THEN** il programma si ferma con un errore, senza interrompersi in modo anomalo
