# class-blocked-names Specification

## Purpose

Elimina la cattura accidentale di un nome di modulo nelle gerarchie di classi
(`purelexical.cpl`, sezione 17): ogni classe blocca i nomi di modulo usati dai suoi metodi e
nessuna classe della gerarchia può avere un membro con uno di quei nomi.

## Requirements

### Requirement: Una classe blocca i nomi di modulo usati nei suoi metodi
Una classe SHALL bloccare ogni nome nudo letto o assegnato nel corpo di un suo metodo, in un
inizializzatore di attributo (`var T a := e` nel corpo della classe) o nella condizione di un
`with` della classe, quando il nome e' dichiarato al livello del modulo in un punto qualsiasi del
sorgente (`var`, func/proc, class, simbolo di `import`).

#### Scenario: variabile di modulo letta da un metodo
- **WHEN** il modulo dichiara `var int limite := 10` e `class B` ha `func bool ok(int v) result:=v<limite end`
- **THEN** `B` blocca `limite`

#### Scenario: nome dichiarato dal modulo dopo la classe
- **WHEN** un metodo di `B` chiama `aiuto()` e la `func int aiuto()` del modulo è dichiarata dopo `class B`
- **THEN** `B` blocca `aiuto`

#### Scenario: assegnamento a una variabile di modulo
- **WHEN** un metodo di `B` esegue `cont := cont+1` e il modulo dichiara `var int cont`
- **THEN** `B` blocca `cont`

#### Scenario: simbolo di import
- **WHEN** il modulo esegue `import q1` e un metodo di `B` legge `q1.x`
- **THEN** `B` blocca `q1`

#### Scenario: inizializzatore di un membro
- **WHEN** il corpo di `B` dichiara `var int a := limite` fuori da ogni metodo, e nessun metodo di `B` usa `limite`
- **THEN** `B` blocca `limite` (l'inizializzatore si compila come un corpo di metodo): il listing di `cpl2-asm` mostra `CLASSUSE limite`

#### Scenario: condizione di un with della classe
- **WHEN** il corpo di `B` ha `with limite > 0` (con un `var int q` dentro) e nessun metodo di `B` usa `limite`, e `class D(B)` dichiara `var int limite := 5`
- **THEN** la creazione di `D` fallisce con `class <modulo>.D: name 'limite' is blocked by class <modulo>.B (module name used in its methods)`

### Requirement: I nomi locali, i membri e i builtin non si bloccano
Una classe SHALL NOT bloccare un nome che, nel punto d'uso, e' un parametro o una `var` gia'
dichiarata del metodo, o un membro dichiarato nel corpo della classe, anche se il modulo dichiara
lo stesso nome. I builtin non dichiarati dal modulo SHALL NOT essere bloccati.

#### Scenario: parametri, variabili del metodo e membri non sono bloccati
- **WHEN** un metodo di `B` legge un suo parametro `v`, una sua `var t` già dichiarata e un membro `k` dichiarato nel corpo di `B` (anche dopo il metodo), e il modulo dichiara anche `v`, `t` e `k`
- **THEN** `B` non blocca né `v`, né `t`, né `k`

#### Scenario: builtin non dichiarato dal modulo
- **WHEN** un metodo di `B` usa il builtin `At` e il modulo non dichiara `At`
- **THEN** `B` non blocca `At`

### Requirement: CLASSUSE porta i nomi bloccati nel p-code
Il compilatore SHALL emettere `CLASSUSE` (pcode 122) con i nomi bloccati dalla classe separati
da uno spazio, nell'ordine del primo uso e senza ripetizioni, subito prima dell'`ENDCLASS` della
classe. Una classe che non blocca nessun nome SHALL produrre lo stesso p-code di prima, senza
`CLASSUSE`.

#### Scenario: classe con nomi bloccati
- **WHEN** un metodo di `B` usa `limite`, poi `aiuto`, poi di nuovo `limite`, tutti nomi del modulo
- **THEN** il listing di `cpl2-asm` mostra `CLASSUSE limite aiuto` sulla riga che precede `ENDCLASS`

#### Scenario: classe senza nomi di modulo
- **WHEN** i metodi di una classe usano solo parametri, variabili proprie e membri
- **THEN** il p-code della classe non contiene `CLASSUSE` ed è identico a quello prodotto senza questa modifica

### Requirement: I nomi bloccati si accumulano lungo la gerarchia
Una classe SHALL bloccare i nomi propri più quelli bloccati da ciascuna delle sue classi base,
transitivamente; con più classi base SHALL bloccarne l'unione.

#### Scenario: blocco ereditato da un antenato indiretto
- **WHEN** `A` blocca `limite`, `class B(A)` non usa nomi di modulo e `class C(B)` dichiara `var int limite`
- **THEN** la creazione di `C` fallisce perché `limite` è bloccato da `A`

#### Scenario: ereditarietà multipla
- **WHEN** `B1` blocca `x`, `B2` blocca `y` e `class D(B1, B2)` dichiara un membro `y`
- **THEN** la creazione di `D` fallisce perché `y` è bloccato da `B2`

### Requirement: Una classe non può dichiarare un nome bloccato da un antenato
La creazione di una classe SHALL fallire se dichiara un membro (attributo o metodo) con un nome
bloccato da una sua classe base, o se eredita da una base un membro con un nome bloccato da
un'altra base. L'errore SHALL essere riportato come ogni errore a runtime (una riga su stderr
con modulo e riga) con il messaggio `class <classe>: name '<nome>' is blocked by class
<antenato> (module name used in its methods)` e interrompere l'esecuzione.

#### Scenario: la derivata riusa un nome di modulo della base
- **WHEN** `B` blocca `limite` e `class D(B)` dichiara `var int limite := 99`
- **THEN** su stderr compare `<modulo>:<riga>: class <modulo>.D: name 'limite' is blocked by class <modulo>.B (module name used in its methods)` e l'esecuzione termina con codice 1

#### Scenario: la derivata ridefinisce come metodo un nome bloccato
- **WHEN** `B` blocca `aiuto` e `class D(B)` dichiara `func int aiuto()`
- **THEN** la creazione di `D` fallisce con lo stesso messaggio per `aiuto`

#### Scenario: membro ereditato da un'altra base
- **WHEN** `B1` blocca `x`, `B2` ha un membro `x` e il programma dichiara `class D(B1, B2)`
- **THEN** la creazione di `D` fallisce indicando che `x` è bloccato da `B1`

### Requirement: Una classe non può usare come nome di modulo un membro di un antenato
La creazione di una classe SHALL fallire se blocca un nome che è un membro ereditato da una
classe base. L'errore SHALL essere riportato come ogni errore a runtime (una riga su stderr con
modulo e riga) con il messaggio `class <classe>: name '<nome>' is a module name used in its
methods and a member of base class <antenato>` e interrompere l'esecuzione.

#### Scenario: la base ha un membro con il nome di modulo usato dalla derivata
- **WHEN** il modulo dichiara `var int soglia`, `class B` dichiara `var int soglia` e un metodo di `class D(B)` legge `soglia`
- **THEN** su stderr compare `<modulo>:<riga>: class <modulo>.D: name 'soglia' is a module name used in its methods and a member of base class <modulo>.B` e l'esecuzione termina con codice 1

### Requirement: I builtin restano ridefinibili
Un nome che risolve a un builtin perché il modulo non lo dichiara SHALL poter essere dichiarato
come membro da qualunque classe della gerarchia.

#### Scenario: la derivata dichiara un metodo con il nome di un builtin usato dalla base
- **WHEN** un metodo di `B` usa `At`, il modulo non dichiara `At` e `class D(B)` dichiara `func int At()`
- **THEN** la creazione di `D` riesce e il metodo di `B` continua a vedere il builtin quando gira su un'istanza di `B`

### Requirement: I programmi senza conflitti non cambiano
Un programma in cui nessuna classe ha un membro con un nome bloccato nella sua gerarchia SHALL
produrre lo stesso output di prima. Il p-code compilato prima di questa modifica (senza
`CLASSUSE`) SHALL continuare a girare: le sue classi non bloccano nessun nome.

#### Scenario: gerarchia senza conflitti
- **WHEN** `B` blocca `limite`, `class D(B)` dichiara membri con altri nomi e il programma chiama `D().ok(5)`
- **THEN** l'output è quello di prima della modifica e `ok` legge la `limite` del modulo

#### Scenario: p-code vecchio
- **WHEN** si esegue un `.pcd` compilato prima di questa modifica in cui una derivata dichiara un nome usato come nome di modulo da un metodo della base
- **THEN** la classe viene creata come prima, senza errori
