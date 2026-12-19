# dict-methods Specification

## Purpose

Definisce i metodi del tipo `dict` (`Has`, `Get`, `Remove`, `Keys`, `Values`, `Clear`), chiamati
con la notazione dei metodi built-in, l'accessore `Len` (`d.Len`, metodo `get_Len`), e il letterale dict come ricevente.

## Requirements

### Requirement: Len, Has e Clear

`d.Len` SHALL valere il numero di voci (accessore di `get_Len()`). `d.Has(any! key)` SHALL restituire `true` se
il dict ha una voce con la chiave `key`, confrontata come in `d[key]` (cioè sulla sua forma
stampata), `false` altrimenti. `d.Clear()` SHALL togliere tutte le voci e restituire `nil`.

#### Scenario: Len
- **WHEN** il programma esegue `var dict[int] d := {"a":1,"b":2}` e `? d.Len`
- **THEN** stampa `2`

#### Scenario: Has
- **WHEN** il programma esegue `var dict[int] d := {"a":1}`, `? d.Has("a")` e `? d.Has("z")`
- **THEN** stampa `true` e poi `false`

#### Scenario: chiave non stringa
- **WHEN** il programma esegue `var dict[int] d := {}`, `d[1] := 5` e `? d.Has("1")`
- **THEN** stampa `true`

#### Scenario: Clear
- **WHEN** il programma esegue `var dict[int] d := {"a":1}`, `d.Clear()` e `? d.Len`
- **THEN** stampa `0`

### Requirement: Get legge senza errore

`d.Get(any! key, any fallback)` SHALL restituire il valore della chiave `key` se presente,
altrimenti `fallback` (`nil` se non passato), senza modificare il dict.

#### Scenario: chiave presente
- **WHEN** il programma esegue `var dict[int] d := {"a":1}` e `? d.Get("a", 0)`
- **THEN** stampa `1`

#### Scenario: chiave assente con fallback
- **WHEN** il programma esegue `var dict[int] d := {"a":1}` e `? d.Get("z", 0)`
- **THEN** stampa `0`

#### Scenario: chiave assente senza fallback
- **WHEN** il programma esegue `var dict[int] d := {"a":1}`, `? d.Get("z")` e `? d.Len`
- **THEN** stampa `nil` e poi `1`

### Requirement: Remove toglie una voce e restituisce il valore

`d.Remove(any! key)` SHALL togliere la voce con la chiave `key` e restituirne il valore. Una
chiave assente SHALL far fallire l'esecuzione con `Remove: <chiave>: key not found in dict`.

#### Scenario: rimozione
- **WHEN** il programma esegue `var dict[int] d := {"a":1,"b":2}`, `? d.Remove("a")` e `? d.Keys()`
- **THEN** stampa `1` e poi `[b]`

#### Scenario: chiave assente
- **WHEN** il programma esegue `var dict[int] d := {"a":1}` e `? d.Remove("z")`
- **THEN** l'esecuzione fallisce con `Remove: z: key not found in dict`

### Requirement: Keys e Values in ordine di chiave

`d.Keys()` SHALL restituire un array nuovo con le chiavi (stringhe) ordinate in ordine
crescente, confrontando le stringhe byte per byte (non in ordine numerico né secondo la lingua).
`d.Values()` SHALL restituire un array nuovo con i valori nell'ordine delle chiavi di `Keys()`.
Modificare gli array restituiti SHALL NOT modificare il dict. L'array di `Keys()` SHALL essere
marcato `array[str]` e quello di `Values()` `array[any]` (vedi `typed-containers`).

#### Scenario: chiavi ordinate
- **WHEN** il programma esegue `var dict[int] d := {"b":2,"c":3,"a":1}` e `? d.Keys()`
- **THEN** stampa `[a,b,c]`

#### Scenario: valori nell'ordine delle chiavi
- **WHEN** il programma esegue `var dict[int] d := {"b":2,"c":3,"a":1}` e `? d.Values()`
- **THEN** stampa `[1,2,3]`

#### Scenario: ordine byte per byte
- **WHEN** il programma esegue `var dict[int] d := {}`, `d[9] := 1`, `d[10] := 2` e `? d.Keys()`
- **THEN** stampa `[10,9]`

#### Scenario: copia indipendente
- **WHEN** il programma esegue `var dict[int] d := {"a":1}`, `var array[str] k := d.Keys()`, `k.Append("z")` e `? d.Len`
- **THEN** stampa `1`

#### Scenario: Keys e' marcato array di str
- **WHEN** il programma, eseguito con `--typecheck`, esegue `var dict[int] d := {"a":1}`, `var any k := d.Keys()` e `k.Append(1)`
- **THEN** l'esecuzione si ferma con un errore di tipo

### Requirement: Firme ed errori dei metodi di dict

I metodi di `dict` SHALL seguire il protocollo dei metodi built-in e stamparsi con la loro firma
(per esempio `<func any dict.Get(any! key, any fallback) -- built-in>`). Una chiave `nil` SHALL
essere rifiutata come ogni argomento di tipo `T!`. Un nome che non è un metodo SHALL fallire con
`dict: method '<nome>' not found`. I valori aggiunti o restituiti non si controllano rispetto al
tipo dichiarato dei valori del dict.

#### Scenario: stampa
- **WHEN** il programma esegue `var dict[int] d := {}` e `? d.Get`
- **THEN** stampa `<func any dict.Get(any! key, any fallback) -- built-in>`

#### Scenario: chiave nil
- **WHEN** il programma esegue `var dict[int] d := {}` e `? d.Has(nil)`
- **THEN** l'esecuzione fallisce con `Has: key: value nil is not compatible with type any!`

#### Scenario: metodo inesistente
- **WHEN** il programma esegue `var dict[int] d := {}` e `? d.Pippo()`
- **THEN** l'esecuzione fallisce con `dict: method 'Pippo' not found`

### Requirement: Un letterale dict come ricevente

Il compilatore SHALL accettare un letterale dict come ricevente di `.Nome`.

#### Scenario: Len di un letterale
- **WHEN** il programma esegue `? {"a":1,"b":2}.Len`
- **THEN** il sorgente compila senza errori e stampa `2`

### Requirement: Clone copia un dict in profondita'
`d.Clone()` SHALL restituire un nuovo dict con le stesse chiavi, lo stesso marchio di `d` e i valori
copiati in profondita', con le regole e la conservazione delle condivisioni di `a.Clone()`
(`array-methods`).

#### Scenario: copia di un dict
- **WHEN** il programma esegue `var dict[any] d := {"a": [1]}`, `var dict[any] e := d.Clone()`, `e["a"].Append(2)`, `e["b"] := 3`, `? d.Len, " ", d["a"], " ", e["a"]`
- **THEN** stampa `1 [1] [1,2]`
