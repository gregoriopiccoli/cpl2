# contract-verifier Specification

## Purpose
Definisce `verify`, il verificatore dei contratti: legge un `.pcd` senza eseguirlo, trasforma
`assert`, `pre`, `post` e i controlli runtime (trabocco, divisione per zero, operandi, tipi) in
obblighi, li chiede a un solver SMT e li riporta come dimostrati, confutati o non dimostrati, senza
mai dimostrare un obbligo che un'esecuzione con `--typecheck` può violare.

## Requirements

### Requirement: Il programma verify
`verify` SHALL prendere un solo percorso di p-code (senza estensione si aggiunge `.pcd`, come
nell'interprete), leggerlo senza eseguirlo e senza scrivere file, e accettare le opzioni
`--all`, `--solver <percorso>` e `--help`/`-h` con lo scanner condiviso `cli.c`. Gli errori d'uso,
di caricamento e del solver vanno su stderr con codice d'uscita 2.

#### Scenario: file assente
- **WHEN** si esegue `./cpl2-verify manca`
- **THEN** su stderr compare `verify: cannot open p-code file: manca.pcd` e il codice d'uscita è 2

#### Scenario: non è p-code
- **WHEN** si esegue `./cpl2-verify prog.cpl`
- **THEN** su stderr compare `verify: prog.cpl is not cpl2 p-code` e il codice d'uscita è 2

#### Scenario: solver assente
- **WHEN** si esegue `./cpl2-verify --solver /non/esiste prog.pcd`
- **THEN** su stderr compare `verify: solver not found: /non/esiste` e il codice d'uscita è 2

#### Scenario: opzione sconosciuta
- **WHEN** si esegue `./cpl2-verify -z prog.pcd`
- **THEN** su stderr compare `unknown option: -z`, poi l'uso, e il codice d'uscita è 2

#### Scenario: help
- **WHEN** si esegue `./cpl2-verify --help`
- **THEN** l'uso, con le opzioni, va su stdout e il codice d'uscita è 0

### Requirement: Il rapporto
`verify` SHALL stampare su stdout, in ordine di riga, una riga `<modulo>:<riga>: <obbligo>
<esito>` per ogni obbligo confutato o non dimostrato, e con `--all` anche per i dimostrati,
seguita, quando il solver ne dà uno, da `  counterexample: <nome> = <valore>, ...`. L'ultima riga
SHALL essere `verify: <p> proved, <r> refuted, <n> not proved`. Il modulo è il nome del file senza
estensione, come negli errori runtime.

#### Scenario: tutto dimostrato
- **WHEN** si verifica un programma `m` con soli obblighi dimostrabili, senza `--all`
- **THEN** stdout contiene solo `verify: <p> proved, 0 refuted, 0 not proved` e il codice d'uscita è 0

#### Scenario: con --all
- **WHEN** si verifica lo stesso programma con `--all`
- **THEN** stdout ha una riga `m:<riga>: <obbligo> proved` per ogni obbligo, poi il riepilogo

### Requirement: Codice d'uscita
Il codice d'uscita SHALL essere 1 quando almeno un obbligo è `refuted`, 0 quando nessuno lo è
(anche con obblighi `not proved`), 2 per gli errori del requisito "Il programma verify".

#### Scenario: un obbligo confutato
- **WHEN** il programma ha un `assert 1 = 2`
- **THEN** il rapporto contiene `assert refuted` e il codice d'uscita è 1

#### Scenario: solo non dimostrati
- **WHEN** il programma ha soli obblighi `proved` e `not proved`
- **THEN** il codice d'uscita è 0

### Requirement: Le funzioni si verificano una alla volta
Ogni `func`, `proc` e metodo, e il codice di livello modulo, SHALL essere verificato da solo:
all'ingresso valgono i tipi dichiarati dei parametri e i `pre`; in uscita si dimostrano i `post`.
I parametri non `@` sono valori fissati; le variabili di modulo lette in una funzione hanno un
valore qualunque del loro tipo dichiarato, salvo le costanti con valore noto (requisito "Le
costanti del modulo nelle funzioni").

#### Scenario: post dimostrato
- **WHEN** si verifica `func int maxi(int! a, int! b)` con `post result >= a and result >= b` e il corpo `if a > b` `result := a` `else` `result := b` `end`
- **THEN** l'obbligo `post` è `proved`

#### Scenario: post confutato
- **WHEN** si verifica `func int f(int! a)` con `post result > a` e il corpo `result := a`
- **THEN** il rapporto contiene `f:<riga>: post refuted` e `  counterexample: a = <n>`

### Requirement: Obblighi aritmetici
Ogni `+`, `-`, `*`, meno unario e `div` fra interi, e l'incremento `FOR_NEXT` di un `for`,
SHALL dare un obbligo `overflow` (il risultato sta in `-9223372036854775808..9223372036854775807`,
la semantica di `interi-64-bit` e `interi-senza-trabocco`), e ogni `/`,
`div` e `mod` fra interi un obbligo `division by zero`.

#### Scenario: meno unario del minimo
- **WHEN** si verifica `func int ass(int! x)` con `post result >= 0` e il corpo `if x < 0` `result := -x` `else` `result := x` `end`
- **THEN** l'obbligo `overflow` di `-x` è `refuted` con `counterexample: x = -9223372036854775808` e il `post` è `proved`

#### Scenario: il pre lo esclude
- **WHEN** la stessa funzione ha `pre x > -9223372036854775808`
- **THEN** tutti i suoi obblighi sono `proved`

#### Scenario: divisione
- **WHEN** si verifica `func int dividi(int! a, int! b)` con il corpo `result := a div b`
- **THEN** `division by zero` è `refuted` con `b = 0` e `overflow` è `refuted` con `a = -9223372036854775808, b = -1`

#### Scenario: incremento di un for
- **WHEN** si verifica `proc fo(int! n)` con `var int i`, `for i := 0 to n`, `end`
- **THEN** il rapporto contiene, alla riga dell'`end`, `overflow not proved` con `possible counterexample: n = 9223372036854775807`

#### Scenario: la barra
- **WHEN** si verifica `func int! media(int! a, int! b)` con il corpo `result := (a + b) / 2`
- **THEN** `/` non ha un obbligo `overflow`, il suo risultato e' un `float` e `type of result` è `refuted`

### Requirement: Obblighi sugli operandi nil
Un operando di `+ - * / div mod`, del meno unario o di `< <= > >=` che può essere `nil` (uno slot
`int` o `bool` senza `!`) o un `bool` SHALL dare un obbligo `operand`: l'operazione su `nil` o su un
`bool` è un errore runtime. Lo stesso per la condizione non bool di `if`/`while`/`not`/`and`/`or` e per `=`/`<>` con
le regole dell'interprete: con almeno un operando `nil` il confronto è sempre definito e non dà
obblighi; fra un int o un bool e un valore di un altro tipo non nil è un errore.

#### Scenario: parametro int senza !
- **WHEN** si verifica `func int inc(int x)` con il corpo `result := x + 1`
- **THEN** l'obbligo `operand` è `refuted` con `counterexample: x = nil`

#### Scenario: bool in aritmetica
- **WHEN** si verifica `func int fb(bool! b)` con il corpo `result := b + 1`
- **THEN** l'obbligo `operand` è `refuted` con `counterexample: b = false`

#### Scenario: escluso dal pre
- **WHEN** la funzione ha `pre x <> nil and x < 9223372036854775807`
- **THEN** tutti i suoi obblighi sono `proved`

#### Scenario: confronto con nil
- **WHEN** si verifica `func bool vuoto(int x)` con il corpo `result := x = nil`
- **THEN** non c'è nessun obbligo `operand`

### Requirement: Obblighi di tipo
Ogni scrittura con un valore (`VAR_STORE`, `STORE`, `STORE_LOCAL`, `STORE_MODULE`, `STORE_RESULT`,
e gli argomenti di una chiamata risolta) in uno slot dichiarato `int`, `bool`, `str`, `float`,
`date`, `datetime`, `clocktime`, `array[...]`, `dict[...]`, `tuple[...]`, con o senza `!`, o con
una classe del modulo (`C`, `C!`), SHALL dare un obbligo `type of <nome>`: il valore appartiene al
tipo con le regole di `--typecheck`. Un `VAR` senza valore non dà obblighi.

#### Scenario: nil in un int!
- **WHEN** si verifica `var int! y := nil`
- **THEN** l'obbligo `type of y` è `refuted`

#### Scenario: int in un bool
- **WHEN** si verifica `var bool b := 1`
- **THEN** l'obbligo `type of b` è `refuted`

#### Scenario: altri generi
- **WHEN** si verificano `var str s2 := 3`, `var array[int] ar := ["a"]` e, con `A` e `K` classi del modulo non imparentate, `var A x := K()`
- **THEN** gli obblighi `type of s2`, `type of ar` e `type of x` sono `refuted`

### Requirement: Gli slot di tipi non modellati
Le scritture in slot di altri tipi (unioni, alias, classi di altri moduli, e i tipi `with` che
`verify` non modella: dentro un'unione o un contenitore, di altri moduli, attributi) SHALL NOT dare
obblighi di tipo: lo slot prende un valore qualunque, con gli effetti di una chiamata. Un valore che
`verify` non conosce (opaco) scritto in uno slot modellato dà un obbligo `not proved`.

#### Scenario: valore opaco
- **WHEN** si verifica `var str s := "a"` seguito da `var int n := s.At("a")`
- **THEN** l'obbligo `type of n` è `not proved`

#### Scenario: uno slot di un'unione
- **WHEN** si verifica `var int|str u := 1` seguito da `assert u = 1`
- **THEN** non c'è un obbligo `type of u` e l'`assert` è `not proved`

### Requirement: Obblighi sui nomi
Una lettura o una scrittura per nome (`LOAD x`, `STORE x`, `LOADREF x`) di un nome che né il modulo
né la funzione dichiarano da nessuna parte (variabili, parametri, `catch`, func, classi, tipi, enum,
simboli di `import` e nomi presi con `from`) SHALL dare un obbligo `name <nome>`: a runtime è `x name
not found`. La lettura di un built-in non dà obblighi; la scrittura di un built-in e `@` di un
built-in sì. Nei metodi non si controlla, perché il nome può essere un campo.

#### Scenario: nome mai dichiarato
- **WHEN** si verifica un modulo che esegue `? zzz` senza dichiarare `zzz`
- **THEN** l'obbligo `name zzz` è `refuted`

### Requirement: Le chiamate risolte usano il contratto
Una chiamata posizionale (`CALL n` senza i flag `N` e `S`; `V` e `P` non contano) a una `func` o
`proc` dichiarata nello stesso modulo, letta con `LOAD_LOCAL`/`LOAD_MODULE`, senza parametri `@` né
variadici, SHALL essere **risolta**: dà un obbligo `pre of <nome>` per ogni suo `pre`, e gli obblighi
`type of` degli argomenti; dopo la chiamata valgono i suoi `post` che parlano solo di parametri,
`result` e `old.` dei parametri.

#### Scenario: pre violato
- **WHEN** `func int dividi(int! a, int! b)` ha `pre b > 0` e il programma esegue `? dividi(1, 0)`
- **THEN** il rapporto contiene `pre of dividi refuted`

#### Scenario: post usato
- **WHEN** il programma esegue `var int m := maxi(3, 5)` e `assert m >= 5`, con `maxi` dello scenario precedente
- **THEN** l'`assert` è `proved`

#### Scenario: chiamata non risolta
- **WHEN** il programma chiama una funzione importata da un altro modulo e poi fa un `assert` sul risultato
- **THEN** l'`assert` è `not proved`

### Requirement: Le istanziazioni di una generica senza vincoli sono risolte
Una chiamata a un'istanziazione esplicita `f[T1, ...](...)` di una func generica del modulo SHALL
essere risolta come le altre, con gli argomenti di tipo al posto dei parametri di tipo, anche quando
la generica ha vincoli, purche' ogni obbligo `constraint T of f` sia certamente vero. Una chiamata
senza argomenti di tipo (inferenza) SHALL essere risolta allo stesso modo quando ogni parametro di
tipo e' dedotto con esattezza dagli argomenti. Una generica con parametri valore resta non risolta.

#### Scenario: istanziazione di una func generica senza vincoli
- **WHEN** `func [T] int uno(T x)` ha `post result = 1` e il modulo esegue `assert uno[int](3) = 1`
- **THEN** l'`assert` è `proved`

#### Scenario: istanziazione di una func generica con vincoli soddisfatti
- **WHEN** `class ordinabile`, `class numero(ordinabile)`, `func [T<ordinabile>] int conta(T x)` ha `post result = 1` e il modulo esegue `assert conta[numero](numero()) = 1`
- **THEN** l'`assert` è `proved`

#### Scenario: chiamata inferita risolta
- **WHEN** `func [T<ordinabile>] int conta(T x)` ha `post result = 1` e il modulo esegue `assert conta(numero()) = 1`
- **THEN** l'`assert` è `proved`

### Requirement: Il risultato di una chiamata risolta
Il risultato di una chiamata risolta SHALL essere un valore del tipo del risultato o `nil`; SHALL
essere non `nil` quando, prima della verifica, `verify` dimostra che nessun percorso del corpo della
func arriva in fondo con `result` ancora `nil`.

#### Scenario: risultato mai nil
- **WHEN** `func int sette()` ha il corpo `result := 7` e `func int usa()` ha il corpo `result := sette() + 1`
- **THEN** il rapporto di `usa` non ha l'obbligo `operand` di `sette() + 1`, mentre con una func che assegna `result` solo in un ramo di un `if` l'obbligo `operand` è `not proved`

### Requirement: Gli effetti delle chiamate
Dopo una chiamata qualsiasi, le variabili di modulo e i valori passati con `@` SHALL avere un
valore qualunque del loro tipo dichiarato, approssimato; le variabili locali e i parametri non `@`
della funzione in verifica restano. Fanno eccezione, nell'unità del modulo, le variabili del modulo
stabili (requisito "Le variabili del modulo stabili").

#### Scenario: variabile di modulo dopo una chiamata
- **WHEN** il codice di modulo esegue `var int g2 := 1`, chiama una `proc p2()` che assegna `g2 := 5` e poi `assert g2 = 1`
- **THEN** l'`assert` è `not proved`

#### Scenario: variabile stabile
- **WHEN** il codice di modulo esegue `var int g := 1`, chiama una `proc p()` che non scrive `g` e poi `assert g = 1`
- **THEN** l'`assert` è `proved`

### Requirement: I cicli senza invariant
In `while`, `repeat`, `for` e `for each` le variabili assegnate nel corpo SHALL avere un valore
qualunque del loro tipo all'ingresso del corpo e all'uscita; nel corpo vale la condizione del
ciclo, dopo il `while` la sua negazione. Gli obblighi nel corpo si dimostrano in questo stato.

#### Scenario: assert dopo un ciclo
- **WHEN** si verifica `proc conta(int! n)` con `pre n >= 0`, `var int! i := 0`, `while i < n` `i := i + 1` `end`, `assert i = n`
- **THEN** l'`assert` è `not proved`, perché senza invariant si sa solo `i >= n`

#### Scenario: obbligo nel corpo
- **WHEN** nello stesso ciclo c'è l'incremento `i := i + 1`
- **THEN** il suo obbligo `overflow` è `proved`, perché nel corpo vale `i < n`

### Requirement: Confutato solo se esatto
Un obbligo SHALL essere `refuted` solo quando il solver trova un controesempio, il percorso che lo
raggiunge non passa da approssimazioni (cicli, `try`, test di tipo non modellati) e l'obbligo non
dipende da valori approssimati; altrimenti SHALL essere `not proved`, con il controesempio come
possibile.

#### Scenario: controesempio dopo un ciclo
- **WHEN** un `assert` falso per qualche valore si trova dopo un `while`
- **THEN** è `not proved` e la riga del controesempio è `  possible counterexample: ...`

### Requirement: Una chiamata approssima i valori, non il percorso
Una chiamata (e ciò che conta come tale: una chiamata non risolta, `LOADX`, `SLICE`,
`LOAD_INHERITED`, un costruttore che non si può seguire...) SHALL rendere approssimati solo i valori che può
cambiare, non il percorso: il controesempio vale **supponendo che ogni chiamata precedente ritorni
normalmente**, come si suppone che ogni controllo implicito precedente passi.

#### Scenario: assert dopo una chiamata non risolta
- **WHEN** si verifica `proc f(int! a, any h)`, `h()`, `assert a > 0`, `end`
- **THEN** l'`assert` è `refuted`: la chiamata non tocca `a`

### Requirement: Un errore certo non ferma la verifica
Quando l'ipotesi "nessun errore" di un obbligo è letteralmente falsa (una costante sbagliata, `nil`
in un `T!`, un'istanza esatta di un'altra classe, un nome mai dichiarato, `assert 1 = 2`), l'obbligo
SHALL essere registrato senza chiudere il percorso: il codice dopo SHALL essere verificato come se
l'errore fosse corretto. Un obbligo dopo un errore certo può quindi essere `refuted` anche se
un'esecuzione reale si ferma prima, al primo.

#### Scenario: due assert falsi
- **WHEN** si verifica `func int ce(int! a)` con corpo `assert 1 = 2`, `assert a > 0`, `result := a`
- **THEN** entrambi gli `assert` sono `refuted`

### Requirement: Il valore dopo un errore certo
Uno slot scritto con un valore certamente sbagliato SHALL prendere un valore qualunque del suo tipo
dichiarato, e il risultato dell'operazione SHALL essere approssimato. Gli errori che dipendono dagli
ingressi SHALL restare esclusi dopo il loro obbligo.

#### Scenario: dopo nil in un int!
- **WHEN** si verifica `func int g()` con corpo `var int! y := nil`, `assert y = nil`, `result := 1`
- **THEN** `type of y` è `refuted` e l'`assert` è `not proved` (dopo, `y` è un int qualunque, mai nil)

### Requirement: Le dimostrazioni sono corrette
`verify` SHALL non dare mai `proved` a un obbligo che un'esecuzione del programma con
`--typecheck` può violare. Un errore runtime che ferma l'esecuzione prima del punto conta come
non-violazione.

#### Scenario: verifica contro l'interprete
- **WHEN** per ogni fixture di `test/verifica/` con un obbligo `refuted` si esegue il programma con il controesempio
- **THEN** l'interprete fallisce nel punto dell'obbligo, con il messaggio del controllo corrispondente

### Requirement: I riceventi delle operazioni non modellate sono oggetti
Un obbligo dopo una chiamata non risolta o un `LOADX`, `STOREX`, `SLICE`, `STORESLICE` si verifica
assumendo che l'operazione finisca normalmente: `verify` SHALL quindi assumere che il chiamato e il
contenitore non siano `nil`, un int o un bool, che a runtime fermerebbero l'esecuzione prima
dell'obbligo, così che il controesempio raggiunga davvero l'obbligo. Un tipo usato come costruttore
resta un ricevente valido; un ricevente certamente `nil` non aggiunge ipotesi.

#### Scenario: chiamata di un parametro
- **WHEN** si verifica `proc f(int! a, any h)`, `h()`, `assert a > 0`, `end`
- **THEN** l'assert è `refuted` con `counterexample: a = 0, h = <other value>`, non con `h = nil`

#### Scenario: il ricevente dopo la chiamata
- **WHEN** si verifica `proc f(any n)`, `n()`, `assert n <> nil`, `end`
- **THEN** l'assert è `proved`

### Requirement: Il test di tipo di switch type
`verify` SHALL modellare `CASE_TYPE` come `IS`: con i tipi `int`, `int!`, `bool`, `bool!` e `any` il
ramo di un `case` SHALL sapere che il selettore ha quel tipo (e i rami successivi che non lo ha); con
gli altri tipi il test SHALL essere un valore booleano sconosciuto e il percorso approssimato. Quando il
selettore è la lettura di una variabile, il fatto vale per la variabile finché non viene riassegnata.

#### Scenario: ramo int di un int|bool
- **WHEN** si verifica `func int f(int|bool v)` con corpo `switch type v`, `case int`, `result := v + 0`, `else`, `result := 0`, `end`
- **THEN** l'obbligo `operand` di `v + 0` è `proved`

#### Scenario: tipo non modellato
- **WHEN** lo stesso `switch type` ha `case str` al posto di `case int`, e nel ramo `result := 1`
- **THEN** `verify` termina senza errori e gli obblighi del ramo sono verificati su un percorso approssimato

### Requirement: I contratti dei blocchi begin sono obblighi
Nell'unità che contiene un blocco `begin` (la funzione o il codice del modulo), ogni `pre` del blocco
SHALL essere un obbligo `pre` nel punto in cui si entra nel blocco, e ogni `post` del blocco un
obbligo `post` all'uscita dal blocco, con `old.x` uguale al valore di `x` all'ingresso del blocco.
Dopo un obbligo il percorso SHALL proseguire assumendolo vero, come per gli altri obblighi.

#### Scenario: pre del blocco confutato
- **WHEN** si verifica un modulo con `var int! n := 0`, `begin`, `pre n > 0`, `? n`, `end`
- **THEN** il rapporto contiene `<modulo>:<riga del pre>: pre refuted`

#### Scenario: post del blocco dimostrato
- **WHEN** si verifica `func int f(int! a)` con `pre a < 100` e corpo `var int! b := a`, `begin`, `post b = old.b + 1`, `b := b + 1`, `end`, `result := b`
- **THEN** l'obbligo `post` del blocco è `proved`

#### Scenario: il pre del blocco come ipotesi dopo
- **WHEN** si verifica `func bool f(int a)` con corpo `begin`, `pre a <> nil`, `end`, `result := a < 3`
- **THEN** l'obbligo `pre` del blocco è `refuted` con `counterexample: a = nil` e l'obbligo `operand` di `a < 3` è `proved`

### Requirement: I contratti dei blocchi non sono testa o coda della funzione
I `pre` e i `post` di un blocco `begin` SHALL NOT far parte della testa (i `pre` usati come `pre of f`
alle chiamate) né della coda (i `post` usati come ipotesi dopo le chiamate) della funzione che lo
contiene, e SHALL NOT essere ipotesi all'ingresso della funzione.

#### Scenario: un blocco nel corpo di una funzione chiamata
- **WHEN** `func int g(int! a)` ha `pre a > 0`, `post result > 0` e nel corpo un `begin` con `pre a > 5`, e il modulo esegue `var int! gg := g(6)`
- **THEN** il rapporto contiene `pre of g proved` e nella funzione `g` l'obbligo `pre` del blocco è `refuted` con `counterexample: a = <n>` e `n` tra 1 e 5

#### Scenario: post della funzione dopo un blocco con post
- **WHEN** `func int h(int! a)` ha `post result = a` e nel corpo un `begin` con `post true`, poi `result := a`, e il modulo esegue `var int! m := h(3)` e `assert m = 3`
- **THEN** l'`assert` è `proved`

### Requirement: I quantificatori sono approssimati
`verify` SHALL attraversare un quantificatore `all`/`exists` come un ciclo: il suo risultato SHALL
essere un bool sconosciuto su un percorso approssimato, e gli obblighi del predicato SHALL essere
verificati con la variabile del quantificatore come valore qualunque del suo tipo dichiarato. Un
quantificatore SHALL NOT fermare l'unità con `unsupported` e SHALL NOT far dichiarare `proved` o
`refuted` un obbligo che dipende dal suo risultato.

#### Scenario: post con all
- **WHEN** si verifica `func array[int] f(array[int] a)` con `post all int v in result : v > 0` e corpo `result := a`
- **THEN** l'obbligo `post` è `not proved` e `verify` termina senza `unsupported`

#### Scenario: obbligo nel predicato
- **WHEN** si verifica `func bool g(array[int!] a)` con corpo `result := all int! v in a : v + 1 > v`
- **THEN** l'obbligo `operand` di `v + 1` non compare fra i `not proved` (la variabile non è nil)

### Requirement: verify accetta le classi con stati

`verify` SHALL analizzare un programma con classi che hanno blocchi `with` senza fermare nessuna
unità come `unsupported`. Le dichiarazioni degli stati e la protezione degli attributi SHALL non
avere effetto sull'analisi. Il pre implicito di un metodo SHALL essere un controllo opaco della
testa: rende il percorso approssimato, quindi non dà mai un `proved` sbagliato, e fa parte della
testa del metodo come i `pre` espliciti.

#### Scenario: classe con stati
- **WHEN** si esegue `./cpl2-verify --all` su un programma con la classe `File` a stati e un `assert 1 + 1 = 2` nel modulo
- **THEN** nessuna riga del rapporto è `unsupported`, e l'`assert` è `proved`

#### Scenario: metodo protetto con un pre esplicito
- **WHEN** un metodo dentro un `with` ha `pre n > 0` e nel corpo `assert n > 0`
- **THEN** l'`assert` è `proved`, perché il pre esplicito resta un'ipotesi dell'unità

### Requirement: verify accetta le funzioni pure

`verify` SHALL analizzare un programma con funzioni `pure` e chiamate con il flag `P` senza fermare
nessuna unità come `unsupported`. Il marcatore di purezza in testa al corpo SHALL non avere
effetto sull'analisi, e il flag `P` SHALL non impedire di risolvere una chiamata (come `V`, a
differenza di `N` e `S`); il controllo di purezza del chiamato non produce obblighi.

#### Scenario: pre di una funzione pura
- **WHEN** si esegue `./cpl2-verify --all` su `func int f(int n) pure`, `pre n >= 0`, `result := n`, `end` e `var int y := f(2)` nel modulo
- **THEN** la chiamata `f(2)` è risolta, `pre of f` è `proved` e nessuna unità è `unsupported`

### Requirement: I parametri variadici sono container
In un'unità, un parametro `T v ...` SHALL essere un array e un parametro `T d*` un dict, mai nil
all'ingresso. Il suo slot SHALL restare del tipo dichiarato senza `!` (`array[T]`, `dict[T]`), come
nell'interprete: assegnargli `nil` nel corpo non è un errore di tipo.

#### Scenario: variadico mai nil
- **WHEN** si verifica `proc p(int v ...)` con `var int! n := v.Len`
- **THEN** il rapporto non ha obblighi aperti su `n`

#### Scenario: nil assegnato al variadico
- **WHEN** si verifica `proc p(int v ...)` con `v := nil`
- **THEN** nessun obbligo è `refuted`

### Requirement: L'accessore Len
`x.Len` su un valore che `verify` sa essere una stringa, un array, un dict o una tupla SHALL essere
un `int` non nil e `>= 0`, senza gli effetti di una chiamata. Il valore SHALL contare come
approssimato: un obbligo che ne dipende non è mai `refuted` per il suo valore.

#### Scenario: lunghezza non negativa
- **WHEN** si verifica `proc p(int v ..., int d*)` con `assert v.Len >= 0` e `assert d.Len >= 0`
- **THEN** i due `assert` sono `proved`

#### Scenario: stringa vuota possibile
- **WHEN** si verifica `proc s(str t)` con `assert t.Len > 0`
- **THEN** l'`assert` è `not proved`

### Requirement: I parametri valore nei metodi delle classi generiche
In un metodo (o inizializzatore) di una classe generica, la lettura di un parametro valore della
classe il cui tipo dichiarato è `int`, `bool` o un tipo base (`str`, `date`, `datetime`,
`clocktime`) SHALL essere un ingresso dell'unità: un valore qualsiasi di quel tipo, mai nil, lo
stesso in ogni lettura dell'unità, e SHALL comparire nei controesempi con il suo nome. Un parametro
valore di un altro tipo (`with`, unione, enum) e il parametro valore di una func generica SHALL
restare opachi.

#### Scenario: dim nel corpo di Init
- **WHEN** si verifica `deptypes.cpl` (`class [T, int dim] vector`, `Init(T values ...)` con `if l>dim raise(...) end` e `for i:=0 to dim-1`, `Slice(int! idx)` e `Storeslice(int! idx, T value)` con `pre 0<=idx<dim`)
- **THEN** gli obblighi delle righe di `Init` sono tutti `proved` e il rapporto è `verify: 5 proved, 1 refuted, 0 not proved`, dove l'unico `refuted` è l'errore voluto `infer n of p` della riga 41 (scenario "valori diversi")

#### Scenario: controesempio con il parametro valore
- **WHEN** si verifica `deptypes.cpl` con `func T Slice(int idx)` e `pre 0<=idx<dim`
- **THEN** l'obbligo `operand` del `pre` è `refuted` con il controesempio `idx = nil, dim = 0`

#### Scenario: un risultato int da dim
- **WHEN** si verifica un metodo `func int! Ultimo()` di `class [T, int dim] vector` con `pre dim > 0` e `result := dim - 1`
- **THEN** l'obbligo `overflow` è `proved`

### Requirement: L'inferenza dei parametri valore
Una chiamata inferita (senza argomenti di tipo) a una func o proc generica del modulo con un
parametro valore `n` scritto nei suoi parametri come argomento di una classe generica del modulo
(`vector[T,n]`) SHALL dare l'obbligo `infer n of <nome>`: i valori di `n` dedotti dalle istanze
passate sono uguali. Un argomento nil SHALL non dedurre niente; un argomento ignoto SHALL rendere
l'obbligo al più `not proved`.

#### Scenario: valori diversi
- **WHEN** si verifica `deptypes.cpl`, con `p(v1, v3)`, `v1 := vector[int,10]()` e `v3 := vector[int,20]()` variabili del modulo, `proc [T,int n] p(vector[T,n] a, vector[T,n] b)`
- **THEN** il rapporto contiene `deptypes:41: infer n of p refuted` e `verify` esce con 1

#### Scenario: valori uguali
- **WHEN** si verifica `p(v1, v2)` con `v1` e `v2` costruite con `vector[int,10]()`
- **THEN** il rapporto non elenca obblighi per quella riga

#### Scenario: istanza scritta da una funzione
- **WHEN** si verifica `p(v1, w)` dove `w` è una variabile del modulo assegnata anche in una proc chiamata prima
- **THEN** l'obbligo `infer n of p` è `not proved`

#### Scenario: argomento nil
- **WHEN** si verifica `p(v1, z)` con `var vector[int,20] z` senza valore
- **THEN** il rapporto non elenca obblighi per quella riga

### Requirement: Le variabili del modulo stabili
Nell'unità del modulo, una chiamata SHALL lasciare invariata una variabile del modulo che nessun
codice fuori dal codice di modulo può scrivere: nessuna scrittura per nome o `@x` nei corpi di func,
proc, classi e predicati `with`, nessuna scrittura `.x` con quel nome, e nessun `import` di un modulo
non nativo nel programma. Le altre variabili del modulo SHALL diventare arbitrarie come prima.

#### Scenario: una variabile che le chiamate non toccano
- **WHEN** si verifica `var int y := f(2)` (con `post result = n`), poi `assert f(3) = 3`, poi `begin y >= 0 >> y = 3` con `y := y + 1`
- **THEN** il `pre` e il `post` del blocco sono `proved`

### Requirement: Il tipo di uno slot dichiarato con un'istanziazione
Scrivere un'istanza costruita con `C[...]()`, con `C` una classe generica del modulo, in uno slot
dichiarato con un'istanziazione di una classe generica del modulo SHALL dare l'obbligo `type of
<nome>`: le due istanziazioni sono la stessa classe (stesso template, valori uguali, tipi uguali).
Un argomento di tipo che `verify` non sa confrontare SHALL rendere l'obbligo al più `not proved`.

#### Scenario: valore diverso
- **WHEN** si verifica `var vector[int,10] v := vector[int,20]()`
- **THEN** l'obbligo `type of v` è `refuted`

#### Scenario: tipo diverso
- **WHEN** si verifica `var vector[int!,10] n := vector[int,10]()`
- **THEN** l'obbligo `type of n` è `refuted`

#### Scenario: stessa istanziazione
- **WHEN** si verifica `var vector[A,10] c := vector[A,10]()` con `A` una classe del modulo
- **THEN** il rapporto non elenca obblighi per quella riga

#### Scenario: in una proc
- **WHEN** si verifica `var vector[int,10] e1 := vector[int,10]()` e `proc q()` con `e1 := vector[int,20]()`
- **THEN** l'obbligo `type of e1` nella proc è `refuted`

#### Scenario: argomento non confrontabile
- **WHEN** si verifica `var vector[numstr,10] u := vector[numstr,10]()` con `type int|str numstr`
- **THEN** l'obbligo `type of u` è `not proved`

### Requirement: Il tipo dichiarato di un'istanziazione vale per i valori
Un valore letto da uno slot dichiarato con un'istanziazione di una classe generica del modulo (una
variabile del modulo in una funzione o dopo una chiamata, un parametro) SHALL essere nil (salvo con
`!`) o un'istanza con quell'istanziazione, e così SHALL contare per `infer n of <nome>` e `type of
<nome>`. Due argomenti non nil SHALL dare valori uguali; se nessun argomento può dedurre `n`, la
chiamata SHALL essere un errore.

#### Scenario: variabili non nil lette in una proc
- **WHEN** si verifica una proc con `p(f1, f3)`, dove `f1 : vector[int,10]!` e `f3 : vector[int,20]!` sono variabili del modulo
- **THEN** l'obbligo `infer n of p` è `refuted`

#### Scenario: variabili annullabili lette in una proc
- **WHEN** si verifica una proc con `p(v1, v3)`, dove `v1 : vector[int,10]` e `v3 : vector[int,20]` sono variabili del modulo
- **THEN** l'obbligo `infer n of p` è `not proved` (con `v1` nil la chiamata deduce 20 e va)

#### Scenario: parametri
- **WHEN** si verifica `proc r(vector[int,10]! a, vector[int,20]! b)` con `p(a, b)`
- **THEN** l'obbligo `infer n of p` è `refuted`

#### Scenario: nessuno deduce
- **WHEN** si verifica `proc r(vector[int,10] a, vector[int,10] b)` con `p(a, b)`
- **THEN** l'obbligo `infer n of p` è `refuted` con il controesempio `a = nil, b = nil`

#### Scenario: nil in uno slot con !
- **WHEN** si verifica una proc con `f1 := nil`, dove `f1 : vector[int,10]!` è una variabile del modulo
- **THEN** l'obbligo `type of f1` è `refuted`

### Requirement: verify accetta leggi e test
`verify` SHALL accettare un programma con dichiarazioni `law`, istruzioni `test` e funzioni che
dichiarano `<f>` senza fermare l'unita' come `unsupported`. Un `test` SHALL essere saltato come
nell'esecuzione senza l'opzione dei test e non SHALL produrre obblighi. Il corpo di una legge non
SHALL essere un'unita' da verificare.

#### Scenario: programma con leggi e test
- **WHEN** `cpl2-verify --all` gira su un modulo con una func astratta, una legge, un'implementazione `<f>`, un `test` e un `assert 1 + 1 = 2` dopo il test
- **THEN** l'`assert` e' `proved` e nessun obbligo riguarda la legge o il test

### Requirement: = e <> su un'istanza contano come una chiamata
`verify` SHALL trattare `=` e `<>` con un operando sinistro che puo' essere un'istanza (un valore
opaco, che non e' certamente nil, int, bool o di un genere di base) come una chiamata: valori di
modulo e parametri per riferimento arbitrari e risultato un bool sconosciuto, perche' `Eq` puo'
eseguire codice qualunque. Gli operandi di cui `verify` conosce il genere (int, bool, nil, stringhe,
date, ...) SHALL restare modellati come oggi.

#### Scenario: un Eq che scrive una variabile di modulo
- **WHEN** `var int k := 0` e' una variabile di modulo, `Eq` della classe `P` esegue `k := 1`, e il modulo esegue `var any u := a = b` seguito da `assert k = 0`
- **THEN** l'obbligo `assert` non e' `proved`

#### Scenario: un confronto fra int non cambia
- **WHEN** una func confronta due parametri `int!` con `=`
- **THEN** il risultato e' modellato come prima, senza effetti

### Requirement: Il risultato di una func T! non e' nil alla fine
Per una func il cui risultato e' dichiarato con un tipo modellato che esclude `nil` (`int!`, `bool!`,
una classe del modulo `C!`, un genere o un contenitore `T!`), `verify` SHALL dare alla fine del corpo
(dopo i `post`) l'obbligo `type of result` "`result` non e' nil", sulla riga dell'`end`, come fa
l'interprete con `--typecheck`.

#### Scenario: un ramo che non assegna
- **WHEN** `func int! g(bool! b)` assegna `result := 1` solo dentro `if b`
- **THEN** il rapporto contiene, sulla riga dell'`end` di `g`, `type of result refuted` con il controesempio `b = false`

#### Scenario: assegnato sempre
- **WHEN** `func int! sette()` ha il corpo `result := 7`
- **THEN** l'obbligo alla fine non compare (e' sempre vero) o e' `proved`

### Requirement: Il risultato delle chiamate rispetta il tipo dichiarato
Il risultato di una chiamata risolta, e quello della chiamata di un valore il cui tipo e' una func
astratta del modulo, SHALL essere un valore del tipo del risultato dichiarato, e SHALL NOT essere
`nil` quando quel tipo esclude `nil`, perche' l'interprete con `--typecheck` ferma la func chiamata
che finirebbe con `result` nil. Un tipo che accetta `nil` SHALL continuare a dare "un valore del tipo
o nil", salvo quanto dimostrano i riassunti.

#### Scenario: la chiamata di un'astratta int!
- **WHEN** `func int! t1(int! i) abstract` e `func int! t3(int! i, t1 f)` con corpo `result := f(i)`
- **THEN** l'obbligo `type of result` di `t3` e' `proved`

#### Scenario: una chiamata risolta int!
- **WHEN** `func int! uno()` e `func int! usa()` con corpo `result := uno() + 1`
- **THEN** l'obbligo `operand` di `uno() + 1` non compare o e' `proved`

### Requirement: verify usa gli invarianti di ciclo
Per un ciclo con invarianti `verify` SHALL: dare un obbligo `invariant` all'ingresso del ciclo (sullo
stato prima del primo test) e uno alla fine di ogni giro (sullo stato del salto all'indietro), sulla
riga dell'invariante; e, alla testa del ciclo, dopo aver reso qualunque cio' che il ciclo scrive,
SHALL assumere gli invarianti come ipotesi.

#### Scenario: un post dimostrato grazie all'invariante
- **WHEN** `func int! conta(int! n)` con `pre n >= 0`, `var int! i := 0`, `while i < n` con `invariant 0 <= i <= n` e corpo `i := i + 1`, poi `result := i` e `post result = n`
- **THEN** l'obbligo `post` e' `proved` e i due obblighi `invariant` sono `proved`

#### Scenario: un invariante che non si conserva
- **WHEN** un ciclo ha `invariant i <= 3` e il corpo incrementa `i` senza limite
- **THEN** l'obbligo `invariant` della fine del giro non e' `proved`

### Requirement: verify e gli invarianti di classe
`verify` SHALL NOT dare obblighi nuovi per gli invarianti di classe: le loro funzioni nascoste SHALL
essere unita' come le altre e `CLASS_INVARIANT` SHALL essere un no-op.

#### Scenario: una classe con invariante
- **WHEN** `cpl2-verify --all` legge un modulo con una classe che ha `invariant saldo >= 0`
- **THEN** non compare nessun obbligo `invariant` per la classe e la verifica delle altre unita' non cambia

### Requirement: verify e gli indici multipli
`verify` SHALL trattare `MULTISLICE n` su un generico del modulo come `GENERIC_INST n` (istanziazioni
risolte, parametri valore) e su ogni altro valore come `SLICE` (opaco), e `MULTISTORESLICE n` come
`STORESLICE` (opaco). Un `.pcd` con questi pcode non SHALL fermare un'unita' come `unsupported`.

#### Scenario: un assert dopo un indice multiplo
- **WHEN** una func del modulo esegue `var array[any] m := [[1]]`, `var any x := m[0, 0]`, `var int k := 2` e `assert k = 2`
- **THEN** `cpl2-verify --all` riporta l'`assert` come `proved`

### Requirement: Le chiamate di una func pura sono una funzione degli argomenti
`verify` SHALL modellare una chiamata risolta di una func pura del modulo con risultato `int`, `int!`,
`bool` o `bool!` come un'applicazione di una funzione degli argomenti (e, se un parametro non e' `int`
o `bool`, dello stato, che cambia a ogni effetto), cosi' che due chiamate con gli stessi argomenti
nello stesso stato abbiano lo stesso risultato. Non e' un'ipotesi: l'esito resta `proved`.

#### Scenario: due chiamate uguali
- **WHEN** il modulo ha `func int sq(int x) pure` con `result := x * x` e `func int g(int y)` con `assert sq(y) = sq(y)`, e si esegue `cpl2-verify --all`
- **THEN** la riga dell'`assert` e' `assert proved`

#### Scenario: uno stato cambiato
- **WHEN** il modulo ha la classe `C` con `var int v`, `func int leggi(C c) pure` con `result := c.v`, e `proc p(C! c)` con `var int a := leggi(c)`, `c.v := c.v + 1`, `assert a = leggi(c)`
- **THEN** l'`assert` non e' `proved`

### Requirement: Le chiamate di un'astratta pura sono una funzione dell'implementazione e degli argomenti
La chiamata di un valore di tipo astratto puro del modulo (con risultato `int`/`bool`) SHALL essere
modellata come un'applicazione della funzione dell'astratta con l'implementazione come primo
argomento: la stessa implementazione con gli stessi argomenti da' lo stesso risultato.

#### Scenario: la stessa implementazione due volte
- **WHEN** il modulo ha `func int distanza(int a, int b) pure abstract` e `func int g(distanza d, int x)` con `assert d(x, 1) = d(x, 1)`, e si esegue `cpl2-verify --all`
- **THEN** la riga dell'`assert` e' `assert proved`

### Requirement: Le leggi a una riga sono ipotesi segnalate
`verify` SHALL usare come ipotesi le leggi a una riga delle func pure e delle astratte pure del
modulo, istanziate sulle applicazioni del loro soggetto nell'unita'. Un obbligo non dimostrato SHALL
essere riprovato con le sole ipotesi sugli attributi (`proved assuming attributes`), poi con le sole
leggi (`proved assuming laws`), poi con entrambe (`proved assuming laws and attributes`), saltando le
query senza ipotesi nuove.

#### Scenario: la simmetria di un'astratta
- **WHEN** il modulo ha `func int distanza(int a, int b) pure abstract`, `law distanza.simmetria(int a, int b) distanza(a, b) = distanza(b, a)` e `func int g(distanza d, int! x, int! y)` con `assert d(x, y) = d(y, x)`, e si esegue `cpl2-verify --all`
- **THEN** la riga dell'`assert` e' `assert proved assuming laws`

#### Scenario: senza la legge
- **WHEN** lo stesso modulo non ha la legge
- **THEN** l'`assert` e' `not proved`

#### Scenario: un argomento fuori dal tipo della legge
- **WHEN** nello stesso modulo con la legge `g` dichiara `int x` (senza `!`)
- **THEN** l'`assert` e' `not proved`, con un controesempio in cui `x` e' nil: la legge, sui soli `int`, non copre `nil`

### Requirement: Le righe con ipotesi si nascondono come le proved
Senza `--all` le righe `proved assuming laws`, `proved assuming attributes` e `proved assuming laws and
attributes` SHALL restare nascoste come le `proved`; il controesempio di un obbligo non dimostrato in
un'unita' con ipotesi SHALL venire dall'ultima query fatta.

#### Scenario: una riga con ipotesi senza --all
- **WHEN** l'unico obbligo di un programma e' `proved assuming attributes` e si esegue `verify` senza `--all`
- **THEN** la riga dell'obbligo non e' stampata e resta solo il riepilogo

### Requirement: Il riepilogo conta le leggi usate
Il riepilogo SHALL contare gli esiti `proved assuming ...` fra
i `proved` e aggiungere dopo `<p> proved` le parti non nulle fra `<l> assuming laws` e `<a> assuming
attributes`, fra parentesi e separate da `, `; il codice di uscita SHALL dipendere solo dai `refuted`.

#### Scenario: un riepilogo con una legge
- **WHEN** l'unico obbligo di un programma e' l'`assert` della simmetria dello scenario "la simmetria di un'astratta"
- **THEN** l'ultima riga e' `verify: 1 proved (1 assuming laws), 0 refuted, 0 not proved` e il codice di uscita e' 0

#### Scenario: un riepilogo con leggi e attributi
- **WHEN** un programma ha un obbligo `proved assuming laws` e due `proved assuming attributes`
- **THEN** il riepilogo contiene `3 proved (1 assuming laws, 2 assuming attributes)` (più gli altri `proved`)

### Requirement: Un p-code con errori di compilazione e' rifiutato

`verify` SHALL rifiutare un `.pcd` la cui ultima riga e' `PCODEEND <n>` con `n` diverso da 0 (il
compilatore l'ha scritto ma ha trovato `n` errori), come fa l'interprete: `verify: <file> has
errors` su stderr, nessun rapporto, codice d'uscita 2.

#### Scenario: lettura di una variabile di modulo in una func pura
- **WHEN** `t.cpl` dichiara `var int k := 1000` e `func int f(int i) pure` con `result := k`, la compilazione fallisce (`'k' is a module variable: a pure func cannot read it`) e lascia `t.pcd`, e si esegue `cpl2-verify t`
- **THEN** stderr contiene `verify: t.pcd has errors`, stdout e' vuoto e il codice d'uscita e' 2

### Requirement: L'obbligo class sulle dichiarazioni di classe

Per ogni classe non generica dichiarata nel modulo `verify` SHALL produrre l'obbligo `class <Nome>`
sulla riga della fine della dichiarazione, la riga a cui l'interprete segnala un errore di
dichiarazione. L'obbligo SHALL essere dimostrato quando nessuna regola di dichiarazione e' violata,
confutato quando una lo e', non dimostrato quando una base o un'interfaccia non e' una classe del
modulo e nessuna violazione e' certa.

#### Scenario: classe corretta
- **WHEN** il modulo `m` dichiara `class A` con `var int x` alla riga 1 e `end` alla riga 3, e si esegue `cpl2-verify --all m`
- **THEN** il rapporto contiene `m:3: class A proved`

#### Scenario: base di un altro modulo
- **WHEN** una classe del modulo deriva da `q.A` di un modulo importato e nessuna regola e' violata dai suoi membri
- **THEN** l'obbligo `class` della classe e' `not proved`

### Requirement: La riga error del rapporto

Un obbligo `class` confutato SHALL essere seguito nel rapporto da una riga `  error: <messaggio>`,
con il messaggio che l'interprete darebbe a runtime per la prima regola violata, nell'ordine dei
controlli dell'interprete. Il codice d'uscita SHALL essere 1, come per ogni confutazione.

#### Scenario: la cattura di c3
- **WHEN** `beta` deriva da `alfa` e un suo metodo legge la variabile di modulo `kkk`, `cattura` deriva da `beta` e dichiara `var int kkk`, e si esegue `cpl2-verify c3`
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

### Requirement: Gli argomenti di un built-in sono obblighi

Una chiamata posizionale (`CALL n` senza i flag `N` e `S`) a un built-in riconosciuto (di `builtin`,
un metodo di un tipo base o contenitore su un ricevente di genere noto, una funzione di un modulo
nativo importato) SHALL dare, per ogni parametro passato, l'obbligo `argument <param> of <f>`:
l'argomento appartiene al tipo del parametro con le regole che l'interprete applica sempre ai
built-in (promozione int -> float compresa).

#### Scenario: nil in un parametro str!
- **WHEN** una `proc p(int! i, str s)` esegue `var int k := At(i, s)`
- **THEN** il rapporto contiene `argument source of At refuted` con controesempio `s = nil` e `argument find of At refuted`

#### Scenario: argomenti giusti
- **WHEN** una `proc r(str s)` esegue `if s <> nil` e dentro `? At(s, "casa")`, e si verifica con `--all`
- **THEN** l'obbligo `argument find of At` e' `proved`

### Requirement: Parametri mancanti e in piu' di un built-in

Un parametro `T!` senza default non passato SHALL dare l'obbligo `argument <param> of <f>` sul
valore `nil`, confutato. Una chiamata con piu' argomenti dei parametri SHALL dare l'obbligo
`arguments of <f>`, confutato (l'interprete: `too many parameters calling <f>`). Sono errori
certi: la verifica continua dopo.

#### Scenario: troppi argomenti
- **WHEN** si esegue `? At("a", "b", 1, 2)`
- **THEN** il rapporto contiene `arguments of At refuted`

#### Scenario: parametro mancante
- **WHEN** si esegue `? At("a")`
- **THEN** il rapporto contiene `argument source of At refuted`

### Requirement: Il risultato di un built-in ha il tipo dichiarato

Il risultato di una chiamata a un built-in riconosciuto SHALL essere un valore qualunque del tipo
del risultato dichiarato nella firma, non `nil` tranne per un risultato `any` e per `file.Open`; un
`proc` da' `nil`.

#### Scenario: risultato int
- **WHEN** una `proc q(str! s)` esegue `var int! k := At("a", s)` e si verifica con `--all`
- **THEN** il rapporto non contiene `type of k not proved` (l'obbligo vale per costruzione e non si elenca)

### Requirement: Le chiamate ai built-in puri non hanno effetti

Una chiamata a un built-in puro SHALL lasciare invariate le variabili di modulo e i valori passati
con `@`. Una chiamata a un built-in non puro (`typecheck`, le funzioni dei moduli `time` e `file`,
i metodi di `File`) SHALL avere gli effetti di una chiamata qualunque.

#### Scenario: variabile di modulo dopo un built-in puro
- **WHEN** il codice di modulo esegue `var int g := 1`, poi `var int k0 := At("a", "casa")`, poi `assert g = 1`, con una `proc` del modulo che assegna `g`
- **THEN** l'`assert` e' `proved`

### Requirement: La tabella dei built-in e' quella dell'interprete

Le firme dei built-in che `verify` conosce SHALL essere quelle che l'interprete stampa per gli
stessi built-in; ogni nome elencato da `Dict` di `builtin`, dei tipi con metodi e dei moduli nativi
SHALL essere nella tabella. Un test della suite di `verify` lo controlla.

#### Scenario: un built-in nuovo
- **WHEN** l'interprete ha un built-in che la tabella di `verify` non ha
- **THEN** `verify_test.sh` fallisce nominando il built-in

### Requirement: Le condizioni di dominio dei built-in sugli interi

Una chiamata a un built-in riconosciuto SHALL dare l'obbligo `pre of <f>` per ogni condizione che
l'interprete controlla nel corpo del built-in e che dipende solo da argomenti interi. L'obbligo
SHALL essere deciso come gli altri: dimostrato o confutato con controesempio.

#### Scenario: codice di Chr
- **WHEN** una `proc p(int! n)` esegue `? Chr(n)`
- **THEN** il rapporto contiene `pre of Chr refuted` con un controesempio fuori da 0..1114111 o nell'intervallo 55296..57343

#### Scenario: data non valida
- **WHEN** il modulo esegue `? MakeDate(2026, 2, 29)`
- **THEN** il rapporto contiene `pre of MakeDate refuted`

#### Scenario: count protetto (str.Left)
- **WHEN** una `proc q(str! s, int! n)` ha `pre n >= 0` ed esegue `? s.Left(n)`, e si verifica con `--all`
- **THEN** l'obbligo `pre of str.Left` e' `proved`

### Requirement: I built-in con condizioni sugli interi

Le condizioni sugli interi SHALL essere quelle di `Chr` (codice valido), `str.Left`/`str.Right`/
`str.Substr` (non negativi), `At`/`RAt` (`occurrence >= 1`), `MakeDate`/`MakeDateTime`/
`MakeClockTime` (data e ora valide), `math.Clamp` (`low <= high`) e delle funzioni di `math` con un
argomento intero fuori dominio (`Sqrt`, `Ln`, `Log`, `Log2`, `Arcsin`, `Arccos`).

#### Scenario: Sqrt di un negativo
- **WHEN** il modulo esegue soltanto `? math.Sqrt(-1)` dopo `import math`
- **THEN** il rapporto contiene `pre of math.Sqrt refuted`

### Requirement: Gli interi che traboccano nei built-in di math

`math.Abs`, `math.Sqr`, `math.Gcd`, `math.Lcm` e `math.Pow` con argomenti interi SHALL dare
l'obbligo `overflow` quando il risultato intero puo' uscire dal range a 64 bit, come gli operatori.

#### Scenario: Abs del minimo
- **WHEN** una `proc r(int! x)` esegue `? math.Abs(x)`
- **THEN** il rapporto contiene `overflow refuted` con controesempio `x = -9223372036854775808`

### Requirement: Le condizioni su valori non modellati

Una condizione di dominio che dipende da un valore che `verify` non modella (la lunghezza di un
array non letterale, il valore di una data, il contenuto di una stringa non costante, un float, la
presenza di una chiave) SHALL dare l'obbligo `pre of <f>`: confutato quando l'errore e' certo
qualunque sia quel valore, altrimenti `not proved`, mai `proved`.

#### Scenario: indice negativo
- **WHEN** una `proc s(array[int]! a)` esegue `a.Insert(-1, 5)`
- **THEN** il rapporto contiene `pre of array.Insert refuted`

#### Scenario: indice qualunque
- **WHEN** una `proc t(array[int]! a, int! i)` ha `pre i >= 0` ed esegue `? a.Remove(i)`
- **THEN** l'obbligo `pre of array.Remove` e' `not proved`

#### Scenario: spostamento enorme
- **WHEN** una `proc u(date! d)` esegue `? d.AddDays(5000000)`
- **THEN** il rapporto contiene `pre of date.AddDays refuted`

### Requirement: Il testo delle costanti stringa e gli array letterali

Per le condizioni sulle stringhe (`find` di `At`/`RAt` non vuoto, `text` di `Asc` non vuoto, il
pattern di `Format` con ogni `[` chiuso) `verify` SHALL usare il testo di una costante stringa; per
`Insert`/`Remove` di un array letterale la sua lunghezza.

#### Scenario: find vuoto
- **WHEN** una `proc v(str! s)` esegue `? At("", s)`
- **THEN** il rapporto contiene `pre of At refuted`

#### Scenario: find costante
- **WHEN** una `proc w(str! s)` esegue `? At("a", s)` e si verifica con `--all`
- **THEN** il rapporto non contiene un obbligo `pre of At` per quella chiamata (vale per costruzione e non si elenca)

### Requirement: Gli errori di dominio esclusi

`verify` SHALL non dare obblighi di dominio per la validita' UTF-8 delle stringhe, per i
contenitori congelati da un `const` e per gli errori del modulo `file` e dei metodi di `File`.

#### Scenario: metodo di una stringa letta da file
- **WHEN** una `proc x(str! s)` esegue `? s.Upper()`
- **THEN** il rapporto non contiene obblighi per quella chiamata

### Requirement: type of x per le unioni

Un'unione le cui alternative sono tutte tipi modellati SHALL essere un tipo modellato per `type of
x`: un valore la soddisfa se soddisfa un'alternativa con le regole dell'assegnazione, e
un'unione con `!` (scritta con un alias: `type int|str ns`, poi `ns!`) esclude nil. Una scrittura in uno slot di un'unione modellata SHALL non avere gli effetti di una
chiamata.

#### Scenario: un float in int|str
- **WHEN** una `proc p(float! x)` esegue `var int|str u := x`
- **THEN** il rapporto contiene `type of u refuted`

#### Scenario: un int in float|str
- **WHEN** una `proc q(int! n)` esegue `var float|str u := n`, poi `assert (u is float)`, e si verifica con `--all`
- **THEN** il rapporto non contiene `type of u` (vale per costruzione) e l'`assert` e' `proved` (l'int e' promosso)

#### Scenario: nil in un'unione con il punto esclamativo
- **WHEN** il modulo dichiara `type int|str ns` e una `proc r(int i)` esegue `var ns! u := i`
- **THEN** il rapporto contiene `type of u refuted` con controesempio `i = nil`

#### Scenario: un'alternativa non modellata
- **WHEN** il modulo dichiara `type int with this > 0 pos` e una `proc s(any x)` esegue `var pos|str u := x`
- **THEN** il rapporto non contiene obblighi `type of u`

### Requirement: type of x per gli alias

Un alias `type <tipo> <nome>` del modulo SHALL essere risolto al suo tipo ovunque il nome sia usato
come tipo, nelle unita' del modulo e nelle sue func.

#### Scenario: alias di un array
- **WHEN** il modulo dichiara `type array[int] ia` e una `proc t(str! s)` esegue `var ia v := s`
- **THEN** il rapporto contiene `type of v refuted`

#### Scenario: alias come parametro
- **WHEN** una `proc u(ia a)` esegue `var array[int] b := a` e si verifica con `--all`
- **THEN** l'obbligo `type of b` e' `proved`

### Requirement: type of x per gli enum del modulo

Un enum del modulo SHALL essere un tipo modellato i cui valori sono i suoi valori dichiarati;
leggere un valore (`colore.rosso`) SHALL non avere effetti.

#### Scenario: un intero in un enum
- **WHEN** il modulo dichiara `enum colore rosso, verde` e una `proc v(int! n)` esegue `var colore c := n`
- **THEN** il rapporto contiene `type of c refuted`

#### Scenario: un valore dell'enum
- **WHEN** una `proc w()` esegue `var colore! c := colore.verde`, poi `assert (c is colore)`, e si verifica con `--all`
- **THEN** il rapporto non contiene `type of c` e l'`assert` e' `proved`

### Requirement: is e switch type per tipi base, enum, unioni e alias

`is` e `switch type` SHALL essere decisi con le regole di `is` (nil appartiene solo ad `any`,
nessuna promozione) anche per i tipi base, gli enum, le unioni e gli alias, senza gli effetti di una
chiamata.

#### Scenario: un int non e' un float
- **WHEN** una `proc x(int! n)` esegue `assert not (n is float)` e si verifica con `--all`
- **THEN** l'obbligo `assert` e' `proved`

#### Scenario: un'unione
- **WHEN** il modulo dichiara `type int|str ns` e una `proc y(str! s)` esegue `assert (s is ns)` e si verifica con `--all`
- **THEN** l'obbligo `assert` e' `proved`

### Requirement: L'obbligo for

All'inizio di ogni `for` (e di un quantificatore su un intervallo) `verify` SHALL dare l'obbligo
`for <i>`: inizio, fine e passo sono interi e il passo e' positivo con `to`, negativo con `downto`.
Alla fine di ogni giro SHALL dare lo stesso obbligo sulla variabile, che deve essere ancora un intero.

#### Scenario: passo nullo
- **WHEN** una `proc p(int! n)` esegue `for int i := 1 to 10 step n` con un corpo qualunque
- **THEN** il rapporto contiene `for i refuted` con controesempio `n = 0` (o un valore negativo)

#### Scenario: passo protetto
- **WHEN** una `proc q(int! n)` ha `pre n > 0` ed esegue `for int i := 1 to 10 step n`, e si verifica con `--all`
- **THEN** l'obbligo `for i` all'inizio del ciclo e' `proved`

#### Scenario: la variabile resa nil
- **WHEN** una `proc r()` esegue `var any i` e poi `for i := 1 to 3` con nel corpo `i := nil`
- **THEN** il rapporto contiene un obbligo `for i` non dimostrato al test del ciclo

### Requirement: L'obbligo for each

All'inizio di ogni `for each` (e di una comprensione o di un quantificatore su una collezione)
`verify` SHALL dare l'obbligo `for each`: ogni collezione e' un array, un dict, una tupla o un enum.
L'obbligo SHALL essere confutato solo quando il genere del valore e' noto e non e' iterabile, e mai
dimostrato quando e' ignoto.

#### Scenario: un intero
- **WHEN** una `proc s(int! n)` esegue `for each int v in n`
- **THEN** il rapporto contiene `for each refuted`

#### Scenario: un array
- **WHEN** una `proc t(array[int]! a)` esegue `for each int v in a`, e si verifica con `--all`
- **THEN** il rapporto non contiene `for each` (vale per costruzione)

#### Scenario: un valore di genere ignoto
- **WHEN** una `proc u(any x)` esegue `for each any v in x.Elementi()` (il risultato di un metodo, di genere ignoto)
- **THEN** l'obbligo `for each` e' `not proved`

### Requirement: Chiave e lunghezze nel for each

Con una variabile di chiave l'obbligo `for each` SHALL richiedere che la collezione non sia una
tupla ne' un enum; nel `for each` parallelo SHALL richiedere che le due collezioni abbiano la stessa
lunghezza, decisa quando entrambe sono letterali appena costruiti, altrimenti `not proved`.

#### Scenario: chiave di una tupla
- **WHEN** una `proc w()` esegue `for each int v, int k in |1, 2|`
- **THEN** il rapporto contiene `for each refuted`

#### Scenario: lunghezze diverse
- **WHEN** il modulo esegue `var any k, v`, poi `var any d := {k: v for each k:v in [1, 2] : [3]}`
- **THEN** il rapporto contiene `for each refuted`

### Requirement: Nomi nei metodi

In un metodo di una classe non generica del modulo, con le basi tutte del modulo, `verify` SHALL dare
l'obbligo `name x` per un nome nudo letto o scritto che non e' della funzione, non e' un membro della
classe (proprio o ereditato), non e' del modulo e non e' un built-in letto; se una classe del modulo
derivata dichiara `x` l'obbligo SHALL essere `not proved`, altrimenti `refuted`.

#### Scenario: un nome che nessuno dichiara
- **WHEN** un metodo `m` di una classe `C` esegue `? nonCe` e nessuno dichiara `nonCe`
- **THEN** il rapporto contiene `name nonCe refuted`

#### Scenario: un membro ereditato
- **WHEN** `class D(C)` ha un metodo che legge `y`, attributo di `C`, e si verifica con `--all`
- **THEN** il rapporto non contiene `name y`

### Requirement: Membri con il punto

Per `o.x` e `o.x := v` con `o` di una classe `C` non generica del modulo, e per `C.x`, `verify` SHALL
dare l'obbligo `member x of C`: `x` e' un membro di `C` (su un'istanza, o un accessore della meta'
usata), non e' `local`, e in una scrittura non e' costante. Su un'istanza costruita con `C()` o sulla
classe l'obbligo SHALL essere deciso; su un valore che puo' essere di una derivata, un `x` assente
SHALL essere `not proved`.

#### Scenario: un membro che manca
- **WHEN** una `proc a()` esegue `var C c := C()` e poi `? c.q`, e `C` non ha `q`
- **THEN** il rapporto contiene `member q of C refuted`

#### Scenario: un parametro
- **WHEN** una `proc b(C! c)` esegue `? c.q`, e `C` non ha `q`
- **THEN** il rapporto contiene `member q of C not proved`

#### Scenario: un membro locale
- **WHEN** `C` dichiara `var int x local` e una `proc d()` esegue `var C c := C()` e `? c.x`
- **THEN** il rapporto contiene `member x of C refuted`

#### Scenario: un accessore in sola lettura
- **WHEN** `C` ha solo `func int get_z()` e una `proc e()` esegue `var C c := C()` e `c.z := 1`
- **THEN** il rapporto contiene `member z of C refuted`

#### Scenario: un metodo assegnato
- **WHEN** `C` ha il metodo `m` e una `proc f()` esegue `var C c := C()` e `c.m := nil`
- **THEN** il rapporto contiene `member m of C refuted`

#### Scenario: un membro che c'e'
- **WHEN** `C` ha l'attributo `y` e una `proc h(C! c)` esegue `c.y := 1`, e si verifica con `--all`
- **THEN** il rapporto non contiene `member y of C`

### Requirement: Lunghezza dei contenitori

`verify` SHALL dare a ogni array, tupla e dict con un'identita' nota una lunghezza simbolica, la
stessa finche' lo stato degli oggetti non cambia: `a.Len` SHALL essere quella lunghezza, e un
letterale appena costruito SHALL avere la lunghezza dei suoi elementi.

#### Scenario: due letture di Len
- **WHEN** una `proc p(array[int]! a)` esegue `assert a.Len = a.Len` e si verifica con `--all`
- **THEN** l'`assert` e' `proved`

### Requirement: L'obbligo index

A ogni `a[i]` e `a[i] := v` su un array o una tupla `verify` SHALL dare l'obbligo `index`: `i` e' un
intero, non negativo e minore della lunghezza. Su un valore di genere noto che non si puo'
indicizzare (una stringa, un intero, `nil`) l'obbligo SHALL essere falso.

#### Scenario: indice protetto
- **WHEN** una `proc q(array[int]! a, int! i)` esegue `if i >= 0 and i < a.Len` e dentro `? a[i]`, e si verifica con `--all`
- **THEN** l'obbligo `index` e' `proved`

#### Scenario: indice qualunque
- **WHEN** una `proc r(array[int]! a, int! i)` esegue `? a[i]`
- **THEN** il rapporto contiene `index refuted` (con `i` negativo)

#### Scenario: letterale corto
- **WHEN** una `proc s()` esegue `var array[int] b := [1, 2]` e `? b[2]`
- **THEN** il rapporto contiene `index refuted`

#### Scenario: indice non intero
- **WHEN** una `proc t(array[int]! a)` esegue `? a["x"]`
- **THEN** il rapporto contiene `index refuted`

#### Scenario: una stringa
- **WHEN** una `proc u(str! s)` esegue `? s[0]`
- **THEN** il rapporto contiene `index refuted`

### Requirement: L'obbligo key

A ogni lettura `d[k]` su un dict `verify` SHALL dare l'obbligo `key`: la chiave c'e'. SHALL essere
dimostrato quando `d.Has(k)` e' vero sullo stesso dict senza effetti in mezzo, o dopo `d[k] := v`;
SHALL essere `refuted` solo su un dict scritto nel codice senza quella chiave costante.

#### Scenario: chiave controllata
- **WHEN** una `proc v(dict[int]! d, str! k)` esegue `if d.Has(k)` e dentro `? d[k]`, e si verifica con `--all`
- **THEN** l'obbligo `key` e' `proved`

#### Scenario: chiave qualunque
- **WHEN** una `proc w(dict[int]! d, str! k)` esegue `? d[k]`
- **THEN** il rapporto contiene `key not proved`

#### Scenario: chiave assente da un letterale
- **WHEN** una `proc x()` esegue `var dict[int] e := {"a": 1}` e `? e["b"]`
- **THEN** il rapporto contiene `key refuted`

### Requirement: Le costanti del modulo nelle funzioni
Una costante del modulo (`const`, o `var ... const`) il cui valore alla dichiarazione è noto in
ogni unità — `nil`, un intero o un booleano letterale, una stringa con il suo testo, un valore non
nil di genere `float`, `date`, `datetime` o `clocktime` — SHALL essere letta in una func o proc con
quel valore, esatto. Una costante con un altro valore, o di un tipo `with`, SHALL restare un valore
qualunque del suo tipo dichiarato, come una variabile.

#### Scenario: una costante intera
- **WHEN** il modulo dichiara `const int zzz := 100` e si verifica `func int! g(int! i)` con il corpo `result := i + zzz`
- **THEN** l'obbligo `operand` della riga è `proved`, l'obbligo `overflow` è `refuted` con `  counterexample: i = <n>` e nessun controesempio nomina `zzz`

#### Scenario: una costante stringa vuota
- **WHEN** il modulo dichiara `const str s := ""` e una `proc p(str! t)` esegue `? At(s, t)`
- **THEN** il rapporto contiene `pre of At refuted`

#### Scenario: una costante calcolata
- **WHEN** il modulo dichiara `const int k := f()`, con `f` una func di risultato `int`, e una func esegue `result := k + 1`
- **THEN** l'obbligo `operand` è `not proved`, come per una variabile

#### Scenario: una costante letta per nome
- **WHEN** una func dichiarata prima di `const int zzz := 100` legge `zzz` e il modulo la chiama dopo la dichiarazione
- **THEN** la lettura vale `100` come nelle func dichiarate dopo

### Requirement: Le costanti del modulo non cambiano dopo una chiamata
Una costante del modulo letta con il suo valore noto SHALL mantenerlo dopo ogni chiamata, ciclo o
`try` della funzione in verifica, e SHALL NOT comparire fra gli ingressi di un controesempio.

#### Scenario: costante dopo una chiamata
- **WHEN** il modulo dichiara `const int k := 3` e una func esegue `q()` (una proc qualsiasi) e poi `assert k = 3`
- **THEN** l'`assert` è `proved`

### Requirement: Le costanti del modulo nei metodi
In un metodo una costante del modulo con valore noto SHALL valere quel valore quando la classe
blocca il nome (lo usa nudo, per cui nessuna classe della gerarchia può avere un membro con quel
nome); altrimenti SHALL restare un valore qualunque del suo tipo.

#### Scenario: costante in un metodo
- **WHEN** il modulo dichiara `const int lim := 10` e un metodo della classe `C` esegue `assert lim > 0`
- **THEN** l'`assert` è `proved`

### Requirement: Le chiamate ai metodi su un ricevente esatto sono risolte
Una chiamata posizionale `o.m(args)` (`CALL n` senza i flag `N` e `S`) SHALL essere risolta come una
chiamata a una func del modulo quando `o` è certamente un'istanza di una classe `C` non generica del
modulo con una tabella dei membri nota, e `m` è un suo metodo non generico, senza parametri `@` né
variadici, con almeno tanti parametri quanti argomenti. Il metodo SHALL essere quello che l'interprete
esegue per `C`, e i suoi obblighi si chiamano `pre of <D>.m`, con `D` la classe che lo dichiara.

#### Scenario: pre di un metodo violato
- **WHEN** la classe `A` ha `func int m(int! x)` con `pre x > 0` e una proc esegue `var any a := A()` e `? a.m(0)`
- **THEN** il rapporto contiene `pre of A.m refuted`

#### Scenario: post di un metodo usato
- **WHEN** `m` ha anche `post result = x + 1` ed è `pure`, e la proc esegue `assert a.m(1) = 2`
- **THEN** l'`assert` è `proved`

#### Scenario: metodo ereditato
- **WHEN** `B` deriva da `A` senza ridefinire `m` e la proc esegue `var B b := B()` e `? b.m(0)`
- **THEN** il rapporto contiene `pre of A.m refuted`

#### Scenario: metodo ridefinito
- **WHEN** `D` deriva da `A` e ridefinisce `m` senza `pre`, e la proc esegue `var D d := D()` e `? d.m(0)`
- **THEN** il rapporto non contiene `pre of A.m` per quella chiamata

#### Scenario: argomento di tipo sbagliato
- **WHEN** la proc esegue `? a.m(nil)` con `a := A()`
- **THEN** il rapporto contiene `type of x refuted`

### Requirement: this nel metodo chiamato è il ricevente
Nella testa e nella coda di un metodo di una chiamata risolta `this` SHALL essere il ricevente della
chiamata.

#### Scenario: pre su this
- **WHEN** un metodo `proc solo()` di `A` ha `pre this is B`, con `B` una derivata di `A`, e una proc esegue `var A a := A()` e `a.solo()`
- **THEN** il rapporto contiene `pre of A.solo refuted`

#### Scenario: pre su this rispettato
- **WHEN** la proc esegue `var B b := B()` e `b.solo()`
- **THEN** l'obbligo `pre of A.solo` di quella chiamata non è `refuted` né `not proved` (vale per costruzione e con `--all` è `proved` o non è elencato)

### Requirement: Leggere un metodo di un ricevente esatto non esegue codice
`o.m`, con `o` certamente un'istanza di una classe non generica del modulo e `m` un suo metodo, SHALL
NOT avere gli effetti di una chiamata: le variabili del modulo restano come sono.

#### Scenario: variabile del modulo dopo la lettura di un metodo
- **WHEN** una proc del modulo assegna `g := 2` (quindi `g` non è stabile) e il codice di modulo esegue `var int g := 1`, `var A a := A()`, `var any f := a.m` e poi `assert g = 1`
- **THEN** l'`assert` è `proved`

### Requirement: I tipi del modulo nei metodi
In un metodo di una classe non generica del modulo, una classe, un alias o un enum del modulo letto per
nome SHALL essere quel tipo quando la classe blocca il nome (lo usa nudo nei suoi metodi), come nelle
func del modulo; altrimenti SHALL restare un tipo ignoto.

#### Scenario: is con una classe del modulo in un metodo
- **WHEN** un metodo di `A` esegue `assert is(this, A)`
- **THEN** l'`assert` è `proved`

### Requirement: L'aritmetica dei float
Con operandi non nil di cui `verify` sa che sono `float`, o un `float` e un `int`, `+ - * / mod`, il meno
unario e i confronti `= <> < <= > >=` SHALL dare l'obbligo `operand` dimostrato, nessun obbligo
`overflow` né `division by zero`, e un risultato `float` non nil (un `bool` per i confronti). `div`
con un operando `float` SHALL essere un errore certo `operand`.

#### Scenario: sottrazione di float
- **WHEN** si verifica `func float! f(float! a, float! b)` con il corpo `result := a - b`
- **THEN** con `--all` nessun obbligo della riga è `not proved` o `refuted`

#### Scenario: argomento float di un built-in
- **WHEN** il corpo è `result := math.Hypot(a - b, a + b)`
- **THEN** gli obblighi `argument x of math.Hypot` e `argument y of math.Hypot` non sono `not proved`

#### Scenario: mod con un float
- **WHEN** una func esegue `? a mod 2` e poi `? a div 2` con `float! a`
- **THEN** la prima riga non ha obblighi `refuted` né `not proved` e la seconda ha `operand refuted`

### Requirement: Stringhe e date negli operatori
Con operandi non nil di genere noto, `str + str` SHALL dare una stringa non nil e i confronti fra
stringhe, fra `date`/`datetime` (in ogni ordine) e fra due `clocktime` SHALL dare un `bool`, senza
obbligo `operand` non dimostrato. Le altre combinazioni di genere noto (`str + int`, `-` su una
stringa, aritmetica sulle date) SHALL essere errori certi `operand`.

#### Scenario: concatenazione
- **WHEN** una func esegue `result := s + "x"` con `str! s` e risultato `str!`
- **THEN** né `operand` né `type of result` sono `not proved`

#### Scenario: stringa più intero
- **WHEN** una func esegue `? s + 1` con `str! s`
- **THEN** il rapporto contiene `operand refuted`

### Requirement: Il tipo dichiarato degli attributi
`o.x`, con `o` un'istanza di una classe non generica del modulo con tabella dei membri nota e `x` un
suo attributo non `local` di tipo modellato, SHALL essere un valore del tipo dichiarato di `x`, `nil`
compreso, su qualunque ricevente. In un metodo della classe, un nome nudo che è un attributo (non un
parametro né una variabile locale) SHALL essere l'attributo di `this`.

#### Scenario: un attributo float letto da un parametro
- **WHEN** `class point` dichiara `var float x` e una func con parametro `point! p` esegue `? p.x + 1`
- **THEN** l'obbligo `operand` è `not proved` con un controesempio in cui l'attributo è nil, e nessun `overflow` è elencato

#### Scenario: un attributo nudo in un metodo
- **WHEN** un metodo di `point` esegue `? x + 1.0`
- **THEN** l'obbligo `operand` è come nello scenario precedente

### Requirement: Gli attributi non nil con un valore iniziale
Un attributo dichiarato `T!` con un valore iniziale nel corpo della classe SHALL essere non nil quando
è letto fuori dagli inizializzatori della classe. Su un'istanza esatta di una classe del modulo i cui
inizializzatori, in tutta la gerarchia, non chiamano codice è un fatto; altrimenti SHALL essere
un'ipotesi segnalata: l'esito di un obbligo dimostrato solo grazie a lei è `proved assuming attributes`.

#### Scenario: euclidea
- **WHEN** `point` dichiara `var float! x := 0.0, y := 0.0` e si verifica con `--all` `func float euclidea(point! x, point! y)` con il corpo `result := math.Hypot(x.x - y.x, x.y - y.y)`
- **THEN** gli obblighi `operand` e `argument ... of math.Hypot` sono `proved assuming attributes` e nessuno è `not proved`

#### Scenario: un'istanza esatta
- **WHEN** la classe `point` non ha altri inizializzatori e una proc esegue `var point p := point()` e `? p.x - 1.0`
- **THEN** l'obbligo `operand` è `proved`

#### Scenario: senza valore iniziale
- **WHEN** `point` dichiara `var float! x` senza valore e una func con parametro `point! p` esegue `? p.x - 1.0`
- **THEN** l'obbligo `operand` è `proved assuming attributes`

### Requirement: Il valore di un attributo dipende dall'oggetto e dallo stato
Due letture dello stesso attributo dello stesso oggetto senza scritture né chiamate in mezzo SHALL dare
lo stesso valore. Dopo una scrittura precisa `o.x := v` SHALL valere `o.x = v`; gli altri attributi,
le lunghezze e le chiavi dei contenitori SHALL restare quelli di prima. Dopo la scrittura di un altro
oggetto, di un contenitore o di una variabile di modulo, un attributo SHALL restare solo se l'oggetto è
`this` o costruito nell'unità, e la sua classe ha l'attributo di suo, non inoltrato.

#### Scenario: lettura dopo scrittura
- **WHEN** un metodo di `C` (con `var int n`) esegue `n := 3` e poi `assert n = 3`
- **THEN** l'`assert` è `proved`

#### Scenario: due letture
- **WHEN** una func con parametro `C! c` esegue `assert c.n = c.n`
- **THEN** l'`assert` è `proved`

#### Scenario: un altro oggetto
- **WHEN** un metodo di `C` con parametro `C! altro` esegue `n := 1`, `altro.n := 2` e poi `assert n = 1`
- **THEN** l'`assert` non è `proved`: `altro` può essere `this`

#### Scenario: un oggetto che può delegare
- **WHEN** una proc con `Conto! p` e `any collega` costruisce `n`, chiama `collega(p, n)`, salva `p.saldo` in `prima`, scrive `n.saldo := 1000` e poi ha `assert p.saldo = prima`
- **THEN** l'`assert` è `not proved`, perché `p` può essere un oggetto che delega a `n`

### Requirement: Scritture precise e scritture come una chiamata
Una scrittura di un attributo SHALL essere precisa quando è su `this` in un metodo della classe (nuda o
con `this.`) oppure su un'istanza esatta di una classe del modulo senza invarianti in tutta la
gerarchia, e l'attributo non è protetto da uno stato. Ogni altra scrittura SHALL essere seguita dagli
effetti di una chiamata, perché l'interprete può eseguire codice (invarianti, stati).

#### Scenario: un parametro scritto da fuori
- **WHEN** una proc con parametro `C! c` esegue `c.n := 3` e poi `assert c.n = 3`
- **THEN** l'`assert` è `not proved`

#### Scenario: un'istanza esatta scritta da fuori
- **WHEN** una proc esegue `var C c := C()`, `c.n := 3` e poi `assert c.n = 3`
- **THEN** l'`assert` è `proved`

### Requirement: Le chiamate cambiano gli attributi
Dopo una chiamata risolta gli attributi con un nome che il codice chiamato può scrivere, su qualunque
oggetto, SHALL avere un valore qualunque del loro tipo, approssimato; gli altri SHALL restare com'erano.
Il codice chiamato comprende le chiamate che fa, gli invarianti e i `post` ereditati. Dopo una chiamata
che esegue codice sconosciuto SHALL cambiare ogni attributo.

#### Scenario: un attributo che la chiamata non scrive
- **WHEN** una proc costruisce `l` con `c` uguale a `colore.verde`, chiama `l.gira()` che scrive solo `giri`, poi `assert l.c = colore.verde`
- **THEN** con `--all` l'`assert` è `proved`

#### Scenario: attributo dopo una chiamata
- **WHEN** un metodo di `C` esegue `n := 1`, poi chiama una `proc q()` del modulo, poi `assert n = 1`
- **THEN** l'`assert` è `not proved`

#### Scenario: un attributo scritto dalla chiamata
- **WHEN** una proc costruisce `l`, chiama `l.gira()` che esegue `giri := giri + 1`, poi `assert l.giri = 1`
- **THEN** l'`assert` è `not proved`

#### Scenario: lo stesso oggetto con un altro nome
- **WHEN** una proc mette `l` nella variabile del modulo `salvato`, chiama una proc che esegue `salvato.c := colore.blu`, poi `assert l.c = colore.verde`
- **THEN** l'`assert` non è `proved`

#### Scenario: codice sconosciuto
- **WHEN** una proc con un parametro `any f` costruisce `l`, chiama `f(l)`, poi `assert l.c = colore.verde`
- **THEN** l'`assert` è `not proved`

### Requirement: Gli oggetti nuovi
`C()`, con `C` una classe del modulo senza `Init` né valori iniziali degli attributi in tutta la
gerarchia, SHALL dare un oggetto diverso da ogni oggetto raggiungibile dallo stato prima della
costruzione, con tutti gli attributi `nil`.

#### Scenario: attributo di un oggetto nuovo
- **WHEN** una proc esegue `var C c := C()` (con `var int n`, nessun valore iniziale) e poi `assert c.n = nil`
- **THEN** l'`assert` è `proved`

#### Scenario: un oggetto nuovo non è un parametro
- **WHEN** un metodo di `C` esegue `n := 1`, `var C b := C()`, `b.n := 2` e poi `assert n = 1`
- **THEN** l'`assert` è `proved`

### Requirement: Gli attributi all'ingresso sono ingressi
Un attributo letto nella versione dello stato d'ingresso dell'unità, di un oggetto che è un ingresso
(parametro, `this`, variabile del modulo), SHALL comparire nel controesempio come `<ingresso>.<x> =
<valore>`. Un obbligo che ne dipende SHALL poter essere `refuted` quando la classe dichiarante non ha
invarianti in tutta la gerarchia; altrimenti SHALL essere al più `not proved`.

#### Scenario: un attributo nel controesempio
- **WHEN** una func con parametro `C! c` (`var int n`, nessun invariante) esegue `assert c.n > 0`
- **THEN** il rapporto contiene `assert refuted` e un controesempio con `c.n = <valore>`

#### Scenario: una classe con un invariante
- **WHEN** `C` ha `invariant n > 0` e la func esegue `assert c.n > -5`
- **THEN** l'`assert` non è `refuted`

### Requirement: Lo stato vale all'ingresso di un metodo protetto
In un metodo scritto dentro uno stato di una classe non generica del modulo, `verify` SHALL assumere
all'inizio del corpo che `this` sia nello stato, cioè che le condizioni `with` della catena, dalla più
esterna, valgano su `this`. La condizione SHALL essere valutata eseguendo le funzioni nascoste
`with.<k>` con `this` legato al ricevente, senza registrarne gli obblighi.

#### Scenario: un indice protetto dallo stato
- **WHEN** una classe `Pila` con `var array[int] dati := []` ha `with dati.Len > 0 NonVuota` e dentro `func int cima()` con `result := dati[dati.Len - 1]`
- **THEN** l'obbligo `index` della riga di `result` è `proved`

### Requirement: L'obbligo state of a una chiamata su un'istanza esatta
Una chiamata `o.m(...)` di un metodo dentro uno stato, con `o` un'istanza esatta di una classe non
generica del modulo, SHALL dare l'obbligo `state of C.m` (`C` la classe che dichiara il metodo) sulla
riga della chiamata, vero quando `o` è nello stato; un controesempio SHALL fermare l'interprete con
`m: the instance is not in state <modulo>.C.<Nome>`.

#### Scenario: un metodo chiamato fuori dallo stato
- **WHEN** una classe `Conto` con `var int saldo := 0` ha `with saldo > 0 Attivo` e dentro `proc preleva(int n)`, e una proc esegue `var Conto c := Conto()` e `c.preleva(1)`
- **THEN** il rapporto contiene `state of Conto.preleva refuted`

#### Scenario: un metodo chiamato nello stato
- **WHEN** `Conto` ha anche `proc versa() >> Attivo` (fuori dallo stato) e la proc esegue `var Conto c := Conto()`, `c.versa()`, `c.preleva(1)`
- **THEN** con `--all` il rapporto contiene `state of Conto.preleva proved`

### Requirement: L'obbligo state of su un ricevente non esatto
Una chiamata di un metodo dentro uno stato su un ricevente che può essere di una classe derivata (un
parametro, un attributo, `this`, `m()` nudo in un metodo) SHALL dare l'obbligo `state of C.m`, che
SHALL essere `proved` quando il ricevente è certamente nello stato e altrimenti `not proved`, mai
`refuted`; la chiamata SHALL restare opaca come prima.

#### Scenario: un parametro qualunque
- **WHEN** una proc `usa(Pila! q)` esegue `? q.cima()`
- **THEN** il rapporto contiene `state of Pila.cima not proved`

#### Scenario: un parametro controllato
- **WHEN** la proc esegue `if q.NonVuota` e nel ramo `? q.cima()`
- **THEN** con `--all` l'obbligo `state of Pila.cima` di quella riga è `proved`

### Requirement: Il predicato di uno stato
`o.Nome`, con `o` un'istanza di una classe non generica del modulo e `Nome` uno stato della classe (o
di una sua base), e `Nome` nudo in un metodo della classe, SHALL essere il valore `bool` non nil della
catena dello stato sul ricevente, senza gli effetti di una chiamata.

#### Scenario: il predicato dopo una transizione
- **WHEN** una proc esegue `var Conto c := Conto()`, `c.versa()` e `assert c.Attivo`
- **THEN** con `--all` l'obbligo `assert` è `proved`

#### Scenario: il predicato falso
- **WHEN** una proc esegue `var Conto n := Conto()` e `assert n.Attivo`
- **THEN** il rapporto contiene `assert refuted`

### Requirement: Lo stato come tipo
`C.Nome` SHALL essere un tipo modellato: un valore vi appartiene se è un'istanza di `C` (o di una
derivata) nella catena dello stato. `type of x` SHALL usarlo (nil compreso, come per `C`), `is` e
`switch type` con la regola di `is`, e un parametro dichiarato `C.Nome` SHALL essere all'ingresso nil
o un'istanza nello stato.

#### Scenario: una variabile di tipo stato
- **WHEN** una proc esegue `var Conto.Attivo v := Conto()`
- **THEN** il rapporto contiene `type of v refuted`

#### Scenario: un parametro di tipo stato
- **WHEN** una proc `mostra(Pila.NonVuota! q)` esegue `? q.cima()`
- **THEN** con `--all` l'obbligo `state of Pila.cima` è `proved`

### Requirement: Sottotipi fra stati
Uno stato annidato SHALL essere un sottotipo certo dello stato che lo contiene, e ogni stato della sua
classe e delle basi di questa; `type of x` fra tipi di questo genere SHALL essere dimostrato senza
valutare la catena.

#### Scenario: uno stato annidato in uno più largo
- **WHEN** una proc con un parametro `Pila.Piena! a` (`Piena` annidato in `NonVuota`) esegue `var Pila.NonVuota b := a`
- **THEN** con `--all` l'obbligo `type of b` è `proved`

### Requirement: La scrittura di un attributo protetto
Una scrittura di un attributo dichiarato dentro uno stato (`o.x := v`, `this.x := v`, `x := v` nudo in
un metodo) SHALL dare l'obbligo `state for x`, vero quando il ricevente è nello stato prima della
scrittura; un controesempio SHALL fermare l'interprete con `x: the instance is not in state ...`.

#### Scenario: un attributo scritto fuori dallo stato
- **WHEN** una classe `Porta` con `var bool aperta := false` ha `with aperta Aperta` con dentro `var str ospite`, e una proc esegue `var Porta p := Porta()` e `p.ospite := "Anna"`
- **THEN** il rapporto contiene `state for ospite refuted`

### Requirement: Una scrittura protetta può essere precisa
Una scrittura di un attributo protetto SHALL seguire le regole delle altre scritture di attributi
(precisa su `this` o su un'istanza esatta senza invarianti) quando la valutazione della catena non
esegue chiamate opache; altrimenti SHALL essere seguita dagli effetti di quelle chiamate.

#### Scenario: lettura dopo una scrittura protetta
- **WHEN** `Porta` ha `proc apri() >> Aperta` e una proc esegue `var Porta p := Porta()`, `p.apri()`, `p.ospite := "Anna"` e poi `assert p.ospite <> nil`
- **THEN** con `--all` l'obbligo `assert` è `proved`

### Requirement: Una condizione che chiama codice opaco
Quando la valutazione di una catena esegue una chiamata opaca (un metodo su un ricevente non esatto,
una funzione di un altro modulo), il suo risultato SHALL essere approssimato e il chiamante SHALL subire
gli effetti di quella chiamata; una catena che raggiunge di nuovo se stessa SHALL dare un `bool`
sconosciuto.

#### Scenario: una condizione che chiama un metodo di un attributo
- **WHEN** la condizione di uno stato è `aiuto.pronto()`, con `aiuto` un attributo di tipo `Aiuto!` e `pronto` una func pura di `Aiuto`, e un'istanza esatta chiama un metodo di quello stato
- **THEN** l'obbligo `state of` di quella chiamata è `not proved`

### Requirement: Le transizioni con la freccia
Un `pre` o un `post` che legge il predicato di uno stato (anche scritto con la freccia `A >> B`)
SHALL essere verificato con il valore della catena, come ogni altra espressione.

#### Scenario: una freccia su un parametro
- **WHEN** una proc `riempi(Rubinetto! r, int n) r.Chiuso >> r.Chiuso` è chiamata dal modulo su `Rubinetto()` appena costruito, in cui `aperto` vale `false` e `Chiuso` è `with not aperto Chiuso`
- **THEN** con `--all` l'obbligo `pre of riempi` di quella chiamata è `proved`

### Requirement: I valori iniziali letterali di un oggetto costruito
`C()` senza argomenti, con `C` una classe del modulo senza `Init` (nemmeno nelle basi) i cui valori
iniziali, propri ed ereditati, sono tutti letterali scalari (intero, `true`, `false`, `nil`, stringa,
float), SHALL dare un oggetto nuovo senza gli effetti di una chiamata, con ogni attributo modellato
uguale al suo valore iniziale (gli altri nil).

#### Scenario: un valore iniziale noto
- **WHEN** una proc esegue `var Conto c := Conto()` e `assert c.saldo = 0`
- **THEN** con `--all` l'obbligo `assert` è `proved`

### Requirement: Il post di una proc dopo la chiamata
A una chiamata risolta di una proc (anche di un metodo su un'istanza esatta), i suoi `post` SHALL
valere come ipotesi dopo la chiamata, come già per le func.

#### Scenario: una transizione dichiarata da una proc
- **WHEN** `proc versa() >> Attivo` è chiamata su un'istanza esatta
- **THEN** dopo la chiamata il predicato `Attivo` dell'istanza è vero per `verify`

### Requirement: Un attributo scritto con precisione e' esatto
Un attributo il cui valore viene tutto da scritture precise fatte sul cammino (un oggetto creato
nell'unità, poi scritto) SHALL essere esatto: un obbligo che ne dipende SHALL poter essere `refuted`.

#### Scenario: un attributo scritto in Init
- **WHEN** `proc Init(int d)` esegue `dim := d` e poi `for i := 0 to dim-1`
- **THEN** il rapporto contiene `operand refuted` con `d = nil`

### Requirement: L'invariante di classe alla fine di un metodo
Nell'unità di un metodo non `local` di una classe non generica del modulo con invarianti (propri o
ereditati), esclusi `Init` e le funzioni nascoste, `verify` SHALL dare alla fine del corpo l'obbligo
`invariant of C`, vero quando gli invarianti valgono su `this`; la condizione SHALL essere valutata
eseguendo le funzioni nascoste `invariant.<k>` con `this` legato.

#### Scenario: un metodo che rompe l'invariante
- **WHEN** una classe `C` con `var int! x := 1` e `invariant x > 0` ha `proc rompi()` con `x := 0`
- **THEN** il rapporto contiene `invariant of C refuted`, e l'interprete con il controesempio si ferma con `rompi: the invariant of line 3 of m.C is false`

#### Scenario: un metodo che lo conserva
- **WHEN** la stessa classe ha `proc raddoppia()` con `pre x < 1000` e `x := x * 2`
- **THEN** con `--all` l'obbligo `invariant of C` del metodo è `proved assuming attributes`

### Requirement: L'invariante di classe dopo la costruzione
`verify` SHALL dare l'obbligo `invariant of C` alla fine dell'unità `C.Init` e, per una classe senza un
`Init` suo, alla riga della costruzione. Se gli inizializzatori e l'`Init` ereditato non si possono
seguire l'obbligo SHALL essere `not proved` o `proved`, mai `refuted`.

#### Scenario: valori iniziali che violano l'invariante
- **WHEN** una classe `D` senza `Init` ha `var int! x := 0` e `invariant x > 0`, e una proc esegue `var D d := D()`
- **THEN** il rapporto contiene `invariant of D refuted` sulla riga della costruzione

#### Scenario: un Init ereditato
- **WHEN** `Positiva` deriva da `Base`, che ha `Init(int! k)` con `n := k`, aggiunge `invariant n > 0`, e una proc esegue `Positiva(0)`
- **THEN** il rapporto contiene `invariant of Positiva refuted` sulla riga della costruzione

### Requirement: L'invariante di classe dopo una scrittura da fuori
Una scrittura `o.x := v` su un'istanza di una classe con invarianti, fatta fuori dai metodi di `o`,
SHALL dare l'obbligo `invariant of C` sulla riga della scrittura, con il valore scritto.

#### Scenario: una scrittura che rompe l'invariante
- **WHEN** una proc esegue `var C c := C()` e `c.x := -1`
- **THEN** il rapporto contiene `invariant of C refuted`

### Requirement: L'invariante di classe come ipotesi segnalata
All'ingresso di un metodo (esclusi `Init` e le funzioni nascoste) `verify` SHALL assumere l'invariante
su `this`, e su un'istanza letta fuori dai suoi metodi SHALL assumerlo alla prima lettura di un suo
attributo; un obbligo che vale solo grazie a queste ipotesi SHALL essere `proved assuming attributes`.

#### Scenario: un overflow escluso dall'invariante
- **WHEN** una classe con `var int! saldo := 0`, `invariant saldo >= 0 and saldo <= 1000000` ha `proc versa(int! n)` con `pre 0 < n and n <= 1000` e `saldo := saldo + n`
- **THEN** con `--all` l'obbligo `overflow` di `saldo + n` è `proved assuming attributes`

### Requirement: I moduli importati come interfaccia
`verify` SHALL leggere il `.pcd` di ogni modulo importato (non nativo), trovato come lo trova
l'interprete e anche transitivamente, e SHALL usarne le dichiarazioni (funzioni con i contratti,
classi, tipi delle variabili, costanti portabili, alias, enum) senza verificarne il codice e senza
riportarne gli obblighi.

#### Scenario: un modulo importato non si verifica
- **WHEN** il modulo `q` contiene una func con un `assert` falso e il programma esegue solo `import q`
- **THEN** il rapporto del programma non contiene obblighi delle righe di `q`

### Requirement: Le chiamate a funzioni di altri moduli
Una chiamata `q.f(args)`, o di una funzione presa con `from q import f`, con `f` una func o proc del
modulo `q` letto, SHALL essere risolta come una chiamata a una funzione del modulo: l'obbligo `pre of
q.f` sulla riga della chiamata, `type of` sugli argomenti, i `post` come ipotesi dopo la chiamata.

#### Scenario: un pre violato in un altro modulo
- **WHEN** il modulo `q` dichiara `func int! dividi(int! a, int! b)` con `pre b <> 0`, e il programma esegue `import q` e `? q.dividi(1, 0)`
- **THEN** il rapporto contiene `pre of q.dividi refuted`

#### Scenario: un post di un altro modulo come ipotesi
- **WHEN** `q` dichiara `func int! doppio(int! x)` con `pre -1000 < x < 1000` e `post result = 2 * x`, e il programma esegue `assert q.doppio(3) = 6`
- **THEN** con `--all` l'obbligo `assert` è `proved`

### Requirement: L'obbligo import q
Ogni `import` di un modulo non nativo SHALL dare l'obbligo `import q`: `proved` quando il `.pcd` del
modulo si è letto senza errori, `refuted` quando il `.pcd` ha errori di compilazione o quando non ci
sono né il `.pcd` né il `.cpl`, altrimenti `not proved`.

#### Scenario: un modulo che non c'è
- **WHEN** il programma esegue `import nonce` e nella sua directory non ci sono `nonce.pcd` né `nonce.cpl`
- **THEN** il rapporto contiene `import nonce refuted`

### Requirement: L'obbligo name x of q
Un nome di un modulo letto, usato con `q.x`, `q.x := v` o `from q import x`, SHALL dare l'obbligo `name
x of q`, deciso senza solver: il modulo dichiara `x`, non `local`, e per una scrittura non costante né
dichiarato da `func`, `proc`, `class`, `type`, `enum`, `import`.

#### Scenario: un nome che il modulo non dichiara
- **WHEN** il modulo `mq` dichiara solo `var int y := 1` e il programma esegue `from mq import z`
- **THEN** il rapporto contiene `name z of mq refuted`, e l'interprete si ferma con `from mq: name 'z' not found`

#### Scenario: una costante di un altro modulo assegnata
- **WHEN** il modulo `mq` dichiara `const int k := 1` e il programma esegue `import mq` e `mq.k := 2`
- **THEN** il rapporto contiene `name k of mq refuted`

### Requirement: I tipi di altri moduli
Alias, enum e classi di un modulo letto SHALL essere modellati in `type of x`, `is`, `switch type`, nei
parametri e come basi e interfacce, come quelli del modulo; una classe con una base di un modulo letto
SHALL avere l'obbligo `class C` deciso come per una base del modulo.

#### Scenario: una classe di un altro modulo come tipo
- **WHEN** il modulo `q` dichiara `class punto` e il programma ha `proc p(any x)` con `var q.punto v := x`
- **THEN** il rapporto contiene `type of v refuted` con un controesempio che non è un `punto`

### Requirement: Gli argomenti si abbinano come nell'interprete
Per una chiamata con argomenti per nome, referenze `@v` o variadici a una func o proc del modulo, a un
metodo risolto o a un built-in, `verify` SHALL abbinare argomenti e parametri come l'interprete:
posizionali dal primo parametro, nomi al loro parametro, avanzi ai variadici, gli altri al default
letterale, a un valore qualunque del tipo (default calcolato) o a `nil`.

#### Scenario: un argomento per nome
- **WHEN** una proc ha `proc p(int! a, int! b := 2)` con `pre b > a`, e una proc esegue `p(5, b:=1)`
- **THEN** il rapporto contiene `pre of p refuted`

#### Scenario: un default letterale
- **WHEN** la stessa proc esegue `p(1)`
- **THEN** con `--all` l'obbligo `pre of p` è `proved`

### Requirement: Gli errori di abbinamento sono certi
Un errore di abbinamento (nome che non c'è, passato due volte, troppi argomenti, referenza mancante o
di troppo, tipi di referenza diversi, variadico per nome) SHALL dare l'obbligo `arguments of f`
`refuted`, deciso senza solver, con la riga `  error: <messaggio dell'interprete>` al posto del
controesempio.

#### Scenario: un nome che non c'è
- **WHEN** una proc esegue `p(1, c:=3)` con `p` dichiarata `proc p(int a, int b := 2)`
- **THEN** il rapporto contiene `arguments of p refuted` seguito da `  error: parameter 'c' not found calling p`

#### Scenario: troppi argomenti
- **WHEN** una proc esegue `p(1, 2, 3)`
- **THEN** il rapporto contiene `arguments of p refuted` seguito da `  error: too many parameters calling p`

#### Scenario: una referenza di tipo diverso
- **WHEN** una proc ha `var float ff := 1.0` ed esegue `r(@ff)` con `proc r(int@ v)`
- **THEN** il rapporto contiene `arguments of r refuted` seguito da `  error: parameter 'v' is int@, @ff is float calling r`

### Requirement: Le chiamate con referenze sono risolte
Una chiamata a una func o proc del modulo con parametri `@` legati a variabili del chiamante SHALL essere
risolta: nella testa il parametro vale la variabile, dopo la chiamata la variabile è un valore
qualunque del suo tipo, e nei `post` assunti il parametro nomina il nuovo valore e `old` quello salvato.

#### Scenario: scambia
- **WHEN** una proc dichiara `proc scambia(int@ a, int@ b)` con `post a = old.b and b = old.a`, e una proc esegue `var int x := 1, y := 2`, `scambia(@x, @y)` e `assert x = 2 and y = 1`
- **THEN** con `--all` l'obbligo `assert` è `proved`

### Requirement: Le chiamate con variadici sono risolte
Un parametro `T a ...` SHALL ricevere gli avanzi posizionali come un array di lunghezza nota, e `T d*` i
nomi sconosciuti come un dict con quelle chiavi.

#### Scenario: la lunghezza di un variadico
- **WHEN** una func `func int! conta(int a ...)` con `post result = a.Len` esegue `result := a.Len`, e una proc esegue `assert conta(1, 2, 3) = 3`
- **THEN** con `--all` l'obbligo `assert` è `proved`

### Requirement: Il tipo degli elementi scritti in un contenitore marcato
Una scrittura di un elemento (`a[i] := v`, `d[k] := v`, `Append`, `Insert`) su un array o un dict di
marchio noto SHALL dare l'obbligo `type of element`, vero quando il valore entra nel tipo degli elementi
del marchio, con la promozione int -> float; su un contenitore aperto SHALL non dare l'obbligo.

#### Scenario: un elemento del tipo sbagliato
- **WHEN** una proc esegue `var array[int] a := [1]` e `a[0] := "x"`
- **THEN** il rapporto contiene `type of element refuted`, e l'interprete con `-c` si ferma con `array[int]: value x is not compatible with type int`

#### Scenario: Append su un contenitore marcato
- **WHEN** una proc esegue `var array[int] a := [1]` e `a.Append("y")`
- **THEN** il rapporto contiene `type of element refuted`

#### Scenario: un letterale aperto
- **WHEN** una proc esegue `var any a := [1]` e `a[0] := "x"`
- **THEN** il rapporto non contiene `type of element` per quella riga

### Requirement: Il marchio di un contenitore letto da uno slot
Per un contenitore letto da uno slot `array[T]`/`dict[T]` senza marchio esatto noto, un valore che non
entra in `T` SHALL rendere `type of element` `refuted`; uno che entra SHALL renderlo `proved assuming
containers` (l'ipotesi: il marchio è quello dichiarato), mai `proved`.

#### Scenario: un parametro tipizzato
- **WHEN** una proc ha il parametro `array[int]! a` ed esegue `a[0] := 5`
- **THEN** con `--all` l'obbligo `type of element` è `proved assuming containers`

### Requirement: La scrittura in un valore costante
Una scrittura in un contenitore (`a[i] := v`, `Append`, `Insert`, `Remove`, `Clear`) o in un attributo
di un'istanza SHALL dare l'obbligo `modifiable`: `refuted` quando il valore viene da una costante
(congelato dal `const` profondo), ovvio quando è stato costruito nell'unità senza passare da una
costante, `proved assuming containers` quando non si sa.

#### Scenario: Append su una costante
- **WHEN** una proc esegue `const array[int] k := [1, 2]` e `k.Append(3)`
- **THEN** il rapporto contiene `modifiable refuted`, e l'interprete si ferma con `Append: the value is constant and cannot be modified`

#### Scenario: un elemento di una costante
- **WHEN** una proc esegue `const array[array[int]] m := [[1]]` e `m[0][0] := 2`
- **THEN** il rapporto contiene `modifiable refuted`

### Requirement: Il riepilogo conta le ipotesi sui contenitori
Le righe `proved assuming containers` SHALL essere nascoste senza `--all` come le altre ipotesi, e il
riepilogo SHALL contarle come `<c> assuming containers` fra le parentesi dei `proved` quando c > 0.

#### Scenario: il riepilogo
- **WHEN** un programma ha un solo obbligo, `proved assuming containers`
- **THEN** l'ultima riga è `verify: 1 proved (1 assuming containers), 0 refuted, 0 not proved`

### Requirement: La chiamata risolta di un'astratta e' un errore certo
Quando `verify` risolve una chiamata e il chiamato e' una func o proc astratta (dichiarata `abstract`,
senza corpo), SHALL dare sulla riga della chiamata l'obbligo `implementation of f`, `refuted` senza
solver, seguito da `  error: abstract function called`, il messaggio dell'interprete. Gli obblighi
sull'abbinamento e sui tipi degli argomenti SHALL venire prima, come nell'interprete.

#### Scenario: la chiamata per nome di una proc astratta
- **WHEN** il modulo dichiara `proc p() abstract` ed esegue `p()`
- **THEN** il rapporto contiene, sulla riga di `p()`, `implementation of p refuted` seguito da `  error: abstract function called`, e `verify` esce con 1

#### Scenario: una func astratta in un'espressione
- **WHEN** il modulo dichiara `func int f(int x) abstract` ed esegue `? f(2)`
- **THEN** il rapporto contiene `implementation of f refuted`

#### Scenario: gli argomenti prima dell'astratta
- **WHEN** il modulo dichiara `func int f(int x) abstract` ed esegue `? f(1, 2)`
- **THEN** il rapporto contiene `arguments of f refuted` con `  error: too many parameters calling f`, e non `implementation of f`

#### Scenario: un'implementazione non e' un errore
- **WHEN** `func int g(int x)<f>` ha un corpo e il modulo esegue `? g(3)`
- **THEN** nessun obbligo `implementation of` compare

### Requirement: Le astratte raggiunte da un ricevente esatto o da un altro modulo
L'obbligo `implementation of f` SHALL valere anche per un metodo astratto chiamato su un'istanza
esatta di una classe del modulo (`implementation of A.m`), per una variabile di cui `verify` sa che
contiene proprio l'astratta, e per un'astratta di un modulo letto chiamata con `q.p()` o presa con
`from q import p` (`implementation of q.p`).

#### Scenario: un metodo astratto su un'istanza esatta
- **WHEN** la classe `A` dichiara `proc m() abstract` e il modulo esegue `var A a := A()` e `a.m()`
- **THEN** il rapporto contiene `implementation of A.m refuted`

#### Scenario: un'astratta di un modulo importato
- **WHEN** il modulo `q` dichiara `proc pq() abstract` e il programma esegue `import q` e `q.pq()`
- **THEN** il rapporto contiene `implementation of q.pq refuted`

#### Scenario: una variabile che contiene l'astratta
- **WHEN** il modulo dichiara `func int f(int x) abstract`, `var f k := f` ed esegue `? k(1)`
- **THEN** il rapporto contiene `implementation of f refuted`

### Requirement: Le chiamate incerte di un'astratta non danno obblighi
La chiamata di un valore di cui `verify` sa solo che e' del tipo di un'astratta (un parametro `t1 f`),
di un metodo astratto su `this` o su un ricevente non esatto (una classe derivata puo' ridefinirlo) e
`inherited` SHALL NOT dare l'obbligo `implementation of`, ne' `proved` ne' `not proved`: restano
modellate come prima.

#### Scenario: un parametro del tipo di un'astratta
- **WHEN** `func int! t1(int! i) abstract` e `func int! t3(int! i, t1 f)` con corpo `result := f(i)`
- **THEN** nessun obbligo `implementation of` compare sulla riga di `f(i)`, e l'obbligo `type of result` di `t3` resta `proved`

#### Scenario: un metodo astratto su un parametro
- **WHEN** la classe `A` dichiara `proc m() abstract` e `proc chiama(A x)` esegue `x.m()`
- **THEN** nessun obbligo `implementation of` compare

### Requirement: L'obbligo constraint di un'istanziazione scritta
Ogni istanziazione scritta di una func, proc o classe generica del modulo (`f[int]`, `q[dict[any]]`,
`pila[int]`, con uno o piu' argomenti) SHALL dare, per ogni parametro di tipo con vincoli, l'obbligo
`constraint T of f`: l'argomento sta in ogni vincolo, con le regole di sottotipo dell'interprete.
Deciso senza solver; un `refuted` SHALL essere seguito da `  error:` con il messaggio dell'interprete.

#### Scenario: un dict dove serve un array
- **WHEN** `type array[any] a_any`, `proc [T<a_any>] q(T x)` e una proc esegue `q[dict[any]]({})`
- **THEN** il rapporto contiene `constraint T of q refuted` seguito da `  error: proc m.q: dict[any] does not satisfy the constraint array[any] of T`

#### Scenario: una classe generica con un tipo base
- **WHEN** `class [T<ordinabile>] pila` e una proc esegue `var any p := pila[int]`
- **THEN** il rapporto contiene `constraint T of pila refuted` seguito da `  error: class m.pila: int does not satisfy the constraint m.ordinabile of T`

#### Scenario: una classe derivata soddisfa il vincolo
- **WHEN** `class numero(ordinabile)` e una proc esegue `var any p := pila[numero]`
- **THEN** con `--all` il rapporto contiene `constraint T of pila proved`

#### Scenario: un vincolo che non si decide
- **WHEN** il vincolo e' una classe di un altro modulo o un tipo che `verify` non modella
- **THEN** l'obbligo e' `not proved`

### Requirement: L'obbligo type arguments di un'istanziazione scritta
Un'istanziazione scritta di una generica del modulo con un numero di argomenti di tipo diverso da
quello dei parametri, o con un argomento che non e' un tipo, SHALL dare l'obbligo certo `type
arguments of f`, `refuted`, seguito da `  error:` con il messaggio dell'interprete; i vincoli non si
controllano allora.

#### Scenario: troppi argomenti di tipo
- **WHEN** una proc esegue `var any p := pila[numero, int]` con `pila` che ha un parametro di tipo
- **THEN** il rapporto contiene `type arguments of pila refuted` seguito da `  error: class m.pila takes 1 type arguments, got 2`

#### Scenario: un argomento che non e' un tipo
- **WHEN** una proc esegue `var any p := q[5]`
- **THEN** il rapporto contiene `type arguments of q refuted` seguito da `  error: proc m.q: 5 is not a type`

### Requirement: L'obbligo constraint di una chiamata inferita
La chiamata senza argomenti di tipo di una func o proc generica del modulo senza parametri valore
SHALL dare `constraint T of f` per ogni parametro di tipo con vincoli dedotto da un argomento il cui
parametro e' scritto `T` o `T!`: il tipo del valore (come lo deduce l'interprete) sta nei vincoli.
`proved`, `refuted` con controesempio, o `not proved` come `type of x`.

#### Scenario: il dict letterale di pf.cpl
- **WHEN** `type array[any] a_any`, `proc [T<a_any>] q(T x)` e una proc esegue `q({})`
- **THEN** il rapporto contiene `constraint T of q refuted`

#### Scenario: un array letterale o marcato
- **WHEN** una proc esegue `q([1, 2])`, oppure `q(a)` con `a` un parametro `array[int]`
- **THEN** con `--all` l'obbligo `constraint T of q` e' `proved`

#### Scenario: un tipo che dipende dal valore
- **WHEN** `proc r(int|array[int] v)` esegue `q(v)`
- **THEN** il rapporto contiene `constraint T of q refuted` con un controesempio in cui `v` e' un intero

#### Scenario: un argomento che puo' essere un intero
- **WHEN** `proc r(any v)` esegue `q(v)`
- **THEN** il rapporto contiene `constraint T of q refuted` con un controesempio in cui `v` e' un intero (l'interprete deduce `int`)

#### Scenario: un argomento di una classe base
- **WHEN** `func [T<numero>] int solo(T x)` e `proc r(ordinabile o)` esegue `solo(o)`
- **THEN** l'obbligo `constraint T of solo` e' `not proved` (`o` puo' essere un `numero` o no)

#### Scenario: nil non deduce niente
- **WHEN** una proc esegue `q(nil)`
- **THEN** nessun obbligo `constraint T of q` compare (l'interprete si ferma con `cannot infer T`, che resta fuori)

### Requirement: Un tipo with conserva la base e il predicato
Un tipo `with` del modulo, dichiarato con `type <base> with <predicato> <nome>` o scritto direttamente
nel tipo di un parametro, di una variabile o del risultato, SHALL essere per `verify` la sua base più
il suo predicato, non un tipo sconosciuto.

#### Scenario: la base esclude nil
- **WHEN** `type int! with this>=0 pos` e `func int f(pos i)` ha `result := i + 1`
- **THEN** l'obbligo `operand` della riga è `proved`

### Requirement: Come si valuta il predicato
Il predicato di un tipo `with` SHALL valere con `this` uguale al valore e con i nomi del modulo
visibili. Come nell'interprete, si valuta solo se la base accetta il valore, e un errore durante la
valutazione conta come predicato falso. Un predicato che esegue codice che `verify` non modella SHALL
dare un risultato sconosciuto (approssimato).

#### Scenario: il predicato legge una variabile del modulo in una proc
- **WHEN** `var int lim := 5`, `type int! with this<lim sotto` e una proc esegue `var sotto s := 7`
- **THEN** l'obbligo `type of s` è `not proved` (nella proc `lim` è una variabile del modulo, un valore qualunque)

#### Scenario: il predicato legge una variabile del modulo nel codice del modulo
- **WHEN** con le stesse dichiarazioni il codice del modulo esegue `var sotto s := 7`
- **THEN** l'obbligo `type of s` è `refuted` (`lim` vale 5)

### Requirement: Il tipo with come ipotesi
Un parametro di tipo `with` all'ingresso di un'unità, una variabile del modulo di tipo `with` letta in
una funzione e il risultato di tipo `with` di una chiamata risolta SHALL valere base e predicato: con
`-c` l'interprete li ha controllati. In particolare, un controesempio SHALL NOT dare a un parametro
`with` un valore che la sua base rifiuta.

#### Scenario: il post di pf.cpl
- **WHEN** `type int! with this>=0 pos` e `func int f(pos i)` ha `post result>=0` e `result:=i`
- **THEN** il `post` è `proved` e non c'è nessun obbligo `refuted` nella func

#### Scenario: il risultato di una chiamata risolta
- **WHEN** `func pos g(int! k)` e una proc esegue `assert g(3) >= 0`
- **THEN** l'`assert` è `proved`

### Requirement: Il tipo with come obbligo
Una scrittura in uno slot di tipo `with` (`var`, assegnazione, argomento di una chiamata risolta,
`result :=`, e `type of result` alla fine di una func con risultato `with`) SHALL dare l'obbligo `type
of x` su base e predicato: `refuted` quando la base rifiuta il valore o il predicato è falso, `not
proved` quando il predicato non si decide.

#### Scenario: un argomento negativo
- **WHEN** `func int f(pos i)` e una proc esegue `? f(-1)`
- **THEN** l'obbligo `type of i` della riga è `refuted`

#### Scenario: una variabile del tipo with
- **WHEN** una proc con parametro `int! n` esegue `var pos x := n`
- **THEN** l'obbligo `type of x` è `refuted` con un controesempio in cui `n` è negativo

#### Scenario: il risultato
- **WHEN** `func pos g(int! k)` ha `result := k`
- **THEN** l'obbligo `type of result` è `refuted` con un controesempio in cui `k` è negativo

#### Scenario: nil in un with che lo ammette
- **WHEN** `type int with this>0 pz` e una proc esegue `var pz y := nil`
- **THEN** l'obbligo `type of y` è `refuted`: il predicato con `this` nil fallisce come nell'interprete (`the left operand of > is nil`)

### Requirement: is e switch type con un tipo with
`is` e `switch type` con un tipo `with` del modulo SHALL decidere con la base, secondo le regole di
`is` (`nil` solo in `any`), e con il predicato, senza gli effetti di una chiamata quando il predicato
non esegue codice opaco.

#### Scenario: is con un tipo with
- **WHEN** una proc con parametro `int! n` ha `pre n > 3` ed esegue `assert (n is pos)`
- **THEN** l'`assert` è `proved`

### Requirement: Nomi completi dei moduli letti

`verify` SHALL identificare i moduli importati per nome completo, calcolato come nell'interprete dalla cartella del programma
verificato, e SHALL usarlo negli obblighi (`pre of geo.base.f`) e nei messaggi delle classi.

#### Scenario: lo stesso file con due nomi
- **WHEN** il programma importa `geo.base` e `geo.api`, e `geo/api` importa `base`
- **THEN** il modulo e' letto una volta, e `api.leggiPunto(base.punto())`, con il parametro dichiarato `base.punto!` in `geo/api`, non e' ne' `refuted` ne' `not proved`

#### Scenario: due moduli con lo stesso nome scritto
- **WHEN** `a/uno` e `b/due` importano ognuno il proprio `util`, e le due func `f` hanno `pre` diverse
- **THEN** ogni chiamata e' verificata con la `pre` del suo modulo

### Requirement: Import di un modulo interno

L'obbligo `import q` del modulo verificato SHALL essere `refuted`, con il messaggio dell'interprete, quando `q` e' un modulo interno
(`module local`) che quel modulo non puo' importare. Il simbolo di un modulo interno SHALL essere trattato come un nome `local` di chi lo
importa.

#### Scenario: import vietato
- **WHEN** `geo/base` e' interno e si verifica `main`, che contiene alla riga 1 `import geo.base`
- **THEN** `verify` riporta `main:1: import geo.base refuted` seguito da `  error: module geo.base is local to geo`

#### Scenario: simbolo della facciata
- **WHEN** `geo` importa `geo.base`, interno, e si verifica `main` che contiene `? geo.base`
- **THEN** `verify` riporta `name base of geo refuted`

### Requirement: verify elenca le domande

`verify` SHALL stampare `<modulo>:<riga>: question "<frase>" <stato>` per ogni `=?` del modulo, con stato `open` senza esito, `outdated` se
l'impronta scritta non e' quella calcolata, altrimenti l'esito. Quelle `ok` SHALL comparire solo con `--all`.

#### Scenario: domanda aperta
- **WHEN** una func ha alla riga 2 `=? "il doppio di n"`
- **THEN** `verify` stampa `m:2: question "il doppio di n" open`

#### Scenario: codice cambiato dopo l'esito
- **WHEN** l'esito e' `ok` e il corpo e' cambiato
- **THEN** `verify` stampa la domanda con `outdated`

### Requirement: Le domande non sono obblighi

Con almeno una domanda `verify` SHALL stampare, prima del riepilogo, `verify: questions: <n> open, <n> outdated, <n> ko, <n> ask, <n> ok`. Le
domande SHALL non cambiare i conti del riepilogo ne' il codice d'uscita.

#### Scenario: domanda ko
- **WHEN** l'unico problema di un modulo e' una domanda `ko`
- **THEN** `verify` la stampa, dice `0 refuted` ed esce con 0

### Requirement: I tipi dedotti

`./cpl2-verify --types prog.pcd` SHALL stampare, per ogni variabile dichiarata con `?` o `any`, `<modulo>:<riga>: type of <nome>: <tipo>`, il tipo del valore
scritto come nel sorgente o `unknown`, senza verificare gli obblighi. L'uscita SHALL essere 0.

#### Scenario: un'istanza di una classe generica
- **WHEN** alla riga 5 c'e' `var ? v := vec[int, 10]()`
- **THEN** e' stampato `m:5: type of v: vec[int, 10]`

### Requirement: Le scritture che non possono riuscire

`./cpl2-verify --types` SHALL stampare `<modulo>:<riga>: type of <nome>: mismatch` quando nessun valore non nil assegnato in quel punto puo' stare nel tipo
dichiarato, anche su un cammino approssimato.

#### Scenario: dopo un ciclo
- **WHEN** dopo un `for each` c'e' `k := "uno"` e `k` e' dichiarata `int`
- **THEN** e' stampato `type of k: mismatch` per quella riga

### Requirement: Gli elementi di una comprensione

Il contenitore di una comprensione SHALL avere elementi sconosciuti: metterlo in uno slot tipizzato SHALL non essere mai `proved` solo perche' il
letterale di partenza e' vuoto.

#### Scenario: elementi del tipo sbagliato
- **WHEN** il programma ha `var array[str] a := [x for each int x in [1, 2]]`
- **THEN** `type of a` e' `not proved`

### Requirement: I valori di un tipo unione

Un parametro dichiarato con un'unione SHALL avere come valore una delle alternative o, se ammesso, nil: un controesempio non SHALL dargliene altri.

#### Scenario: int o str
- **WHEN** `proc p(int|str u)` contiene `var int|str c := u`
- **THEN** `type of c` e' `proved`

### Requirement: Print in verify

`verify` SHALL trattare `v.Print()` come una `str` non nil e controllare la forma di un `Print` di classe nell'obbligo `class C`, con il messaggio
dell'interprete.

#### Scenario: risultato non nil
- **WHEN** `var str! s := (5).Print()`
- **THEN** `type of s` non e' confutato

#### Scenario: Print non pura
- **WHEN** una classe del modulo dichiara `Print` senza `pure`
- **THEN** `class C` e' `refuted`

### Requirement: Il valore di var default
Per `verify` un nome dichiarato `var default` SHALL valere, dopo la dichiarazione, `0` se il tipo e' `int`, `false` se e' `bool`, e un valore non nil di quel tipo negli altri
casi; un attributo `default` SHALL contare come uno con un valore iniziale letterale.

#### Scenario: una variabile locale
- **WHEN** una func esegue `var default int i` e poi `assert i = 0`
- **THEN** l'obbligo `assert` e' `proved`

#### Scenario: un attributo
- **WHEN** la classe `C` dichiara `var default int n` e una func esegue `var C c := C()` e `assert c.n = 0`
- **THEN** l'obbligo `assert` e' `proved`

### Requirement: L'obbligo default of x
Una dichiarazione `var default` SHALL dare l'obbligo `default of <nome>`: `refuted`, col messaggio dell'interprete, quando il tipo certamente non ha un valore vuoto, `not proved` quando
il tipo non e' noto; se il tipo ha un valore vuoto non c'e' niente da elencare.

#### Scenario: una classe del modulo
- **WHEN** il modulo dichiara la classe `punto` e una func esegue `var default punto p`
- **THEN** l'obbligo `default of p` e' `refuted`

### Requirement: Gli obblighi reads of f e modifies of f

Per ogni clausola scritta `verify` SHALL dare l'obbligo `reads of f` o `modifies of f`, deciso senza risolutore: `proved` se la lista contiene tutto cio'
che `f` e le funzioni che chiama possono leggere o modificare; `refuted`, con una riga `error:`, se manca una variabile; altrimenti `not proved` con una
riga `reason:`. Cio' che e' in `modifies` SHALL potersi anche leggere.

#### Scenario: modifica in una funzione chiamata
- **WHEN** `proc azzera() modifies totale` chiama `leggi`, che alla riga 5 assegna `letti`
- **THEN** `modifies of azzera refuted`, `error: not in the list: letti (line 5 of leggi)`

#### Scenario: chiamata sconosciuta
- **WHEN** una proc con `modifies totale` chiama alla riga 70 il valore di una variabile `any`
- **THEN** `not proved`, `reason: line 70: a call that verify does not follow`

### Requirement: Che cosa e' una modifica

SHALL contare come modifica di una variabile del modulo l'assegnazione, il passaggio con `@`, e il cambiamento del contenuto attraverso il suo nome (`x[i]
:=`, `x.a :=`, i metodi che modificano un contenitore o un `File`). Le modifiche attraverso un altro nome dello stesso oggetto SHALL non contare. Una
modifica in un altro modulo SHALL essere coperta dal nome di un modulo importato che lo e' o lo importa.

#### Scenario: contenuto
- **WHEN** `proc c() modifies conti` esegue `conti["a"] := 1`
- **THEN** `modifies of c proved`

#### Scenario: altro modulo
- **WHEN** `proc f() modifies q` chiama `q.cresci`, che assegna una variabile di `q`
- **THEN** `modifies of f proved`

### Requirement: Le variabili dopo una chiamata risolta

Dopo una chiamata risolta SHALL diventare sconosciute solo le variabili del modulo che il chiamato puo' modificare, anche se non ha clausole; tutte, se il
chiamato contiene codice che `verify` non segue. Il contenuto degli oggetti SHALL restare sconosciuto.

#### Scenario: la variabile resta
- **WHEN** `leggi` modifica solo `letti`, e una proc esegue `totale := 10`, `leggi()`, `assert totale = 10`
- **THEN** `assert proved`

#### Scenario: passata con @
- **WHEN** una proc esegue `totale := 10`, `azzera(@totale)`, `assert totale = 10`, e `azzera` assegna il suo parametro
- **THEN** l'`assert` non e' `proved`

### Requirement: L'opzione --effects

`cpl2-verify --effects` SHALL stampare per ogni func, proc e metodo con un corpo le righe `<modulo>:<riga>: reads of <f>: <lista>` e `modifies of`, con `nil` per
la lista vuota e `not known: <motivo>` se una parte del codice non si segue, senza verificare niente e con uscita 0.

#### Scenario: funzione senza clausole
- **WHEN** `proc leggi()` alla riga 4 assegna solo `letti`
- **THEN** l'output contiene `m:4: modifies of leggi: letti` e `m:4: reads of leggi: nil`

### Requirement: Gli invarianti quando un filtro salta un elemento

Per un `for each` con un filtro `with` e almeno un invariante, `verify` SHALL dare l'obbligo `invariant` anche per il ritorno alla testa di un elemento
saltato, con gli effetti della valutazione del filtro.

#### Scenario: filtro che modifica una variabile
- **WHEN** il filtro chiama una funzione che assegna `conta := 5` e l'invariante e' `conta = 0`
- **THEN** l'invariante non e' `proved` per quel ritorno

### Requirement: La chiusura anticipata di un for each

Dopo un `for each` con `while` o `until`, `verify` SHALL considerare anche le uscite anticipate, con quello che si sa della condizione su ciascuna.

#### Scenario: assert falso solo con l'uscita anticipata
- **WHEN** un corpo esegue `n := 1` in un ciclo con `until true`, preceduto da `n := 0`, e dopo il ciclo c'e' `assert n = 0`
- **THEN** l'`assert` non e' `proved`

### Requirement: Gli effetti di un for each su un generatore

Un `for each` su un valore che puo' essere un generatore SHALL avere, a ogni giro, gli effetti di una chiamata sconosciuta. Su array, dict, tuple ed enum noti SHALL non averne.

#### Scenario: valore di tipo any
- **WHEN** una proc assegna 1 a una variabile di modulo, scorre un parametro `any` e poi asserisce che la variabile vale 1
- **THEN** l'`assert` non e' `proved`

### Requirement: Le variabili dopo yield

Dopo `yield` SHALL essere sconosciuti le variabili del modulo e il contenuto degli oggetti; le variabili locali di tipo semplice SHALL restare note.

#### Scenario: variabile locale
- **WHEN** un generatore esegue `i := 3`, `yield i`, `assert i = 3`
- **THEN** l'`assert` e' `proved`

### Requirement: La chiamata di un generatore

La chiamata risolta di un generatore SHALL dare gli obblighi `pre of f` e un valore non `nil` di tipo `generator[T]`; `yield` SHALL dare l'obbligo `type of yield`.

#### Scenario: pre di un generatore
- **WHEN** `f` ha `pre n > 0` e una proc chiama `f(0)`
- **THEN** `pre of f refuted`

### Requirement: Il tipo with della variabile di un for each

Nel corpo di un `for each`, `verify` SHALL usare come ipotesi il predicato del tipo `with` dichiarato per la variabile.

#### Scenario: elementi pari
- **WHEN** `pari` e' `int! with this mod 2 = 0` e in `for each pari v in a` c'e' `assert v mod 2 = 0`
- **THEN** l'`assert` e' `proved`

### Requirement: Next su un generatore finito

`g.Next()` su un valore certamente generatore SHALL dare l'obbligo `pre of generator.Next`: il generatore ha un altro elemento.

#### Scenario: dopo Eof
- **WHEN** `? g.Next()` e' il corpo di `while not g.Eof()`
- **THEN** l'obbligo e' `proved`

#### Scenario: dopo Close
- **WHEN** una proc crea un generatore, chiama `g.Close()` e poi `g.Next()`
- **THEN** l'obbligo e' `refuted`

#### Scenario: generatore che non finisce
- **WHEN** il corpo di `pari` e' un `while true` e una proc esegue `var generator[int]! g := pari()`, `? g.Next()`
- **THEN** l'obbligo e' `proved`

### Requirement: verify risolve la chiamata di un'istanza esatta

Su un'istanza di classe esatta con `Call`, `i(args)` SHALL dare gli obblighi di `i.Call(args)`. Se la classe esatta non ha `Call`, la chiamata SHALL essere un obbligo `refuted`.

#### Scenario: pre di Call
- **WHEN** `Call(int! n)` ha `pre n > 0` e il programma esegue `var C c := C()` e `c(0)`
- **THEN** c'e' `pre of C.Call refuted`

### Requirement: verify tiene conto dei Done automatici

Se un modulo letto ha una classe con `Done`, le variabili del modulo che quel `Done` puo' modificare SHALL essere sconosciute all'inizio di ogni riga e dopo ogni chiamata. Se `Done` puo' modificare
oggetti diversi da `this`, SHALL esserlo anche il contenuto degli oggetti.

#### Scenario: variabile modificata da Done
- **WHEN** `Done` esegue `vivi := vivi - 1` e una proc esegue `vivi := 3` e alla riga dopo `assert vivi = 3`
- **THEN** l'`assert` non e' `proved`

#### Scenario: Done che tocca solo this
- **WHEN** l'unica classe con `Done` vi scrive solo i propri attributi
- **THEN** l'`assert` dello scenario precedente e' `proved`

### Requirement: verify non risolve una chiamata a Done

Dopo `o.Done()` i `post` di `Done` non SHALL diventare ipotesi, perche' il corpo potrebbe essere gia' stato eseguito.

#### Scenario: seconda chiamata
- **WHEN** `Done` ha un `post` sul valore di una variabile, che il programma cambia fra due `o.Done()`
- **THEN** un `assert` di quel `post` dopo la seconda chiamata non e' `proved`

### Requirement: verify controlla uno state

Uno `state o.S` SHALL essere un obbligo, e dopo SHALL valere come ipotesi, come un `assert`.

#### Scenario: metodo dello stato dopo lo state
- **WHEN** un parametro `File! f` e' seguito da `state f.Opened` e da `f.Read()`, metodo dello stato `Opened`
- **THEN** `state of File.Read` e' `proved`

### Requirement: verify conosce lo stato nei rami di switch state

Nel ramo di un `case` SHALL valere come ipotesi che l'oggetto e' in uno degli stati elencati.

#### Scenario: ramo Closed
- **WHEN** nel ramo `case Closed` c'e' `f.Open("a")`, metodo dello stato `Closed`
- **THEN** `state of File.Open` e' `proved`

### Requirement: verify avvisa se gli stati non sono coperti

Se uno `switch state` non ha `else` e `verify` non dimostra che un `case` e' sempre vero per un oggetto non `nil`, SHALL dare un obbligo `not proved`, mai `refuted`.

#### Scenario: manca un caso
- **WHEN** la classe ha gli stati `Opened` e `Closed`, uno il contrario dell'altro, e c'e' solo `case Opened`
- **THEN** la copertura e' `not proved`

#### Scenario: tutti i casi
- **WHEN** ci sono `case Opened` e `case Closed`
- **THEN** la copertura e' `proved`

### Requirement: Lo stato del risultato di una chiamata

Se una func dichiara un risultato con uno stato, `verify` SHALL dare l'obbligo `type of result` anche alla fine del corpo. Dopo una chiamata risolta il risultato SHALL essere `nil`, se il tipo lo
ammette, o in quello stato.

#### Scenario: chi chiama
- **WHEN** `func File.Opened! apri(str! n)` e' seguita da `var File! h := apri("x")` e `h.Read()`
- **THEN** `state of File.Read` e' `proved`

#### Scenario: la func cambia lo stato dopo result
- **WHEN** il corpo esegue `result := f` e poi `f.Close()`
- **THEN** `type of result` alla fine non e' `proved`

### Requirement: verify segue il modo di un File

`verify` SHALL seguire se un `file.File` e' chiuso, aperto in lettura o in scrittura attraverso `file.Open`, `Open` con un modo letterale e `Close`, e SHALL dimenticarlo dopo codice che non conosce.
Ogni metodo che legge o scrive SHALL dare un obbligo `pre of File.<metodo>`.

#### Scenario: lettura dopo state
- **WHEN** il programma esegue `f := file.Open("a.txt")`, `state f.Opened` e `f.Read()`
- **THEN** `pre of File.Read` e' `proved`

#### Scenario: lettura dopo Close
- **WHEN** nella stessa proc il programma esegue `f.Close()` e poi `f.Read()`
- **THEN** `pre of File.Read` e' `refuted`

### Requirement: verify segue lo stato di un Socket

`verify` SHALL conoscere lo stato di un `socket.Socket` creato nella funzione e dare un obbligo `pre of Socket.<metodo>` per ogni metodo che richiede uno stato. Il codice sconosciuto SHALL farlo dimenticare.

#### Scenario: Accept su un socket chiuso
- **WHEN** una proc crea un socket e chiama subito `Accept()`
- **THEN** `pre of Socket.Accept` e' `refuted`

### Requirement: Lo stato dopo Bind, Listen e Connect

`verify` SHALL legare lo stato del socket al risultato di `Bind`, `Listen` e `Connect`: lo stato cambia solo se il risultato e' `true`.

#### Scenario: risultato controllato
- **WHEN** il corpo e' `if s.Bind(0)`, poi `s.Listen()` nel ramo
- **THEN** `pre of Socket.Listen` e' `proved`

#### Scenario: risultato ignorato
- **WHEN** dopo `s.Bind(0)` il programma chiama `s.Listen()` senza guardare il risultato
- **THEN** `pre of Socket.Listen` non e' `proved`

### Requirement: ipc esegue codice che verify non vede

`verify` SHALL trattare `ipc.Serve` e ogni chiamata su un `ipc.Proxy` come codice sconosciuto, che puo' cambiare variabili del modulo, attributi e stati. Per `reads` e `modifies` SHALL contare come una chiamata che non si puo' seguire.

#### Scenario: una variabile del modulo
- **WHEN** una func assegna 1 alla variabile di modulo `n`, che un metodo registrato puo' cambiare, chiama `ipc.Serve(0)` e poi ha `assert n = 1`
- **THEN** l'`assert` non e' `proved`

### Requirement: Register e Object possono dare nil

`verify` SHALL considerare `nil` un risultato possibile di `ipc.Register` e `ipc.Object`.

#### Scenario: slot che non accetta nil
- **WHEN** un programma ha `var ipc.Proxy! c := ipc.Object("conto")`
- **THEN** l'obbligo `type of c` e' `not proved`

### Requirement: Il risultato di Rand
`verify` SHALL sapere che `math.Rand(n)` da' un `int` fra `0` e `n - 1`, dare l'obbligo `pre of math.Rand` (`n >= 1`) e non dimenticare niente del programma dopo una chiamata a `Rand` o `Randomize`.

#### Scenario: indice casuale
- **WHEN** si verifica `a[math.Rand(a.Len)]` con `pre a.Len > 0`
- **THEN** `pre of math.Rand` e `index` sono `proved`

### Requirement: I risultati di IntVal, FloatVal, Max e Min
`verify` SHALL considerare `nil` possibile il risultato di `IntVal` e `FloatVal`, salvo quando `fallback` non e' `nil`, e SHALL conoscere il valore di `Max` e `Min` fra soli `int`.

#### Scenario: conversione senza fallback
- **WHEN** si verifica `var int! n := IntVal(s)` con `str s`
- **THEN** `type of n` non e' `proved`; con `IntVal(s, 0)` lo e'

#### Scenario: il maggiore
- **WHEN** si verifica `assert Max(a, b) >= a` con `int! a` e `int! b`
- **THEN** l'`assert` e' `proved`

### Requirement: Le funzioni del modulo param
`verify` SHALL considerare ignoti gli argomenti del programma: `param.Param` e `param.Val` possono dare `nil`, le altre funzioni di `param` no, e nessuna modifica le variabili del programma.

#### Scenario: opzione che puo' mancare
- **WHEN** si verifica `var str! s := param.Val("o")`
- **THEN** `type of s` non e' `proved`, mentre per `var bool! b := param.Opt("o")` non resta nessun obbligo da dimostrare

### Requirement: Il risultato di un built-in che puo' dare nil
Il risultato di un built-in che in qualche caso da' `nil` (`param.Val`, `Socket.Recv`, `Socket.ReadLine`, `file.Open`...) SHALL essere considerato possibilmente `nil`, anche quando il suo tipo e' `str`.

#### Scenario: lettura da un socket
- **WHEN** si verifica `var str! s := k.Recv()` con `k` un `socket.Socket!`
- **THEN** `type of s` non e' `proved`

### Requirement: verify segue il modo di uno Zip

`verify` SHALL conoscere il modo di uno `zip.Zip` creato nella funzione e dare un obbligo `pre of Zip.<metodo>` per ogni metodo che richiede un archivio aperto in lettura o in scrittura. Dopo il metodo `Open` il modo SHALL dipendere dal risultato; il codice sconosciuto SHALL farlo dimenticare.

#### Scenario: Extract su un archivio chiuso
- **WHEN** una proc esegue `var zip.Zip z := zip.Zip()` e poi `z.Extract("out")`
- **THEN** `pre of Zip.Extract` e' `refuted`

#### Scenario: risultato controllato
- **WHEN** `z.Extract("out")` e' nel ramo di `if z.Open("a.zip")`
- **THEN** `pre of Zip.Extract` e' `proved`

### Requirement: verify e il for each su uno Zip

Un `for each` su uno `Zip` SHALL essere ammesso, con un valore di tipo `file.MemFile` mai `nil` e una chiave `str` mai `nil`. SHALL richiedere un archivio aperto in lettura.

#### Scenario: archivio in lettura
- **WHEN** il ciclo e' su uno `zip.Zip.Readable` ricevuto come parametro e il corpo non lo chiude
- **THEN** l'obbligo `for each` e' `proved`

### Requirement: verify segue il modo di un Pipe

`verify` SHALL conoscere il modo di un `file.Pipe` creato nella funzione e dare un obbligo `pre of Pipe.<metodo>` per ogni metodo che richiede un canale in lettura o in scrittura. Dopo `os.Exec` il modo dei `Pipe` passati SHALL dipendere dal risultato: aperti se non e' `nil`.

#### Scenario: Pipe mai aperto
- **WHEN** una proc esegue `var file.Pipe! p := file.Pipe()` e poi `p.Read()`
- **THEN** `pre of Pipe.Read` e' `refuted`

#### Scenario: risultato controllato
- **WHEN** `p.ReadAll()` e' nel ramo di `if os.Exec("ls", wait := true, output := p) = 0`
- **THEN** `pre of Pipe.ReadAll` e' `proved`

### Requirement: Le funzioni di os non cambiano le variabili

Per `verify` una funzione del modulo `os` SHALL lasciare com'erano le variabili dei moduli, gli attributi e i contenitori, salvo i `Pipe` e i `File` passati a `Exec`. I risultati che possono mancare SHALL poter essere `nil`.

#### Scenario: variabile del modulo
- **WHEN** una proc esegue `n := 1`, poi `os.Exec("ls", wait := true)`, poi `assert n = 1`, con `n` variabile del modulo
- **THEN** l'`assert` e' `proved`

#### Scenario: risultato che puo' mancare
- **WHEN** una proc esegue `var int! c := os.Exec("ls", wait := true)`
- **THEN** `type of c` e' `not proved`

### Requirement: Chiamate di un metodo aperto
Per `a.m(...)`, con `m` aperto e `a` di una classe forse derivata, `verify` SHALL guardare il metodo della classe dichiarata e le ridefinizioni delle classi note. Se una non accetta numero, nomi o tipi degli argomenti, SHALL dare `call of <C>.<m> not proved` con una riga `reason:` che nomina i metodi che non li accettano. SHALL NOT dare `refuted`.

#### Scenario: gli animali
- **WHEN** `Animal` e' `not liskov`, `proc sfama(Animal! a, Cibo! c)` esegue `a.Mangia(c)`, `Mucca.Mangia` prende `Erba c` e `Lupo.Mangia` prende `Carne c`
- **THEN** compare `call of Animal.Mangia not proved` con `reason: Lupo.Mangia takes Carne c, Mucca.Mangia takes Erba c`

#### Scenario: nessuna ridefinizione restringe
- **WHEN** tutte le ridefinizioni note accettano gli argomenti
- **THEN** non compare nessuna riga

#### Scenario: la classe esatta
- **WHEN** `var Animal l := Lupo()` e poi `l.Mangia(Erba())`
- **THEN** l'obbligo resta `type of c refuted`

### Requirement: La classe provata con is e switch type
Dentro un ramo in cui `is` o `switch type` hanno stabilito la classe di un valore, `verify` SHALL considerare solo quella classe e le sue derivate note.

#### Scenario: case Lupo
- **WHEN** `switch type a` ha `case Lupo` e nel ramo si esegue `a.Mangia(Carne())`
- **THEN** non compare nessuna riga per quella chiamata

### Requirement: Chiamate di un metodo vincolato
Se il metodo e' vincolato, `verify` SHALL dare per gli argomenti gli stessi obblighi di una chiamata risolta, anche quando la classe esatta non si conosce, e SHALL usare per il risultato il tipo dichiarato nella base. Gli effetti SHALL restare sconosciuti; i contratti seguono il loro requisito.

#### Scenario: argomento sbagliato
- **WHEN** `class A` ha `proc p(int a)` e `proc usa(A! x)` esegue `x.p("ciao")`
- **THEN** l'obbligo `type of a` e' `refuted`

#### Scenario: argomento giusto
- **WHEN** `usa` esegue `x.p(1)`
- **THEN** non compare nessuna riga, come per ogni obbligo ovvio

### Requirement: Attributi ristretti con redef
Una scrittura di un attributo aperto SHALL essere `proved` solo se il valore va bene per tutte le classi note a cui l'oggetto puo' appartenere; altrimenti `type of <x> not proved`, con una riga `reason:` che nomina le classi che lo restringono. Su un'istanza di classe esatta SHALL valere il tipo di quella classe.

#### Scenario: il metodo della base
- **WHEN** `Person.RoomMate(Person p)` esegue `roommate := p`, `Person` e' `not liskov` e `Man` ha `redef Man roommate`
- **THEN** compare `type of roommate not proved` con `reason: Man.roommate is Man`

#### Scenario: istanza esatta
- **WHEN** `var Person u := Man()` e poi `u.roommate := Woman()`
- **THEN** l'obbligo e' `refuted`

### Requirement: Le regole sulle ridefinizioni vincolate nell'obbligo class
L'obbligo `class C` SHALL comprendere le regole di `redef`, delle ridefinizioni e delle interfacce, con lo stesso messaggio dell'interprete, e SHALL essere `not proved` quando un tipo coinvolto non e' modellato.

#### Scenario: firma diversa
- **WHEN** una derivata cambia il tipo di un parametro di un metodo vincolato
- **THEN** l'obbligo `class` e' `refuted` e la riga `error:` e' il messaggio dell'interprete

### Requirement: L'obbligo post of C.m di una ridefinizione
Per ogni metodo di una classe del modulo che deve mantenere dei `post` ereditati, `verify` SHALL dare a fine metodo l'obbligo `post of C.m` per ognuno, con i parametri d'ingresso e sotto l'ipotesi dei `pre` della base. SHALL essere `refuted` anche con valori approssimati, se il percorso non lo e' e nessun valore possibile lo soddisfa.

#### Scenario: una commissione
- **WHEN** `ConCommissione.Preleva` esegue `amount := amount + 1`, `inherited(amount)` e `Conto.Preleva` ha `post saldo = old.saldo - amount`
- **THEN** compare `post of Conto.Preleva refuted` sulla riga dell'`end`

#### Scenario: la base chiamata com'e'
- **WHEN** `Limitato.Preleva` esegue solo `inherited(amount)`
- **THEN** `post of Conto.Preleva` e' `proved`

### Requirement: L'obbligo pre wider than C.m
Per ogni `pre` di una ridefinizione che deve mantenere il contratto di `C.m`, `verify` SHALL dare l'obbligo `pre wider than C.m`: con i `pre` di `C.m` vale anche quel `pre`.

#### Scenario: un limite in piu'
- **WHEN** `Conto.Preleva` ha `pre n > 0` e `Limitato.Preleva` ha `pre n > 0 and n <= 10`
- **THEN** compare `pre wider than Conto.Preleva refuted` con `counterexample: n = 11`

### Requirement: Contratti ereditati da un altro modulo
Quando il metodo ridefinito e' di un altro modulo e ha un contratto, i due obblighi SHALL essere `not proved` con `reason: the contract is in another module`.

#### Scenario: base importata
- **WHEN** `class Vicino(q.Lontano)` ridefinisce `p`, che in `q` ha un `post`
- **THEN** compare `post of q.Lontano.p not proved`

### Requirement: Il contratto su un ricevente non esatto
Alla chiamata `o.m(args)` di un metodo vincolato, con `o` che puo' essere di una derivata, `verify` SHALL dare l'obbligo `pre of C.m` del metodo della classe dichiarata, mai `refuted` e non usato come ipotesi dopo la chiamata, e SHALL supporre dopo la chiamata i `post` promessi, a condizione che all'ingresso valessero i loro `pre`. Con riferimenti `@`, variadici o un metodo di un altro modulo il contratto SHALL restare sconosciuto.

#### Scenario: il post serve
- **WHEN** `proc paga(Conto! c)` ha `pre c.saldo >= 0`, esegue `c.Preleva(50)` e poi `assert c.saldo = prima - 50`
- **THEN** l'`assert` e' `proved`

#### Scenario: il pre non si suppone
- **WHEN** `proc libero(Conto! c, int! n)` esegue `c.Preleva(n)`, `assert n > 0`
- **THEN** `pre of Conto.Preleva` e' `not proved` e l'`assert` non e' `proved`

### Requirement: inherited è una chiamata risolta
In un metodo di una classe non generica del modulo `inherited(args)`, `inherited.m(args)` e `X.m(args)` SHALL essere risolte come una chiamata su un ricevente esatto, con il metodo della base e `this`: `pre of A.m`, i `post` come ipotesi, il tipo del risultato. Se le basi non sono tutte del modulo il valore SHALL essere sconosciuto, con gli effetti di una chiamata, senza fermare l'unità.

#### Scenario: metodo con inherited
- **WHEN** `B.f()` ritorna `inherited() + 1` e `A.f` è `func int! f()`
- **THEN** l'obbligo `operand` di quella riga non compare: il risultato non è nil

### Requirement: Corpo ed effetti di un ricevente non esatto
Di una chiamata `o.m(args)` con `o` che può essere un'istanza di una classe derivata (un parametro, un
attributo, una variabile del modulo letta in una funzione, `this`, `m()` nudo in un metodo) `verify` SHALL NOT
usare il corpo di `C.m`, e SHALL trattarne gli effetti come quelli di una chiamata non risolta. I contratti, gli
argomenti e il tipo del risultato seguono i requisiti sui metodi vincolati e aperti.

#### Scenario: un metodo aperto
- **WHEN** `A` è `not liskov` e una `proc p(A! a)` esegue `? a.m(0)`
- **THEN** il rapporto non contiene `pre of A.m` per quella chiamata

### Requirement: La riga found ed expected
Un obbligo `type of <x>` o `argument <p> of <f>` confutato o non dimostrato SHALL essere seguito da `  found <T>, expected <U>`: `U` il tipo dello slot, `T` il tipo dei valori che non vanno bene. SHALL NOT comparire se uno dei due non si sa scrivere, se sono uguali o se segue una riga `reason:`. La riga dell'obbligo SHALL restare la stessa.

#### Scenario: una classe
- **WHEN** `Lupo.Mangia(Carne c)` e' chiamato con `Erba()`
- **THEN** sotto `type of c refuted` compare `  found Erba, expected Carne`

#### Scenario: solo nil non va bene
- **WHEN** un parametro `int x` e' scritto in `var int! y`
- **THEN** compare `  found nil, expected int!`

#### Scenario: un letterale
- **WHEN** si verifica `var array[int] a := [1, "x"]`
- **THEN** compare `  found array[int|str], expected array[int]`

### Requirement: Il tipo trovato quando non si conosce
Quando di un valore che non va bene non si conosce il tipo, la riga SHALL dire `found any`. Le classi e gli enum di un altro modulo SHALL avere il nome qualificato.

#### Scenario: un parametro any
- **WHEN** un parametro `any x` e' scritto in `var int n`
- **THEN** compare `  found any, expected int`

#### Scenario: un altro modulo
- **WHEN** `q.mangia(Erba c)` e' chiamata con un `Sasso()` del programma
- **THEN** compare `  found Sasso, expected q.Erba`

### Requirement: Sort in verify
Per `a.Sort(f)` `verify` SHALL dare l'obbligo `argument order of array.Sort`: `proved` se `f` e' `nil` o una func del modulo che dichiara `<Compare[X]>` con `X` adatto agli elementi, `refuted` se certamente non lo e', altrimenti `not proved`. Dopo la chiamata SHALL conservare la lunghezza dell'array e trattare gli elementi come sconosciuti, con il risultato uguale all'array.

#### Scenario: confronto non dichiarato
- **WHEN** una func ha `a.Sort(altra)` e `altra` non dichiara `<Compare[int]>`
- **THEN** l'obbligo e' `refuted`

#### Scenario: la lunghezza
- **WHEN** una proc riceve `array[int]! a` ed esegue `var int! n := a.Len`, `a.Sort()`, `assert a.Len = n`
- **THEN** l'`assert` e' `proved`

### Requirement: Leggi generiche in verify
`verify` SHALL accettare le leggi generiche senza verificarne il corpo e SHALL NOT usarle come ipotesi.

#### Scenario: modulo con leggi generiche
- **WHEN** si verifica un modulo con `law [T] compare.opposti(T a, T b) ...`
- **THEN** nessun obbligo riguarda la legge

### Requirement: type of x per gli enum di una classe

L'enum di una classe non generica SHALL essere un tipo modellato come quello del modulo, scritto `e`
nel corpo della classe e nei metodi, `C.e` fuori, `q.C.e` da un altro modulo letto. L'enum ereditato da
una classe derivata SHALL essere lo stesso tipo. L'enum di una classe generica resta sconosciuto.

#### Scenario: un valore dell'enum in un attributo
- **WHEN** una classe `Persona` dichiara `enum sesso maschio, femmina` e `var sesso genere`, e un `with genere = sesso.maschio Uomo`
- **THEN** l'obbligo `operand` del `with` e' `proved`

#### Scenario: un intero in un attributo
- **WHEN** un metodo `cambia(int! n)` di `Persona` esegue `genere := n`
- **THEN** il rapporto contiene `type of genere refuted` e `found int, expected Persona.sesso`

#### Scenario: enum ereditato
- **WHEN** `Studente` deriva da `Persona` e una proc con `Studente.sesso! s` esegue `var Persona.sesso! t := s`, poi `assert (t is Persona.sesso)`
- **THEN** l'`assert` e' `proved`

#### Scenario: due enum con lo stesso nome
- **WHEN** il modulo e la classe `Persona` dichiarano un `enum colore`, e una proc scrive il `colore.rosso` del modulo nell'attributo `var colore occhi` di una `Persona`
- **THEN** il rapporto contiene `type of occhi refuted`

### Requirement: I valori degli enum

`verify` SHALL decidere `=`, `<>` e `switch` fra due valori dello stesso enum quando li conosce, anche dopo
la fusione di due rami. Un valore sconosciuto SHALL essere uno di quelli dichiarati dall'enum. Due valori
di enum diversi SHALL essere diversi.

#### Scenario: due valori diversi
- **WHEN** il modulo dichiara `enum colore rosso, verde, blu` e una proc esegue `assert colore.rosso = colore.blu`
- **THEN** l'`assert` e' `refuted`

#### Scenario: l'ultimo caso di uno switch
- **WHEN** una proc con `colore! k` ha uno `switch k` con `case colore.rosso`, `case colore.verde` e un `else` con `assert k = colore.blu`
- **THEN** con `--all` l'`assert` e' `proved`

#### Scenario: dopo un if
- **WHEN** `k` vale `colore.rosso`, poi `if b` gli assegna `colore.verde`, poi c'e' `assert (k = colore.verde) = b`
- **THEN** con `--all` l'`assert` e' `proved`

### Requirement: Il valore di un enum nel controesempio

Nel controesempio un ingresso di un enum di cui l'obbligo usa il valore SHALL essere scritto con l'enum e il
valore, e l'interprete con quel valore SHALL fallire nel punto dell'obbligo.

#### Scenario: un parametro
- **WHEN** una proc con `colore! k` esegue `assert k <> colore.blu`
- **THEN** il rapporto contiene `refuted` e `counterexample: k = colore.blu`

### Requirement: Una costante del modulo di un enum

Una costante del modulo il cui valore e' un valore di un enum SHALL essere letta nelle func e nelle proc con
quel valore, anche da un altro modulo letto, come le costanti intere.

#### Scenario: la costante
- **WHEN** il modulo dichiara `const colore PRIMO := colore.rosso` e una proc esegue `assert PRIMO = colore.rosso`
- **THEN** con `--all` l'`assert` e' `proved`

### Requirement: Gli argomenti di Init

Una costruzione `C(args)`, con `C` una classe non generica del modulo, SHALL dare gli obblighi di una
chiamata risolta di `Init`: `arguments of C.Init`, `type of` ogni parametro e `pre of C.Init`.

#### Scenario: un pre falso
- **WHEN** `Init(colore! k, int! g := 1)` ha `pre g > 0` e una proc esegue `Lampada(colore.verde, 0)`
- **THEN** il rapporto contiene `pre of Lampada.Init refuted`

#### Scenario: un parametro che non c'e'
- **WHEN** `Init` ha solo il parametro `k` e una proc esegue `B(z := 2)`
- **THEN** il rapporto contiene `arguments of B.Init refuted` e `error: parameter 'z' not found calling Init`

### Requirement: La costruzione eseguita

L'oggetto costruito SHALL avere gli attributi che gli danno gli inizializzatori (prima quelli delle basi) e
poi `Init`, con gli argomenti passati. Se il loro codice non si puo' seguire (un ciclo, un `try`, una
chiamata sconosciuta) la costruzione SHALL avere gli effetti di una chiamata, e l'oggetto SHALL restare
un'istanza esatta di `C`.

#### Scenario: un attributo scritto da Init
- **WHEN** `Init(colore! k)` esegue `c := k`, la classe ha `with c = colore.verde Accesa` e una proc esegue `var Lampada l := Lampada(colore.verde)` e `assert (l is Lampada.Accesa)`
- **THEN** con `--all` l'`assert` e' `proved`

#### Scenario: Init con un ciclo
- **WHEN** `Init(int! k)` assegna `n := k` dentro un `for`, e una proc esegue `var Conta c := Conta(5)` e `assert c.n = 5`
- **THEN** l'`assert` e' `not proved`

### Requirement: I membri esposti di un'interfaccia in verify

L'obbligo `class C` SHALL seguire le regole dell'interprete sui membri che `<I>` chiede, con gli stessi messaggi.

#### Scenario: un local non richiesto
- **WHEN** a `C <I>` manca solo un attributo `local` di `I`
- **THEN** con `--all` il rapporto contiene `class C proved`

#### Scenario: un membro reso local
- **WHEN** un attributo esposto di `I` e' `local` in `C <I>`
- **THEN** il rapporto contiene `class C refuted` e `error: class m.C: x is local, but m.I exposes it`

### Requirement: Un post che chi implementa non promette

Dopo una chiamata di `I.p` su un ricevente che puo' essere di una classe che implementa `I`, un `post` che nomina un membro `local` di `I` SHALL NOT essere un'ipotesi. Su un'istanza certamente di `I` SHALL esserlo.

#### Scenario: un parametro
- **WHEN** `I.p()` ha `post x = nascosto and x = 1`, con `nascosto` `local`, e una proc con `I! o` esegue `o.p()` e `assert o.x = 1`
- **THEN** l'`assert` e' `not proved`

#### Scenario: un pre che nomina un local
- **WHEN** `I.r()` ha `pre nascosto >= 0`, con `nascosto` `local`, e `C <I>` scrive `r()` con un suo `pre`
- **THEN** il rapporto contiene `pre wider than I.r not proved` con `reason: the contract names a local member`

### Requirement: I metodi che chi implementa puo' non avere

Su un ricevente che puo' essere di una classe che implementa `I`, `o.Init` e `o.Done` SHALL dare l'obbligo `member` al piu' `not proved`, e i `post` di `I.Clone` e `I.Print` SHALL NOT essere ipotesi.

#### Scenario: Init su un parametro
- **WHEN** `I` ha `proc Init(int! a)` e una proc con `I! o` esegue `o.Init(3)`
- **THEN** il rapporto contiene `member Init of I not proved`

### Requirement: L'attributo di un'interfaccia e quello di chi la implementa

Sullo stesso oggetto l'attributo `x` di `I` e quello di `C <I>` SHALL essere la stessa casella. Se i loro tipi sono diversi l'attributo SHALL essere un valore sconosciuto.

#### Scenario: due nomi per lo stesso oggetto
- **WHEN** un metodo di `C` con parametro `I! altro` salva `altro.x` in `prima`, scrive `x := prima + 1` e ha `assert altro.x = prima`
- **THEN** l'`assert` e' `refuted`

#### Scenario: un post mantenuto
- **WHEN** `I.q()` ha `post x = 2` e `C.q()` scrive `x := 2`
- **THEN** `post of I.q` e' `proved`

### Requirement: Le classi con un delegato

L'obbligo `class C` SHALL seguire le regole dell'interprete anche per i delegati, con gli stessi messaggi. I membri inoltrati SHALL essere membri della classe: `o.x` su un membro inoltrato SHALL NOT essere confutato come nome mancante.

#### Scenario: un membro in due delegati
- **WHEN** l'interprete rifiuta una classe perche' un membro e' in due delegati
- **THEN** il rapporto contiene `class C refuted` e `error:` con lo stesso messaggio

#### Scenario: un attributo inoltrato
- **WHEN** una proc legge `s.width`, con `s` una `ConScrollbar` che lo inoltra
- **THEN** il rapporto non contiene `member width of ConScrollbar refuted`

### Requirement: Gli accessori al posto di un attributo inoltrato

Dove una classe scrive `get_x` o `set_x` per un attributo inoltrato, il rapporto SHALL contenere l'obbligo `get_x changes nothing visible` o `set_x changes no module variable`. SHALL essere `not proved`, con il motivo, se l'accessore modifica una variabile di modulo o, per `get_x`, un attributo non `local` o il contenuto di un oggetto, o se non si sa. SHALL NOT essere `refuted`.

#### Scenario: un risultato salvato
- **WHEN** `get_width` scrive solo un attributo `local` della classe
- **THEN** l'obbligo e' `proved`

#### Scenario: un contatore
- **WHEN** `get_width` scrive l'attributo `letture`, non `local`
- **THEN** l'obbligo e' `not proved` con `reason: it changes letture`

### Requirement: Il valore di un attributo inoltrato

Di un'istanza esatta un attributo inoltrato SHALL valere quanto quello del delegato, se la classe non scrive il suo `get_x`; altrimenti se ne SHALL conoscere solo il tipo. Un metodo inoltrato SHALL contare come una chiamata sconosciuta.

#### Scenario: la scrittura sul delegato
- **WHEN** una proc esegue `var Conto c := Conto()`, `var Nudo d := Nudo(c)`, `c.saldo := 5` e poi `assert d.saldo = 5`, con `Nudo` che inoltra tutto
- **THEN** l'`assert` e' `proved`

#### Scenario: un altro nome
- **WHEN** `var Conto p := Nudo(c)`, `prima := p.saldo`, `c.saldo := 1000` e poi `assert p.saldo = prima`
- **THEN** l'`assert` non e' `proved`

### Requirement: Gli attributi in reads of f e modifies of f

Nei metodi gli obblighi `reads of f` e `modifies of f` SHALL contare anche gli attributi di `this`, con le regole delle variabili del modulo: assegnazione,
passaggio con `@`, contenuto cambiato attraverso il nome. Un attributo usato e non coperto da `this.x` o da `this` SHALL dare `refuted`. Gli attributi di
un altro oggetto SHALL non contare.

#### Scenario: un attributo dimenticato
- **WHEN** `func int! add1(int! i) reads xxx, yyy modifies xxx` esegue alla riga 15 `zzz := xxx`, con `zzz` attributo
- **THEN** `modifies of ipcSrv.add1 refuted`, con `error: not in the list: this.zzz (line 15)`

#### Scenario: un attributo dichiarato
- **WHEN** la stessa func ha `modifies xxx, this.zzz`, o `modifies xxx, this`
- **THEN** l'obbligo e' `proved`

#### Scenario: il contenuto di un attributo
- **WHEN** un metodo con `modifies nil` esegue `voci["a"] := 1`, con `voci` attributo
- **THEN** l'obbligo e' `refuted` e nomina `this.voci`

### Requirement: Un attributo ereditato nelle liste

In una classe con basi `verify` SHALL controllare che ogni `this.x` delle liste sia un attributo della classe, proprio o ereditato. Se non lo e' l'obbligo
SHALL essere `refuted`; se una base non si conosce SHALL essere `not proved`.

#### Scenario: attributo della base
- **WHEN** `class B(A)`, `A` ha `n`, e un metodo di `B` con `modifies this.n` esegue `n := 1`
- **THEN** l'obbligo e' `proved`

### Requirement: Gli attributi con --effects

`cpl2-verify --effects` SHALL elencare nei metodi gli attributi di `this`, scritti `this.x`, insieme alle variabili dei moduli.

#### Scenario: un metodo che scrive un attributo
- **WHEN** il metodo `add1` della riga 12 esegue `xxx := yyy` e `zzz := xxx`, con `zzz` attributo
- **THEN** l'output contiene `c:12: modifies of ipcSrv.add1: this.zzz, xxx`

### Requirement: Un osservatore mantiene il suo evento

Per ogni osservatore `verify` SHALL dare l'obbligo `modifies of <Classe>.<evento>`: che non modifichi gli attributi e le variabili del modulo di chi emette che il `modifies` dell'evento non nomina,
comprese le funzioni che chiama. Deciso senza risolutore: `refuted` con il nome e la riga, `not proved` se non si sa. Cambiare se stesso o il proprio modulo
SHALL essere permesso.

#### Scenario: cambia l'osservato
- **WHEN** l'evento `cambiato` di `Termometro` ha `modifies nil` e l'osservatore esegue `t.gradi := 0`
- **THEN** l'obbligo e' `refuted` e nomina `gradi`

#### Scenario: cambia se stesso
- **WHEN** l'osservatore scrive solo `testo`, un attributo della sua classe
- **THEN** l'obbligo e' `proved`

### Requirement: Il pre di un evento per chi osserva

Nel corpo di un osservatore il `pre` dell'evento SHALL essere un'ipotesi, con i nomi di chi emette letti sull'oggetto osservato, e alla fine l'obbligo
`pre of <Classe>.<evento> at the end`. Un `pre` dell'osservatore SHALL dare `pre of <osservatore> when observing <Classe>.<evento>`, che non e' `proved` se non
segue da quello dell'evento.

#### Scenario: il valore nuovo
- **WHEN** l'evento e' `cambiato(int! nuovo) modifies nil nuovo = gradi >>` e `proc aggiorna(int! v) observer t.cambiato` inizia con `assert v = t.gradi`
- **THEN** l'`assert` e' `proved`

### Requirement: Gli obblighi di chi emette

A ogni emissione `verify` SHALL dare gli obblighi `pre of <Classe>.<evento>` e, se la classe ha invarianti, `invariant of <Classe>`. Se il codice non gira
sicuramente sulla stessa istanza SHALL dare anche `emission of <Classe>.<evento>`, `refuted` quando e' certo che non puo' emettere.

#### Scenario: un oggetto a meta'
- **WHEN** una classe con `invariant a = b` esegue `a := 1`, emette, e poi `b := 1`
- **THEN** `invariant of` quella classe non e' `proved` sulla riga dell'emissione, e ha un controesempio possibile

#### Scenario: emettere da fuori
- **WHEN** il programma esegue `t.cambiato(5)` fuori da `Termometro`
- **THEN** `emission of Termometro.cambiato` e' `refuted` con il messaggio dell'interprete

### Requirement: Che cosa resta dopo un'emissione

Dopo un'emissione SHALL restare noti gli attributi della classe che emette e le variabili del suo modulo che `modifies` non nomina. Tutto il resto, compresi i
parametri `@`, SHALL essere sconosciuto. Senza `modifies` SHALL esserlo tutto.

#### Scenario: l'attributo resta
- **WHEN** un metodo esegue `gradi := g`, `cambiato(g)`, `assert gradi = g`, e `cambiato` ha `modifies nil`
- **THEN** l'`assert` e' `proved`

#### Scenario: la risposta
- **WHEN** un metodo esegue `chiusura(@no)` con `no` a `false`, poi `assert not no`
- **THEN** l'`assert` non e' `proved`

### Requirement: Un osservatore che non mantiene l'evento

Se per un osservatore dei moduli letti il rispetto di `modifies` non e' `proved`, cio' che si dimostra grazie a quella clausola SHALL essere
`proved assuming observers`, nascosto senza `--all` e contato nel riepilogo come le altre ipotesi.

#### Scenario: un osservatore sbagliato
- **WHEN** un osservatore di `cambiato` scrive `t.gradi`, e chi emette ha `assert gradi = g` dopo l'emissione
- **THEN** l'`assert` e' `proved assuming observers`

### Requirement: Le funzioni di term non cambiano il programma

Per `verify` una funzione del modulo `term` SHALL lasciare com'erano variabili dei moduli, attributi e contenitori. I risultati di `Key`, `Width`, `Height`, `MouseRow` e `MouseCol` SHALL poter essere `nil`.

#### Scenario: variabile del modulo
- **WHEN** una proc esegue `n := 1`, poi `term.Key()`, poi `assert n = 1`, con `n` variabile del modulo
- **THEN** l'`assert` e' `proved`

#### Scenario: risultato che puo' mancare
- **WHEN** una proc esegue `var str! k := term.Key(100)`
- **THEN** `type of k` e' `not proved`

### Requirement: Le condizioni delle funzioni di term

`verify` SHALL dare `pre of term.Fit`, `pre of term.Key` e `pre of term.Style` per una larghezza o un tempo negativi e per un nome di stile che non e' un solo carattere. SHALL non dare obblighi sul terminale aperto o chiuso.

#### Scenario: larghezza negativa
- **WHEN** una proc esegue `term.Fit("a", n)` con `n` un parametro `int!`
- **THEN** `pre of term.Fit` e' `refuted` con un `n` negativo

### Requirement: I moduli di libreria in verify

`verify` SHALL cercare i moduli importati nelle stesse cartelle e nello stesso ordine dell'interprete. Un modulo che non c'e' in nessuna, o un import che l'interprete rifiuta perche' due file hanno lo stesso nome completo, SHALL dare `import <nome> refuted`.

#### Scenario: nella libreria
- **WHEN** `tui.pcd` c'e' solo in `lib/` e si esegue `cpl2-verify --all prog.pcd` su un programma con `import tui`
- **THEN** il rapporto contiene `import tui proved`

#### Scenario: con --path
- **WHEN** `x.pcd` c'e' solo in `comuni/` e il programma esegue `import x`
- **THEN** `cpl2-verify --path comuni --all prog` da' `import x proved`, e `cpl2-verify prog` da' `import x refuted`

### Requirement: Le attese con un Timer eseguono codice

Se il programma o un modulo letto usa `time.Timer`, `verify` SHALL trattare `time.Sleep` e `term.Key` come codice sconosciuto. Altrimenti SHALL considerarle senza effetti.

#### Scenario: con un timer
- **WHEN** l'osservatore di un timer modifica la variabile `n` del modulo, e il programma esegue `n := 1`, `time.Sleep(500)`, `assert n = 1`
- **THEN** l'`assert` non e' `proved`

#### Scenario: senza timer
- **WHEN** nessun modulo usa `time.Timer` e il programma esegue `n := 1`, `time.Sleep(500)`, `assert n = 1`
- **THEN** l'`assert` e' `proved`

### Requirement: La condizione di Sleep e di Timer

`verify` SHALL dare l'obbligo `pre of time.Sleep` sul tempo non negativo, e lo stesso controllo su `interval` alla creazione di un `time.Timer`.

#### Scenario: tempo negativo
- **WHEN** il programma esegue `time.Sleep(-1)`
- **THEN** l'esito e' `pre of time.Sleep refuted`

### Requirement: Attributi delle classi importate

Di un attributo di una classe di un modulo letto, o ereditato da una sua classe, `verify` SHALL usare il tipo dichiarato. Leggerlo SHALL NOT contare come codice sconosciuto. Un `T!`, letto fuori dalla costruzione, SHALL essere non nil solo come ipotesi (`proved assuming attributes`).

#### Scenario: concatenare un attributo
- **WHEN** `nome` e' un `tui.Field` e si scrive `var str s := "Ciao " + nome.text`
- **THEN** l'obbligo `operand` e' `proved assuming attributes` e `type of s` e' `proved`

#### Scenario: attributo senza valore iniziale
- **WHEN** `c.vuoto` e' dichiarato `var str! vuoto` in un altro modulo e si scrive `var str! b := c.vuoto`
- **THEN** `type of b` e' `proved assuming attributes`

### Requirement: Scritture su attributi importati

Assegnare un attributo di una classe importata SHALL dare l'obbligo `type of <attributo>` con il tipo dichiarato, e poi contare come codice sconosciuto.

#### Scenario: tipo sbagliato
- **WHEN** `nome` e' dichiarato `var str!` in un altro modulo e si scrive `c.nome := 5`
- **THEN** `type of nome` e' `refuted`

### Requirement: Attributi di tipo unione

Un attributo di tipo unione SHALL valere una delle sue alternative, o nil se il tipo lo ammette.

#### Scenario: int o str
- **WHEN** `v` e' dichiarato `var int|str v` e si scrive `var int|str m := u.v`
- **THEN** `type of m` e' `proved`

### Requirement: L'obbligo use of

Leggere un nome il cui tipo esclude `nil`, dichiarato senza valore, SHALL dare l'obbligo `use of <nome>` quando sul cammino puo' essere ancora `nil`. Dopo la lettura il nome SHALL essere considerato non nil.

#### Scenario: mai assegnata
- **WHEN** un programma dichiara `var int! i` e poi esegue `? i`
- **THEN** `use of i` e' `refuted`

#### Scenario: assegnata in un ramo solo
- **WHEN** `i` e' assegnata solo `if b`, con `b` parametro, e poi letta
- **THEN** `use of i` e' `refuted` e il controesempio da' il valore di `b`

#### Scenario: variabile di modulo letta in una funzione
- **WHEN** una funzione legge una variabile di modulo `var int! i` dichiarata senza valore
- **THEN** `use of i` non e' `proved`

### Requirement: L'obbligo value of

Alla fine di `Init`, o alla costruzione di una classe senza `Init`, ogni attributo che esclude `nil`, anche ereditato e non dentro un `with`, SHALL dare l'obbligo `value of <Classe>.<attributo>` se non ha un valore iniziale.

#### Scenario: Init completo
- **WHEN** `Init` assegna l'attributo in ogni cammino
- **THEN** `value of C.a` e' `proved`

#### Scenario: attributo dimenticato
- **WHEN** `Init` non assegna l'attributo
- **THEN** `value of C.a` e' `refuted`

### Requirement: Gli attributi non nil senza valore iniziale

Un attributo che esclude `nil`, letto fuori dalla costruzione, SHALL essere non nil anche se non ha un valore iniziale, come ipotesi segnalata (`proved assuming attributes`).

#### Scenario: attributo assegnato in Init
- **WHEN** un metodo legge `a`, dichiarato `var int! a` e assegnato in `Init`, e calcola `a * 2.0`
- **THEN** l'obbligo `operand` e' `proved assuming attributes`

### Requirement: Membri promessi di una classe aperta
`verify` SHALL trattare un membro dichiarato `liskov` in una classe `not liskov` come un membro di una classe normale: nelle dichiarazioni, con gli stessi messaggi dell'interprete, nelle chiamate su un ricevente di classe non esatta e nei `post` che si possono assumere dopo.

#### Scenario: il post di un metodo promesso
- **WHEN** `class Documento not liskov` ha `proc Numera(int! n) liskov` con `post numero = n`, e una proc con parametro `Documento! d` esegue `d.Numera(7)` e poi `assert d.numero = 7`
- **THEN** l'`assert` e' `proved`; senza `liskov` su `Numera` e' `not proved`

#### Scenario: il metodo ancora aperto
- **WHEN** la stessa proc esegue `d.Aggiungi(Riga())` e `Fattura.Aggiungi` prende `RigaPrezzo! r`
- **THEN** `call of Documento.Aggiungi` e' `not proved` con il motivo `Fattura.Aggiungi takes RigaPrezzo! r`

#### Scenario: una promessa non mantenuta
- **WHEN** una derivata cambia la firma di `Numera`
- **THEN** `class Fattura` e' `refuted` con lo stesso messaggio dell'interprete

### Requirement: Il motivo di una classe aperta
Quando `verify` segnala `call of C.m` perche' `m` e' aperto e la classe che lo apre ha un motivo, la riga `reason:` SHALL finire con `('not liskov': <motivo>)`.

#### Scenario: si esplora
- **WHEN** `class Documento not liskov : "le righe non si conoscono ancora"` e `Fattura.Aggiungi` prende `RigaPrezzo! r`
- **THEN** la riga e' `reason: Fattura.Aggiungi takes RigaPrezzo! r ('not liskov': le righe non si conoscono ancora)`

### Requirement: Attributi per nome con un nome costante

Quando `verify` conosce il testo di `name`, `o.LoadAttr(name)` e `o.StoreAttr(name, v)` SHALL avere gli obblighi, il valore e gli effetti di `o.x` e di `o.x := v`.

#### Scenario: un membro che manca
- **WHEN** una proc esegue `var C c := C()` e `? c.LoadAttr("q")`, e `C` non ha `q`
- **THEN** il rapporto contiene `member q of C refuted`

#### Scenario: un tipo sbagliato
- **WHEN** `x` e' un `int` di `C` e una proc esegue `var C c := C()` e `c.StoreAttr("x", "a")`
- **THEN** il rapporto contiene `type of x refuted`

#### Scenario: il valore scritto
- **WHEN** `C` e' una classe senza invarianti e una proc esegue `var C c := C()`, `c.StoreAttr("x", 7)` e `assert c.x = 7`
- **THEN** con `--all` l'`assert` e' `proved`

### Requirement: LoadAttr con un nome qualunque

Con un nome che `verify` non conosce, `LoadAttr` su un'istanza SHALL dare un valore qualunque, senza effetti, e l'obbligo `pre of instance.LoadAttr`, `not proved`.

#### Scenario: gli attributi restano
- **WHEN** una proc con un parametro `str! n` costruisce `c`, esegue `c.x := 1`, `? c.LoadAttr(n)` e `assert c.x = 1`
- **THEN** il rapporto contiene `pre of instance.LoadAttr not proved` e l'`assert` e' dimostrato

### Requirement: StoreAttr con un nome qualunque

Con un nome che `verify` non conosce, `StoreAttr` su un'istanza SHALL dare l'obbligo `pre of instance.StoreAttr`, `not proved`, e dopo ogni attributo di ogni oggetto SHALL avere un valore qualunque
del suo tipo. Le variabili dei moduli SHALL restare com'erano.

#### Scenario: un attributo
- **WHEN** una proc con un parametro `str! n` costruisce `c`, esegue `c.x := 1`, `c.StoreAttr(n, 2)` e `assert c.x = 1`
- **THEN** il rapporto contiene `pre of instance.StoreAttr not proved` e l'`assert` e' `not proved`

#### Scenario: una variabile del modulo
- **WHEN** una proc esegue `g := 1`, con `g` una variabile `int` del modulo, poi `c.StoreAttr(n, 2)` e `assert g = 1`
- **THEN** l'`assert` e' dimostrato

#### Scenario: modifies
- **WHEN** un metodo con `modifies this.x` esegue `this.StoreAttr(n, 2)`
- **THEN** `modifies of` quel metodo e' `not proved`

### Requirement: AttrType in verify

`AttrType` su un'istanza SHALL non avere effetti e SHALL avere l'obbligo `pre of instance.AttrType`, `refuted` per un nome certamente di un membro che non e' un attributo e `not proved` per un
nome che `verify` non conosce. Un nome costante che manca SHALL dare l'obbligo `member <x> of C`.

#### Scenario: un metodo
- **WHEN** una proc esegue `var C c := C()` e `? c.AttrType("m")`, con `m` un metodo di `C`
- **THEN** il rapporto contiene `pre of instance.AttrType refuted`

### Requirement: for each su un'istanza in verify

`verify` SHALL dimostrare `for each` su un'istanza di una classe che conosce e che dichiara `Iterable`, e confutarlo su un'istanza esatta di una classe che non la dichiara. A ogni giro SHALL valere quello che vale dopo una chiamata a codice
sconosciuto.

#### Scenario: dichiarata
- **WHEN** `Conta` dichiara `<Iterable[int]>` e una proc scorre `Conta()`
- **THEN** il rapporto non contiene un `for each` da dimostrare o confutato

#### Scenario: non dichiarata
- **WHEN** `P` non dichiara `Iterable` e una proc esegue `for each any x in P()`
- **THEN** il rapporto contiene `for each refuted`

### Requirement: Import con i punti

`verify` SHALL risolvere `geo.base.x` dopo `import geo.base` come l'interprete, anche quando e' importato il modulo `geo`. Un nome che la cartella
non ha SHALL essere `name x of geo refuted`; uno scontro fra il modulo `geo` e un modulo della cartella SHALL essere `import <nome> refuted` con il
messaggio dell'interprete. Le liste di `reads` e `modifies` SHALL nominare i moduli come sono scritti nell'`import`.

#### Scenario: un modulo non importato
- **WHEN** una proc legge `geo.niente` dopo `import geo.base`
- **THEN** l'obbligo `name niente of geo` e' `refuted`

#### Scenario: lo scontro
- **WHEN** `geo` dichiara `v` e il programma importa `geo` e poi `geo.v`
- **THEN** `import geo.v` e' `refuted` con `error: import geo.v: module geo already has a name 'v'`

### Requirement: Due file con lo stesso nome completo

`verify` SHALL dare `import <nome> refuted` quando il nome completo e' gia' di un altro file, anche se il file nuovo era gia' stato letto con un altro
nome.

#### Scenario: file gia' letto
- **WHEN** un file di `--path p/geo` e' stato letto come `b`, un altro come `geo.b`, e il programma `p/main` importa `geo.b`
- **THEN** `import geo.b` e' `refuted`

### Requirement: Le variabili di un thread
Per ogni `start f(...)` di una func nota `verify` SHALL dare l'obbligo `start of f`: `refuted` quando `f`, anche attraverso le chiamate, usa una variabile di modulo che non e' ne' costante ne' `shared`, `not proved` quando chiama codice sconosciuto.

#### Scenario: attraverso una chiamata
- **WHEN** `f` chiama `g`, e `g` legge la variabile `n` non `shared`
- **THEN** `start of f` e' `refuted` e il messaggio nomina `n`

### Requirement: Le variabili shared nella verifica
All'inizio di un `own` le variabili elencate SHALL avere un valore qualunque del loro tipo, e la condizione di `when` SHALL essere un'ipotesi del corpo. `verify` SHALL NOT ricordare il loro valore dopo la fine di `own`.

#### Scenario: la condizione
- **WHEN** il corpo di `own coda when coda.Len > 0` esegue `coda.Remove(0)`
- **THEN** `pre of array.Remove` e' `proved`

#### Scenario: due own di seguito
- **WHEN** un `own n` esegue `n := 1` e quello dopo `assert n = 1`
- **THEN** l'`assert` e' `not proved`

### Requirement: I valori ceduti nella verifica
Dopo uno `start` `verify` SHALL NOT dare per provato un obbligo che dipende dal contenuto di un oggetto ceduto.

#### Scenario: un array ceduto
- **WHEN** `a` e' `[1, 2]`, si esegue `start f(a)` e poi `? a[0]`
- **THEN** l'obbligo `index` non e' `proved`

### Requirement: Canali in verify
`verify` SHALL conoscere il tipo degli elementi di un canale: un valore letto e' del tipo dell'elemento, e uno spedito dal tipo sbagliato SHALL essere segnalato. Le operazioni su un canale SHALL non far dimenticare le variabili del programma, tranne il contenuto del valore spedito.

#### Scenario: un elemento non nil
- **WHEN** `for each int! x in c` scorre un `channel[int!]! c` e il corpo esegue `? x + 1`
- **THEN** nessun operando nil e' segnalato

#### Scenario: una variabile dopo Next
- **WHEN** si esegue `n := 1`, poi `c.Next()`, poi `assert n = 1` con `n` variabile di modulo non `shared`
- **THEN** l'`assert` e' dimostrato

### Requirement: start di un generatore in verify
`verify` SHALL dare l'obbligo `start of g` anche per un generatore, e SHALL considerare il risultato un canale non nil con il tipo dichiarato dal generatore.

#### Scenario: una variabile di modulo
- **WHEN** il corpo di `g` legge la variabile di modulo `n`, non `shared`, e si esegue `start g()`
- **THEN** `start of g` e' `refuted`

#### Scenario: il tipo
- **WHEN** `g` e' un generatore di `int` e si esegue `var channel[str] c := start g()`
- **THEN** `type of c` e' `refuted`

### Requirement: verify e start max
`verify` SHALL dare per `start max n f(x)` gli stessi obblighi e gli stessi effetti di `start f(x)`, e in piu' l'obbligo `type of max`: `n` e' un `int` non `nil`. Se `f` e' certamente un generatore, `start of f` SHALL essere `refuted`.

#### Scenario: un massimo nil
- **WHEN** una proc con il parametro `int m` esegue `start max m f(1)`
- **THEN** `type of max` e' `refuted`, con il controesempio `m = nil`

### Requirement: verify e start pool
`verify` SHALL dare per `start pool n f(x)` gli stessi obblighi e gli stessi effetti di `start f(x)`, e in piu' `type of pool` (`n` e' un `int` non `nil`) e `pre of start pool` (`n` e' almeno 1). Se `f` e' certamente un generatore, `start of f` SHALL essere `refuted`.

#### Scenario: nessun posto
- **WHEN** una proc con il parametro `int! m` esegue `start pool m f(1)`
- **THEN** `pre of start pool` e' `refuted`, con un controesempio in cui `m` e' minore di 1

#### Scenario: un generatore
- **WHEN** `g` e' un generatore del modulo e si esegue `start pool 3 g(1)`
- **THEN** `start of g` e' `refuted`

### Requirement: Register con i thread

Per una chiamata di `ipc.Register` con `multithread` o `threads` `verify` SHALL dare l'obbligo `pre of ipc.Register`: `threads` almeno 1 e non insieme a `multithread := false`, e l'oggetto `const` quando le chiamate vanno nei thread. SHALL essere `refuted` solo se la chiamata fallisce certamente.

#### Scenario: una costante del modulo
- **WHEN** si verifica `ipc.Register("conto", c, threads := 4)` con `const Conto! c := Conto()`
- **THEN** l'obbligo e' `proved`

#### Scenario: un oggetto appena costruito
- **WHEN** si verifica `ipc.Register("conto", Conto(), multithread := true)`
- **THEN** l'obbligo e' `refuted`

#### Scenario: un oggetto ricevuto
- **WHEN** l'oggetto e' un parametro della func
- **THEN** l'obbligo e' `not proved`
