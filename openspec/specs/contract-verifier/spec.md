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
- **WHEN** si esegue `./verify manca`
- **THEN** su stderr compare `verify: cannot open p-code file: manca.pcd` e il codice d'uscita è 2

#### Scenario: non è p-code
- **WHEN** si esegue `./verify prog.cpl`
- **THEN** su stderr compare `verify: prog.cpl is not cpl2 p-code` e il codice d'uscita è 2

#### Scenario: solver assente
- **WHEN** si esegue `./verify --solver /non/esiste prog.pcd`
- **THEN** su stderr compare `verify: solver not found: /non/esiste` e il codice d'uscita è 2

#### Scenario: opzione sconosciuta
- **WHEN** si esegue `./verify -z prog.pcd`
- **THEN** su stderr compare `unknown option: -z`, poi l'uso, e il codice d'uscita è 2

#### Scenario: help
- **WHEN** si esegue `./verify --help`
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
valore qualunque del loro tipo dichiarato.

#### Scenario: post dimostrato
- **WHEN** si verifica `func int maxi(int! a, int! b)` con `post result >= a and result >= b` e il corpo `if a > b` `result := a` `else` `result := b` `end`
- **THEN** l'obbligo `post` è `proved`

#### Scenario: post confutato
- **WHEN** si verifica `func int f(int! a)` con `post result > a` e il corpo `result := a`
- **THEN** il rapporto contiene `f:<riga>: post refuted` e `  counterexample: a = <n>`

### Requirement: Obblighi aritmetici
Ogni `+`, `-`, `*`, meno unario, `/` e `div` fra interi SHALL dare un obbligo `overflow` (il
risultato sta in `-9223372036854775808..9223372036854775807`, la semantica di `interi-64-bit` e
`interi-senza-trabocco`), e ogni `/`,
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

### Requirement: Obblighi sugli operandi nil
Un operando di `+ - * / div mod`, del meno unario o di `< <= > >=` che può essere `nil` (uno slot
`int` o `bool` senza `!`) SHALL dare un obbligo `operand`: l'operazione su `nil` è un errore
runtime. Lo stesso per la condizione non bool di `if`/`while`/`not`/`and`/`or` e per `=`/`<>` con
le regole dell'interprete: con almeno un operando `nil` il confronto è sempre definito e non dà
obblighi; fra un int o un bool e un valore di un altro tipo non nil è un errore.

#### Scenario: parametro int senza !
- **WHEN** si verifica `func int inc(int x)` con il corpo `result := x + 1`
- **THEN** l'obbligo `operand` è `refuted` con `counterexample: x = nil`

#### Scenario: escluso dal pre
- **WHEN** la funzione ha `pre x <> nil and x < 9223372036854775807`
- **THEN** tutti i suoi obblighi sono `proved`

#### Scenario: confronto con nil
- **WHEN** si verifica `func bool vuoto(int x)` con il corpo `result := x = nil`
- **THEN** non c'è nessun obbligo `operand`

### Requirement: Obblighi di tipo
Ogni scrittura in uno slot dichiarato `int`, `int!`, `bool` o `bool!` (`VAR_STORE`, `STORE`,
`STORE_LOCAL`, `STORE_MODULE`, `STORE_RESULT`, e gli argomenti di una chiamata risolta) SHALL dare
un obbligo `type`: il valore appartiene al tipo con le regole di `--typecheck` (`nil` ammesso
senza `!`). Le scritture in slot di altri tipi non danno obblighi.

#### Scenario: nil in un int!
- **WHEN** si verifica `var int! y := nil`
- **THEN** l'obbligo `type` è `refuted`

#### Scenario: int in un bool
- **WHEN** si verifica `var bool b := 1`
- **THEN** l'obbligo `type` è `refuted`

#### Scenario: valore opaco
- **WHEN** si verifica `var str s := "a"` seguito da `var int n := s.Len`
- **THEN** l'obbligo `type` su `n` è `not proved`

### Requirement: Le chiamate risolte usano il contratto
Una chiamata posizionale (`CALL n` senza flag) a una `func` o `proc` dichiarata nello stesso
modulo e letta con `LOAD_LOCAL`/`LOAD_MODULE` SHALL dare un obbligo `pre of <nome>` per ogni suo
`pre`, e gli obblighi `type` degli argomenti; dopo la chiamata valgono i suoi `post` che parlano
solo di parametri, `result` e `old.` dei parametri.

#### Scenario: pre violato
- **WHEN** `func int dividi(int! a, int! b)` ha `pre b > 0` e il programma esegue `? dividi(1, 0)`
- **THEN** il rapporto contiene `pre of dividi refuted`

#### Scenario: post usato
- **WHEN** il programma esegue `var int m := maxi(3, 5)` e `assert m >= 5`, con `maxi` dello scenario precedente
- **THEN** l'`assert` è `proved`

#### Scenario: chiamata non risolta
- **WHEN** il programma chiama una funzione importata da un altro modulo e poi fa un `assert` sul risultato
- **THEN** l'`assert` è `not proved`

### Requirement: Gli effetti delle chiamate
Dopo una chiamata qualsiasi, le variabili di modulo e i valori passati con `@` SHALL avere un
valore qualunque del loro tipo dichiarato; le variabili locali e i parametri non `@` della
funzione in verifica restano.

#### Scenario: variabile di modulo dopo una chiamata
- **WHEN** il codice di modulo esegue `var int g := 1`, chiama una `proc p()` e poi `assert g = 1`
- **THEN** l'`assert` è `not proved`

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
Un obbligo SHALL essere `refuted` solo quando il solver trova un controesempio e il percorso che lo
raggiunge non passa da approssimazioni (valori opachi, chiamate non risolte, effetti di chiamata,
cicli, `try`); altrimenti SHALL essere `not proved`, con il controesempio come possibile.

#### Scenario: controesempio dopo un ciclo
- **WHEN** un `assert` falso per qualche valore si trova dopo un `while`
- **THEN** è `not proved` e la riga del controesempio è `  possible counterexample: ...`

### Requirement: Le dimostrazioni sono corrette
`verify` SHALL non dare mai `proved` a un obbligo che un'esecuzione del programma con
`--typecheck` può violare. Un errore runtime che ferma l'esecuzione prima del punto conta come
non-violazione.

#### Scenario: verifica contro l'interprete
- **WHEN** per ogni fixture di `test/verifica/` con un obbligo `refuted` si esegue il programma con il controesempio
- **THEN** l'interprete fallisce nel punto dell'obbligo, con il messaggio del controllo corrispondente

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

### Requirement: inherited è una chiamata opaca
`verify` SHALL trattare `LOAD_INHERITED` come un valore sconosciuto con gli effetti di una chiamata
(variabili del modulo arbitrarie, percorso approssimato), senza fermare l'unità con `unsupported`.

#### Scenario: metodo con inherited
- **WHEN** si verifica una classe il cui metodo `f()` ritorna `inherited() + 1`
- **THEN** l'unità del metodo non riporta `unsupported LOAD_INHERITED`

### Requirement: verify accetta le classi con stati

`verify` SHALL analizzare un programma con classi che hanno blocchi `with` senza fermare nessuna
unità come `unsupported`. Le dichiarazioni degli stati e la protezione degli attributi SHALL non
avere effetto sull'analisi. Il pre implicito di un metodo SHALL essere un controllo opaco della
testa: rende il percorso approssimato, quindi non dà mai un `proved` sbagliato, e fa parte della
testa del metodo come i `pre` espliciti.

#### Scenario: classe con stati
- **WHEN** si esegue `./verify --all` su un programma con la classe `File` a stati e un `assert 1 + 1 = 2` nel modulo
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
- **WHEN** si esegue `./verify --all` su `func int f(int n) pure`, `pre n >= 0`, `result := n`, `end` e `var int y := f(2)` nel modulo
- **THEN** la chiamata `f(2)` è risolta, `pre of f` è `proved` e nessuna unità è `unsupported`
