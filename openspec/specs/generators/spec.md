# generators Specification

## Purpose
Definisce i generatori: le func e i metodi che consegnano molti valori, uno alla volta, con `yield`, il tipo `generator[T]` e i metodi `Next`, `Eof` e `Close` con cui si consumano.

## Requirements

### Requirement: Dichiarare un generatore

Una func o un metodo con `generator` fra i modificatori dopo i parametri SHALL essere un generatore: il tipo scritto nella firma e' quello degli elementi, e la chiamata SHALL dare
un valore di tipo `generator[T]` senza eseguire il corpo. `generator` e `yield` SHALL essere parole riservate.

#### Scenario: la chiamata non esegue il corpo
- **WHEN** il corpo di `func int f() generator` stampa `via` prima del primo `yield`, e il programma esegue solo `var generator[int] g := f()`
- **THEN** non viene stampato niente

#### Scenario: generatori indipendenti
- **WHEN** `a` e `b` sono due chiamate di `pari()` e si stampa `a.Next()`, `a.Next()`, `b.Next()`
- **THEN** vengono stampati `0`, `2`, `0`

### Requirement: Parametri e precondizioni di un generatore

Argomenti e `pre` SHALL essere controllati alla chiamata.

#### Scenario: pre falso
- **WHEN** `func int f(int n) generator` ha `pre n > 0` e il programma esegue `var any g := f(0)`
- **THEN** l'errore `pre failed` arriva a quella riga, senza nessun `Next()`

### Requirement: yield

`yield <espressione>` SHALL consegnare il valore a chi ha chiesto l'elemento e sospendere il corpo; alla richiesta seguente il corpo SHALL riprendere dall'istruzione dopo, con le
stesse variabili locali e gli stessi cicli aperti. Il valore SHALL seguire le regole di assegnazione del tipo degli elementi.

#### Scenario: sospensione dentro due cicli
- **WHEN** il corpo ha `for int i := 1 to 2` con dentro `for each int v in [10,20]` che esegue `yield v + i`
- **THEN** gli elementi sono `11`, `21`, `12`, `22`

#### Scenario: tipo sbagliato
- **WHEN** con `-c` un generatore di `int` esegue `yield "x"`
- **THEN** l'errore e' `yield: value x is not compatible with type int`

### Requirement: Dove si puo' scrivere yield

`yield` fuori dal corpo di un generatore SHALL essere l'errore di compilazione `'yield' is allowed only in a generator`; dentro `try`, `catch` o `finally` SHALL essere `'yield' cannot be
inside a try`.

#### Scenario: in una func normale
- **WHEN** `func int f()` contiene `yield 1`
- **THEN** l'errore e' `'yield' is allowed only in a generator`

#### Scenario: nel corpo di un try
- **WHEN** un generatore contiene `try`, `yield 1`, `catch (error e)`, `end`
- **THEN** l'errore e' `'yield' cannot be inside a try`

### Requirement: Che cosa un generatore non puo' avere

SHALL essere errori di compilazione: `generator` su una proc, un parametro `@`, `result`, un `post` (anche con la freccia) e, nella firma, `native` e `native ...`. `native auto` SHALL essere ammesso.

#### Scenario: parametro per riferimento
- **WHEN** la firma e' `func int f(int@ x) generator`
- **THEN** l'errore e' `a generator cannot have reference parameters`

#### Scenario: result
- **WHEN** il corpo di un generatore esegue `result := 1`
- **THEN** l'errore e' `'result' cannot be used in a generator`

#### Scenario: native scritto a mano
- **WHEN** la firma e' `func int f() generator native`
- **THEN** l'errore e' `a generator cannot be 'native'`

### Requirement: Next ed Eof

`Next()` SHALL dare l'elemento seguente, o l'errore `Next: the generator is finished` se non ce ne sono. `Eof()` SHALL dire se non ce ne sono altri, senza perdere l'elemento
che ha dovuto calcolare.

#### Scenario: scorrere a mano
- **WHEN** un generatore consegna 1, 2, 3 e il programma esegue `while not g.Eof()` con nel corpo `? g.Next()`
- **THEN** vengono stampati `1`, `2`, `3`

#### Scenario: oltre la fine
- **WHEN** dopo l'ultimo elemento si chiama `g.Next()`
- **THEN** l'errore e' `Next: the generator is finished`

### Requirement: Close

`Close()` SHALL finire il generatore senza eseguire altro del suo corpo, buttando un elemento gia' calcolato e lasciando andare le sue variabili. Su un generatore finito SHALL non
fare niente.

#### Scenario: dopo Close
- **WHEN** su un generatore infinito si chiama due volte `g.Close()` e poi `g.Eof()`
- **THEN** il risultato e' `true` e non c'e' nessun errore

#### Scenario: Close dentro il for each
- **WHEN** il corpo di `for each int v in g` chiama `g.Close()` al primo giro
- **THEN** il resto del corpo si esegue e il ciclo finisce

### Requirement: Un generatore che usa se stesso

`Next`, `Eof`, `Close` e un `for each` su un generatore il cui corpo sta girando SHALL essere un errore a runtime.

#### Scenario: Next dal corpo
- **WHEN** il corpo di `g` chiama `g.Next()` attraverso una variabile del modulo
- **THEN** l'errore e' `Next: the generator is running`

### Requirement: Errori nel corpo di un generatore

Un errore nel corpo SHALL arrivare a chi ha chiesto l'elemento, con la riga del corpo, e il generatore SHALL essere finito.

#### Scenario: errore preso da chi consuma
- **WHEN** il corpo esegue `raise("x")` alla riga 3 e `g.Next()` e' in un `try` con `catch (error e)`
- **THEN** `e.Line()` e' 3 e dopo `g.Eof()` e' `true`

### Requirement: Il tipo generator

`generator[T]` SHALL essere un tipo, usabile ovunque ne va uno. `generator[S]` SHALL essere accettato dove serve `generator[T]` se `S` e' accettato dove serve `T`.

#### Scenario: is
- **WHEN** `g` e' `pari()`, di `int`
- **THEN** `(g is generator[int])` e' `true`, `(g is generator[int|str])` e' `true`, `(g is generator[str])` e' `false`

### Requirement: Metodi generatori

Un metodo SHALL poter essere un generatore, con `this`. Gli invarianti della classe SHALL essere controllati a ogni sospensione e alla fine del corpo, se chi consuma e' fuori
dall'istanza.

#### Scenario: invariante rotto prima di yield
- **WHEN** un metodo generatore rende falso l'invariante e poi esegue `yield`
- **THEN** `Next()` chiamato da fuori da' l'errore dell'invariante

### Requirement: Compatibilita' del p-code

I `.pcd` di ogni versione precedente SHALL continuare a girare, e un sorgente senza generatori SHALL dare lo stesso p-code di prima.

#### Scenario: sorgente esistente
- **WHEN** si ricompila un sorgente che non usa generatori
- **THEN** il `.pcd` e' identico
