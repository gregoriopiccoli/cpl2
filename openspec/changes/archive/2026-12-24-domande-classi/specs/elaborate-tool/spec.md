## MODIFIED Requirements

### Requirement: L'esito richiede prove

Per una func, una proc, un metodo o un blocco, `ok` SHALL richiedere almeno un `post` o un test su quel codice (una legge conta se un `test` la esegue) e nessuno che fallisce; `ko` almeno un test o una legge che
fallisce, o un obbligo `refuted` nel codice della domanda; `ask` un commento.

#### Scenario: ok senza prove
- **WHEN** la risposta e' solo `verdict ok` e il codice non ha contratti, leggi ne' test
- **THEN** l'esito non viene scritto

#### Scenario: ko non dimostrato
- **WHEN** la risposta e' `verdict ko` ma test e leggi passano e `verify` non confuta niente
- **THEN** l'esito non viene scritto

### Requirement: Lo svolgimento di -?

Un `-?` svolto nel corpo di una func, di una proc, di un metodo o di un blocco SHALL essere sostituito dal codice, con la sua frase in un `=?` senza esito: in testa al corpo se `-?` ne era l'unica
istruzione oltre ai contratti, altrimenti in testa a un blocco `begin` che contiene il codice.

#### Scenario: corpo intero
- **WHEN** il corpo di una func e' solo `-? "il doppio di n"` e la risposta e' `result := n * 2`
- **THEN** il corpo diventa `=? "il doppio di n"` e `result := n * 2`

#### Scenario: in mezzo a un corpo
- **WHEN** `-?` viene dopo altre istruzioni
- **THEN** al suo posto c'e' un `begin` con il `=?` e il codice

## ADDED Requirements

### Requirement: Lo svolgimento di una classe

Un `-?` che e' il corpo di una classe SHALL essere sostituito dai membri della risposta, con la sua frase in un `=?` senza esito come prima riga della classe. La
testata SHALL restare identica. Un `code` che contiene `assume`, `=?`, `-?`, `native`, `class` o `import` SHALL essere rifiutato.

#### Scenario: classe generica
- **WHEN** il corpo di `class [int dim] fvector` e' solo `-? "vettore di float"` e la risposta contiene un attributo e tre metodi
- **THEN** la classe comincia con `=? "vettore di float"`, seguito da quei membri, e il programma si compila

### Requirement: Le prove di una classe

Esaminando il `=?` di una classe SHALL essere ammessi `invariant` sotto la domanda, `pre` e `post` in testa a un suo metodo, `assert` e `invariant` nei corpi, e
leggi e test sulla classe dopo il suo `end`. Le istruzioni esistenti SHALL restare identiche.

#### Scenario: invariante aggiunto
- **WHEN** la risposta contiene `head invariant n >= 0`
- **THEN** l'invariante e' subito sotto la domanda e le altre righe non cambiano

#### Scenario: post di un metodo
- **WHEN** la risposta contiene `at <riga> post result >= 0` e quella riga e' la testata di un metodo della classe
- **THEN** il `post` e' in testa al corpo di quel metodo

### Requirement: L'esito di una classe

Per una classe `ok` SHALL richiedere almeno un `test <classe> for each [...]` eseguito, nessuna legge della classe rimasta senza campioni e nessuna legge, test o
contratto smentito; `post`, invarianti e un `test` che costruisce soltanto SHALL non bastare. `ko` e `ask` SHALL seguire le regole delle altre domande.

#### Scenario: solo un invariante
- **WHEN** la risposta e' `verdict ok` con un invariante e senza `test`
- **THEN** l'esito non viene scritto

#### Scenario: legge saltata
- **WHEN** la risposta `verdict ok` ha una legge con un parametro `str!` e solo campioni interi
- **THEN** l'esito non viene scritto e il rapporto nomina la legge

#### Scenario: legge eseguita
- **WHEN** la risposta contiene una legge sulla classe e un `test` con i campioni, e passa
- **THEN** l'esito `ok` e' scritto con l'impronta

### Requirement: Leggi con corpo nella risposta

`after law <soggetto>.<nome>(<parametri>)` senza condizione SHALL aprire una legge con corpo, chiusa da una riga `end law`. SHALL essere ammessa per le func, le
proc e le classi del modulo. Un `assume` nel corpo o un altro soggetto SHALL farla rifiutare.

#### Scenario: legge che modifica un'istanza
- **WHEN** la risposta contiene `after law pila.push(int! x)`, le righe del corpo con un `post` e `end law`
- **THEN** la legge e' dopo l'`end` della classe, chiusa da `end`
