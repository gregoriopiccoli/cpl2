# shared-variables Specification

## Purpose
Dire quali variabili di modulo sono comuni ai thread (`shared`) e darle a uno alla volta con `own`, anche aspettando una condizione con `when`; ogni altra variabile di modulo, tranne le costanti, resta del thread principale.

## Requirements

### Requirement: La dichiarazione shared
`shared`, dopo la lista di un `var` al livello del modulo, SHALL rendere le variabili utilizzabili da piu' thread. Una variabile `shared` SHALL essere anche `local`. Altrove, o insieme a `const`, SHALL essere un errore di compilazione.

#### Scenario: in una func
- **WHEN** una func contiene `var int n := 0 shared`
- **THEN** c'e' un errore di compilazione

#### Scenario: da un altro modulo
- **WHEN** `q` dichiara `var int n := 0 shared` e un altro modulo legge `q.n`
- **THEN** l'errore e' `n is local to module q`

### Requirement: own da' il possesso
`own a, b <istruzioni> end` SHALL eseguire le istruzioni quando nessun altro thread possiede una di quelle variabili, e lasciarle alla fine, anche per un errore. Usare una variabile `shared` fuori da un `own` che la elenca SHALL essere un errore di compilazione, anche nel codice del modulo.

#### Scenario: un totale
- **WHEN** quattro thread eseguono mille volte `own n`, `n := n + 1`, `end`
- **THEN** alla fine `n` vale `4000`

#### Scenario: fuori da own
- **WHEN** `n` e' `shared` e il modulo contiene `? n` fuori da `own`
- **THEN** il compilatore segnala `'n' is shared: use it inside 'own n'`

#### Scenario: un errore nel corpo
- **WHEN** il corpo di `own n` fallisce e l'errore e' preso da un `catch`
- **THEN** un altro thread puo' prendere `n`

### Requirement: own non si annida
Un `own` eseguito mentre lo stesso thread ne ha gia' uno aperto, anche attraverso una chiamata, SHALL essere un errore. `Join`, `JoinAny` e `Result` dentro `own` SHALL essere un errore.

#### Scenario: attraverso una chiamata
- **WHEN** dentro `own a` si chiama una proc che esegue `own b`
- **THEN** c'e' un errore a runtime e `a` viene rilasciata

### Requirement: own con when
`own a when <condizione>` SHALL eseguire il corpo quando la variabile e' libera e la condizione e' vera. Finche' e' falsa il thread SHALL lasciare la variabile e aspettare, e SHALL rivalutarla dopo ogni `own` di un altro thread su una delle variabili elencate. Fra la condizione vera e il corpo nessun altro SHALL poter prendere la variabile.

#### Scenario: una coda
- **WHEN** un thread esegue `own coda when coda.Len > 0` con la coda vuota e un altro vi aggiunge `"x"`
- **THEN** il primo esegue il corpo con la coda che contiene `"x"`

#### Scenario: due in attesa e un elemento
- **WHEN** due thread aspettano `coda.Len > 0`, tolgono un elemento, e ne arriva uno solo
- **THEN** uno lo prende e l'altro continua ad aspettare

### Requirement: Che cosa puo' usare la condizione
La condizione di `when` SHALL poter usare le variabili elencate, le locali e le costanti, e chiamare solo func pure. Un'altra variabile di modulo SHALL essere un errore di compilazione.

#### Scenario: una variabile non elencata
- **WHEN** `finito` e' `shared` e si scrive `own coda when coda.Len > 0 or finito`
- **THEN** c'e' un errore di compilazione che nomina `finito`

### Requirement: Gli oggetti di una variabile shared non escono
Alla fine di `own`, e alla dichiarazione, gli oggetti modificabili raggiunti dalle variabili elencate SHALL essere ceduti alla variabile: ogni altro nome che li indica SHALL dare l'errore di un oggetto ceduto. Un oggetto tolto dalla variabile SHALL restare a chi l'ha preso.

#### Scenario: un elemento letto
- **WHEN** `righe` e' un array di dict, dentro `own` si esegue `r := righe[0]` e dopo `end` si legge `r["a"]`
- **THEN** c'e' un errore

#### Scenario: un elemento tolto
- **WHEN** dentro `own` si esegue `r := righe.Remove(0)`
- **THEN** dopo `end` `r["a"]` si legge

### Requirement: own su variabili diverse
Due `own` che non hanno variabili in comune SHALL poter essere eseguiti nello stesso momento da thread diversi, e SHALL NOT farsi aspettare.

#### Scenario: due contatori
- **WHEN** un thread tiene `own a` durante un calcolo lungo e un altro esegue `own b`
- **THEN** il secondo esegue il corpo senza aspettare il primo
