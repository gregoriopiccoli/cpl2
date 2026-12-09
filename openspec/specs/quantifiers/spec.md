# quantifiers Specification

## Purpose
Definisce i quantificatori `all` ed `exists`: espressioni booleane che valutano un predicato su ogni
elemento di una collezione o su ogni intero di un intervallo, con la variabile dichiarata nella testa.

## Requirements

### Requirement: all ed exists su una collezione
`all T v in x : p` SHALL valere `true` se `p` è vero per ogni elemento di `x`, `exists T v in x : p`
se `p` è vero per almeno un elemento. `x` SHALL essere un array, un dict, una tupla o un'enum, con le
regole di visita del `for each`. Con due variabili (`all T v, U k in x : p`) la seconda SHALL ricevere la
chiave, come in `for each v, k`.

#### Scenario: all vero e falso
- **WHEN** vengono eseguiti `? all int v in [3, 5, 8] : v > 0` e `? all int v in [3, -5, 8] : v > 0`
- **THEN** vengono stampati `true` e `false`

#### Scenario: exists
- **WHEN** vengono eseguiti `? exists int v in [3, 5, 8] : v = 5` e `? exists int v in [3, 5, 8] : v = 7`
- **THEN** vengono stampati `true` e `false`

#### Scenario: valore e chiave
- **WHEN** viene eseguito `? all int v, int i in [0, 1, 2] : v = i`
- **THEN** viene stampato `true`

#### Scenario: dict
- **WHEN** viene eseguito `? exists int v, str k in {"a": 1, "b": 2} : k = "b" and v = 2`
- **THEN** viene stampato `true`

### Requirement: all ed exists su un intervallo di interi
`all T i := a to b [step s] : p` e la forma con `downto` SHALL valutare `p` per ogni intero
dell'intervallo, con le regole del `for`: estremi e passo valutati una volta, interi, passo diverso da 0
e con il segno della direzione (passo assente: 1 per `to`, -1 per `downto`).

#### Scenario: array ordinato
- **WHEN** con `var array[int] a := [1, 2, 2, 7]` viene eseguito `? all int i := 0 to a.Len - 2 : a[i] <= a[i + 1]`
- **THEN** viene stampato `true`

#### Scenario: downto con step
- **WHEN** viene eseguito `? exists int i := 10 downto 0 step -3 : i = 4`
- **THEN** viene stampato `true`

### Requirement: Cortocircuito e dominio vuoto
`all` SHALL fermarsi al primo elemento per cui il predicato è falso e `exists` al primo per cui è vero,
senza valutare il predicato sugli elementi successivi. Su una collezione o un intervallo vuoti `all`
SHALL valere `true` ed `exists` `false`, senza valutare il predicato.

#### Scenario: cortocircuito
- **WHEN** con una func `bool vede(int x)` che stampa `x` e ritorna `x < 2` viene eseguito `? all int v in [1, 2, 3] : vede(v)`
- **THEN** vengono stampati `1`, `2` e poi `false`, e `3` non viene stampato

#### Scenario: protezione con implies
- **WHEN** con `var array[int] a := [5]` viene eseguito `? all int i := 0 to 3 : i < a.Len implies a[i] > 0`
- **THEN** viene stampato `true` senza errori di indice

#### Scenario: vuoto
- **WHEN** vengono eseguiti `? all int v in [] : false`, `? exists int v in [] : true` e `? all int i := 1 to 0 : false`
- **THEN** vengono stampati `true`, `false` e `true`

### Requirement: La variabile è dichiarata dal quantificatore
La testa SHALL dichiarare la variabile con il tipo, obbligatorio: senza tipo SHALL essere un errore di
sintassi. Con due variabili SHALL avere entrambe il tipo; una sola è l'errore di compilazione `declare
both 'v' and 'k' in the loop head, or neither`. A ogni giro il valore SHALL seguire le regole di `:=` con
il tipo della testa.

#### Scenario: senza tipo
- **WHEN** si compila `? all v in [1] : v > 0`
- **THEN** il compilatore segnala un errore di sintassi ed esce con codice diverso da 0

#### Scenario: due variabili, una sola con il tipo
- **WHEN** si compila `var int k` seguito da `? all int v, k in [1] : true`
- **THEN** il compilatore stampa `declare both 'v' and 'k' in the loop head, or neither` ed esce con codice almeno 1

#### Scenario: tipo incompatibile con --typecheck
- **WHEN** con `--typecheck` viene eseguito `? all int v in [1, "a"] : true`
- **THEN** l'esecuzione fallisce con un errore di tipo che nomina `v` e non il nome nascosto

### Requirement: Visibilità della variabile
La variabile SHALL essere visibile solo nel predicato, non nella collezione né negli estremi, e SHALL NOT
esistere dopo il quantificatore. Un nome già dichiarato nello stesso corpo (blocchi aperti, parametri,
modulo fino a quel punto) SHALL essere l'errore `name 'v' is already declared outside this block`; in una
func un nome del modulo non conta.

#### Scenario: dopo il quantificatore
- **WHEN** viene eseguito `? all int v in [1] : v > 0` e poi `? v`
- **THEN** viene stampato `true` e poi l'esecuzione fallisce con `v name not found`

#### Scenario: la collezione vede il nome esterno
- **WHEN** il modulo dichiara `var array[int] v := [3, 4]` e una func, che non dichiara `v`, ritorna `all int v in v : v > 2`
- **THEN** la func ritorna `true`

#### Scenario: annidati
- **WHEN** viene eseguito `? all int i := 0 to 2 : exists int j := 0 to 2 : i + j = 2`
- **THEN** viene stampato `true`

#### Scenario: nome già dichiarato
- **WHEN** si compila `var int v := 1` seguito da `? all int v in [1] : v > 0`
- **THEN** il compilatore stampa `name 'v' is already declared outside this block` ed esce con codice almeno 1

### Requirement: Il predicato è un bool
Un predicato che non vale `true` o `false` SHALL essere l'errore a runtime `the condition is not a bool:
<valore>`, sulla riga del predicato.

#### Scenario: predicato intero
- **WHEN** viene eseguito `? all int v in [1] : v`
- **THEN** l'esecuzione fallisce con `the condition is not a bool: 1`

### Requirement: Precedenza e uso nelle espressioni
Il predicato SHALL estendersi il più possibile a destra; il quantificatore SHALL essere ammesso dove è
ammessa un'espressione logica (anche come secondo operando di `implies`), e come operando di `and`, `or`,
`not` o di un confronto solo fra parentesi. Il quantificatore SHALL poter comparire in `pre`, `post`
(anche con `old`), `assert`, `assume`, `if` e nelle assegnazioni.

#### Scenario: il predicato prende tutto a destra
- **WHEN** viene eseguito `? all int v in [1, 2] : v > 0 and v < 2`
- **THEN** viene stampato `false`

#### Scenario: fra parentesi come operando
- **WHEN** viene eseguito `? (all int v in [1, 2] : v > 0) and true`
- **THEN** viene stampato `true`

#### Scenario: in un post
- **WHEN** `func array[int] doppi(array[int] a)` ha `post all int i := 0 to a.Len - 1 : result[i] = a[i] * 2` e viene chiamata con `[1, 2]`
- **THEN** ritorna `[2,4]` senza errori

### Requirement: Nessun pcode nuovo
Il quantificatore SHALL compilarsi con i pcode esistenti del `for each`, del `for` e dei salti, e il p-code
dei programmi senza quantificatori SHALL restare identico byte per byte.

#### Scenario: programmi esistenti
- **WHEN** si compilano i fixture esistenti
- **THEN** il p-code è identico a quello prodotto prima della modifica
