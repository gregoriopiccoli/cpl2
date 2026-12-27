# value-serialization Specification

## Purpose
Definisce il formato di testo con cui un valore di cpl2 (anche un grafo di oggetti con riferimenti
condivisi e cicli) si scrive in un file e si rilegge, la fine di un valore e di un gruppo, la lettura
dei valori scritti dal vecchio interprete `cpl`, e i metodi `Save`, `Retrieve`, `SaveTerm` e `RetrieveTerm`.

## Requirements

### Requirement: Save e Retrieve

`f.Save(value)` SHALL scrivere `value` serializzato nella posizione corrente di `f`, aperto in
scrittura; `f.Retrieve()` SHALL leggere e restituire il valore che comincia alla riga corrente di
`f`, aperto in lettura, lasciando la lettura alla riga dopo il valore. Un file SHALL poter contenere
piu' valori uno dopo l'altro, anche mescolati a righe scritte con `WriteLine` e lette con `Read`.

#### Scenario: due valori nello stesso file
- **WHEN** il programma apre `d.txt` in `"w"`, esegue `f.Save(1)`, `f.WriteLine("riga")` e `f.Save([2, 3])`, chiude, riapre in lettura ed esegue `? f.Retrieve(), " ", f.Read(), " ", f.Retrieve()`
- **THEN** stampa `1 riga [2,3]`

### Requirement: Errori di stato del file

`Save` su un file chiuso o aperto in lettura SHALL essere l'errore `Save: the file is not open for
writing`; `Retrieve` su un file chiuso o aperto in scrittura SHALL essere l'errore `Retrieve: the
file is not open for reading`; `Retrieve` quando non resta niente da leggere SHALL essere l'errore
`Retrieve: end of file`.

#### Scenario: fine del file
- **WHEN** il programma apre in lettura un file vuoto ed esegue `f.Retrieve()`
- **THEN** l'esecuzione fallisce con `Retrieve: end of file`

### Requirement: Formato a righe senza rientri

Ogni valore semplice SHALL occupare una riga intera; un contenitore o un'istanza SHALL occupare piu'
righe. Nessuna riga SHALL avere spazi iniziali aggiunti dal salvataggio e il file SHALL non avere
righe di intestazione.

#### Scenario: nessun rientro
- **WHEN** il programma salva `[[1]]` e legge il file con `ReadAll()`
- **THEN** il testo e' `[\n[\n1\n]\n]\n*--*\n`

### Requirement: nil e bool

`nil`, `true` e `false` SHALL essere scritti come le righe `nil`, `true`, `false`.

#### Scenario: costanti
- **WHEN** il programma salva `nil`, `true` e `false`
- **THEN** il file contiene le righe `nil`, `true`, `false`

### Requirement: Numeri

Una riga che comincia con `+`, `-` o una cifra SHALL essere un numero. Un `int` SHALL essere scritto
con le sole cifre e il `-` se negativo; un `float` SHALL essere scritto nella forma piu' corta che si
rilegge uguale, sempre con un `.` o un esponente. In lettura il segno `+` SHALL essere accettato; una
riga con `.`, `e` o `E` SHALL essere un `float`, una con sole cifre un `int`.

#### Scenario: giro di int e float
- **WHEN** il programma salva e rilegge `-7`, `12`, `2.5`, `-0.0` e `1000000000000.0 * 1000000000000.0 * 1000000000000.0`
- **THEN** rilegge valori uguali agli originali, gli interi come `int` e gli altri come `float`

#### Scenario: segno in lettura
- **WHEN** il file contiene la riga `+12` e il programma esegue `? f.Retrieve() + 1`
- **THEN** stampa `13`

### Requirement: Float speciali

Gli infiniti SHALL essere scritti `+inf` e `-inf`, un `nan` SHALL essere scritto `+nan`; in lettura
anche `-nan` SHALL essere un `nan`. Il segno e' obbligatorio, perche' senza la riga comincerebbe come
un'istanza o come `nil`.

#### Scenario: infinito
- **WHEN** il programma salva `1.0 / 0.0` e rilegge il valore
- **THEN** il file contiene la riga `+inf` e il valore riletto stampa `inf`

### Requirement: Stringhe

Una stringa SHALL essere scritta come `"` seguita dal testo, senza virgoletta di chiusura: la fine
della riga chiude la stringa. Nel testo `\` SHALL essere scritto `\\`, un a capo `\n` e un ritorno
carrello `\r`. In lettura una `\` seguita da un altro carattere SHALL essere un errore di formato.

#### Scenario: testo con a capo e barre
- **WHEN** il programma salva `"a" + Chr(10) + "b\c "` e rilegge il valore
- **THEN** il file contiene la riga `"a\nb\\c ` (con lo spazio finale) e il valore riletto e' uguale all'originale

### Requirement: Date e ore

Una `date`, un `datetime` e un `clocktime` SHALL essere scritti come `#` seguito dalla loro stampa,
senza `#` finale: `#2026-12-20`, `#2026-12-20 10:30:00.250`, `#10:30:00`. In lettura il tipo SHALL
essere riconosciuto dal contenuto: data con `-` e senza `:`, ora con `:` e senza `-`, istante con
entrambi.

#### Scenario: i tre tipi
- **WHEN** il programma salva `#2026-12-20#`, `#2026-12-20 10:30:00.250#` e `#10:30#` e li rilegge
- **THEN** il file contiene `#2026-12-20`, `#2026-12-20 10:30:00.250`, `#10:30:00` e i valori riletti sono uguali e dello stesso tipo

### Requirement: Valori di enum

Un valore di enum SHALL essere scritto come `e ` seguito dal modulo, dal nome dell'enum e dal valore
separati da punti (`e m.colore.rosso`); di un enum dichiarato in una classe con anche la classe (`e
m.C.colore.rosso`). In lettura SHALL dare lo stesso valore, caricando il modulo come per le istanze.

#### Scenario: identita' del valore
- **WHEN** il modulo `m` dichiara `enum colore rosso, verde`, il programma salva `colore.verde` e lo rilegge
- **THEN** il file contiene `e m.colore.verde` e `(letto = colore.verde)` vale `true`

### Requirement: Array

Un array SHALL essere scritto come una riga `[`, un valore per elemento in ordine, e una riga `]`;
un array vuoto SHALL essere la riga `[]`. In lettura l'array SHALL essere aperto (senza tipo):
assegnato a uno slot tipizzato viene marcato come un letterale.

#### Scenario: array annidato e vuoto
- **WHEN** il programma salva `[1, [], "x"]` e lo rilegge
- **THEN** il file contiene le righe `[`, `1`, `[]`, `"x`, `]` e il valore riletto stampa `[1,[],x]`

### Requirement: Dizionari

Un dizionario SHALL essere scritto come una riga `{`, per ogni voce una riga con la chiave (una
stringa) e il valore, e una riga `}`; le voci SHALL essere in ordine crescente di chiave, come
`Keys()`. Un dizionario vuoto SHALL essere la riga `{}`.

#### Scenario: chiavi in ordine
- **WHEN** il programma salva `{"b":2, "a":1}`
- **THEN** il file contiene le righe `{`, `"a`, `1`, `"b`, `2`, `}`

### Requirement: Tuple

Una tupla SHALL essere scritta come una riga `|>`, un valore per posizione e una riga `>|`; una
tupla vuota SHALL essere la riga `||`. Le tuple SHALL potersi annidare.

#### Scenario: tupla annidata
- **WHEN** il programma salva una tupla con le posizioni `1` e la tupla `|2, "a"|` e la rilegge
- **THEN** il file contiene le righe `|>`, `1`, `|>`, `2`, `"a`, `>|`, `>|` e il valore riletto e' una tupla uguale

### Requirement: Istanze

Un'istanza SHALL essere scritta come una riga `i <modulo>.<classe>`, poi una riga per attributo in
ordine alfabetico, `<nome>=` seguito dalla prima riga del valore (le altre righe del valore seguono),
e una riga `I`. Gli attributi SHALL essere i `var` e i `const` della classe e delle basi, anche
`local` e anche quelli `nil` (`x=nil`), tranne i `var default` col valore vuoto; non i metodi, gli enum, gli stati, i parametri di tipo.

#### Scenario: istanza con un attributo istanza
- **WHEN** il modulo `m` dichiara `point` con `var float x, y` e `segmento` con `var point a`, e il programma salva un segmento con `a` = il punto (3, 4)
- **THEN** il file contiene le righe `i m.segmento`, `a=i m.point`, `x=3.0`, `y=4.0`, `I`, `I`

### Requirement: Riferimenti

Istanze, array, dizionari e tuple, vuoti compresi, SHALL ricevere un numero da 1 nell'ordine in cui il
salvataggio li incontra, prima del loro contenuto; un oggetto incontrato di nuovo SHALL essere
scritto `O<numero>`. In lettura ogni oggetto SHALL ricevere il numero quando viene creato, prima del
contenuto, e `O<n>` SHALL dare quell'oggetto. La numerazione riparte da 1 a ogni `Save`/`Retrieve`.

#### Scenario: oggetto condiviso
- **WHEN** il programma salva un array che contiene due volte lo stesso array `b` e lo rilegge in `r`
- **THEN** il file contiene la riga `O2` e dopo `r[0].Append(5)` anche `r[1]` contiene `5`

#### Scenario: ciclo
- **WHEN** il programma salva un array `a` con `a.Append(a)` e lo rilegge in `r`
- **THEN** il file contiene le righe `[`, `O1`, `]` e `r[0]` e' `r` stesso

### Requirement: Valori che non si salvano

Funzioni, procedure, metodi, classi, tipi, moduli, errori, file e istanze di classi generiche SHALL
non essere salvabili: `Save` SHALL fallire con `Save: cannot serialize <valore> at <percorso>`, dove
il percorso parte da `value` e aggiunge `.<attributo>`, `[<indice>]` o `["<chiave>"]`. Nessuna riga
di quel valore SHALL essere scritta nel file.

#### Scenario: una funzione in un attributo
- **WHEN** il programma salva un array il cui elemento 1 e' un dizionario con la chiave `"f"` legata a una func
- **THEN** l'esecuzione fallisce con un errore che comincia con `Save: cannot serialize ` e finisce con ` at value[1]["f"]`

### Requirement: Ricostruzione di un'istanza

In lettura un'istanza SHALL essere creata senza chiamare `Init`; SHALL eseguire gli inizializzatori
degli attributi della classe, come una costruzione; poi ogni attributo salvato SHALL essere assegnato
con le regole di un'assegnazione (promozione da `int` a `float`, marcatura dei contenitori, check di
tipo con `--typecheck`), sostituendo il valore dell'inizializzatore.

#### Scenario: attributo aggiunto dopo il salvataggio
- **WHEN** il file contiene un `m.point` con solo `x=1.0` e la classe ora dichiara anche `var int z := 7`
- **THEN** l'istanza riletta ha `x` uguale a `1.0` e `z` uguale a `7`

#### Scenario: Init non chiamato
- **WHEN** la classe ha un `Init` che stampa `init` e il programma rilegge una sua istanza
- **THEN** non viene stampato `init`

### Requirement: Attributi const e guardati

In lettura un attributo `const` SHALL ricevere il valore salvato come dal suo inizializzatore (e il
valore e' congelato come in ogni costante), e un attributo dentro un `with` di classe SHALL essere
assegnato senza il controllo dello stato.

#### Scenario: attributo costante
- **WHEN** la classe dichiara `const int k := 1` e il file contiene un'istanza con `k=5`
- **THEN** l'istanza riletta ha `k` uguale a `5` e `o.k := 6` fallisce con `k: a constant cannot be assigned`

### Requirement: Attributo sconosciuto

Un attributo nel file che la classe non ha SHALL essere l'errore `Retrieve: <file>:<riga>:
<modulo>.<classe> has no attribute <nome>`.

#### Scenario: attributo tolto dalla classe
- **WHEN** il file contiene un `m.point` con la riga `w=1` e la classe non ha `w`
- **THEN** `Retrieve` fallisce con `Retrieve: <file>:<riga>: m.point has no attribute w`, con il nome del file e la riga di `w=1`

### Requirement: Invarianti dopo la lettura

Gli invarianti di classe delle istanze lette SHALL essere controllati dopo che l'intero valore e'
stato letto, perche' con i cicli un attributo puo' riferirsi a un oggetto non ancora completo; un
invariante falso SHALL essere l'errore di invariante usuale, con `Retrieve` come chiamante.

#### Scenario: invariante falso nel file
- **WHEN** la classe ha `invariant x >= 0` e il file contiene un'istanza con `x=-1`
- **THEN** `Retrieve` fallisce con `Retrieve: the invariant of line <n> of m.C is false`

### Requirement: Caricamento del modulo della classe

In lettura il modulo di una classe o di un enum SHALL essere trovato per nome completo: dalla
cache, fra i moduli nativi o dal file relativo alla cartella del programma principale o, se manca, alle altre cartelle di ricerca (spec `module-search`), qualunque modulo chiami `Retrieve`,
eseguendone il codice se non era caricato, anche quando e' un programma principale. Un
modulo che non si carica o una classe che non c'e' SHALL essere un errore `Retrieve:
<file>:<riga>: ...`.

#### Scenario: modulo non importato dal programma
- **WHEN** `scrivi` salva un'istanza di `m.point` e `leggi`, che non importa `m`, la rilegge
- **THEN** `Retrieve` carica `m` e restituisce un'istanza di `m.point`

#### Scenario: classe mancante
- **WHEN** il file contiene `i m.cerchio` e il modulo `m` non dichiara `cerchio`
- **THEN** `Retrieve` fallisce con un errore che finisce con `m.cerchio not found`

#### Scenario: Retrieve durante il caricamento di un modulo
- **WHEN** il codice di modulo di `geo/avvio` chiama `Retrieve` su un file che contiene `i geo.dati.punto`
- **THEN** il modulo caricato e' `geo/dati`, cercato dalla cartella del programma

#### Scenario: classe di una libreria
- **WHEN** il file contiene `i tui.Lista`, il programma non importa `tui` e `tui.pcd` c'e' solo in `lib/`
- **THEN** `Retrieve` carica `lib/tui.pcd` e restituisce un'istanza di `tui.Lista`

### Requirement: Errori di formato

Una riga che non e' l'inizio di un valore, un `O<n>` con un numero non ancora letto, un numero fuori
da `int`, una data non valida o un contenitore non chiuso alla fine del file SHALL essere un errore
`Retrieve: <file>:<riga>: <messaggio>`, con la riga del file (contata da 1) dove sta il problema; per
un `MemFile` al posto del nome c'e' `MemFile`.

#### Scenario: riga non valida
- **WHEN** la terza riga del file `d.txt` e' `?` dentro un array aperto alla prima riga
- **THEN** `Retrieve` fallisce con un errore che comincia con `Retrieve: d.txt:3: `

### Requirement: Nome completo del modulo nel file

`Save` SHALL scrivere istanze e valori di enum con il nome completo del modulo che li dichiara, qualunque sia il modulo che
chiama `Save` e il nome con cui ha importato quello della classe.

#### Scenario: salvata da un modulo in una sottocartella
- **WHEN** `geo/salva` contiene `import dati` e salva un'istanza di `dati.punto`
- **THEN** la riga dell'istanza e' `i geo.dati.punto`, e un altro programma della stessa cartella, che non importa `geo.salva`, la rilegge

### Requirement: Nomi corti nei file gia' scritti

Quando il nome di modulo letto da `Retrieve` non si trova dalla cartella del programma, `Retrieve` SHALL usare il modulo gia' caricato
il cui nome completo finisce con un punto seguito da quel nome, se e' uno solo. Se sono piu' d'uno SHALL essere un errore che li
nomina.

#### Scenario: nome corto riconosciuto
- **WHEN** il file contiene `i dati.punto`, accanto al programma non c'e' un modulo `dati` e il programma ha importato `geo.dati`
- **THEN** `Retrieve` restituisce un'istanza di `geo.dati.punto`

#### Scenario: nome corto ambiguo
- **WHEN** il file contiene `i dati.punto` e il programma ha importato `a.dati` e `b.dati`
- **THEN** `Retrieve` fallisce con un errore che nomina `a.dati` e `b.dati`

### Requirement: Attributi default omessi
`Save` SHALL non scrivere un attributo `var default` che ha il valore vuoto del suo tipo; SHALL scriverlo quando vale `nil`, `-0.0` o qualunque altro valore.
Dopo `Retrieve` l'attributo omesso SHALL avere il valore vuoto.

#### Scenario: solo i valori cambiati
- **WHEN** la classe `m.C` dichiara `var default int i, j` e `var default str s`, e il programma salva un'istanza con `j` uguale a `5`
- **THEN** il file contiene le righe `i m.C`, `j=5`, `I`, e l'istanza riletta ha `i` uguale a `0`, `j` a `5` e `s` a `""`

#### Scenario: nil non e' il default
- **WHEN** il programma salva la stessa istanza dopo `c.i := nil`
- **THEN** il file contiene la riga `i=nil` e l'istanza riletta ha `i` uguale a `nil`

### Requirement: Contenitori vuoti omessi
Un contenitore vuoto omesso SHALL non ricevere un numero; se lo stesso contenitore e' gia' stato scritto nello stesso `Save`, l'attributo SHALL essere scritto come
riferimento `O<numero>`.

#### Scenario: stesso contenitore in due attributi default
- **WHEN** la classe dichiara `var default array[int] a, b`, il programma esegue `c.b := c.a`, salva e rilegge in `r`
- **THEN** il file non contiene `a` ne' `b`, e dopo `r.a.Append(1)` `r.b` e' `[]`

#### Scenario: contenitore gia' scritto
- **WHEN** il programma salva `[v, c]`, dove `v` e' un `array[int]` vuoto e l'attributo `a` di `c`, dichiarato `var default array[int] a`, e' lo stesso `v`
- **THEN** il file contiene la riga `a=O2`

### Requirement: Fine del valore

`Save` SHALL scrivere una riga `*--*` dopo il valore. `Retrieve` SHALL leggerla insieme al valore; se la riga dopo il valore e' un'altra o il file e' finito
SHALL essere l'errore `Retrieve: <file>:<riga>: '*--*' expected at the end of the value`.

#### Scenario: valore semplice
- **WHEN** il programma esegue `m.Save(12)` su un `MemFile` vuoto
- **THEN** `m.Text()` e' `12\n*--*\n`

#### Scenario: file troncato
- **WHEN** il file `d.txt` contiene solo la riga `12` e il programma esegue `f.Retrieve()`
- **THEN** l'esecuzione fallisce con `Retrieve: d.txt:2: '*--*' expected at the end of the value`

### Requirement: Fine di un gruppo

`f.SaveTerm()` SHALL scrivere la riga `*----*`. `f.RetrieveTerm()` SHALL leggerla; su un'altra riga SHALL essere l'errore
`RetrieveTerm: <file>:<riga>: '*----*' expected`, alla fine del file `RetrieveTerm: end of file`.

#### Scenario: due gruppi
- **WHEN** il programma salva `1`, `SaveTerm()`, `2`, `SaveTerm()`, e rilegge con `Retrieve()`, `RetrieveTerm()`, `Retrieve()`, `RetrieveTerm()`
- **THEN** le due letture danno `1` e `2`

#### Scenario: gruppo non finito
- **WHEN** il programma chiama `RetrieveTerm()` e la riga corrente e' l'inizio di un valore
- **THEN** l'esecuzione fallisce con un errore che finisce con `'*----*' expected`

### Requirement: Letture oltre la fine del gruppo

Quando la riga corrente e' `*----*`, `Retrieve(fallback)` SHALL restituire `fallback`, `nil` se non e' passato, senza avanzare nella lettura, tutte le volte che
viene chiamato prima di `RetrieveTerm`.

#### Scenario: programma cresciuto
- **WHEN** il file contiene il valore `1` e la fine del gruppo, poi il valore `9`, e il programma esegue `Retrieve()`, `Retrieve(0)`, `Retrieve()`, `RetrieveTerm()`, `Retrieve()`
- **THEN** ottiene `1`, `0`, `nil` e, dopo la fine del gruppo, `9`

#### Scenario: valore presente
- **WHEN** la riga corrente e' l'inizio del valore `1` e il programma esegue `Retrieve(0)`
- **THEN** ottiene `1`

### Requirement: Valori del vecchio cpl

Un valore preceduto dal carattere U+FFFC SHALL essere letto nel formato del vecchio cpl: `Nil`, `True`, `False`, numeri, `L<n>` come `int`, `'testo`, date e ore, `[`,
`{` con chiavi `'chiave`, `I<modulo>.<classe>`, `O<n>`, e la riga `*--*` finale. Un file SHALL poter contenere valori dei due formati. `Save` SHALL scrivere solo quello di
cpl2.

#### Scenario: istanza con un'istanza dentro
- **WHEN** il file contiene U+FFFC seguito dalle righe `Im.segmento`, `a=Im.point`, `x=3.`, `I`, `nome='uno`, `I`, `*--*`
- **THEN** `Retrieve` restituisce un'istanza di `m.segmento` con `a.x` uguale a `3.0` e `nome` uguale a `"uno"`

#### Scenario: conversione
- **WHEN** il programma rilegge un valore del vecchio cpl e lo salva
- **THEN** il testo scritto e' nel formato di cpl2, senza U+FFFC

### Requirement: Nessun segno nel nuovo formato

`Save` SHALL non scrivere mai il carattere U+FFFC davanti a un valore: serve solo a `Retrieve`, per riconoscere un valore scritto dal vecchio cpl.

#### Scenario: primo byte
- **WHEN** il programma esegue `m.Save([1])` su un `MemFile` vuoto
- **THEN** `m.Text()` comincia con `[`

### Requirement: Stringhe e date del vecchio cpl

In un valore del vecchio cpl una `\` in una stringa SHALL essere un carattere normale e U+FDEF SHALL essere un a capo; una data o un'ora non valida (`#--`, `#::`,
`#-:`) SHALL essere letta come `nil`.

#### Scenario: testo con a capo e barra
- **WHEN** un valore del vecchio cpl e' la riga `'c:\nuovo`, U+FDEF, `fine`
- **THEN** `Retrieve` restituisce `"c:\nuovo" + Chr(10) + "fine"`, con la barra e la `n` come nel file

### Requirement: Classi e tipi salvati dal vecchio cpl

Una classe o un tipo salvati come valore dal vecchio cpl (`Cm.C`, `Bint`) SHALL essere l'errore `Retrieve: <file>:<riga>: cannot read a class or a type: <riga>`.

#### Scenario: un tipo
- **WHEN** un valore del vecchio cpl e' la riga `Bint`
- **THEN** `Retrieve` fallisce con un errore che finisce con `cannot read a class or a type: Bint`

### Requirement: Attributi senza valore dopo Retrieve

Con `--typecheck`/`-c`, un'istanza letta da `Retrieve` con un attributo che esclude `nil` e non ha un valore, ne' nel file ne' dall'inizializzatore, SHALL dare un errore che nomina la classe e l'attributo.

#### Scenario: attributo aggiunto dopo il salvataggio
- **WHEN** il file e' stato scritto prima che la classe avesse `var int! b`, senza valore iniziale
- **THEN** `Retrieve` si ferma con un messaggio che contiene `attribute b has no value`
