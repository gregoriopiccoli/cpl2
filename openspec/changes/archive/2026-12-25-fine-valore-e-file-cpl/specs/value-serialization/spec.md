## MODIFIED Requirements

### Requirement: Formato a righe senza rientri

Ogni valore semplice SHALL occupare una riga intera; un contenitore o un'istanza SHALL occupare piu'
righe. Nessuna riga SHALL avere spazi iniziali aggiunti dal salvataggio e il file SHALL non avere
righe di intestazione.

#### Scenario: nessun rientro
- **WHEN** il programma salva `[[1]]` e legge il file con `ReadAll()`
- **THEN** il testo e' `[\n[\n1\n]\n]\n*--*\n`

## ADDED Requirements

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
