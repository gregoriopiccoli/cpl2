# tuple-methods Specification

## Purpose

Definisce i metodi del tipo `tuple` (`ToArray`), chiamati con la notazione dei metodi built-in,
l'accessore `Len` (`t.Len`, metodo `get_Len`) e il letterale tupla come ricevente.

## Requirements

### Requirement: Len e ToArray

`t.Len` SHALL valere il numero di posizioni della tupla (accessore di `get_Len()`). `t.ToArray()` SHALL restituire un
array nuovo con gli elementi della tupla nello stesso ordine; modificare l'array SHALL NOT
modificare la tupla. Le tuple non hanno metodi che ne cambiano la lunghezza.

#### Scenario: Len
- **WHEN** il programma esegue `var tuple[int,str] t := |1,"a"|` e `? t.Len`
- **THEN** stampa `2`

#### Scenario: ToArray
- **WHEN** il programma esegue `var tuple[int,str] t := |1,"a"|` e `? t.ToArray()`
- **THEN** stampa `[1,a]`

#### Scenario: copia indipendente
- **WHEN** il programma esegue `var tuple[int,str] t := |1,"a"|`, `var array[any] a := t.ToArray()`, `a.Append(2)` e `? t`
- **THEN** stampa `|1,a|`

### Requirement: Firme ed errori dei metodi di tuple

I metodi di `tuple` SHALL seguire il protocollo dei metodi built-in e stamparsi con la loro
firma (`<func int tuple.get_Len() -- built-in>`, `<func array[any] tuple.ToArray() -- built-in>`). Un nome
che non è un metodo SHALL fallire con `tuple: method '<nome>' not found`; `t.Len := x` SHALL fallire con `tuple: Len is read-only`.

#### Scenario: stampa
- **WHEN** il programma esegue `var tuple[int,int] t := |1,2|` e `? t.ToArray`
- **THEN** stampa `<func array[any] tuple.ToArray() -- built-in>`

#### Scenario: metodo inesistente
- **WHEN** il programma esegue `var tuple[int,int] t := |1,2|` e `? t.Append(3)`
- **THEN** l'esecuzione fallisce con `tuple: method 'Append' not found`

### Requirement: Un letterale tupla come ricevente

Il compilatore SHALL accettare un letterale tupla come ricevente di `.Nome`.

#### Scenario: Len di un letterale
- **WHEN** il programma esegue `? |1,2,3|.Len`
- **THEN** il sorgente compila senza errori e stampa `3`

### Requirement: Clone copia una tupla in profondita'
`t.Clone()` SHALL restituire una nuova tupla della stessa lunghezza con gli elementi copiati in
profondita', con le regole e la conservazione delle condivisioni di `a.Clone()` (`array-methods`).

#### Scenario: copia di una tupla
- **WHEN** il programma esegue `var any t := |1, [2]|`, `var any u := t.Clone()`, `u[1].Append(3)`, `? t, " ", u`
- **THEN** stampa `|1,[2]| |1,[2,3]|`
