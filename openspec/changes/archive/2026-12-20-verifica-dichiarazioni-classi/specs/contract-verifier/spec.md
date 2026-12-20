## ADDED Requirements

### Requirement: Un p-code con errori di compilazione e' rifiutato

`verify` SHALL rifiutare un `.pcd` la cui ultima riga e' `PCODEEND <n>` con `n` diverso da 0 (il
compilatore l'ha scritto ma ha trovato `n` errori), come fa l'interprete: `verify: <file> has
errors` su stderr, nessun rapporto, codice d'uscita 2.

#### Scenario: lettura di una variabile di modulo in una func pura
- **WHEN** `t.cpl` dichiara `var int k := 1000` e `func int f(int i) pure` con `result := k`, la compilazione fallisce (`'k' is a module variable: a pure func cannot read it`) e lascia `t.pcd`, e si esegue `verify t`
- **THEN** stderr contiene `verify: t.pcd has errors`, stdout e' vuoto e il codice d'uscita e' 2


### Requirement: L'obbligo class sulle dichiarazioni di classe

Per ogni classe non generica dichiarata nel modulo `verify` SHALL produrre l'obbligo `class <Nome>`
sulla riga della fine della dichiarazione, la riga a cui l'interprete segnala un errore di
dichiarazione. L'obbligo SHALL essere dimostrato quando nessuna regola di dichiarazione e' violata,
confutato quando una lo e', non dimostrato quando una base o un'interfaccia non e' una classe del
modulo e nessuna violazione e' certa.

#### Scenario: classe corretta
- **WHEN** il modulo `m` dichiara `class A` con `var int x` alla riga 1 e `end` alla riga 3, e si esegue `verify --all m`
- **THEN** il rapporto contiene `m:3: class A proved`

#### Scenario: base di un altro modulo
- **WHEN** una classe del modulo deriva da `q.A` di un modulo importato e nessuna regola e' violata dai suoi membri
- **THEN** l'obbligo `class` della classe e' `not proved`

### Requirement: La riga error del rapporto

Un obbligo `class` confutato SHALL essere seguito nel rapporto da una riga `  error: <messaggio>`,
con il messaggio che l'interprete darebbe a runtime per la prima regola violata, nell'ordine dei
controlli dell'interprete. Il codice d'uscita SHALL essere 1, come per ogni confutazione.

#### Scenario: la cattura di c3
- **WHEN** `beta` deriva da `alfa` e un suo metodo legge la variabile di modulo `kkk`, `cattura` deriva da `beta` e dichiara `var int kkk`, e si esegue `verify c3`
- **THEN** il rapporto contiene `c3:27: class cattura refuted` seguito da `  error: class c3.cattura: name 'kkk' is blocked by class c3.beta (module name used in its methods)` e il codice d'uscita e' 1

### Requirement: Le regole di ereditarieta' degli attributi

L'obbligo `class` SHALL essere confutato quando la classe dichiara un attributo gia' definito in una
base, ridefinisce come attributo un metodo di una base, eredita lo stesso attributo da due basi
diverse, o eredita due metodi diversi con lo stesso nome da due basi senza ridefinirlo.

#### Scenario: attributo ripetuto
- **WHEN** `A` dichiara `var int x` e `B(A)` dichiara di nuovo `var int x`
- **THEN** l'obbligo `class B` e' confutato con `  error: class m.B: attribute 'x' already defined in base class m.A`

### Requirement: Le regole sulle ridefinizioni

L'obbligo `class` SHALL essere confutato quando la classe ridefinisce senza `pure` un metodo `pure`
di una base, quando ridefinisce un metodo di una base con un metodo dentro un `with` di classe, e
quando un metodo e' generico nella base e non nella classe o viceversa, o ha un numero diverso di
parametri di tipo, o parametri valore diversi per posizione o tipo.

#### Scenario: metodo puro ridefinito
- **WHEN** `A` dichiara `func int f() pure` e `B(A)` ridefinisce `func int f()` senza `pure`
- **THEN** l'obbligo `class B` e' confutato con `  error: class m.B: f redefines a pure method and must be pure`

### Requirement: La forma dei metodi speciali

L'obbligo `class` SHALL essere confutato quando, contando i membri ereditati, `Init` non e' una
proc, `Slice` non e' una func con un parametro, `Storeslice` non e' una proc con due parametri,
`Multislice` non e' una func, `Multistoreslice` non e' una proc con almeno due parametri, `Eq` non
e' una func con un parametro, `Clone` non e' una func senza parametri, o uno di questi e' generico.

#### Scenario: Init func
- **WHEN** una classe `C` dichiara `func int Init()`
- **THEN** l'obbligo `class C` e' confutato con `  error: class m.C: Init must be a proc`

### Requirement: La forma degli accessori

L'obbligo `class` SHALL essere confutato quando `get_x` non e' una func senza parametri, `set_x`
non e' una proc con un parametro, uno dei due e' generico, o `x` e' sia un membro sia un accessore.

#### Scenario: membro e accessore
- **WHEN** una classe `C` dichiara `var int x` e `func int get_x()`
- **THEN** l'obbligo `class C` e' confutato con `  error: class m.C: x is both a member and an accessor`

### Requirement: I tipi degli accessori

Il confronto dei tipi di `get_x` e `set_x` SHALL confutare l'obbligo solo quando i due tipi sono
tipi che `verify` modella e sono diversi; con un tipo non modellato (unione, `with`, alias, classe
di un altro modulo) la regola SHALL non confutare e l'obbligo SHALL essere al piu' `not proved`.

#### Scenario: tipi diversi
- **WHEN** una classe dichiara `func int get_x()` e `proc set_x(str v)`
- **THEN** l'obbligo `class` e' confutato con `  error: class m.C: get_x and set_x have different types (int, str)`

### Requirement: La conformita' a un'interfaccia

L'obbligo `class` SHALL essere confutato quando la classe si dichiara conforme a un'interfaccia del
modulo (`class C <I>`) e non ha, propri o ereditati, tutti i membri di `I` (i nomi con un punto
esclusi).

#### Scenario: membro mancante
- **WHEN** `I` dichiara `proc p()` e `class C <I>` non dichiara `p`
- **THEN** l'obbligo `class C` e' confutato con `  error: class m.C does not implement m.I.p`

### Requirement: Una dichiarazione sbagliata non ferma la verifica

Un obbligo `class` confutato SHALL essere un errore certo: la verifica dell'unita' del modulo e delle
altre unita' SHALL continuare come se la classe fosse dichiarata, e gli obblighi successivi SHALL
essere riportati.

#### Scenario: obblighi dopo la classe
- **WHEN** dopo una classe con un nome bloccato il modulo contiene `assert 1 = 2`
- **THEN** il rapporto contiene sia la confutazione della classe sia `assert refuted`
