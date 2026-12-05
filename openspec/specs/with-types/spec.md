# with-types Specification

## Purpose

Definisce i tipi con clausola `with` di cpl2: un tipo formato da un tipo base e da un predicato
booleano valutato sul valore controllato, legato a `this`.

## Requirements

### Requirement: Un tipo con with unisce un tipo base e un predicato
La scrittura `<tipo> with <predicato>` e `<tipo> not with <predicato>` SHALL produrre un valore
tipo usabile in ogni posizione che accetta un tipo (variabile, parametro, risultato, elemento di
contenitore, alias, operando di `is`). Il predicato SHALL essere un'espressione booleana in cui
`this` e' il valore controllato.

#### Scenario: dichiarazione di un alias con with
- **WHEN** il programma esegue `type int with this>0 positivo` e poi `? positivo`
- **THEN** stampa `int with(...)`

#### Scenario: uso in una variabile
- **WHEN** con `--typecheck` il programma esegue `var int with this>0 x := 5` e poi `? x`
- **THEN** stampa `5`

#### Scenario: valore rifiutato
- **WHEN** con `--typecheck` il programma esegue `var int with this>0 x := -1`
- **THEN** l'esecuzione fallisce con `x: il valore -1 non e' compatibile con il tipo int with(...)`

### Requirement: Il predicato non viene eseguito alla dichiarazione
La dichiarazione di un tipo con `with` SHALL registrare il predicato senza valutarlo. Un
predicato che fallirebbe (nome inesistente, divisione per zero, effetto collaterale) SHALL NOT
essere eseguito finche' non avviene una verifica.

#### Scenario: dichiarazione senza inizializzazione
- **WHEN** con `--typecheck` il programma dichiara `var int with inesistente>0 x` senza assegnare
- **THEN** la dichiarazione riesce e il programma prosegue

#### Scenario: effetto collaterale solo alla verifica
- **WHEN** un predicato chiama una func che stampa, e il tipo e' solo dichiarato
- **THEN** la func non viene chiamata alla dichiarazione

### Requirement: La verifica controlla prima il tipo base
Un valore SHALL essere compatibile con `<base> with <pred>` solo se e' compatibile con `<base>`
secondo le regole del check di tipo e, in tal caso, il predicato vale `true` con `this` legato al
valore. Se il tipo base rifiuta il valore, il predicato SHALL NOT essere eseguito.

#### Scenario: tipo base rifiutato
- **WHEN** con `--typecheck` il programma esegue `var int with this>0 x := "a"` e il predicato
  avrebbe un effetto collaterale
- **THEN** l'assegnazione fallisce per il tipo base e l'effetto collaterale non avviene

#### Scenario: predicato falso
- **WHEN** con `--typecheck` il programma esegue `var int with this>10 x := 3`
- **THEN** l'assegnazione fallisce con il messaggio di incompatibilita' del tipo con `with`

#### Scenario: predicato vero
- **WHEN** con `--typecheck` il programma esegue `var int with this>10 x := 30`
- **THEN** l'assegnazione riesce

### Requirement: this e' il valore controllato, in sola lettura
Dentro il predicato `this` SHALL valere il valore in corso di verifica; ogni ulteriore verifica
SHALL legarlo al proprio valore. `this` SHALL NOT essere assegnabile: un assegnamento a `this`
dentro un predicato e' un errore.

#### Scenario: this legato al valore
- **WHEN** con `--typecheck` il programma esegue `var int with this>0 x := 5` e poi `x := 6`
- **THEN** entrambe le assegnazioni riescono e il predicato vede `5` e poi `6`

#### Scenario: due variabili con lo stesso tipo
- **WHEN** con `--typecheck` un tipo con `with` e' usato per due variabili con valori diversi
- **THEN** ogni verifica usa il proprio valore come `this`

#### Scenario: assegnamento a this
- **WHEN** un predicato contiene `this := 0`
- **THEN** il compilatore lo rifiuta come errore di sintassi

### Requirement: I nomi liberi si risolvono nel modulo dichiarante
Oltre a `this`, un nome usato nel predicato SHALL essere cercato nel modulo in cui il tipo e'
scritto. Le variabili locali e i membri dell'istanza del contesto che contiene la dichiarazione
SHALL NOT essere visibili alla valutazione del predicato.

#### Scenario: variabile del modulo
- **WHEN** il modulo dichiara `var int soglia := 10` e `type int with this>soglia positivo`, e
  con `--typecheck` assegna `11` e poi `5` a una variabile di tipo `positivo`
- **THEN** la prima assegnazione riesce e la seconda fallisce

#### Scenario: variabile locale non visibile
- **WHEN** una func dichiara una variabile locale e la usa nel predicato di un tipo con `with`
- **THEN** alla verifica il nome non viene trovato e l'esecuzione fallisce con un errore a runtime

### Requirement: Il predicato viene rivalutato a ogni verifica
Ogni verifica SHALL eseguire di nuovo il predicato, leggendo lo stato corrente del modulo: il
risultato non viene memorizzato.

#### Scenario: stato del modulo cambiato
- **WHEN** con `--typecheck` il programma assegna `11` a una variabile `int with this>soglia`
  con `soglia := 10`, poi porta `soglia` a `20` e assegna `15` alla stessa variabile
- **THEN** la prima assegnazione riesce e la seconda fallisce

### Requirement: nil e il tipo con with
Un `with` senza `!` SHALL accettare `nil` se lo accetta il tipo base, valutando il predicato
con `this = nil`. Un tipo `T! with ...` SHALL rifiutare `nil` prima del predicato.

#### Scenario: nil accettato dal tipo base
- **WHEN** con `--typecheck` il programma esegue `var int with true x := nil`
- **THEN** l'assegnazione riesce e `x` vale `nil`

#### Scenario: nil rifiutato da not
- **WHEN** con `--typecheck` il programma esegue `var int not with true x := nil`
- **THEN** l'assegnazione fallisce e il predicato non viene eseguito

#### Scenario: predicato su nil
- **WHEN** con `--typecheck` il programma esegue `var int with this>0 x := nil`
- **THEN** la verifica del tipo base riesce e la valutazione del predicato su `nil` fallisce con
  un errore a runtime

### Requirement: Un predicato non booleano e' un errore
Se il risultato del predicato non e' un `bool`, l'esecuzione SHALL fermarsi con un errore a
runtime invece di accettare o rifiutare il valore.

#### Scenario: predicato intero
- **WHEN** con `--typecheck` il programma esegue `var int with 1 x := 5`
- **THEN** l'esecuzione fallisce con un errore a runtime che nomina `with` e `bool`

### Requirement: Stampa del tipo con with
La rappresentazione testuale di un tipo con `with` SHALL essere `<base> with(...)`, con il
`!` subito dopo il tipo base quando c'e' (`int! with(...)`).

#### Scenario: tipo semplice
- **WHEN** il programma esegue `type int with this>0 positivo` e poi `? positivo`
- **THEN** stampa `int with(...)`

#### Scenario: tipo con not
- **WHEN** il programma esegue `type int not with true positivo` e poi `? positivo`
- **THEN** stampa `int! with(...)`
