# argument-spread Specification

## Purpose
Definisce il ribaltamento `x!` negli argomenti di una chiamata: un array o una tupla passati come
argomenti posizionali, un dict come argomenti per nome, per chiamare proc, func, metodi e
built-in con argomenti raccolti in un contenitore.

## Requirements

### Requirement: Un array o una tupla ribaltati diventano argomenti posizionali

Un argomento `x!` il cui valore e' un array o una tupla SHALL essere sostituito dai suoi elementi,
nell'ordine, come argomenti posizionali nella posizione in cui e' scritto. `x` SHALL poter essere
qualsiasi espressione.

#### Scenario: array
- **WHEN** `proc p(any a, any b, any c)` stampa i tre parametri e il programma esegue `var any a := [1,2,3]` e `p(a!)`
- **THEN** stampa come `p(1,2,3)`

#### Scenario: con altri argomenti
- **WHEN** il programma esegue `var any a := [2,3]` e `p(1, a!)`
- **THEN** stampa come `p(1,2,3)`

#### Scenario: espressione e tupla
- **WHEN** `func any f()` restituisce `[1,2]` e il programma esegue `p(f()!, 3)` e poi `p(|1,2,3|!)`
- **THEN** entrambe stampano come `p(1,2,3)`

#### Scenario: contenitore vuoto
- **WHEN** `proc q()` non ha parametri e il programma esegue `q([]!)`
- **THEN** la chiamata riesce come `q()`

### Requirement: Un dict ribaltato diventa argomenti per nome

Un argomento `x!` il cui valore e' un dict SHALL essere sostituito da un argomento per nome
`chiave := valore` per ogni voce. L'ordine delle voci non conta.

#### Scenario: dict
- **WHEN** `proc p(int a := 0, int b := 0)` stampa `a` e `b` e il programma esegue `var any d := {"a":10,"b":200}` e `p(d!)`
- **THEN** stampa come `p(a:=10, b:=200)`

#### Scenario: array e dict insieme
- **WHEN** `proc r(any x, int a := 0, int b := 0)` e il programma esegue `r([1]!, {"b":2}!)`
- **THEN** stampa come `r(1, b:=2)`

#### Scenario: chiave non dichiarata raccolta dal variadico
- **WHEN** `proc v(int a, any d*)` e il programma esegue `v({"a":1,"z":2}!)`
- **THEN** `a` vale `1` e `d` vale `{"z":2}`

### Requirement: Il ribaltamento segue le regole dei parametri per nome

Dopo l'espansione, nell'ordine in cui gli argomenti sono scritti, la chiamata SHALL comportarsi
come la chiamata scritta con gli argomenti espansi: stessi abbinamenti, default, variadici, check
di tipo ed errori dei parametri per nome. Una chiamata SHALL poter contenere piu' ribaltamenti,
anche dello stesso tipo, insieme ad argomenti normali, per nome e per referenza.

#### Scenario: due array
- **WHEN** il programma esegue `p([1]!, [2,3]!)`
- **THEN** stampa come `p(1,2,3)`

#### Scenario: nome passato due volte
- **WHEN** `proc p(int a := 0, int b := 0)` e il programma esegue `p(a:=1, {"a":2}!)`
- **THEN** l'esecuzione fallisce con `parameter 'a' passed twice calling p`

#### Scenario: troppi argomenti
- **WHEN** `proc p(any a)` e il programma esegue `p([1,2]!)`
- **THEN** l'esecuzione fallisce con `too many parameters calling ... `, lo stesso messaggio di `p(1,2)` scritto a mano

#### Scenario: chiave sconosciuta
- **WHEN** `proc p(int a := 0)` e il programma esegue `p({"z":1}!)`
- **THEN** l'esecuzione fallisce con `parameter 'z' not found calling p`

### Requirement: Il ribaltamento vale per ogni chiamabile

Il ribaltamento SHALL funzionare nelle chiamate di proc, func, metodi di classe, metodi built-in,
built-in e nella costruzione di un'istanza `C(...)`. Una chiamata il cui ribaltamento non produce
argomenti per nome SHALL comportarsi come la chiamata posizionale equivalente, anche per un
chiamabile che non accetta argomenti per nome.

#### Scenario: metodo built-in
- **WHEN** il programma esegue `? "pippo".Left([2]!)`
- **THEN** stampa `pi`

#### Scenario: built-in per nome
- **WHEN** il programma esegue `? At({"find":"p","source":"pippo","occurrence":2}!)`
- **THEN** stampa `2`

#### Scenario: costruzione con Init
- **WHEN** `class C` ha `proc Init(int x)` che assegna il campo `n` e il programma esegue `? C([5]!).n`
- **THEN** stampa `5`

#### Scenario: classe senza Init e contenitore vuoto
- **WHEN** `class V` non ha `Init` e il programma esegue `V([]!)`
- **THEN** crea l'istanza come `V()`

### Requirement: Ribaltare altro e' un errore

`x!` su un valore che non e' un array, una tupla o un dict, `nil` compreso, SHALL fallire a
runtime sulla riga della chiamata con `ribaltamento: <valore> non e' un array, una tupla o un
dict`, senza chiamare.

#### Scenario: intero
- **WHEN** il programma esegue `p(3!)`
- **THEN** l'esecuzione fallisce con `ribaltamento: 3 non e' un array, una tupla o un dict`

#### Scenario: nil
- **WHEN** il programma esegue `var any n` e `p(n!)`
- **THEN** l'esecuzione fallisce con `ribaltamento: nil non e' un array, una tupla o un dict`

### Requirement: Le chiamate senza ribaltamento non cambiano

Una chiamata senza `!` SHALL produrre lo stesso p-code di prima e SHALL NOT eseguire istruzioni in
piu', sia posizionale sia per nome.

#### Scenario: p-code invariato
- **WHEN** si compila un sorgente senza `!` negli argomenti prima e dopo la modifica
- **THEN** il `.pcd` e' identico

#### Scenario: costo invariato
- **WHEN** si misura con callgrind `fib(22)` e un ciclo di chiamate per nome, con lo stesso p-code, prima e dopo
- **THEN** il conteggio delle istruzioni non aumenta
