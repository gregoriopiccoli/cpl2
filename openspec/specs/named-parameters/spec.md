# named-parameters Specification

## Purpose

Definisce il passaggio di parametri per nome (`f(a, nome:=valore)`) nelle chiamate di proc,
func e metodi: come i valori si abbinano ai parametri e quali chiamate sono errori.

## Requirements

### Requirement: Un valore passato per nome va al parametro con quel nome
In una chiamata di proc, func o metodo, un argomento scritto `nome:=espressione` SHALL essere
assegnato al parametro dichiarato con quel nome, qualunque sia la sua posizione nella firma e
nell'elenco degli argomenti.

#### Scenario: tutti i parametri per nome
- **WHEN** `proc p(int a, int b)` stampa `a` e `b` e il programma chiama `p(a:=1, b:=2)`
- **THEN** stampa `a=1 b=2`

#### Scenario: solo il secondo parametro per nome
- **WHEN** il programma chiama `p(b:=2)`
- **THEN** stampa `a=nil b=2`

#### Scenario: ordine diverso dalla firma
- **WHEN** il programma chiama `p(b:=2, a:=1)`
- **THEN** stampa `a=1 b=2`

### Requirement: I valori senza nome vanno ai parametri per posizione
Gli argomenti senza nome SHALL essere assegnati, nell'ordine in cui compaiono, ai parametri
nell'ordine della firma, a partire dal primo, anche quando compaiono dopo un argomento per nome.

#### Scenario: posizionale seguito da un nome
- **WHEN** il programma chiama `p(1, b:=2)`
- **THEN** stampa `a=1 b=2`

#### Scenario: nome seguito da un posizionale
- **WHEN** il programma chiama `p(b:=2, 1)`
- **THEN** stampa `a=1 b=2`

### Requirement: I parametri non passati prendono il default o nil
Un parametro che non riceve un valore né per posizione né per nome SHALL ricevere il valore
della sua espressione di default, se c'è, altrimenti `nil`, come nelle chiamate senza nomi.

#### Scenario: default di un parametro saltato
- **WHEN** `func int f(int a:=10, int b:=20)` restituisce `a*100+b` e il programma esegue `? f(b:=5)`
- **THEN** stampa `1005`

#### Scenario: nessun default
- **WHEN** il programma chiama `p(a:=1)`
- **THEN** stampa `a=1 b=nil`

### Requirement: Un parametro per nome segue le regole di tipo del parametro
Il valore passato per nome SHALL essere adattato e controllato come un valore posizionale:
promozione int -> float secondo il tipo dichiarato, rifiuto con `--typecheck` di un valore
incompatibile.

#### Scenario: promozione su un parametro per nome
- **WHEN** `proc q(float x)` stampa `x` e il programma chiama `q(x:=2)`
- **THEN** stampa `2.0`

### Requirement: I parametri per nome valgono per func e metodi
I parametri per nome SHALL funzionare allo stesso modo nelle chiamate di func (il risultato è
quello della func) e di metodi chiamati su un'istanza.

#### Scenario: metodo con parametri per nome
- **WHEN** `class C` ha `func int diff(int a, int b)` che restituisce `a-b` e il programma esegue `? C().diff(b:=1, a:=10)`
- **THEN** stampa `9`

### Requirement: Le chiamate con nomi sbagliati sono errori
La chiamata SHALL fallire con un errore a runtime, senza eseguire il corpo, quando: un nome non è
un parametro della proc/func/metodo o del built-in, salvo che la proc/func/metodo abbia un
variadico nominato (`T nome*`), che lo raccoglie; il nome è quello di un parametro variadico; la
chiamata con parametri per nome è diretta a un oggetto che non accetta parametri per nome.

#### Scenario: nome sconosciuto
- **WHEN** il programma chiama `p(c:=1)`
- **THEN** l'esecuzione fallisce con `parameter 'c' not found calling p`

#### Scenario: nome sconosciuto raccolto dal variadico nominato
- **WHEN** il programma dichiara `proc q(int a, any d*)` e chiama `q(1, c:=1)`
- **THEN** la chiamata riesce e `d` contiene la chiave `c`

#### Scenario: variadico passato per nome
- **WHEN** il programma dichiara `proc r(int a, int x ...)` e chiama `r(1, x:=2)`
- **THEN** l'esecuzione fallisce con `parameter 'x' is variadic calling r`

#### Scenario: builtin
- **WHEN** il programma chiama `typecheck(x:=true)`
- **THEN** l'esecuzione fallisce con `parameter 'x' not found calling typecheck`

#### Scenario: oggetto che non accetta nomi
- **WHEN** il programma dichiara `var int x := 1` e chiama `x(y:=1)`
- **THEN** l'esecuzione fallisce con `named parameters are allowed only calling proc, func or methods`

### Requirement: Le chiamate con troppi valori sono errori
La chiamata SHALL fallire con un errore a runtime, senza eseguire il corpo, quando un parametro
riceve due valori (per posizione e per nome, o due volte per nome) o quando i valori posizionali
sono più dei parametri, salvo che la proc/func/metodo abbia un variadico posizionale
(`T nome ...`), che li raccoglie.

#### Scenario: parametro passato due volte
- **WHEN** il programma chiama `p(1, a:=2)`
- **THEN** l'esecuzione fallisce con `parameter 'a' passed twice calling p`

#### Scenario: troppi valori posizionali
- **WHEN** il programma chiama `p(1, 2, 3, b:=4)`
- **THEN** l'esecuzione fallisce con `too many parameters calling p`, lo stesso errore della chiamata senza nomi `p(1, 2, 3)`

#### Scenario: valori posizionali raccolti dal variadico posizionale
- **WHEN** il programma dichiara `proc r(int a, int x ...)` e chiama `r(1, 2, 3, k:=4)`
- **THEN** l'esecuzione fallisce con `parameter 'k' not found calling r`, perché `r` non ha un variadico nominato; con `r(1, 2, 3)` la chiamata riesce e `x` vale `[2,3]`

### Requirement: Le chiamate senza nomi non cambiano
Una chiamata senza parametri per nome SHALL produrre lo stesso p-code e lo stesso comportamento
di prima, e SHALL NOT eseguire nell'interprete istruzioni in più rispetto a prima: il supporto
dei parametri per nome non aggiunge controlli sul percorso delle chiamate posizionali.

#### Scenario: chiamate posizionali
- **WHEN** il programma chiama `p()`, `p(1)` e `p(1,2)`
- **THEN** stampa `a=nil b=nil`, `a=1 b=nil` e `a=1 b=2` come prima

#### Scenario: nessuna istruzione in più
- **WHEN** si misura con callgrind il numero di istruzioni eseguite dall'interprete su `fib(22)` e su un programma di sole chiamate di metodi con parametri posizionali, prima e dopo la modifica, con lo stesso p-code
- **THEN** il conteggio dopo la modifica non supera quello di prima
