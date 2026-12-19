# variadic-parameters Specification

## Purpose
Parametri variadici di proc, func e metodi: `T nome ...` raccoglie i valori posizionali in più in un
array, `T nome*` raccoglie i parametri per nome non dichiarati in un dict.

## Requirements

### Requirement: Il variadico posizionale raccoglie i valori in più
Una proc, func o metodo con un parametro `T nome ...` SHALL assegnare i valori posizionali ai
parametri regolari a partire dal primo e SHALL raccogliere quelli che avanzano, nell'ordine della
chiamata, in un array marcato `array[T]` legato a `nome`. Senza valori in più `nome` SHALL essere
un array vuoto marcato `array[T]`, mai `nil`. I parametri regolari non passati prendono il default
o `nil` come prima.

#### Scenario: valori in più
- **WHEN** il programma dichiara `proc pa(int a ...)` che stampa `a` e chiama `pa(1,2,3)`
- **THEN** stampa `[1,2,3]`

#### Scenario: nessun valore in più
- **WHEN** il programma dichiara `proc pb(int x, int a ...)` che stampa `x`, `a.Len` e `is(a, array[int])`, e chiama `pb(5)`
- **THEN** stampa `5`, `0` e `true`

#### Scenario: regolari con default
- **WHEN** il programma dichiara `proc pc(int x, int y:=7, int a ...)` che stampa `x`, `y`, `a.Len`, e chiama `pc(1)` e poi `pc(1,2,3,4)`
- **THEN** la prima chiamata stampa `1`, `7`, `0` e la seconda `1`, `2`, `2`

### Requirement: Il variadico nominato raccoglie i nomi non dichiarati
Una proc, func o metodo con un parametro `T nome*` SHALL assegnare ogni parametro per nome che
corrisponde a un parametro regolare a quel parametro, e SHALL raccogliere ogni altro parametro per
nome in un dict marcato `dict[T]` legato a `nome`, con il nome come chiave (`str`) e il valore
passato come valore. Senza nomi non dichiarati `nome` SHALL essere un dict vuoto marcato
`dict[T]`, mai `nil`.

#### Scenario: nomi raccolti
- **WHEN** il programma dichiara `proc pd(int d*)` che stampa `d.Keys()` e `d["b"]`, e chiama `pd(a:=1, b:=2, c:=3)`
- **THEN** stampa `[a,b,c]` e `2`

#### Scenario: nomi regolari e nomi raccolti
- **WHEN** il programma dichiara `proc pe(int x, any d*)` che stampa `x` e `d.Keys()`, e chiama `pe(1, k:="v")` e poi `pe(k:="v", x:=2)`
- **THEN** la prima chiamata stampa `1` e `[k]`, la seconda `2` e `[k]`

#### Scenario: chiamata senza nomi
- **WHEN** il programma chiama `pe(3)`
- **THEN** stampa `3` e `[]`

#### Scenario: tutti i tipi di parametro insieme
- **WHEN** il programma dichiara `proc pf(int i, str s, any a ..., any d*)` che stampa `i`, `s`, `a.Len` e `d.Keys()`, e chiama `pf(1, "x", 2, 3, z:=4)`
- **THEN** stampa `1`, `x`, `2` e `[z]`

### Requirement: Gli elementi seguono le regole dei contenitori tipizzati
Ogni valore raccolto da un variadico SHALL essere adattato al tipo `T` come un elemento scritto in
un contenitore marcato (promozione int -> float, marcatura dei contenitori aperti) con e senza
`--typecheck`, e sotto `--typecheck` SHALL essere controllato con il messaggio dei contenitori
tipizzati. Il parametro dentro il corpo SHALL avere tipo dichiarato `array[T]` (o `dict[T]`).

#### Scenario: promozione
- **WHEN** il programma dichiara `proc pg(float a ...)` che stampa `a` e chiama `pg(1, 2.5)`
- **THEN** stampa `[1.0,2.5]`

#### Scenario: valore incompatibile sotto check
- **WHEN** il programma, eseguito con `--typecheck`, chiama `pa(1, "x")` con `proc pa(int a ...)`
- **THEN** l'esecuzione fallisce con `array[int]: value x is not compatible with type int`, senza eseguire il corpo

#### Scenario: valore incompatibile nel dict sotto check
- **WHEN** il programma, eseguito con `--typecheck`, chiama `pd(a:="x")` con `proc pd(int d*)`
- **THEN** l'esecuzione fallisce con `dict[int]: value x is not compatible with type int`

### Requirement: Il nome di un variadico non si passa per nome
Una chiamata che passa per nome un parametro variadico (`...` o `*`) SHALL fallire con un errore a
runtime, senza eseguire il corpo: `parameter '<nome>' is variadic calling <proc>`.

#### Scenario: variadico posizionale nominato
- **WHEN** il programma chiama `pa(a:=[1,2])` con `proc pa(int a ...)`
- **THEN** l'esecuzione fallisce con `parameter 'a' is variadic calling pa`

#### Scenario: variadico nominato nominato
- **WHEN** il programma chiama `pd(d:=1)` con `proc pd(int d*)`
- **THEN** l'esecuzione fallisce con `parameter 'd' is variadic calling pd`

### Requirement: Ordine dei parametri variadici
Il compilatore SHALL rifiutare, con un errore posizionato sul nome del parametro e contato nel
codice di uscita, una lista di parametri con più di un `...`, con più di un `*`, con un parametro
regolare dopo un `...` o con un parametro qualsiasi dopo un `*`. Un variadico con default resta un
errore di sintassi.

#### Scenario: regolare dopo il variadico
- **WHEN** si compila `proc p(int a ..., int b)`
- **THEN** il compilatore segnala `parameter 'b' follows the variadic parameter 'a'` alla riga e colonna di `b` ed esce con codice diverso da 0

#### Scenario: qualcosa dopo il variadico nominato
- **WHEN** si compila `proc p(int d*, int a ...)`
- **THEN** il compilatore segnala `parameter 'a' follows the named variadic parameter 'd'`

#### Scenario: due variadici dello stesso tipo
- **WHEN** si compila `proc p(int a ..., int b ...)`
- **THEN** il compilatore segnala `only one '...' parameter is allowed`

#### Scenario: due variadici nominati
- **WHEN** si compila `proc p(int c*, int d*)`
- **THEN** il compilatore segnala `only one '*' parameter is allowed`

#### Scenario: ordine ammesso
- **WHEN** si compila `proc p(int i, str s:="x", any a ..., any d*)`
- **THEN** la compilazione riesce con codice di uscita 0

### Requirement: Stampa dei variadici nella firma
La stampa di una proc, func o metodo SHALL mostrare un variadico posizionale come `T nome ...` e
un variadico nominato come `T nome*`, dove `T` è il tipo degli elementi; la firma come tipo di un
valore (senza nomi) SHALL mostrarli come `T ...` e `T*`.

#### Scenario: stampa della proc
- **WHEN** il programma dichiara `proc pc(int i, str s, any a ..., any d*)` nel modulo `m` ed esegue `? pc`
- **THEN** stampa `<proc m.pc(int i, str s, any a ..., any d*) -- pcode>`

### Requirement: Il sottotipo tra firme ignora i variadici
Il controllo di sottotipo tra firme (assegnazione sotto `--typecheck`, `is`) SHALL considerare solo
i parametri regolari di una proc/func variadica, con le regole esistenti; i variadici non rendono
la firma né più né meno compatibile.

#### Scenario: firma con variadico
- **WHEN** il programma dichiara `proc pv(int x, int a ...)` ed esegue `? is(pv, (int))` e `? is(pv, (int, int))`
- **THEN** stampa `true` e `false`

### Requirement: Le chiamate posizionali senza variadici non cambiano costo
L'introduzione dei variadici SHALL NOT aggiungere istruzioni eseguite alle chiamate posizionali di
proc, func e metodi che non hanno parametri variadici.

#### Scenario: nessuna istruzione in più
- **WHEN** si misura con callgrind il numero di istruzioni eseguite dall'interprete su `fib(22)` e su un programma di sole chiamate di metodi con parametri posizionali, prima e dopo la modifica, con lo stesso p-code
- **THEN** il conteggio dopo la modifica non supera quello di prima

### Requirement: PARM_VA e PARM_VD non sono più p-code non implementati
L'interprete SHALL riconoscere `PARM_VA` e `PARM_VD`: un `.pcd` che li contiene non SHALL
terminare con `pcode not implemented`.

#### Scenario: fixture dei variadici
- **WHEN** si compila ed esegue con `--typecheck` `test/variadici.cpl`, che contiene `PARM_VA` e `PARM_VD`
- **THEN** l'esecuzione termina con exit 0 e stampa esattamente `test/variadici.out`
