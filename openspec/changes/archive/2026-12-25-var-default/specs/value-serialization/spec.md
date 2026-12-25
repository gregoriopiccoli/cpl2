## MODIFIED Requirements

### Requirement: Istanze

Un'istanza SHALL essere scritta come una riga `i <modulo>.<classe>`, poi una riga per attributo in
ordine alfabetico, `<nome>=` seguito dalla prima riga del valore (le altre righe del valore seguono),
e una riga `I`. Gli attributi SHALL essere i `var` e i `const` della classe e delle basi, anche
`local` e anche quelli `nil` (`x=nil`), tranne i `var default` col valore vuoto; non i metodi, gli enum, gli stati, i parametri di tipo.

#### Scenario: istanza con un attributo istanza
- **WHEN** il modulo `m` dichiara `point` con `var float x, y` e `segmento` con `var point a`, e il programma salva un segmento con `a` = il punto (3, 4)
- **THEN** il file contiene le righe `i m.segmento`, `a=i m.point`, `x=3.0`, `y=4.0`, `I`, `I`

## ADDED Requirements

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
