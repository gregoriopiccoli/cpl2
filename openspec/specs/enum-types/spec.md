# enum-types Specification

## Purpose

Definisce le enum di cpl2: la dichiarazione di un insieme chiuso di valori con nome, l'accesso
e la stampa dei valori, il loro confronto e l'uso del nome dell'enum come tipo.

## Requirements

### Requirement: enum dichiara un nome nel contesto corrente
`enum alfa a1,a2,a3` SHALL dichiarare il nome `alfa` nel contesto in cui compare (modulo o
corpo di classe), con le regole di ogni altra dichiarazione: un nome gia' presente in quel
contesto SHALL dare l'errore `name already in context`. Un valore ripetuto nella stessa
enum SHALL essere un errore a runtime alla dichiarazione.

#### Scenario: dichiarazione e stampa del tipo
- **WHEN** il programma esegue `enum alfa a1,a2,a3` e poi `? alfa`
- **THEN** stampa `alfa`

#### Scenario: valore ripetuto
- **WHEN** il programma esegue `enum gamma g1,g2,g1`
- **THEN** l'esecuzione fallisce con un errore che nomina `gamma` e `g1`

### Requirement: alfa.valore legge un valore dell'enum
`alfa.a1` SHALL valere il valore `a1` di `alfa`; due letture dello stesso valore SHALL dare lo
stesso oggetto. Un nome che non e' un valore dell'enum SHALL essere un errore a runtime. I
valori SHALL NOT essere assegnabili: `alfa.a1 := x` SHALL essere un errore a runtime.

#### Scenario: stampa di un valore
- **WHEN** il programma esegue `var alfa a := alfa.a1` e `? a`
- **THEN** stampa `alfa.a1`

#### Scenario: valore inesistente
- **WHEN** il programma esegue `? alfa.a4`
- **THEN** l'esecuzione fallisce con un errore che nomina `a4` e `alfa`

#### Scenario: assegnamento rifiutato
- **WHEN** il programma esegue `alfa.a1 := 3`
- **THEN** l'esecuzione fallisce con un errore a runtime

### Requirement: confronto solo per identita' con = e <>
Un valore enum SHALL essere `=` solo a se stesso e `<>` da ogni altro valore, compresi i
valori di altre enum, i non-enum e `nil`. Gli altri operatori di confronto (`< <= > >=`),
l'aritmetica e `not` su un valore enum SHALL essere errori a runtime.

#### Scenario: stesso valore
- **WHEN** `a` vale `alfa.a1` e il programma valuta `a=alfa.a1` e `a<>alfa.a2`
- **THEN** entrambi valgono `true`

#### Scenario: enum diverse
- **WHEN** l'enum `beta` ha un valore `a1` e il programma valuta `alfa.a1=beta.a1`
- **THEN** vale `false`

#### Scenario: ordinamento rifiutato
- **WHEN** il programma valuta `alfa.a1<alfa.a2`
- **THEN** l'esecuzione fallisce con un errore a runtime

### Requirement: il nome dell'enum e' un tipo
Un'enum SHALL poter essere usata come tipo (variabili, parametri, risultato di func,
alternativa di un'unione, `not alfa`). Con `--typecheck` un tipo `alfa` SHALL accettare solo i
valori di `alfa` e `nil` (non con `not`), e rifiutare ogni altro valore con il messaggio
`<nome>: il valore <valore> non e' compatibile con il tipo alfa`. Senza `--typecheck` nessun
controllo.

#### Scenario: assegnamento di un valore di un'altra enum
- **WHEN** con `--typecheck` il programma dichiara `var alfa a := alfa.a1` ed esegue `a := beta.b3`
- **THEN** l'esecuzione fallisce con `a: il valore beta.b3 non e' compatibile con il tipo alfa`

#### Scenario: valore accettato
- **WHEN** con `--typecheck` il programma esegue `a := alfa.a3` e `? a`
- **THEN** stampa `alfa.a3`

#### Scenario: parametro tipizzato
- **WHEN** con `--typecheck` `proc p(alfa x)` viene chiamata con `p(1)`
- **THEN** l'esecuzione fallisce con `x: il valore 1 non e' compatibile con il tipo alfa`

#### Scenario: not rifiuta nil
- **WHEN** con `--typecheck` il programma esegue `var alfa not n := nil`
- **THEN** l'esecuzione fallisce con l'errore di tipo come per gli altri tipi `not`

### Requirement: is con un tipo enum
`(e is alfa)` e `is(e, alfa)` SHALL valere `true` solo se `e` e' un valore di `alfa`; per un
valore di un'altra enum, un non-enum e `nil` SHALL valere `false`.

#### Scenario: appartenenza
- **WHEN** il programma stampa `(alfa.a2 is alfa)`, `(beta.b1 is alfa)` e `(nil is alfa)`
- **THEN** stampa `true`, `false`, `false`

### Requirement: case con un valore enum
Un ramo `case` di uno `switch` SHALL accettare come costante un riferimento qualificato a un
valore (`alfa.a1`, `C.colore.rosso`, `mod.alfa.a1`); il ramo SHALL essere scelto quando il
selettore e' quel valore.

#### Scenario: scelta del ramo
- **WHEN** `a` vale `alfa.a2` ed e' eseguito `switch a` con `case alfa.a1` che stampa `uno` e `case alfa.a2, alfa.a3` che stampa `altri`
- **THEN** stampa solo `altri`

#### Scenario: valore di un'altra enum
- **WHEN** il selettore vale `beta.b1` e l'unico ramo e' `case alfa.a1`, con un `else` che stampa `nessuno`
- **THEN** stampa `nessuno`

### Requirement: for each su un'enum
`for each v in alfa` SHALL assegnare a `v` i valori di `alfa` in ordine di dichiarazione, uno
per giro; anche le comprehension SHALL accettare un'enum come collezione. La forma con la
chiave (`for each v,k in alfa`) SHALL essere un errore a runtime prima della prima
iterazione, come per le tuple.

#### Scenario: valori in ordine
- **WHEN** il programma esegue `for each v in alfa` stampando `v`
- **THEN** stampa `alfa.a1`, `alfa.a2`, `alfa.a3` su tre righe

#### Scenario: comprehension
- **WHEN** il programma stampa `[v for each v in alfa with v<>alfa.a2]`
- **THEN** l'array contiene `alfa.a1` e `alfa.a3`

#### Scenario: chiave rifiutata
- **WHEN** il programma esegue `for each v,k in alfa`
- **THEN** il corpo non viene eseguito e l'esecuzione fallisce con un errore a runtime

### Requirement: enum nel corpo di una classe
Un'enum dichiarata nel corpo di una classe SHALL essere un membro della classe: raggiungibile
come `C.colore`, da un'istanza come `c.colore`, nei metodi con il nome nudo `colore`, e
ereditata dalle classi derivate. Il valore SHALL stampare `colore.rosso`.

#### Scenario: accesso dalla classe e dall'istanza
- **WHEN** `class C` dichiara `enum colore rosso,verde` e il programma stampa `C.colore.verde` e `C().colore.rosso`
- **THEN** stampa `colore.verde` e `colore.rosso`

#### Scenario: tipo e valore in un metodo
- **WHEN** un metodo di `C` esegue `var colore c := colore.verde` e restituisce `c=colore.verde`
- **THEN** restituisce `true`

#### Scenario: ereditata
- **WHEN** `class D(C)` non dichiara niente e il programma stampa `D.colore.rosso`
- **THEN** stampa `colore.rosso`

### Requirement: compatibilita' del p-code
Il p-code dei sorgenti che non contengono `enum` ne' `case` con un riferimento qualificato
SHALL restare byte per byte quello di oggi.

#### Scenario: fixture esistenti
- **WHEN** si ricompilano le fixture di `test/`
- **THEN** i `.pcd` prodotti sono identici a quelli del compilatore precedente
